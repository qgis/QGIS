/***************************************************************************
  qgsalgorithmwritevectortiles.h
  ---------------------
  Date                 : April 2020
  Copyright            : (C) 2020 by Martin Dobias
  Email                : wonder dot sk at gmail dot com
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qgsalgorithmwritevectortiles.h"

#include "qgsprocessingparametervectortilewriterlayers.h"
#include "qgsvectorlayer.h"
#include "qgsvectortilewriter.h"

#include <QString>
#include <QUrl>

using namespace Qt::StringLiterals;

///@cond PRIVATE


QString QgsWriteVectorTilesBaseAlgorithm::group() const
{
  return QObject::tr( "Vector tiles" );
}

QString QgsWriteVectorTilesBaseAlgorithm::groupId() const
{
  return u"vectortiles"_s;
}

QString QgsWriteVectorTilesBaseAlgorithm::shortHelpString() const
{
  return QObject::tr( "This algorithm exports one or more vector layers to vector tiles - a data format optimized for fast map rendering and small data size." );
}

QString QgsWriteVectorTilesBaseAlgorithm::shortDescription() const
{
  return QObject::tr( "Exports one or more vector layers to vector tiles." );
}

void QgsWriteVectorTilesBaseAlgorithm::addBaseParameters()
{
  auto layersParam = std::make_unique<QgsProcessingParameterVectorTileWriterLayers>( u"LAYERS"_s, QObject::tr( "Input layers" ) );
  layersParam->setHelp( QObject::tr( "A list of layers to combine to generate the vector tiles" ) );
  addParameter( layersParam.release() );

  auto minZoomParam = std::make_unique<QgsProcessingParameterNumber>( u"MIN_ZOOM"_s, QObject::tr( "Minimum zoom level" ), Qgis::ProcessingNumberParameterType::Integer, 0, false, 0, 24 );
  minZoomParam->setHelp( QObject::tr( "The lowest zoom level for which the tileset provides data." ) );
  addParameter( minZoomParam.release() );

  auto maxZoomParam = std::make_unique<QgsProcessingParameterNumber>( u"MAX_ZOOM"_s, QObject::tr( "Maximum zoom level" ), Qgis::ProcessingNumberParameterType::Integer, 3, false, 0, 24 );
  maxZoomParam->setHelp( QObject::tr( "The highest zoom level for which the tileset provides data." ) );
  addParameter( maxZoomParam.release() );

  // optional extent
  auto extentParam = std::make_unique<QgsProcessingParameterExtent>( u"EXTENT"_s, QObject::tr( "Extent" ), QVariant(), true );
  extentParam->setHelp( QObject::tr( "The maximum extent of the rendered map area. Bounds must define an area covered by all zoom levels." ) );
  addParameter( extentParam.release() );
}

QVariantMap QgsWriteVectorTilesBaseAlgorithm::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  const int minZoom = parameterAsInt( parameters, u"MIN_ZOOM"_s, context );
  const int maxZoom = parameterAsInt( parameters, u"MAX_ZOOM"_s, context );

  const QVariant layersVariant = parameters.value( parameterDefinition( u"LAYERS"_s )->name() );
  const QList<QgsVectorTileWriter::Layer> layers = QgsProcessingParameterVectorTileWriterLayers::parameterAsLayers( layersVariant, context );

  for ( const QgsVectorTileWriter::Layer &layer : layers )
  {
    if ( !layer.layer() )
      throw QgsProcessingException( QObject::tr( "Unknown input layer" ) );
  }

  QgsVectorTileWriter writer;
  QVariantMap outputs;
  prepareWriter( writer, parameters, context, outputs );

  writer.setMinZoom( minZoom );
  writer.setMaxZoom( maxZoom );
  writer.setLayers( layers );
  writer.setTransformContext( context.transformContext() );

  if ( parameters.contains( u"EXTENT"_s ) )
  {
    const QgsRectangle extent = parameterAsExtent( parameters, u"EXTENT"_s, context, QgsCoordinateReferenceSystem( "EPSG:3857" ) );
    writer.setExtent( extent );
  }

  const bool res = writer.writeTiles( feedback );

  if ( !res )
    throw QgsProcessingException( QObject::tr( "Failed to write vector tiles: " ) + writer.errorMessage() );

  return outputs;
}

//
// QgsWriteVectorTilesXyzAlgorithm
//

QString QgsWriteVectorTilesXyzAlgorithm::name() const
{
  return u"writevectortiles_xyz"_s;
}

QString QgsWriteVectorTilesXyzAlgorithm::displayName() const
{
  return QObject::tr( "Write Vector Tiles (XYZ)" );
}

QStringList QgsWriteVectorTilesXyzAlgorithm::tags() const
{
  return QObject::tr( "xyz,vector,tiles" ).split( ',' );
}

QgsProcessingAlgorithm *QgsWriteVectorTilesXyzAlgorithm::createInstance() const
{
  return new QgsWriteVectorTilesXyzAlgorithm();
}

void QgsWriteVectorTilesXyzAlgorithm::initAlgorithm( const QVariantMap & )
{
  addParameter( new QgsProcessingParameterFolderDestination( u"OUTPUT_DIRECTORY"_s, QObject::tr( "Output directory" ) ) );

  auto xyzTemplateParam = std::make_unique<QgsProcessingParameterString>( u"XYZ_TEMPLATE"_s, QObject::tr( "File template" ), u"{z}/{x}/{y}.pbf"_s );
  xyzTemplateParam->setHelp( QObject::tr( "Template to generate the vector tiles url" ) );
  addParameter( xyzTemplateParam.release() );

  addBaseParameters();
}

void QgsWriteVectorTilesXyzAlgorithm::prepareWriter( QgsVectorTileWriter &writer, const QVariantMap &parameters, QgsProcessingContext &context, QVariantMap &outputs )
{
  QGS_MARK_ALGORITHM_SOURCE

  const QString outputDir = parameterAsString( parameters, u"OUTPUT_DIRECTORY"_s, context );
  const QString xyzTemplate = parameterAsString( parameters, u"XYZ_TEMPLATE"_s, context );
  QgsDataSourceUri dsUri;
  dsUri.setParam( u"type"_s, u"xyz"_s );
  dsUri.setParam( u"url"_s, QUrl::fromLocalFile( outputDir + "/" + xyzTemplate ).toString() );
  const QString uri = dsUri.encodedUri();

  writer.setDestinationUri( uri );

  outputs.insert( u"OUTPUT_DIRECTORY"_s, outputDir );
}

//
// QgsWriteVectorTilesMbtilesAlgorithm
//

QString QgsWriteVectorTilesMbtilesAlgorithm::name() const
{
  return u"writevectortiles_mbtiles"_s;
}

QString QgsWriteVectorTilesMbtilesAlgorithm::displayName() const
{
  return QObject::tr( "Write Vector Tiles (MBTiles)" );
}

QStringList QgsWriteVectorTilesMbtilesAlgorithm::tags() const
{
  return QObject::tr( "mbtiles,vector" ).split( ',' );
}

QgsProcessingAlgorithm *QgsWriteVectorTilesMbtilesAlgorithm::createInstance() const
{
  return new QgsWriteVectorTilesMbtilesAlgorithm();
}

void QgsWriteVectorTilesMbtilesAlgorithm::initAlgorithm( const QVariantMap & )
{
  addParameter( new QgsProcessingParameterVectorTileDestination( u"OUTPUT"_s, QObject::tr( "Destination MBTiles" ) ) );

  addBaseParameters();

  // optional metadata for MBTiles
  auto metaNameParam = std::make_unique<QgsProcessingParameterString>( u"META_NAME"_s, QObject::tr( "Metadata: Name" ), QVariant(), false, true );
  metaNameParam->setHelp( QObject::tr( "Name of the tileset" ) );
  addParameter( metaNameParam.release() );

  auto metaDescriptionParam = std::make_unique<QgsProcessingParameterString>( u"META_DESCRIPTION"_s, QObject::tr( "Metadata: Description" ), QVariant(), false, true );
  metaDescriptionParam->setHelp( QObject::tr( "A description of the tileset’s contents" ) );
  addParameter( metaDescriptionParam.release() );

  auto metaAttributionParam = std::make_unique<QgsProcessingParameterString>( u"META_ATTRIBUTION"_s, QObject::tr( "Metadata: Attribution" ), QVariant(), false, true );
  metaAttributionParam->setHelp( QObject::tr( "An attribution string, which explains the sources of data and/or style for the map." ) );
  addParameter( metaAttributionParam.release() );

  auto metaVersionParam = std::make_unique<QgsProcessingParameterString>( u"META_VERSION"_s, QObject::tr( "Metadata: Version" ), QVariant(), false, true );
  metaVersionParam->setHelp( QObject::tr( "The version of the tileset. This refers to a revision of the tileset itself, not of the MBTiles specification." ) );
  addParameter( metaVersionParam.release() );

  auto metaTypeParam = std::make_unique<QgsProcessingParameterString>( u"META_TYPE"_s, QObject::tr( "Metadata: Type" ), QVariant(), false, true );
  metaTypeParam->setHelp( QObject::tr( "Type of tileset. Possible values are overlay or baselayer." ) );
  metaTypeParam->setMetadata( { { u"widget_wrapper"_s, QVariantMap( { { u"value_hints"_s, QStringList() << u"overlay"_s << u"baselayer"_s } } ) } } );
  addParameter( metaTypeParam.release() );

  auto metaCenterParam = std::make_unique<QgsProcessingParameterString>( u"META_CENTER"_s, QObject::tr( "Metadata: Center" ), QVariant(), false, true );
  metaCenterParam->setHelp( QObject::tr( "The center (string of comma-separated numbers: the longitude, latitude, and zoom level) of the default view of the map. Example: -122.1906,37.7599,11" ) );
  addParameter( metaCenterParam.release() );
}

void QgsWriteVectorTilesMbtilesAlgorithm::prepareWriter( QgsVectorTileWriter &writer, const QVariantMap &parameters, QgsProcessingContext &context, QVariantMap &outputs )
{
  QGS_MARK_ALGORITHM_SOURCE

  const QString outputFile = parameterAsFileOutput( parameters, u"OUTPUT"_s, context );
  QgsDataSourceUri dsUri;
  dsUri.setParam( u"type"_s, u"mbtiles"_s );
  dsUri.setParam( u"url"_s, outputFile );
  const QString uri = dsUri.encodedUri();

  writer.setDestinationUri( uri );

  const QString metaName = parameterAsString( parameters, u"META_NAME"_s, context );
  const QString metaDescription = parameterAsString( parameters, u"META_DESCRIPTION"_s, context );
  const QString metaAttribution = parameterAsString( parameters, u"META_ATTRIBUTION"_s, context );
  const QString metaVersion = parameterAsString( parameters, u"META_VERSION"_s, context );
  const QString metaType = parameterAsString( parameters, u"META_TYPE"_s, context );
  const QString metaCenter = parameterAsString( parameters, u"META_CENTER"_s, context );

  QVariantMap meta;
  if ( !metaName.isEmpty() )
    meta["name"] = metaName;
  if ( !metaDescription.isEmpty() )
    meta["description"] = metaDescription;
  if ( !metaAttribution.isEmpty() )
    meta["attribution"] = metaAttribution;
  if ( !metaVersion.isEmpty() )
    meta["version"] = metaVersion;
  if ( !metaType.isEmpty() )
    meta["type"] = metaType;
  if ( !metaCenter.isEmpty() )
    meta["center"] = metaCenter;

  writer.setMetadata( meta );

  outputs.insert( u"OUTPUT"_s, outputFile );
}

///@endcond
