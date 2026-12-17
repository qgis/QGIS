/***************************************************************************
      qgsmssqlprovider.cpp  -  Data provider for mssql server
                             -------------------
    begin                : 2011-10-08
    copyright            : (C) 2011 by Tamas Szekeres
    email                : szekerest at gmail.com
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qgsconfig.h"
#include "qgsmssqlprovider.h"

#include <memory>

#include "qgis.h"
#include "qgsapplication.h"
#include "qgsdataprovider.h"
#include "qgsdbquerylog.h"
#include "qgsdbquerylog_p.h"
#include "qgsfeature.h"
#include "qgsfeedback.h"
#include "qgsfields.h"
#include "qgsgeometry.h"
#include "qgslogger.h"
#include "qgsmessagelog.h"
#include "qgsmssqlconnection.h"
#include "qgsmssqldatabase.h"
#include "qgsmssqldataitems.h"
#include "qgsmssqlfeatureiterator.h"
#include "qgsmssqlproviderconnection.h"
#include "qgsmssqltransaction.h"
#include "qgsmssqlutils.h"
#include "qgsrectangle.h"
#include "qgsthreadingutils.h"
#include "qgsvariantutils.h"

#include <QDataStream>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSettings>
#include <QString>
#include <QStringBuilder>
#include <QStringList>
#include <QUrl>
#include <QWaitCondition>
#include <QtGlobal>
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlError>
#include <QtSql/QSqlField>
#include <QtSql/QSqlQuery>
#include <QtSql/QSqlRecord>

#include "moc_qgsmssqlprovider.cpp"

using namespace Qt::StringLiterals;

constexpr int sMssqlConQueryLogFilePrefixLength = CMAKE_SOURCE_DIR[sizeof( CMAKE_SOURCE_DIR ) - 1] == '/' ? sizeof( CMAKE_SOURCE_DIR ) + 1 : sizeof( CMAKE_SOURCE_DIR );
#define LoggedExec( query, sql ) execLogged( query, sql, QString( QString( __FILE__ ).mid( sMssqlConQueryLogFilePrefixLength ) + ':' + QString::number( __LINE__ ) + " (" + __FUNCTION__ + ")" ) )
#define LoggedExecPrepared( query ) execPreparedLogged( query, QString( QString( __FILE__ ).mid( sMssqlConQueryLogFilePrefixLength ) + ':' + QString::number( __LINE__ ) + " (" + __FUNCTION__ + ")" ) )
#define LoggedExecMetadata( query, sql, uri ) \
  execLogged( query, sql, uri, QString( QString( __FILE__ ).mid( sMssqlConQueryLogFilePrefixLength ) + ':' + QString::number( __LINE__ ) + " (" + __FUNCTION__ + ")" ) )


const QString QgsMssqlProvider::MSSQL_PROVIDER_KEY = u"mssql"_s;
const QString QgsMssqlProvider::MSSQL_PROVIDER_DESCRIPTION = u"MSSQL spatial data provider"_s;
int QgsMssqlProvider::sConnectionId = 0;

QgsMssqlProvider::QgsMssqlProvider( const QString &uri, const ProviderOptions &options, Qgis::DataProviderReadFlags flags )
  : QgsVectorDataProvider( uri, options, flags )
  , mUri( uri )
  , mShared( new QgsMssqlSharedData )
{
  if ( !mUri.srid().isEmpty() )
  {
    bool ok = false;
    mSRId = mUri.srid().toInt( &ok );
    if ( !ok )
    {
      mSRId = -1;
    }
  }

  mWkbType = mUri.wkbType();

  mValid = true;

  mUseEstimatedMetadata = mUri.useEstimatedMetadata();
  if ( mReadFlags & Qgis::DataProviderReadFlag::TrustDataSource )
  {
    mUseEstimatedMetadata = true;
  }

  mDisableInvalidGeometryHandling = mUri.hasParam( u"disableInvalidGeometryHandling"_s ) ? mUri.param( u"disableInvalidGeometryHandling"_s ).toInt() : false;

  mUseGeometryColumnsTableForExtent = mUri.hasParam( u"extentInGeometryColumns"_s ) ? mUri.param( u"extentInGeometryColumns"_s ).toInt() : false;

  mSqlWhereClause = mUri.sql();

  mConn = QgsMssqlDatabase::connectDb( mUri, false );
  if ( !mConn )
  {
    mValid = false;
    return;
  }
  QSqlDatabase db = mConn->db();

  if ( !db.isOpen() )
  {
    setLastError( db.lastError().text() );
    QgsDebugError( mLastError );
    mValid = false;
    return;
  }

  // Database successfully opened; we can now issue SQL commands.

  if ( mSchemaName.isEmpty() && mUri.table().startsWith( '(' ) && mUri.table().endsWith( ')' ) )
  {
    mIsQuery = true;
    mQuery = mUri.table();
  }
  else
  {
    mIsQuery = false;
    if ( !mUri.schema().isEmpty() )
      mSchemaName = mUri.schema();
    else
      mSchemaName = u"dbo"_s;

    if ( !mUri.table().isEmpty() )
    {
      // the layer name has been specified
      mTableName = mUri.table();
      QStringList sl = mTableName.split( '.' );
      if ( sl.length() == 2 )
      {
        mSchemaName = sl[0];
        mTableName = sl[1];
      }
      mTables = QStringList( mTableName );
    }
    else
    {
      // Get a list of table
      mTables = db.tables( QSql::Tables );
      if ( !mTables.isEmpty() )
        mTableName = mTables[0];
      else
        mValid = false;
    }
  }

  if ( mValid )
  {
    if ( !mUri.geometryColumn().isEmpty() )
      mGeometryColName = mUri.geometryColumn();

    if ( !mIsQuery )
    {
      if ( mSRId < 0 || mWkbType == Qgis::WkbType::Unknown || mGeometryColName.isEmpty() )
      {
        loadMetadataFromGeometryColumnsTable();
      }
      else
      {
        // TODO query??
      }
    }
    loadFields();

    UpdateStatistics( mUseEstimatedMetadata );

    //only for views, defined in layer data when loading layer for first time
    bool primaryKeyFromGeometryColumnsTable = mUri.hasParam( u"primaryKeyInGeometryColumns"_s ) ? mUri.param( u"primaryKeyInGeometryColumns"_s ).toInt() : false;

    QStringList cols;
    if ( primaryKeyFromGeometryColumnsTable )
    {
      mPrimaryKeyType = QgsMssqlDatabase::PrimaryKeyType::Unknown;
      mPrimaryKeyAttrs.clear();
      primaryKeyFromGeometryColumnsTable = getPrimaryKeyFromGeometryColumns( cols );
      if ( !primaryKeyFromGeometryColumnsTable )
        QgsMessageLog::logMessage( tr( "Invalid primary key from geometry_columns table for layer '%1', get primary key from the layer." ).arg( mUri.table() ), tr( "MS SQL Server" ) );
    }

    if ( !primaryKeyFromGeometryColumnsTable )
    {
      const QString primaryKey = mUri.keyColumn();
      if ( !primaryKey.isEmpty() )
      {
        mPrimaryKeyAttrs.clear();
        cols = parseUriKey( primaryKey );
      }
    }

    if ( mValid )
    {
      for ( const QString &col : std::as_const( cols ) )
      {
        const int idx = mAttributeFields.indexFromName( col );
        if ( idx < 0 )
        {
          QgsMessageLog::logMessage( tr( "Key field '%1' for view/query not found." ).arg( col ), tr( "MSSQL" ) );
          mPrimaryKeyType = QgsMssqlDatabase::PrimaryKeyType::Unknown;
          mPrimaryKeyAttrs.clear();
          break;
        }

        const QgsField &fld = mAttributeFields.at( idx );

        if ( mPrimaryKeyAttrs.size() == 0 && ( fld.type() == QMetaType::Type::Int || fld.type() == QMetaType::Type::LongLong || ( fld.type() == QMetaType::Type::Double && fld.precision() == 0 ) ) )
        {
          mPrimaryKeyType = QgsMssqlDatabase::PrimaryKeyType::Int;
        }
        else
        {
          mPrimaryKeyType = QgsMssqlDatabase::PrimaryKeyType::FidMap;
        }

        mPrimaryKeyAttrs << idx;
      }

      if ( mGeometryColName.isEmpty() )
      {
        // table contains no geometries
        mWkbType = Qgis::WkbType::NoGeometry;
        mSRId = -1;
      }
    }
  }


  if ( mValid && mIsQuery && mPrimaryKeyAttrs.isEmpty() )
  {
    const QString error = u"No primary key could be found for query %1"_s.arg( mQuery );
    QgsDebugError( error );
    mValid = false;
    setLastError( error );
  }

  //fill type names into sets
  setNativeTypes( QgsMssqlConnection::nativeTypes() );
}

QgsMssqlProvider::~QgsMssqlProvider()
{}

QgsAbstractFeatureSource *QgsMssqlProvider::featureSource() const
{
  return new QgsMssqlFeatureSource( this );
}

QgsFeatureIterator QgsMssqlProvider::getFeatures( const QgsFeatureRequest &request ) const
{
  if ( !mValid )
  {
    QgsDebugError( u"Read attempt on an invalid mssql data source"_s );
    return QgsFeatureIterator();
  }

  return QgsFeatureIterator( new QgsMssqlFeatureIterator( new QgsMssqlFeatureSource( this ), true, request ) );
}

void QgsMssqlProvider::loadMetadataFromGeometryColumnsTable()
{
  QSqlQuery query = createQuery();
  query.setForwardOnly( true );
  const QString sql = u"IF OBJECT_ID('geometry_columns', 'U') IS NOT NULL "
                      u"SELECT f_geometry_column, srid, geometry_type, coord_dimension "
                      u"FROM geometry_columns WHERE f_table_schema=%1 AND f_table_name=%2"_s.arg( QgsMssqlUtils::quotedValue( mSchemaName ), QgsMssqlUtils::quotedValue( mTableName ) );

  if ( !LoggedExec( query, sql ) )
  {
    QgsDebugError( u"SQL:%1\n  Error:%2"_s.arg( query.lastQuery(), query.lastError().text() ) );
  }
  else if ( query.isActive() && query.next() )
  {
    mGeometryColName = query.value( 0 ).toString();
    bool ok = false;
    const int retrievedSrid = query.value( 1 ).toInt( &ok );
    if ( ok )
    {
      mSRId = retrievedSrid;
    }
    const int dimensions = query.value( 3 ).toInt();
    const QString detectedType { QgsMssqlProvider::typeFromMetadata( query.value( 2 ).toString().toUpper(), dimensions ) };
    mWkbType = getWkbType( detectedType );
  }
  else
  {
    QgsDebugError( u"Could not retrieve geometry metadata for %1.%2 from geometry_columns: table does not exist or no matching record"_s
                     .arg( QgsMssqlUtils::quotedIdentifier( mSchemaName ), QgsMssqlUtils::quotedIdentifier( mTableName ) ) );
  }
}

bool QgsMssqlProvider::execLogged( QSqlQuery &qry, const QString &sql, const QString &queryOrigin ) const
{
  QgsDatabaseQueryLogWrapper logWrapper { sql, uri().uri(), u"mssql"_s, u"QgsMssqlProvider"_s, queryOrigin };
  const bool res { qry.exec( sql ) };
  if ( !res )
  {
    logWrapper.setError( qry.lastError().text() );
  }
  else
  {
    if ( qry.isSelect() )
    {
      logWrapper.setFetchedRows( qry.size() );
    }
    else
    {
      logWrapper.setFetchedRows( qry.numRowsAffected() );
    }
  }
  logWrapper.setQuery( qry.lastQuery() );
  return res;
}

bool QgsMssqlProvider::execPreparedLogged( QSqlQuery &qry, const QString &queryOrigin ) const
{
  QgsDatabaseQueryLogWrapper logWrapper { qry.lastQuery(), uri().uri(), u"mssql"_s, u"QgsMssqlProvider"_s, queryOrigin };
  const bool res { qry.exec() };
  if ( !res )
  {
    logWrapper.setError( qry.lastError().text() );
  }
  else
  {
    if ( qry.isSelect() )
    {
      logWrapper.setFetchedRows( qry.size() );
    }
    else
    {
      logWrapper.setFetchedRows( qry.numRowsAffected() );
    }
  }
  logWrapper.setQuery( qry.lastQuery() );
  return res;
}

void QgsMssqlProvider::reloadProviderData()
{
  mRefreshFeatureCount = true;
  mFeaturesCounted = static_cast< long long >( Qgis::FeatureCountState::UnknownCount );
  mExtent.setNull();
}

void QgsMssqlProvider::setLastError( const QString &error )
{
  appendError( error );
  mLastError = error;
}

QSqlQuery QgsMssqlProvider::createQuery() const
{
  std::shared_ptr<QgsMssqlDatabase> conn = connection();
  return conn->createQuery();
}

void QgsMssqlProvider::loadFields()
{
  mAttributeFields.clear();
  mDefaultValues.clear();
  mComputedColumns.clear();

  std::shared_ptr<QgsMssqlDatabase> conn = connection();

  QgsMssqlDatabase::FieldDetails details;
  details.geometryColumnName = mGeometryColName;

  QString error;
  const bool result = mIsQuery ? conn->loadQueryFields( details, mQuery, error ) : conn->loadFields( details, mSchemaName, mTableName, error );
  if ( !result )
  {
    pushError( error );
    return;
  }

  mComputedColumns = details.computedColumns;
  mGeometryColName = details.geometryColumnName;
  mGeometryColType = details.geometryColumnType;
  mParser.mIsGeography = details.isGeography;
  mPrimaryKeyType = details.primaryKeyType;
  mPrimaryKeyAttrs = details.primaryKeyAttrs;
  mAttributeFields = details.attributeFields;
  mDefaultValues = details.defaultValues;

  if ( !mIsQuery && mPrimaryKeyAttrs.isEmpty() )
  {
    const QString error = u"No primary key could be found on table %1"_s.arg( mTableName );
    QgsDebugError( error );
    mValid = false;
    setLastError( error );
  }
}

QString QgsMssqlProvider::defaultValueClause( int fieldId ) const
{
  const QString defVal = mDefaultValues.value( fieldId, QString() );

  if ( defVal.isEmpty() )
    return QString();

  // NOTE: If EvaluateDefaultValues is activated it is impossible to get the defaultValueClause.
  //       This also apply to QgsPostgresProvider::defaultValueClause.
  if ( !providerProperty( EvaluateDefaultValues, false ).toBool() )
    return defVal;

  return QString();
}

QVariant QgsMssqlProvider::defaultValue( int fieldId ) const
{
  const QString defVal = mDefaultValues.value( fieldId, QString() );

  if ( defVal.isEmpty() )
    return QVariant();

  if ( !providerProperty( EvaluateDefaultValues, false ).toBool() )
    return QVariant();

  const QString sql = u"select %1"_s.arg( defVal );

  QSqlQuery query = createQuery();
  query.setForwardOnly( true );

  if ( !LoggedExec( query, sql ) )
  {
    const QString errorMessage( tr( "Could not execute query: %1" ).arg( query.lastError().text() ) );
    QgsDebugError( errorMessage );
    pushError( errorMessage );
    return QVariant();
  }

  if ( !query.next() )
  {
    const QString errorMessage( tr( "Could not fetch next query value: %1" ).arg( query.lastError().text() ) );
    QgsDebugError( errorMessage );
    pushError( errorMessage );
    return QVariant();
  }

  const QVariant res = query.value( 0 );
  return QgsVariantUtils::isNull( res ) ? QVariant() : res;
}

bool QgsMssqlProvider::skipConstraintCheck( int fieldIndex, QgsFieldConstraints::Constraint, const QVariant &value ) const
{
  if ( providerProperty( EvaluateDefaultValues, false ).toBool() )
  {
    return !mDefaultValues.value( fieldIndex ).isEmpty();
  }
  else
  {
    // stricter check - if we are evaluating default values only on commit then we can only bypass the check
    // if the attribute values matches the original default clause
    return mDefaultValues.contains( fieldIndex )
           && !mDefaultValues.value( fieldIndex ).isEmpty()
           && ( mDefaultValues.value( fieldIndex ) == value.toString() || QgsVariantUtils::isUnsetAttributeValue( value ) )
           && !QgsVariantUtils::isNull( value );
  }
}

QString QgsMssqlProvider::storageType() const
{
  return u"MSSQL spatial database"_s;
}

QVariant QgsMssqlProvider::convertTimeValue( const QVariant &value )
{
  if ( value.isValid() && value.userType() == QMetaType::Type::QByteArray )
  {
    // time fields can be returned as byte arrays... woot
    const QByteArray ba = value.toByteArray();
    if ( ba.length() >= 5 )
    {
      const int hours = ba.at( 0 );
      const int mins = ba.at( 2 );
      const int seconds = ba.at( 4 );
      QVariant t = QTime( hours, mins, seconds );
      if ( !t.isValid() ) // can't handle it
        t = QgsVariantUtils::createNullVariant( QMetaType::Type::QTime );
      return t;
    }
    return QgsVariantUtils::createNullVariant( QMetaType::Type::QTime );
  }
  return value;
}

// Returns the minimum value of an attribute
QVariant QgsMssqlProvider::minimumValue( int index ) const
{
  if ( index < 0 || index >= mAttributeFields.count() )
  {
    return QVariant();
  }

  // get the field name
  const QgsField &fld = mAttributeFields.at( index );
  QString sql = u"SELECT min(%1) FROM "_s.arg( QgsMssqlUtils::quotedIdentifier( fld.name() ) );

  if ( mIsQuery )
  {
    sql += u" (%1) q %2"_s.arg( mQuery, !mSqlWhereClause.isEmpty() ? u" WHERE (%1)"_s.arg( mSqlWhereClause ) : QString() );
  }
  else
  {
    sql += u" %1.%2"_s.arg( QgsMssqlUtils::quotedIdentifier( mSchemaName ), QgsMssqlUtils::quotedIdentifier( mTableName ) );
    if ( !mSqlWhereClause.isEmpty() )
    {
      sql += " WHERE (" + mSqlWhereClause + ')';
    }
  }

  QSqlQuery query = createQuery();
  query.setForwardOnly( true );

  if ( !LoggedExec( query, sql ) )
  {
    QgsDebugError( u"SQL:%1\n  Error:%2"_s.arg( query.lastQuery(), query.lastError().text() ) );
  }

  if ( query.isActive() && query.next() )
  {
    QVariant v = query.value( 0 );
    if ( fld.type() == QMetaType::Type::QTime )
      v = convertTimeValue( v );
    if ( v.userType() != fld.type() )
      v = convertValue( fld.type(), v.toString() );
    return v;
  }

  return QVariant();
}

// Returns the maximum value of an attribute
QVariant QgsMssqlProvider::maximumValue( int index ) const
{
  if ( index < 0 || index >= mAttributeFields.count() )
  {
    return QVariant();
  }

  // get the field name
  const QgsField &fld = mAttributeFields.at( index );
  QString sql = u"SELECT max(%1) FROM "_s.arg( QgsMssqlUtils::quotedIdentifier( fld.name() ) );

  if ( mIsQuery )
  {
    sql += u" (%1) q %2"_s.arg( mQuery, !mSqlWhereClause.isEmpty() ? u" WHERE (%1)"_s.arg( mSqlWhereClause ) : QString() );
  }
  else
  {
    sql += u" %1.%2"_s.arg( QgsMssqlUtils::quotedIdentifier( mSchemaName ), QgsMssqlUtils::quotedIdentifier( mTableName ) );
    if ( !mSqlWhereClause.isEmpty() )
    {
      sql += " WHERE (" + mSqlWhereClause + ')';
    }
  }

  QSqlQuery query = createQuery();
  query.setForwardOnly( true );

  if ( !LoggedExec( query, sql ) )
  {
    QgsDebugError( u"SQL:%1\n  Error:%2"_s.arg( query.lastQuery(), query.lastError().text() ) );
  }

  if ( query.isActive() && query.next() )
  {
    QVariant v = query.value( 0 );
    if ( fld.type() == QMetaType::Type::QTime )
      v = convertTimeValue( v );
    if ( v.userType() != fld.type() )
      v = convertValue( fld.type(), v.toString() );
    return v;
  }

  return QVariant();
}

// Returns the list of unique values of an attribute
QSet<QVariant> QgsMssqlProvider::uniqueValues( int index, int limit ) const
{
  QSet<QVariant> uniqueValues;
  if ( index < 0 || index >= mAttributeFields.count() )
  {
    return uniqueValues;
  }

  // get the field name
  const QgsField &fld = mAttributeFields.at( index );
  QString sql = u"SELECT DISTINCT "_s;

  if ( limit > 0 )
  {
    sql += u" TOP %1 "_s.arg( limit );
  }

  sql += u"%1 FROM "_s.arg( QgsMssqlUtils::quotedIdentifier( fld.name() ) );


  if ( mIsQuery )
  {
    sql += u" (%1) q %2"_s.arg( mQuery, !mSqlWhereClause.isEmpty() ? u" WHERE (%1)"_s.arg( mSqlWhereClause ) : QString() );
  }
  else
  {
    sql += u" %1.%2"_s.arg( QgsMssqlUtils::quotedIdentifier( mSchemaName ), QgsMssqlUtils::quotedIdentifier( mTableName ) );
    if ( !mSqlWhereClause.isEmpty() )
    {
      sql += " where (" + mSqlWhereClause + ')';
    }
  }

  QSqlQuery query = createQuery();
  query.setForwardOnly( true );

  if ( !LoggedExec( query, sql ) )
  {
    QgsDebugError( u"SQL:%1\n  Error:%2"_s.arg( query.lastQuery(), query.lastError().text() ) );
  }

  if ( query.isActive() )
  {
    // read all features
    while ( query.next() )
    {
      QVariant v = query.value( 0 );
      if ( fld.type() == QMetaType::Type::QTime )
        v = convertTimeValue( v );
      if ( v.userType() != fld.type() )
        v = convertValue( fld.type(), v.toString() );
      uniqueValues.insert( v );
    }
  }
  return uniqueValues;
}

QStringList QgsMssqlProvider::uniqueStringsMatching( int index, const QString &substring, int limit, QgsFeedback *feedback ) const
{
  QStringList results;

  if ( index < 0 || index >= mAttributeFields.count() )
  {
    return results;
  }

  // get the field name
  const QgsField &fld = mAttributeFields.at( index );
  QString sql = u"SELECT DISTINCT "_s;

  if ( limit > 0 )
  {
    sql += u" TOP %1 "_s.arg( limit );
  }

  sql += u"%1 FROM "_s.arg( QgsMssqlUtils::quotedIdentifier( fld.name() ) );

  if ( mIsQuery )
  {
    sql += u" (%1) q WHERE %2"_s.arg( mQuery, !mSqlWhereClause.isEmpty() ? u" (%1) AND "_s.arg( mSqlWhereClause ) : QString() );
  }
  else
  {
    sql += u" %1.%2 WHERE "_s.arg( QgsMssqlUtils::quotedIdentifier( mSchemaName ), QgsMssqlUtils::quotedIdentifier( mTableName ) );
    if ( !mSqlWhereClause.isEmpty() )
    {
      sql += u" (%1) AND "_s.arg( mSqlWhereClause );
    }
  }

  sql += u" %1 LIKE '%%2%'"_s.arg( QgsMssqlUtils::quotedIdentifier( fld.name() ), substring );

  QSqlQuery query = createQuery();
  query.setForwardOnly( true );

  if ( !LoggedExec( query, sql ) )
  {
    QgsDebugError( u"SQL:%1\n  Error:%2"_s.arg( query.lastQuery(), query.lastError().text() ) );
  }

  if ( query.isActive() )
  {
    // read all features
    while ( query.next() )
    {
      results << query.value( 0 ).toString();
      if ( feedback && feedback->isCanceled() )
        break;
    }
  }
  return results;
}

// update the extent, wkb type and srid for this layer, returns false if fails
void QgsMssqlProvider::UpdateStatistics( bool estimate ) const
{
  if ( mGeometryColName.isEmpty() )
  {
    return;
  }

  // get features to calculate the statistics
  QString statement;

  QSqlQuery query = createQuery();
  query.setForwardOnly( true );


  if ( mUseGeometryColumnsTableForExtent )
  {
    if ( !getExtentFromGeometryColumns( mExtent ) )
      QgsMessageLog::logMessage( tr( "Invalid extent from geometry_columns table for layer '%1', get extent from the layer." ).arg( mTableName ), tr( "MSSQL" ) );
    else
      return;
  }

  if ( !mIsQuery && mSRId >= 0 )
  {
    // Get the extents from the spatial index table to speed up load times.
    // We have to use max() and min() because you can have more then one index but the biggest area is what we want to use.
    const QString sql = "SELECT min(bounding_box_xmin), min(bounding_box_ymin), max(bounding_box_xmax), max(bounding_box_ymax)"
                        " FROM sys.spatial_index_tessellations WHERE object_id = OBJECT_ID('[%1].[%2]')";

    statement = QString( sql ).arg( mSchemaName, mTableName );

    if ( LoggedExec( query, statement ) )
    {
      if ( query.next()
           && ( !QgsVariantUtils::isNull( query.value( 0 ) ) || !QgsVariantUtils::isNull( query.value( 1 ) ) || !QgsVariantUtils::isNull( query.value( 2 ) ) || !QgsVariantUtils::isNull( query.value( 3 ) ) ) )
      {
        QgsDebugMsgLevel( u"Found extents in spatial index"_s, 2 );
        mExtent.setXMinimum( query.value( 0 ).toDouble() );
        mExtent.setYMinimum( query.value( 1 ).toDouble() );
        mExtent.setXMaximum( query.value( 2 ).toDouble() );
        mExtent.setYMaximum( query.value( 3 ).toDouble() );
        return;
      }
    }
    else
    {
      QgsDebugError( u"SQL:%1\n  Error:%2"_s.arg( query.lastQuery(), query.lastError().text() ) );
    }
  }

  // If we can't find the extents in the spatial index table just do what we normally do.
  bool readAllGeography = false;
  QString sridColumns;
  if ( mSRId < 0 )
  {
    // piggy-back unknown SRId retrieval onto extent calculation, using min(Srid) and max(Srid) to get single scalar values
    // since the extent query will only return a SINGLE row. That's enough to tell us whether there's a single distinct
    // srid in use
    sridColumns = u", min(%1.STSrid), max(%1.STSrid)"_s.arg( QgsMssqlUtils::quotedIdentifier( mGeometryColName ) );
  }

  if ( estimate )
  {
    if ( mGeometryColType == "geometry"_L1 )
    {
      if ( mDisableInvalidGeometryHandling )
        statement = u"select min(%1.STPointN(1).STX), min(%1.STPointN(1).STY), max(%1.STPointN(1).STX), max(%1.STPointN(1).STY)"_s.arg( QgsMssqlUtils::quotedIdentifier( mGeometryColName ) );
      else
        statement = u"select min(case when (%1.STIsValid() = 1) THEN %1.STPointN(1).STX else NULL end), min(case when (%1.STIsValid() = 1) THEN %1.STPointN(1).STY else NULL end), max(case when (%1.STIsValid() = 1) THEN %1.STPointN(1).STX else NULL end), max(case when (%1.STIsValid() = 1) THEN %1.STPointN(1).STY else NULL end)"_s
                      .arg( QgsMssqlUtils::quotedIdentifier( mGeometryColName ) );

      if ( !sridColumns.isEmpty() )
        statement += sridColumns;
    }
    else
    {
      if ( mDisableInvalidGeometryHandling )
        statement = u"select min(%1.STPointN(1).Long), min(%1.STPointN(1).Lat), max(%1.STPointN(1).Long), max(%1.STPointN(1).Lat)"_s.arg( QgsMssqlUtils::quotedIdentifier( mGeometryColName ) );
      else
        statement = u"select min(case when (%1.STIsValid() = 1) THEN %1.STPointN(1).Long  else NULL end), min(case when (%1.STIsValid() = 1) THEN %1.STPointN(1).Lat else NULL end), max(case when (%1.STIsValid() = 1) THEN %1.STPointN(1).Long else NULL end), max(case when (%1.STIsValid() = 1) THEN %1.STPointN(1).Lat else NULL end)"_s
                      .arg( QgsMssqlUtils::quotedIdentifier( mGeometryColName ) );
    }

    // we will first try to sample a small portion of the table/view, so the count of rows involved
    // will be useful to evaluate if we have enough data to use the sample
    statement += ", count(*)";
  }
  else
  {
    if ( mGeometryColType == "geometry"_L1 )
    {
      if ( mDisableInvalidGeometryHandling )
        statement = u"select min(%1.STEnvelope().STPointN(1).STX), min(%1.STEnvelope().STPointN(1).STY), max(%1.STEnvelope().STPointN(3).STX), max(%1.STEnvelope().STPointN(3).STY)"_s.arg(
          QgsMssqlUtils::quotedIdentifier( mGeometryColName )
        );
      else
        statement = u"select min(case when (%1.STIsValid() = 1) THEN %1.STEnvelope().STPointN(1).STX  else NULL end), min(case when (%1.STIsValid() = 1) THEN %1.STEnvelope().STPointN(1).STY else NULL end), max(case when (%1.STIsValid() = 1) THEN %1.STEnvelope().STPointN(3).STX else NULL end), max(case when (%1.STIsValid() = 1) THEN %1.STEnvelope().STPointN(3).STY else NULL end)"_s
                      .arg( QgsMssqlUtils::quotedIdentifier( mGeometryColName ) );
      if ( !sridColumns.isEmpty() )
        statement += sridColumns;
    }
    else
    {
      statement = u"select %1"_s.arg( QgsMssqlUtils::quotedIdentifier( mGeometryColName ) );
      readAllGeography = true;
    }
  }

  if ( mIsQuery )
  {
    statement += u" FROM (%1) q %2"_s.arg( mQuery, !mSqlWhereClause.isEmpty() ? u" WHERE (%1)"_s.arg( mSqlWhereClause ) : QString() );
  }
  else
  {
    statement += u" FROM %1.%2"_s.arg( QgsMssqlUtils::quotedIdentifier( mSchemaName ), QgsMssqlUtils::quotedIdentifier( mTableName ) );
    if ( !mSqlWhereClause.isEmpty() )
    {
      statement += " where (" + mSqlWhereClause + ')';
    }
  }

  if ( estimate )
  {
    // Try to use just 1% sample of the whole table/view to limit the amount of rows accessed.
    // This heuristic may fail (e.g. when the table is small or when primary key values do not
    // get sampled enough) so in case we do not have at least 10 features, we fall back to full
    // traversal of the table/view

    const int minSampleCount = 10;

    QString cols, delim;
    for ( const auto idx : mPrimaryKeyAttrs )
    {
      const QgsField &fld = mAttributeFields.at( idx );
      cols += delim + QgsMssqlUtils::quotedIdentifier( fld.name() );
      delim = u","_s;
    }

    // See https://docs.microsoft.com/en-us/previous-versions/software-testing/cc441928(v=msdn.10)
    const QString sampleFilter = QString( "(ABS(CAST((BINARY_CHECKSUM(%1)) as int)) % 100) = 42" ).arg( cols );
    const int sampleFilterCol = sridColumns.isEmpty() ? 4 : 6;

    const QString statementSample = statement + ( mSqlWhereClause.isEmpty() ? " WHERE " : " AND " ) + sampleFilter;

    if ( LoggedExec( query, statementSample ) && query.next() )
    {
      const int sampleCount = query.value( sampleFilterCol ).toInt();
      if ( sampleCount < minSampleCount )
      {
        QgsDebugMsgLevel(
          u"Could not use estimated statistics for %1.%2: sample count %3 is too low"_s.arg( QgsMssqlUtils::quotedIdentifier( mSchemaName ), QgsMssqlUtils::quotedIdentifier( mTableName ) ).arg( sampleCount ),
          2
        );
      }
      if ( !QgsVariantUtils::isNull( query.value( 0 ) ) && sampleCount >= minSampleCount )
      {
        mExtent.setXMinimum( query.value( 0 ).toDouble() );
        mExtent.setYMinimum( query.value( 1 ).toDouble() );
        mExtent.setXMaximum( query.value( 2 ).toDouble() );
        mExtent.setYMaximum( query.value( 3 ).toDouble() );

        if ( mSRId < 0 )
        {
          QSet< int > srIdExtrema;
          bool ok = false;
          if ( !QgsVariantUtils::isNull( query.value( 4 ) ) )
          {
            const int retrievedSrid = query.value( 4 ).toInt( &ok );
            if ( ok )
            {
              srIdExtrema.insert( retrievedSrid );
            }
          }
          if ( !QgsVariantUtils::isNull( query.value( 5 ) ) )
          {
            const int retrievedSrid = query.value( 5 ).toInt( &ok );
            if ( ok )
            {
              srIdExtrema.insert( retrievedSrid );
            }
          }
          if ( srIdExtrema.size() == 1 )
          {
            mSRId = *srIdExtrema.constBegin();
          }
          else
          {
            QgsDebugError( u"Could not determine srid for %1.%2: found multiple IDs"_s.arg( QgsMssqlUtils::quotedIdentifier( mSchemaName ), QgsMssqlUtils::quotedIdentifier( mTableName ) ) );
          }
        }

        return;
      }
    }
  }

  if ( !LoggedExec( query, statement ) )
  {
    QgsDebugError( u"SQL:%1\n  Error:%2"_s.arg( query.lastQuery(), query.lastError().text() ) );
  }

  if ( !query.isActive() )
  {
    return;
  }

  if ( !readAllGeography && query.next() )
  {
    if ( QgsVariantUtils::isNull( query.value( 0 ) ) || QgsVariantUtils::isNull( query.value( 1 ) ) || QgsVariantUtils::isNull( query.value( 2 ) ) || QgsVariantUtils::isNull( query.value( 3 ) ) )
    {
      mExtent.setNull();
    }
    else
    {
      mExtent.setXMinimum( query.value( 0 ).toDouble() );
      mExtent.setYMinimum( query.value( 1 ).toDouble() );
      mExtent.setXMaximum( query.value( 2 ).toDouble() );
      mExtent.setYMaximum( query.value( 3 ).toDouble() );
    }

    if ( mSRId < 0 )
    {
      QSet< int > srIdExtrema;
      bool ok = false;
      if ( !QgsVariantUtils::isNull( query.value( 4 ) ) )
      {
        const int retrievedSrid = query.value( 4 ).toInt( &ok );
        if ( ok )
        {
          srIdExtrema.insert( retrievedSrid );
        }
      }
      if ( !QgsVariantUtils::isNull( query.value( 5 ) ) )
      {
        const int retrievedSrid = query.value( 5 ).toInt( &ok );
        if ( ok )
        {
          srIdExtrema.insert( retrievedSrid );
        }
      }
      if ( srIdExtrema.size() == 1 )
      {
        mSRId = *srIdExtrema.constBegin();
      }
      else
      {
        QgsDebugError( u"Could not determine srid for %1.%2: found multiple IDs"_s.arg( QgsMssqlUtils::quotedIdentifier( mSchemaName ), QgsMssqlUtils::quotedIdentifier( mTableName ) ) );
      }
    }

    return;
  }

  // We have to read all the geometry if readAllGeography is true.
  while ( query.next() )
  {
    QByteArray ar = query.value( 0 ).toByteArray();
    std::unique_ptr<QgsAbstractGeometry> geom = mParser.parseSqlGeometry( reinterpret_cast<unsigned char *>( ar.data() ), ar.size() );
    if ( geom )
    {
      const QgsRectangle rect = geom->boundingBox();
      mExtent.combineExtentWith( rect );

      mWkbType = geom->wkbType();
      mSRId = mParser.GetSRSId();
    }
  }
}

// Return the extent of the layer
QgsRectangle QgsMssqlProvider::extent() const
{
  if ( mExtent.isNull() )
    UpdateStatistics( mUseEstimatedMetadata );
  return mExtent;
}

/**
 * Returns the feature type
 */
