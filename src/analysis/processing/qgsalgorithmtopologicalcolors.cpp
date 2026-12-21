/***************************************************************************
                         qgsalgorithmtopologicalcolors.h
                         ---------------------
    begin                : December 2026
    copyright            : (C) 2026 by Nyall Dawson
    email                : nyall dot dawson at gmail dot com
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qgsalgorithmtopologicalcolors.h"

#include "qgsacademicreference.h"
#include "qgsgeos.h"
#include "qgsgraph.h"
#include "qgsgraphanalyzer.h"
#include "qgsspatialindex.h"

#include <QString>

using namespace Qt::StringLiterals;

///@cond PRIVATE

QString QgsTopologicalColoringAlgorithm::name() const
{
  return u"topologicalcoloring"_s;
}

QString QgsTopologicalColoringAlgorithm::displayName() const
{
  return QObject::tr( "Topological coloring" );
}

QStringList QgsTopologicalColoringAlgorithm::tags() const
{
  return QObject::tr( "topocolor,colors,graph,adjacent,assign" ).split( ',' );
}

QString QgsTopologicalColoringAlgorithm::group() const
{
  return QObject::tr( "Cartography" );
}

QString QgsTopologicalColoringAlgorithm::groupId() const
{
  return u"cartography"_s;
}

QString QgsTopologicalColoringAlgorithm::shortDescription() const
{
  return QObject::tr( "Assigns a color index to polygon features, so no adjacent polygons share the same color index." );
}

QString QgsTopologicalColoringAlgorithm::shortHelpString() const
{
  return QObject::tr(
    "This algorithm assigns a color index to polygon features in such a way that "
    "no adjacent polygons share the same color index, whilst minimizing the number of colors required. "
    "The DSATUR algorithm is used to assign colors in an optimal way (Brélaz 1979).\n\n"
    "An optional minimum distance between features assigned the same color can be set to prevent nearby "
    "(but non-touching) features from being assigned equal colors.\n\n"
    "The algorithm allows choice of method to use when assigning colors. "
    "The default method attempts to assign colors so that the count of features assigned "
    "to each individual color index is balanced.\n\n"
    "The 'by assigned area' mode instead assigns colors so that the total area of features "
    "assigned to each color is balanced. This mode can be useful to help avoid large features "
    "resulting in one of the colors appearing more dominant on a colored map.\n\n"
    "The 'by distance between colors' mode will assign colors in order to maximize the distance "
    "between features of the same color. This mode helps to create a more uniform distribution of colors across a map.\n\n"
    "A minimum number of colors can be specified if desired. The color index is saved to a new attribute named color_id."
  );
}

QList<QgsAcademicReference> QgsTopologicalColoringAlgorithm::academicReferences() const
{
  const QgsAcademicReference ref
    = QgsAcademicReference::createJournalArticle( { u"Brélaz, D."_s }, 1979, u"New methods to color the vertices of a graph."_s, u"Communications of the ACM"_s, u"22"_s, u"Issue 4"_s, u"251-256"_s );
  return { ref };
}

void QgsTopologicalColoringAlgorithm::initAlgorithm( const QVariantMap & )
{
  addParameter( new QgsProcessingParameterFeatureSource( u"INPUT"_s, QObject::tr( "Input layer" ), QList<int>() << static_cast<int>( Qgis::ProcessingSourceType::VectorPolygon ) ) );

  auto minColorsParam = std::make_unique<QgsProcessingParameterNumber>( u"MIN_COLORS"_s, QObject::tr( "Minimum number of color" ), Qgis::ProcessingNumberParameterType::Integer, 4, false, 1, 1000 );
  minColorsParam->setHelp( QObject::tr( "The minimum number of colors to assign." ) );
  addParameter( minColorsParam.release() );

  auto minDistanceParam = std::make_unique<QgsProcessingParameterDistance>( u"MIN_DISTANCE"_s, QObject::tr( "Minimum distance between features" ), 0, u"INPUT"_s, false, 0 );
  minDistanceParam->setHelp( QObject::tr( "Prevent nearby (but non-touching) features from being assigned equal colors." ) );
  addParameter( minDistanceParam.release() );

  auto balanceParam = std::make_unique<
    QgsProcessingParameterEnum>( u"BALANCE"_s, QObject::tr( "Balance color assignment" ), QStringList() << QObject::tr( "By feature count" ) << QObject::tr( "By assigned area" ) << QObject::tr( "By distance between colors" ), false, 0 );
  balanceParam->setHelp( u"%1\n%2\n\n%3\n%4\n\n%5\n%6"_s.arg(
    QObject::tr( "By feature count:" ),
    QObject::tr( "Attempts to assign colors so that the count of features assigned to each individual color index is balanced." ),
    QObject::tr( "By assigned area:" ),
    QObject::tr(
      "Assigns colors so that the total area of features assigned to each color is balanced. This mode can be useful to help avoid large features resulting in one of the colors appearing more "
      "dominant on a colored map."
    ),
    QObject::tr( "By distance between colors:" ),
    QObject::tr( "Assigns colors in order to maximize the distance between features of the same color. This mode helps to create a more uniform distribution of colors across a map." )
  ) );
  addParameter( balanceParam.release() );

  addParameter( new QgsProcessingParameterFeatureSink( u"OUTPUT"_s, QObject::tr( "Colored" ), Qgis::ProcessingSourceType::VectorPolygon ) );
}

QgsTopologicalColoringAlgorithm *QgsTopologicalColoringAlgorithm::createInstance() const
{
  return new QgsTopologicalColoringAlgorithm();
}

QVariantMap QgsTopologicalColoringAlgorithm::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  std::unique_ptr<QgsProcessingFeatureSource> input( parameterAsSource( parameters, u"INPUT"_s, context ) );
  if ( !input )
    throw QgsProcessingException( invalidSourceError( parameters, u"INPUT"_s ) );

  const int minColors = parameterAsInt( parameters, u"MIN_COLORS"_s, context );
  const int balanceBy = parameterAsEnum( parameters, u"BALANCE"_s, context );
  const double minDistance = parameterAsDouble( parameters, u"MIN_DISTANCE"_s, context );

  QgsFields newFields;
  newFields.append( QgsField( u"color_id"_s, QMetaType::Type::Int ) );
  const QgsFields outFields = QgsProcessingUtils::combineFields( input->fields(), newFields );

  QString dest;
  std::unique_ptr<QgsFeatureSink> sink( parameterAsSink( parameters, u"OUTPUT"_s, context, dest, outFields, input->wkbType(), input->sourceCrs() ) );
  if ( parameters.value( u"OUTPUT"_s ).isValid() && !sink )
    throw QgsProcessingException( invalidSinkError( parameters, u"OUTPUT"_s ) );

  const double step = input->featureCount() > 0 ? 100.0 / input->featureCount() : 1;
  QHash< QgsFeatureId, QgsFeature > features;
  QVector< QgsFeature > featuresWithoutGeom;
  QgsFeature feat;
  long long i = 0;
  QgsFeatureIterator it = input->getFeatures();
  while ( it.nextFeature( feat ) )
  {
    i++;
    if ( feedback->isCanceled() )
    {
      break;
    }

    feedback->setProgress( i * step );
    if ( feat.hasGeometry() )
    {
      features[feat.id()] = feat;
    }
    else
    {
      featuresWithoutGeom.append( feat );
    }
  }

  feedback->pushInfo( QObject::tr( "Calculating adjacency graph" ) );
  QHash< QgsFeatureId, qsizetype > featureIdToVertexId;
  QgsGraph graph = computeGraph( features, feedback, minDistance, featureIdToVertexId );

  int maxColors = 0;
  const QgsGraphAnalyzer::BalanceMode balanceMode = static_cast< QgsGraphAnalyzer::BalanceMode >( balanceBy );
  feedback->pushInfo( QObject::tr( "Assigning colors" ) );
  const QVector< int > vertexColors = QgsGraphAnalyzer::assignVertexColors( &graph, balanceMode, minColors, 0, &maxColors, feedback );

  QVariantMap outputs;
  if ( sink )
  {
    outputs.insert( u"OUTPUT"_s, dest );
  }

  if ( vertexColors.empty() )
  {
    //canceled
    return outputs;
  }

  feedback->pushInfo( QObject::tr( "%1 colors required" ).arg( maxColors ) );

  i = 0;
  for ( auto it = features.constBegin(); it != features.constEnd(); ++it )
  {
    if ( feedback->isCanceled() )
    {
      break;
    }

    QgsFeature outputFeature = it.value();
    QgsAttributes attributes = outputFeature.attributes();
    auto vertexIt = featureIdToVertexId.constFind( it.key() );
    if ( vertexIt != featureIdToVertexId.constEnd() )
    {
      const qsizetype vertexId = vertexIt.value();
      const int colorIndex = vertexColors[vertexId];
      if ( colorIndex >= 0 )
      {
        attributes.append( colorIndex + 1 );
      }
      else
      {
        attributes.append( QVariant() );
      }
    }
    else
    {
      attributes.append( QVariant() );
    }
    outputFeature.setAttributes( attributes );

    if ( !sink->addFeature( outputFeature, QgsFeatureSink::FastInsert ) )
    {
      throw QgsProcessingException( writeFeatureError( sink.get(), parameters, QString() ) );
    }
    feedback->featureAddedToSink( u"OUTPUT"_s );
    i += 1;
    feedback->setProgress( i * step );
  }

  for ( const QgsFeature &feature : std::as_const( featuresWithoutGeom ) )
  {
    QgsFeature outputFeature = feature;
    QgsAttributes attributes = outputFeature.attributes();
    attributes.append( QVariant() );
    outputFeature.setAttributes( attributes );
    if ( !sink->addFeature( outputFeature, QgsFeatureSink::FastInsert ) )
    {
      throw QgsProcessingException( writeFeatureError( sink.get(), parameters, QString() ) );
    }
    feedback->featureAddedToSink( u"OUTPUT"_s );
  }

  sink->finalize();
  feedback->featureSinkFinalized( u"OUTPUT"_s );
  return outputs;
}

QgsGraph QgsTopologicalColoringAlgorithm::computeGraph(
  const QHash< QgsFeatureId, QgsFeature > &features, QgsProcessingFeedback *feedback, double minDistance, QHash< QgsFeatureId, qsizetype > &featureIdToVertexId
)
{
  QgsGraph graph;

  QgsSpatialIndex index;
  // add graph vertices, build spatial index
  featureIdToVertexId.clear();
  featureIdToVertexId.reserve( features.size() );
  for ( auto it = features.constBegin(); it != features.constEnd(); ++it )
  {
    if ( feedback->isCanceled() )
      break;

    const QgsPointXY centroid = it.value().geometry().centroid().asPoint();
    const qsizetype vertexId = graph.addVertex( centroid, { it.value().geometry().area() } );
    featureIdToVertexId[it.key()] = vertexId;
  }

  // add graph edges
  const double step = features.size() > 0 ? 100.0 / features.size() : 1;
  long long i = 0;

  for ( auto it = features.constBegin(); it != features.constEnd(); ++it )
  {
    if ( feedback->isCanceled() )
      break;

    QgsFeature feature = it.value();
    const QgsGeometry geom = feature.geometry();

    QgsGeos geos( geom.constGet() );
    geos.prepareGeometry();

    const qsizetype vertexId = featureIdToVertexId[it.key()];
    QgsRectangle featureBounds = geom.boundingBox();
    // grow bounds a little so we get touching features
    featureBounds.grow( featureBounds.width() * 0.01 + minDistance );
    const QList<QgsFeatureId> intersectionCandidates = index.intersects( featureBounds );
    for ( const QgsFeatureId otherFid : intersectionCandidates )
    {
      const QgsFeature &otherFeature = features[otherFid];
      const QgsGeometry otherGeometry = otherFeature.geometry();
      const bool isAdajacent = ( qgsDoubleNear( minDistance, 0 ) && geos.intersects( otherGeometry.constGet() ) )
                               || ( !qgsDoubleNear( minDistance, 0 ) && geos.distanceWithin( otherGeometry.constGet(), minDistance ) );
      if ( isAdajacent )
      {
        const qsizetype otherVertexId = featureIdToVertexId[otherFid];
        graph.addEdge( vertexId, otherVertexId, {} );
        graph.addEdge( otherVertexId, vertexId, {} );
      }
    }

    index.addFeature( feature );

    i += 1;
    feedback->setProgress( i * step );
  }

  return graph;
}


///@endcond
