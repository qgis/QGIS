/***************************************************************************
                         qgsalgorithmpdalbuildvpc.cpp
                         ---------------------
    begin                : February 2023
    copyright            : (C) 2023 by Alexander Bruy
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

#include "qgsalgorithmpdalbuildvpc.h"

#include <cmath>
#include <memory>

#include "qgsmaplayer.h"
#include "qgsprocessingfeedback.h"

#include <QString>

using namespace Qt::StringLiterals;

///@cond PRIVATE

QString QgsPdalBuildVpcAlgorithm::name() const
{
  return u"virtualpointcloud"_s;
}

QString QgsPdalBuildVpcAlgorithm::displayName() const
{
  return QObject::tr( "Build virtual point cloud (VPC)" );
}

QString QgsPdalBuildVpcAlgorithm::group() const
{
  return QObject::tr( "Point cloud data management" );
}

QString QgsPdalBuildVpcAlgorithm::groupId() const
{
  return u"pointclouddatamanagement"_s;
}

QStringList QgsPdalBuildVpcAlgorithm::tags() const
{
  return QObject::tr( "collect,merge,combine,pdal,lidar,virtual,vpc" ).split( ',' );
}

QString QgsPdalBuildVpcAlgorithm::shortHelpString() const
{
  return QObject::tr( "This algorithm creates a virtual point cloud from input data." );
}

QString QgsPdalBuildVpcAlgorithm::shortDescription() const
{
  return QObject::tr( "Creates a virtual point cloud from input data." );
}

QgsPdalBuildVpcAlgorithm *QgsPdalBuildVpcAlgorithm::createInstance() const
{
  return new QgsPdalBuildVpcAlgorithm();
}

void QgsPdalBuildVpcAlgorithm::initAlgorithm( const QVariantMap & )
{
  auto layersParam = std::make_unique<QgsProcessingParameterMultipleLayers>( u"LAYERS"_s, QObject::tr( "Input layers" ), Qgis::ProcessingSourceType::PointCloud );
  layersParam->setHelp( QObject::tr( "Input point cloud layers to combine inside a virtual point cloud layer" ) );
  addParameter( layersParam.release() );

  auto boundaryParam = std::make_unique<QgsProcessingParameterBoolean>( u"BOUNDARY"_s, QObject::tr( "Calculate boundary polygons" ), false );
  boundaryParam->setHelp( QObject::tr( "If checked, the exact boundaries of data will be calculated (rather than just rectangular extent)." ) );
  addParameter( boundaryParam.release() );

  auto statisticsParam = std::make_unique<QgsProcessingParameterBoolean>( u"STATISTICS"_s, QObject::tr( "Calculate statistics" ), false );
  statisticsParam->setHelp( QObject::tr( "If checked, statistics about the used values for each attribute will be calculated." ) );
  addParameter( statisticsParam.release() );

  auto overviewParam = std::make_unique<QgsProcessingParameterBoolean>( u"OVERVIEW"_s, QObject::tr( "Build overview point cloud" ), false );
  overviewParam->setHelp(
    QObject::tr(
      "Generates a single “thinned” point cloud of all the input data (using only every 1000th point from original data). The overview point cloud will be created next to the VPC file - for example, "
      "for mydata.vpc, the overview point cloud would be named mydata-overview.copc.laz"
    )
  );
  addParameter( overviewParam.release() );

  auto convertParam = std::make_unique<QgsProcessingParameterBoolean>( u"CONVERT_COPC"_s, QObject::tr( "Convert individual files to COPC format" ), false );
  convertParam->setHelp(
    QObject::tr(
      "When enabled, all the individual files in the virtual point cloud will also be converted to COPC format to allow rendering of their points in QGIS.\nWhen disabled, the format of each "
      "individual file will be preserved. This is faster, however only the extent will be rendered for files using formats other than COPC and EPT."
    )
  );
  addParameter( convertParam.release() );

  auto overviewLength
    = std::make_unique<QgsProcessingParameterNumber>( u"OVERVIEW_LENGTH"_s, QObject::tr( "Maximum width/height of tiled overviews" ), Qgis::ProcessingNumberParameterType::Double, QVariant(), true, 0 );
  overviewLength->setFlags( overviewLength->flags() | Qgis::ProcessingParameterFlag::Advanced );
  overviewLength->setHelp(
    QObject::tr(
      "Defines the maximum width and height that overview files may have in source layer CRS units.\nMultiple tiled overviews of that size will be generated covering the whole extent of the output "
      "VPC.\n"
      "If this value is not set or is larger than the extent of the output VPC, a single overview file will be generated."
    )
  );
  addParameter( overviewLength.release() );

  addParameter( new QgsProcessingParameterPointCloudDestination( u"OUTPUT"_s, QObject::tr( "Virtual point cloud" ), QVariant(), false, true, Qgis::PointCloudOutputsTypes::OnlyVPC ) );
}

QStringList QgsPdalBuildVpcAlgorithm::createArgumentLists( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  Q_UNUSED( feedback );

  const QList<QgsMapLayer *> layers = parameterAsLayerList( parameters, u"LAYERS"_s, context, QgsProcessing::LayerOptionsFlag::SkipIndexGeneration );
  if ( layers.empty() )
  {
    feedback->reportError( QObject::tr( "No layers selected" ), true );
  }

  const QString outputName = parameterAsOutputLayer( parameters, u"OUTPUT"_s, context );
  QString outputFileName( outputName );

  QFileInfo fi( outputFileName );
  if ( fi.suffix() != "vpc"_L1 )
  {
    outputFileName = fi.path() + '/' + fi.completeBaseName() + u".vpc"_s;
    if ( context.willLoadLayerOnCompletion( outputName ) )
    {
      QMap<QString, QgsProcessingContext::LayerDetails> layersToLoad = context.layersToLoadOnCompletion();
      QgsProcessingContext::LayerDetails details = layersToLoad.take( outputName );
      layersToLoad[outputFileName] = details;
      context.setLayersToLoadOnCompletion( layersToLoad );
    }
  }

  setOutputValue( u"OUTPUT"_s, outputFileName );

  // if convert to COPC is true, we do two steps, first build VPC as temporary file and then translate it to VPC with COPC data files
  if ( mConvertToCopc )
  {
    mTemporaryVpcFile = QgsProcessingUtils::generateTempFilename( u"temporary.vpc"_s, &context );
  }

  QStringList args;
  args.reserve( 8 );

  args << u"build_vpc"_s;

  if ( mConvertToCopc )
  {
    args << u"--output=%1"_s.arg( mTemporaryVpcFile );
    mConvertToCopcFile = outputFileName;
  }
  else
  {
    args << u"--output=%1"_s.arg( outputFileName );
  }

  if ( parameterAsBool( parameters, u"BOUNDARY"_s, context ) )
  {
    args << "--boundary";
  }

  if ( parameterAsBool( parameters, u"STATISTICS"_s, context ) )
  {
    args << "--stats";
  }

  if ( parameterAsBool( parameters, u"OVERVIEW"_s, context ) )
  {
    args << "--overview";
  }

  const double overviewLength = parameterAsDouble( parameters, "OVERVIEW_LENGTH", context );
  if ( overviewLength > 0 )
  {
    args << u"--overview-length=%1"_s.arg( overviewLength );
  }

  applyThreadsParameter( args, context );

  const QString fileName = QgsProcessingUtils::generateTempFilename( u"inputFiles.txt"_s, &context );
  QFile listFile( fileName );
  if ( !listFile.open( QIODevice::WriteOnly | QIODevice::Truncate ) )
  {
    throw QgsProcessingException( QObject::tr( "Could not create input file list %1" ).arg( fileName ) );
  }

  bool containsNonDisplayableFiles = false;
  QTextStream out( &listFile );
  for ( const QgsMapLayer *layer : std::as_const( layers ) )
  {
    const QString source = layer->source();
    out << source << "\n";
    if ( !mConvertToCopc && !source.endsWith( ".copc.laz"_L1, Qt::CaseInsensitive ) && !source.endsWith( "ept.json"_L1, Qt::CaseInsensitive ) )
    {
      containsNonDisplayableFiles = true;
    }
  }

  args << u"--input-file-list=%1"_s.arg( fileName );

  if ( containsNonDisplayableFiles )
  {
    feedback->pushWarning( QObject::tr( "The input layers contain LAZ or LAS files. The resulting VPC layer data will be not displayed in QGIS." ) );
  }

  return args;
}

QVariantMap QgsPdalBuildVpcAlgorithm::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  mConvertToCopc = parameterAsBool( parameters, u"CONVERT_COPC"_s, context );

  QgsProcessingMultiStepFeedback multiStepFeedback( mConvertToCopc ? 2 : 1, feedback );

  const QStringList processArgs = createArgumentLists( parameters, context, &multiStepFeedback );

  runWrenchProcess( processArgs, &multiStepFeedback );

  if ( mConvertToCopc && !multiStepFeedback.isCanceled() )
  {
    multiStepFeedback.setCurrentStep( 1 );

    QStringList args;
    args.reserve( 5 );

    args << u"translate"_s;
    args << u"--vpc-output-format=copc"_s;
    args << u"--input=%1"_s.arg( mTemporaryVpcFile );
    args << u"--output=%1"_s.arg( mConvertToCopcFile );

    applyThreadsParameter( args, context );

    runWrenchProcess( args, &multiStepFeedback );
  }

  if ( !mTemporaryVpcFile.isEmpty() )
  {
    QFile::remove( mTemporaryVpcFile );
  }

  if ( multiStepFeedback.isCanceled() )
  {
    return QVariantMap();
  }

  return getOutputs( parameters, context );
}

///@endcond
