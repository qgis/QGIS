/***************************************************************************
                         qgsalgorithmupdaterasterwithraster.cpp
                         ---------------------
    begin                : November 2026
    copyright            : (C) 2026 by Dominik Cindric
    email                : viper dot miniq at gmail dot com
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qgsalgorithmupdaterasterwithraster.h"

#include <cpl_conv.h>
#include <gdal.h>
#include <gdal_alg.h>
#include <gdal_utils.h>
#include <gdalwarper.h>
#include <ogr_api.h>

#include "qgsexception.h"
#include "qgsgdalutils.h"
#include "qgsogrutils.h"
#include "qgsprocessingfeedback.h"
#include "qgsrasterlayer.h"

#include <QString>
#include <QTransform>

using namespace Qt::StringLiterals;

///@cond PRIVATE

QString QgsUpdateRasterWithRasterAlgorithm::name() const
{
  return u"updaterasterwithraster"_s;
}

QString QgsUpdateRasterWithRasterAlgorithm::displayName() const
{
  return QObject::tr( "Update raster with raster" );
}

QStringList QgsUpdateRasterWithRasterAlgorithm::tags() const
{
  return QObject::tr( "dem,elevation,terrain,merge,update,gdalwarp" ).split( ',' );
}

QString QgsUpdateRasterWithRasterAlgorithm::group() const
{
  return QObject::tr( "Raster tools" );
}

QString QgsUpdateRasterWithRasterAlgorithm::groupId() const
{
  return u"rastertools"_s;
}

QString QgsUpdateRasterWithRasterAlgorithm::shortDescription() const
{
  return QObject::tr( "Updates a raster with the values of another raster, blending the two over a feather band to avoid a seam." );
}

QString QgsUpdateRasterWithRasterAlgorithm::shortHelpString() const
{
  return QObject::tr(
    "This algorithm replaces the values of a base raster with those of an update raster "
    "and blends the two over a band along the edge of the "
    "updated area, so that there is no step at the seam.\n\n"
    "The output is a copy of the base raster, with updates of the area covered by the update raster.\n\n"
    "The updated area is:\n"
    "- with an update area layer: the inside of its polygons, where the update raster has data;\n"
    "- without one: wherever the update raster has data.\n\n"
    "The update raster is interpolated at its own resolution.\n\n"
    "The blending is done by GDAL warp with a cutline (gdalwarp -cutline -cblend), "
    "built from the update area and the update raster's no-data pixels and moved inwards by "
    "half the feather distance, so that the whole feather band lies inside the updated area."
  );
}

QgsUpdateRasterWithRasterAlgorithm *QgsUpdateRasterWithRasterAlgorithm::createInstance() const
{
  return new QgsUpdateRasterWithRasterAlgorithm();
}

bool QgsUpdateRasterWithRasterAlgorithm::checkParameterValues( const QVariantMap &parameters, QgsProcessingContext &context, QString *message ) const
{
  // the algorithm works only on gdal rasters
  for ( const QString &name : { u"INPUT"_s, u"UPDATE"_s } )
  {
    QgsRasterLayer *layer = parameterAsRasterLayer( parameters, name, context );
    if ( layer && layer->providerType() != "gdal"_L1 )
    {
      *message = QObject::tr( "This algorithm can only be used with GDAL raster layers" );
      return false;
    }
  }
  return QgsProcessingAlgorithm::checkParameterValues( parameters, context, message );
}

void QgsUpdateRasterWithRasterAlgorithm::initAlgorithm( const QVariantMap & )
{
  addParameter( new QgsProcessingParameterRasterLayer( u"INPUT"_s, QObject::tr( "Base raster" ) ) );
  addParameter( new QgsProcessingParameterRasterLayer( u"UPDATE"_s, QObject::tr( "Update raster" ) ) );
  addParameter( new QgsProcessingParameterFeatureSource( u"UPDATE_AREA"_s, QObject::tr( "Update area" ), QList<int>() << static_cast<int>( Qgis::ProcessingSourceType::VectorPolygon ), QVariant(), true ) );
  addParameter( new QgsProcessingParameterDistance( u"FEATHER"_s, QObject::tr( "Feather distance" ), 100.0, u"UPDATE"_s, false, 0 ) );

  QStringList resamplingMethods;
  resamplingMethods
    << QObject::tr( "Nearest Neighbour" )
    << QObject::tr( "Bilinear (2x2 Kernel)" )
    << QObject::tr( "Cubic (4x4 Kernel)" )
    << QObject::tr( "Cubic B-Spline (4x4 Kernel)" )
    << QObject::tr( "Lanczos (6x6 Kernel)" )
    << QObject::tr( "Average" );
  addParameter( new QgsProcessingParameterEnum( u"RESAMPLING_METHOD"_s, QObject::tr( "Resampling method" ), resamplingMethods, false, 1 ) );

  auto creationOptsParam = std::make_unique<QgsProcessingParameterString>( u"CREATION_OPTIONS"_s, QObject::tr( "Creation options" ), QVariant(), false, true );
  creationOptsParam->setMetadata( QVariantMap( { { u"widget_wrapper"_s, QVariantMap( { { u"widget_type"_s, u"rasteroptions"_s } } ) } } ) );
  creationOptsParam->setFlags( creationOptsParam->flags() | Qgis::ProcessingParameterFlag::Advanced );
  addParameter( creationOptsParam.release() );

  addParameter( new QgsProcessingParameterRasterDestination( u"OUTPUT"_s, QObject::tr( "Updated raster" ) ) );
}

bool QgsUpdateRasterWithRasterAlgorithm::prepareAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback * )
{
  QgsRasterLayer *baseLayer = parameterAsRasterLayer( parameters, u"INPUT"_s, context );
  if ( !baseLayer )
    throw QgsProcessingException( invalidRasterError( parameters, u"INPUT"_s ) );
  QgsRasterLayer *updateLayer = parameterAsRasterLayer( parameters, u"UPDATE"_s, context );
  if ( !updateLayer )
    throw QgsProcessingException( invalidRasterError( parameters, u"UPDATE"_s ) );

  mBaseSource = baseLayer->source();
  mUpdateSource = updateLayer->source();
  mUpdateCrs = updateLayer->crs();
  mUpdatePixelSize = std::max( updateLayer->rasterUnitsPerPixelX(), updateLayer->rasterUnitsPerPixelY() );
  return true;
}

QVariantMap QgsUpdateRasterWithRasterAlgorithm::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  const double feather = parameterAsDouble( parameters, u"FEATHER"_s, context );
  const Qgis::GdalResampleAlgorithm resampling = static_cast<Qgis::GdalResampleAlgorithm>( parameterAsEnum( parameters, u"RESAMPLING_METHOD"_s, context ) );
  const QString creationOptions = parameterAsString( parameters, u"CREATION_OPTIONS"_s, context ).trimmed();
  const QString outputFile = parameterAsOutputLayer( parameters, u"OUTPUT"_s, context );
  const QString outputFormat = parameterAsOutputRasterFormat( parameters, u"OUTPUT"_s, context );

  std::unique_ptr<QgsFeatureSource> updateAreaSource( parameterAsSource( parameters, u"UPDATE_AREA"_s, context ) );
  if ( parameters.value( u"UPDATE_AREA"_s ).isValid() && !updateAreaSource )
    throw QgsProcessingException( invalidSourceError( parameters, u"UPDATE_AREA"_s ) );

  // gather polygons if source is provided
  QgsGeometry area;
  if ( updateAreaSource )
  {
    QVector<QgsGeometry> areaGeoms;
    QgsFeatureIterator it = updateAreaSource->getFeatures( QgsFeatureRequest().setSubsetOfAttributes( QList<int>() ).setDestinationCrs( mUpdateCrs, context.transformContext() ) );
    QgsFeature f;
    while ( it.nextFeature( f ) )
    {
      if ( f.hasGeometry() )
        areaGeoms << f.geometry();
    }
    area = QgsGeometry::unaryUnion( areaGeoms, QgsGeometryParameters(), feedback );
  }

  // GDAL centers the blend on the cutline, so move it in by half the feather
  const double insideOffset = feather / 2;

  const gdal::dataset_unique_ptr hBaseDS( GDALOpen( mBaseSource.toUtf8().constData(), GA_ReadOnly ) );
  if ( !hBaseDS )
    throw QgsProcessingException( QObject::tr( "Could not open %1" ).arg( mBaseSource ) );
  const gdal::dataset_unique_ptr hUpdateDS( GDALOpen( mUpdateSource.toUtf8().constData(), GA_ReadOnly ) );
  if ( !hUpdateDS )
    throw QgsProcessingException( QObject::tr( "Could not open %1" ).arg( mUpdateSource ) );

  QgsProcessingMultiStepFeedback multiStepFeedback( 3, feedback );
  QgsGdalProgressAdapter progress( &multiStepFeedback );

  // polygonize the dataset, to know the valid area to perform the feather
  multiStepFeedback.setProgressText( QObject::tr( "Getting data pixels as polygons" ) );
  GDALDriverH hOgrMemDriver = GDALGetDriverByName( "Memory" );
  if ( !hOgrMemDriver )
    throw QgsProcessingException( QObject::tr( "OGR Memory driver is unavailable." ) );
  const gdal::dataset_unique_ptr hValidDataDS( GDALCreate( hOgrMemDriver, "", 0, 0, 0, GDT_Unknown, nullptr ) );
  OGRLayerH hLayer = GDALDatasetCreateLayer( hValidDataDS.get(), "valid_data", nullptr, wkbPolygon, nullptr );

  char **papszOptions = nullptr;
  papszOptions = CSLSetNameValue( papszOptions, "DATASET_FOR_GEOREF", mUpdateSource.toUtf8().constData() );

  GDALRasterBandH hMaskBand = GDALGetMaskBand( GDALGetRasterBand( hUpdateDS.get(), 1 ) );
  const CPLErr polyErr = GDALPolygonize( hMaskBand, hMaskBand, hLayer, -1, papszOptions, QgsGdalProgressAdapter::progressCallback, &progress );
  CSLDestroy( papszOptions );

  if ( polyErr != CE_None || feedback->isCanceled() )
    throw QgsProcessingException( QObject::tr( "GDAL Polygonize failed during non-NoData pixel vectorization." ) );

  QVector<QgsGeometry> validDataParts;
  gdal::ogr_feature_unique_ptr oFeat;
  while ( oFeat.reset( OGR_L_GetNextFeature( hLayer ) ), oFeat )
    validDataParts << QgsOgrUtils::ogrGeometryToQgsGeometry( OGR_F_GetGeometryRef( oFeat.get() ) );
  QgsGeometry validDataArea = QgsGeometry::collectGeometry( validDataParts );
  if ( insideOffset > 0 )
    validDataArea = validDataArea.simplify( mUpdatePixelSize );
  validDataArea = validDataArea.makeValid();

  QgsGeometry cutline = updateAreaSource ? validDataArea.intersection( area ) : validDataArea;
  if ( insideOffset > 0 )
    cutline = cutline.buffer( -insideOffset, 8 );
  cutline.convertGeometryCollectionToSubclass( Qgis::GeometryType::Polygon );
  if ( cutline.isEmpty() )
    throw QgsProcessingException( QObject::tr( "Cutline invalid. Either it covers the no-data area only of the dataset or feather distance is too great." ) );

  double adfGeoTransform[6];
  double adfInvGeoTransform[6];
  ( void ) GDALGetGeoTransform( hUpdateDS.get(), adfGeoTransform );
  if ( !GDALInvGeoTransform( adfGeoTransform, adfInvGeoTransform ) )
    throw QgsProcessingException( QObject::tr( "Could not invert the geotransform of the update raster" ) );
  cutline.transform( QTransform( adfInvGeoTransform[1], adfInvGeoTransform[4], adfInvGeoTransform[2], adfInvGeoTransform[5], adfInvGeoTransform[0], adfInvGeoTransform[3] ) );

  multiStepFeedback.setCurrentStep( 1 );
  multiStepFeedback.setProgressText( QObject::tr( "Copying the base raster" ) );
  QStringList translateArguments { u"-of"_s, outputFormat };
  for ( const QString &option : creationOptions.split( '|', Qt::SkipEmptyParts ) )
    translateArguments << u"-co"_s << option;
  char **translateArgv = QgsGdalUtils::papszFromStringList( translateArguments );
  GDALTranslateOptions *psOptions = GDALTranslateOptionsNew( translateArgv, nullptr );
  CSLDestroy( translateArgv );

  GDALTranslateOptionsSetProgress( psOptions, QgsGdalProgressAdapter::progressCallback, &progress );

  gdal::dataset_unique_ptr hOutDS( GDALTranslate( outputFile.toUtf8().constData(), hBaseDS.get(), psOptions, nullptr ) );
  GDALTranslateOptionsFree( psOptions );
  if ( !hOutDS )
    throw QgsProcessingException( QObject::tr( "Could not create raster output: %1" ).arg( outputFile ) );
  hOutDS.reset();

  const gdal::dataset_unique_ptr hOutputDS( GDALOpen( outputFile.toUtf8().constData(), GA_Update ) );
  if ( !hOutputDS )
    throw QgsProcessingException( QObject::tr( "Could not open %1" ).arg( outputFile ) );

  multiStepFeedback.setCurrentStep( 2 );
  multiStepFeedback.setProgressText( QObject::tr( "Blending the update raster" ) );

  gdal::warp_options_unique_ptr psWarpOptions( GDALCreateWarpOptions() );
  psWarpOptions->hSrcDS = hUpdateDS.get();
  psWarpOptions->hDstDS = hOutputDS.get();

  psWarpOptions->nBandCount = std::min( GDALGetRasterCount( hUpdateDS.get() ), GDALGetRasterCount( hOutputDS.get() ) );
  psWarpOptions->panSrcBands = ( int * ) CPLMalloc( sizeof( int ) * psWarpOptions->nBandCount );
  psWarpOptions->panDstBands = ( int * ) CPLMalloc( sizeof( int ) * psWarpOptions->nBandCount );
  psWarpOptions->padfSrcNoDataReal = ( double * ) CPLMalloc( sizeof( double ) * psWarpOptions->nBandCount );
  psWarpOptions->padfDstNoDataReal = ( double * ) CPLMalloc( sizeof( double ) * psWarpOptions->nBandCount );
  for ( int i = 0; i < psWarpOptions->nBandCount; ++i )
  {
    psWarpOptions->panSrcBands[i] = i + 1;
    psWarpOptions->panDstBands[i] = i + 1;
    psWarpOptions->padfSrcNoDataReal[i] = GDALGetRasterNoDataValue( GDALGetRasterBand( hUpdateDS.get(), i + 1 ), nullptr );
    psWarpOptions->padfDstNoDataReal[i] = GDALGetRasterNoDataValue( GDALGetRasterBand( hOutputDS.get(), i + 1 ), nullptr );
  }

  psWarpOptions->eResampleAlg = static_cast<GDALResampleAlg>( resampling );

  psWarpOptions->pfnProgress = QgsGdalProgressAdapter::progressCallback;
  psWarpOptions->pProgressArg = &progress;

  psWarpOptions->papszWarpOptions = CSLSetNameValue( psWarpOptions->papszWarpOptions, "CUTLINE", cutline.asWkt().toUtf8().constData() );
  psWarpOptions->papszWarpOptions = CSLSetNameValue( psWarpOptions->papszWarpOptions, "CUTLINE_BLEND_DIST", qgsDoubleToString( feather / 2 / mUpdatePixelSize ).toUtf8().constData() );

  if ( resampling != Qgis::GdalResampleAlgorithm::RA_Average )
  {
    psWarpOptions->papszWarpOptions = CSLSetNameValue( psWarpOptions->papszWarpOptions, "XSCALE", "1" );
    psWarpOptions->papszWarpOptions = CSLSetNameValue( psWarpOptions->papszWarpOptions, "YSCALE", "1" );
  }

  psWarpOptions->pTransformerArg = GDALCreateGenImgProjTransformer( hUpdateDS.get(), GDALGetProjectionRef( hUpdateDS.get() ), hOutputDS.get(), GDALGetProjectionRef( hOutputDS.get() ), FALSE, 0.0, 1 );

  if ( !psWarpOptions->pTransformerArg )
  {
    throw QgsProcessingException( QObject::tr( "Could not blend the update raster" ) );
  }

  psWarpOptions->pfnTransformer = GDALGenImgProjTransform;

  bool retVal = false;
  GDALWarpOperation oOperation;
  CPLErr initResult = oOperation.Initialize( psWarpOptions.get() );
  if ( initResult != CE_Failure )
    retVal = oOperation.ChunkAndWarpImage( 0, 0, GDALGetRasterXSize( hOutputDS.get() ), GDALGetRasterYSize( hOutputDS.get() ) ) == CE_None;
  GDALDestroyGenImgProjTransformer( psWarpOptions->pTransformerArg );
  if ( !retVal )
    throw QgsProcessingException( QObject::tr( "Could not blend the update raster" ) );

  QVariantMap outputs;
  outputs.insert( u"OUTPUT"_s, outputFile );
  return outputs;
}

///@endcond
