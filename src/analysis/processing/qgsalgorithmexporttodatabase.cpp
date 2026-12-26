/***************************************************************************
                         qgsalgorithmexporttodatabase.cpp
                         ---------------------
    begin                : November 2026
    copyright            : (C) 2026 by Nyall Dawson
    email                : nyall.dawson@gmail.com
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qgsalgorithmexporttodatabase.h"

#include "qgsabstractdatabaseproviderconnection.h"
#include "qgsprovidermetadata.h"
#include "qgsproviderregistry.h"
#include "qgsvectorfilewriter.h"
#include "qgsvectorlayer.h"

#include <QString>

using namespace Qt::StringLiterals;

///@cond PRIVATE

QString QgsExportToDatabaseAlgorithm::name() const
{
  return u"importintodb"_s;
}

QString QgsExportToDatabaseAlgorithm::displayName() const
{
  return u"Export to Database"_s;
}

QStringList QgsExportToDatabaseAlgorithm::tags() const
{
  return QObject::tr( "export,import,postgis,table,layer,into,copy,sql server,mssql,spatialite,oracle,hana" ).split( ',' );
}

QString QgsExportToDatabaseAlgorithm::group() const
{
  return u"Database"_s;
}

QString QgsExportToDatabaseAlgorithm::groupId() const
{
  return u"database"_s;
}

void QgsExportToDatabaseAlgorithm::initAlgorithm( const QVariantMap & )
{
  addParameter( new QgsProcessingParameterFeatureSource( u"INPUT"_s, QObject::tr( "Layer to export" ), QList<int>() << static_cast<int>( Qgis::ProcessingSourceType::Vector ) ) );

  auto connectionTypeParam = std::make_unique<QgsProcessingParameterProviderConnectionType>( u"CONNECTION_TYPE"_s, QObject::tr( "Connection type" ) );
  connectionTypeParam->setHelp( QObject::tr( "The provider used to connect to the database." ) );
  addParameter( connectionTypeParam.release() );

  auto databaseParam = std::make_unique<QgsProcessingParameterProviderConnection>( u"DATABASE"_s, QObject::tr( "Database (connection name)" ), QString(), QVariant(), false, u"CONNECTION_TYPE"_s );
  databaseParam->setHelp( QObject::tr( "The database connection (not the database name)." ) );
  addParameter( databaseParam.release() );

  auto schemaParam = std::make_unique<QgsProcessingParameterDatabaseSchema>( u"SCHEMA"_s, QObject::tr( "Schema (schema name)" ), u"DATABASE"_s, QString(), true );
  schemaParam->setHelp( QObject::tr( "Name of the schema to store the data. It can be a new one or already exist." ) );
  addParameter( schemaParam.release() );

  auto tablenameParam
    = std::make_unique<QgsProcessingParameterDatabaseTable>( u"TABLENAME"_s, QObject::tr( "Table to export to (leave blank to use layer name)" ), u"DATABASE"_s, u"SCHEMA"_s, QVariant(), true, true );
  tablenameParam->setHelp( QObject::tr( "Defines a table name for the imported vector file. If nothing is added, the layer name will be used." ) );
  addParameter( tablenameParam.release() );

  auto primaryKeyParam
    = std::make_unique<QgsProcessingParameterField>( u"PRIMARY_KEY"_s, QObject::tr( "Primary key field" ), QVariant(), u"INPUT"_s, Qgis::ProcessingFieldParameterDataType::Any, false, true );
  primaryKeyParam->setHelp( QObject::tr( "Sets the primary key field from an existing field in the vector layer. A column with unique values can be used as Primary key for the database." ) );
  addParameter( primaryKeyParam.release() );

  auto geometryColumnParam = std::make_unique<QgsProcessingParameterString>( u"GEOMETRY_COLUMN"_s, QObject::tr( "Geometry column" ), u"geom"_s );
  geometryColumnParam->setHelp( QObject::tr( "Defines the name of the geometry column in the new PostgreSQL table. Geometry information for the features is stored in this column." ) );
  addParameter( geometryColumnParam.release() );

  auto overwriteParam = std::make_unique<QgsProcessingParameterBoolean>( u"OVERWRITE"_s, QObject::tr( "Overwrite" ), true );
  overwriteParam->setHelp(
    QObject::tr(
      "If the specified table exists, setting this option to True will make sure that it is deleted and a new table will be created before the features are added. If this option is False and the "
      "table exists, the algorithm will throw an exception (“relation already exists”)."
    )
  );
  addParameter( overwriteParam.release() );

  addOutput( new QgsProcessingOutputVectorLayer( u"OUTPUT"_s, QObject::tr( "Output layer" ) ) );
}

QString QgsExportToDatabaseAlgorithm::shortHelpString() const
{
  return QObject::tr(
    "This algorithm exports a vector layer to a "
    "database, creating a new table.\n\n"
    "Prior to this a connection between QGIS and the "
    "database has to be created (for example through the QGIS Browser panel)."
  );
}

QString QgsExportToDatabaseAlgorithm::shortDescription() const
{
  return QObject::tr( "Exports a vector layer to a database." );
}

QgsExportToDatabaseAlgorithm *QgsExportToDatabaseAlgorithm::createInstance() const
{
  return new QgsExportToDatabaseAlgorithm();
}

bool QgsExportToDatabaseAlgorithm::prepareAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  mSource = parameterAsSource( parameters, u"INPUT"_s, context );
  if ( !mSource )
    throw QgsProcessingException( invalidSourceError( parameters, u"INPUT"_s ) );

  mProviderName = parameterAsString( parameters, u"CONNECTION_TYPE"_s, context );
  const QString connectionName = parameterAsConnectionName( parameters, u"DATABASE"_s, context );

  try
  {
    QgsProviderMetadata *md = QgsProviderRegistry::instance()->providerMetadata( mProviderName );
    if ( !md )
    {
      throw QgsProcessingException( QObject::tr( "The %1 provider is not available in this QGIS install" ).arg( mProviderName ) );
    }
    mConn.reset( static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionName ) ) );
  }
  catch ( QgsProviderConnectionException & )
  {
    throw QgsProcessingException( QObject::tr( "Could not retrieve connection details for %1" ).arg( connectionName ) );
  }

  mSchema = parameterAsSchema( parameters, u"SCHEMA"_s, context );
  mPrimaryKeyField = parameterAsString( parameters, u"PRIMARY_KEY"_s, context );
  mOverwrite = parameterAsBoolean( parameters, u"OVERWRITE"_s, context );

  mTable = parameterAsDatabaseTableName( parameters, u"TABLENAME"_s, context ).trimmed();
  if ( mTable.isEmpty() )
  {
    mTable = mSource->sourceName();
    mTable = mTable.replace( '.', '_' );
  }
  mTable = mTable.replace( ' ', QString() ).right( 63 );

  if ( mOverwrite )
    mOptions[u"overwrite"_s] = true;

  if ( mProviderName.compare( "ogr", Qt::CaseInsensitive ) == 0 )
  {
    QString extension = QFileInfo( mConn->uri() ).completeSuffix();
    QString format = QgsVectorFileWriter::driverForExtension( extension );
    mOptions.insert( u"driverName"_s, format );
    mOptions["layerName"] = mTable;
    // overwrite has a different meaning for OGR provider -- will delete the WHOLE existing dataset, not just the layer
    // instead the OGR provider needs the "update" option to indicate that just the one layer should be overwritten
    mOptions[u"update"_s] = true;

    feedback->pushWarning( QObject::tr( "The geometry column and primary key parameters will be ignored for OGR databases" ) );
  }

  mGeomColumn = parameterAsString( parameters, u"GEOMETRY_COLUMN"_s, context );
  if ( mGeomColumn.isEmpty() )
    mGeomColumn = u"geom"_s;
  if ( mSource->wkbType() == Qgis::WkbType::NoGeometry )
    mGeomColumn.clear();

  mCreateIndex = parameterAsBoolean( parameters, u"CREATEINDEX"_s, context );
  return true;
}

QVariantMap QgsExportToDatabaseAlgorithm::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  Q_UNUSED( parameters );
  Q_UNUSED( context );

  QString destUri;

  QVariantMap providerOptions;

  QgsAbstractDatabaseProviderConnection::VectorLayerExporterOptions exporterOptions;
  exporterOptions.layerName = mTable;
  exporterOptions.schema = mSchema;
  exporterOptions.wkbType = mSource->wkbType();
  exporterOptions.primaryKeyColumns << mPrimaryKeyField;
  exporterOptions.geometryColumn = mGeomColumn;

  try
  {
    destUri = mConn->createVectorLayerExporterDestinationUri( exporterOptions, providerOptions );
  }
  catch ( QgsProviderConnectionException &e )
  {
    throw QgsProcessingException( QObject::tr( "Error exporting to database\n%1" ).arg( e.what() ) );
  }

  // options given to us by createVectorLayerExporterDestinationUri above should overwrite generic ones passed to this method
  QVariantMap allProviderOptions = mOptions;
  for ( auto it = providerOptions.constBegin(); it != providerOptions.constEnd(); ++it )
  {
    allProviderOptions.insert( it.key(), it.value() );
  }

  auto exporter = std::make_unique<QgsVectorLayerExporter>( destUri, mProviderName, mSource->fields(), mSource->wkbType(), mSource->sourceCrs(), mOverwrite, allProviderOptions );

  if ( exporter->errorCode() != Qgis::VectorExportResult::Success )
    throw QgsProcessingException( QObject::tr( "Error exporting to database\n%1" ).arg( exporter->errorMessage() ) );

  QgsFeatureIterator featureIterator = mSource->getFeatures();

  const double progressStep = ( mSource->featureCount() ) ? 100.0 / mSource->featureCount() : 0.0;

  qgssize i = 0;
  QgsFeature f;
  while ( featureIterator.nextFeature( f ) )
  {
    if ( feedback->isCanceled() )
      break;

    if ( !exporter->addFeature( f, QgsFeatureSink::FastInsert ) )
      feedback->reportError( exporter->errorMessage() );

    feedback->setProgress( i * progressStep );
    i++;
  }
  exporter->flushBuffer();

  if ( exporter->errorCode() != Qgis::VectorExportResult::Success )
    throw QgsProcessingException( QObject::tr( "Error exporting to database\n%1" ).arg( exporter->errorMessage() ) );

  const QString layerUri = exporter->layerUri();
  exporter.reset();

  if ( !mGeomColumn.isEmpty() && mCreateIndex )
  {
    try
    {
      QgsAbstractDatabaseProviderConnection::SpatialIndexOptions opt = QgsAbstractDatabaseProviderConnection::SpatialIndexOptions();
      opt.geometryColumnName = mGeomColumn;
      mConn->createSpatialIndex( mSchema, mTable, opt );
    }
    catch ( QgsProviderConnectionException &ex )
    {
      throw QgsProcessingException( QObject::tr( "Error creating spatial index:\n%1" ).arg( ex.what() ) );
    }
  }

  if ( mConn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::Vacuum ) )
  {
    try
    {
      mConn->vacuum( mSchema, mTable );
    }
    catch ( QgsProviderConnectionException &ex )
    {
      feedback->reportError( QObject::tr( "Error vacuuming table:\n{0}" ).arg( ex.what() ) );
    }
  }

  auto layer = std::make_unique< QgsVectorLayer >( layerUri, u"Output"_s, mProviderName );
  QString layerId;
  if ( layer->isValid() )
  {
    layerId = layer->id();
    const QgsProcessingContext::LayerDetails details( u"Database layer"_s, context.project(), u"OUTPUT"_s, QgsProcessingUtils::LayerHint::Vector );
    context.addLayerToLoadOnCompletion( layerId, details );
    context.temporaryLayerStore()->addMapLayer( layer.release() );
  }

  QVariantMap outputs;
  outputs.insert( u"OUTPUT"_s, layerId );
  return outputs;
}
///@endcond
