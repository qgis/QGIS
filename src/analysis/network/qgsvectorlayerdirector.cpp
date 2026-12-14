/***************************************************************************
  qgslinevectorlayerdirector.cpp
  --------------------------------------
  Date                 : 2010-10-20
  Copyright            : (C) 2010 by Yakushev Sergey
  Email                : YakushevS@list.ru
****************************************************************************
*                                                                          *
*   This program is free software; you can redistribute it and/or modify   *
*   it under the terms of the GNU General Public License as published by   *
*   the Free Software Foundation; either version 2 of the License, or      *
*   (at your option) any later version.                                    *
*                                                                          *
***************************************************************************/

/**
 * \file qgsvectorlayerdirector.cpp
 * \brief implementation of QgsVectorLayerDirector
 */

#include "qgsvectorlayerdirector.h"

#include <spatialindex/SpatialIndex.h>

#include "qgscurve.h"
#include "qgsdistancearea.h"
#include "qgsfeatureiterator.h"
#include "qgsfeaturesource.h"
#include "qgsgeometry.h"
#include "qgsgeos.h"
#include "qgsgraphbuilderinterface.h"
#include "qgslogger.h"
#include "qgsvectordataprovider.h"
#include "qgswkbtypes.h"

#include <QString>
#include <QtAlgorithms>

#include "moc_qgsvectorlayerdirector.cpp"

using namespace Qt::StringLiterals;

using namespace SpatialIndex;

struct TiePointInfo
{
    TiePointInfo() = default;
    TiePointInfo( qsizetype additionalPointId, QgsFeatureId featureId, const QgsPointXY &start, const QgsPointXY &end )
      : additionalPointId( additionalPointId )
      , mNetworkFeatureId( featureId )
      , mFirstPoint( start )
      , mLastPoint( end )
    {}

    qsizetype additionalPointId = -1;
    QgsPointXY mTiedPoint;
    double mLength = std::numeric_limits<double>::max();
    QgsFeatureId mNetworkFeatureId = -1;
    QgsPointXY mFirstPoint;
    QgsPointXY mLastPoint;
};

struct CurveTiePointInfo
{
    qsizetype additionalPointId = -1;
    qsizetype graphVertexIndex = -1;
    QgsPointXY tiedPoint;
    double sqrDist = std::numeric_limits<double>::max();
    QgsFeatureId networkFeatureId = -1;
    int partId = -1;
    double distanceAlongCurve = 0.0;
};

QgsVectorLayerDirector::QgsVectorLayerDirector(
  QgsFeatureSource *source, int directionFieldId, const QString &directDirectionValue, const QString &reverseDirectionValue, const QString &bothDirectionValue, const Qgis::NetworkEdgeDirection defaultDirection
)
  : mSource( source )
  , mDirectionFieldId( directionFieldId )
  , mDirectDirectionValue( directDirectionValue )
  , mReverseDirectionValue( reverseDirectionValue )
  , mBothDirectionValue( bothDirectionValue )
  , mDefaultDirection( defaultDirection )
  , mFlags( Qgis::GraphDirectorFlag::UseSegmentsAsEdges )
{}

QgsVectorLayerDirector::QgsVectorLayerDirector( QgsFeatureSource *source, const DirectorParameters &parameters )
  : mSource( source )
  , mDirectionFieldId( parameters.directionFieldId )
  , mDirectDirectionValue( parameters.forwardDirectionValue )
  , mReverseDirectionValue( parameters.reverseDirectionValue )
  , mBothDirectionValue( parameters.bothDirectionsValue )
  , mDefaultDirection( parameters.defaultDirection )
  , mFlags( parameters.flags )
{}

QString QgsVectorLayerDirector::name() const
{
  return u"Vector line"_s;
}

QgsAttributeList QgsVectorLayerDirector::requiredAttributes() const
{
  QSet<int> attrs;

  if ( mDirectionFieldId != -1 )
    attrs.insert( mDirectionFieldId );

  for ( const QgsNetworkStrategy *strategy : mStrategies )
  {
    attrs.unite( strategy->requiredAttributes() );
  }
  return qgis::setToList( attrs );
}

Qgis::NetworkEdgeDirection QgsVectorLayerDirector::directionForFeature( const QgsFeature &feature ) const
{
  if ( mDirectionFieldId < 0 )
    return mDefaultDirection;

  QString str = feature.attribute( mDirectionFieldId ).toString();
  if ( str == mBothDirectionValue )
  {
    return Qgis::NetworkEdgeDirection::Both;
  }
  else if ( str == mDirectDirectionValue )
  {
    return Qgis::NetworkEdgeDirection::Forward;
  }
  else if ( str == mReverseDirectionValue )
  {
    return Qgis::NetworkEdgeDirection::Backward;
  }
  else
  {
    return mDefaultDirection;
  }
}

