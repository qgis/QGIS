/***************************************************************************
                         qgsalgorithmvalidatenetwork.cpp
                         -------------------------------
    begin                : January 2026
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

#include "qgsalgorithmvalidatenetwork.h"

#include "qgis.h"
#include "qgsapplication.h"
#include "qgsgraph.h"
#include "qgsgraphbuilder.h"
#include "qgslinestring.h"
#include "qgsprocessingoutputs.h"
#include "qgsspatialindexkdbush.h"
#include "qgsvectorlayerdirector.h"

#include <QString>

using namespace Qt::StringLiterals;

///@cond PRIVATE

QString QgsValidateNetworkAlgorithm::name() const
{
  return u"validatenetwork"_s;
}

QString QgsValidateNetworkAlgorithm::displayName() const
{
  return QObject::tr( "Validate network" );
}

QStringList QgsValidateNetworkAlgorithm::tags() const
{
  return QObject::tr( "topological,topology,check,graph,shortest,path" ).split( ',' );
}

QString QgsValidateNetworkAlgorithm::group() const
{
  return QObject::tr( "Network analysis" );
}

QString QgsValidateNetworkAlgorithm::groupId() const
{
  return u"networkanalysis"_s;
}

QIcon QgsValidateNetworkAlgorithm::icon() const
{
  return QgsApplication::getThemeIcon( u"/algorithms/mAlgorithmNetworkAnalysis.svg"_s );
}

QString QgsValidateNetworkAlgorithm::svgIconPath() const
{
  return QgsApplication::iconPath( u"/algorithms/mAlgorithmNetworkAnalysis.svg"_s );
}

QString QgsValidateNetworkAlgorithm::shortDescription() const
{
  return QObject::tr( "Validates a network line layer, identifying data and topology errors that may affect network analysis tools." );
}

QString QgsValidateNetworkAlgorithm::shortHelpString() const
{
  return QObject::tr(
    "This algorithm analyzes a network vector layer to identify data and topology errors "
    "that may affect network analysis tools (like shortest path).\n\n"
    "Optional checks include:\n\n"
    "1. Validating the 'Direction' field to ensure all direction field values in the input layer "
    "match the configured forward/backward/both values. Errors will be reported if the direction field "
    "value is non-null and does not match one of the configured values.\n"
    "2. Checking node-to-node separation. This check identifies nodes from the network graph that "
    "are closer to other nodes than the specified tolerance distance. This often indicates missed "
    "snaps or short segments in the input layer. In the case that a node violates this condition with multiple other "
    "nodes, only the closest violation will be reported.\n"
    "3. Checking node-to-segment separation: This check identifies nodes that are closer to a line "
    "segment (e.g. a graph edge) than the specified tolerance distance, without being connected to it. In the case "
    "that a node violates this condition with multiple other edges, only the closest violation will be reported.\n\n"
    "Topology checks (node-to-node and node-to-segment) can optionally be restricted to only evaluate nodes that are topological dead-ends (connected to only one other distinct node). This is useful "
    "for specifically targeting dangles or undershoots.\n\n"
    "Two layers are output by this algorithm:\n"
    "1. An output containing features from the original network layer which failed the direction validation checks.\n"
    "2. An output representing the problematic node locations with a 'error' field explaining the error. This is "
    "a line layer, where the output features join the problematic node to the node or "
    "segment which failed the tolerance checks."
  );
}

QgsValidateNetworkAlgorithm *QgsValidateNetworkAlgorithm::createInstance() const
{
  return new QgsValidateNetworkAlgorithm();
}

void QgsValidateNetworkAlgorithm::initAlgorithm( const QVariantMap & )
{
  addParameter( new QgsProcessingParameterFeatureSource( u"INPUT"_s, QObject::tr( "Vector layer representing network" ), QList<int>() << static_cast<int>( Qgis::ProcessingSourceType::VectorLine ) ) );

  auto separationNodeNodeParam = std::make_unique<QgsProcessingParameterDistance>( u"TOLERANCE_NODE_NODE"_s, QObject::tr( "Minimum separation between nodes" ), QVariant(), u"INPUT"_s, true );
  separationNodeNodeParam->setFlags( separationNodeNodeParam->flags() | Qgis::ProcessingParameterFlag::Optional );
  separationNodeNodeParam->setHelp(
    QObject::tr(
      "The minimum allowed distance between two distinct graph nodes.\n\n"
      "Nodes closer than this distance (but not identical) will be flagged as errors.\n\n"
      "Leave empty to disable this check."
    )
  );
  addParameter( separationNodeNodeParam.release() );

  auto separationNodeSegmentParam
    = std::make_unique<QgsProcessingParameterDistance>( u"TOLERANCE_NODE_SEGMENT"_s, QObject::tr( "Minimum separation between nodes and non-noded segments" ), QVariant(), u"INPUT"_s, true );
  separationNodeSegmentParam->setFlags( separationNodeSegmentParam->flags() | Qgis::ProcessingParameterFlag::Optional );
  separationNodeSegmentParam->setHelp(
    QObject::tr(
      "The minimum allowed distance between a graph node and a graph edge (segment) "
      "that is not connected to the node.\n\n"
      "Nodes closer to a segment than this distance "
      "will be flagged. Leave empty to disable this check."
    )
  );
  addParameter( separationNodeSegmentParam.release() );

  auto endpointsOnlyParam = std::make_unique<QgsProcessingParameterBoolean>( u"ENDPOINTS_ONLY"_s, QObject::tr( "Only check for errors at end points" ), false );
  endpointsOnlyParam->setHelp(
    QObject::tr( "If checked, topology checks (node-to-node and node-to-segment) will only be evaluated for nodes that are topological dead-ends (connected to only one other distinct node)." )
  );
  addParameter( endpointsOnlyParam.release() );

  auto directionField
    = std::make_unique<QgsProcessingParameterField>( u"DIRECTION_FIELD"_s, QObject::tr( "Direction field" ), QVariant(), u"INPUT"_s, Qgis::ProcessingFieldParameterDataType::Any, false, true );
  directionField->setHelp( QObject::tr( "The attribute field specifying the direction of traffic flow for each segment." ) );
  addParameter( directionField.release() );

  auto forwardValue = std::make_unique<QgsProcessingParameterString>( u"VALUE_FORWARD"_s, QObject::tr( "Value for forward direction" ), QVariant(), false, true );
  forwardValue->setHelp( QObject::tr( "The string value in the direction field that indicates one-way traffic in the digitized direction." ) );
  addParameter( forwardValue.release() );

  auto backwardValue = std::make_unique<QgsProcessingParameterString>( u"VALUE_BACKWARD"_s, QObject::tr( "Value for backward direction" ), QVariant(), false, true );
  backwardValue->setHelp( QObject::tr( "The string value in the direction field that indicates one-way traffic opposite to the digitized direction." ) );
  addParameter( backwardValue.release() );

  auto bothValue = std::make_unique<QgsProcessingParameterString>( u"VALUE_BOTH"_s, QObject::tr( "Value for both directions" ), QVariant(), false, true );
  bothValue->setHelp( QObject::tr( "The string value in the direction field that indicates two-way traffic." ) );
  addParameter( bothValue.release() );

  std::unique_ptr<QgsProcessingParameterNumber> tolerance = std::make_unique<QgsProcessingParameterDistance>( u"TOLERANCE"_s, QObject::tr( "Topology tolerance" ), 0, u"INPUT"_s, false, 0 );
  tolerance->setHelp( QObject::tr( "Two lines with nodes closer than the specified tolerance are considered connected" ) );
  tolerance->setFlags( tolerance->flags() | Qgis::ProcessingParameterFlag::Advanced );
  addParameter( tolerance.release() );

  auto invalidNetworkOutput
    = std::make_unique< QgsProcessingParameterFeatureSink >( u"OUTPUT_INVALID_NETWORK"_s, QObject::tr( "Invalid network features" ), Qgis::ProcessingSourceType::VectorLine, QVariant(), true, true );
  invalidNetworkOutput->setHelp(
    QObject::tr(
      "Output line layer containing geometries representing features from the network layer with validity errors.\n\n"
      "This output includes an attribute explaining why each feature is invalid."
    )
  );
  addParameter( invalidNetworkOutput.release() );

  addOutput( new QgsProcessingOutputNumber( u"COUNT_INVALID_NETWORK_FEATURES"_s, QObject::tr( "Count of invalid network features" ) ) );

  auto invalidNodeOutput
    = std::make_unique< QgsProcessingParameterFeatureSink >( u"OUTPUT_INVALID_NODES"_s, QObject::tr( "Invalid network nodes" ), Qgis::ProcessingSourceType::VectorLine, QVariant(), true, true );
  invalidNodeOutput->setHelp(
    QObject::tr(
      "Output line layer containing geometries representing nodes from the network layer with validity errors.\n\n"
      "This output includes an attribute explaining why each node is invalid."
    )
  );
  addParameter( invalidNodeOutput.release() );

  addOutput( new QgsProcessingOutputNumber( u"COUNT_INVALID_NODES"_s, QObject::tr( "Count of invalid network nodes" ) ) );
}

QVariantMap QgsValidateNetworkAlgorithm::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  std::unique_ptr<QgsFeatureSource> networkSource( parameterAsSource( parameters, u"INPUT"_s, context ) );
  if ( !networkSource )
    throw QgsProcessingException( invalidSourceError( parameters, u"INPUT"_s ) );

  const QString directionFieldName = parameterAsString( parameters, u"DIRECTION_FIELD"_s, context );
  const QString forwardValue = parameterAsString( parameters, u"VALUE_FORWARD"_s, context );
  const QString backwardValue = parameterAsString( parameters, u"VALUE_BACKWARD"_s, context );
  const QString bothValue = parameterAsString( parameters, u"VALUE_BOTH"_s, context );
  const double tolerance = parameterAsDouble( parameters, u"TOLERANCE"_s, context );

  const bool checkEndpointsOnly = parameterAsBoolean( parameters, u"ENDPOINTS_ONLY"_s, context );

  double toleranceNodeToNode = 0;
  bool checkNodeToNodeDistance = false;
  if ( parameters.value( u"TOLERANCE_NODE_NODE"_s ).isValid() )
  {
    toleranceNodeToNode = parameterAsDouble( parameters, u"TOLERANCE_NODE_NODE"_s, context );
    checkNodeToNodeDistance = ( toleranceNodeToNode > 0 );
  }

  double toleranceNodeToSegment = 0;
  bool checkNodeToSegmentDistance = false;
  if ( parameters.value( u"TOLERANCE_NODE_SEGMENT"_s ).isValid() )
  {
    toleranceNodeToSegment = parameterAsDouble( parameters, u"TOLERANCE_NODE_SEGMENT"_s, context );
    checkNodeToSegmentDistance = ( toleranceNodeToSegment > 0 );
  }

  QgsFields newNetworkErrorFields;
  newNetworkErrorFields.append( QgsField( u"error"_s, QMetaType::Type::QString ) );
  const QgsFields networkErrorFields = QgsProcessingUtils::combineFields( networkSource->fields(), newNetworkErrorFields );

  QString networkErrorDest;
  std::unique_ptr<QgsFeatureSink> networkErrorSink(
    parameterAsSink( parameters, u"OUTPUT_INVALID_NETWORK"_s, context, networkErrorDest, networkErrorFields, networkSource->wkbType(), networkSource->sourceCrs() )
  );

  QgsFields nodeErrorFields;
  nodeErrorFields.append( QgsField( u"error"_s, QMetaType::Type::QString ) );

  QString nodeErrorDest;
  std::unique_ptr<QgsFeatureSink> nodeErrorSink( parameterAsSink( parameters, u"OUTPUT_INVALID_NODES"_s, context, nodeErrorDest, nodeErrorFields, Qgis::WkbType::LineString, networkSource->sourceCrs() ) );

  QgsProcessingMultiStepFeedback multiFeedback( 4, feedback );
  multiFeedback.setStepWeights( { 10, 40, 10, 40 } );
  multiFeedback.setCurrentStep( 0 );

  QVariantMap outputs;
  if ( networkErrorSink )
    outputs.insert( u"OUTPUT_INVALID_NETWORK"_s, networkErrorDest );
  if ( nodeErrorSink )
    outputs.insert( u"OUTPUT_INVALID_NODES"_s, nodeErrorDest );

  // attribute validation
  int directionFieldIdx = -1;
  long long countInvalidFeatures = 0;
  if ( !directionFieldName.isEmpty() )
  {
    directionFieldIdx = networkSource->fields().lookupField( directionFieldName );
    if ( directionFieldIdx < 0 )
    {
      throw QgsProcessingException( QObject::tr( "Missing field %1 in input layer" ).arg( directionFieldName ) );
    }

    multiFeedback.pushInfo( QObject::tr( "Validating direction attributes…" ) );
    const long long count = networkSource->featureCount();
    long long current = 0;
    const double step = count > 0 ? 100.0 / static_cast< double >( count ) : 1;

    QgsFeatureIterator fit = networkSource->getFeatures();
    QgsFeature feature;
    while ( fit.nextFeature( feature ) )
    {
      if ( multiFeedback.isCanceled() )
        break;

      const QVariant val = feature.attribute( directionFieldIdx );
      if ( !QgsVariantUtils::isNull( val ) )
      {
        const QString directionValueString = val.toString();
        if ( directionValueString != forwardValue && directionValueString != backwardValue && directionValueString != bothValue )
        {
          if ( networkErrorSink )
          {
            QgsFeature outputFeature = feature;
            QgsAttributes outputFeatureAttrs = outputFeature.attributes();
            outputFeatureAttrs.append( QObject::tr( "Invalid direction value: '%1'" ).arg( directionValueString ) );
            outputFeature.setAttributes( outputFeatureAttrs );
            if ( !networkErrorSink->addFeature( outputFeature, QgsFeatureSink::FastInsert ) )
            {
              throw QgsProcessingException( writeFeatureError( networkErrorSink.get(), parameters, u"OUTPUT_INVALID_NETWORK"_s ) );
            }
            else
            {
              feedback->featureAddedToSink( u"OUTPUT_INVALID_NETWORK"_s );
            }
          }
          countInvalidFeatures++;
        }
      }

      current++;
      multiFeedback.setProgress( static_cast< double >( current ) * step );
    }

    if ( networkErrorSink )
    {
      networkErrorSink->finalize();
      feedback->featureSinkFinalized( u"OUTPUT_INVALID_NETWORK"_s );
    }
  }

  outputs.insert( u"COUNT_INVALID_NETWORK_FEATURES"_s, countInvalidFeatures );
  if ( countInvalidFeatures > 0 )
  {
    multiFeedback.reportError( QObject::tr( "Found %1 invalid network features" ).arg( countInvalidFeatures ) );
  }

  if ( !checkNodeToNodeDistance && !checkNodeToSegmentDistance )
  {
    // nothing more to do
    return outputs;
  }

  multiFeedback.pushInfo( QObject::tr( "Building graph for topology validation…" ) );
  multiFeedback.setCurrentStep( 1 );

  QgsVectorLayerDirector::DirectorParameters directorParameters( context.transformContext() );
  directorParameters.directionFieldId = directionFieldIdx;
  directorParameters.forwardDirectionValue = forwardValue;
  directorParameters.reverseDirectionValue = backwardValue;
  directorParameters.bothDirectionsValue = bothValue;
  directorParameters.defaultDirection = Qgis::NetworkEdgeDirection::Both;
  QgsVectorLayerDirector director( networkSource.get(), directorParameters );
  QgsGraphBuilder builder( networkSource->sourceCrs(), true, tolerance, context.ellipsoid() );

  QVector<QgsPointXY> snappedPoints;
  director.makeGraph( &builder, {}, snappedPoints, &multiFeedback );

  std::unique_ptr<QgsGraph> graph( builder.takeGraph() );

  if ( multiFeedback.isCanceled() )
    return outputs;

  multiFeedback.pushInfo( QObject::tr( "Indexing graph nodes and edges…" ) );
  multiFeedback.setCurrentStep( 2 );

  // better index choice for point node index -- we satisfy the requirements
  // of point geometries only, finalized once before reading
  QgsSpatialIndexKDBush nodeIndex;
  // standard QgsSpatialIndex for edges -- we can't use the faster KDBush index for these, as that is point only
  QgsSpatialIndex edgeIndex;

  const qsizetype vertexIdUpperBound = graph->vertexIdUpperBound();

  const qsizetype totalGraphElements = ( checkNodeToNodeDistance ? graph->vertexCount() : 0 ) + ( checkNodeToSegmentDistance ? graph->edgeCount() : 0 );
  const double indexStep = totalGraphElements > 0 ? 100.0 / static_cast< double >( totalGraphElements ) : 1;
  long long elementsProcessed = 0;

  if ( checkNodeToNodeDistance )
  {
    for ( qsizetype i = 0; i < vertexIdUpperBound; ++i )
    {
      if ( multiFeedback.isCanceled() )
        break;

      if ( !graph->hasVertex( i ) )
        continue;

      nodeIndex.addFeature( i, graph->vertexPoint( i ) );
      elementsProcessed++;
      multiFeedback.setProgress( static_cast< double >( elementsProcessed ) * indexStep );
    }
    nodeIndex.finalize();
  }

  if ( checkNodeToSegmentDistance )
  {
    for ( qsizetype i = 0; i < graph->edgeIdUpperBound(); ++i )
    {
      if ( multiFeedback.isCanceled() )
        break;

      if ( !graph->hasEdge( i ) )
        continue;

      const QgsGeometry edgeGeom = graph->edgeGeometry( i );
      const QgsRectangle edgeBoundingBox = !edgeGeom.isNull() ? edgeGeom.boundingBox() : QgsRectangle( graph->vertexPoint( graph->edgeFromVertex( i ) ), graph->vertexPoint( graph->edgeToVertex( i ) ) );

      edgeIndex.addFeature( i, edgeBoundingBox );
      elementsProcessed++;
      multiFeedback.setProgress( static_cast< double >( elementsProcessed ) * indexStep );
    }
  }

  // perform topology checks
  multiFeedback.pushInfo( QObject::tr( "Validating graph topology…" ) );
  multiFeedback.setCurrentStep( 3 );

  const double topoStep = vertexIdUpperBound > 0 ? 100.0 / vertexIdUpperBound : 1;

  struct NodeError
  {
      long long id = 0;
      QgsPointXY pt;
      double distance = std::numeric_limits<double>::max();
  };

  QSet< QPair< long long, long long > > alreadyReportedNodes;
  long long countInvalidNodes = 0;

  for ( qsizetype i = 0; i < vertexIdUpperBound; ++i )
  {
    if ( multiFeedback.isCanceled() )
      break;

    if ( !graph->hasVertex( i ) )
      continue;

    const QgsPointXY pt = graph->vertexPoint( i );
    const QgsGraph::VertexEdgeList &incomingEdges = graph->incomingEdges( i );
    const QgsGraph::VertexEdgeList &outgoingEdges = graph->outgoingEdges( i );

    // whether we need to perform validation on this node
    bool evaluateNode = true;

    if ( checkEndpointsOnly )
    {
      // count unique neighbors to handle bidirectional segments (A->B and B->A) counting as one connection
      QSet<qsizetype> adjacentNodeIndices;
      for ( qsizetype edgeId : outgoingEdges )
      {
        adjacentNodeIndices.insert( graph->edgeToVertex( edgeId ) );
      }
      for ( qsizetype edgeId : incomingEdges )
      {
        adjacentNodeIndices.insert( graph->edgeFromVertex( edgeId ) );
      }
      if ( adjacentNodeIndices.count() != 1 )
      {
        evaluateNode = false;
      }
    }

    if ( evaluateNode && checkNodeToNodeDistance )
    {
      const std::vector< QgsVectorLayerDirector::VertexSourceInfo > &fidsFirstNode = director.sourcesForVertex( i );

      const QList<QgsSpatialIndexKDBushData> candidates = nodeIndex.intersects( QgsRectangle::fromCenterAndSize( pt, toleranceNodeToNode * 2, toleranceNodeToNode * 2 ) );

      // only keep the closest violation
      NodeError closestError;
      for ( const QgsSpatialIndexKDBushData &data : candidates )
      {
        // skip self
        if ( data.id == i )
          continue;

        // ignore nodes which are directly connected to each other
        bool skip = false;
        for ( const qsizetype edge : incomingEdges )
        {
          if ( graph->edgeFromVertex( edge ) == data.id )
          {
            skip = true;
            break;
          }
        }
        if ( skip )
          continue;
        for ( const qsizetype edge : outgoingEdges )
        {
          if ( graph->edgeToVertex( edge ) == data.id )
          {
            skip = true;
            break;
          }
        }
        if ( skip )
          continue;

        const std::vector<QgsVectorLayerDirector::VertexSourceInfo> &fidsSecondNode = director.sourcesForVertex( data.id );

        bool shareCommonFeature = false;
        for ( const QgsVectorLayerDirector::VertexSourceInfo &info1 : fidsFirstNode )
        {
          for ( const QgsVectorLayerDirector::VertexSourceInfo &info2 : fidsSecondNode )
          {
            if ( info1 == info2 )
            {
              shareCommonFeature = true;
              break;
            }
          }
          if ( shareCommonFeature )
            break;
        }

        if ( shareCommonFeature )
        {
          // if there is a common feature joining these nodes, then don't consider them as invalid
          continue;
        }

        const double distanceNodeToNode = pt.distance( data.point() );
        if ( distanceNodeToNode < toleranceNodeToNode && distanceNodeToNode < closestError.distance )
        {
          closestError.distance = distanceNodeToNode;
          closestError.id = data.id;
          closestError.pt = data.point();
        }
      }

      if ( !closestError.pt.isEmpty() )
      {
        const QPair< long long, long long > nodeId = qMakePair( std::min( closestError.id, i ), std::max( closestError.id, i ) );
        if ( alreadyReportedNodes.contains( nodeId ) )
        {
          // already reported this -- eg when checking the other node in the pair
          continue;
        }
        alreadyReportedNodes.insert( nodeId );

        if ( nodeErrorSink )
        {
          QgsFeature nodeErrorFeature( nodeErrorFields );
          nodeErrorFeature.setGeometry( std::make_unique< QgsLineString >( QVector<QgsPointXY>() << pt << closestError.pt ) );
          nodeErrorFeature.setAttributes( QgsAttributes() << QObject::tr( "Node too close to adjacent node (%1 < %2)" ).arg( closestError.distance ).arg( toleranceNodeToNode ) );
          if ( !nodeErrorSink->addFeature( nodeErrorFeature, QgsFeatureSink::FastInsert ) )
            throw QgsProcessingException( writeFeatureError( nodeErrorSink.get(), parameters, u"OUTPUT_INVALID_NODES"_s ) );
          else
            feedback->featureAddedToSink( u"OUTPUT_INVALID_NODES"_s );
        }
        countInvalidNodes++;
      }
    }

    if ( evaluateNode && checkNodeToSegmentDistance )
    {
      // only keep the closest violation
      NodeError closestError;

      const QgsGeometry ptGeom = QgsGeometry::fromPointXY( pt );
      const QList<QgsFeatureId> edgeIds = edgeIndex.intersects( QgsRectangle::fromCenterAndSize( pt, toleranceNodeToSegment * 2, toleranceNodeToSegment * 2 ) );
      for ( QgsFeatureId edgeIdx : edgeIds )
      {
        const qsizetype edgeFromVertex = graph->edgeFromVertex( edgeIdx );
        const qsizetype edgeToVertex = graph->edgeToVertex( edgeIdx );
        // skip edges connected to this node
        if ( edgeFromVertex == i || edgeToVertex == i )
          continue;

        const QgsPointXY p1 = graph->vertexPoint( edgeFromVertex );
        const QgsPointXY p2 = graph->vertexPoint( edgeToVertex );
        QgsGeometry edgeGeom = graph->edgeGeometry( edgeIdx );
        if ( edgeGeom.isNull() )
        {
          edgeGeom = QgsGeometry::fromPolylineXY( { p1, p2 } );
        }

        const QgsGeometry closestGeom = edgeGeom.nearestPoint( ptGeom );
        if ( closestGeom.isNull() )
          continue;

        const QgsPointXY closestPt = closestGeom.asPoint();
        const double distanceToSegment = pt.distance( closestPt );
        if ( distanceToSegment >= toleranceNodeToSegment )
          continue;

        // we don't consider this a node-to-segment error if the closest point is actually one of the segment endpoints.
        // in that case it's a node-to-NODE error.
        if ( closestPt.compare( p1 ) || closestPt.compare( p2 ) )
        {
          continue;
        }

        if ( distanceToSegment > closestError.distance )
        {
          continue;
        }
        closestError.distance = distanceToSegment;
        closestError.pt = closestPt;
      }

      if ( !closestError.pt.isEmpty() )
      {
        if ( nodeErrorSink )
        {
          QgsFeature nodeErrorFeature( nodeErrorFields );
          nodeErrorFeature.setGeometry( std::make_unique< QgsLineString >( QVector<QgsPointXY>() << pt << closestError.pt ) );
          nodeErrorFeature.setAttributes( QgsAttributes() << QObject::tr( "Node too close to non-noded segment (%1 < %2)" ).arg( closestError.distance ).arg( toleranceNodeToSegment ) );
          if ( !nodeErrorSink->addFeature( nodeErrorFeature, QgsFeatureSink::FastInsert ) )
            throw QgsProcessingException( writeFeatureError( nodeErrorSink.get(), parameters, u"OUTPUT_INVALID_NODES"_s ) );
          else
            feedback->featureAddedToSink( u"OUTPUT_INVALID_NODES"_s );
        }
        countInvalidNodes++;
      }
    }

    multiFeedback.setProgress( static_cast< double >( i ) * topoStep );
  }

  if ( nodeErrorSink )
  {
    nodeErrorSink->finalize();
    feedback->featureSinkFinalized( u"OUTPUT_INVALID_NODES"_s );
  }

  feedback->setProgress( 100 );
  if ( countInvalidNodes > 0 )
  {
    multiFeedback.reportError( QObject::tr( "Found %1 invalid network nodes" ).arg( countInvalidNodes ) );
  }

  outputs.insert( u"COUNT_INVALID_NODES"_s, countInvalidNodes );

  return outputs;
}

///@endcond
