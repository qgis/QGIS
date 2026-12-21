/***************************************************************************
                         qgsalgorithmexecutedatabasequery.cpp
                         ------------------------------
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

#include "qgsalgorithmexecutedatabasequery.h"

#include "qgsabstractdatabaseproviderconnection.h"
#include "qgsprovidermetadata.h"
#include "qgsproviderregistry.h"

#include <QString>

using namespace Qt::StringLiterals;

///@cond PRIVATE

QString QgsExecuteDatabaseQueryAlgorithm::name() const
{
  return u"databaseexecutesql"_s;
}

QString QgsExecuteDatabaseQueryAlgorithm::displayName() const
{
  return QObject::tr( "Execute SQL on Database" );
}

QStringList QgsExecuteDatabaseQueryAlgorithm::tags() const
{
  return QObject::tr( "database,sql,postgresql,postgis,execute,mssql,server,oracle,hana,spatialite,geopackage" ).split( ',' );
}

QString QgsExecuteDatabaseQueryAlgorithm::group() const
{
  return QObject::tr( "Database" );
}

QString QgsExecuteDatabaseQueryAlgorithm::groupId() const
{
  return u"database"_s;
}

QString QgsExecuteDatabaseQueryAlgorithm::shortHelpString() const
{
  return QObject::tr(
    "This algorithm executes a SQL command on a database.\n\n"
    "Prior to this a connection between QGIS and the "
    "database has to be created (for example through the QGIS Browser panel)."
  );
}

QString QgsExecuteDatabaseQueryAlgorithm::shortDescription() const
{
  return QObject::tr( "Executes a SQL command on a database." );
}

QgsExecuteDatabaseQueryAlgorithm *QgsExecuteDatabaseQueryAlgorithm::createInstance() const
{
  return new QgsExecuteDatabaseQueryAlgorithm();
}

void QgsExecuteDatabaseQueryAlgorithm::initAlgorithm( const QVariantMap & )
{
  auto connectionTypeParam = std::make_unique<QgsProcessingParameterProviderConnectionType>( u"CONNECTION_TYPE"_s, QObject::tr( "Connection type" ) );
  connectionTypeParam->setHelp( QObject::tr( "The provider used to connect to the database." ) );
  addParameter( connectionTypeParam.release() );

  auto databaseParam = std::make_unique<QgsProcessingParameterProviderConnection>( u"DATABASE"_s, QObject::tr( "Database (connection name)" ), QString(), QVariant(), false, u"CONNECTION_TYPE"_s );
  databaseParam->setHelp( QObject::tr( "The database connection (not the database name)." ) );
  addParameter( databaseParam.release() );

  auto sqlParam = std::make_unique<QgsProcessingParameterString>( u"SQL"_s, QObject::tr( "SQL query" ), QVariant(), true );
  sqlParam->setHelp( QObject::tr( "Defines the SQL query, for example 'UPDATE my_table SET field=10'." ) );
  addParameter( sqlParam.release() );
}

QVariantMap QgsExecuteDatabaseQueryAlgorithm::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  Q_UNUSED( feedback );

  const QString providerType = parameterAsConnectionName( parameters, u"CONNECTION_TYPE"_s, context );
  const QString connName = parameterAsConnectionName( parameters, u"DATABASE"_s, context );

  std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn;
  try
  {
    QgsProviderMetadata *md = QgsProviderRegistry::instance()->providerMetadata( providerType );
    if ( !md )
    {
      throw QgsProcessingException( QObject::tr( "The %1 provider is not available in this QGIS install" ).arg( providerType ) );
    }
    conn.reset( static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connName ) ) );
  }
  catch ( QgsProviderConnectionException & )
  {
    throw QgsProcessingException( QObject::tr( "Could not retrieve connection details for %1" ).arg( connName ) );
  }

  const QString sql = parameterAsString( parameters, u"SQL"_s, context ).replace( '\n', ' ' );
  try
  {
    conn->executeSql( sql );
  }
  catch ( QgsProviderConnectionException &ex )
  {
    throw QgsProcessingException( QObject::tr( "Error executing SQL:\n%1" ).arg( ex.what() ) );
  }

  return QVariantMap();
}

///@endcond