///@cond PRIVATE
class QgsNetworkVisitor : public SpatialIndex::IVisitor
{
  public:
    explicit QgsNetworkVisitor( QVector<qsizetype> &pointIndexes )
      : mPoints( pointIndexes )
    {}

    void visitNode( const INode &n ) override { Q_UNUSED( n ) }

    void visitData( const IData &d ) override { mPoints.append( static_cast<qsizetype>( d.getIdentifier() ) ); }

    void visitData( std::vector<const IData *> &v ) override { Q_UNUSED( v ) }

  private:
    QVector<qsizetype> &mPoints;
};

///@endcond

std::unique_ptr<SpatialIndex::ISpatialIndex> createVertexSpatialIndex( SpatialIndex::IStorageManager &storageManager )
{
  // R-Tree parameters
  double fillFactor = 0.7;
  unsigned long indexCapacity = 10;
  unsigned long leafCapacity = 10;
  unsigned long dimension = 2;
  RTree::RTreeVariant variant = RTree::RV_RSTAR;

  // create R-tree
  SpatialIndex::id_type indexId;
  std::unique_ptr<SpatialIndex::ISpatialIndex> iRTree( RTree::createNewRTree( storageManager, fillFactor, indexCapacity, leafCapacity, dimension, variant, indexId ) );
  return iRTree;
}

qsizetype findClosestVertex( const QgsPointXY &point, SpatialIndex::ISpatialIndex *index, double tolerance )
{
  QVector<qsizetype> matching;
  QgsNetworkVisitor visitor( matching );

  double pt1[2] = { point.x() - tolerance, point.y() - tolerance }, pt2[2] = { point.x() + tolerance, point.y() + tolerance };
  SpatialIndex::Region searchRegion( pt1, pt2, 2 );

  index->intersectsWithQuery( searchRegion, visitor );

  return matching.empty() ? -1 : matching.at( 0 );
}


void QgsVectorLayerDirector::makeGraph( QgsGraphBuilderInterface *builder, const QVector<QgsPointXY> &additionalPoints, QVector<QgsPointXY> &snappedPoints, QgsFeedback *feedback ) const
{
  if ( mFlags.testFlag( Qgis::GraphDirectorFlag::UseSegmentsAsEdges ) )
  {
    makeGraphSegmentsAsEdges( builder, additionalPoints, snappedPoints, feedback );
  }
  else
  {
    makeGraphRetainGeometry( builder, additionalPoints, snappedPoints, feedback );
  }
}