Qgis::WkbType QgsMssqlProvider::wkbType() const
{
  return mWkbType;
}

/**
 * Returns the feature type
 */
long long QgsMssqlProvider::featureCount() const
{
  if ( mRefreshFeatureCount )
  {
    mRefreshFeatureCount = false;

    QSqlQuery query = createQuery();
    query.setForwardOnly( true );

    QString sql;
    if ( !mSqlWhereClause.isEmpty() )
    {
      // Return the count that we get from the subset.
      if ( mIsQuery )
      {
        sql = u"SELECT count(*) FROM %1 q WHERE (%2)"_s.arg( mQuery, mSqlWhereClause );
      }
      else
      {
        sql = u"SELECT count(*) FROM %1.%2 WHERE (%3)"_s.arg( QgsMssqlUtils::quotedIdentifier( mSchemaName ), QgsMssqlUtils::quotedIdentifier( mTableName ), mSqlWhereClause );
      }
    }
    else
    {
      // If there is no subset set we can get the count from the system tables.
      // Which is faster then doing select count(*)
      if ( !mIsQuery )
      {
        sql = QStringLiteral(
                "SELECT rows"
                " FROM sys.tables t"
                " JOIN sys.partitions p ON t.object_id = p.object_id AND p.index_id IN (0,1)"
                " WHERE SCHEMA_NAME(t.schema_id) = %1 AND OBJECT_NAME(t.OBJECT_ID) = %2"
        )
                .arg( QgsMssqlUtils::quotedValue( mSchemaName ), QgsMssqlUtils::quotedValue( mTableName ) );
      }
      else
      {
        sql = { QStringLiteral( R"raw(SELECT COUNT(*) FROM (%1) q)raw" ).arg( mQuery ) };
      }
    }

    if ( LoggedExec( query, sql ) && query.next() )
    {
      mFeaturesCounted = query.value( 0 ).toLongLong();
    }
    else
    {
      // We couldn't get the rows from the sys tables. Can that ever happen?
      // Should just do a select count(*) here.
      QgsDebugError( u"Could not retrieve feature count using %1: %2 "_s.arg( sql, query.lastError().text() ) );
      mFeaturesCounted = static_cast< long long >( Qgis::FeatureCountState::UnknownCount );
    }
  }
  return mFeaturesCounted;
}

