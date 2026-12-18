/***************************************************************************
                         qgsalgorithmpointsdisplacement.cpp
                         ------------------------------
    begin                : December 2026
    copyright            : (C) 2026 by Alexander Bruy
    email                : alexander dot bruy at gmail dot com
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qgsalgorithmpointsdisplacement.h"

#include "qgsspatialindex.h"

#include <QString>

using namespace Qt::StringLiterals;

///@cond PRIVATE

QString QgsPointsDisplacementAlgorithm::name() const
{
  return u"pointsdisplacement"_s;
}

QString QgsPointsDisplacementAlgorithm::displayName() const
{
  return QObject::tr( "Points displacement" );
}

QStringList QgsPointsDisplacementAlgorithm::tags() const
{
  return QObject::tr( "points,displacement,offset,overlap" ).split( ',' );
}

QString QgsPointsDisplacementAlgorithm::group() const
{
  return QObject::tr( "Vector geometry" );
}

QString QgsPointsDisplacementAlgorithm::groupId() const
{
  return u"vectorgeometry"_s;
}

QString QgsPointsDisplacementAlgorithm::shortHelpString() const
{
  return QObject::tr( "This algorithm offsets point features by moving nearby points by a preset amount to minimize overlapping features." );
}

QString QgsPointsDisplacementAlgorithm::shortDescription() const
{
  return QObject::tr( "Offsets point features by moving nearby points by a preset amount to minimize overlapping features." );
}

QgsPointsDisplacementAlgorithm *QgsPointsDisplacementAlgorithm::createInstance() const
{
  return new QgsPointsDisplacementAlgorithm();
}

void QgsPointsDisplacementAlgorithm::initAlgorithm( const QVariantMap & )
{
  auto inputParam = std::make_unique<QgsProcessingParameterFeatureSource>( u"INPUT"_s, QObject::tr( "Input layer" ), QList<int>() << static_cast<int>( Qgis::ProcessingSourceType::VectorPoint ) );
  inputParam->setHelp( QObject::tr( "Points layer with overlapping features." ) );
  addParameter( inputParam.release() );

  auto proximityParam = std::make_unique<QgsProcessingParameterDistance>( u"PROXIMITY"_s, QObject::tr( "Minimum distance to other points" ), 1.0, u"INPUT"_s, false, 0.00001 );
  proximityParam->setMetadata( QVariantMap { { u"widget_wrapper"_s, QVariantMap { { u"decimals"_s, 5 } } } } );
  proximityParam->setHelp( QObject::tr( "Distance below which point features are considered close. Close features are distributed as a group." ) );
  addParameter( proximityParam.release() );

  auto distanceParam = std::make_unique<QgsProcessingParameterDistance>( u"DISTANCE"_s, QObject::tr( "Displacement distance" ), 1.0, u"INPUT"_s, false, 0.00001 );
  distanceParam->setMetadata( QVariantMap { { u"widget_wrapper"_s, QVariantMap { { u"decimals"_s, 5 } } } } );
  distanceParam->setHelp( QObject::tr( "Radius of the circle on which close features are placed." ) );
  addParameter( distanceParam.release() );

  auto horizontalParam = std::make_unique<QgsProcessingParameterBoolean>( u"HORIZONTAL"_s, QObject::tr( "Horizontal distribution for two point case" ) );
  horizontalParam->setHelp( QObject::tr( "When only two points are identified as close, aligns them horizontally on the circle instead of vertically." ) );
  addParameter( horizontalParam.release() );

  auto outputParam = std::make_unique<QgsProcessingParameterFeatureSink>( u"OUTPUT"_s, QObject::tr( "Displaced" ), Qgis::ProcessingSourceType::VectorPoint );
  outputParam->setHelp( QObject::tr( "Output displaced points layer." ) );
  addParameter( outputParam.release() );
}

QVariantMap QgsPointsDisplacementAlgorithm::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  std::unique_ptr<QgsProcessingFeatureSource> source( parameterAsSource( parameters, u"INPUT"_s, context ) );
  if ( !source )
  {
    throw QgsProcessingException( invalidSourceError( parameters, u"INPUT"_s ) );
  }

  const double proximity = parameterAsDouble( parameters, u"PROXIMITY"_s, context );
  const double radius = parameterAsDouble( parameters, u"DISTANCE"_s, context );
  const bool horizontal = parameterAsBoolean( parameters, u"HORIZONTAL"_s, context );

  QString destId;
  std::unique_ptr<QgsFeatureSink> sink( parameterAsSink( parameters, u"OUTPUT"_s, context, destId, source->fields(), source->wkbType(), source->sourceCrs() ) );
  if ( !sink )
  {
    throw QgsProcessingException( invalidSinkError( parameters, u"OUTPUT"_s ) );
  }

  QgsFeatureIterator features = source->getFeatures();
  const long long featureCount = source->featureCount();
  const double total = featureCount > 0 ? 100.0 / static_cast<double>( featureCount ) : 0.0;

  QgsSpatialIndex index;

  // NOTE: this is a processing port of QgsPointDistanceRenderer::renderFeature. If refining this algorithm,
  // please port the changes to QgsPointDistanceRenderer::renderFeature also!

  std::vector<std::vector< QgsFeature >> clusteredGroups;
  QHash<QgsFeatureId, int> groupIndex;
  QHash<QgsFeatureId, QgsPointXY> groupLocations;

  long long current = 0;
  QgsFeature f;
  while ( features.nextFeature( f ) )
  {
    if ( feedback->isCanceled() )
    {
      break;
    }

    if ( !f.hasGeometry() )
    {
      current++;
      feedback->setProgress( static_cast<int>( static_cast<double>( current ) * total ) );
      continue;
    }

    const QgsGeometry geom = f.geometry();
    for ( auto partIt = geom.const_parts_begin(); partIt != geom.const_parts_end(); ++partIt )
    {
      const QgsPoint *point = qgsgeometry_cast< const QgsPoint * >( *partIt );
      const QgsPointXY pointXy( *point );
      QgsFeature pointFeature( f );
      pointFeature.setGeometry( QgsGeometry( point->clone() ) );
      const QList<QgsFeatureId> otherFeaturesWithinRadius = index.intersects( QgsRectangle::fromCenterAndSize( pointXy, 2 * proximity, 2 * proximity ) );
      if ( otherFeaturesWithinRadius.isEmpty() )
      {
        index.addFeature( pointFeature );
        std::vector< QgsFeature > group;
        group.push_back( pointFeature );
        const int newGroupIndex = static_cast<int>( clusteredGroups.size() );
        clusteredGroups.push_back( std::move( group ) );
        groupIndex.insert( pointFeature.id(), newGroupIndex );
        groupLocations.insert( pointFeature.id(), pointXy );
      }
      else
      {
        QgsFeatureId minDistanceFeatureId = otherFeaturesWithinRadius.at( 0 );
        // find group with closest location to this point (may be more than one within search tolerance)
        double minDistance = groupLocations.value( minDistanceFeatureId ).distance( pointXy );
        for ( int i = 1; i < otherFeaturesWithinRadius.size(); i++ )
        {
          const QgsFeatureId candidateId = otherFeaturesWithinRadius.at( i );
          const double newDistance = groupLocations.value( candidateId ).distance( pointXy );
          if ( newDistance < minDistance )
          {
            minDistance = newDistance;
            minDistanceFeatureId = candidateId;
          }
        }

        const int groupIndexPos = groupIndex.value( minDistanceFeatureId );
        std::vector< QgsFeature > &group = clusteredGroups[groupIndexPos];
        // calculate new centroid of group
        const QgsPointXY oldCenter = groupLocations.value( minDistanceFeatureId );
        const double groupSize = static_cast<double>( group.size() );
        groupLocations.insert( minDistanceFeatureId, QgsPointXY( ( oldCenter.x() * groupSize + point->x() ) / ( groupSize + 1.0 ), ( oldCenter.y() * groupSize + point->y() ) / ( groupSize + 1.0 ) ) );
        group.emplace_back( pointFeature );
        groupIndex.insert( pointFeature.id(), groupIndexPos );
      }

      feedback->setProgress( static_cast<int>( static_cast<double>( current ) * total ) );
      current++;
    }
  }

  current = 0;
  const double groupTotal = !clusteredGroups.empty() ? 100.0 / static_cast<double>( clusteredGroups.size() ) : 1.0;
  feedback->setProgress( 0 );

  constexpr double FULL_PERIMETER = 2.0 * M_PI;

  for ( std::vector< QgsFeature > &group : clusteredGroups )
  {
    if ( feedback->isCanceled() )
    {
      break;
    }

    const long long count = static_cast<long long>( group.size() );
    if ( count == 1 )
    {
      if ( !sink->addFeature( group.front(), QgsFeatureSink::Flag::FastInsert ) )
      {
        throw QgsProcessingException( writeFeatureError( sink.get(), parameters, u"OUTPUT"_s ) );
      }
      else
      {
        feedback->featureAddedToSink( u"OUTPUT"_s );
      }
    }
    else
    {
      const double angleStep = FULL_PERIMETER / static_cast<double>( count );
      double currentAngle = ( count == 2 && horizontal ) ? ( M_PI / 2.0 ) : 0.0;
      const QgsPointXY oldPoint = groupLocations.value( group.at( 0 ).id() );

      for ( QgsFeature &feat : group )
      {
        if ( feedback->isCanceled() )
        {
          break;
        }

        const double sinusCurrentAngle = std::sin( currentAngle );
        const double cosinusCurrentAngle = std::cos( currentAngle );
        const double dx = radius * sinusCurrentAngle;
        const double dy = radius * cosinusCurrentAngle;

        std::unique_ptr<QgsAbstractGeometry> newGeometry( feat.geometry().constGet()->clone() );
        if ( QgsPoint *pointGeometry = dynamic_cast<QgsPoint *>( newGeometry.get() ) )
        {
          pointGeometry->setX( oldPoint.x() + dx );
          pointGeometry->setY( oldPoint.y() + dy );
        }
        feat.setGeometry( QgsGeometry( std::move( newGeometry ) ) );

        if ( !sink->addFeature( feat, QgsFeatureSink::Flag::FastInsert ) )
        {
          throw QgsProcessingException( writeFeatureError( sink.get(), parameters, u"OUTPUT"_s ) );
        }
        else
        {
          feedback->featureAddedToSink( u"OUTPUT"_s );
        }
        currentAngle += angleStep;
      }
    }

    current++;
    feedback->setProgress( static_cast<int>( static_cast<double>( current ) * groupTotal ) );
  }

  sink->finalize();
  feedback->featureSinkFinalized( u"OUTPUT"_s );

  QVariantMap outputs;
  outputs.insert( u"OUTPUT"_s, destId );

  return outputs;
}

///@endcond