void QgsVectorLayerDirector::makeGraphSegmentsAsEdges( QgsGraphBuilderInterface *builder, const QVector<QgsPointXY> &additionalPoints, QVector<QgsPointXY> &snappedPoints, QgsFeedback *feedback ) const
{
  long long featureCount = mSource->featureCount() * 2;
  qsizetype step = 0;

  QgsCoordinateTransform ct;
  ct.setSourceCrs( mSource->sourceCrs() );
  if ( builder->coordinateTransformationEnabled() )
  {
    ct.setDestinationCrs( builder->destinationCrs() );
  }

  // clear existing snapped points list, and resize to length of provided additional points
  snappedPoints = QVector<QgsPointXY>( additionalPoints.size(), QgsPointXY( 0.0, 0.0 ) );
  // tie points = snapped location of specified additional points to network lines
  QVector<TiePointInfo> additionalTiePoints( additionalPoints.size() );

  // graph's vertices = all vertices in graph, with vertices within builder's tolerance collapsed together
  QVector<QgsPointXY> graphVertices;

  // spatial index for graph vertices
  std::unique_ptr<SpatialIndex::IStorageManager> iStorage( StorageManager::createNewMemoryStorageManager() );
  std::unique_ptr<SpatialIndex::ISpatialIndex> iRTree = createVertexSpatialIndex( *iStorage );

  double tolerance = std::max( builder->topologyTolerance(), 1e-10 );
  auto findPointWithinTolerance = [&iRTree, tolerance]( const QgsPointXY &point ) -> qsizetype { return findClosestVertex( point, iRTree.get(), tolerance ); };
  auto addPointToIndex = [&iRTree]( const QgsPointXY &point, qsizetype index ) {
    double coords[] = { point.x(), point.y() };
    iRTree->insertData( 0, nullptr, SpatialIndex::Point( coords, 2 ), index );
  };

  // first iteration - get all nodes from network, and snap additional points to network
  QgsFeatureIterator fit = mSource->getFeatures( QgsFeatureRequest().setNoAttributes() );
  QgsFeature feature;
  while ( fit.nextFeature( feature ) )
  {
    if ( feedback && feedback->isCanceled() )
      return;

    QgsMultiPolylineXY mpl;
    const Qgis::WkbType wkbType = QgsWkbTypes::flatType( feature.geometry().wkbType() );
    if ( QgsWkbTypes::geometryType( wkbType ) == Qgis::GeometryType::Line && QgsWkbTypes::isMultiType( wkbType ) )
    {
      mpl = feature.geometry().asMultiPolyline();
    }
    else if ( QgsWkbTypes::geometryType( wkbType ) == Qgis::GeometryType::Line && !QgsWkbTypes::isMultiType( wkbType ) )
    {
      mpl.push_back( feature.geometry().asPolyline() );
    }

    for ( const QgsPolylineXY &line : std::as_const( mpl ) )
    {
      QgsPointXY pt1, pt2;
      bool isFirstPoint = true;
      for ( const QgsPointXY &point : line )
      {
        pt2 = ct.transform( point );

        qsizetype pt2Idx = findPointWithinTolerance( pt2 );
        if ( pt2Idx == -1 )
        {
          // no vertex already exists within tolerance - add to points, and index
          addPointToIndex( pt2, static_cast<int>( graphVertices.count() ) );
          graphVertices.push_back( pt2 );
        }
        else
        {
          // vertex already exists within tolerance - use that
          pt2 = graphVertices.at( pt2Idx );
        }

        if ( !isFirstPoint )
        {
          // check if this line segment is a candidate for being closest to each additional point
          qsizetype i = 0;
          for ( const QgsPointXY &additionalPoint : additionalPoints )
          {
            QgsPointXY snappedPoint;
            double thisSegmentClosestDist = std::numeric_limits<double>::max();
            if ( pt1 == pt2 )
            {
              thisSegmentClosestDist = additionalPoint.sqrDist( pt1 );
              snappedPoint = pt1;
            }
            else
            {
              thisSegmentClosestDist = additionalPoint.sqrDistToSegment( pt1.x(), pt1.y(), pt2.x(), pt2.y(), snappedPoint, 0 );
            }

            if ( thisSegmentClosestDist < additionalTiePoints[i].mLength )
            {
              // found a closer segment for this additional point
              TiePointInfo info( i, feature.id(), pt1, pt2 );
              info.mLength = thisSegmentClosestDist;
              info.mTiedPoint = snappedPoint;

              additionalTiePoints[i] = info;
              snappedPoints[i] = info.mTiedPoint;
            }
            i++;
          }
        }
        pt1 = pt2;
        isFirstPoint = false;
      }
    }
    if ( feedback )
      feedback->setProgress( 100.0 * static_cast<double>( ++step ) / static_cast<double>( featureCount ) );
  }

  // build a hash of feature ids to tie points which depend on this feature
  QHash<QgsFeatureId, QList<qsizetype>> tiePointNetworkFeatures;
  qsizetype i = 0;
  for ( TiePointInfo &info : additionalTiePoints )
  {
    tiePointNetworkFeatures[info.mNetworkFeatureId] << i;
    i++;
  }

  // add tied point to graph
  for ( qsizetype i = 0; i < snappedPoints.size(); ++i )
  {
    // check index to see if vertex exists within tolerance of tie point
    const QgsPointXY point = snappedPoints.at( i );
    qsizetype ptIdx = findPointWithinTolerance( point );
    if ( ptIdx == -1 )
    {
      // no vertex already within tolerance, add to index and network vertices
      addPointToIndex( point, static_cast<qsizetype>( graphVertices.count() ) );
      graphVertices.push_back( point );
    }
    else
    {
      // otherwise snap tie point to vertex
      snappedPoints[i] = graphVertices.at( ptIdx );
    }
  }
  // also need to update tie points - they need to be matched for snapped points
  for ( qsizetype i = 0; i < additionalTiePoints.count(); ++i )
  {
    additionalTiePoints[i].mTiedPoint = snappedPoints.at( additionalTiePoints.at( i ).additionalPointId );
  }

  // begin graph construction

  // add vertices to graph
  {
    qsizetype i = 0;
    for ( const QgsPointXY &point : graphVertices )
    {
      builder->addVertex( i, point );
      i++;
    }
  }

  mVertexSources.resize( graphVertices.size() );

  fit = mSource->getFeatures( QgsFeatureRequest().setSubsetOfAttributes( requiredAttributes() ) );
  while ( fit.nextFeature( feature ) )
  {
    if ( feedback && feedback->isCanceled() )
      return;
    const QgsFeatureId fid = feature.id();

    Qgis::NetworkEdgeDirection direction = directionForFeature( feature );

    // begin features segments and add arc to the Graph;
    QgsMultiPolylineXY mpl;
    const Qgis::WkbType wkbType = QgsWkbTypes::flatType( feature.geometry().wkbType() );
    if ( QgsWkbTypes::geometryType( wkbType ) == Qgis::GeometryType::Line && QgsWkbTypes::isMultiType( wkbType ) )
    {
      mpl = feature.geometry().asMultiPolyline();
    }
    else if ( QgsWkbTypes::geometryType( wkbType ) == Qgis::GeometryType::Line && !QgsWkbTypes::isMultiType( wkbType ) )
    {
      mpl.push_back( feature.geometry().asPolyline() );
    }

    int partId = -1;
    for ( const QgsPolylineXY &line : std::as_const( mpl ) )
    {
      partId++;
      QgsPointXY pt1, pt2;

      bool isFirstPoint = true;
      for ( const QgsPointXY &point : line )
      {
        pt2 = ct.transform( point );
        qsizetype pPt2idx = findPointWithinTolerance( pt2 );
        Q_ASSERT_X( pPt2idx >= 0, "QgsVectorLayerDirector::makeGraph", "encountered a vertex which was not present in graph" );
        pt2 = graphVertices.at( pPt2idx );

        std::vector<VertexSourceInfo> &sourceList = mVertexSources[pPt2idx];
        VertexSourceInfo info { fid, partId };
        if ( std::find( sourceList.begin(), sourceList.end(), info ) == sourceList.end() )
        {
          sourceList.push_back( info );
        }

        if ( !isFirstPoint )
        {
          QMap<double, QgsPointXY> pointsOnArc;
          pointsOnArc[0.0] = pt1;
          pointsOnArc[pt1.sqrDist( pt2 )] = pt2;

          const QList<qsizetype> tiePointsForCurrentFeature = tiePointNetworkFeatures.value( feature.id() );
          for ( qsizetype tiePointIdx : tiePointsForCurrentFeature )
          {
            const TiePointInfo &t = additionalTiePoints.at( tiePointIdx );
            if ( t.mFirstPoint == pt1 && t.mLastPoint == pt2 )
            {
              pointsOnArc[pt1.sqrDist( t.mTiedPoint )] = t.mTiedPoint;
            }
          }

          QgsPointXY arcPt1;
          QgsPointXY arcPt2;
          qsizetype pt1idx = -1;
          qsizetype pt2idx = -1;
          bool isFirstPoint = true;
          for ( auto arcPointIt = pointsOnArc.constBegin(); arcPointIt != pointsOnArc.constEnd(); ++arcPointIt )
          {
            arcPt2 = arcPointIt.value();

            pt2idx = findPointWithinTolerance( arcPt2 );
            Q_ASSERT_X( pt2idx >= 0, "QgsVectorLayerDirector::makeGraph", "encountered a vertex which was not present in graph" );
            arcPt2 = graphVertices.at( pt2idx );

            if ( !isFirstPoint && arcPt1 != arcPt2 )
            {
              double distance = 0;
              try
              {
                distance = builder->distanceArea()->measureLine( arcPt1, arcPt2 );
              }
              catch ( QgsCsException & )
              {
                // TODO report errors to user
                QgsDebugError( u"An error occurred while calculating length"_s );
              }

              QVector<QVariant> prop;
              prop.reserve( mStrategies.size() );
              for ( QgsNetworkStrategy *strategy : mStrategies )
              {
                prop.push_back( strategy->cost( distance, feature ) );
              }

              if ( direction == Qgis::NetworkEdgeDirection::Forward || direction == Qgis::NetworkEdgeDirection::Both )
              {
                Q_NOWARN_DEPRECATED_PUSH
                builder->addEdge( pt1idx, arcPt1, pt2idx, arcPt2, prop );
                Q_NOWARN_DEPRECATED_POP
              }
              if ( direction == Qgis::NetworkEdgeDirection::Backward || direction == Qgis::NetworkEdgeDirection::Both )
              {
                Q_NOWARN_DEPRECATED_PUSH
                builder->addEdge( pt2idx, arcPt2, pt1idx, arcPt1, prop );
                Q_NOWARN_DEPRECATED_POP
              }
            }
            pt1idx = pt2idx;
            arcPt1 = arcPt2;
            isFirstPoint = false;
          }
        }
        pt1 = pt2;
        isFirstPoint = false;
      }
    }
    if ( feedback )
    {
      feedback->setProgress( 100.0 * static_cast<double>( ++step ) / static_cast<double>( featureCount ) );
    }
  }
}