QgsFields QgsMssqlProvider::fields() const
{
  return mAttributeFields;
}

bool QgsMssqlProvider::isValid() const
{
  return mValid;
}

Qgis::ProviderStyleStorageCapabilities QgsMssqlProvider::styleStorageCapabilities() const
{
  Qgis::ProviderStyleStorageCapabilities storageCapabilities;
  if ( isValid() )
  {
    storageCapabilities |= Qgis::ProviderStyleStorageCapability::SaveToDatabase;
    storageCapabilities |= Qgis::ProviderStyleStorageCapability::LoadFromDatabase;
  }
  return storageCapabilities;
}

bool QgsMssqlProvider::addFeatures( QgsFeatureList &flist, Flags flags )
{
  if ( mIsQuery )
    return false;

  for ( QgsFeatureList::iterator it = flist.begin(); it != flist.end(); ++it )
  {
    if ( it->hasGeometry() && mWkbType == Qgis::WkbType::NoGeometry )
    {
      it->clearGeometry();
    }
    else if ( it->hasGeometry() && QgsWkbTypes::geometryType( it->geometry().wkbType() ) != QgsWkbTypes::geometryType( mWkbType ) )
    {
      pushError( tr( "Could not add feature with geometry type %1 to layer of type %2" ).arg( QgsWkbTypes::displayString( it->geometry().wkbType() ), QgsWkbTypes::displayString( mWkbType ) ) );
      if ( !mSkipFailures )
        return false;

      continue;
    }

    QString statement;
    QString values;
    if ( !( flags & QgsFeatureSink::FastInsert ) )
    {
      statement += "DECLARE @px TABLE ("_L1;

      QString delim;
      for ( const auto idx : mPrimaryKeyAttrs )
      {
        const QgsField &fld = mAttributeFields.at( idx );

        QString type = fld.typeName();
        if ( type.endsWith( " identity"_L1 ) )
          type = type.left( type.length() - 9 );
        if ( type == "char"_L1 || type == "varchar"_L1 )
        {
          if ( fld.length() > 0 )
            type = u"%1(%2)"_s.arg( type ).arg( fld.length() );
        }
        else if ( type == "numeric"_L1 || type == "decimal"_L1 )
        {
          if ( fld.length() > 0 && fld.precision() > 0 )
            type = u"%1(%2,%3)"_s.arg( type ).arg( fld.length() ).arg( fld.precision() );
        }

        statement += delim + u"[%1] %2"_s.arg( fld.name(), type );
        delim = ",";
      }

      statement += "); ";
    }

    statement += u"INSERT INTO [%1].[%2] ("_s.arg( mSchemaName, mTableName );

    bool first = true;
    QSqlQuery query = createQuery();
    query.setForwardOnly( true );

    const QgsAttributes attrs = it->attributes();

    for ( int i = 0; i < attrs.count(); ++i )
    {
      if ( i >= mAttributeFields.count() )
        break;

      const QgsField &fld = mAttributeFields.at( i );

      if ( fld.typeName().compare( "timestamp"_L1, Qt::CaseInsensitive ) == 0 )
        continue; // You can't update timestamp columns they are server only.

      if ( fld.typeName().endsWith( " identity"_L1, Qt::CaseInsensitive ) )
        continue; // skip identity field

      if ( fld.name().isEmpty() )
        continue; // invalid

      if ( QgsVariantUtils::isUnsetAttributeValue( attrs.at( i ) ) )
        continue;

      if ( mDefaultValues.contains( i ) && mDefaultValues.value( i ) == attrs.at( i ).toString() )
        continue; // skip fields having default values

      if ( mComputedColumns.contains( fld.name() ) )
        continue; // skip computed columns because they are done server side.

      if ( !first )
      {
        statement += ',';
        values += ',';
      }
      else
        first = false;

      statement += u"[%1]"_s.arg( fld.name() );
      values += '?'_L1;
    }

    // append geometry column name
    if ( !mGeometryColName.isEmpty() )
    {
      if ( !first )
      {
        statement += ',';
        values += ',';
      }

      statement += u"[%1]"_s.arg( mGeometryColName );
      if ( mGeometryColType == "geometry"_L1 )
      {
        if ( mUseWkb )
          values += u"geometry::STGeomFromWKB(?,%1).MakeValid()"_s.arg( mSRId );
        else
          values += u"geometry::STGeomFromText(?,%1).MakeValid()"_s.arg( mSRId );
      }
      else
      {
        if ( mUseWkb )
          values += u"geography::STGeomFromWKB(?,%1)"_s.arg( mSRId );
        else
          values += u"geography::STGeomFromText(?,%1)"_s.arg( mSRId );
      }
    }

    statement += ") "_L1;
    if ( !( flags & QgsFeatureSink::FastInsert ) && !mPrimaryKeyAttrs.isEmpty() )
    {
      statement += " OUTPUT "_L1;

      QString delim;

      for ( const auto idx : std::as_const( mPrimaryKeyAttrs ) )
      {
        const QgsField &fld = mAttributeFields.at( idx );
        statement += delim + u"inserted.[%1]"_s.arg( fld.name() );
        delim = u","_s;
      }

      statement += " INTO @px "_L1;
    }

    statement += u" VALUES ("_s + values + ')';

    if ( !( flags & QgsFeatureSink::FastInsert && !mPrimaryKeyAttrs.isEmpty() ) )
    {
      statement += "; SELECT * FROM @px;"_L1;
    }

    // use prepared statement to prevent from sql injection
    if ( !query.prepare( statement ) )
    {
      const QString msg = query.lastError().text();
      QgsDebugError( u"SQL:%1\n  Error:%2"_s.arg( query.lastQuery(), query.lastError().text() ) );
      if ( !mSkipFailures )
      {
        pushError( msg );
        return false;
      }
      else
        continue;
    }

    for ( int i = 0; i < attrs.count(); ++i )
    {
      if ( i >= mAttributeFields.count() )
        break;

      const QgsField &fld = mAttributeFields.at( i );

      if ( fld.typeName().compare( "timestamp"_L1, Qt::CaseInsensitive ) == 0 )
        continue; // You can't update timestamp columns they are server only.

      if ( fld.typeName().endsWith( " identity"_L1, Qt::CaseInsensitive ) )
        continue; // skip identity field

      if ( fld.name().isEmpty() )
        continue; // invalid

      if ( QgsVariantUtils::isUnsetAttributeValue( attrs.at( i ) ) )
        continue;

      if ( mDefaultValues.contains( i ) && mDefaultValues.value( i ) == attrs.at( i ).toString() )
        continue; // skip fields having default values

      if ( mComputedColumns.contains( fld.name() ) )
        continue; // skip computed columns because they are done server side.

      const QMetaType::Type type = fld.type();
      if ( QgsVariantUtils::isNull( attrs.at( i ) ) )
      {
        // binding null values
        if ( type == QMetaType::Type::QDate || type == QMetaType::Type::QDateTime )
          query.addBindValue( QgsVariantUtils::createNullVariant( QMetaType::Type::QString ) );
        else
          query.addBindValue( QgsVariantUtils::createNullVariant( type ) );
      }
      else if ( type == QMetaType::Type::Int )
      {
        // binding an INTEGER value
        query.addBindValue( attrs.at( i ).toInt() );
      }
      else if ( type == QMetaType::Type::Double )
      {
        // binding a DOUBLE value
        query.addBindValue( attrs.at( i ).toDouble() );
      }
      else if ( type == QMetaType::Type::QString )
      {
        // binding a TEXT value
        query.addBindValue( attrs.at( i ).toString() );
      }
      else if ( type == QMetaType::Type::QTime )
      {
        // binding a TIME value
        query.addBindValue( attrs.at( i ).toTime().toString( Qt::ISODate ) );
      }
      else if ( type == QMetaType::Type::QDate )
      {
        // binding a DATE value
        query.addBindValue( attrs.at( i ).toDate().toString( Qt::ISODate ) );
      }
      else if ( type == QMetaType::Type::QDateTime )
      {
        // binding a DATETIME value
        query.addBindValue( attrs.at( i ).toDateTime().toString( Qt::ISODate ) );
      }
      else
      {
        query.addBindValue( attrs.at( i ) );
      }
    }

    if ( !mGeometryColName.isEmpty() )
    {
      QgsGeometry geom = it->geometry();
      if ( QgsWkbTypes::isMultiType( mWkbType ) && !geom.isMultipart() )
      {
        geom.convertToMultiType();
      }
      if ( mUseWkb )
      {
        const QByteArray bytea = geom.asWkb();
        query.addBindValue( bytea, QSql::In | QSql::Binary );
      }
      else
      {
        QString wkt;
        if ( !geom.isNull() )
        {
          // Z and M on the end of a WKT string isn't valid for
          // SQL Server so we have to remove it first.
          wkt = geom.asWkt();
          const thread_local QRegularExpression wktRx( u"[mzMZ]+\\s*\\("_s );
          wkt.replace( wktRx, u"("_s );
          // if we have M value only, we need to insert null-s for the Z value
          if ( QgsWkbTypes::hasM( geom.wkbType() ) && !QgsWkbTypes::hasZ( geom.wkbType() ) )
          {
            const thread_local QRegularExpression nullRx( u"(?=\\s[0-9+-.]+[,)])"_s );
            wkt.replace( QRegularExpression( nullRx ), u" NULL"_s );
          }
        }
        query.addBindValue( wkt );
      }
    }

    if ( !LoggedExecPrepared( query ) )
    {
      const QString msg = query.lastError().text();
      QgsDebugError( u"SQL:%1\n  Error:%2"_s.arg( query.lastQuery(), query.lastError().text() ) );
      if ( !mSkipFailures )
      {
        pushError( msg );
        return false;
      }
    }

    if ( !( flags & QgsFeatureSink::FastInsert ) && !mPrimaryKeyAttrs.isEmpty() )
    {
      if ( !query.next() )
      {
        const QString msg = query.lastError().text();
        QgsDebugError( u"SQL:%1\n  Error:%2"_s.arg( query.lastQuery(), query.lastError().text() ) );
        if ( !mSkipFailures )
        {
          pushError( msg );
          return false;
        }
      }

      if ( mPrimaryKeyType == QgsMssqlDatabase::PrimaryKeyType::Int )
      {
        it->setId( query.value( 0 ).toLongLong() );
      }
      else
      {
        QVariantList keyvals;
        for ( int i = 0; i < mPrimaryKeyAttrs.size(); ++i )
        {
          keyvals << query.value( i );
        }

        it->setId( mShared->lookupFid( keyvals ) );
      }
    }
  }

  if ( mTransaction )
    mTransaction->dirtyLastSavePoint();

  return true;
}

