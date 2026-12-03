/***************************************************************************
                         qgsalgorithmexportmesh.cpp
                         ---------------------------
    begin                : October 2020
    copyright            : (C) 2020 by Vincent Cloarec
    email                : vcloarec at gmail dot com
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qgsalgorithmexportmesh.h"

#include "qgslinestring.h"
#include "qgsmeshcontours.h"
#include "qgsmeshdataset.h"
#include "qgsmeshlayer.h"
#include "qgsmeshlayerinterpolator.h"
#include "qgsmeshlayertemporalproperties.h"
#include "qgsmeshlayerutils.h"
#include "qgspolygon.h"
#include "qgsprocessingparametermeshdataset.h"
#include "qgsrasterfilewriter.h"

#include <QString>
#include <QTextStream>

using namespace Qt::StringLiterals;

///@cond PRIVATE


static QgsFields createFields( const QList<QgsMeshDatasetGroupMetadata> &groupMetadataList, int vectorOption )
{
  QgsFields fields;
  for ( const QgsMeshDatasetGroupMetadata &meta : groupMetadataList )
  {
    if ( meta.isVector() )
    {
      if ( vectorOption == 0 || vectorOption == 2 )
      {
        fields.append( QgsField( u"%1_x"_s.arg( meta.name() ), QMetaType::Type::Double ) );
        fields.append( QgsField( u"%1_y"_s.arg( meta.name() ), QMetaType::Type::Double ) );
      }

      if ( vectorOption == 1 || vectorOption == 2 )
      {
        fields.append( QgsField( u"%1_mag"_s.arg( meta.name() ), QMetaType::Type::Double ) );
        fields.append( QgsField( u"%1_dir"_s.arg( meta.name() ), QMetaType::Type::Double ) );
      }
    }
    else
      fields.append( QgsField( meta.name(), QMetaType::Type::Double ) );
  }
  return fields;
}

static QVector<double> vectorValue( const QgsMeshDatasetValue &value, int exportOption )
{
  QVector<double> ret( exportOption == 2 ? 4 : 2 );

  if ( exportOption == 0 || exportOption == 2 )
  {
    ret[0] = value.x();
    ret[1] = value.y();
  }
  if ( exportOption == 1 || exportOption == 2 )
  {
    double x = value.x();
    double y = value.y();
    double magnitude = sqrt( x * x + y * y );
    double direction = ( asin( x / magnitude ) ) / M_PI * 180;
    if ( y < 0 )
      direction = 180 - direction;

    if ( exportOption == 1 )
    {
      ret[0] = magnitude;
      ret[1] = direction;
    }
    if ( exportOption == 2 )
    {
      ret[2] = magnitude;
      ret[3] = direction;
    }
  }
  return ret;
}

static void addAttributes( const QgsMeshDatasetValue &value, QgsAttributes &attributes, bool isVector, int vectorOption )
{
  if ( isVector )
  {
    QVector<double> vectorValues = vectorValue( value, vectorOption );
    for ( double v : vectorValues )
    {
      if ( v == std::numeric_limits<double>::quiet_NaN() )
        attributes.append( QVariant() );
      else
        attributes.append( v );
    }
  }
  else
  {
    if ( value.scalar() == std::numeric_limits<double>::quiet_NaN() )
      attributes.append( QVariant() );
    else
      attributes.append( value.scalar() );
  }
}

static QgsMeshDatasetValue extractDatasetValue(
  const QgsPointXY &point,
  int nativeFaceIndex,
  int triangularFaceIndex,
  const QgsTriangularMesh &triangularMesh,
  const QgsMeshDataBlock &activeFaces,
  const QgsMeshDataBlock &datasetValues,
  const QgsMeshDatasetGroupMetadata &metadata
)
{
  bool faceActive = activeFaces.active( nativeFaceIndex );
  QgsMeshDatasetValue value;
  if ( faceActive )
  {
    switch ( metadata.dataType() )
    {
      case QgsMeshDatasetGroupMetadata::DataOnEdges:
        //not supported
        break;
      case QgsMeshDatasetGroupMetadata::DataOnVolumes:
      case QgsMeshDatasetGroupMetadata::DataOnFaces:
      {
        value = datasetValues.value( nativeFaceIndex );
      }
      break;

      case QgsMeshDatasetGroupMetadata::DataOnVertices:
      {
        const QgsMeshFace &face = triangularMesh.triangles()[triangularFaceIndex];
        const int v1 = face[0], v2 = face[1], v3 = face[2];
        const QgsPoint p1 = triangularMesh.vertices()[v1], p2 = triangularMesh.vertices()[v2], p3 = triangularMesh.vertices()[v3];
        const QgsMeshDatasetValue val1 = datasetValues.value( v1 );
        const QgsMeshDatasetValue val2 = datasetValues.value( v2 );
        const QgsMeshDatasetValue val3 = datasetValues.value( v3 );
        const double x = QgsMeshLayerUtils::interpolateFromVerticesData( p1, p2, p3, val1.x(), val2.x(), val3.x(), point );
        double y = std::numeric_limits<double>::quiet_NaN();
        bool isVector = metadata.isVector();
        if ( isVector )
          y = QgsMeshLayerUtils::interpolateFromVerticesData( p1, p2, p3, val1.y(), val2.y(), val3.y(), point );

        value = QgsMeshDatasetValue( x, y );
      }
      break;
    }
  }

  return value;
}

///
/// QgsExportMeshOnElement
///

QString QgsExportMeshOnElement::group() const
{
  return QObject::tr( "Mesh" );
}

QString QgsExportMeshOnElement::groupId() const
{
  return u"mesh"_s;
}

void QgsExportMeshOnElement::initAlgorithm( const QVariantMap &configuration )
{
  Q_UNUSED( configuration );

  addParameter( new QgsProcessingParameterMeshLayer( u"INPUT"_s, QObject::tr( "Input mesh layer" ) ) );

  auto datasetGroupsParam = std::make_unique<QgsProcessingParameterMeshDatasetGroups>( u"DATASET_GROUPS"_s, QObject::tr( "Dataset groups" ), u"INPUT"_s, supportedDataType(), true );
  datasetGroupsParam->setHelp( QObject::tr( "The dataset groups" ) );
  addParameter( datasetGroupsParam.release() );

  auto datasetTimeParam = std::make_unique<QgsProcessingParameterMeshDatasetTime>( u"DATASET_TIME"_s, QObject::tr( "Dataset time" ), u"INPUT"_s, u"DATASET_GROUPS"_s );
  datasetTimeParam->setHelp( QObject::tr( "The time range to take into account" ) );
  addParameter( datasetTimeParam.release() );

  auto crsOutputParam = std::make_unique<QgsProcessingParameterCrs>( u"CRS_OUTPUT"_s, QObject::tr( "Output coordinate system" ), QVariant(), true );
  crsOutputParam->setHelp( QObject::tr( "Coordinate Reference System to assign to the output" ) );
  addParameter( crsOutputParam.release() );

  QStringList exportVectorOptions;
  exportVectorOptions << QObject::tr( "Cartesian (x,y)" ) << QObject::tr( "Polar (magnitude,degree)" ) << QObject::tr( "Cartesian and Polar" );

  auto vectorOptionParam = std::make_unique<QgsProcessingParameterEnum>( u"VECTOR_OPTION"_s, QObject::tr( "Export vector option" ), exportVectorOptions, false, 0 );
  vectorOptionParam->setHelp( QObject::tr( "Coordinate type of vector value exportation." ) );
  addParameter( vectorOptionParam.release() );

  addParameter( new QgsProcessingParameterFeatureSink( u"OUTPUT"_s, QObject::tr( "Output vector layer" ), sinkType() ) );
}

static QgsInterval datasetRelativetime( const QVariant parameterTimeVariant, QgsMeshLayer *meshLayer, const QgsProcessingContext &context )
{
  QgsInterval relativeTime( 0 );
  QDateTime layerReferenceTime = static_cast<QgsMeshLayerTemporalProperties *>( meshLayer->temporalProperties() )->referenceTime();
  QString timeType = QgsProcessingParameterMeshDatasetTime::valueAsTimeType( parameterTimeVariant );

  if ( timeType == "dataset-time-step"_L1 )
  {
    QgsMeshDatasetIndex datasetIndex = QgsProcessingParameterMeshDatasetTime::timeValueAsDatasetIndex( parameterTimeVariant );
    relativeTime = meshLayer->datasetRelativeTime( datasetIndex );
  }
  else if ( timeType == "defined-date-time"_L1 )
  {
    QDateTime dateTime = QgsProcessingParameterMeshDatasetTime::timeValueAsDefinedDateTime( parameterTimeVariant );
    if ( dateTime.isValid() )
      relativeTime = QgsInterval( layerReferenceTime.secsTo( dateTime ) );
  }
  else if ( timeType == "current-context-time"_L1 )
  {
    QDateTime dateTime = context.currentTimeRange().begin();
    if ( dateTime.isValid() )
      relativeTime = QgsInterval( layerReferenceTime.secsTo( dateTime ) );
  }

  return relativeTime;
}


bool QgsExportMeshOnElement::prepareAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QgsMeshLayer *meshLayer = parameterAsMeshLayer( parameters, u"INPUT"_s, context );

  if ( !meshLayer || !meshLayer->isValid() )
    return false;

  if ( meshLayer->isEditable() )
    throw QgsProcessingException( QObject::tr( "Input mesh layer in edit mode is not supported" ) );

  QgsCoordinateReferenceSystem outputCrs = parameterAsCrs( parameters, u"CRS_OUTPUT"_s, context );
  if ( !outputCrs.isValid() )
    outputCrs = meshLayer->crs();
  mTransform = QgsCoordinateTransform( meshLayer->crs(), outputCrs, context.transformContext() );
  if ( !meshLayer->nativeMesh() )
    meshLayer->updateTriangularMesh( mTransform ); //necessary to load the native mesh

  mNativeMesh = *meshLayer->nativeMesh();

  QList<int> datasetGroups = QgsProcessingParameterMeshDatasetGroups::valueAsDatasetGroup( parameters.value( u"DATASET_GROUPS"_s ) );

  if ( feedback )
  {
    feedback->setProgressText( QObject::tr( "Preparing data" ) );
  }

  // Extract the date time used to export dataset values under a relative time
  QVariant parameterTimeVariant = parameters.value( u"DATASET_TIME"_s );
  QgsInterval relativeTime = datasetRelativetime( parameterTimeVariant, meshLayer, context );

  switch ( meshElementType() )
  {
    case QgsMesh::Face:
      mElementCount = mNativeMesh.faceCount();
      break;
    case QgsMesh::Vertex:
      mElementCount = mNativeMesh.vertexCount();
      break;
    case QgsMesh::Edge:
      mElementCount = mNativeMesh.edgeCount();
      break;
  }

  for ( int i = 0; i < datasetGroups.count(); ++i )
  {
    int groupIndex = datasetGroups.at( i );
    QgsMeshDatasetIndex datasetIndex = meshLayer->datasetIndexAtRelativeTime( relativeTime, groupIndex );

    DataGroup dataGroup;
    dataGroup.metadata = meshLayer->datasetGroupMetadata( datasetIndex );
    if ( supportedDataType().contains( dataGroup.metadata.dataType() ) )
    {
      dataGroup.datasetValues = meshLayer->datasetValues( datasetIndex, 0, mElementCount );
      mDataPerGroup.append( dataGroup );
    }
    if ( feedback )
      feedback->setProgress( 100 * i / datasetGroups.count() );
  }

  mExportVectorOption = parameterAsInt( parameters, u"VECTOR_OPTION"_s, context );

  return true;
}

QVariantMap QgsExportMeshOnElement::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  if ( feedback )
  {
    if ( feedback->isCanceled() )
      return QVariantMap();
    feedback->setProgress( 0 );
    feedback->setProgressText( QObject::tr( "Creating output vector layer" ) );
  }

  QList<QgsMeshDatasetGroupMetadata> metaList;
  metaList.reserve( mDataPerGroup.size() );
  for ( const DataGroup &dataGroup : std::as_const( mDataPerGroup ) )
    metaList.append( dataGroup.metadata );
  QgsFields fields = createFields( metaList, mExportVectorOption );

  QgsCoordinateReferenceSystem outputCrs = parameterAsCrs( parameters, u"CRS_OUTPUT"_s, context );
  QString identifier;
  std::unique_ptr<QgsFeatureSink> sink( parameterAsSink( parameters, u"OUTPUT"_s, context, identifier, fields, sinkGeometryType(), outputCrs ) );
  if ( !sink )
    return QVariantMap();

  if ( feedback )
  {
    if ( feedback->isCanceled() )
      return QVariantMap();
    feedback->setProgress( 0 );
    feedback->setProgressText( QObject::tr( "Creating points for each vertices" ) );
  }

  for ( int i = 0; i < mElementCount; ++i )
  {
    QgsAttributes attributes;
    for ( const DataGroup &dataGroup : std::as_const( mDataPerGroup ) )
    {
      const QgsMeshDatasetValue &value = dataGroup.datasetValues.value( i );
      addAttributes( value, attributes, dataGroup.metadata.isVector(), mExportVectorOption );
    }

    QgsFeature feat;
    QgsGeometry geom = meshElement( i );
    try
    {
      geom.transform( mTransform );
    }
    catch ( QgsCsException & )
    {
      geom = meshElement( i );
      if ( feedback )
        feedback->reportError( QObject::tr( "Could not transform point to destination CRS" ) );
    }
    feat.setGeometry( geom );
    feat.setAttributes( attributes );

    if ( !sink->addFeature( feat, QgsFeatureSink::FastInsert ) )
      throw QgsProcessingException( writeFeatureError( sink.get(), parameters, u"OUTPUT"_s ) );
    else
      feedback->featureAddedToSink( u"OUTPUT"_s );

    if ( feedback )
    {
      if ( feedback->isCanceled() )
        return QVariantMap();
      feedback->setProgress( 100 * i / mElementCount );
    }
  }

  sink->finalize();
  feedback->featureSinkFinalized( u"OUTPUT"_s );

  QVariantMap ret;
  ret[u"OUTPUT"_s] = identifier;

  return ret;
}

///
/// QgsExportMeshVerticesAlgorithm
///

QString QgsExportMeshVerticesAlgorithm::shortHelpString() const
{
  return QObject::tr( "This algorithm exports a mesh layer's vertices to a point vector layer, with the dataset values on vertices as attribute values." );
}

QString QgsExportMeshVerticesAlgorithm::shortDescription() const
{
  return QObject::tr( "Exports mesh vertices to a point vector layer." );
}

QString QgsExportMeshVerticesAlgorithm::name() const
{
  return u"exportmeshvertices"_s;
}

QString QgsExportMeshVerticesAlgorithm::displayName() const
{
  return QObject::tr( "Export mesh vertices" );
}

QStringList QgsExportMeshVerticesAlgorithm::tags() const
{
  return QObject::tr( "mesh,export,vertices,points,attributes,vector,dataset" ).split( ',' );
}

QgsProcessingAlgorithm *QgsExportMeshVerticesAlgorithm::createInstance() const
{
  return new QgsExportMeshVerticesAlgorithm();
}

QgsGeometry QgsExportMeshVerticesAlgorithm::meshElement( int index ) const
{
  QGS_MARK_ALGORITHM_SOURCE

  return QgsGeometry( new QgsPoint( mNativeMesh.vertex( index ) ) );
}

///
/// QgsExportMeshFacesAlgorithm
///

QString QgsExportMeshFacesAlgorithm::shortHelpString() const
{
  return QObject::tr( "This algorithm exports a mesh layer's faces to a polygon vector layer, with the dataset values on faces as attribute values." );
}

QString QgsExportMeshFacesAlgorithm::shortDescription() const
{
  return QObject::tr( "Exports mesh faces to a polygon vector layer." );
}

QString QgsExportMeshFacesAlgorithm::name() const
{
  return u"exportmeshfaces"_s;
}

QString QgsExportMeshFacesAlgorithm::displayName() const
{
  return QObject::tr( "Export mesh faces" );
}

QStringList QgsExportMeshFacesAlgorithm::tags() const
{
  return QObject::tr( "mesh,export,faces,polygons,attributes,vector,dataset" ).split( ',' );
}

QgsProcessingAlgorithm *QgsExportMeshFacesAlgorithm::createInstance() const
{
  return new QgsExportMeshFacesAlgorithm();
}

QgsGeometry QgsExportMeshFacesAlgorithm::meshElement( int index ) const
{
  QGS_MARK_ALGORITHM_SOURCE

  const QgsMeshFace &face = mNativeMesh.face( index );
  QVector<QgsPoint> vertices( face.size() );
  for ( int i = 0; i < face.size(); ++i )
    vertices[i] = mNativeMesh.vertex( face.at( i ) );
  auto polygon = std::make_unique<QgsPolygon>();
  polygon->setExteriorRing( new QgsLineString( vertices ) );
  return QgsGeometry( polygon.release() );
}

///
/// QgsExportMeshEdgesAlgorithm
///

QString QgsExportMeshEdgesAlgorithm::shortHelpString() const
{
  return QObject::tr( "This algorithm exports a mesh layer's edges to a line vector layer, with the dataset values on edges as attribute values." );
}

QString QgsExportMeshEdgesAlgorithm::shortDescription() const
{
  return QObject::tr( "Exports mesh edges to a line vector layer." );
}

QString QgsExportMeshEdgesAlgorithm::name() const
{
  return u"exportmeshedges"_s;
}

QString QgsExportMeshEdgesAlgorithm::displayName() const
{
  return QObject::tr( "Export mesh edges" );
}

QStringList QgsExportMeshEdgesAlgorithm::tags() const
{
  return QObject::tr( "mesh,export,edges,lines,attributes,vector,dataset" ).split( ',' );
}

QgsProcessingAlgorithm *QgsExportMeshEdgesAlgorithm::createInstance() const
{
  return new QgsExportMeshEdgesAlgorithm();
}

QgsGeometry QgsExportMeshEdgesAlgorithm::meshElement( int index ) const
{
  QGS_MARK_ALGORITHM_SOURCE

  const QgsMeshEdge &edge = mNativeMesh.edge( index );
  QVector<QgsPoint> vertices( 2 );
  vertices[0] = mNativeMesh.vertex( edge.first );
  vertices[1] = mNativeMesh.vertex( edge.second );
  return QgsGeometry( new QgsLineString( vertices ) );
}

///
/// QgsExportMeshOnGridAlgorithm
///

QString QgsExportMeshOnGridAlgorithm::name() const
{
  return u"exportmeshongrid"_s;
}

QString QgsExportMeshOnGridAlgorithm::displayName() const
{
  return QObject::tr( "Export mesh on grid" );
}

QStringList QgsExportMeshOnGridAlgorithm::tags() const
{
  return QObject::tr( "mesh,export,grid,regular,points,attributes,vector,dataset,interpolation" ).split( ',' );
}

QString QgsExportMeshOnGridAlgorithm::group() const
{
  return QObject::tr( "Mesh" );
}

QString QgsExportMeshOnGridAlgorithm::groupId() const
{
  return u"mesh"_s;
}

QString QgsExportMeshOnGridAlgorithm::shortHelpString() const
{
  return QObject::tr(
    "This algorithm exports a mesh layer's dataset values to a gridded point vector layer, with the dataset values on each point as attribute values.\n"
    "For data on volume (3D stacked dataset values), the exported dataset values are averaged on faces using the method defined in the mesh layer properties (default is Multi level averaging "
    "method).\n"
    "1D meshes are not supported."
  );
}

QString QgsExportMeshOnGridAlgorithm::shortDescription() const
{
  return QObject::tr( "Exports mesh dataset values to a gridded point vector layer." );
}

QgsProcessingAlgorithm *QgsExportMeshOnGridAlgorithm::createInstance() const
{
  return new QgsExportMeshOnGridAlgorithm();
}

void QgsExportMeshOnGridAlgorithm::initAlgorithm( const QVariantMap &configuration )
{
  Q_UNUSED( configuration );

  addParameter( new QgsProcessingParameterMeshLayer( u"INPUT"_s, QObject::tr( "Input mesh layer" ) ) );

  auto datasetGroupsParam = std::make_unique<QgsProcessingParameterMeshDatasetGroups>( u"DATASET_GROUPS"_s, QObject::tr( "Dataset groups" ), u"INPUT"_s, supportedDataType() );
  datasetGroupsParam->setHelp( QObject::tr( "The dataset groups" ) );
  addParameter( datasetGroupsParam.release() );

  auto datasetTimeParam = std::make_unique<QgsProcessingParameterMeshDatasetTime>( u"DATASET_TIME"_s, QObject::tr( "Dataset time" ), u"INPUT"_s, u"DATASET_GROUPS"_s );
  datasetTimeParam->setHelp( QObject::tr( "The time range to take into account" ) );
  addParameter( datasetTimeParam.release() );

  auto extentParam = std::make_unique<QgsProcessingParameterExtent>( u"EXTENT"_s, QObject::tr( "Extent" ), QVariant(), true );
  extentParam->setHelp( QObject::tr( "Specify the spatial extent on which to process the data." ) );
  addParameter( extentParam.release() );

  auto gridSpacingParam = std::make_unique<QgsProcessingParameterDistance>( u"GRID_SPACING"_s, QObject::tr( "Grid spacing" ), 10, u"INPUT"_s, false );
  gridSpacingParam->setHelp( QObject::tr( "Spacing between the sample points to use" ) );
  addParameter( gridSpacingParam.release() );

  auto crsOutputParam = std::make_unique<QgsProcessingParameterCrs>( u"CRS_OUTPUT"_s, QObject::tr( "Output coordinate system" ), QVariant(), true );
  crsOutputParam->setHelp( QObject::tr( "Coordinate Reference System to assign to the output" ) );
  addParameter( crsOutputParam.release() );

  QStringList exportVectorOptions;
  exportVectorOptions << QObject::tr( "Cartesian (x,y)" ) << QObject::tr( "Polar (magnitude,degree)" ) << QObject::tr( "Cartesian and Polar" );

  auto vectorOptionParam = std::make_unique<QgsProcessingParameterEnum>( u"VECTOR_OPTION"_s, QObject::tr( "Export vector option" ), exportVectorOptions, false, 0 );
  vectorOptionParam->setHelp( QObject::tr( "Coordinate type of vector value exportation." ) );
  addParameter( vectorOptionParam.release() );

  addParameter( new QgsProcessingParameterFeatureSink( u"OUTPUT"_s, QObject::tr( "Output vector layer" ), Qgis::ProcessingSourceType::VectorPoint ) );
}

static void extractDatasetValues(
  const QList<int> &datasetGroups,
  QgsMeshLayer *meshLayer,
  const QgsMesh &nativeMesh,
  const QgsInterval &relativeTime,
  const QSet<int> supportedDataType,
  QList<DataGroup> &datasetPerGroup,
  QgsProcessingFeedback *feedback
)
{
  for ( int i = 0; i < datasetGroups.count(); ++i )
  {
    int groupIndex = datasetGroups.at( i );
    QgsMeshDatasetIndex datasetIndex = meshLayer->datasetIndexAtRelativeTime( relativeTime, groupIndex );

    DataGroup dataGroup;
    dataGroup.metadata = meshLayer->datasetGroupMetadata( datasetIndex );
    if ( supportedDataType.contains( dataGroup.metadata.dataType() ) )
    {
      int valueCount = dataGroup.metadata.dataType() == QgsMeshDatasetGroupMetadata::DataOnVertices ? nativeMesh.vertices.count() : nativeMesh.faceCount();
      dataGroup.datasetValues = meshLayer->datasetValues( datasetIndex, 0, valueCount );
      dataGroup.activeFaces = meshLayer->areFacesActive( datasetIndex, 0, nativeMesh.faceCount() );
      if ( dataGroup.metadata.dataType() == QgsMeshDatasetGroupMetadata::DataOnVolumes )
      {
        dataGroup.dataset3dStakedValue = meshLayer->dataset3dValues( datasetIndex, 0, valueCount );
      }
      datasetPerGroup.append( dataGroup );
    }
    if ( feedback )
      feedback->setProgress( 100 * i / datasetGroups.count() );
  }
}

bool QgsExportMeshOnGridAlgorithm::prepareAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QgsMeshLayer *meshLayer = parameterAsMeshLayer( parameters, u"INPUT"_s, context );

  if ( !meshLayer || !meshLayer->isValid() )
    return false;

  QgsCoordinateReferenceSystem outputCrs = parameterAsCrs( parameters, u"CRS_OUTPUT"_s, context );
  if ( !outputCrs.isValid() )
    outputCrs = meshLayer->crs();
  mTransform = QgsCoordinateTransform( meshLayer->crs(), outputCrs, context.transformContext() );
  if ( !meshLayer->nativeMesh() )
    meshLayer->updateTriangularMesh( mTransform ); //necessary to load the native mesh

  const QgsMesh &nativeMesh = *meshLayer->nativeMesh();

  QList<int> datasetGroups = QgsProcessingParameterMeshDatasetGroups::valueAsDatasetGroup( parameters.value( u"DATASET_GROUPS"_s ) );

  if ( feedback )
  {
    feedback->setProgressText( QObject::tr( "Preparing data" ) );
  }

  // Extract the date time used to export dataset values under a relative time
  QVariant parameterTimeVariant = parameters.value( u"DATASET_TIME"_s );
  QgsInterval relativeTime = datasetRelativetime( parameterTimeVariant, meshLayer, context );

  extractDatasetValues( datasetGroups, meshLayer, nativeMesh, relativeTime, supportedDataType(), mDataPerGroup, feedback );
  mTriangularMesh.update( meshLayer->nativeMesh(), mTransform );

  mExportVectorOption = parameterAsInt( parameters, u"VECTOR_OPTION"_s, context );

  return true;
}

QVariantMap QgsExportMeshOnGridAlgorithm::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  if ( feedback )
  {
    if ( feedback->isCanceled() )
      return QVariantMap();
    feedback->setProgress( 0 );
    feedback->setProgressText( QObject::tr( "Creating output vector layer" ) );
  }

  //First, if present, average 3D staked dataset value to 2D face value
  const QgsMesh3DAveragingMethod *avgMethod = mLayerRendererSettings.averagingMethod();
  for ( DataGroup &dataGroup : mDataPerGroup )
  {
    if ( dataGroup.dataset3dStakedValue.isValid() )
      dataGroup.datasetValues = avgMethod->calculate( dataGroup.dataset3dStakedValue );
  }

  QList<QgsMeshDatasetGroupMetadata> metaList;
  metaList.reserve( mDataPerGroup.size() );
  for ( const DataGroup &dataGroup : std::as_const( mDataPerGroup ) )
    metaList.append( dataGroup.metadata );
  QgsFields fields = createFields( metaList, mExportVectorOption );

  //create sink
  QgsCoordinateReferenceSystem outputCrs = parameterAsCrs( parameters, u"CRS_OUTPUT"_s, context );
  QString identifier;
  std::unique_ptr<QgsFeatureSink> sink( parameterAsSink( parameters, u"OUTPUT"_s, context, identifier, fields, Qgis::WkbType::Point, outputCrs ) );
  if ( !sink )
    return QVariantMap();

  if ( feedback )
  {
    if ( feedback->isCanceled() )
      return QVariantMap();
    feedback->setProgress( 0 );
    feedback->setProgressText( QObject::tr( "Creating gridded points" ) );
  }

  // grid definition
  const double gridSpacing = parameterAsDouble( parameters, u"GRID_SPACING"_s, context );
  if ( qgsDoubleNear( gridSpacing, 0 ) )
  {
    throw QgsProcessingException( QObject::tr( "Grid spacing cannot be 0" ) );
  }

  QgsRectangle extent = parameterAsExtent( parameters, u"EXTENT"_s, context );
  if ( extent.isEmpty() )
    extent = mTriangularMesh.extent();
  int pointXCount = int( extent.width() / gridSpacing ) + 1;
  int pointYCount = int( extent.height() / gridSpacing ) + 1;

  for ( int ix = 0; ix < pointXCount; ++ix )
  {
    for ( int iy = 0; iy < pointYCount; ++iy )
    {
      QgsPoint point( extent.xMinimum() + ix * gridSpacing, extent.yMinimum() + iy * gridSpacing );
      int triangularFaceIndex = mTriangularMesh.faceIndexForPoint_v2( point );
      if ( triangularFaceIndex >= 0 )
      {
        //extract dataset values for the point
        QgsAttributes attributes;
        int nativeFaceIndex = mTriangularMesh.trianglesToNativeFaces().at( triangularFaceIndex );
        for ( int i = 0; i < mDataPerGroup.count(); ++i )
        {
          const DataGroup &dataGroup = mDataPerGroup.at( i );
          bool faceActive = dataGroup.activeFaces.active( nativeFaceIndex );
          if ( !faceActive )
            continue;
          QgsMeshDatasetValue value = extractDatasetValue( point, nativeFaceIndex, triangularFaceIndex, mTriangularMesh, dataGroup.activeFaces, dataGroup.datasetValues, dataGroup.metadata );

          if ( dataGroup.metadata.isVector() )
          {
            QVector<double> vector = vectorValue( dataGroup.datasetValues.value( i ), mExportVectorOption );
            for ( double v : vector )
            {
              attributes.append( v );
            }
          }
          else
            attributes.append( value.scalar() );
        }
        QgsFeature feat;
        QgsGeometry geom( point.clone() );
        try
        {
          geom.transform( mTransform );
        }
        catch ( QgsCsException & )
        {
          geom = QgsGeometry( point.clone() );
          feedback->reportError( QObject::tr( "Could not transform point to destination CRS" ) );
        }
        feat.setGeometry( geom );
        feat.setAttributes( attributes );

        if ( !sink->addFeature( feat, QgsFeatureSink::FastInsert ) )
        {
          throw QgsProcessingException( writeFeatureError( sink.get(), parameters, QString() ) );
        }
        else
        {
          feedback->featureAddedToSink( u"OUTPUT"_s );
        }
      }
    }
  }

  sink->finalize();
  feedback->featureSinkFinalized( u"OUTPUT"_s );

  QVariantMap ret;
  ret[u"OUTPUT"_s] = identifier;

  return ret;
}

QSet<int> QgsExportMeshOnGridAlgorithm::supportedDataType()
{
  return QSet<int>( { QgsMeshDatasetGroupMetadata::DataOnVertices, QgsMeshDatasetGroupMetadata::DataOnFaces, QgsMeshDatasetGroupMetadata::DataOnVolumes } );
}

///
/// QgsMeshRasterizeAlgorithm
///

QString QgsMeshRasterizeAlgorithm::name() const
{
  return u"meshrasterize"_s;
}

QString QgsMeshRasterizeAlgorithm::displayName() const
{
  return QObject::tr( "Rasterize mesh dataset" );
}

QStringList QgsMeshRasterizeAlgorithm::tags() const
{
  return QObject::tr( "mesh,rasterize,raster,convert,grid,export,dataset" ).split( ',' );
}

QString QgsMeshRasterizeAlgorithm::group() const
{
  return QObject::tr( "Mesh" );
}

QString QgsMeshRasterizeAlgorithm::groupId() const
{
  return u"mesh"_s;
}

QString QgsMeshRasterizeAlgorithm::shortHelpString() const
{
  return QObject::tr(
    "This algorithm creates a raster layer from a mesh dataset.\n"
    "For data on volume (3D stacked dataset values), the exported dataset values are averaged on faces using the method defined in the mesh layer properties (default is Multi level averaging "
    "method).\n"
    "1D meshes are not supported."
  );
}

QString QgsMeshRasterizeAlgorithm::shortDescription() const
{
  return QObject::tr( "Creates a raster layer from a mesh dataset." );
}

QgsProcessingAlgorithm *QgsMeshRasterizeAlgorithm::createInstance() const
{
  return new QgsMeshRasterizeAlgorithm();
}

void QgsMeshRasterizeAlgorithm::initAlgorithm( const QVariantMap &configuration )
{
  Q_UNUSED( configuration );

  addParameter( new QgsProcessingParameterMeshLayer( u"INPUT"_s, QObject::tr( "Input mesh layer" ) ) );

  auto datasetGroupsParam = std::make_unique<QgsProcessingParameterMeshDatasetGroups>( u"DATASET_GROUPS"_s, QObject::tr( "Dataset groups" ), u"INPUT"_s, supportedDataType(), true );
  datasetGroupsParam->setHelp( QObject::tr( "The dataset groups" ) );
  addParameter( datasetGroupsParam.release() );

  auto datasetTimeParam = std::make_unique<QgsProcessingParameterMeshDatasetTime>( u"DATASET_TIME"_s, QObject::tr( "Dataset time" ), u"INPUT"_s, u"DATASET_GROUPS"_s );
  datasetTimeParam->setHelp( QObject::tr( "The time range to take into account" ) );
  addParameter( datasetTimeParam.release() );

  auto extentParam = std::make_unique<QgsProcessingParameterExtent>( u"EXTENT"_s, QObject::tr( "Extent" ), QVariant(), true );
  extentParam->setHelp( QObject::tr( "Specify the spatial extent on which to process the data." ) );
  addParameter( extentParam.release() );

  auto pixelSizeParam = std::make_unique<QgsProcessingParameterDistance>( u"PIXEL_SIZE"_s, QObject::tr( "Pixel size" ), 1, u"INPUT"_s, false );
  pixelSizeParam->setHelp( QObject::tr( "Pixel size of the output raster layer." ) );
  addParameter( pixelSizeParam.release() );

  auto crsOutputParam = std::make_unique<QgsProcessingParameterCrs>( u"CRS_OUTPUT"_s, QObject::tr( "Output coordinate system" ), QVariant(), true );
  crsOutputParam->setHelp( QObject::tr( "Coordinate Reference System to assign to the output" ) );
  addParameter( crsOutputParam.release() );

  // backwards compatibility parameter
  // TODO QGIS 5: remove parameter and related logic
  auto createOptsParam = std::make_unique<QgsProcessingParameterString>( u"CREATE_OPTIONS"_s, QObject::tr( "Creation options" ), QVariant(), false, true );
  createOptsParam->setMetadata( QVariantMap( { { u"widget_wrapper"_s, QVariantMap( { { u"widget_type"_s, u"rasteroptions"_s } } ) } } ) );
  createOptsParam->setFlags( createOptsParam->flags() | Qgis::ProcessingParameterFlag::Hidden );
  addParameter( createOptsParam.release() );

  auto creationOptsParam = std::make_unique<QgsProcessingParameterString>( u"CREATION_OPTIONS"_s, QObject::tr( "Creation options" ), QVariant(), false, true );
  creationOptsParam->setHelp(
    QObject::tr( "For adding one or more creation options that control the raster to be created (colors, block size, file compression…)." )
    + "\n"
    + QObject::tr( "The options are GDAL driver specific and should be compatible with the output raster format." )
    + "\n\n"
    + QObject::tr( "In Batch Process and Model Designer multiple options should be separated with a pipe character (|)." )
  );
  creationOptsParam->setMetadata( QVariantMap( { { u"widget_wrapper"_s, QVariantMap( { { u"widget_type"_s, u"rasteroptions"_s } } ) } } ) );
  creationOptsParam->setFlags( creationOptsParam->flags() | Qgis::ProcessingParameterFlag::Advanced );
  addParameter( creationOptsParam.release() );

  addParameter( new QgsProcessingParameterRasterDestination( u"OUTPUT"_s, QObject::tr( "Output raster layer" ) ) );
}

bool QgsMeshRasterizeAlgorithm::prepareAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QgsMeshLayer *meshLayer = parameterAsMeshLayer( parameters, u"INPUT"_s, context );

  if ( !meshLayer || !meshLayer->isValid() )
    return false;

  QgsCoordinateReferenceSystem outputCrs = parameterAsCrs( parameters, u"CRS_OUTPUT"_s, context );
  if ( !outputCrs.isValid() )
    outputCrs = meshLayer->crs();
  mTransform = QgsCoordinateTransform( meshLayer->crs(), outputCrs, context.transformContext() );
  if ( !meshLayer->nativeMesh() )
    meshLayer->updateTriangularMesh( mTransform ); //necessary to load the native mesh

  mTriangularMesh.update( meshLayer->nativeMesh(), mTransform );

  QList<int> datasetGroups = QgsProcessingParameterMeshDatasetGroups::valueAsDatasetGroup( parameters.value( u"DATASET_GROUPS"_s ) );

  if ( feedback )
  {
    feedback->setProgressText( QObject::tr( "Preparing data" ) );
  }

  // Extract the date time used to export dataset values under a relative time
  QVariant parameterTimeVariant = parameters.value( u"DATASET_TIME"_s );
  QgsInterval relativeTime = datasetRelativetime( parameterTimeVariant, meshLayer, context );

  extractDatasetValues( datasetGroups, meshLayer, *meshLayer->nativeMesh(), relativeTime, supportedDataType(), mDataPerGroup, feedback );

  mLayerRendererSettings = meshLayer->rendererSettings();

  return true;
}

QVariantMap QgsMeshRasterizeAlgorithm::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  if ( feedback )
  {
    if ( feedback->isCanceled() )
      return QVariantMap();
    feedback->setProgress( 0 );
    feedback->setProgressText( QObject::tr( "Creating raster layer" ) );
  }

  //First, if present, average 3D staked dataset value to 2D face value
  const QgsMesh3DAveragingMethod *avgMethod = mLayerRendererSettings.averagingMethod();
  for ( DataGroup &dataGroup : mDataPerGroup )
  {
    if ( dataGroup.dataset3dStakedValue.isValid() )
      dataGroup.datasetValues = avgMethod->calculate( dataGroup.dataset3dStakedValue, feedback );
  }

  if ( feedback && feedback->isCanceled() )
    return {};

  // create raster
  const double pixelSize = parameterAsDouble( parameters, u"PIXEL_SIZE"_s, context );
  if ( qgsDoubleNear( pixelSize, 0 ) )
  {
    throw QgsProcessingException( QObject::tr( "Pixel size cannot be 0" ) );
  }

  QgsRectangle extent = parameterAsExtent( parameters, u"EXTENT"_s, context );
  if ( extent.isEmpty() )
    extent = mTriangularMesh.extent();

  int width = extent.width() / pixelSize;
  int height = extent.height() / pixelSize;

  QString creationOptions = parameterAsString( parameters, u"CREATION_OPTIONS"_s, context ).trimmed();
  // handle backwards compatibility parameter CREATE_OPTIONS
  const QString optionsString = parameterAsString( parameters, u"CREATE_OPTIONS"_s, context );
  if ( !optionsString.isEmpty() )
    creationOptions = optionsString;

  const QString fileName = parameterAsOutputLayer( parameters, u"OUTPUT"_s, context );
  const QString outputFormat = parameterAsOutputRasterFormat( parameters, u"OUTPUT"_s, context );
  QgsRasterFileWriter rasterFileWriter( fileName );
  rasterFileWriter.setOutputProviderKey( u"gdal"_s );
  if ( !creationOptions.isEmpty() )
  {
    rasterFileWriter.setCreationOptions( creationOptions.split( '|' ) );
  }
  rasterFileWriter.setOutputFormat( outputFormat );

  std::unique_ptr<QgsRasterDataProvider> rasterDataProvider( rasterFileWriter.createMultiBandRaster( Qgis::DataType::Float64, width, height, extent, mTransform.destinationCrs(), mDataPerGroup.count() ) );
  if ( !rasterDataProvider )
    throw QgsProcessingException( QObject::tr( "Could not create raster output: %1" ).arg( fileName ) );
  if ( !rasterDataProvider->isEditable() && !rasterDataProvider->setEditable( true ) )
    throw QgsProcessingException( QObject::tr( "Could not create raster output: %1" ).arg( rasterDataProvider->error().summary() ) );

  const bool hasReportsDuringClose = rasterDataProvider->hasReportsDuringClose();
  const double maxProgressDuringBlockWriting = hasReportsDuringClose ? 50.0 : 100.0;

  for ( int i = 0; i < mDataPerGroup.count(); ++i )
  {
    const DataGroup &dataGroup = mDataPerGroup.at( i );
    QgsRasterBlockFeedback rasterBlockFeedBack;
    if ( feedback )
      QObject::connect( feedback, &QgsFeedback::canceled, &rasterBlockFeedBack, &QgsRasterBlockFeedback::cancel, Qt::DirectConnection );

    if ( dataGroup.datasetValues.isValid() )
    {
      std::unique_ptr<QgsRasterBlock> block(
        QgsMeshUtils::exportRasterBlock( mTriangularMesh, dataGroup.datasetValues, dataGroup.activeFaces, dataGroup.metadata.dataType(), mTransform, pixelSize, extent, &rasterBlockFeedBack )
      );

      if ( feedback && feedback->isCanceled() )
        return {};

      if ( !rasterDataProvider->writeBlock( block.get(), i + 1 ) )
      {
        throw QgsProcessingException( QObject::tr( "Could not write raster block: %1" ).arg( rasterDataProvider->error().summary() ) );
      }
      rasterDataProvider->setNoDataValue( i + 1, block->noDataValue() );
    }
    else
      rasterDataProvider->setNoDataValue( i + 1, std::numeric_limits<double>::quiet_NaN() );

    if ( feedback )
    {
      if ( feedback->isCanceled() )
        return QVariantMap();
      feedback->setProgress( maxProgressDuringBlockWriting * i / mDataPerGroup.count() );
    }
  }

  rasterDataProvider->setEditable( false );

  if ( feedback )
    feedback->setProgress( maxProgressDuringBlockWriting );

  if ( feedback && hasReportsDuringClose )
  {
    std::unique_ptr<QgsFeedback> scaledFeedback( QgsFeedback::createScaledFeedback( feedback, maxProgressDuringBlockWriting, 100.0 ) );
    if ( !rasterDataProvider->closeWithProgress( scaledFeedback.get() ) )
    {
      if ( feedback->isCanceled() )
        return {};
      throw QgsProcessingException( QObject::tr( "Could not write raster dataset" ) );
    }
  }

  QVariantMap ret;
  ret[u"OUTPUT"_s] = fileName;

  return ret;
}

QSet<int> QgsMeshRasterizeAlgorithm::supportedDataType()
{
  return QSet<int>( { QgsMeshDatasetGroupMetadata::DataOnVertices, QgsMeshDatasetGroupMetadata::DataOnFaces, QgsMeshDatasetGroupMetadata::DataOnVolumes } );
}

///
/// QgsMeshContoursAlgorithm
///

QString QgsMeshContoursAlgorithm::name() const
{
  return u"meshcontours"_s;
}

QString QgsMeshContoursAlgorithm::displayName() const
{
  return QObject::tr( "Export contours" );
}

QStringList QgsMeshContoursAlgorithm::tags() const
{
  return QObject::tr( "mesh,contours,isolines,lines,polygons,scalar,elevation,vector" ).split( ',' );
}

QString QgsMeshContoursAlgorithm::group() const
{
  return QObject::tr( "Mesh" );
}

QString QgsMeshContoursAlgorithm::groupId() const
{
  return u"mesh"_s;
}

QString QgsMeshContoursAlgorithm::shortHelpString() const
{
  return QObject::tr( "This algorithm creates contours as a vector layer from a mesh scalar dataset." );
}

QString QgsMeshContoursAlgorithm::shortDescription() const
{
  return QObject::tr( "Creates contours as vector layer from mesh scalar dataset." );
}

QgsProcessingAlgorithm *QgsMeshContoursAlgorithm::createInstance() const
{
  return new QgsMeshContoursAlgorithm();
}

void QgsMeshContoursAlgorithm::initAlgorithm( const QVariantMap &configuration )
{
  Q_UNUSED( configuration );

  addParameter( new QgsProcessingParameterMeshLayer( u"INPUT"_s, QObject::tr( "Input mesh layer" ) ) );

  auto datasetGroupsParam = std::make_unique<QgsProcessingParameterMeshDatasetGroups>( u"DATASET_GROUPS"_s, QObject::tr( "Dataset groups" ), u"INPUT"_s, supportedDataType() );
  datasetGroupsParam->setHelp( QObject::tr( "The dataset groups" ) );
  addParameter( datasetGroupsParam.release() );

  auto datasetTimeParam = std::make_unique<QgsProcessingParameterMeshDatasetTime>( u"DATASET_TIME"_s, QObject::tr( "Dataset time" ), u"INPUT"_s, u"DATASET_GROUPS"_s );
  datasetTimeParam->setHelp( QObject::tr( "The time range to take into account" ) );
  addParameter( datasetTimeParam.release() );

  auto incrementParam = std::make_unique<QgsProcessingParameterNumber>( u"INCREMENT"_s, QObject::tr( "Increment between contour levels" ), Qgis::ProcessingNumberParameterType::Double, QVariant(), true );
  incrementParam->setHelp( QObject::tr( "Interval between generated levels." ) );
  addParameter( incrementParam.release() );

  auto minimumParam = std::make_unique<QgsProcessingParameterNumber>( u"MINIMUM"_s, QObject::tr( "Minimum contour level" ), Qgis::ProcessingNumberParameterType::Double, QVariant(), true );
  minimumParam->setHelp( QObject::tr( "Starting level values of contours. No generated levels will be lower than this value." ) );
  addParameter( minimumParam.release() );

  auto maximumParam = std::make_unique<QgsProcessingParameterNumber>( u"MAXIMUM"_s, QObject::tr( "Maximum contour level" ), Qgis::ProcessingNumberParameterType::Double, QVariant(), true );
  maximumParam->setHelp( QObject::tr( "Maximum values of contours, i.e. no generated levels will be greater than this value." ) );
  addParameter( maximumParam.release() );

  auto contourLevelList = std::make_unique<QgsProcessingParameterString>( u"CONTOUR_LEVEL_LIST"_s, QObject::tr( "List of contours level" ), QVariant(), false, true );
  contourLevelList->setHelp( QObject::tr( "Comma separated list of values to export. If filled, the increment, minimum and maximum settings are ignored." ) );
  addParameter( contourLevelList.release() );

  auto crsOutputParam = std::make_unique<QgsProcessingParameterCrs>( u"CRS_OUTPUT"_s, QObject::tr( "Output coordinate system" ), QVariant(), true );
  crsOutputParam->setHelp( QObject::tr( "Coordinate Reference System to assign to the output" ) );
  addParameter( crsOutputParam.release() );

  auto outputLinesParam = std::make_unique<QgsProcessingParameterFeatureSink>( u"OUTPUT_LINES"_s, QObject::tr( "Exported contour lines" ), Qgis::ProcessingSourceType::VectorLine );
  outputLinesParam->setHelp( QObject::tr( "Specify the output line layer representing the contours of the mesh layer." ) );
  addParameter( outputLinesParam.release() );

  auto outputPolygonsParam = std::make_unique<QgsProcessingParameterFeatureSink>( u"OUTPUT_POLYGONS"_s, QObject::tr( "Exported contour polygons" ), Qgis::ProcessingSourceType::VectorPolygon );
  outputPolygonsParam->setHelp( QObject::tr( "Specify the output polygon layer representing the contours of the mesh layer." ) );
  addParameter( outputPolygonsParam.release() );
}

bool QgsMeshContoursAlgorithm::prepareAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QgsMeshLayer *meshLayer = parameterAsMeshLayer( parameters, u"INPUT"_s, context );

  if ( !meshLayer || !meshLayer->isValid() )
    return false;

  QgsCoordinateReferenceSystem outputCrs = parameterAsCrs( parameters, u"CRS_OUTPUT"_s, context );
  if ( !outputCrs.isValid() )
    outputCrs = meshLayer->crs();
  mTransform = QgsCoordinateTransform( meshLayer->crs(), outputCrs, context.transformContext() );
  if ( !meshLayer->nativeMesh() )
    meshLayer->updateTriangularMesh( mTransform ); //necessary to load the native mesh

  mTriangularMesh.update( meshLayer->nativeMesh(), mTransform );
  mNativeMesh = *meshLayer->nativeMesh();

  // Prepare levels
  mLevels.clear();
  // First, try with the levels list
  QString levelsString = parameterAsString( parameters, u"CONTOUR_LEVEL_LIST"_s, context );
  if ( !levelsString.isEmpty() )
  {
    QStringList levelStringList = levelsString.split( ',' );
    if ( !levelStringList.isEmpty() )
    {
      for ( const QString &stringVal : levelStringList )
      {
        bool ok;
        double val = stringVal.toDouble( &ok );
        if ( ok )
          mLevels.append( val );
        else
          throw QgsProcessingException( QObject::tr( "Invalid format for level values, must be numbers separated with comma" ) );

        if ( mLevels.count() >= 2 )
          if ( mLevels.last() <= mLevels.at( mLevels.count() - 2 ) )
            throw QgsProcessingException( QObject::tr( "Invalid format for level values, must be different numbers and in increasing order" ) );
      }
    }
  }

  if ( mLevels.isEmpty() )
  {
    double minimum = parameterAsDouble( parameters, u"MINIMUM"_s, context );
    double maximum = parameterAsDouble( parameters, u"MAXIMUM"_s, context );
    double interval = parameterAsDouble( parameters, u"INCREMENT"_s, context );

    if ( interval <= 0 )
      throw QgsProcessingException( QObject::tr( "Invalid interval value, must be greater than zero" ) );

    if ( minimum >= maximum )
      throw QgsProcessingException( QObject::tr( "Invalid minimum and maximum values, minimum must be lesser than maximum" ) );

    if ( interval > ( maximum - minimum ) )
      throw QgsProcessingException( QObject::tr( "Invalid minimum, maximum and interval values, difference between minimum and maximum must be greater or equal than interval" ) );

    int intervalCount = ( maximum - minimum ) / interval;

    mLevels.reserve( intervalCount );
    for ( int i = 0; i < intervalCount; ++i )
    {
      mLevels.append( minimum + i * interval );
    }
  }

  // Prepare data
  QList<int> datasetGroups = QgsProcessingParameterMeshDatasetGroups::valueAsDatasetGroup( parameters.value( u"DATASET_GROUPS"_s ) );

  if ( feedback )
  {
    feedback->setProgressText( QObject::tr( "Preparing data" ) );
  }

  // Extract the date time used to export dataset values under a relative time
  QVariant parameterTimeVariant = parameters.value( u"DATASET_TIME"_s );
  QgsInterval relativeTime = datasetRelativetime( parameterTimeVariant, meshLayer, context );

  mDateTimeString = meshLayer->formatTime( relativeTime.hours() );

  extractDatasetValues( datasetGroups, meshLayer, mNativeMesh, relativeTime, supportedDataType(), mDataPerGroup, feedback );

  mLayerRendererSettings = meshLayer->rendererSettings();

  return true;
}

QVariantMap QgsMeshContoursAlgorithm::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  //First, if present, average 3D staked dataset value to 2D face value
  const QgsMesh3DAveragingMethod *avgMethod = mLayerRendererSettings.averagingMethod();
  for ( DataGroup &dataGroup : mDataPerGroup )
  {
    if ( dataGroup.dataset3dStakedValue.isValid() )
      dataGroup.datasetValues = avgMethod->calculate( dataGroup.dataset3dStakedValue );
  }

  // Create vector layers
  QgsFields polygonFields;
  QgsFields lineFields;
  polygonFields.append( QgsField( QObject::tr( "group" ), QMetaType::Type::QString ) );
  polygonFields.append( QgsField( QObject::tr( "time" ), QMetaType::Type::QString ) );
  polygonFields.append( QgsField( QObject::tr( "min_value" ), QMetaType::Type::Double ) );
  polygonFields.append( QgsField( QObject::tr( "max_value" ), QMetaType::Type::Double ) );
  lineFields.append( QgsField( QObject::tr( "group" ), QMetaType::Type::QString ) );
  lineFields.append( QgsField( QObject::tr( "time" ), QMetaType::Type::QString ) );
  lineFields.append( QgsField( QObject::tr( "value" ), QMetaType::Type::Double ) );

  QgsCoordinateReferenceSystem outputCrs = parameterAsCrs( parameters, u"CRS_OUTPUT"_s, context );

  QString lineIdentifier;
  QString polygonIdentifier;
  std::unique_ptr<QgsFeatureSink> sinkPolygons( parameterAsSink( parameters, u"OUTPUT_POLYGONS"_s, context, polygonIdentifier, polygonFields, Qgis::WkbType::PolygonZ, outputCrs ) );
  std::unique_ptr<QgsFeatureSink> sinkLines( parameterAsSink( parameters, u"OUTPUT_LINES"_s, context, lineIdentifier, lineFields, Qgis::WkbType::LineStringZ, outputCrs ) );

  if ( !sinkLines || !sinkPolygons )
    return QVariantMap();


  for ( int i = 0; i < mDataPerGroup.count(); ++i )
  {
    DataGroup dataGroup = mDataPerGroup.at( i );
    bool scalarDataOnVertices = dataGroup.metadata.dataType() == QgsMeshDatasetGroupMetadata::DataOnVertices;
    int count = scalarDataOnVertices ? mNativeMesh.vertices.count() : mNativeMesh.faces.count();

    QVector<double> values;
    if ( dataGroup.datasetValues.isValid() )
    {
      // vals could be scalar or vectors, for contour rendering we want always magnitude
      values = QgsMeshLayerUtils::calculateMagnitudes( dataGroup.datasetValues );
    }
    else
    {
      values = QVector<double>( count, std::numeric_limits<double>::quiet_NaN() );
    }

    if ( ( !scalarDataOnVertices ) )
    {
      values = QgsMeshLayerUtils::interpolateFromFacesData( values, mNativeMesh, &dataGroup.activeFaces, QgsMeshRendererScalarSettings::NeighbourAverage );
    }

    QgsMeshContours contoursExported( mTriangularMesh, mNativeMesh, values, dataGroup.activeFaces );

    QgsAttributes firstAttributes;
    firstAttributes.append( dataGroup.metadata.name() );
    firstAttributes.append( mDateTimeString );

    for ( double level : std::as_const( mLevels ) )
    {
      QgsGeometry line = contoursExported.exportLines( level, feedback );
      if ( feedback->isCanceled() )
        return QVariantMap();
      if ( line.isEmpty() )
        continue;
      QgsAttributes lineAttributes = firstAttributes;
      lineAttributes.append( level );

      QgsFeature lineFeat;
      lineFeat.setGeometry( line );
      lineFeat.setAttributes( lineAttributes );

      if ( !sinkLines->addFeature( lineFeat, QgsFeatureSink::FastInsert ) )
        throw QgsProcessingException( writeFeatureError( sinkLines.get(), parameters, u"OUTPUT_LINES"_s ) );
      else
        feedback->featureAddedToSink( u"OUTPUT_LINES"_s );
    }

    for ( int l = 0; l < mLevels.count() - 1; ++l )
    {
      QgsGeometry polygon = contoursExported.exportPolygons( mLevels.at( l ), mLevels.at( l + 1 ), feedback );
      if ( feedback->isCanceled() )
        return QVariantMap();

      if ( polygon.isEmpty() )
        continue;
      QgsAttributes polygonAttributes = firstAttributes;
      polygonAttributes.append( mLevels.at( l ) );
      polygonAttributes.append( mLevels.at( l + 1 ) );

      QgsFeature polygonFeature;
      polygonFeature.setGeometry( polygon );
      polygonFeature.setAttributes( polygonAttributes );
      if ( !sinkPolygons->addFeature( polygonFeature ) )
      {
        throw QgsProcessingException( writeFeatureError( sinkPolygons.get(), parameters, QString() ) );
      }
      else
      {
        feedback->featureAddedToSink( u"OUTPUT_POLYGONS"_s );
      }
    }

    if ( feedback )
    {
      feedback->setProgress( 100 * i / mDataPerGroup.count() );
    }
  }

  if ( sinkPolygons )
  {
    sinkPolygons->finalize();
    feedback->featureSinkFinalized( u"OUTPUT_POLYGONS"_s );
  }
  if ( sinkLines )
  {
    sinkLines->finalize();
    feedback->featureSinkFinalized( u"OUTPUT_LINES"_s );
  }

  QVariantMap ret;
  ret[u"OUTPUT_LINES"_s] = lineIdentifier;
  ret[u"OUTPUT_POLYGONS"_s] = polygonIdentifier;

  return ret;
}

///
/// QgsMeshExportCrossSection
///

QString QgsMeshExportCrossSection::name() const
{
  return u"meshexportcrosssection"_s;
}

QString QgsMeshExportCrossSection::displayName() const
{
  return QObject::tr( "Export cross section dataset values on lines from mesh" );
}

QStringList QgsMeshExportCrossSection::tags() const
{
  return QObject::tr( "mesh,cross section,line,profile,extract,csv,table,sample" ).split( ',' );
}

QString QgsMeshExportCrossSection::group() const
{
  return QObject::tr( "Mesh" );
}

QString QgsMeshExportCrossSection::groupId() const
{
  return u"mesh"_s;
}

QString QgsMeshExportCrossSection::shortHelpString() const
{
  return QObject::tr(
    "This algorithm extracts mesh's dataset values from line contained in a vector layer.\n"
    "Each line is discretized with a resolution distance parameter for extraction of values on its vertices."
  );
}

QString QgsMeshExportCrossSection::shortDescription() const
{
  return QObject::tr( "Extracts a mesh dataset's values from lines contained in a vector layer." );
}

QgsProcessingAlgorithm *QgsMeshExportCrossSection::createInstance() const
{
  return new QgsMeshExportCrossSection();
}

void QgsMeshExportCrossSection::initAlgorithm( const QVariantMap &configuration )
{
  Q_UNUSED( configuration );

  addParameter( new QgsProcessingParameterMeshLayer( u"INPUT"_s, QObject::tr( "Input mesh layer" ) ) );

  auto datasetGroupsParam = std::make_unique<QgsProcessingParameterMeshDatasetGroups>( u"DATASET_GROUPS"_s, QObject::tr( "Dataset groups" ), u"INPUT"_s, supportedDataType() );
  datasetGroupsParam->setHelp( QObject::tr( "The dataset groups" ) );
  addParameter( datasetGroupsParam.release() );

  auto datasetTimeParam = std::make_unique<QgsProcessingParameterMeshDatasetTime>( u"DATASET_TIME"_s, QObject::tr( "Dataset time" ), u"INPUT"_s, u"DATASET_GROUPS"_s );
  datasetTimeParam->setHelp( QObject::tr( "The time range to take into account" ) );
  addParameter( datasetTimeParam.release() );

  QList<int> datatype;
  datatype << static_cast<int>( Qgis::ProcessingSourceType::VectorLine );

  auto inputLinesParam = std::make_unique<QgsProcessingParameterFeatureSource>( u"INPUT_LINES"_s, QObject::tr( "Lines for data export" ), datatype, QVariant(), false );
  inputLinesParam->setHelp( QObject::tr( "Lines where the data will be extracted from the dataset mesh" ) );
  addParameter( inputLinesParam.release() );

  auto resolutionParam = std::make_unique<QgsProcessingParameterDistance>( u"RESOLUTION"_s, QObject::tr( "Line segmentation resolution" ), 10.0, u"INPUT_LINES"_s, false, 0 );
  resolutionParam->setHelp( QObject::tr( "The distance between points on the lines where the data will be extracted from the dataset mesh. Units can be selected." ) );
  addParameter( resolutionParam.release() );

  auto coordinatesDigitsParam = std::make_unique<QgsProcessingParameterNumber>( u"COORDINATES_DIGITS"_s, QObject::tr( "Digits count for coordinates" ), Qgis::ProcessingNumberParameterType::Integer, 2 );
  coordinatesDigitsParam->setHelp( QObject::tr( "Number of digits for rounding the coordinate values" ) );
  addParameter( coordinatesDigitsParam.release() );

  auto datasetDigitsParam = std::make_unique<QgsProcessingParameterNumber>( u"DATASET_DIGITS"_s, QObject::tr( "Digits count for dataset value" ), Qgis::ProcessingNumberParameterType::Integer, 2 );
  datasetDigitsParam->setHelp( QObject::tr( "Number of digits for rounding the dataset values" ) );
  addParameter( datasetDigitsParam.release() );

  addParameter( new QgsProcessingParameterFileDestination( u"OUTPUT"_s, QObject::tr( "Exported data CSV file" ), QObject::tr( "CSV file (*.csv)" ) ) );
}

bool QgsMeshExportCrossSection::prepareAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QgsMeshLayer *meshLayer = parameterAsMeshLayer( parameters, u"INPUT"_s, context );

  if ( !meshLayer || !meshLayer->isValid() )
    return false;

  mMeshLayerCrs = meshLayer->crs();
  mTriangularMesh.update( meshLayer->nativeMesh() );
  QList<int> datasetGroups = QgsProcessingParameterMeshDatasetGroups::valueAsDatasetGroup( parameters.value( u"DATASET_GROUPS"_s ) );

  if ( feedback )
  {
    feedback->setProgressText( QObject::tr( "Preparing data" ) );
  }

  // Extract the date time used to export dataset values under a relative time
  QVariant parameterTimeVariant = parameters.value( u"DATASET_TIME"_s );
  QgsInterval relativeTime = datasetRelativetime( parameterTimeVariant, meshLayer, context );

  extractDatasetValues( datasetGroups, meshLayer, *meshLayer->nativeMesh(), relativeTime, supportedDataType(), mDataPerGroup, feedback );

  mLayerRendererSettings = meshLayer->rendererSettings();

  return true;
}

QVariantMap QgsMeshExportCrossSection::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  if ( feedback )
    feedback->setProgress( 0 );
  //First, if present, average 3D staked dataset value to 2D face value
  const QgsMesh3DAveragingMethod *avgMethod = mLayerRendererSettings.averagingMethod();
  for ( DataGroup &dataGroup : mDataPerGroup )
  {
    if ( dataGroup.dataset3dStakedValue.isValid() )
      dataGroup.datasetValues = avgMethod->calculate( dataGroup.dataset3dStakedValue );
  }
  double resolution = parameterAsDouble( parameters, u"RESOLUTION"_s, context );
  int datasetDigits = parameterAsInt( parameters, u"DATASET_DIGITS"_s, context );
  int coordDigits = parameterAsInt( parameters, u"COORDINATES_DIGITS"_s, context );

  std::unique_ptr<QgsProcessingFeatureSource> featureSource( parameterAsSource( parameters, u"INPUT_LINES"_s, context ) );
  if ( !featureSource )
    throw QgsProcessingException( QObject::tr( "Input lines vector layer required" ) );

  QgsCoordinateTransform transform( featureSource->sourceCrs(), mMeshLayerCrs, context.transformContext() );

  QString outputFileName = parameterAsFileOutput( parameters, u"OUTPUT"_s, context );
  QFile file( outputFileName );
  if ( !file.open( QIODevice::WriteOnly | QIODevice::Truncate ) )
    throw QgsProcessingException( QObject::tr( "Unable to create the output file" ) );

  QTextStream textStream( &file );
  QStringList header;
  header << u"fid"_s << u"x"_s << u"y"_s << QObject::tr( "offset" );
  for ( const DataGroup &datagroup : std::as_const( mDataPerGroup ) )
    header << datagroup.metadata.name();
  textStream << header.join( ',' ) << u"\n"_s;

  long long featCount = featureSource->featureCount();
  long long featCounter = 0;
  QgsFeatureIterator featIt = featureSource->getFeatures();
  QgsFeature feat;
  while ( featIt.nextFeature( feat ) )
  {
    QgsFeatureId fid = feat.id();
    QgsGeometry line = feat.geometry();
    try
    {
      line.transform( transform );
    }
    catch ( QgsCsException & )
    {
      line = feat.geometry();
      feedback->reportError( QObject::tr( "Could not transform line to mesh CRS" ) );
    }

    if ( line.isEmpty() )
      continue;
    double offset = 0;
    while ( offset <= line.length() )
    {
      if ( feedback->isCanceled() )
        return QVariantMap();

      QStringList textLine;
      QgsPointXY point = line.interpolate( offset ).asPoint();
      int triangularFaceIndex = mTriangularMesh.faceIndexForPoint_v2( point );
      textLine << QString::number( fid ) << QString::number( point.x(), 'f', coordDigits ) << QString::number( point.y(), 'f', coordDigits ) << QString::number( offset, 'f', coordDigits );
      if ( triangularFaceIndex >= 0 )
      {
        //extract dataset values for the point
        QgsAttributes attributes;
        int nativeFaceIndex = mTriangularMesh.trianglesToNativeFaces().at( triangularFaceIndex );
        for ( int i = 0; i < mDataPerGroup.count(); ++i )
        {
          const DataGroup &dataGroup = mDataPerGroup.at( i );
          bool faceActive = dataGroup.activeFaces.active( nativeFaceIndex );
          if ( !faceActive )
            continue;
          QgsMeshDatasetValue value = extractDatasetValue( point, nativeFaceIndex, triangularFaceIndex, mTriangularMesh, dataGroup.activeFaces, dataGroup.datasetValues, dataGroup.metadata );

          if ( abs( value.x() ) == std::numeric_limits<double>::quiet_NaN() )
            textLine << QString( ' ' );
          else
            textLine << QString::number( value.scalar(), 'f', datasetDigits );
        }
      }
      else
        for ( int i = 0; i < mDataPerGroup.count(); ++i )
          textLine << QString( ' ' );

      textStream << textLine.join( ',' ) << u"\n"_s;

      offset += resolution;
    }

    if ( feedback )
    {
      feedback->setProgress( 100.0 * featCounter / featCount );
      if ( feedback->isCanceled() )
        return QVariantMap();
    }
  }

  file.close();

  QVariantMap ret;
  ret[u"OUTPUT"_s] = outputFileName;
  return ret;
}

/// QgsMeshExportTimeSeries

QString QgsMeshExportTimeSeries::name() const
{
  return u"meshexporttimeseries"_s;
}

QString QgsMeshExportTimeSeries::displayName() const
{
  return QObject::tr( "Export time series values from points of a mesh dataset" );
}

QStringList QgsMeshExportTimeSeries::tags() const
{
  return QObject::tr( "mesh,time series,temporal,points,extract,csv,table,sample" ).split( ',' );
}

QString QgsMeshExportTimeSeries::group() const
{
  return QObject::tr( "Mesh" );
}

QString QgsMeshExportTimeSeries::groupId() const
{
  return u"mesh"_s;
}

QString QgsMeshExportTimeSeries::shortHelpString() const
{
  return QObject::tr(
    "This algorithm extracts mesh's dataset time series values from points contained in a vector layer.\n"
    "If the time step is kept to its default value (0 hours), the time step used is the one of the two first datasets of the first selected dataset group."
  );
}

QString QgsMeshExportTimeSeries::shortDescription() const
{
  return QObject::tr( "Extracts a mesh dataset's time series values from points contained in a vector layer." );
}

QgsProcessingAlgorithm *QgsMeshExportTimeSeries::createInstance() const
{
  return new QgsMeshExportTimeSeries();
}

void QgsMeshExportTimeSeries::initAlgorithm( const QVariantMap &configuration )
{
  Q_UNUSED( configuration );

  addParameter( new QgsProcessingParameterMeshLayer( u"INPUT"_s, QObject::tr( "Input mesh layer" ) ) );

  auto datasetGroupsParam = std::make_unique<QgsProcessingParameterMeshDatasetGroups>( u"DATASET_GROUPS"_s, QObject::tr( "Dataset groups" ), u"INPUT"_s, supportedDataType() );
  datasetGroupsParam->setHelp( QObject::tr( "The dataset groups" ) );
  addParameter( datasetGroupsParam.release() );

  auto startingTimeParam = std::make_unique<QgsProcessingParameterMeshDatasetTime>( u"STARTING_TIME"_s, QObject::tr( "Starting time" ), u"INPUT"_s, u"DATASET_GROUPS"_s );
  startingTimeParam->setHelp( QObject::tr( "The start of the time range to take into account" ) );
  addParameter( startingTimeParam.release() );

  auto finishingTimeParam = std::make_unique<QgsProcessingParameterMeshDatasetTime>( u"FINISHING_TIME"_s, QObject::tr( "Finishing time" ), u"INPUT"_s, u"DATASET_GROUPS"_s );
  finishingTimeParam->setHelp( QObject::tr( "The end of the time range to take into account" ) );
  addParameter( finishingTimeParam.release() );

  auto timeStepParam = std::make_unique<QgsProcessingParameterNumber>( u"TIME_STEP"_s, QObject::tr( "Time step (hours)" ), Qgis::ProcessingNumberParameterType::Double, 0, true, 0 );
  timeStepParam->setHelp( QObject::tr( "Time between two consecutive steps to extract. Keep 0 to use time step of the first selected dataset group." ) );
  addParameter( timeStepParam.release() );

  QList<int> datatype;
  datatype << static_cast<int>( Qgis::ProcessingSourceType::VectorPoint );

  auto inputPointsParam = std::make_unique<QgsProcessingParameterFeatureSource>( u"INPUT_POINTS"_s, QObject::tr( "Points for data export" ), datatype, QVariant(), false );
  inputPointsParam->setHelp( QObject::tr( "Vector layer containing points where the data will be extracted from the dataset mesh" ) );
  addParameter( inputPointsParam.release() );

  auto coordinatesDigitsParam = std::make_unique<QgsProcessingParameterNumber>( u"COORDINATES_DIGITS"_s, QObject::tr( "Digits count for coordinates" ), Qgis::ProcessingNumberParameterType::Integer, 2 );
  coordinatesDigitsParam->setHelp( QObject::tr( "Number of digits for rounding coordinate values" ) );
  addParameter( coordinatesDigitsParam.release() );

  auto datasetDigitsParam = std::make_unique<QgsProcessingParameterNumber>( u"DATASET_DIGITS"_s, QObject::tr( "Digits count for dataset value" ), Qgis::ProcessingNumberParameterType::Integer, 2 );
  datasetDigitsParam->setHelp( QObject::tr( "Number of digits for rounding dataset values" ) );
  addParameter( datasetDigitsParam.release() );

  addParameter( new QgsProcessingParameterFileDestination( u"OUTPUT"_s, QObject::tr( "Exported data CSV file" ), QObject::tr( "CSV file (*.csv)" ) ) );
}

bool QgsMeshExportTimeSeries::prepareAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QgsMeshLayer *meshLayer = parameterAsMeshLayer( parameters, u"INPUT"_s, context );

  if ( !meshLayer || !meshLayer->isValid() )
    return false;

  mMeshLayerCrs = meshLayer->crs();
  mTriangularMesh.update( meshLayer->nativeMesh() );

  QList<int> datasetGroups = QgsProcessingParameterMeshDatasetGroups::valueAsDatasetGroup( parameters.value( u"DATASET_GROUPS"_s ) );

  if ( feedback )
  {
    feedback->setProgressText( QObject::tr( "Preparing data" ) );
  }

  // Extract the date times used to export dataset values
  QVariant parameterStartTimeVariant = parameters.value( u"STARTING_TIME"_s );
  QgsInterval relativeStartTime = datasetRelativetime( parameterStartTimeVariant, meshLayer, context );

  QVariant parameterEndTimeVariant = parameters.value( u"FINISHING_TIME"_s );
  QgsInterval relativeEndTime = datasetRelativetime( parameterEndTimeVariant, meshLayer, context );

  // calculate time steps
  qint64 timeStepInterval = parameterAsDouble( parameters, u"TIME_STEP"_s, context ) * 1000 * 3600;
  if ( timeStepInterval == 0 )
  {
    //take the first time step of the first temporal dataset group
    for ( int groupIndex : datasetGroups )
    {
      QgsMeshDatasetGroupMetadata meta = meshLayer->datasetGroupMetadata( QgsMeshDatasetIndex( groupIndex, 0 ) );
      if ( !meta.isTemporal() && meshLayer->datasetCount( QgsMeshDatasetIndex( groupIndex, 0 ) ) < 2 )
        continue;
      else
      {
        timeStepInterval = meshLayer->datasetRelativeTimeInMilliseconds( QgsMeshDatasetIndex( groupIndex, 1 ) ) - meshLayer->datasetRelativeTimeInMilliseconds( QgsMeshDatasetIndex( groupIndex, 0 ) );
        break;
      }
    }
  }

  mRelativeTimeSteps.clear();
  mTimeStepString.clear();
  if ( timeStepInterval != 0 )
  {
    mRelativeTimeSteps.append( relativeStartTime.seconds() * 1000 );
    while ( mRelativeTimeSteps.last() < relativeEndTime.seconds() * 1000 )
      mRelativeTimeSteps.append( mRelativeTimeSteps.last() + timeStepInterval );

    for ( qint64 relativeTimeStep : std::as_const( mRelativeTimeSteps ) )
    {
      mTimeStepString.append( meshLayer->formatTime( relativeTimeStep / 3600.0 / 1000.0 ) );
    }
  }

  //Extract needed dataset values
  for ( int i = 0; i < datasetGroups.count(); ++i )
  {
    int groupIndex = datasetGroups.at( i );
    QgsMeshDatasetGroupMetadata meta = meshLayer->datasetGroupMetadata( QgsMeshDatasetIndex( groupIndex, 0 ) );
    if ( supportedDataType().contains( meta.dataType() ) )
    {
      mGroupIndexes.append( groupIndex );
      mGroupsMetadata[groupIndex] = meta;
      int valueCount = meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnVertices ? mTriangularMesh.vertices().count() : meshLayer->nativeMesh()->faceCount();

      if ( !mRelativeTimeSteps.isEmpty() )
      {
        //QMap<qint64, DataGroup> temporalGroup;
        QgsMeshDatasetIndex lastDatasetIndex;
        for ( qint64 relativeTimeStep : std::as_const( mRelativeTimeSteps ) )
        {
          QMap<int, int> &groupIndexToData = mRelativeTimeToData[relativeTimeStep];
          QgsInterval timeStepInterval( relativeTimeStep / 1000.0 );
          QgsMeshDatasetIndex datasetIndex = meshLayer->datasetIndexAtRelativeTime( timeStepInterval, groupIndex );
          if ( !datasetIndex.isValid() )
            continue;
          if ( datasetIndex != lastDatasetIndex )
          {
            DataGroup dataGroup;
            dataGroup.metadata = meta;
            dataGroup.datasetValues = meshLayer->datasetValues( datasetIndex, 0, valueCount );
            dataGroup.activeFaces = meshLayer->areFacesActive( datasetIndex, 0, meshLayer->nativeMesh()->faceCount() );
            if ( dataGroup.metadata.dataType() == QgsMeshDatasetGroupMetadata::DataOnVolumes )
            {
              dataGroup.dataset3dStakedValue = meshLayer->dataset3dValues( datasetIndex, 0, valueCount );
            }
            mDatasets.append( dataGroup );
            lastDatasetIndex = datasetIndex;
          }
          groupIndexToData[groupIndex] = mDatasets.count() - 1;
        }
      }
      else
      {
        // we have only static dataset group
        QMap<int, int> &groupIndexToData = mRelativeTimeToData[0];
        QgsMeshDatasetIndex datasetIndex( groupIndex, 0 );
        DataGroup dataGroup;
        dataGroup.metadata = meta;
        dataGroup.datasetValues = meshLayer->datasetValues( datasetIndex, 0, valueCount );
        dataGroup.activeFaces = meshLayer->areFacesActive( datasetIndex, 0, meshLayer->nativeMesh()->faceCount() );
        if ( dataGroup.metadata.dataType() == QgsMeshDatasetGroupMetadata::DataOnVolumes )
        {
          dataGroup.dataset3dStakedValue = meshLayer->dataset3dValues( datasetIndex, 0, valueCount );
        }
        mDatasets.append( dataGroup );
        groupIndexToData[groupIndex] = mDatasets.count() - 1;
      }
    }

    if ( feedback )
      feedback->setProgress( 100 * i / datasetGroups.count() );
  }

  mLayerRendererSettings = meshLayer->rendererSettings();

  return true;
}

QVariantMap QgsMeshExportTimeSeries::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  if ( feedback )
    feedback->setProgress( 0 );
  //First, if present, average 3D staked dataset value to 2D face value
  const QgsMesh3DAveragingMethod *avgMethod = mLayerRendererSettings.averagingMethod();

  for ( DataGroup &dataGroup : mDatasets )
  {
    if ( dataGroup.dataset3dStakedValue.isValid() )
      dataGroup.datasetValues = avgMethod->calculate( dataGroup.dataset3dStakedValue );
  }

  int datasetDigits = parameterAsInt( parameters, u"DATASET_DIGITS"_s, context );
  int coordDigits = parameterAsInt( parameters, u"COORDINATES_DIGITS"_s, context );

  std::unique_ptr<QgsProcessingFeatureSource> featureSource( parameterAsSource( parameters, u"INPUT_POINTS"_s, context ) );
  if ( !featureSource )
    throw QgsProcessingException( QObject::tr( "Input points vector layer required" ) );

  QgsCoordinateTransform transform( featureSource->sourceCrs(), mMeshLayerCrs, context.transformContext() );

  QString outputFileName = parameterAsFileOutput( parameters, u"OUTPUT"_s, context );
  QFile file( outputFileName );
  if ( !file.open( QIODevice::WriteOnly | QIODevice::Truncate ) )
    throw QgsProcessingException( QObject::tr( "Unable to create the output file" ) );

  QTextStream textStream( &file );
  QStringList header;
  header << u"fid"_s << u"x"_s << u"y"_s << QObject::tr( "time" );

  for ( int gi : std::as_const( mGroupIndexes ) )
    header << mGroupsMetadata.value( gi ).name();

  textStream << header.join( ',' ) << u"\n"_s;

  long long featCount = featureSource->featureCount();
  long long featCounter = 0;
  QgsFeatureIterator featIt = featureSource->getFeatures();
  QgsFeature feat;
  while ( featIt.nextFeature( feat ) )
  {
    QgsFeatureId fid = feat.id();
    QgsGeometry geom = feat.geometry();
    try
    {
      geom.transform( transform );
    }
    catch ( QgsCsException & )
    {
      geom = feat.geometry();
      feedback->reportError( QObject::tr( "Could not transform line to mesh CRS" ) );
    }

    if ( geom.isEmpty() )
      continue;

    QgsPointXY point = geom.asPoint();
    int triangularFaceIndex = mTriangularMesh.faceIndexForPoint_v2( point );

    if ( triangularFaceIndex >= 0 )
    {
      int nativeFaceIndex = mTriangularMesh.trianglesToNativeFaces().at( triangularFaceIndex );
      if ( !mRelativeTimeSteps.isEmpty() )
      {
        for ( int timeIndex = 0; timeIndex < mRelativeTimeSteps.count(); ++timeIndex )
        {
          qint64 timeStep = mRelativeTimeSteps.at( timeIndex );
          QStringList textLine;
          textLine << QString::number( fid ) << QString::number( point.x(), 'f', coordDigits ) << QString::number( point.y(), 'f', coordDigits ) << mTimeStepString.at( timeIndex );

          if ( mRelativeTimeToData.contains( timeStep ) )
          {
            const QMap<int, int> &groupToData = mRelativeTimeToData.value( timeStep );
            for ( int groupIndex : std::as_const( mGroupIndexes ) )
            {
              if ( !groupToData.contains( groupIndex ) )
                continue;
              int dataIndex = groupToData.value( groupIndex );
              if ( dataIndex < 0 || dataIndex > mDatasets.count() - 1 )
                continue;

              const DataGroup &dataGroup = mDatasets.at( dataIndex );
              QgsMeshDatasetValue value = extractDatasetValue( point, nativeFaceIndex, triangularFaceIndex, mTriangularMesh, dataGroup.activeFaces, dataGroup.datasetValues, dataGroup.metadata );
              if ( abs( value.x() ) == std::numeric_limits<double>::quiet_NaN() )
                textLine << QString( ' ' );
              else
                textLine << QString::number( value.scalar(), 'f', datasetDigits );
            }
          }
          textStream << textLine.join( ',' ) << u"\n"_s;
        }
      }
      else
      {
        QStringList textLine;
        textLine << QString::number( fid ) << QString::number( point.x(), 'f', coordDigits ) << QString::number( point.y(), 'f', coordDigits ) << QObject::tr( "static dataset" );
        const QMap<int, int> &groupToData = mRelativeTimeToData.value( 0 );
        for ( int groupIndex : std::as_const( mGroupIndexes ) )
        {
          if ( !groupToData.contains( groupIndex ) )
            continue;
          int dataIndex = groupToData.value( groupIndex );
          if ( dataIndex < 0 || dataIndex > mDatasets.count() - 1 )
            continue;
          const DataGroup &dataGroup = mDatasets.at( dataIndex );
          QgsMeshDatasetValue value = extractDatasetValue( point, nativeFaceIndex, triangularFaceIndex, mTriangularMesh, dataGroup.activeFaces, dataGroup.datasetValues, dataGroup.metadata );
          if ( abs( value.x() ) == std::numeric_limits<double>::quiet_NaN() )
            textLine << QString( ' ' );
          else
            textLine << QString::number( value.scalar(), 'f', datasetDigits );
        }
        textStream << textLine.join( ',' ) << u"\n"_s;
      }
    }
    featCounter++;
    if ( feedback )
    {
      feedback->setProgress( 100.0 * featCounter / featCount );
      if ( feedback->isCanceled() )
        return QVariantMap();
    }
  }

  file.close();

  QVariantMap ret;
  ret[u"OUTPUT"_s] = outputFileName;
  return ret;
}

///@endcond PRIVATE
