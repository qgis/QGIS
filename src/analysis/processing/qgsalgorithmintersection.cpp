/***************************************************************************
  qgsalgorithmintersection.cpp
  ---------------------
  Date                 : April 2018
  Copyright            : (C) 2018 by Martin Dobias
  Email                : wonder dot sk at gmail dot com
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qgsalgorithmintersection.h"

#include "qgsgeometrycollection.h"
#include "qgsgeometryengine.h"
#include "qgsoverlayutils.h"

#include <QString>

using namespace Qt::StringLiterals;

///@cond PRIVATE


QString QgsIntersectionAlgorithm::name() const
{
  return u"intersection"_s;
}

QString QgsIntersectionAlgorithm::displayName() const
{
  return QObject::tr( "Intersection" );
}

QStringList QgsIntersectionAlgorithm::tags() const
{
  return QObject::tr( "intersect,intersection,overlap" ).split( ',' );
}

QString QgsIntersectionAlgorithm::group() const
{
  return QObject::tr( "Vector overlay" );
}

QString QgsIntersectionAlgorithm::groupId() const
{
  return u"vectoroverlay"_s;
}

QString QgsIntersectionAlgorithm::shortHelpString() const
{
  return QObject::tr(
    "This algorithm extracts the overlapping portions of features in the Input and Overlay layers. "
    "Features in the output Intersection layer are assigned the attributes of the overlapping features "
    "from both the Input and Overlay layers."
  );
}

QString QgsIntersectionAlgorithm::shortDescription() const
{
  return QObject::tr( "Extracts overlapping portions of features between two layers." );
}

Qgis::ProcessingAlgorithmDocumentationFlags QgsIntersectionAlgorithm::documentationFlags() const
{
  return Qgis::ProcessingAlgorithmDocumentationFlag::RegeneratesPrimaryKey;
}

QgsProcessingAlgorithm *QgsIntersectionAlgorithm::createInstance() const
{
  return new QgsIntersectionAlgorithm();
}

void QgsIntersectionAlgorithm::initAlgorithm( const QVariantMap & )
{
  addParameter( new QgsProcessingParameterFeatureSource( u"INPUT"_s, QObject::tr( "Input layer" ) ) );

  auto overlayParam = std::make_unique<QgsProcessingParameterFeatureSource>( u"OVERLAY"_s, QObject::tr( "Overlay layer" ) );
  overlayParam->setHelp(
    QObject::tr(
      "Layer containing the features to check for overlap. Its features’ geometry is expected to have at least as many dimensions (point: 0D, line: 1D, polygon: 2D, volume: 3D) as the input layer’s."
    )
  );
  addParameter( overlayParam.release() );

  auto inputFieldsParam = std::make_unique<
    QgsProcessingParameterField>( u"INPUT_FIELDS"_s, QObject::tr( "Input fields to keep (leave empty to keep all fields)" ), QVariant(), u"INPUT"_s, Qgis::ProcessingFieldParameterDataType::Any, true, true );
  inputFieldsParam->setHelp( QObject::tr( "Field(s) of the input layer to keep in the output. If no fields are chosen all fields are taken." ) );
  addParameter( inputFieldsParam.release() );

  auto overlayFieldsParam = std::make_unique<
    QgsProcessingParameterField>( u"OVERLAY_FIELDS"_s, QObject::tr( "Overlay fields to keep (leave empty to keep all fields)" ), QVariant(), u"OVERLAY"_s, Qgis::ProcessingFieldParameterDataType::Any, true, true );
  overlayFieldsParam->setHelp(
    QObject::tr( "Field(s) of the overlay layer to keep in the output. If no fields are chosen all fields are taken. Duplicate field names will be appended a count suffix to avoid collision." )
  );
  addParameter( overlayFieldsParam.release() );

  auto prefix = std::make_unique<QgsProcessingParameterString>( u"OVERLAY_FIELDS_PREFIX"_s, QObject::tr( "Overlay fields prefix" ), QString(), false, true );
  prefix->setHelp( QObject::tr( "Add a prefix to identify fields of the overlay layer. Duplicate field names will be appended a count suffix to avoid collision." ) );
  prefix->setFlags( prefix->flags() | Qgis::ProcessingParameterFlag::Advanced );
  addParameter( prefix.release() );

  addParameter( new QgsProcessingParameterFeatureSink( u"OUTPUT"_s, QObject::tr( "Intersection" ) ) );

  auto gridSize = std::make_unique<QgsProcessingParameterNumber>( u"GRID_SIZE"_s, QObject::tr( "Grid size" ), Qgis::ProcessingNumberParameterType::Double, QVariant(), true, 0 );
  gridSize->setHelp( QObject::tr( "If provided, the input geometries are snapped to a grid of the given size, and the result vertices are computed on that same grid." ) );
  gridSize->setFlags( gridSize->flags() | Qgis::ProcessingParameterFlag::Advanced );
  addParameter( gridSize.release() );
}


QVariantMap QgsIntersectionAlgorithm::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  std::unique_ptr<QgsFeatureSource> sourceA( parameterAsSource( parameters, u"INPUT"_s, context ) );
  if ( !sourceA )
    throw QgsProcessingException( invalidSourceError( parameters, u"INPUT"_s ) );

  std::unique_ptr<QgsFeatureSource> sourceB( parameterAsSource( parameters, u"OVERLAY"_s, context ) );
  if ( !sourceB )
    throw QgsProcessingException( invalidSourceError( parameters, u"OVERLAY"_s ) );

  const Qgis::WkbType geomType = QgsWkbTypes::multiType( sourceA->wkbType() );

  const QStringList fieldsA = parameterAsStrings( parameters, u"INPUT_FIELDS"_s, context );
  const QStringList fieldsB = parameterAsStrings( parameters, u"OVERLAY_FIELDS"_s, context );

  const QList<int> fieldIndicesA = QgsProcessingUtils::fieldNamesToIndices( fieldsA, sourceA->fields() );
  const QList<int> fieldIndicesB = QgsProcessingUtils::fieldNamesToIndices( fieldsB, sourceB->fields() );

  const QString overlayFieldsPrefix = parameterAsString( parameters, u"OVERLAY_FIELDS_PREFIX"_s, context );
  const QgsFields outputFields
    = QgsProcessingUtils::combineFields( QgsProcessingUtils::indicesToFields( fieldIndicesA, sourceA->fields() ), QgsProcessingUtils::indicesToFields( fieldIndicesB, sourceB->fields() ), overlayFieldsPrefix );

  QString dest;
  std::unique_ptr<QgsFeatureSink> sink( parameterAsSink( parameters, u"OUTPUT"_s, context, dest, outputFields, geomType, sourceA->sourceCrs(), QgsFeatureSink::RegeneratePrimaryKey ) );
  if ( !sink )
    throw QgsProcessingException( invalidSinkError( parameters, u"OUTPUT"_s ) );

  QVariantMap outputs;
  outputs.insert( u"OUTPUT"_s, dest );

  long count = 0;
  const long total = sourceA->featureCount();

  QgsGeometryParameters geometryParameters;
  if ( parameters.value( u"GRID_SIZE"_s ).isValid() )
  {
    geometryParameters.setGridSize( parameterAsDouble( parameters, u"GRID_SIZE"_s, context ) );
  }

  QgsOverlayUtils::intersection( *sourceA, *sourceB, *sink, u"OUTPUT"_s, context, feedback, count, total, fieldIndicesA, fieldIndicesB, geometryParameters );

  sink->finalize();
  feedback->featureSinkFinalized( u"OUTPUT"_s );

  return outputs;
}

///@endcond