bool QgsMssqlProvider::addAttributes( const QList<QgsField> &attributes )
{
  if ( attributes.isEmpty() )
    return true;

  if ( mIsQuery )
    return false;

  QString statement = u"ALTER TABLE %1.%2 ADD "_s.arg( QgsMssqlUtils::quotedIdentifier( mSchemaName ), QgsMssqlUtils::quotedIdentifier( mTableName ) );

  QStringList attributeClauses;
  attributeClauses.reserve( attributes.size() );
  for ( QList<QgsField>::const_iterator it = attributes.begin(); it != attributes.end(); ++it )
  {
    const QString definition = QgsMssqlUtils::columnDefinitionForField( *it );
    if ( definition.isEmpty() )
      return false;

    attributeClauses.append( definition );
  }
  statement += attributeClauses.join( ", "_L1 );

  QSqlQuery query = createQuery();
  query.setForwardOnly( true );
  if ( !LoggedExec( query, statement ) )
  {
    QgsDebugError( u"SQL:%1\n  Error:%2"_s.arg( query.lastQuery(), query.lastError().text() ) );
    return false;
  }

  loadFields();

  if ( mTransaction )
    mTransaction->dirtyLastSavePoint();

  return true;
}

bool QgsMssqlProvider::renameAttributes( const QgsFieldNameMap &renamedAttributes )
{
  if ( mIsQuery )
    return false;

  if ( renamedAttributes.isEmpty() )
    return true;

  QSqlQuery query = createQuery();
  query.setForwardOnly( true );

  QgsFieldNameMap::const_iterator renameIt = renamedAttributes.constBegin();
  QString sql = u"BEGIN TRANSACTION; BEGIN TRY\n"_s;

  for ( ; renameIt != renamedAttributes.constEnd(); ++renameIt )
  {
    int fieldIndex = renameIt.key();
    if ( fieldIndex < 0 || fieldIndex >= mAttributeFields.count() )
    {
      pushError( tr( "Invalid attribute index: %1" ).arg( fieldIndex ) );
      return false;
    }
    if ( mAttributeFields.indexFromName( renameIt.value() ) >= 0 )
    {
      //field name already in use
      pushError( tr( "Error renaming field %1: name '%2' already exists" ).arg( fieldIndex ).arg( renameIt.value() ) );
      return false;
    }

    sql += u"EXECUTE sp_rename '%1.%2.%3', %4, 'COLUMN';\n"_s.arg(
      QgsMssqlUtils::quotedIdentifier( mSchemaName ),
      QgsMssqlUtils::quotedIdentifier( mTableName ),
      QgsMssqlUtils::quotedIdentifier( mAttributeFields.at( fieldIndex ).name() ),
      QgsMssqlUtils::quotedValue( renameIt.value() )
    );
  }

  sql += "COMMIT TRANSACTION;\nEND TRY\nBEGIN CATCH\nROLLBACK TRANSACTION;\nEND CATCH;"_L1;
  if ( !LoggedExec( query, sql ) )
  {
    QgsDebugError( u"SQL:%1\n  Error:%2"_s.arg( query.lastQuery(), query.lastError().text() ) );
    return false;
  }

  query.finish();

  loadFields();

  if ( mTransaction )
    mTransaction->dirtyLastSavePoint();

  return true;
}

bool QgsMssqlProvider::deleteAttributes( const QgsAttributeIds &attributes )
{
  if ( mIsQuery )
    return false;

  QString statement;

  for ( QgsAttributeIds::const_iterator it = attributes.begin(); it != attributes.end(); ++it )
  {
    if ( statement.isEmpty() )
    {
      statement = u"ALTER TABLE [%1].[%2] DROP COLUMN "_s.arg( mSchemaName, mTableName );
    }
    else
      statement += ',';

    statement += u"[%1]"_s.arg( mAttributeFields.at( *it ).name() );
  }

  QSqlQuery query = createQuery();
  query.setForwardOnly( true );

  if ( !LoggedExec( query, statement ) )
  {
    QgsDebugError( u"SQL:%1\n  Error:%2"_s.arg( query.lastQuery(), query.lastError().text() ) );
    return false;
  }

  query.finish();

  loadFields();

  if ( mTransaction )
    mTransaction->dirtyLastSavePoint();

  return true;
}


bool QgsMssqlProvider::changeAttributeValues( const QgsChangedAttributesMap &attr_map )
{
  if ( mIsQuery )
    return false;

  if ( attr_map.isEmpty() )
    return true;

  if ( mPrimaryKeyAttrs.isEmpty() )
    return false;

  for ( QgsChangedAttributesMap::const_iterator it = attr_map.begin(); it != attr_map.end(); ++it )
  {
    const QgsFeatureId fid = it.key();

    // skip added features
    if ( FID_IS_NEW( fid ) )
      continue;

    const QgsAttributeMap &attrs = it.value();
    if ( attrs.isEmpty() )
      continue;

    QString statement = u"UPDATE [%1].[%2] SET "_s.arg( mSchemaName, mTableName );

    bool first = true;
    bool pkChanged = false;
    QSqlQuery query = createQuery();
    query.setForwardOnly( true );

    for ( QgsAttributeMap::const_iterator it2 = attrs.begin(); it2 != attrs.end(); ++it2 )
    {
      const QgsField fld = mAttributeFields.at( it2.key() );

      if ( fld.typeName().compare( "timestamp"_L1, Qt::CaseInsensitive ) == 0 )
        continue; // You can't update timestamp columns they are server only.

      if ( fld.typeName().endsWith( " identity"_L1, Qt::CaseInsensitive ) )
        continue; // skip identity field

      if ( fld.name().isEmpty() )
        continue; // invalid

      if ( QgsVariantUtils::isUnsetAttributeValue( it2.value() ) )
        continue;

      if ( mComputedColumns.contains( fld.name() ) )
        continue; // skip computed columns because they are done server side.

      if ( !first )
        statement += ',';
      else
        first = false;

      pkChanged = pkChanged || mPrimaryKeyAttrs.contains( it2.key() );

      statement += u"[%1]=?"_s.arg( fld.name() );
    }

    if ( first )
      return true; // no fields have been changed

    // set attribute filter
    statement += u" WHERE "_s + whereClauseFid( fid );

    // use prepared statement to prevent from sql injection
    if ( !query.prepare( statement ) )
    {
      QgsDebugError( u"SQL:%1\n  Error:%2"_s.arg( query.lastQuery(), query.lastError().text() ) );
      return false;
    }

    for ( QgsAttributeMap::const_iterator it2 = attrs.begin(); it2 != attrs.end(); ++it2 )
    {
      const QgsField fld = mAttributeFields.at( it2.key() );

      if ( fld.typeName().compare( "timestamp"_L1, Qt::CaseInsensitive ) == 0 )
        continue; // You can't update timestamp columns they are server only.

      if ( fld.typeName().endsWith( " identity"_L1, Qt::CaseInsensitive ) )
        continue; // skip identity field

      if ( fld.name().isEmpty() )
        continue; // invalid

      if ( it2.value().userType() == qMetaTypeId< QgsUnsetAttributeValue >() )
        continue;

      if ( mComputedColumns.contains( fld.name() ) )
        continue; // skip computed columns because they are done server side.

      const QMetaType::Type type = fld.type();
      if ( QgsVariantUtils::isNull( *it2 ) )
      {
        // binding null values
        if ( type == QMetaType::Type::QDate || type == QMetaType::Type::QDateTime )
          query.addBindValue( QgsVariantUtils::createNullVariant( QMetaType::Type::QString ) );
        else
          query.addBindValue( QgsVariantUtils::createNullVariant( type ) );
      }
      else if ( type == QMetaType::Type::Int )
      {
        // binding an INTEGER value
        query.addBindValue( it2->toInt() );
      }
      else if ( type == QMetaType::Type::Double )
      {
        // binding a DOUBLE value
        query.addBindValue( it2->toDouble() );
      }
      else if ( type == QMetaType::Type::QString )
      {
        // binding a TEXT value
        query.addBindValue( it2->toString() );
      }
      else if ( type == QMetaType::Type::QDateTime )
      {
        // binding a DATETIME value
        query.addBindValue( it2->toDateTime().toString( Qt::ISODate ) );
      }
      else if ( type == QMetaType::Type::QDate )
      {
        // binding a DATE value
        query.addBindValue( it2->toDate().toString( Qt::ISODate ) );
      }
      else if ( type == QMetaType::Type::QTime )
      {
        // binding a TIME value
        query.addBindValue( it2->toTime().toString( Qt::ISODate ) );
      }
      else
      {
        query.addBindValue( *it2 );
      }
    }

    if ( !LoggedExecPrepared( query ) )
    {
      QgsDebugError( u"SQL:%1\n  Error:%2"_s.arg( query.lastQuery(), query.lastError().text() ) );
      return false;
    }

    if ( pkChanged && mPrimaryKeyType == QgsMssqlDatabase::PrimaryKeyType::FidMap )
    {
      const QVariant v = mShared->removeFid( fid );
      QVariantList k = v.toList();

      for ( int i = 0; i < mPrimaryKeyAttrs.size(); ++i )
      {
        const int idx = mPrimaryKeyAttrs[i];
        if ( !attrs.contains( idx ) )
          continue;

        k[i] = attrs[idx];
      }

      mShared->insertFid( fid, k );
    }
  }

  if ( mTransaction )
    mTransaction->dirtyLastSavePoint();

  return true;
}

bool QgsMssqlProvider::changeGeometryValues( const QgsGeometryMap &geometry_map )
{
  if ( mIsQuery )
    return false;

  if ( geometry_map.isEmpty() )
    return true;

  if ( mPrimaryKeyAttrs.isEmpty() )
    return false;

  for ( QgsGeometryMap::const_iterator it = geometry_map.constBegin(); it != geometry_map.constEnd(); ++it )
  {
    const QgsFeatureId fid = it.key();
    // skip added features
    if ( FID_IS_NEW( fid ) )
      continue;

    QString statement;
    statement = u"UPDATE [%1].[%2] SET "_s.arg( mSchemaName, mTableName );

    QSqlQuery query = createQuery();
    query.setForwardOnly( true );

    if ( mGeometryColType == "geometry"_L1 )
    {
      if ( mUseWkb )
        statement += u"[%1]=geometry::STGeomFromWKB(?,%2).MakeValid()"_s.arg( mGeometryColName ).arg( mSRId );
      else
        statement += u"[%1]=geometry::STGeomFromText(?,%2).MakeValid()"_s.arg( mGeometryColName ).arg( mSRId );
    }
    else
    {
      if ( mUseWkb )
        statement += u"[%1]=geography::STGeomFromWKB(?,%2)"_s.arg( mGeometryColName ).arg( mSRId );
      else
        statement += u"[%1]=geography::STGeomFromText(?,%2)"_s.arg( mGeometryColName ).arg( mSRId );
    }

    // set attribute filter
    statement += u" WHERE "_s + whereClauseFid( fid );

    if ( !query.prepare( statement ) )
    {
      pushError( query.lastError().text() );
      return false;
    }

    // add geometry param
    if ( mUseWkb )
    {
      const QByteArray bytea = it->asWkb();
      query.addBindValue( bytea, QSql::In | QSql::Binary );
    }
    else
    {
      QString wkt = it->asWkt();
      // Z and M on the end of a WKT string isn't valid for
      // SQL Server so we have to remove it first.
      const thread_local QRegularExpression zmRegExp( u"[mzMZ]+\\s*\\("_s );
      wkt.replace( zmRegExp, u"("_s );
      query.addBindValue( wkt );
    }

    if ( !LoggedExecPrepared( query ) )
    {
      pushError( query.lastError().text() );
      return false;
    }
  }

  if ( mTransaction )
    mTransaction->dirtyLastSavePoint();

  return true;
}

