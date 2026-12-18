/***************************************************************************
                              qgsserver.cpp
 A server application supporting WMS / WFS / WCS
                              -------------------
  begin                : July 04, 2006
  copyright            : (C) 2006 by Marco Hugentobler & Ionut Iosifescu Enescu
                       : (C) 2015 by Alessandro Pasotti
  email                : marco dot hugentobler at karto dot baug dot ethz dot ch
                       : elpaso at itopen dot it
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

//for CMAKE_INSTALL_PREFIX
#include "qgsconfig.h"
#include "qgsserver.h"

#include "qgsapplication.h"
#include "qgsauthmanager.h"
#include "qgscapabilitiescache.h"
#include "qgscoordinatetransform.h"
#include "qgsexpression.h"
#include "qgsfilterresponsedecorator.h"
#include "qgsfontutils.h"
#include "qgslogger.h"
#include "qgsmapserviceexception.h"
#include "qgsnetworkaccessmanager.h"
#include "qgsnetworkdiskcache.h"
#include "qgsproject.h"
#include "qgsproviderregistry.h"
#include "qgsrequesthandler.h"
#include "qgsruntimeprofiler.h"
#include "qgsserverapi.h"
#include "qgsserverapicontext.h"
#include "qgsserverlogger.h"
#include "qgsserverparameters.h"
#include "qgsserverrequest.h"
#include "qgsservice.h"
#include "qgsversion.h"

#include <QDomDocument>
#include <QElapsedTimer>
#include <QNetworkDiskCache>
#include <QSettings>
#include <QString>

using namespace Qt::StringLiterals;

// TODO: remove, it's only needed by a single debug message
#include <fcgi_stdio.h>
#include <cstdlib>


// Server status static initializers.
// Default values are for C++, SIP bindings will override their
// options in init()

QString *QgsServer::sConfigFilePath = nullptr;
QgsCapabilitiesCache *QgsServer::sCapabilitiesCache = nullptr;
QgsServerInterfaceImpl *QgsServer::sServerInterface = nullptr;
// Initialization must run once for all servers
bool QgsServer::sInitialized = false;

QgsServiceRegistry *QgsServer::sServiceRegistry = nullptr;

Q_GLOBAL_STATIC( QgsServerSettings, sSettings );

QgsServer::QgsServer()
{
  // QgsApplication must exist
  if ( !qobject_cast<QgsApplication *>( qApp ) )
  {
    qFatal( "A QgsApplication must exist before a QgsServer instance can be created." );
    abort();
  }
  init();
  mConfigCache = QgsConfigCache::instance();
}

QFileInfo QgsServer::defaultAdminSLD()
{
  return QFileInfo( u"admin.sld"_s );
}

void QgsServer::setupNetworkAccessManager()
{
  QgsNetworkAccessManager *nam = QgsNetworkAccessManager::instance();
  // Note: at this point NAM is already initialized with cache settings from QGIS application,
  //       so we need to update it with server settings
  if ( QgsNetworkDiskCache *cache = dynamic_cast<QgsNetworkDiskCache *>( nam->cache() ) )
  {
    const QString cacheDirectory = sSettings()->cacheDirectory();
    if ( cacheDirectory.isEmpty() )
    {
      QgsMessageLog::logMessage( u"Cache directory is not set, using default."_s, u"Server"_s, Qgis::MessageLevel::Info );
    }
    else
    {
      cache->setCacheDirectory( cacheDirectory );
    }
    const qint64 cacheSize = sSettings()->cacheSize();
    cache->setMaximumCacheSize( cacheSize );
    QgsMessageLog::logMessage( u"cacheDirectory: %1"_s.arg( cache->cacheDirectory() ), u"Server"_s, Qgis::MessageLevel::Info );
    QgsMessageLog::logMessage( u"maximumCacheSize: %1"_s.arg( cache->maximumCacheSize() ), u"Server"_s, Qgis::MessageLevel::Info );
  }
  else
  {
    QgsMessageLog::logMessage( u"Network access manager cache is not a QgsNetworkDiskCache, cannot set cache directory and size."_s, u"Server"_s, Qgis::MessageLevel::Warning );
  }
}

QFileInfo QgsServer::defaultProjectFile()
{
  const QDir currentDir;
  fprintf( FCGI_stderr, "current directory: %s\n", currentDir.absolutePath().toUtf8().constData() );
  QStringList nameFilterList;
  nameFilterList << u"*.qgs"_s << u"*.qgz"_s;
  const QFileInfoList projectFiles = currentDir.entryInfoList( nameFilterList, QDir::Files, QDir::Name );
  for ( int x = 0; x < projectFiles.size(); x++ )
  {
    QgsMessageLog::logMessage( projectFiles.at( x ).absoluteFilePath(), u"Server"_s, Qgis::MessageLevel::Info );
  }
  if ( projectFiles.isEmpty() )
  {
    return QFileInfo();
  }
  return projectFiles.at( 0 );
}

void QgsServer::printRequestParameters( const QMap<QString, QString> &parameterMap, Qgis::MessageLevel logLevel )
{
  if ( logLevel > Qgis::MessageLevel::Info )
  {
    return;
  }

  QMap<QString, QString>::const_iterator pIt = parameterMap.constBegin();
  for ( ; pIt != parameterMap.constEnd(); ++pIt )
  {
    QgsMessageLog::logMessage( pIt.key() + ":" + pIt.value(), u"Server"_s, Qgis::MessageLevel::Info );
  }
}

QString QgsServer::configPath( const QString &defaultConfigPath, const QString &configPath )
{
  QString cfPath( defaultConfigPath );
  const QString projectFile = sSettings()->projectFile();
  if ( !projectFile.isEmpty() )
  {
    cfPath = projectFile;
    QgsDebugMsgLevel( u"QGIS_PROJECT_FILE:%1"_s.arg( cfPath ), 2 );
  }
  else
  {
    if ( configPath.isEmpty() )
    {
      // Read it from the environment, because a rewrite rule may have rewritten it
      if ( getenv( "QGIS_PROJECT_FILE" ) )
      {
        cfPath = getenv( "QGIS_PROJECT_FILE" );
        QgsMessageLog::logMessage( u"Using configuration file path from environment: %1"_s.arg( cfPath ), u"Server"_s, Qgis::MessageLevel::Info );
      }
      else if ( !defaultConfigPath.isEmpty() )
      {
        QgsMessageLog::logMessage( u"Using default configuration file path: %1"_s.arg( defaultConfigPath ), u"Server"_s, Qgis::MessageLevel::Info );
      }
    }
    else
    {
      cfPath = configPath;
      QgsDebugMsgLevel( u"MAP:%1"_s.arg( cfPath ), 2 );
    }
  }
  return cfPath;
}

void QgsServer::initLocale()
{
  // System locale override
  if ( !sSettings()->overrideSystemLocale().isEmpty() )
  {
    QLocale::setDefault( QLocale( sSettings()->overrideSystemLocale() ) );
  }
  // Number group separator settings
  QLocale currentLocale;
  if ( sSettings()->showGroupSeparator() )
  {
    currentLocale.setNumberOptions( currentLocale.numberOptions() &= ~QLocale::NumberOption::OmitGroupSeparator );
  }
  else
  {
    currentLocale.setNumberOptions( currentLocale.numberOptions() |= QLocale::NumberOption::OmitGroupSeparator );
  }
  QLocale::setDefault( currentLocale );
}

bool QgsServer::init()
{
  if ( sInitialized )
  {
    return false;
  }

  QCoreApplication::setOrganizationName( QgsApplication::QGIS_ORGANIZATION_NAME );
  QCoreApplication::setOrganizationDomain( QgsApplication::QGIS_ORGANIZATION_DOMAIN );
  QCoreApplication::setApplicationName( QgsApplication::QGIS_APPLICATION_NAME );

  // TODO: remove QGIS_OPTIONS_PATH from settings and rely on QgsApplication's env var QGIS_CUSTOM_CONFIG_PATH
  //       Note that QGIS_CUSTOM_CONFIG_PATH gives /tmp/qt_temp-rUpsId/profiles/default/QGIS/QGIS3.ini
  //       while     QGIS_OPTIONS_PATH gives       /tmp/qt_temp-rUpsId/QGIS/QGIS3.ini
  QgsApplication::init( qgetenv( "QGIS_OPTIONS_PATH" ) );

#if defined( SERVER_SKIP_ECW )
  QgsMessageLog::logMessage( "Skipping GDAL ECW drivers in server.", "Server", Qgis::MessageLevel::Info );
  QgsApplication::skipGdalDriver( "ECW" );
  QgsApplication::skipGdalDriver( "JP2ECW" );
#endif

  // reload settings to take into account QCoreApplication and QgsApplication
  // configuration
  sSettings()->load();

  // init and configure logger
  QgsServerLogger::instance();
  QgsServerLogger::instance()->setLogLevel( sSettings()->logLevel() );
  if ( !sSettings()->logFile().isEmpty() )
  {
    QgsServerLogger::instance()->setLogFile( sSettings()->logFile() );
  }
  else if ( sSettings()->logStderr() )
  {
    QgsServerLogger::instance()->setLogStderr();
  }

  QgsExpression::setUnsafeExpressionsEnabled( sSettings()->allowUnsafeExpressions() );

  // Logging handlers for CRS grid issues
  QgsCoordinateTransform::setCustomMissingRequiredGridHandler(
    []( const QgsCoordinateReferenceSystem &sourceCrs, const QgsCoordinateReferenceSystem &destinationCrs, const QgsDatumTransform::GridDetails &grid ) {
      QgsServerLogger::instance()->logMessage(
        u"Cannot use project transform between %1 and %2 - missing grid %3"_s
          .arg( sourceCrs.userFriendlyIdentifier( Qgis::CrsIdentifierType::ShortString ), destinationCrs.userFriendlyIdentifier( Qgis::CrsIdentifierType::ShortString ), grid.shortName ),
        u"QGIS Server"_s,
        Qgis::MessageLevel::Warning
      );
    }
  );


  QgsCoordinateTransform::setCustomMissingGridUsedByContextHandler(
    []( const QgsCoordinateReferenceSystem &sourceCrs, const QgsCoordinateReferenceSystem &destinationCrs, const QgsDatumTransform::TransformDetails &details ) {
      QString gridMessage;
      for ( const QgsDatumTransform::GridDetails &grid : details.grids )
      {
        if ( !grid.isAvailable )
        {
          gridMessage.append( u"This transformation requires the grid file '%1', which is not available for use on the system.\n"_s.arg( grid.shortName ) );
        }
      }
      QgsServerLogger::instance()->logMessage(
        u"Cannot use project transform between %1 and %2 - %3.\n%4"_s
          .arg( sourceCrs.userFriendlyIdentifier( Qgis::CrsIdentifierType::ShortString ), destinationCrs.userFriendlyIdentifier( Qgis::CrsIdentifierType::ShortString ), details.name, gridMessage ),
        u"QGIS Server"_s,
        Qgis::MessageLevel::Warning
      );
    }
  );


  QgsCoordinateTransform::setCustomMissingPreferredGridHandler(
    []( const QgsCoordinateReferenceSystem &sourceCrs, const QgsCoordinateReferenceSystem &destinationCrs, const QgsDatumTransform::TransformDetails &preferredOperation, const QgsDatumTransform::TransformDetails &availableOperation ) {
      QString gridMessage;
      for ( const QgsDatumTransform::GridDetails &grid : preferredOperation.grids )
      {
        if ( !grid.isAvailable )
        {
          gridMessage.append( u"This transformation requires the grid file '%1', which is not available for use on the system.\n"_s.arg( grid.shortName ) );
          if ( !grid.url.isEmpty() )
          {
            if ( !grid.packageName.isEmpty() )
            {
              gridMessage.append( u"This grid is part of the '%1' package, available for download from %2.\n"_s.arg( grid.packageName, grid.url ) );
            }
            else
            {
              gridMessage.append( u"This grid is available for download from %1.\n"_s.arg( grid.url ) );
            }
          }
        }
      }

      QString accuracyMessage;
      if ( availableOperation.accuracy >= 0 && preferredOperation.accuracy >= 0 )
        accuracyMessage = u"Current transform '%1' has an accuracy of %2 meters, while the preferred transformation '%3' has accuracy %4 meters.\n"_s.arg( availableOperation.name )
                            .arg( availableOperation.accuracy )
                            .arg( preferredOperation.name )
                            .arg( preferredOperation.accuracy );
      else if ( preferredOperation.accuracy >= 0 )
        accuracyMessage = u"Current transform '%1' has an unknown accuracy, while the preferred transformation '%2' has accuracy %3 meters.\n"_s.arg( availableOperation.name, preferredOperation.name )
                            .arg( preferredOperation.accuracy );

      const QString longMessage
        = u"The preferred transform between '%1' and '%2' is not available for use on the system.\n"_s.arg( sourceCrs.userFriendlyIdentifier(), destinationCrs.userFriendlyIdentifier() )
          + gridMessage
          + accuracyMessage;

      QgsServerLogger::instance()->logMessage( longMessage, u"QGIS Server"_s, Qgis::MessageLevel::Warning );
    }
  );

  QgsCoordinateTransform::setCustomCoordinateOperationCreationErrorHandler( []( const QgsCoordinateReferenceSystem &sourceCrs, const QgsCoordinateReferenceSystem &destinationCrs, const QString &error ) {
    const QString longMessage = u"No transform is available between %1 and %2: %3"_s.arg( sourceCrs.userFriendlyIdentifier(), destinationCrs.userFriendlyIdentifier(), error );
    QgsServerLogger::instance()->logMessage( longMessage, u"QGIS Server"_s, Qgis::MessageLevel::Warning );
  } );

  // Configure locale
  initLocale();

  QgsMessageLog::logMessage( u"QGIS Server Starting : %1 (%2)"_s.arg( _QGIS_VERSION, QGSVERSION ), "Server", Qgis::MessageLevel::Info );

  // log settings currently used
  sSettings()->logSummary();

  setupNetworkAccessManager();
  QDomImplementation::setInvalidDataPolicy( QDomImplementation::DropInvalidChars );

  // Instantiate the plugin directory so that providers are loaded
  QgsProviderRegistry::instance( QgsApplication::pluginPath() );
  QgsMessageLog::logMessage( "Prefix  PATH: " + QgsApplication::prefixPath(), u"Server"_s, Qgis::MessageLevel::Info );
  QgsMessageLog::logMessage( "Plugin  PATH: " + QgsApplication::pluginPath(), u"Server"_s, Qgis::MessageLevel::Info );
  QgsMessageLog::logMessage( "PkgData PATH: " + QgsApplication::pkgDataPath(), u"Server"_s, Qgis::MessageLevel::Info );
  QgsMessageLog::logMessage( "User DB PATH: " + QgsApplication::qgisUserDatabaseFilePath(), u"Server"_s, Qgis::MessageLevel::Info );
  QgsMessageLog::logMessage( "Auth DB URI: " + QgsApplication::qgisAuthDatabaseUri(), u"Server"_s, Qgis::MessageLevel::Info );
  QgsMessageLog::logMessage( "SVG PATHS: " + QgsApplication::svgPaths().join( QDir::listSeparator() ), u"Server"_s, Qgis::MessageLevel::Info );

  QgsApplication::createDatabase(); //init qgis.db (e.g. necessary for user crs)

  // Sets up the authentication system
  //   creates or uses qgis-auth.db in ~/.qgis3/ or directory defined by QGIS_AUTH_DB_DIR_PATH env variable
  //   or QGIS_AUTH_DB_URI env variable.
  //   set the master password as first line of file defined by QGIS_AUTH_PASSWORD_FILE env variable
  //   (QGIS_AUTH_PASSWORD_FILE variable removed from environment after accessing)
  QgsApplication::authManager()->setup( QgsApplication::pluginPath(), QgsApplication::qgisAuthDatabaseUri() );

  QString defaultConfigFilePath;
  const QFileInfo projectFileInfo = defaultProjectFile(); //try to find a .qgs/.qgz file in the server directory
  if ( projectFileInfo.exists() )
  {
    defaultConfigFilePath = projectFileInfo.absoluteFilePath();
    QgsMessageLog::logMessage( "Using default project file: " + defaultConfigFilePath, u"Server"_s, Qgis::MessageLevel::Info );
  }
  else
  {
    const QFileInfo adminSLDFileInfo = defaultAdminSLD();
    if ( adminSLDFileInfo.exists() )
    {
      defaultConfigFilePath = adminSLDFileInfo.absoluteFilePath();
    }
  }
  // Store the config file path
  sConfigFilePath = new QString( defaultConfigFilePath );

  //create cache for capabilities XML
  sCapabilitiesCache = new QgsCapabilitiesCache( sSettings()->capabilitiesCacheSize() );

  QgsFontUtils::loadStandardTestFonts( QStringList() << u"Roman"_s << u"Bold"_s );

  sServiceRegistry = new QgsServiceRegistry();

  sServerInterface = new QgsServerInterfaceImpl( sCapabilitiesCache, sServiceRegistry, sSettings() );

  // Load service module
  const QString modulePath = QgsApplication::libexecPath() + "server";
  // qDebug() << u"Initializing server modules from: %1"_s.arg( modulePath );
  sServiceRegistry->init( modulePath, sServerInterface );

  // Initialize config cache
  QgsConfigCache::initialize( sSettings );

  QObject::connect( QgsConfigCache::instance(), &QgsConfigCache::projectRemovedFromCache, sCapabilitiesCache, &QgsCapabilitiesCache::removeCapabilitiesDocument );

  sInitialized = true;
  QgsMessageLog::logMessage( u"Server initialized"_s, u"Server"_s, Qgis::MessageLevel::Info );
  return true;
}


void QgsServer::putenv( const QString &var, const QString &val )
{
  if ( val.isEmpty() )
  {
    qunsetenv( var.toUtf8().data() );
  }
  else
  {
    qputenv( var.toUtf8().data(), val.toUtf8() );
  }
  sSettings()->load( var );
}

void QgsServer::handleRequest( QgsServerRequest &request, QgsServerResponse &response, const QgsProject *project )
{
  const Qgis::MessageLevel logLevel = QgsServerLogger::instance()->logLevel();
  {
    const QgsScopedRuntimeProfile profiler { u"handleRequest"_s, u"server"_s };

    qApp->processEvents();

    response.clear();

    // Clean up qgis access control filter's cache to prevent side effects
    // across requests
#ifdef HAVE_SERVER_PYTHON_PLUGINS
    QgsAccessControl *accessControls = sServerInterface->accessControls();
    if ( accessControls )
    {
      accessControls->unresolveFilterFeatures();
    }
#endif

    // Pass the filters to the requestHandler, this is needed for the following reasons:
    // Allow server request to call sendResponse plugin hook if enabled
    QgsFilterResponseDecorator responseDecorator( sServerInterface->filters(), response );

    //Request handler
    QgsRequestHandler requestHandler( request, response );

    if ( !response.feedback() || !response.feedback()->isCanceled() ) // to avoid to much log when request is canceled
    {
      try
      {
        // TODO: split parse input into plain parse and processing from specific services
        requestHandler.parseInput();
      }
      catch ( QgsMapServiceException &e )
      {
        QgsMessageLog::logMessage( "Parse input exception: " + e.message(), u"Server"_s, Qgis::MessageLevel::Critical );
        requestHandler.setServiceException( e );
      }
    }

    // Set the request handler into the interface for plugins to manipulate it
    sServerInterface->setRequestHandler( &requestHandler );

    // Initialize configfilepath so that it is available
    // before calling plugin methods
    // Note that plugins may still change that value using
    // setConfigFilePath() interface method
    if ( !project )
    {
      const QString configFilePath = configPath( *sConfigFilePath, request.serverParameters().map() );
      sServerInterface->setConfigFilePath( configFilePath );
    }
    else
    {
      sServerInterface->setConfigFilePath( project->fileName() );
    }

    // Call requestReady() method (if enabled)
    // This may also throw exceptions if there are errors in python plugins code
    try
    {
      responseDecorator.start();
    }
    catch ( QgsException &ex )
    {
      // Internal server error
      response.sendError( 500, u"Internal Server Error"_s );
      QgsMessageLog::logMessage( ex.what(), u"Server"_s, Qgis::MessageLevel::Critical );
    }

    // Plugins may have set exceptions
    if ( !requestHandler.exceptionRaised() && ( !response.feedback() || !response.feedback()->isCanceled() ) )
    {
      try
      {
        const QgsServerParameters params = request.serverParameters();
        printRequestParameters( params.toMap(), logLevel );

        // Setup project (config file path)
        if ( !project )
        {
          const QString configFilePath = configPath( *sConfigFilePath, params.map() );

          // load the project if needed and not empty
          if ( !configFilePath.isEmpty() )
          {
            // Note that  QgsConfigCache::project( ... ) call QgsProject::setInstance(...)
            project = mConfigCache->project( configFilePath, sServerInterface->serverSettings() );
          }
        }

        // Set the current project instance
        QgsProject::setInstance( const_cast<QgsProject *>( project ) );

        if ( project )
        {
          sServerInterface->setConfigFilePath( project->fileName() );
        }
        else
        {
          sServerInterface->setConfigFilePath( QString() );
        }

        // Call projectReady() method (if enabled)
        // This may also throw exceptions if there are errors in python plugins code
        responseDecorator.ready();

        // Note that at this point we still might not have set a valid project.
        // There are APIs that work without a project (e.g. the landing page catalog API that
        // lists the available projects metadata).

        // Dispatcher: if SERVICE is set, we assume a OWS service, if not, let's try an API
        // TODO: QGIS 5 fix the OWS services and treat them as APIs
        if ( !response.feedback() || !response.feedback()->isCanceled() )
        {
          if ( params.service().isEmpty() )
          {
            QgsServerApi *api = sServiceRegistry->apiForRequest( request );
            if ( api )
            {
              const QgsServerApiContext context { api->rootPath(), &request, &responseDecorator, project, sServerInterface };
              api->executeRequest( context );
            }
            else
            {
              throw QgsOgcServiceException(
                u"Service configuration error"_s,
                QStringLiteral(
                  "Service unknown or unsupported. Current supported services "
                  "(case-sensitive): WMS WFS WCS WMTS SampleService, or use a WFS3 "
                  "(OGC API Features) endpoint"
                )
              );
            }
          }
          else
          {
            // Project is mandatory for OWS at this point
            if ( !project )
            {
              throw QgsServerException( QStringLiteral(
                "Project file error. For OWS services: please provide a SERVICE "
                "and a MAP parameter pointing to a valid QGIS project file"
              ) );
            }

            if ( !params.fileName().isEmpty() )
            {
              const QString value = QString( "attachment; filename=\"%1\"" ).arg( params.fileName() );
              requestHandler.setResponseHeader( u"Content-Disposition"_s, value );
            }

            // Lookup for service
            QgsService *service = sServiceRegistry->getService( params.service(), params.version() );
            if ( service )
            {
              service->executeRequest( request, responseDecorator, project );
            }
            else
            {
              throw QgsOgcServiceException(
                u"Service configuration error"_s,
                QStringLiteral(
                  "Service unknown or unsupported. Current supported services "
                  "(case-sensitive): WMS WFS WCS WMTS SampleService, or use a WFS3 "
                  "(OGC API Features) endpoint"
                )
              );
            }
          }
        }
      }
      catch ( QgsServerException &ex )
      {
        responseDecorator.write( ex );
        QString format;
        QgsMessageLog::logMessage( ex.formatResponse( format ), u"Server"_s, Qgis::MessageLevel::Warning );
      }
      catch ( QgsException &ex )
      {
        // Internal server error
        response.sendError( 500, u"Internal Server Error"_s );
        QgsMessageLog::logMessage( ex.what(), u"Server"_s, Qgis::MessageLevel::Critical );
      }
    }

    // Terminate the response
    // This may also throw exceptions if there are errors in python plugins code
    try
    {
      responseDecorator.finish();
    }
    catch ( QgsException &ex )
    {
      // Internal server error
      response.sendError( 500, u"Internal Server Error"_s );
      QgsMessageLog::logMessage( ex.what(), u"Server"_s, Qgis::MessageLevel::Critical );
    }

    // We are done using requestHandler in plugins, make sure we don't access
    // to a deleted request handler from Python bindings
    sServerInterface->clearRequestHandler();
  }

  if ( logLevel == Qgis::MessageLevel::Info )
  {
    QgsMessageLog::logMessage( "Request finished in " + QString::number( QgsApplication::profiler()->profileTime( u"handleRequest"_s, u"server"_s ) * 1000.0 ) + " ms", u"Server"_s, Qgis::MessageLevel::Info );
    if ( sSettings->logProfile() )
    {
      std::function<void( const QModelIndex &, int )> profileFormatter;
      profileFormatter = [&profileFormatter]( const QModelIndex &idx, int level ) {
        QgsMessageLog::logMessage(
          u"Profile: %1%2, %3 : %4 ms"_s.arg( level > 0 ? QString().fill( '-', level ) + ' ' : QString() )
            .arg( QgsApplication::profiler()->data( idx, static_cast<int>( QgsRuntimeProfilerNode::CustomRole::Group ) ).toString() )
            .arg( QgsApplication::profiler()->data( idx, static_cast<int>( QgsRuntimeProfilerNode::CustomRole::Name ) ).toString() )
            .arg( QString::number( QgsApplication::profiler()->data( idx, static_cast<int>( QgsRuntimeProfilerNode::CustomRole::Elapsed ) ).toDouble() * 1000.0 ) ),
          u"Server"_s,
          Qgis::MessageLevel::Info
        );

        for ( int subRow = 0; subRow < QgsApplication::profiler()->rowCount( idx ); subRow++ )
        {
          const auto subIdx { QgsApplication::profiler()->index( subRow, 0, idx ) };
          profileFormatter( subIdx, level + 1 );
        }
      };

      for ( int row = 0; row < QgsApplication::profiler()->rowCount(); row++ )
      {
        const auto idx { QgsApplication::profiler()->index( row, 0 ) };
        profileFormatter( idx, 0 );
      }
    }
  }


  // Clear the profiler content after each request
  QgsApplication::profiler()->clear( u"startup"_s );
  QgsApplication::profiler()->clear( u"projectload"_s );
  QgsApplication::profiler()->clear( u"rendering"_s );
  QgsApplication::profiler()->clear( u"server"_s );
}


#ifdef HAVE_SERVER_PYTHON_PLUGINS
void QgsServer::initPython()
{
  // Init plugins
  if ( !QgsServerPlugins::initPlugins( sServerInterface ) )
  {
    QgsMessageLog::logMessage( u"No server python plugins are available"_s, u"Server"_s, Qgis::MessageLevel::Info );
  }
  else
  {
    QgsMessageLog::logMessage( u"Server python plugins loaded"_s, u"Server"_s, Qgis::MessageLevel::Info );
  }
}
#endif