void QgsVectorLayerDirector::makeGraphRetainGeometry( QgsGraphBuilderInterface *builder, const QVector<QgsPointXY> &additionalPoints, QVector<QgsPointXY> &snappedPoints, QgsFeedback *feedback ) const
{
  long long featureCount = mSource->featureCount() * 2;
  qsizetype step = 0;

  // clear existing snapped points list, and resize to length of provided additional points
  snappedPoints = QVector<QgsPointXY>( additionalPoints.size(), QgsPointXY( 0.0, 0.0 ) );
  // tie points = snapped location of specified additional points to network lines
  QVector<CurveTiePointInfo> additionalTiePoints( additionalPoints.size() );
  for ( qsizetype i = 0; i < additionalPoints.size(); ++i )
  {
    additionalTiePoints[i].additionalPointId = i;
  }

  // candidate graph vertices from incoming curve features
  // the actual graph vertices will be curve start / end points, OR places where interior
  // vertices are exactly coincident (touching) for multiple features
  QVector<QgsPointXY> candidateVertices;
  QVector<int> candidateTouchCount;
  QVector<bool> candidateIsEndpoint;

  // spatial index for candidate vertices
  std::unique_ptr<SpatialIndex::IStorageManager> candidateStorage( StorageManager::createNewMemoryStorageManager() );
  std::unique_ptr<SpatialIndex::ISpatialIndex> candidateRTree = createVertexSpatialIndex( *candidateStorage );

  const double tolerance = std::max( builder->topologyTolerance(), 1e-10 );
  auto findCandidateWithinTolerance = [&candidateRTree, tolerance]( const QgsPointXY &point ) -> qsizetype { return findClosestVertex( point, candidateRTree.get(), tolerance ); };
  auto addVertexCandidate = [&findCandidateWithinTolerance, &candidateVertices, &candidateRTree, &candidateTouchCount, &candidateIsEndpoint]( const QgsPointXY &pt, bool isEndpoint ) -> qsizetype {
    qsizetype candidateId = findCandidateWithinTolerance( pt );
    if ( candidateId == -1 )
    {
      // no existing candidate at this point, so register a new candidate
      candidateId = candidateVertices.size();
      double coords[] = { pt.x(), pt.y() };
      candidateRTree->insertData( 0, nullptr, SpatialIndex::Point( coords, 2 ), candidateId );
      candidateVertices.push_back( pt );
      candidateTouchCount.push_back( 1 );
      candidateIsEndpoint.push_back( isEndpoint );
    }
    else
    {
      // we have already encountered a candidate vertex at this same point, so increase the number
      // of touches for that candidate
      candidateTouchCount[candidateId] += 1;
      if ( isEndpoint )
      {
        // upgrade existing candidate to an endpoint
        candidateIsEndpoint[candidateId] = true;
      }
    }
    return candidateId;
  };

  auto extractParts = []( const QgsGeometry &geom ) -> std::vector<std::pair<int, const QgsCurve *>> {
    std::vector<std::pair< int, const QgsCurve *>> parts;
    if ( geom.isNull() || QgsWkbTypes::geometryType( geom.wkbType() ) != Qgis::GeometryType::Line )
      return parts;

    for ( auto it = geom.constGet()->const_parts_begin(); it != geom.constGet()->const_parts_end(); ++it )
    {
      if ( const QgsCurve *curve = qgsgeometry_cast<const QgsCurve *>( *it ) )
      {
        parts.push_back( { it.partNumber(), curve } );
      }
    }
    return parts;
  };

  // first iteration - get all nodes from network, and snap additional points to network

  QgsFeatureRequest request;
  request.setNoAttributes();
  if ( builder->coordinateTransformationEnabled() )
  {
    // TODO FIX!!
    request.setDestinationCrs( builder->destinationCrs(), QgsProject::instance()->transformContext() );
  }

  QgsFeatureIterator fit = mSource->getFeatures( request );
  QgsFeature feature;
  while ( fit.nextFeature( feature ) )
  {
    if ( feedback && feedback->isCanceled() )
      return;
    if ( !feature.hasGeometry() )
      continue;

#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
    const QgsGeometry featureGeometry = feature.geometry();
#else
    // GEOS < 3.15 does not support curved geometries, so force segmentize
    QgsGeometry featureGeometry = feature.geometry();
    if ( featureGeometry.constGet()->hasCurvedSegments() )
    {
      featureGeometry = QgsGeometry( featureGeometry.constGet()->segmentize() );
    }
#endif
    const std::vector<std::pair< int, const QgsCurve *> > parts = extractParts( featureGeometry );
    for ( const std::pair< int, const QgsCurve *> &curveWithId : parts )
    {
      const QgsCurve *curve = curveWithId.second;
      const int curveSize = curve->numPoints();
      if ( curveSize < 2 )
        continue;

      QgsVertexId vid;
      QgsPoint pt;
      while ( curve->nextVertex( vid, pt ) )
      {
        const bool isEndpoint = ( vid.vertex == 0 || vid.vertex == curveSize - 1 );
        addVertexCandidate( QgsPointXY( pt ), isEndpoint );
      }

      if ( !additionalPoints.isEmpty() )
      {
        // try to snap additional points to this curve
        QgsGeos geos( curve );
        geos.prepareGeometry();

        // geos calculates curve lengths slightly differently to QGIS, which means lineLocatePoint results have
        // tiny differences. We scale the whole lineLocatePoint as a result to get the points precisely snapped
        // to the QGIS curve
        const double totalLength = curve->length();
        const double geosLength = geos.length();
        const double scaleToArc = geosLength > 0.0 ? ( totalLength / geosLength ) : 0.0;

        for ( qsizetype i = 0; i < additionalPoints.size(); ++i )
        {
          const QgsPointXY &additionalPoint = additionalPoints.at( i );
          // a bit annoying, there's no GEOS method to directly find closest point using x/y, so we have to construct
          // a geometry just for this...
          const QgsGeometry additionalPointGeom = QgsGeometry::fromPointXY( additionalPoint );
          const std::unique_ptr<QgsAbstractGeometry> closestPoint = geos.closestPoint( additionalPointGeom );
          if ( const QgsPoint *point = qgsgeometry_cast< const QgsPoint * >( closestPoint.get() ) )
          {
            if ( !point->isEmpty() )
            {
              const QgsPointXY snappedPoint = QgsPointXY( *point );
              const double sqrDist = additionalPoint.sqrDist( snappedPoint );
              if ( sqrDist < additionalTiePoints[i].sqrDist )
              {
                // this curve is a closer match for the tie point then we've found so far
                additionalTiePoints[i].sqrDist = sqrDist;
                additionalTiePoints[i].tiedPoint = snappedPoint;
                additionalTiePoints[i].networkFeatureId = feature.id();
                additionalTiePoints[i].partId = curveWithId.first;
                additionalTiePoints[i].distanceAlongCurve = std::clamp( geos.lineLocatePoint( *point ) * scaleToArc, 0.0, totalLength );
              }
            }
          }
        }
      }
    }
    if ( feedback )
      feedback->setProgress( 100.0 * static_cast<double>( ++step ) / static_cast<double>( featureCount ) );
  }

  // ok, so now we have a complete collection of all unique vertices (within desired tolerance) from the source, along with their properties
  // (if they are an endpoint and the number of touches we found)
  // next step is to filter these to only those we want as actual graph vertices, ie endpoints, those with multiple touches, or snapped tie points
  QVector<QgsPointXY> graphVertices;
  std::unique_ptr<SpatialIndex::IStorageManager> graphVertexStorage( StorageManager::createNewMemoryStorageManager() );
  std::unique_ptr<SpatialIndex::ISpatialIndex> graphVertexRTree = createVertexSpatialIndex( *graphVertexStorage );

  constexpr double TIE_POINT_EPSILON = 1e-10;
  auto findGraphVertex = [&graphVertexRTree]( const QgsPointXY &pt ) -> qsizetype { return findClosestVertex( pt, graphVertexRTree.get(), TIE_POINT_EPSILON ); };
  auto addGraphVertex = [&findGraphVertex, &graphVertices, &graphVertexRTree]( const QgsPointXY &pt ) -> qsizetype {
    qsizetype vertexIndex = findGraphVertex( pt );
    if ( vertexIndex == -1 )
    {
      // expected, the vertices should be unique at this stage
      vertexIndex = graphVertices.size();
      double coords[] = { pt.x(), pt.y() };
      graphVertexRTree->insertData( 0, nullptr, SpatialIndex::Point( coords, 2 ), vertexIndex );
      graphVertices.push_back( pt );
    }
    return vertexIndex;
  };

  for ( qsizetype c = 0; c < candidateVertices.size(); ++c )
  {
    // filter to only endpoints and multiple touches
    if ( candidateIsEndpoint[c] || candidateTouchCount[c] > 1 )
    {
      addGraphVertex( candidateVertices[c] );
    }
  }
  // now add tie points as graph vertices
  QHash<std::pair<QgsFeatureId, int>, QVector<CurveTiePointInfo>> tiePointsByPart;
  for ( qsizetype i = 0; i < additionalTiePoints.size(); ++i )
  {
    CurveTiePointInfo &info = additionalTiePoints[i];
    if ( info.networkFeatureId < 0 ) // we could not snap this tie point to a feature, ignore it
      continue;

    info.graphVertexIndex = addGraphVertex( info.tiedPoint );
    info.tiedPoint = graphVertices.at( info.graphVertexIndex );
    snappedPoints[i] = info.tiedPoint;
    tiePointsByPart[{ info.networkFeatureId, info.partId }].push_back( info );
  }

  // start building the graph by populating with the vertices
  for ( qsizetype v = 0; v < graphVertices.size(); ++v )
  {
    builder->addVertex( v, graphVertices.at( v ) );
  }

  mVertexSources.clear();
  mVertexSources.resize( graphVertices.size() );

  // second iteration to build graph edges
  request.setSubsetOfAttributes( requiredAttributes() );
  fit = mSource->getFeatures( request );
  while ( fit.nextFeature( feature ) )
  {
    if ( feedback && feedback->isCanceled() )
      return;

    const QgsFeatureId fid = feature.id();
    const Qgis::NetworkEdgeDirection direction = directionForFeature( feature );

#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
    const QgsGeometry featureGeometry = feature.geometry();
#else
    // GEOS < 3.15 does not support curved geometries, so force segmentize
    QgsGeometry featureGeometry = feature.geometry();
    if ( featureGeometry.constGet()->hasCurvedSegments() )
    {
      featureGeometry = QgsGeometry( featureGeometry.constGet()->segmentize() );
    }
#endif

    const std::vector<std::pair<int, const QgsCurve *>> parts = extractParts( featureGeometry );

    for ( const std::pair<int, const QgsCurve *> &curveWithPartId : parts )
    {
      const QgsCurve *curve = curveWithPartId.second;
      const int partId = curveWithPartId.first;
      const double totalLength = curve->length();
      if ( curve->numPoints() < 2 )
        continue;


      const QgsPointXY curveStartPt( curve->startPoint() );
      const QgsPointXY curveEndPt( curve->endPoint() );
      const qsizetype startVertexIndex = findClosestVertex( curveStartPt, graphVertexRTree.get(), tolerance );
      const qsizetype endVertexIndex = findClosestVertex( curveEndPt, graphVertexRTree.get(), tolerance );
      if ( startVertexIndex < 0 || endVertexIndex < 0 )
        continue;

      // work out if we need to split up this curve, and what distances we should do that at (sorted!)
      QVector<std::pair<double, qsizetype>> splitDistances;
      splitDistances.push_back( { 0.0, startVertexIndex } );
      splitDistances.push_back( { totalLength, endVertexIndex } );

      // we have to split this curve up if any graph vertex is found that is within the desired tolerance of the edge
      QgsGeos curveGeos( curve ); // no need to prepare, lineLocatePoint does not benefit from this

      // geos calculates curve lengths slightly differently to QGIS, which means lineLocatePoint results have
      // tiny differences. We scale the whole lineLocatePoint as a result to get the points precisely snapped
      // to the QGIS curve
      const double geosLength = curveGeos.length();
      const double scaleToArc = geosLength > 0.0 ? ( totalLength / geosLength ) : 0.0;
      QgsVertexId vid;
      QgsPoint pt;
      const int numPts = curve->numPoints();
      while ( curve->nextVertex( vid, pt ) )
      {
        // skip first/last vertex
        if ( vid.vertex > 0 && vid.vertex < numPts - 1 )
        {
          const qsizetype junctionIdx = findClosestVertex( QgsPointXY( pt ), graphVertexRTree.get(), tolerance );
          if ( junctionIdx != -1 )
          {
            const QgsPointXY junctionPt = graphVertices.at( junctionIdx );
            if ( junctionPt.compare( curveStartPt, TIE_POINT_EPSILON ) )
              splitDistances.push_back( { 0.0, startVertexIndex } );
            else if ( junctionPt.compare( curveEndPt, TIE_POINT_EPSILON ) )
              splitDistances.push_back( { totalLength, endVertexIndex } );
            else
              splitDistances.push_back( { std::clamp( curveGeos.lineLocatePoint( junctionPt.x(), junctionPt.y() ) * scaleToArc, 0.0, totalLength ), junctionIdx } );
          }
        }
      }

      // there may also be additionalPoints snapped onto this feature, at locations which do not coincide with its vertices.
      // these also must result in a split of the curve
      const QVector<CurveTiePointInfo> partTiePoints = tiePointsByPart.value( { fid, partId } );
      for ( const CurveTiePointInfo &tie : partTiePoints )
      {
        if ( tie.tiedPoint.compare( curveStartPt, TIE_POINT_EPSILON ) )
          splitDistances.push_back( { 0.0, tie.graphVertexIndex } );
        else if ( tie.tiedPoint.compare( curveEndPt, TIE_POINT_EPSILON ) )
          splitDistances.push_back( { totalLength, tie.graphVertexIndex } );
        else
          splitDistances.push_back( { std::clamp( tie.distanceAlongCurve, 0.0, totalLength ), tie.graphVertexIndex } );
      }

      // sort, then remove any split distances which are too close to each other
      std::sort( splitDistances.begin(), splitDistances.end(), []( const auto &a, const auto &b ) { return a.first < b.first; } );
      QVector<std::pair<double, qsizetype>> uniqueDistances;
      uniqueDistances.reserve( splitDistances.size() );
      double previousDistance = 0;
      for ( const std::pair< double, qsizetype > &splitDistance : splitDistances )
      {
        const double d = splitDistance.first;
        const qsizetype vertexIndex = splitDistance.second;
        if ( uniqueDistances.isEmpty() || ( d - previousDistance ) > TIE_POINT_EPSILON )
        {
          uniqueDistances.push_back( { d, vertexIndex } );
        }
        else if ( qgsDoubleNear( d, totalLength, TIE_POINT_EPSILON ) )
        {
          // if the final split is within tolerance of the curve end, snap the last split point to exact totalLength
          uniqueDistances.last() = { totalLength, vertexIndex };
        }
        previousDistance = d;
      }
      if ( uniqueDistances.size() < 2 ) // skip lines too small compared to tolerance
        continue;

      // do the actual splits
      for ( qsizetype s = 0; s < uniqueDistances.size() - 1; ++s )
      {
        const double d1 = uniqueDistances[s].first;
        const double d2 = uniqueDistances[s + 1].first;
        const qsizetype fromVertexIndex = uniqueDistances[s].second;
        const qsizetype toVertexIndex = uniqueDistances[s + 1].second;
        if ( fromVertexIndex == toVertexIndex )
          continue;

        std::unique_ptr<QgsCurve> subCurve( curve->curveSubstring( d1, d2 ) );
        if ( !subCurve || subCurve->isEmpty() )
          continue;

        if ( fromVertexIndex < 0 || toVertexIndex < 0 )
        {
          // this can happen -- geos linelocatepoint might return slightly different lengths along the line
          // compared to the total line length, just ignore these as we'll be snapping to the end of the line anyway
          continue;
        }

        const VertexSourceInfo sourceInfo { fid, partId };
        for ( qsizetype vertexIndex : { fromVertexIndex, toVertexIndex } )
        {
          std::vector<VertexSourceInfo> &sourceList = mVertexSources[vertexIndex];
          if ( std::find( sourceList.begin(), sourceList.end(), sourceInfo ) == sourceList.end() )
          {
            sourceList.push_back( sourceInfo );
          }
        }

        const QgsGeometry forwardEdgeGeom( subCurve->clone() );
        double distance = 0;
        try
        {
          distance = builder->distanceArea()->measureLength( forwardEdgeGeom );
        }
        catch ( QgsCsException & )
        {
          QgsDebugError( u"An error occurred while calculating length"_s );
        }

        QVector<QVariant> prop;
        prop.reserve( mStrategies.size() );
        for ( QgsNetworkStrategy *strategy : mStrategies )
        {
          prop.push_back( strategy->cost( distance, feature ) );
        }

        if ( direction == Qgis::NetworkEdgeDirection::Forward || direction == Qgis::NetworkEdgeDirection::Both )
        {
          builder->addEdge( fromVertexIndex, toVertexIndex, prop, forwardEdgeGeom );
        }
        if ( direction == Qgis::NetworkEdgeDirection::Backward || direction == Qgis::NetworkEdgeDirection::Both )
        {
          const QgsGeometry backwardGeom( subCurve->reversed() );
          builder->addEdge( toVertexIndex, fromVertexIndex, prop, backwardGeom );
        }
      }
    }

    if ( feedback )
    {
      feedback->setProgress( 100.0 * static_cast<double>( ++step ) / static_cast<double>( featureCount ) );
    }
  }
}