bool QgsMssqlProvider::deleteFeatures( const QgsFeatureIds &ids )
{
  if ( mIsQuery )
    return false;

  if ( mPrimaryKeyAttrs.isEmpty() )
    return false;

  if ( ids.empty() )
    return true; // for consistency providers return true to an empty list

  mRefreshFeatureCount = true;

  if ( mPrimaryKeyType == QgsMssqlDatabase::PrimaryKeyType::Int )
  {
    QString featureIds, delim;
    for ( QgsFeatureIds::const_iterator it = ids.begin(); it != ids.end(); ++it )
    {
      featureIds += delim + FID_TO_STRING( *it );
      delim = u","_s;
    }

    QSqlQuery query = createQuery();
    query.setForwardOnly( true );

    const QString statement = u"DELETE FROM [%1].[%2] WHERE [%3] IN (%4)"_s.arg( mSchemaName, mTableName, mAttributeFields.at( mPrimaryKeyAttrs[0] ).name(), featureIds );

    if ( LoggedExec( query, statement ) )
    {
      if ( query.numRowsAffected() == ids.size() )
      {
        if ( mTransaction )
          mTransaction->dirtyLastSavePoint();
        return true;
      }

      pushError( tr( "Only %1 of %2 features deleted" ).arg( query.numRowsAffected() ).arg( ids.size() ) );
    }
    else
    {
      pushError( query.lastError().text() );
    }
  }
  else if ( mPrimaryKeyType == QgsMssqlDatabase::PrimaryKeyType::FidMap )
  {
    int i = 0;

    QSqlQuery query = createQuery();
    for ( QgsFeatureIds::const_iterator it = ids.begin(); it != ids.end(); ++it )
    {
      const QString statement = u"DELETE FROM [%1].[%2] WHERE %3"_s.arg( mSchemaName, mTableName, whereClauseFid( *it ) );

      if ( LoggedExec( query, statement ) )
      {
        if ( query.numRowsAffected() == 1 )
        {
          mShared->removeFid( *it );
          i++;
        }
      }
      else
      {
        pushError( query.lastError().text() );
        break;
      }
    }

    if ( i == ids.size() )
    {
      if ( mTransaction )
        mTransaction->dirtyLastSavePoint();
      return true;
    }

    if ( i > 0 )
      pushError( tr( "Only %1 of %2 features deleted" ).arg( i ).arg( ids.size() ) );
  }

  return false;
}

void QgsMssqlProvider::updateExtents()
{
  mExtent.setNull();
}

Qgis::VectorProviderCapabilities QgsMssqlProvider::capabilities() const
{
  Qgis::VectorProviderCapabilities cap;
  const bool hasGeom = !mGeometryColName.isEmpty();
  if ( !mIsQuery )
  {
    cap |= Qgis::VectorProviderCapability::CreateAttributeIndex
           | Qgis::VectorProviderCapability::AddFeatures
           | Qgis::VectorProviderCapability::AddAttributes
           | Qgis::VectorProviderCapability::RenameAttributes
           | Qgis::VectorProviderCapability::TransactionSupport;
    if ( hasGeom )
    {
      cap |= Qgis::VectorProviderCapability::CreateSpatialIndex;
    }
  }

  if ( mPrimaryKeyAttrs.isEmpty() )
    return cap;

  cap |= Qgis::VectorProviderCapability::SelectAtId;

  if ( hasGeom && !mIsQuery )
    cap |= Qgis::VectorProviderCapability::ChangeGeometries;
  if ( !mIsQuery )
    cap |= Qgis::VectorProviderCapability::DeleteFeatures | Qgis::VectorProviderCapability::ChangeAttributeValues | Qgis::VectorProviderCapability::DeleteAttributes;

  return cap;
}

bool QgsMssqlProvider::createSpatialIndex()
{
  if ( mUseEstimatedMetadata )
    UpdateStatistics( false );

  QSqlQuery query = createQuery();
  query.setForwardOnly( true );
  QString statement;
  statement = u"CREATE SPATIAL INDEX [qgs_%1_sidx] ON [%2].[%3] ( [%4] )"_s.arg( mGeometryColName, mSchemaName, mTableName, mGeometryColName );

  if ( mGeometryColType == "geometry"_L1 )
  {
    if ( mExtent.isNull() )
      return false;

    statement += u" USING GEOMETRY_GRID WITH (BOUNDING_BOX =(%1, %2, %3, %4))"_s
                   .arg( QString::number( mExtent.xMinimum() ), QString::number( mExtent.yMinimum() ), QString::number( mExtent.xMaximum() ), QString::number( mExtent.yMaximum() ) );
  }
  else
  {
    statement += " USING GEOGRAPHY_GRID"_L1;
  }

  if ( !LoggedExec( query, statement ) )
  {
    pushError( query.lastError().text() );
    return false;
  }

  return true;
}

bool QgsMssqlProvider::createAttributeIndex( int field )
{
  QSqlQuery query = createQuery();
  query.setForwardOnly( true );
  QString statement;

  if ( field < 0 || field >= mAttributeFields.size() )
  {
    pushError( u"createAttributeIndex invalid index"_s );
    return false;
  }

  statement = u"CREATE NONCLUSTERED INDEX [qgs_%1_idx] ON [%2].[%3] ( [%4] )"_s.arg( mGeometryColName, mSchemaName, mTableName, mAttributeFields.at( field ).name() );

  if ( !LoggedExec( query, statement ) )
  {
    pushError( query.lastError().text() );
    return false;
  }

  return true;
}

QgsCoordinateReferenceSystem QgsMssqlProvider::crs() const
{
  if ( !mCrs.isValid() && mSRId >= 0 )
  {
    // try to load crs from the database tables as a fallback
    QSqlQuery query = createQuery();
    query.setForwardOnly( true );
    const QString statement { u"SELECT srtext FROM spatial_ref_sys WHERE srid=%1"_s.arg( mSRId ) };

    bool execOk = LoggedExec( query, statement );
    if ( execOk && query.isActive() )
    {
      if ( query.next() )
      {
        mCrs = QgsCoordinateReferenceSystem::fromWkt( query.value( 0 ).toString() );
        if ( mCrs.isValid() )
          return mCrs;
      }

      query.finish();
    }
    query.clear();
    query.setForwardOnly( true );

    // Look in the system reference table for the data if we can't find it yet
    execOk = LoggedExec( query, u"SELECT well_known_text FROM sys.spatial_reference_systems WHERE spatial_reference_id=%1"_s.arg( mSRId ) );
    if ( execOk && query.isActive() && query.next() )
    {
      mCrs = QgsCoordinateReferenceSystem::fromWkt( query.value( 0 ).toString() );
      if ( mCrs.isValid() )
        return mCrs;
    }
    else // try to load as EPSG
    {
      mCrs = QgsCoordinateReferenceSystem::fromEpsgId( mSRId );
    }
  }
  return mCrs;
}


void QgsMssqlProvider::setTransaction( QgsTransaction *transaction )
{
  // static_cast since layers cannot be added to a transaction of a non-matching provider
  mTransaction = static_cast<QgsMssqlTransaction *>( transaction );
}

QgsTransaction *QgsMssqlProvider::transaction() const
{
  return mTransaction;
}

std::shared_ptr<QgsMssqlDatabase> QgsMssqlProvider::connection() const
{
  return mTransaction ? mTransaction->conn() : QgsMssqlDatabase::connectDb( uri().connectionInfo(), false );
}

void QgsMssqlProvider::handlePostCloneOperations( QgsVectorDataProvider *source )
{
  mShared = qobject_cast<QgsMssqlProvider *>( source )->mShared;
}

QString QgsMssqlProvider::subsetString() const
{
  return mSqlWhereClause;
}

QString QgsMssqlProvider::name() const
{
  return MSSQL_PROVIDER_KEY;
}

bool QgsMssqlProvider::setSubsetString( const QString &theSQL, bool )
{
  if ( theSQL.trimmed() == mSqlWhereClause )
    return true;

  const QString prevWhere = mSqlWhereClause;

  mSqlWhereClause = theSQL.trimmed();
  mRefreshFeatureCount = true;

  QString sql;
  if ( mIsQuery )
  {
    sql = u"SELECT TOP 1 1 FROM %1 q %2"_s.arg( mQuery, !mSqlWhereClause.isEmpty() ? u" WHERE (%1)"_s.arg( mSqlWhereClause ) : QString() );
  }
  else
  {
    sql = u"SELECT TOP 1 1 FROM %1.%2 %3"_s
            .arg( QgsMssqlUtils::quotedIdentifier( mSchemaName ), QgsMssqlUtils::quotedIdentifier( mTableName ), !mSqlWhereClause.isEmpty() ? u" WHERE (%1)"_s.arg( mSqlWhereClause ) : QString() );
  }

  QSqlQuery query = createQuery();
  query.setForwardOnly( true );
  if ( !LoggedExec( query, sql ) )
  {
    pushError( query.lastError().text() );
    mSqlWhereClause = prevWhere;
    return false;
  }

  QgsDataSourceUri anUri = QgsDataSourceUri( dataSourceUri() );
  anUri.setSql( mSqlWhereClause );

  setDataSourceUri( anUri.uri() );

  mExtent.setNull();

  emit dataChanged();

  return true;
}

bool QgsMssqlProvider::supportsSubsetString() const
{
  return true;
}

QString QgsMssqlProvider::subsetStringDialect() const
{
  return tr( "SQL Server WHERE clause" );
}

QString QgsMssqlProvider::subsetStringHelpUrl() const
{
  return u"https://learn.microsoft.com/en-us/sql/t-sql/queries/where-transact-sql?view=sql-server-ver16"_s;
}

QString QgsMssqlProvider::description() const
{
  return MSSQL_PROVIDER_DESCRIPTION;
}

QgsAttributeList QgsMssqlProvider::pkAttributeIndexes() const
{
  return mPrimaryKeyAttrs;
}

QString QgsMssqlProvider::geometryColumnName() const
{
  QGIS_PROTECT_QOBJECT_THREAD_ACCESS

  return mGeometryColName;
}

QStringList QgsMssqlProvider::subLayers() const
{
  return mTables;
}

Qgis::VectorLayerTypeFlags QgsMssqlProvider::vectorLayerTypeFlags() const
{
  Qgis::VectorLayerTypeFlags flags;
  if ( mValid && mIsQuery )
  {
    flags.setFlag( Qgis::VectorLayerTypeFlag::SqlQuery );
  }
  return flags;
}

void QgsMssqlProvider::mssqlWkbTypeAndDimension( Qgis::WkbType wkbType, QString &geometryType, int &dim )
{
  const Qgis::WkbType flatType = QgsWkbTypes::flatType( wkbType );

  if ( flatType == Qgis::WkbType::Point )
    geometryType = u"POINT"_s;
  else if ( flatType == Qgis::WkbType::LineString )
    geometryType = u"LINESTRING"_s;
  else if ( flatType == Qgis::WkbType::Polygon )
    geometryType = u"POLYGON"_s;
  else if ( flatType == Qgis::WkbType::MultiPoint )
    geometryType = u"MULTIPOINT"_s;
  else if ( flatType == Qgis::WkbType::MultiLineString )
    geometryType = u"MULTILINESTRING"_s;
  else if ( flatType == Qgis::WkbType::MultiPolygon )
    geometryType = u"MULTIPOLYGON"_s;
  else if ( flatType == Qgis::WkbType::GeometryCollection )
    geometryType = u"GEOMETRYCOLLECTION"_s;
  else if ( flatType == Qgis::WkbType::CircularString )
    geometryType = u"CIRCULARSTRING"_s;
  else if ( flatType == Qgis::WkbType::CompoundCurve )
    geometryType = u"COMPOUNDCURVE"_s;
  else if ( flatType == Qgis::WkbType::CurvePolygon )
    geometryType = u"CURVEPOLYGON"_s;
  else if ( flatType == Qgis::WkbType::Unknown )
    geometryType = u"GEOMETRY"_s;
  else
  {
    dim = 0;
    return;
  }

  if ( QgsWkbTypes::hasZ( wkbType ) && QgsWkbTypes::hasM( wkbType ) )
  {
    dim = 4;
  }
  else if ( QgsWkbTypes::hasZ( wkbType ) )
  {
    dim = 3;
  }
  else if ( QgsWkbTypes::hasM( wkbType ) )
  {
    geometryType += 'M'_L1;
    dim = 3;
  }
  else if ( wkbType >= Qgis::WkbType::Point25D && wkbType <= Qgis::WkbType::MultiPolygon25D )
  {
    dim = 3;
  }
}

Qgis::WkbType QgsMssqlProvider::getWkbType( const QString &geometryType )
{
  return QgsWkbTypes::parseType( geometryType );
}


Qgis::VectorExportResult QgsMssqlProvider::createEmptyLayer(
  const QString &uri,
  const QgsFields &fields,
  Qgis::WkbType wkbType,
  const QgsCoordinateReferenceSystem &srs,
  bool overwrite,
  QMap<int, int> *oldToNewAttrIdxMap,
  QString &createdLayerUri,
  QString *errorMessage,
  const QMap<QString, QVariant> *options
)
{
  // populate members from the uri structure
  QgsDataSourceUri dsUri( uri );

  // connect to database
  std::shared_ptr<QgsMssqlDatabase> db = QgsMssqlDatabase::connectDb( dsUri );

  if ( !db->isValid() )
  {
    if ( errorMessage )
      *errorMessage = db->errorText();
    return Qgis::VectorExportResult::ErrorConnectionFailed;
  }

  createdLayerUri = uri;

  const QString dbName = dsUri.database();

  QString schemaName = dsUri.schema();
  const QString tableName = dsUri.table();

  QString geometryColumn = dsUri.geometryColumn();

  QString primaryKey = dsUri.keyColumn();

  if ( schemaName.isEmpty() )
    schemaName = u"dbo"_s;

  if ( wkbType != Qgis::WkbType::NoGeometry && geometryColumn.isEmpty() )
    geometryColumn = u"geom"_s;

  // if no pk name was passed, define the new pk field name
  if ( primaryKey.isEmpty() )
  {
    int index = 0;
    const QString pk = primaryKey = u"qgs_fid"_s;
    for ( int i = 0, n = fields.size(); i < n; ++i )
    {
      if ( fields.at( i ).name() == primaryKey )
      {
        // it already exists, try again with a new name
        primaryKey = u"%1_%2"_s.arg( pk ).arg( index++ );
        i = 0;
      }
    }
  }

  QString sql;
  QSqlQuery q = QSqlQuery( db->db() );
  q.setForwardOnly( true );

  // initialize metadata tables (same as OGR SQL)
  sql = QString(
    "IF OBJECT_ID(N'[geometry_columns]', N'U') IS NULL "
    "CREATE TABLE geometry_columns (f_table_catalog varchar(128) not null, "
    "f_table_schema varchar(128) not null, f_table_name varchar(256) not null, "
    "f_geometry_column varchar(256) not null, coord_dimension integer not null, "
    "srid integer not null, geometry_type varchar(30) not null, "
    "CONSTRAINT geometry_columns_pk PRIMARY KEY (f_table_catalog, "
    "f_table_schema, f_table_name, f_geometry_column));\n"
    "IF OBJECT_ID(N'[spatial_ref_sys]', N'U') IS NULL "
    "CREATE TABLE spatial_ref_sys (srid integer not null "
    "PRIMARY KEY, auth_name varchar(256), auth_srid integer, srtext varchar(2048), proj4text varchar(2048))"
  );

  auto logWrapper = std::make_unique<QgsDatabaseQueryLogWrapper>( sql, uri, u"mssql"_s, u"QgsMssqlProvider"_s, QGS_QUERY_LOG_ORIGIN );

  if ( !q.exec( sql ) )
  {
    logWrapper->setError( q.lastError().text() );
    if ( errorMessage )
      *errorMessage = q.lastError().text();
    return Qgis::VectorExportResult::ErrorCreatingLayer;
  }

  // set up spatial reference id
  long srid = 0;
  if ( srs.isValid() )
  {
    srid = srs.postgisSrid();
    QString auth_srid = u"null"_s;
    QString auth_name = u"null"_s;
    QStringList sl = srs.authid().split( ':' );
    if ( sl.length() == 2 )
    {
      auth_name = sl[0];
      auth_srid = sl[1];
    }
    sql = u"IF NOT EXISTS (SELECT * FROM spatial_ref_sys WHERE srid=%1) INSERT INTO spatial_ref_sys (srid, auth_name, auth_srid, srtext, proj4text) VALUES (%1, %2, %3, %4, %5)"_s.arg( srid )
            .arg( QgsMssqlUtils::quotedValue( auth_name ), auth_srid, QgsMssqlUtils::quotedValue( srs.toWkt() ), QgsMssqlUtils::quotedValue( srs.toProj() ) );

    logWrapper = std::make_unique<QgsDatabaseQueryLogWrapper>( sql, uri, u"mssql"_s, u"QgsMssqlProvider"_s, QGS_QUERY_LOG_ORIGIN );

    if ( !q.exec( sql ) )
    {
      logWrapper->setError( q.lastError().text() );
      if ( errorMessage )
        *errorMessage = q.lastError().text();
      return Qgis::VectorExportResult::ErrorCreatingLayer;
    }
  }

  // get wkb type and dimension
  QString geometryType;
  int dim = 2;
  mssqlWkbTypeAndDimension( wkbType, geometryType, dim );

  if ( overwrite )
  {
    // remove the old table with the same name
    sql = u"IF EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[%1].[%2]') AND type in (N'U')) BEGIN DROP TABLE [%1].[%2] DELETE FROM geometry_columns where f_table_schema='%1' and f_table_name='%2' END;"_s
            .arg( schemaName, tableName );

    logWrapper = std::make_unique<QgsDatabaseQueryLogWrapper>( sql, uri, u"mssql"_s, u"QgsMssqlProvider"_s, QGS_QUERY_LOG_ORIGIN );

    if ( !q.exec( sql ) )
    {
      logWrapper->setError( q.lastError().text() );
      if ( errorMessage )
        *errorMessage = q.lastError().text();
      return Qgis::VectorExportResult::ErrorCreatingLayer;
    }
  }
  else
  {
    // test for existing
    sql = u"SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[%1].[%2]') AND type in (N'U')"_s.arg( schemaName, tableName );

    logWrapper = std::make_unique<QgsDatabaseQueryLogWrapper>( sql, uri, u"mssql"_s, u"QgsMssqlProvider"_s, QGS_QUERY_LOG_ORIGIN );

    if ( !q.exec( sql ) )
    {
      logWrapper->setError( q.lastError().text() );
      if ( errorMessage )
        *errorMessage = q.lastError().text();
      return Qgis::VectorExportResult::ErrorCreatingLayer;
    }

    // if we got a hit, abort!!
    if ( q.next() )
    {
      if ( errorMessage )
        *errorMessage = tr( "Table [%1].[%2] already exists" ).arg( schemaName, tableName );
      return Qgis::VectorExportResult::ErrorCreatingLayer;
    }
  }

  QStringList attributeClauses;
  attributeClauses.reserve( fields.size() + 1 );
  if ( oldToNewAttrIdxMap )
    oldToNewAttrIdxMap->clear();

  const QString pkColumnDefinition = u"[%1] [int] IDENTITY(1,1) NOT NULL"_s.arg( primaryKey );
  attributeClauses << pkColumnDefinition;

  const bool skipConvertFields = options && options->value( u"skipConvertFields"_s, false ).toBool();
  if ( fields.size() > 0 )
  {
    for ( int originalFieldIndex = 0; originalFieldIndex < fields.size(); ++originalFieldIndex )
    {
      const QgsField field = fields.at( originalFieldIndex );
      if ( field.name() == geometryColumn )
      {
        // Found a field with the same name of the geometry column. Skip it!

        // TODO -- this should probably be reported to the user, or cause the table creation to fail??
        QgsDebugError( u"Field %1 skipped as it collides with geometry column name"_s.arg( field.name() ) );
        continue;
      }
      else if ( field.name() == primaryKey )
      {
        if ( oldToNewAttrIdxMap )
        {
          oldToNewAttrIdxMap->insert( originalFieldIndex, 0 );
        }
        continue;
      }

      const QString columnDefinition = QgsMssqlUtils::columnDefinitionForField( field, !skipConvertFields );
      if ( columnDefinition.isEmpty() )
      {
        if ( errorMessage )
          *errorMessage = QObject::tr( "Unsupported type for field %1" ).arg( field.name() );

        return Qgis::VectorExportResult::ErrorAttributeTypeUnsupported;
      }

      const int newAttributeIndex = static_cast< int >( attributeClauses.length() );
      attributeClauses.append( columnDefinition );
      if ( oldToNewAttrIdxMap )
      {
        oldToNewAttrIdxMap->insert( originalFieldIndex, newAttributeIndex );
      }
    }
  }

  const QString columnDefinitions = attributeClauses.join( ", "_L1 );

  if ( !geometryColumn.isEmpty() )
  {
    sql = QStringLiteral(
            "IF EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[%1].[%2]') AND type in (N'U')) DROP TABLE [%1].[%2]\n"
            "CREATE TABLE [%1].[%2](%9, [%4] [geometry] NULL CONSTRAINT [PK_%2] PRIMARY KEY CLUSTERED ( [%3] ASC ))\n"
            "DELETE FROM geometry_columns WHERE f_table_schema = '%1' AND f_table_name = '%2'\n"
            "INSERT INTO [geometry_columns] ([f_table_catalog], [f_table_schema],[f_table_name], "
            "[f_geometry_column],[coord_dimension],[srid],[geometry_type]) VALUES ('%5', '%1', '%2', '%4', %6, %7, '%8')"
    )
            .arg( schemaName, tableName, primaryKey, geometryColumn, dbName, QString::number( dim ), QString::number( srid ), geometryType, columnDefinitions );
  }
  else
  {
    //geometryless table
    sql = QStringLiteral(
            "IF EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[%1].[%2]') AND type in (N'U')) DROP TABLE [%1].[%2]\n"
            "CREATE TABLE [%1].[%2](%4 CONSTRAINT [PK_%2] PRIMARY KEY CLUSTERED ( [%3] ASC ))\n"
            "DELETE FROM geometry_columns WHERE f_table_schema = '%1' AND f_table_name = '%2'\n"
    )
            .arg( schemaName, tableName, primaryKey, columnDefinitions );
  }

  logWrapper = std::make_unique<QgsDatabaseQueryLogWrapper>( sql, uri, u"mssql"_s, u"QgsMssqlProvider"_s, QGS_QUERY_LOG_ORIGIN );

  if ( !q.exec( sql ) )
  {
    logWrapper->setError( q.lastError().text() );
    if ( errorMessage )
      *errorMessage = q.lastError().text();
    return Qgis::VectorExportResult::ErrorCreatingLayer;
  }

  // clear any resources hold by the query
  q.clear();
  q.setForwardOnly( true );

  // use the provider to edit the table
  dsUri.setDataSource( schemaName, tableName, geometryColumn, QString(), primaryKey );

  const QgsDataProvider::ProviderOptions providerOptions;
  const Qgis::DataProviderReadFlags flags;
  auto provider = std::make_unique< QgsMssqlProvider >( dsUri.uri(), providerOptions, flags );
  if ( !provider->isValid() )
  {
    if ( errorMessage )
      *errorMessage = QObject::tr( "Loading of the MSSQL provider failed" );

    return Qgis::VectorExportResult::ErrorInvalidLayer;
  }

  return Qgis::VectorExportResult::Success;
}


/**
 * Class factory to return a pointer to a newly created
 * QgsMssqlProvider object
 */
QgsMssqlProvider *QgsMssqlProviderMetadata::createProvider( const QString &uri, const QgsDataProvider::ProviderOptions &options, Qgis::DataProviderReadFlags flags )
{
  return new QgsMssqlProvider( uri, options, flags );
}

QList<QgsDataItemProvider *> QgsMssqlProviderMetadata::dataItemProviders() const
{
  QList<QgsDataItemProvider *> providers;
  providers << new QgsMssqlDataItemProvider;
  return providers;
}

QgsTransaction *QgsMssqlProviderMetadata::createTransaction( const QString &connString )
{
  return new QgsMssqlTransaction( connString );
}

QMap<QString, QgsAbstractProviderConnection *> QgsMssqlProviderMetadata::connections( bool cached )
{
  return connectionsProtected<QgsMssqlProviderConnection, QgsMssqlConnection>( cached );
}

QgsAbstractProviderConnection *QgsMssqlProviderMetadata::createConnection( const QString &name )
{
  return new QgsMssqlProviderConnection( name );
}

QgsAbstractProviderConnection *QgsMssqlProviderMetadata::createConnection( const QString &uri, const QVariantMap &configuration )
{
  return new QgsMssqlProviderConnection( uri, configuration );
}

void QgsMssqlProviderMetadata::deleteConnection( const QString &name )
{
  deleteConnectionProtected<QgsMssqlProviderConnection>( name );
}

void QgsMssqlProviderMetadata::saveConnection( const QgsAbstractProviderConnection *conn, const QString &name )
{
  saveConnectionProtected( conn, name );
}

Qgis::VectorExportResult QgsMssqlProviderMetadata::createEmptyLayer(
  const QString &uri,
  const QgsFields &fields,
  Qgis::WkbType wkbType,
  const QgsCoordinateReferenceSystem &srs,
  bool overwrite,
  QMap<int, int> &oldToNewAttrIdxMap,
  QString &errorMessage,
  const QMap<QString, QVariant> *options,
  QString &createdLayerUri
)
{
  return QgsMssqlProvider::createEmptyLayer( uri, fields, wkbType, srs, overwrite, &oldToNewAttrIdxMap, createdLayerUri, &errorMessage, options );
}


QString buildfTableCatalogClause( const QgsDataSourceUri &dsUri )
{
  return u"f_table_catalog%1"_s.arg( dsUri.database().isEmpty() ? u" IS NULL"_s : u"=%1"_s.arg( QgsMssqlUtils::quotedValue( dsUri.database() ) ) );
}


bool QgsMssqlProviderMetadata::styleExists( const QString &uri, const QString &styleId, QString &errorCause )
{
  errorCause.clear();
  const QgsDataSourceUri dsUri( uri );
  // connect to database
  std::shared_ptr<QgsMssqlDatabase> db = QgsMssqlDatabase::connectDb( dsUri );

  if ( !db->isValid() )
  {
    errorCause = QObject::tr( "Error connecting to database: %1" ).arg( db->errorText() );
    return false;
  }

  QSqlQuery query = QSqlQuery( db->db() );
  query.setForwardOnly( true );
  const QString sql { u"SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_NAME = N'layer_styles'"_s };

  if ( !LoggedExecMetadata( query, sql, uri ) )
  {
    errorCause = QObject::tr( "Could not check if layer_styles table exists: %1" ).arg( query.lastError().text() );
    return false;
  }
  if ( query.isActive() && query.next() && query.value( 0 ).toInt() == 0 )
  {
    // no layer_styles table
    query.finish();
    return false;
  }

  query.clear();
  query.setForwardOnly( true );
  const QString checkQuery = QString(
                               "SELECT styleName"
                               " FROM layer_styles"
                               " WHERE %1"
                               " AND f_table_schema=%2"
                               " AND f_table_name=%3"
                               " AND f_geometry_column=%4"
                               " AND styleName=%5"
  )
                               .arg( buildfTableCatalogClause( dsUri ) )
                               .arg( QgsMssqlUtils::quotedValue( dsUri.schema() ) )
                               .arg( QgsMssqlUtils::quotedValue( dsUri.table() ) )
                               .arg( QgsMssqlUtils::quotedValue( dsUri.geometryColumn() ) )
                               .arg( QgsMssqlUtils::quotedValue( styleId.isEmpty() ? dsUri.table() : styleId ) );

  if ( !LoggedExecMetadata( query, checkQuery, uri ) )
  {
    errorCause = QObject::tr( "Checking for style failed: %1" ).arg( query.lastError().text() );
    return false;
  }

  if ( query.isActive() && query.next() && query.value( 0 ).toString() == styleId )
  {
    return true;
  }
  else
  {
    return false;
  }
}

bool QgsMssqlProviderMetadata::saveStyle(
  const QString &uri, const QString &qmlStyle, const QString &sldStyle, const QString &styleName, const QString &styleDescription, const QString &uiFileContent, bool useAsDefault, QString &errCause
)
{
  const QgsDataSourceUri dsUri( uri );
  // connect to database
  std::shared_ptr<QgsMssqlDatabase> db = QgsMssqlDatabase::connectDb( dsUri );

  if ( !db->isValid() )
  {
    QgsDebugError( u"Error connecting to database"_s );
    QgsDebugError( db->errorText() );
    return false;
  }

  QSqlQuery query = QSqlQuery( db->db() );
  query.setForwardOnly( true );

  QString sql { u"SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_NAME= N'layer_styles'"_s };

  if ( !LoggedExecMetadata( query, sql, uri ) )
  {
    QgsDebugError( query.lastError().text() );
    return false;
  }
  if ( query.isActive() && query.next() && query.value( 0 ).toInt() == 0 )
  {
    QgsDebugMsgLevel( u"Need to create styles table"_s, 2 );

    sql = QStringLiteral(
      "CREATE TABLE [dbo].[layer_styles]("
      "[id] int IDENTITY(1,1) PRIMARY KEY,"
      "[f_table_catalog] [varchar](1024) NULL,"
      "[f_table_schema] [varchar](1024) NULL,"
      "[f_table_name] [varchar](1024) NULL,"
      "[f_geometry_column] [varchar](1024) NULL,"
      "[styleName] [varchar](1024) NULL,"
      "[styleQML] [text] NULL,"
      "[styleSLD] [text] NULL,"
      "[useAsDefault] [int] NULL,"
      "[description] [text] NULL,"
      "[owner] [varchar](1024) NULL,"
      "[ui] [text] NULL,"
      "[update_time] [datetime] NULL"
      ") ON [PRIMARY] TEXTIMAGE_ON [PRIMARY]"
    );

    const bool execOk = LoggedExecMetadata( query, sql, uri );
    if ( !execOk )
    {
      const QString error {
        QObject::tr( "Unable to save layer style. It's not possible to create the destination table on the database. Maybe this is due to table permissions. Please contact your database admin" )
      };
      errCause = error;
      return false;
    }
    query.finish();
    query.clear();
    query.setForwardOnly( true );
  }

  QString uiFileColumn;
  QString uiFileValue;
  if ( !uiFileContent.isEmpty() )
  {
    uiFileColumn = u",ui"_s;
    uiFileValue = u",XMLPARSE(DOCUMENT %1)"_s.arg( uiFileContent );
  }
  QgsDebugMsgLevel( u"Ready to insert new style"_s, 2 );
  // Note: in the construction of the INSERT and UPDATE strings the qmlStyle and sldStyle values
  // can contain user entered strings, which may themselves include %## values that would be
  // replaced by the QString.arg function.  To ensure that the final SQL string is not corrupt these
  // two values are both replaced in the final .arg call of the string construction.

  sql = QStringLiteral(
          "INSERT INTO layer_styles"
          "(f_table_catalog,f_table_schema,f_table_name,f_geometry_column,styleName,styleQML,styleSLD,useAsDefault,description,owner%11"
          ") VALUES ("
          "%1,%2,%3,%4,%5,%6,%7,%8,%9,%10%12"
          ")"
  )
          .arg( QgsMssqlUtils::quotedValue( dsUri.database() ) )
          .arg( QgsMssqlUtils::quotedValue( dsUri.schema() ) )
          .arg( QgsMssqlUtils::quotedValue( dsUri.table() ) )
          .arg( QgsMssqlUtils::quotedValue( dsUri.geometryColumn() ) )
          .arg( QgsMssqlUtils::quotedValue( styleName.isEmpty() ? dsUri.table() : styleName ) )
          .arg( QgsMssqlUtils::quotedValue( qmlStyle ) )
          .arg( QgsMssqlUtils::quotedValue( sldStyle ) )
          .arg( useAsDefault ? u"1"_s : u"0"_s )
          .arg( QgsMssqlUtils::quotedValue( styleDescription.isEmpty() ? QDateTime::currentDateTime().toString() : styleDescription ) )
          .arg( QgsMssqlUtils::quotedValue( dsUri.username() ) )
          .arg( uiFileColumn )
          .arg( uiFileValue );

  const QString checkQuery = QStringLiteral(
                               "SELECT styleName"
                               " FROM layer_styles"
                               " WHERE %1"
                               " AND f_table_schema=%2"
                               " AND f_table_name=%3"
                               " AND f_geometry_column=%4"
                               " AND styleName=%5"
  )
                               .arg( buildfTableCatalogClause( dsUri ) )
                               .arg( QgsMssqlUtils::quotedValue( dsUri.schema() ) )
                               .arg( QgsMssqlUtils::quotedValue( dsUri.table() ) )
                               .arg( QgsMssqlUtils::quotedValue( dsUri.geometryColumn() ) )
                               .arg( QgsMssqlUtils::quotedValue( styleName.isEmpty() ? dsUri.table() : styleName ) );

  if ( !LoggedExecMetadata( query, checkQuery, uri ) )
  {
    QgsDebugError( query.lastError().text() );
    QgsDebugError( u"Check Query failed"_s );
    return false;
  }
  if ( query.isActive() && query.next() && query.value( 0 ).toString() == styleName )
  {
    QgsDebugMsgLevel( u"Updating styles"_s, 2 );
    sql = QString(
            "UPDATE layer_styles "
            " SET useAsDefault=%1"
            ",styleQML=%2"
            ",styleSLD=%3"
            ",description=%4"
            ",owner=%5"
            " WHERE %6"
            " AND f_table_schema=%7"
            " AND f_table_name=%8"
            " AND f_geometry_column=%9"
            " AND styleName=%10"
    )
            .arg( useAsDefault ? u"1"_s : u"0"_s )
            .arg( QgsMssqlUtils::quotedValue( qmlStyle ) )
            .arg( QgsMssqlUtils::quotedValue( sldStyle ) )
            .arg( QgsMssqlUtils::quotedValue( styleDescription.isEmpty() ? QDateTime::currentDateTime().toString() : styleDescription ) )
            .arg( QgsMssqlUtils::quotedValue( dsUri.username() ) )
            .arg( buildfTableCatalogClause( dsUri ) )
            .arg( QgsMssqlUtils::quotedValue( dsUri.schema() ) )
            .arg( QgsMssqlUtils::quotedValue( dsUri.table() ) )
            .arg( QgsMssqlUtils::quotedValue( dsUri.geometryColumn() ) )
            .arg( QgsMssqlUtils::quotedValue( styleName.isEmpty() ? dsUri.table() : styleName ) );
  }
  if ( useAsDefault )
  {
    const QString removeDefaultSql = QString(
                                       "UPDATE layer_styles "
                                       " SET useAsDefault=0"
                                       " WHERE %1"
                                       " AND f_table_schema=%2"
                                       " AND f_table_name=%3"
                                       " AND f_geometry_column=%4"
    )
                                       .arg( buildfTableCatalogClause( dsUri ) )
                                       .arg( QgsMssqlUtils::quotedValue( dsUri.schema() ) )
                                       .arg( QgsMssqlUtils::quotedValue( dsUri.table() ) )
                                       .arg( QgsMssqlUtils::quotedValue( dsUri.geometryColumn() ) );
    sql = u"%1; %2;"_s.arg( removeDefaultSql, sql );
  }

  QgsDebugMsgLevel( u"Inserting styles"_s, 2 );
  QgsDebugMsgLevel( sql, 2 );

  const bool execOk = LoggedExecMetadata( query, sql, uri );

  if ( !execOk )
  {
    errCause = QObject::tr(
      "Unable to save layer style. It's not possible to insert a new record into the style table. Maybe this is due to table permissions. Please contact your database administrator."
    );
  }
  return execOk;
}

QString QgsMssqlProviderMetadata::loadStyle( const QString &uri, QString &errCause )
{
  QString styleName;
  return loadStoredStyle( uri, styleName, errCause );
}

QString QgsMssqlProviderMetadata::loadStoredStyle( const QString &uri, QString &styleName, QString &errCause )
{
  errCause.clear();
  const QgsDataSourceUri dsUri( uri );
  // connect to database
  std::shared_ptr<QgsMssqlDatabase> db = QgsMssqlDatabase::connectDb( dsUri );

  if ( !db->isValid() )
  {
    QgsDebugError( u"Error connecting to database"_s );
    QgsDebugError( db->errorText() );
    errCause = tr( "Cannot connect to database: %1" ).arg( db->errorText() );
    return QString();
  }

  QSqlQuery query = QSqlQuery( db->db() );

  query.setForwardOnly( true );

  const QString sql { u"SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_NAME= N'layer_styles'"_s };

  if ( !LoggedExecMetadata( query, sql, uri ) )
  {
    errCause = tr( "Could not check if layer_styles table exists: %1" ).arg( query.lastError().text() );
    return QString();
  }
  if ( query.isActive() && query.next() && query.value( 0 ).toInt() == 0 )
  {
    // no layer_styles table
    errCause = tr( "Style does not exist" );
    query.finish();
    return QString();
  }

  query.clear();
  query.setForwardOnly( true );

  const QString selectQmlQuery = QString(
                                   "SELECT top 1 styleName, styleQML"
                                   " FROM layer_styles"
                                   " WHERE %1"
                                   " AND f_table_schema=%2"
                                   " AND f_table_name=%3"
                                   " AND f_geometry_column=%4"
                                   " ORDER BY useAsDefault desc"
  )
                                   .arg( buildfTableCatalogClause( dsUri ) )
                                   .arg( QgsMssqlUtils::quotedValue( dsUri.schema() ) )
                                   .arg( QgsMssqlUtils::quotedValue( dsUri.table() ) )
                                   .arg( QgsMssqlUtils::quotedValue( dsUri.geometryColumn() ) );

  if ( !LoggedExecMetadata( query, selectQmlQuery, uri ) )
  {
    QgsDebugMsgLevel( u"Load of style failed"_s, 2 );
    const QString msg = query.lastError().text();
    errCause = msg;
    QgsDebugError( msg );
    return QString();
  }
  if ( query.isActive() && query.next() )
  {
    styleName = query.value( 0 ).toString();
    const QString style = query.value( 1 ).toString();
    return style;
  }
  return QString();
}

int QgsMssqlProviderMetadata::listStyles( const QString &uri, QStringList &ids, QStringList &names, QStringList &descriptions, QString &errCause )
{
  const QgsDataSourceUri dsUri( uri );
  // connect to database
  std::shared_ptr<QgsMssqlDatabase> db = QgsMssqlDatabase::connectDb( dsUri );

  if ( !db->isValid() )
  {
    QgsDebugError( u"Error connecting to database"_s );
    QgsDebugError( db->errorText() );
    return -1;
  }

  QSqlQuery query = QSqlQuery( db->db() );
  query.setForwardOnly( true );

  QString sql { u"SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_NAME= N'layer_styles'"_s };

  // check if layer_styles table already exist
  if ( !LoggedExecMetadata( query, sql, uri ) )
  {
    const QString msg = query.lastError().text();
    errCause = msg;
    QgsDebugError( msg );
    return -1;
  }
  if ( query.isActive() && query.next() && query.value( 0 ).toInt() == 0 )
  {
    QgsDebugMsgLevel( u"No styles available on DB"_s, 2 );
    return -1;
  }

  const QString fTableCatalogClause = buildfTableCatalogClause( dsUri );

  const QString geometryColumnClause = dsUri.geometryColumn().isEmpty() ? u"(f_geometry_column IS NULL OR f_geometry_column = %1)"_s.arg( QgsMssqlUtils::quotedValue( ""_L1 ) )
                                                                        : u"f_geometry_column=%1"_s.arg( QgsMssqlUtils::quotedValue( dsUri.geometryColumn() ) );

  const QString selectRelatedQuery = QString(
                                       "SELECT id,styleName,description"
                                       " FROM layer_styles "
                                       " WHERE %1"
                                       " AND f_table_schema=%2"
                                       " AND f_table_name=%3"
                                       " AND %4"
                                       " ORDER BY useasdefault DESC, update_time DESC"
  )
                                       .arg( fTableCatalogClause )
                                       .arg( QgsMssqlUtils::quotedValue( dsUri.schema() ) )
                                       .arg( QgsMssqlUtils::quotedValue( dsUri.table() ) )
                                       .arg( geometryColumnClause );


  bool queryOk = LoggedExecMetadata( query, selectRelatedQuery, uri );
  if ( !queryOk )
  {
    QgsDebugError( query.lastError().text() );
    return -1;
  }
  int numberOfRelatedStyles = 0;
  while ( query.isActive() && query.next() )
  {
    QgsDebugMsgLevel( query.value( 1 ).toString(), 2 );
    ids.append( query.value( 0 ).toString() );
    names.append( query.value( 1 ).toString() );
    descriptions.append( query.value( 2 ).toString() );
    numberOfRelatedStyles = numberOfRelatedStyles + 1;
  }
  const QString selectOthersQuery = QString(
                                      "SELECT id,styleName,description"
                                      " FROM layer_styles "
                                      " WHERE NOT (%1 AND f_table_schema=%2 AND f_table_name=%3 AND f_geometry_column=%4)"
                                      " ORDER BY update_time DESC"
  )
                                      .arg( fTableCatalogClause )
                                      .arg( QgsMssqlUtils::quotedValue( dsUri.schema() ) )
                                      .arg( QgsMssqlUtils::quotedValue( dsUri.table() ) )
                                      .arg( QgsMssqlUtils::quotedValue( dsUri.geometryColumn() ) );
  QgsDebugMsgLevel( selectOthersQuery, 2 );

  queryOk = LoggedExecMetadata( query, selectOthersQuery, uri );
  if ( !queryOk )
  {
    QgsDebugError( query.lastError().text() );
    return -1;
  }
  while ( query.next() )
  {
    ids.append( query.value( 0 ).toString() );
    names.append( query.value( 1 ).toString() );
    descriptions.append( query.value( 2 ).toString() );
  }
  return numberOfRelatedStyles;
}

QgsMssqlProviderMetadata::QgsMssqlProviderMetadata()
  : QgsProviderMetadata( QgsMssqlProvider::MSSQL_PROVIDER_KEY, QgsMssqlProvider::MSSQL_PROVIDER_DESCRIPTION )
{}

QgsProviderMetadata::ProviderMetadataCapabilities QgsMssqlProviderMetadata::capabilities() const
{
  return QgsProviderMetadata::ProviderMetadataCapability::UrisReferToSame;
}

QgsProviderMetadata::ProviderCapabilities QgsMssqlProviderMetadata::providerCapabilities() const
{
  return DatabaseConnections;
}

QIcon QgsMssqlProviderMetadata::icon() const
{
  return QgsApplication::getThemeIcon( u"mIconMssql.svg"_s );
}

QString QgsMssqlProviderMetadata::getStyleById( const QString &uri, const QString &styleId, QString &errCause )
{
  const QgsDataSourceUri dsUri( uri );
  // connect to database
  std::shared_ptr<QgsMssqlDatabase> db = QgsMssqlDatabase::connectDb( dsUri );

  if ( !db->isValid() )
  {
    QgsDebugError( u"Error connecting to database"_s );
    QgsDebugError( db->errorText() );
    errCause = tr( "Cannot connect to database: %1" ).arg( db->errorText() );
    return QString();
  }

  QSqlQuery query = QSqlQuery( db->db() );
  query.setForwardOnly( true );

  const QString sql { u"SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_NAME= N'layer_styles'"_s };

  if ( !LoggedExecMetadata( query, sql, uri ) )
  {
    errCause = tr( "Could not check if layer_styles table exists: %1" ).arg( query.lastError().text() );
    return QString();
  }
  if ( query.isActive() && query.next() && query.value( 0 ).toInt() == 0 )
  {
    // no layer_styles table
    errCause = tr( "Style does not exist" );
    query.finish();
    return QString();
  }

  query.clear();
  query.setForwardOnly( true );

  QString style;
  const QString selectQmlQuery = u"SELECT styleQml FROM layer_styles WHERE id=%1"_s.arg( QgsMssqlUtils::quotedValue( styleId ) );

  const bool queryOk = LoggedExecMetadata( query, selectQmlQuery, uri );
  if ( !queryOk )
  {
    QgsDebugError( query.lastError().text() );
    errCause = query.lastError().text();
    return QString();
  }
  if ( !query.next() )
  {
    errCause = tr( "Style does not exist" );
  }
  else
  {
    style = query.value( 0 ).toString();
  }
  return style;
}

QVariantMap QgsMssqlProviderMetadata::decodeUri( const QString &uri ) const
{
  const QgsDataSourceUri dsUri { uri };
  QVariantMap uriParts;

  if ( !dsUri.database().isEmpty() )
    uriParts[u"dbname"_s] = dsUri.database();
  if ( !dsUri.host().isEmpty() )
    uriParts[u"host"_s] = dsUri.host();
  if ( !dsUri.port().isEmpty() )
    uriParts[u"port"_s] = dsUri.port();
  if ( !dsUri.service().isEmpty() )
    uriParts[u"service"_s] = dsUri.service();
  if ( !dsUri.username().isEmpty() )
    uriParts[u"username"_s] = dsUri.username();
  if ( !dsUri.password().isEmpty() )
    uriParts[u"password"_s] = dsUri.password();

  // Supported?
  //if ( ! dsUri.authConfigId().isEmpty() )
  //  uriParts[ u"authcfg"_s ] = dsUri.authConfigId();

  if ( dsUri.wkbType() != Qgis::WkbType::Unknown )
    uriParts[u"type"_s] = static_cast<quint32>( dsUri.wkbType() );

  // Supported?
  // uriParts[ u"selectatid"_s ] = dsUri.selectAtIdDisabled();

  if ( !dsUri.table().isEmpty() )
    uriParts[u"table"_s] = dsUri.table();
  if ( !dsUri.schema().isEmpty() )
    uriParts[u"schema"_s] = dsUri.schema();
  if ( !dsUri.keyColumn().isEmpty() )
    uriParts[u"key"_s] = dsUri.keyColumn();
  if ( !dsUri.srid().isEmpty() )
    uriParts[u"srid"_s] = dsUri.srid();

  uriParts[u"estimatedmetadata"_s] = dsUri.useEstimatedMetadata();

  // is this supported?
  // uriParts[ u"sslmode"_s ] = dsUri.sslMode();

  if ( !dsUri.sql().isEmpty() )
    uriParts[u"sql"_s] = dsUri.sql();
  if ( !dsUri.geometryColumn().isEmpty() )
    uriParts[u"geometrycolumn"_s] = dsUri.geometryColumn();

  // From configuration
  static const QStringList
    configurationParameters { u"geometryColumnsOnly"_s, u"allowGeometrylessTables"_s, u"saveUsername"_s, u"savePassword"_s, u"estimatedMetadata"_s, u"disableInvalidGeometryHandling"_s, u"extentInGeometryColumns"_s, u"primaryKeyInGeometryColumns"_s };

  for ( const auto &configParam : configurationParameters )
  {
    if ( dsUri.hasParam( configParam ) )
    {
      uriParts[configParam] = dsUri.param( configParam );
    }
  }

  return uriParts;
}

QString QgsMssqlProviderMetadata::encodeUri( const QVariantMap &parts ) const
{
  QgsDataSourceUri dsUri;
  if ( parts.contains( u"dbname"_s ) )
    dsUri.setDatabase( parts.value( u"dbname"_s ).toString() );
  // Also accepts "database"
  if ( parts.contains( u"database"_s ) )
    dsUri.setDatabase( parts.value( u"database"_s ).toString() );
  // Supported?
  //if ( parts.contains( u"port"_s ) )
  //  dsUri.setParam( u"port"_s, parts.value( u"port"_s ).toString() );
  if ( parts.contains( u"host"_s ) )
    dsUri.setParam( u"host"_s, parts.value( u"host"_s ).toString() );
  if ( parts.contains( u"service"_s ) )
    dsUri.setParam( u"service"_s, parts.value( u"service"_s ).toString() );
  if ( parts.contains( u"username"_s ) )
    dsUri.setUsername( parts.value( u"username"_s ).toString() );
  if ( parts.contains( u"password"_s ) )
    dsUri.setPassword( parts.value( u"password"_s ).toString() );
  // Supported?
  //if ( parts.contains( u"authcfg"_s ) )
  //  dsUri.setAuthConfigId( parts.value( u"authcfg"_s ).toString() );
  if ( parts.contains( u"type"_s ) )
    dsUri.setParam( u"type"_s, QgsWkbTypes::displayString( static_cast<Qgis::WkbType>( parts.value( u"type"_s ).toInt() ) ) );
  // Supported?
  //if ( parts.contains( u"selectatid"_s ) )
  //  dsUri.setParam( u"selectatid"_s, parts.value( u"selectatid"_s ).toString() );
  if ( parts.contains( u"table"_s ) )
    dsUri.setTable( parts.value( u"table"_s ).toString() );
  if ( parts.contains( u"schema"_s ) )
    dsUri.setSchema( parts.value( u"schema"_s ).toString() );
  if ( parts.contains( u"key"_s ) )
    dsUri.setParam( u"key"_s, parts.value( u"key"_s ).toString() );
  if ( parts.contains( u"srid"_s ) )
    dsUri.setSrid( parts.value( u"srid"_s ).toString() );
  if ( parts.contains( u"estimatedmetadata"_s ) )
    dsUri.setParam( u"estimatedmetadata"_s, parts.value( u"estimatedmetadata"_s ).toString() );
  // Supported?
  //if ( parts.contains( u"sslmode"_s ) )
  //  dsUri.setParam( u"sslmode"_s, QgsDataSourceUri::encodeSslMode( static_cast<QgsDataSourceUri::SslMode>( parts.value( u"sslmode"_s ).toInt( ) ) ) );
  if ( parts.contains( u"sql"_s ) )
    dsUri.setSql( parts.value( u"sql"_s ).toString() );
  // Supported?
  //if ( parts.contains( u"checkPrimaryKeyUnicity"_s ) )
  //  dsUri.setParam( u"checkPrimaryKeyUnicity"_s, parts.value( u"checkPrimaryKeyUnicity"_s ).toString() );
  if ( parts.contains( u"geometrycolumn"_s ) )
    dsUri.setGeometryColumn( parts.value( u"geometrycolumn"_s ).toString() );
  if ( parts.contains( u"disableInvalidGeometryHandling"_s ) )
    dsUri.setParam( u"disableInvalidGeometryHandling"_s, parts.value( u"disableInvalidGeometryHandling"_s ).toString() );
  if ( parts.contains( u"allowGeometrylessTables"_s ) )
    dsUri.setParam( u"allowGeometrylessTables"_s, parts.value( u"allowGeometrylessTables"_s ).toString() );
  if ( parts.contains( u"geometryColumnsOnly"_s ) )
    dsUri.setParam( u"geometryColumnsOnly"_s, parts.value( u"geometryColumnsOnly"_s ).toString() );
  if ( parts.contains( u"extentInGeometryColumns"_s ) )
    dsUri.setParam( u"extentInGeometryColumns"_s, parts.value( u"extentInGeometryColumns"_s ).toString() );
  if ( parts.contains( u"primaryKeyInGeometryColumns"_s ) )
    dsUri.setParam( u"primaryKeyInGeometryColumns"_s, parts.value( u"primaryKeyInGeometryColumns"_s ).toString() );
  return dsUri.uri();
}

QList<Qgis::LayerType> QgsMssqlProviderMetadata::supportedLayerTypes() const
{
  return { Qgis::LayerType::Vector };
}

bool QgsMssqlProviderMetadata::urisReferToSame( const QString &uri1, const QString &uri2, Qgis::SourceHierarchyLevel level ) const
{
  const QVariantMap parts1 = decodeUri( uri1 );
  const QVariantMap parts2 = decodeUri( uri2 );

  const bool sameConnection = parts1.value( u"host"_s ) == parts2.value( u"host"_s )
                              && parts1.value( u"dbname"_s ) == parts2.value( u"dbname"_s )
                              && parts1.value( u"service"_s ) == parts2.value( u"service"_s );
  const bool sameSchema = parts1.value( u"schema"_s ) == parts2.value( u"schema"_s );
  const bool sameTable = parts1.value( u"table"_s ) == parts2.value( u"table"_s );
  switch ( level )
  {
    case Qgis::SourceHierarchyLevel::Connection:
      return sameConnection;
    case Qgis::SourceHierarchyLevel::Group:
      return sameConnection && sameSchema;
    case Qgis::SourceHierarchyLevel::Object:
      return sameConnection && sameSchema && sameTable;
  }
  return false;
}

QString QgsMssqlProvider::typeFromMetadata( const QString &typeName, int numCoords )
{
  QString type { typeName };
  const bool hasM { typeName.endsWith( 'M', Qt::CaseInsensitive ) };
  if ( numCoords == 4 )
  {
    if ( hasM )
    {
      type.chop( 1 );
    }
    type.append( u"ZM"_s );
  }
  else if ( numCoords == 3 )
  {
    if ( !hasM )
    {
      type.append( u"Z"_s );
    }
  }
  return type;
}

bool QgsMssqlProviderMetadata::execLogged( QSqlQuery &qry, const QString &sql, const QString &uri, const QString &queryOrigin ) const
{
  QgsDatabaseQueryLogWrapper logWrapper { sql, uri, u"mssql"_s, u"QgsMssqlProviderMetadata"_s, queryOrigin };
  const bool res { qry.exec( sql ) };
  if ( !res )
  {
    logWrapper.setError( qry.lastError().text() );
  }
  else
  {
    if ( qry.isSelect() )
    {
      logWrapper.setFetchedRows( qry.size() );
    }
    else
    {
      logWrapper.setFetchedRows( qry.numRowsAffected() );
    }
  }
  logWrapper.setQuery( qry.lastQuery() );
  return res;
}

QGISEXTERN QgsProviderMetadata *providerMetadataFactory()
{
  return new QgsMssqlProviderMetadata();
}

// ----------

QgsFeatureId QgsMssqlSharedData::lookupFid( const QVariantList &v )
{
  const QMutexLocker locker( &mMutex );

  const QMap<QVariantList, QgsFeatureId>::const_iterator it = mKeyToFid.constFind( v );

  if ( it != mKeyToFid.constEnd() )
  {
    return it.value();
  }

  mFidToKey.insert( ++mFidCounter, v );
  mKeyToFid.insert( v, mFidCounter );

  return mFidCounter;
}

QVariant QgsMssqlSharedData::removeFid( QgsFeatureId fid )
{
  const QMutexLocker locker( &mMutex );

  const QVariantList v = mFidToKey[fid];
  mFidToKey.remove( fid );
  mKeyToFid.remove( v );
  return v;
}

void QgsMssqlSharedData::insertFid( QgsFeatureId fid, const QVariantList &k )
{
  const QMutexLocker locker( &mMutex );

  mFidToKey.insert( fid, k );
  mKeyToFid.insert( k, fid );
}

QVariantList QgsMssqlSharedData::lookupKey( QgsFeatureId featureId )
{
  const QMutexLocker locker( &mMutex );

  const QMap<QgsFeatureId, QVariantList>::const_iterator it = mFidToKey.find( featureId );
  if ( it != mFidToKey.constEnd() )
    return it.value();
  return QVariantList();
}

QString QgsMssqlProvider::whereClauseFid( QgsFeatureId featureId )
{
  QString whereClause;

  switch ( mPrimaryKeyType )
  {
    case QgsMssqlDatabase::PrimaryKeyType::Int:
      Q_ASSERT( mPrimaryKeyAttrs.size() == 1 );
      whereClause = u"[%1]=%2"_s.arg( mAttributeFields.at( mPrimaryKeyAttrs[0] ).name(), FID_TO_STRING( featureId ) );
      break;

    case QgsMssqlDatabase::PrimaryKeyType::FidMap:
    {
      const QVariantList &pkVals = mShared->lookupKey( featureId );
      if ( !pkVals.isEmpty() )
      {
        Q_ASSERT( pkVals.size() == mPrimaryKeyAttrs.size() );

        whereClause = u"("_s;

        QString delim;
        for ( int i = 0; i < mPrimaryKeyAttrs.size(); ++i )
        {
          const QgsField &fld = mAttributeFields.at( mPrimaryKeyAttrs[i] );
          whereClause += u"%1[%2]=%3"_s.arg( delim, fld.name(), QgsMssqlUtils::quotedValue( pkVals[i] ) );
          delim = u" AND "_s;
        }

        whereClause += ')'_L1;
      }
      else
      {
        QgsDebugError( u"FAILURE: Key values for feature %1 not found."_s.arg( featureId ) );
        whereClause = u"NULL IS NOT NULL"_s;
      }
    }
    break;

    case QgsMssqlDatabase::PrimaryKeyType::Unknown:
      Q_ASSERT( !"FAILURE: Primary key unknown" );
      whereClause = u"NULL IS NOT NULL"_s;
      break;
  }

  return whereClause;
}

/* static */
QStringList QgsMssqlProvider::parseUriKey( const QString &key )
{
  if ( key.isEmpty() )
    return QStringList();

  QStringList cols;

  // remove quotes from key list
  if ( key.startsWith( '"' ) && key.endsWith( '"' ) )
  {
    int i = 1;
    QString col;
    while ( i < key.size() )
    {
      if ( key[i] == '"' )
      {
        if ( i + 1 < key.size() && key[i + 1] == '"' )
        {
          i++;
        }
        else
        {
          cols << col;
          col.clear();

          if ( ++i == key.size() )
            break;

          Q_ASSERT( key[i] == ',' );
          i++;
          Q_ASSERT( key[i] == '"' );
          i++;
          col.clear();
          continue;
        }
      }

      col += key[i++];
    }
  }
  else if ( key.contains( ',' ) )
  {
    cols = key.split( ',' );
  }
  else
  {
    cols << key;
  }

  return cols;
}

bool QgsMssqlProvider::getExtentFromGeometryColumns( QgsRectangle &extent ) const
{
  QSqlQuery query = createQuery();
  query.setForwardOnly( true );

  const QString sql = QStringLiteral(
    "SELECT qgis_xmin,qgis_xmax,qgis_ymin,qgis_ymax "
    "FROM geometry_columns WHERE f_table_name = %1 AND f_table_schema = %2 "
    "AND NOT (qgis_xmin IS NULL OR qgis_xmax IS NULL OR qgis_ymin IS NULL OR qgis_ymax IS NULL)"
  );

  const QString statement = sql.arg( QgsMssqlUtils::quotedValue( mTableName ), QgsMssqlUtils::quotedValue( mSchemaName ) );

  if ( LoggedExec( query, statement ) && query.isActive() && query.next() )
  {
    if ( query.isValid() )
    {
      extent.setXMinimum( query.value( 0 ).toDouble() );
      extent.setXMaximum( query.value( 1 ).toDouble() );
      extent.setYMinimum( query.value( 2 ).toDouble() );
      extent.setYMaximum( query.value( 3 ).toDouble() );

      return true;
    }
  }

  return false;
}

bool QgsMssqlProvider::getPrimaryKeyFromGeometryColumns( QStringList &primaryKeys )
{
  QSqlQuery query = createQuery();
  query.setForwardOnly( true );
  primaryKeys.clear();

  const QString sql = QStringLiteral(
    "SELECT qgis_pkey FROM geometry_columns "
    "WHERE f_table_name = %1 AND f_table_schema = %2 AND NOT qgis_pkey IS NULL"
  );
  const QString statement = sql.arg( QgsMssqlUtils::quotedValue( mTableName ), QgsMssqlUtils::quotedValue( mSchemaName ) );

  if ( LoggedExec( query, statement ) && query.isActive() && query.next() )
  {
    if ( query.isValid() )
    {
      primaryKeys = query.value( 0 ).toString().split( ',' );
      if ( !primaryKeys.isEmpty() )
        return true;
    }
  }

  return false;
}
