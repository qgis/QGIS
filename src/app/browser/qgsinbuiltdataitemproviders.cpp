/***************************************************************************
                        qgsinbuiltdataitemproviders.cpp
                        ----------------------------
   begin                : October 2018
   copyright            : (C) 2018 by Nyall Dawson
   email                : nyall dot dawson at gmail dot com
***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/


#include "qgsinbuiltdataitemproviders.h"

#include <memory>

#include "processing/qgsprojectstylealgorithms.h"
#include "qgisapp.h"
#include "qgsabstractdatabaseproviderconnection.h"
#include "qgsaddattrdialog.h"
#include "qgsapplication.h"
#include "qgsbrowserdockwidget_p.h"
#include "qgsbrowserguimodel.h"
#include "qgscolordialog.h"
#include "qgsconnectionsitem.h"
#include "qgsdatabaseschemaitem.h"
#include "qgsdatabaseschemaselectiondialog.h"
#include "qgsdatacollectionitem.h"
#include "qgsdataitem.h"
#include "qgsdataitemguiproviderregistry.h"
#include "qgsdataitemguiproviderutils.h"
#include "qgsdbqueryhistoryprovider.h"
#include "qgsdbrelationshipwidget.h"
#include "qgsdirectoryitem.h"
#include "qgsfavoritesitem.h"
#include "qgsfielddomain.h"
#include "qgsfielddomainsitem.h"
#include "qgsfielddomainwidget.h"
#include "qgsfieldsitem.h"
#include "qgsfilebaseddataitemprovider.h"
#include "qgsfileutils.h"
#include "qgsgeopackagedataitems.h"
#include "qgsgui.h"
#include "qgsguiutils.h"
#include "qgshistoryproviderregistry.h"
#include "qgslayeritem.h"
#include "qgsmaplayerutils.h"
#include "qgsmessagebar.h"
#include "qgsmessagelog.h"
#include "qgsmessageoutput.h"
#include "qgsmimedatautils.h"
#include "qgsnative.h"
#include "qgsnewnamedialog.h"
#include "qgsnewvectorlayerdialog.h"
#include "qgsnewvectortabledialog.h"
#include "qgspointcloudlayer.h"
#include "qgspointcloudlayerexporter.h"
#include "qgsproject.h"
#include "qgsprojectitem.h"
#include "qgsprojectutils.h"
#include "qgsprovidermetadata.h"
#include "qgsproviderregistry.h"
#include "qgsprovidersqlquerybuilder.h"
#include "qgsqueryresultwidget.h"
#include "qgsrasterdataprovider.h"
#include "qgsrasterfilewriter.h"
#include "qgsrasterfilewritertask.h"
#include "qgsrasterlayer.h"
#include "qgsrasterpipe.h"
#include "qgsrelationshipsitem.h"
#include "qgssettings.h"
#include "qgssettingsentryimpl.h"
#include "qgssettingsregistrycore.h"
#include "qgssourceselectprovider.h"
#include "qgssourceselectproviderregistry.h"
#include "qgsstylemanagerdialog.h"
#include "qgsvariantutils.h"
#include "qgsvectorfilewritertask.h"
#include "qgsvectorlayer.h"
#include "qgsvectorlayerexporter.h"

#include <QDesktopServices>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QMenu>
#include <QMessageBox>
#include <QPointer>
#include <QString>
#include <QTimer>
#include <QUrl>

#include "moc_qgsinbuiltdataitemproviders.cpp"

using namespace Qt::StringLiterals;

QString QgsAppDirectoryItemGuiProvider::name()
{
  return u"directory_items"_s;
}

void QgsAppDirectoryItemGuiProvider::populateContextMenu( QgsDataItem *item, QMenu *menu, const QList<QgsDataItem *> &, QgsDataItemGuiContext context )
{
  if ( item->type() != Qgis::BrowserItemType::Directory )
    return;

  QgsDirectoryItem *directoryItem = qobject_cast<QgsDirectoryItem *>( item );

  QgsSettings settings;

  QAction *actionRefresh = new QAction( tr( "Refresh" ), menu );
  connect( actionRefresh, &QAction::triggered, this, [directoryItem] { directoryItem->refresh(); } );
  menu->addAction( actionRefresh );

  menu->addSeparator();

  QMenu *newMenu = new QMenu( tr( "New" ), menu );

  QAction *createFolder = new QAction( QgsApplication::getThemeIcon( u"mActionNewFolder.svg"_s ), tr( "Directory…" ), menu );
  connect( createFolder, &QAction::triggered, this, [directoryItem, context] {
    bool ok = false;

    const QString name = QInputDialog::getText( QgisApp::instance(), tr( "Create Directory" ), tr( "Directory name" ), QLineEdit::Normal, QString(), &ok );
    if ( ok && !name.isEmpty() )
    {
      QDir dir( directoryItem->dirPath() );
      if ( QFileInfo::exists( dir.absoluteFilePath( name ) ) )
      {
        notify( tr( "Create Directory" ), tr( "The path “%1” already exists." ).arg( QDir::toNativeSeparators( dir.absoluteFilePath( name ) ) ), context, Qgis::MessageLevel::Warning );
      }
      else if ( !dir.mkdir( name ) )
      {
        notify( tr( "Create Directory" ), tr( "Could not create directory “%1”." ).arg( QDir::toNativeSeparators( dir.absoluteFilePath( name ) ) ), context, Qgis::MessageLevel::Critical );
      }
      else
      {
        directoryItem->refresh();
      }
    }
  } );
  newMenu->addAction( createFolder );

  QAction *createGpkg = new QAction( tr( "GeoPackage…" ), newMenu );
  createGpkg->setIcon( QgsApplication::getThemeIcon( u"mActionNewGeoPackageLayer.svg"_s ) );
  connect( createGpkg, &QAction::triggered, this, [directoryItem, context] {
    QDir dir( directoryItem->dirPath() );
    QString newName = tr( "New GeoPackage.gpkg" );
    int i = 1;
    while ( QFileInfo::exists( dir.absoluteFilePath( newName ) ) )
    {
      i += 1;
      newName = tr( "New GeoPackage (%1).gpkg" ).arg( i );
    }

    const QString fileName = dir.absoluteFilePath( newName );
    if ( QgsProviderMetadata *ogrMetadata = QgsProviderRegistry::instance()->providerMetadata( u"ogr"_s ) )
    {
      QString error;
      if ( !ogrMetadata->createDatabase( fileName, error ) )
      {
        context.messageBar()->pushCritical( tr( "New GeoPackage" ), tr( "GeoPackage creation failed: %1" ).arg( error ) );
      }
      else
      {
        QObject *contextObject = new QObject();
        connect( directoryItem, &QgsDataItem::stateChanged, contextObject, [contextObject, fileName, context]( QgsDataItem *item, Qgis::BrowserItemState ) {
          if ( item->state() == Qgis::BrowserItemState::Populated )
          {
            // find the new item and select it
            const QVector<QgsDataItem *> children = item->children();
            for ( QgsDataItem *child : children )
            {
              if ( child->path() == fileName )
              {
                if ( QgsBrowserTreeView *view = context.view() )
                {
                  if ( view->setSelectedItem( child ) )
                    view->edit( view->currentIndex() );
                }
                break;
              }
            }
            contextObject->deleteLater();
          }
        } );
        directoryItem->refresh();
      }
    }
  } );
  newMenu->addAction( createGpkg );

  QAction *createShp = new QAction( tr( "ShapeFile…" ), newMenu );
  createShp->setIcon( QgsApplication::getThemeIcon( u"mActionNewVectorLayer.svg"_s ) );
  connect( createShp, &QAction::triggered, this, [directoryItem, item, context] {
    QString enc;
    QDir dir( directoryItem->dirPath() );
    QString error;
    const QString newFile = QgsNewVectorLayerDialog::execAndCreateLayer( error, QgisApp::instance(), dir.filePath( u"new_layer.shp"_s ), &enc, QgsProject::instance()->defaultCrsForNewLayers() );
    if ( !newFile.isEmpty() )
    {
      context.messageBar()->pushSuccess( tr( "New ShapeFile" ), tr( "Created <a href=\"%1\">%2</a>" ).arg( QUrl::fromLocalFile( newFile ).toString(), QDir::toNativeSeparators( newFile ) ) );
      item->refresh();
    }
    else if ( !error.isEmpty() )
    {
      context.messageBar()->pushCritical( tr( "New ShapeFile" ), tr( "Layer creation failed: %1" ).arg( error ) );
    }
  } );
  newMenu->addAction( createShp );

#if GDAL_VERSION_NUM >= GDAL_COMPUTE_VERSION( 3, 6, 0 )
  QAction *createFgdb = new QAction( tr( "ESRI FileGeodatabase…" ), newMenu );
  createFgdb->setIcon( QgsApplication::getThemeIcon( u"mActionNewFileGeodatabase.svg"_s ) );
  connect( createFgdb, &QAction::triggered, this, [directoryItem, context] {
    QDir dir( directoryItem->dirPath() );
    QString newName = tr( "New File Geodatabase.gdb" );
    int i = 1;
    while ( QFileInfo::exists( dir.absoluteFilePath( newName ) ) )
    {
      i += 1;
      newName = tr( "New File Geodatabase (%1).gdb" ).arg( i );
    }

    const QString fileName = dir.absoluteFilePath( newName );
    if ( QgsProviderMetadata *ogrMetadata = QgsProviderRegistry::instance()->providerMetadata( u"ogr"_s ) )
    {
      QString error;
      if ( !ogrMetadata->createDatabase( fileName, error ) )
      {
        context.messageBar()->pushCritical( tr( "New ESRI File Geodatabase" ), tr( "Database creation failed: %1" ).arg( error ) );
      }
      else
      {
        QObject *contextObject = new QObject();
        connect( directoryItem, &QgsDataItem::stateChanged, contextObject, [contextObject, fileName, context]( QgsDataItem *item, Qgis::BrowserItemState ) {
          if ( item->state() == Qgis::BrowserItemState::Populated )
          {
            // find the new item and select it
            const QVector<QgsDataItem *> children = item->children();
            for ( QgsDataItem *child : children )
            {
              if ( child->path() == fileName )
              {
                if ( QgsBrowserTreeView *view = context.view() )
                {
                  if ( view->setSelectedItem( child ) )
                    view->edit( view->currentIndex() );
                }
                break;
              }
            }
            contextObject->deleteLater();
          }
        } );
        directoryItem->refresh();
      }
    }
  } );
  newMenu->addAction( createFgdb );
#endif

  menu->addMenu( newMenu );

  menu->addSeparator();

  bool inFavDirs = item->parent() && item->parent()->type() == Qgis::BrowserItemType::Favorites;
  if ( item->parent() && !inFavDirs )
  {
    // only non-root directories can be added as favorites
    QAction *addAsFavorite = new QAction( tr( "Add as a Favorite" ), menu );
    addAsFavorite->setIcon( QgsApplication::getThemeIcon( u"/mIconFavorites.svg"_s ) );
    menu->addAction( addAsFavorite );
    connect( addAsFavorite, &QAction::triggered, this, [this, directoryItem] { addFavorite( directoryItem ); } );
  }
  else if ( inFavDirs )
  {
    if ( QgsFavoriteItem *favoriteItem = qobject_cast<QgsFavoriteItem *>( item ) )
    {
      QAction *actionRename = new QAction( tr( "Rename Favorite…" ), menu );
      connect( actionRename, &QAction::triggered, this, [this, favoriteItem] { renameFavorite( favoriteItem ); } );
      menu->addAction( actionRename );

      QAction *removeFavoriteAction = new QAction( tr( "Remove Favorite" ), menu );
      connect( removeFavoriteAction, &QAction::triggered, this, [this, favoriteItem] { removeFavorite( favoriteItem ); } );
      menu->addAction( removeFavoriteAction );
      menu->addSeparator();
    }
  }
  QAction *hideAction = new QAction( tr( "Hide from Browser" ), menu );
  connect( hideAction, &QAction::triggered, this, [this, directoryItem] { hideDirectory( directoryItem ); } );
  menu->addAction( hideAction );

  QMenu *hiddenMenu = new QMenu( tr( "Hidden Items" ), menu );
  int count = 0;
  const QStringList hiddenPathList = QgsDirectoryItem::settingsHiddenPaths->value();
  static int MAX_HIDDEN_ENTRIES = 5;
  for ( const QString &path : hiddenPathList )
  {
    QAction *action = new QAction( QDir::toNativeSeparators( path ), hiddenMenu );
    connect( action, &QAction::triggered, this, [path] {
      QStringList pathsList = QgsDirectoryItem::settingsHiddenPaths->value();
      pathsList.removeAll( path );
      QgsDirectoryItem::settingsHiddenPaths->setValue( pathsList );

      // get parent path and refresh corresponding node
      int idx = path.lastIndexOf( '/'_L1 );
      if ( idx != -1 && path.count( u"/"_s ) > 1 )
      {
        QString parentPath = path.left( idx );
        QgisApp::instance()->browserModel()->refresh( parentPath );
      }
      else
      {
        // top-level (drive or root) node
        QgisApp::instance()->browserModel()->refreshDrives();
      }
    } );
    hiddenMenu->addAction( action );
    count += 1;
    if ( count == MAX_HIDDEN_ENTRIES )
    {
      break;
    }
  }

  if ( hiddenPathList.size() > MAX_HIDDEN_ENTRIES )
  {
    hiddenMenu->addSeparator();

    QAction *moreAction = new QAction( tr( "Show More…" ), hiddenMenu );
    connect( moreAction, &QAction::triggered, this, [] { QgisApp::instance()->showOptionsDialog( QgisApp::instance(), u"mOptionsPageDataSources"_s ); } );
    hiddenMenu->addAction( moreAction );
  }
  if ( count > 0 )
  {
    menu->addMenu( hiddenMenu );
  }

  QAction *actionSetIconColor = new QAction( tr( "Set Color…" ), menu );
  if ( directoryItem->iconColor().isValid() )
  {
    const QPixmap icon = QgsColorButton::createMenuIcon( directoryItem->iconColor(), true );
    actionSetIconColor->setIcon( icon );
  }
  connect( actionSetIconColor, &QAction::triggered, this, [this, directoryItem] { changeDirectoryColor( directoryItem ); } );
  menu->addAction( actionSetIconColor );
  if ( directoryItem->iconColor().isValid() )
  {
    QAction *actionClearIconColor = new QAction( tr( "Clear Custom Color" ), menu );
    connect( actionClearIconColor, &QAction::triggered, this, [this, directoryItem] { clearDirectoryColor( directoryItem ); } );
    menu->addAction( actionClearIconColor );
  }

  QMenu *scanningMenu = new QMenu( tr( "Scanning" ), menu );

  QAction *monitorAction = new QAction( tr( "Monitor for Changes" ), scanningMenu );
  connect( monitorAction, &QAction::triggered, this, [this, directoryItem] { toggleMonitor( directoryItem ); } );
  monitorAction->setCheckable( true );
  monitorAction->setChecked( directoryItem->isMonitored() );
  scanningMenu->addAction( monitorAction );

  QAction *fastScanAction = new QAction( tr( "Fast Scan this Directory" ), scanningMenu );
  connect( fastScanAction, &QAction::triggered, this, [this, directoryItem] { toggleFastScan( directoryItem ); } );
  fastScanAction->setCheckable( true );
  fastScanAction->setChecked( QgsSettingsRegistryCore::settingsScanItemsFastScanUris->value().contains( item->path() ) );

  scanningMenu->addAction( fastScanAction );
  menu->addMenu( scanningMenu );

  menu->addSeparator();

  QAction *openFolder = new QAction( QgsApplication::getThemeIcon( u"mIconFolder.svg"_s ), tr( "Open Directory" ), menu );
  connect( openFolder, &QAction::triggered, this, [directoryItem] { QDesktopServices::openUrl( QUrl::fromLocalFile( directoryItem->dirPath() ) ); } );
  menu->addAction( openFolder );

  if ( QgsGui::nativePlatformInterface()->capabilities() & QgsNative::Capability::NativeOpenTerminalAtPath )
  {
    QAction *openTerminal = new QAction( QgsApplication::getThemeIcon( u"mActionTerminal.svg"_s ), tr( "Open in Terminal…" ), menu );
    connect( openTerminal, &QAction::triggered, this, [directoryItem] { QgsGui::nativePlatformInterface()->openTerminalAtPath( directoryItem->dirPath() ); } );
    menu->addAction( openTerminal );
    menu->addSeparator();
  }

  QAction *propertiesAction = new QAction( tr( "Properties…" ), menu );
  connect( propertiesAction, &QAction::triggered, this, [this, directoryItem, context] { showProperties( directoryItem, context ); } );
  menu->addAction( propertiesAction );

  if ( QgsGui::nativePlatformInterface()->capabilities() & QgsNative::Capability::NativeFilePropertiesDialog )
  {
    if ( QgsDirectoryItem *dirItem = qobject_cast<QgsDirectoryItem *>( item ) )
    {
      QAction *action = menu->addAction( tr( "Directory Properties…" ) );
      connect( action, &QAction::triggered, dirItem, [dirItem] { QgsGui::nativePlatformInterface()->showFileProperties( dirItem->dirPath() ); } );
    }
  }
}

bool QgsAppDirectoryItemGuiProvider::acceptDrop( QgsDataItem *item, QgsDataItemGuiContext )
{
  return qobject_cast<QgsDirectoryItem *>( item );
}

bool QgsAppDirectoryItemGuiProvider::handleDrop( QgsDataItem *item, QgsDataItemGuiContext context, const QMimeData *data, Qt::DropAction )
{
  QgsDirectoryItem *directoryItem = qobject_cast<QgsDirectoryItem *>( item );
  if ( !directoryItem || !QgsMimeDataUtils::isUriList( data ) )
    return false;

  // only layers dragged from the layer tree of this QGIS instance are handled
  QStringList layerIds;
  QList<QPointer<QgsMapLayer>> layers;
  const QgsMimeDataUtils::UriList uris = QgsMimeDataUtils::decodeUriList( data );
  for ( const QgsMimeDataUtils::Uri &uri : uris )
  {
    if ( uri.layerId.isEmpty() || layerIds.contains( uri.layerId ) || !QgsMimeDataUtils::hasOriginatedFromCurrentAppInstance( uri ) )
      continue;

    if ( QgsMapLayer *layer = QgsProject::instance()->mapLayer( uri.layerId ) )
    {
      layerIds << uri.layerId;
      layers << layer;
    }
  }
  if ( layers.isEmpty() )
    return false;

  // handle the drop after the drag and drop operation has finished, so that dialogs
  // and tasks are not started while the drag is still in progress (see QgisApp::dropEvent)
  QTimer::singleShot( 0, this, [this, layers, directoryItem = QPointer<QgsDirectoryItem>( directoryItem ), context] {
    if ( directoryItem )
      saveLayersToDirectory( layers, directoryItem, context );
  } );
  return true;
}

void QgsAppDirectoryItemGuiProvider::saveLayersToDirectory( const QList<QPointer<QgsMapLayer>> &layers, QgsDirectoryItem *item, QgsDataItemGuiContext context )
{
  const QString title = tr( "Save Layers to Directory" );
  const QString directory = item->dirPath();

  QList<QgsMapLayer *> validLayers;
  for ( const QPointer<QgsMapLayer> &layer : layers )
  {
    if ( layer )
      validLayers << layer;
  }
  if ( validLayers.isEmpty() )
    return;

  // a single layer uses the regular "Save As" dialog, with the output preset to the directory
  if ( validLayers.size() == 1 )
  {
    bool isSupported = false;

    QgisApp::instance()->saveAsFile( validLayers.at( 0 ), false, false, directory, isSupported );

    if ( !isSupported )
    {
      notify( title, tr( "Layer “%1” cannot be saved: layer type not supported." ).arg( validLayers.at( 0 )->name() ), context, Qgis::MessageLevel::Warning );
    }

    return;
  }

  // several layers are exported without a dialog: one file per layer, using the layer name as file name
  // If the users wants to export several layers to just one geopackage, there are alternatives
  struct ExportToDirectorySummary
  {
      int pending = 0;
      int exported = 0;
      QStringList problems;
  };
  auto summary = std::make_shared<ExportToDirectorySummary>();
  const QPointer<QgsDirectoryItem> itemPointer( item );

  auto reportSummary = [summary, itemPointer, context, title, directory] {
    // re-reads the folder's contents and updates its children in the browser tree
    // only for users on network drives of if the user turned off "Monitor for Changes"
    if ( itemPointer && !itemPointer->isMonitored() )
      itemPointer->refresh();

    if ( summary->exported > 0 )
      notify( title, tr( "%n layer(s) saved to “%1”.", nullptr, summary->exported ).arg( QDir::toNativeSeparators( directory ) ), context, Qgis::MessageLevel::Success );

    if ( !summary->problems.isEmpty() )
    {
      QgsMessageOutput *output = QgsMessageOutput::createMessageOutput();
      output->setTitle( title );
      output->setMessage( tr( "Some layers were not saved:\n\n" ) + summary->problems.join( '\n' ), Qgis::StringFormat::PlainText );
      output->showMessage();
    }
  };

  auto exportFinished = [summary, reportSummary]( const QString &problem ) {
    if ( !problem.isEmpty() )
      summary->problems << problem;
    else
      summary->exported++;

    if ( --summary->pending == 0 )
      reportSummary();
  };

  // layers with the same name in this drop don't collide
  QSet<QString> reservedPaths;
  auto outputPath = [&reservedPaths, &directory]( const QgsMapLayer *layer, const QString &extension ) {
    QString baseName = QgsFileUtils::stringToSafeFilename( layer->name() ).trimmed();
    if ( baseName.isEmpty() )
      baseName = u"layer"_s;

    const QDir dir( directory );
    QString path = dir.filePath( u"%1.%2"_s.arg( baseName, extension ) );
    for ( int i = 2; QFileInfo::exists( path ) || reservedPaths.contains( path ); ++i )
      path = dir.filePath( u"%1_%2.%3"_s.arg( baseName ).arg( i ).arg( extension ) );
    reservedPaths.insert( path );
    return path;
  };

  QList<QgsTask *> tasks;
  for ( QgsMapLayer *layer : std::as_const( validLayers ) )
  {
    const QString layerName = layer->name();
    switch ( layer->type() )
    {
      case Qgis::LayerType::Vector:
      {
        QgsVectorLayer *vectorLayer = qobject_cast<QgsVectorLayer *>( layer );

        QgsVectorFileWriter::SaveVectorOptions options;
        options.driverName = u"GPKG"_s;
        options.layerName = QgsMapLayerUtils::launderLayerName( layerName );
        options.fileEncoding = u"UTF-8"_s;
        options.layerMetadata = vectorLayer->metadata();

        QgsFeatureSink::SinkFlags sinkFlags;
        if ( vectorLayer->customProperty( u"OnConvertFormatRegeneratePrimaryKey"_s ).toBool() )
          sinkFlags.setFlag( QgsFeatureSink::RegeneratePrimaryKey, true );

        QgsVectorFileWriterTask *task = new QgsVectorFileWriterTask( vectorLayer, outputPath( layer, u"gpkg"_s ), options, sinkFlags );
        connect( task, &QgsVectorFileWriterTask::completed, this, [exportFinished] { exportFinished( QString() ); } );
        connect( task, &QgsVectorFileWriterTask::errorOccurred, this, [exportFinished, layerName]( int, const QString &errorMessage ) {
          exportFinished( tr( "%1: %2" ).arg( layerName, errorMessage.isEmpty() ? tr( "export failed" ) : errorMessage ) );
        } );
        tasks << task;
        break;
      }

      case Qgis::LayerType::Raster:
      {
        QgsRasterLayer *rasterLayer = qobject_cast<QgsRasterLayer *>( layer );
        QgsRasterDataProvider *provider = rasterLayer->dataProvider();
        // web services (WMS, XYZ, etc) don't have a known raster size
        // we could export them as vrt, but are skipped
        if ( !provider || !( provider->capabilities() & Qgis::RasterInterfaceCapability::Size ) )
        {
          summary->problems << tr( "%1: raster has no fixed size, use “Export → Save As…” instead" ).arg( layerName );
          break;
        }

        auto pipe = std::make_unique<QgsRasterPipe>();
        if ( !pipe->set( provider->clone() ) )
        {
          summary->problems << tr( "%1: cannot read raster data" ).arg( layerName );
          break;
        }

        QgsRasterFileWriter writer( outputPath( layer, u"tif"_s ) );
        writer.setOutputFormat( u"GTiff"_s );

        QgsRasterFileWriterTask *task
          = new QgsRasterFileWriterTask( writer, pipe.release(), provider->xSize(), provider->ySize(), provider->extent(), rasterLayer->crs(), QgsProject::instance()->transformContext() );
        connect( task, &QgsRasterFileWriterTask::writeComplete, this, [exportFinished] { exportFinished( QString() ); } );
        connect( task, qOverload<int, const QString &>( &QgsRasterFileWriterTask::errorOccurred ), this, [exportFinished, layerName]( int, const QString &errorMessage ) {
          exportFinished( tr( "%1: %2" ).arg( layerName, errorMessage.isEmpty() ? tr( "export failed" ) : errorMessage ) );
        } );
        tasks << task;
        break;
      }

      case Qgis::LayerType::PointCloud:
      {
        // probably not necessary, because if LAZ is not supported, there are no LAZ layers on the tree
        if ( !QgsPointCloudLayerExporter::supportedFormats().contains( QgsPointCloudLayerExporter::ExportFormat::Las ) )
        {
          summary->problems << tr( "%1: LAZ export is not available in this build" ).arg( layerName );
          break;
        }

        QgsPointCloudLayer *pointCloudLayer = qobject_cast<QgsPointCloudLayer *>( layer );
        QgsPointCloudLayerExporter *exporter = new QgsPointCloudLayerExporter( pointCloudLayer );
        exporter->setFormat( QgsPointCloudLayerExporter::ExportFormat::Las );
        exporter->setFileName( outputPath( layer, u"laz"_s ) );
        exporter->prepareExport();

        QgsPointCloudLayerExporterTask *task = new QgsPointCloudLayerExporterTask( exporter );
        connect( task, &QgsPointCloudLayerExporterTask::exportComplete, this, [exportFinished, exporter, layerName] {
          if ( QgsFeedback *feedback = exporter->feedback(); feedback && feedback->isCanceled() )
            exportFinished( tr( "%1: export canceled" ).arg( layerName ) );
          else if ( const QString error = exporter->lastError(); !error.isEmpty() )
            exportFinished( tr( "%1: %2" ).arg( layerName, error ) );
          else
            exportFinished( QString() );
        } );
        tasks << task;
        break;
      }

      case Qgis::LayerType::Mesh:
      case Qgis::LayerType::VectorTile:
      case Qgis::LayerType::Plugin:
      case Qgis::LayerType::Annotation:
      case Qgis::LayerType::Group:
      case Qgis::LayerType::TiledScene:
        summary->problems << tr( "%1: layer type does not support export to folder" ).arg( layerName );
        break;
    }
  }

  if ( tasks.isEmpty() )
  {
    reportSummary();
  }
  else
  {
    summary->pending = tasks.size();
    for ( QgsTask *task : std::as_const( tasks ) )
      QgsApplication::taskManager()->addTask( task );
  }
}

void QgsAppDirectoryItemGuiProvider::addFavorite( QgsDirectoryItem *item )
{
  if ( !item )
    return;

  QgisApp::instance()->browserModel()->addFavoriteDirectory( item->dirPath() );
}

void QgsAppDirectoryItemGuiProvider::removeFavorite( QgsFavoriteItem *favorite )
{
  QgisApp::instance()->browserModel()->removeFavorite( favorite );
}

void QgsAppDirectoryItemGuiProvider::renameFavorite( QgsFavoriteItem *favorite )
{
  QgsNewNameDialog dlg( tr( "favorite “%1”" ).arg( favorite->name() ), favorite->name() );
  dlg.setWindowTitle( tr( "Rename Favorite" ) );
  if ( dlg.exec() != QDialog::Accepted || dlg.name() == favorite->name() )
    return;

  favorite->rename( dlg.name() );
}

void QgsAppDirectoryItemGuiProvider::changeDirectoryColor( QgsDirectoryItem *item )
{
  const QColor oldColor = item->iconColor();

  const QColor color = QgsColorDialog::getColor( oldColor, QgisApp::instance(), tr( "Set Color" ), true );
  if ( !color.isValid() )
    return;

  // store new color for directory
  QgsDirectoryItem::setCustomColor( item->dirPath(), color );
  // and update item's color immediately
  item->setIconColor( color );
}

void QgsAppDirectoryItemGuiProvider::clearDirectoryColor( QgsDirectoryItem *item )
{
  QgsDirectoryItem::setCustomColor( item->dirPath(), QColor() );
  // and update item's color immediately
  item->setIconColor( QColor() );
}

void QgsAppDirectoryItemGuiProvider::hideDirectory( QgsDirectoryItem *item )
{
  if ( !item )
    return;

  QgisApp::instance()->browserModel()->hidePath( item );
}

void QgsAppDirectoryItemGuiProvider::toggleFastScan( QgsDirectoryItem *item )
{
  QStringList fastScanDirs = QgsSettingsRegistryCore::settingsScanItemsFastScanUris->value();
  int idx = fastScanDirs.indexOf( item->path() );
  if ( idx != -1 )
  {
    fastScanDirs.removeAt( idx );
  }
  else
  {
    fastScanDirs << item->path();
  }
  QgsSettingsRegistryCore::settingsScanItemsFastScanUris->setValue( fastScanDirs );
}

void QgsAppDirectoryItemGuiProvider::toggleMonitor( QgsDirectoryItem *item )
{
  if ( item->isMonitored() )
    item->setMonitoring( Qgis::BrowserDirectoryMonitoring::NeverMonitor );
  else
    item->setMonitoring( Qgis::BrowserDirectoryMonitoring::AlwaysMonitor );
}

void QgsAppDirectoryItemGuiProvider::showProperties( QgsDirectoryItem *item, QgsDataItemGuiContext context )
{
  if ( !item )
    return;

  QgsBrowserPropertiesDialog *dialog = new QgsBrowserPropertiesDialog( u"browser"_s, QgisApp::instance() );
  dialog->setAttribute( Qt::WA_DeleteOnClose );

  dialog->setItem( item, context );
  dialog->show();
}


//
// QgsAppFileItemGuiProvider
//

QString QgsAppFileItemGuiProvider::name()
{
  return u"file_items"_s;
}

void QgsAppFileItemGuiProvider::populateContextMenu( QgsDataItem *item, QMenu *menu, const QList<QgsDataItem *> &selectedItems, QgsDataItemGuiContext context )
{
  QAction *openDataSourceManagerAction = nullptr;
  if ( const auto layerItem = qobject_cast<QgsLayerItem *>( item ) )
  {
    const QList<QgsSourceSelectProvider *> sourceSelectProviders { QgsGui::sourceSelectProviderRegistry()->providersByKey( layerItem->providerKey() ) };
    if ( !sourceSelectProviders.isEmpty() && sourceSelectProviders.first()->capabilities().testFlag( QgsSourceSelectProvider::Capability::ConfigureFromUri ) )
    {
      openDataSourceManagerAction = new QAction( tr( "Open with Data Source Manager…" ), menu );
      connect( openDataSourceManagerAction, &QAction::triggered, this, [layerItem] {
        QString pageName { layerItem->providerKey() };
        // GPKG special handling
        if ( qobject_cast<QgsGeoPackageVectorLayerItem *>( layerItem ) )
        {
          pageName = u"GeoPackage"_s;
        }
        QgisApp::instance()->dataSourceManager( pageName, layerItem->uri() );
      } );
    }
  }
  else if ( const auto collectionItem = qobject_cast<QgsFileDataCollectionItem *>( item ) )
  {
    QSet<QString> providerKeys;
    const QList<QgsProviderSublayerDetails> sublayers { collectionItem->sublayers() };
    for ( const auto &sublayer : std::as_const( sublayers ) )
    {
      providerKeys.insert( sublayer.providerKey() );
    }

    if ( providerKeys.count() == 1 )
    {
      const QgsProviderSublayerDetails &sublayer { sublayers.first() };
      openDataSourceManagerAction = new QAction( tr( "Open with Data Source Manager…" ), menu );
      connect( openDataSourceManagerAction, &QAction::triggered, this, [sublayer] {
        QString pageName { sublayer.providerKey() };
        // GPKG special handling
        if ( sublayer.driverName() == "GeoPackage"_L1 )
        {
          pageName = u"GeoPackage"_s;
        }
        else if ( sublayer.driverName() == "SQLite"_L1 )
        {
          pageName = u"Spatialite"_s;
        }
        QgisApp::instance()->dataSourceManager( pageName, sublayer.uri() );
      } );
    }
  }

  if ( openDataSourceManagerAction )
  {
    menu->addAction( openDataSourceManagerAction );
    menu->addSeparator();
  }

  if ( item->capabilities2() & Qgis::BrowserItemCapability::ItemRepresentsFile )
  {
    // Check for certain file items
    const QString filename = item->path();
    const QFileInfo fi( filename );
    if ( !filename.isEmpty() )
    {
      const static QList<std::pair<QString, QString>> sStandardFileTypes = {
        { u"pdf"_s, QObject::tr( "Document" ) },
        { u"xls"_s, QObject::tr( "Spreadsheet" ) },
        { u"xlsx"_s, QObject::tr( "Spreadsheet" ) },
        { u"ods"_s, QObject::tr( "Spreadsheet" ) },
        { u"csv"_s, QObject::tr( "CSV File" ) },
        { u"txt"_s, QObject::tr( "Text File" ) },
        { u"png"_s, QObject::tr( "PNG Image" ) },
        { u"jpg"_s, QObject::tr( "JPEG Image" ) },
        { u"jpeg"_s, QObject::tr( "JPEG Image" ) },
        { u"tif"_s, QObject::tr( "TIFF Image" ) },
        { u"tiff"_s, QObject::tr( "TIFF Image" ) },
        { u"svg"_s, QObject::tr( "SVG File" ) }
      };
      for ( const auto &it : sStandardFileTypes )
      {
        const QString ext = it.first;
        const QString name = it.second;
        if ( fi.suffix().compare( ext, Qt::CaseInsensitive ) == 0 )
        {
          QAction *viewAction = new QAction( tr( "Open %1 Externally…" ).arg( name ), menu );
          connect( viewAction, &QAction::triggered, this, [filename] { QDesktopServices::openUrl( QUrl::fromLocalFile( filename ) ); } );

          // we want this action to be at the top
          QAction *beforeAction = menu->actions().value( 0 );
          if ( beforeAction )
          {
            menu->insertAction( beforeAction, viewAction );
            menu->insertSeparator( beforeAction );
          }
          else
          {
            menu->addAction( viewAction );
            menu->addSeparator();
          }
          // will only find one!
          break;
        }
      }
    }

    if ( qobject_cast<QgsDataCollectionItem *>( item ) )
    {
      QAction *actionRefresh = new QAction( QObject::tr( "Refresh" ), menu );
      connect( actionRefresh, &QAction::triggered, item, [item] { item->refresh(); } );
      QAction *separatorAction = new QAction( menu );
      separatorAction->setSeparator( true );
      if ( !menu->actions().empty() )
      {
        menu->insertAction( menu->actions().constFirst(), separatorAction );
        menu->insertAction( menu->actions().constFirst(), actionRefresh );
      }
      else
      {
        menu->addAction( actionRefresh );
        menu->addAction( separatorAction );
      }
    }

    if ( !item->capabilities2().testFlag( Qgis::BrowserItemCapability::ReadOnly ) )
    {
      QMenu *manageFileMenu = new QMenu( tr( "Manage" ), menu );

      QStringList selectedFiles;
      QList<QPointer<QgsDataItem>> selectedParents;
      for ( QgsDataItem *selectedItem : selectedItems )
      {
        if ( selectedItem->capabilities2() & Qgis::BrowserItemCapability::ItemRepresentsFile )
        {
          selectedFiles.append( selectedItem->path() );
          selectedParents << selectedItem->parent();
        }
      }

      if ( selectedFiles.size() == 1 )
      {
        const QString renameText = tr( "Rename “%1”…" ).arg( fi.fileName() );
        QAction *renameAction = new QAction( renameText, menu );
        connect( renameAction, &QAction::triggered, this, [this, selectedFiles, context, selectedParents, menu] {
          const QString oldPath = selectedFiles.value( 0 );
          const QStringList existingNames = QFileInfo( oldPath ).dir().entryList();

          QgsNewNameDialog dlg( tr( "file" ), QFileInfo( oldPath ).fileName(), QStringList(), existingNames, Qt::CaseInsensitive, menu );
          dlg.setWindowTitle( tr( "Rename %1" ).arg( QFileInfo( oldPath ).fileName() ) );
          dlg.setHintString( tr( "Rename “%1” to" ).arg( QFileInfo( oldPath ).fileName() ) );
          dlg.setOverwriteEnabled( false );
          dlg.setConflictingNameWarning( tr( "A file with this name already exists." ) );
          if ( dlg.exec() != QDialog::Accepted || dlg.name().isEmpty() )
            return;

          QString newName = dlg.name();
          if ( QFileInfo( newName ).suffix().isEmpty() )
            newName = newName + '.' + QFileInfo( oldPath ).suffix();

          rename( oldPath, newName, context, selectedParents );
        } );
        manageFileMenu->addAction( renameAction );
      }

      const QString deleteText = selectedFiles.count() == 1 ? tr( "Delete “%1”…" ).arg( fi.fileName() ) : tr( "Delete Selected Files…" );
      QAction *deleteAction = new QAction( deleteText, menu );
      connect( deleteAction, &QAction::triggered, this, [selectedFiles, selectedParents, context] {
        // Check if the files correspond to paths in the project
        QList<QgsMapLayer *> layersList;
        for ( const QString &path : std::as_const( selectedFiles ) )
        {
          layersList << QgsProjectUtils::layersMatchingPath( QgsProject::instance(), path );
        }

        // now expand out the list of files to include all sidecar files (e.g. .aux.xml files)
        QSet<QString> allFilesWithSidecars;
        for ( const QString &file : std::as_const( selectedFiles ) )
        {
          allFilesWithSidecars.insert( file );
          allFilesWithSidecars.unite( QgsFileUtils::sidecarFilesForPath( file ) );
        }
        QStringList sortedAllFilesWithSidecars( qgis::setToList( allFilesWithSidecars ) );
        std::sort( sortedAllFilesWithSidecars.begin(), sortedAllFilesWithSidecars.end(), []( const QString &a, const QString &b ) { return a.compare( b, Qt::CaseInsensitive ) < 0; } );

        bool removeLayers = false;
        if ( layersList.empty() )
        {
          // generic warning
          QMessageBox message(
            QMessageBox::Warning,
            sortedAllFilesWithSidecars.size() > 1 ? tr( "Delete Files" ) : tr( "Delete %1" ).arg( QFileInfo( selectedFiles.at( 0 ) ).fileName() ),
            sortedAllFilesWithSidecars.size() > 1 ? tr( "Permanently delete %n file(s)?", nullptr, sortedAllFilesWithSidecars.size() )
                                                  : tr( "Permanently delete “%1”?" ).arg( QFileInfo( selectedFiles.at( 0 ) ).fileName() ),
            QMessageBox::Yes | QMessageBox::No
          );
          message.setDefaultButton( QMessageBox::No );

          if ( sortedAllFilesWithSidecars.size() > 1 )
          {
            QStringList fileNames;
            fileNames.reserve( sortedAllFilesWithSidecars.size() );
            for ( const QString &file : std::as_const( sortedAllFilesWithSidecars ) )
            {
              fileNames << QFileInfo( file ).fileName();
            }
            message.setDetailedText( tr( "The following files will be deleted:" ) + u"\n\n• %1"_s.arg( fileNames.join( u"\n• "_s ) ) );
          }

          int res = message.exec();
          if ( res == QMessageBox::No )
            return;
        }
        else
        {
          QMessageBox message(
            QMessageBox::Warning,
            sortedAllFilesWithSidecars.size() > 1 ? tr( "Delete Files" ) : tr( "Delete %1" ).arg( QFileInfo( selectedFiles.at( 0 ) ).fileName() ),
            sortedAllFilesWithSidecars.size() > 1 ? tr( "One or more selected files exist in the current project. Are you sure you want to delete these files?" )
                                                  : tr( "The file %1 exists in the current project. Are you sure you want to delete it?" ).arg( QFileInfo( selectedFiles.at( 0 ) ).fileName() ),
            QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel
          );
          message.setDefaultButton( QMessageBox::Cancel );
          message.addButton( tr( "Delete and Remove Layers" ), QMessageBox::YesRole );
          message.addButton( tr( "Delete and Retain Layers" ), QMessageBox::NoRole );

          QStringList layerNames;
          layerNames.reserve( layersList.size() );
          for ( const QgsMapLayer *layer : std::as_const( layersList ) )
          {
            layerNames << layer->name();
          }
          QString detailedText = tr( "The following layers will be affected:" ) + u"\n\n• %1"_s.arg( layerNames.join( u"\n• "_s ) );

          if ( sortedAllFilesWithSidecars.size() > 1 )
          {
            QStringList fileNames;
            fileNames.reserve( sortedAllFilesWithSidecars.size() );
            for ( const QString &file : std::as_const( sortedAllFilesWithSidecars ) )
            {
              fileNames << QFileInfo( file ).fileName();
            }
            detailedText += u"\n\n"_s + tr( "The following files will be deleted:" ) + u"\n\n• %1"_s.arg( fileNames.join( u"\n• "_s ) );
          }
          message.setDetailedText( detailedText );

          int res = message.exec();
          if ( res == QMessageBox::Cancel )
            return;

          if ( res == QMessageBox::Yes )
            removeLayers = true;
        }

        QStringList errors;
        errors.reserve( allFilesWithSidecars.size() );
        for ( const QString &path : std::as_const( allFilesWithSidecars ) )
        {
          // delete file
          const QFileInfo fi( path );
          if ( fi.isFile() )
          {
            if ( !QFile::remove( path ) )
              errors << path;
          }
          else if ( fi.isDir() )
          {
            QDir dir( path );
            if ( !dir.removeRecursively() )
              errors << path;
          }
        }

        for ( const QPointer<QgsDataItem> &parent : selectedParents )
        {
          if ( parent )
            parent->refresh();
        }

        if ( !layersList.empty() )
        {
          if ( removeLayers )
          {
            QgsProject::instance()->removeMapLayers( layersList );
            QgsProject::instance()->setDirty( true );
          }
          else
          {
            // we just update the layer source to get it to recognize that it's now broken in the UI
            for ( QgsMapLayer *layer : std::as_const( layersList ) )
            {
              layer->setDataSource( layer->source(), layer->name(), layer->providerType() );
            }
          }
        }

        if ( !errors.empty() )
        {
          if ( errors.size() == 1 )
            notify( QString(), tr( "Could not delete %1" ).arg( QFileInfo( errors.at( 0 ) ).fileName() ), context, Qgis::MessageLevel::Critical );
          else
            notify( QString(), tr( "Could not delete %n file(s)", nullptr, errors.size() ), context, Qgis::MessageLevel::Critical );
        }
      } );
      manageFileMenu->addAction( deleteAction );

      menu->addMenu( manageFileMenu );
    }

    if ( QgsGui::nativePlatformInterface()->capabilities() & QgsNative::Capability::NativeFilePropertiesDialog )
    {
      if ( QFileInfo::exists( item->path() ) )
      {
        if ( !menu->isEmpty() )
          menu->addSeparator();

        QAction *showInFilesAction = menu->addAction( tr( "Show in Files" ) );
        connect( showInFilesAction, &QAction::triggered, this, [item] { QgsGui::nativePlatformInterface()->openFileExplorerAndSelectFile( item->path() ); } );

        QAction *filePropertiesAction = menu->addAction( tr( "File Properties…" ) );
        connect( filePropertiesAction, &QAction::triggered, this, [item] { QgsGui::nativePlatformInterface()->showFileProperties( item->path() ); } );
      }
    }
  }
}

int QgsAppFileItemGuiProvider::precedenceWhenPopulatingMenus() const
{
  // we want this provider to be called last -- file items should naturally always appear at the bottom of the menu.
  return std::numeric_limits<int>::max();
}

bool QgsAppFileItemGuiProvider::rename( QgsDataItem *item, const QString &name, QgsDataItemGuiContext context )
{
  if ( !( item->capabilities2() & Qgis::BrowserItemCapability::ItemRepresentsFile ) )
    return false;

  const QString oldPath = item->path();

  QString newName = name;

  if ( QFileInfo( newName ).suffix().isEmpty() )
    newName = newName + '.' + QFileInfo( oldPath ).suffix();

  const QString newPath = QFileInfo( oldPath ).dir().filePath( newName );
  if ( newPath == oldPath )
    return false; // don't need to do anything

  const QStringList existingNames = QFileInfo( oldPath ).dir().entryList();
  if ( existingNames.contains( newName ) )
  {
    notify( QString(), tr( "Cannot rename to “%1”: A file with this name already exists" ).arg( newName ), context, Qgis::MessageLevel::Warning );
    return false;
  }

  return rename( oldPath, newName, context, { item->parent() } );
}

bool QgsAppFileItemGuiProvider::rename( const QString &oldPath, const QString &newName, QgsDataItemGuiContext context, const QList<QPointer<QgsDataItem>> &parentItems )
{
  // Check if the file corresponds to paths in the project
  const QList<QgsMapLayer *> layersList = QgsProjectUtils::layersMatchingPath( QgsProject::instance(), oldPath );

  const QString newPath = QFileInfo( oldPath ).dir().filePath( newName );

  bool updateLayers = false;
  if ( !layersList.empty() )
  {
    QMessageBox message(
      QMessageBox::Warning,
      tr( "Rename %1" ).arg( QFileInfo( oldPath ).fileName() ),
      tr( "The file %1 exists in the current project. Are you sure you want to rename it?" ).arg( QFileInfo( oldPath ).fileName() ),
      QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel
    );
    message.setDefaultButton( QMessageBox::Cancel );
    message.addButton( tr( "Rename and Update Layer Paths" ), QMessageBox::YesRole );
    message.addButton( tr( "Rename but Leave Layer Paths" ), QMessageBox::NoRole );

    QStringList layerNames;
    layerNames.reserve( layersList.size() );
    for ( const QgsMapLayer *layer : std::as_const( layersList ) )
    {
      layerNames << layer->name();
    }
    const QString detailedText = tr( "The following layers will be affected:" ) + u"\n\n• %1"_s.arg( layerNames.join( u"\n• "_s ) );
    message.setDetailedText( detailedText );

    int res = message.exec();
    if ( res == QMessageBox::Cancel )
      return false;

    if ( res == QMessageBox::Yes )
      updateLayers = true;
  }

  QString error;
  const bool result = QgsFileUtils::renameDataset( oldPath, newPath, error );

  for ( const QPointer<QgsDataItem> &parentItem : parentItems )
  {
    if ( parentItem )
      parentItem->refresh();
  }

  if ( !layersList.empty() )
  {
    if ( updateLayers )
    {
      QgsProjectUtils::updateLayerPath( QgsProject::instance(), oldPath, newPath );
      QgsProject::instance()->setDirty( true );
    }
    else
    {
      // we just update the layer source to get it to recognize that it's now broken in the UI
      for ( QgsMapLayer *layer : std::as_const( layersList ) )
      {
        layer->setDataSource( layer->source(), layer->name(), layer->providerType() );
      }
    }
  }

  if ( !result )
  {
    notify( QString(), error, context, Qgis::MessageLevel::Critical );
  }

  return true;
}

//
// QgsProjectHomeItemGuiProvider
//

QString QgsProjectHomeItemGuiProvider::name()
{
  return u"project_home_item"_s;
}

void QgsProjectHomeItemGuiProvider::populateContextMenu( QgsDataItem *item, QMenu *menu, const QList<QgsDataItem *> &, QgsDataItemGuiContext )
{
  if ( !qobject_cast<QgsProjectHomeItem *>( item ) )
    return;

  if ( !menu->actions().empty() )
    menu->insertSeparator( menu->actions().at( 0 ) );

  QAction *setHome = new QAction( tr( "Set Project Home…" ), menu );
  connect( setHome, &QAction::triggered, this, [] {
    QString oldHome = QgsProject::instance()->homePath();
    QString newPath = QFileDialog::getExistingDirectory( QgisApp::instance(), tr( "Select Project Home Directory" ), oldHome );
    if ( !newPath.isEmpty() )
    {
      QgsProject::instance()->setPresetHomePath( newPath );
    }
  } );

  // ensure item is the first one shown
  if ( !menu->actions().empty() )
    menu->insertAction( menu->actions().at( 0 ), setHome );
  else
    menu->addAction( setHome );
}

//
// QgsFavoritesItemGuiProvider
//

QString QgsFavoritesItemGuiProvider::name()
{
  return u"favorites_item"_s;
}

void QgsFavoritesItemGuiProvider::populateContextMenu( QgsDataItem *item, QMenu *menu, const QList<QgsDataItem *> &, QgsDataItemGuiContext )
{
  if ( item->type() != Qgis::BrowserItemType::Favorites )
    return;

  QAction *addAction = new QAction( tr( "Add a Directory…" ), menu );
  connect( addAction, &QAction::triggered, this, [] {
    QString directory = QFileDialog::getExistingDirectory( QgisApp::instance(), tr( "Add Directory to Favorites" ) );
    if ( !directory.isEmpty() )
    {
      QgisApp::instance()->browserModel()->addFavoriteDirectory( directory );
    }
  } );
  menu->addAction( addAction );
}

//
// QgsLayerItemGuiProvider
//

QString QgsLayerItemGuiProvider::name()
{
  return u"layer_item"_s;
}

void QgsLayerItemGuiProvider::populateContextMenu( QgsDataItem *item, QMenu *menu, const QList<QgsDataItem *> &selectedItems, QgsDataItemGuiContext context )
{
  if ( item->type() != Qgis::BrowserItemType::Layer )
    return;

  QgsLayerItem *layerItem = qobject_cast<QgsLayerItem *>( item );
  if ( layerItem && ( layerItem->mapLayerType() == Qgis::LayerType::Vector || layerItem->mapLayerType() == Qgis::LayerType::Raster ) )
  {
    QMenu *exportMenu = new QMenu( tr( "Export Layer" ), menu );

    // if there's a "Manage" menu, we want this to come just before it
    QAction *beforeAction = nullptr;
    QList<QAction *> actions = menu->actions();
    for ( QAction *action : std::as_const( actions ) )
    {
      if ( action->text() == tr( "Manage" ) )
      {
        beforeAction = action;
        break;
      }
    }
    if ( beforeAction )
      menu->insertMenu( beforeAction, exportMenu );
    else
      menu->addMenu( exportMenu );

    QAction *toFileAction = new QAction( tr( "To File…" ), exportMenu );
    exportMenu->addAction( toFileAction );
    connect( toFileAction, &QAction::triggered, layerItem, [layerItem] {
      switch ( layerItem->mapLayerType() )
      {
        case Qgis::LayerType::Vector:
        {
          const QgsVectorLayer::LayerOptions options { QgsProject::instance()->transformContext() };
          auto layer = std::make_unique<QgsVectorLayer>( layerItem->uri(), layerItem->name(), layerItem->providerKey(), options );
          if ( layer && layer->isValid() )
          {
            QgisApp::instance()->saveAsFile( layer.get(), false, false );
          }
          break;
        }

        case Qgis::LayerType::Raster:
        {
          auto layer = std::make_unique<QgsRasterLayer>( layerItem->uri(), layerItem->name(), layerItem->providerKey() );
          if ( layer && layer->isValid() )
          {
            QgisApp::instance()->saveAsFile( layer.get(), false, false );
          }
          break;
        }

        case Qgis::LayerType::Plugin:
        case Qgis::LayerType::Annotation:
        case Qgis::LayerType::Mesh:
        case Qgis::LayerType::VectorTile:
        case Qgis::LayerType::PointCloud:
        case Qgis::LayerType::Group:
        case Qgis::LayerType::TiledScene:
          break;
      }
    } );
  }

  if ( item->capabilities2() & Qgis::BrowserItemCapability::Delete )
  {
    QStringList selectedDeletableItemPaths;
    for ( QgsDataItem *selectedItem : selectedItems )
    {
      if ( qobject_cast<QgsLayerItem *>( selectedItem ) && ( selectedItem->capabilities2() & Qgis::BrowserItemCapability::Delete ) )
        selectedDeletableItemPaths.append( qobject_cast<QgsLayerItem *>( selectedItem )->uri() );
    }

    const QString deleteText = selectedDeletableItemPaths.count() == 1 ? tr( "Delete Layer “%1”…" ).arg( layerItem->name() ) : tr( "Delete Selected Layers…" );
    QAction *deleteAction = new QAction( deleteText, menu );
    connect( deleteAction, &QAction::triggered, this, [this, selectedDeletableItemPaths, context] { deleteLayers( selectedDeletableItemPaths, context ); } );

    QgsDataItemGuiProviderUtils::addToSubMenu( menu, deleteAction, tr( "Manage" ) );
  }

  if ( !menu->isEmpty() )
    menu->addSeparator();

  QList<QgsLayerItem::LayerUriWithDetails> layerUrisWithDetails;
  if ( selectedItems.count() == 1 )
  {
    if ( QgsLayerItem *layerItem = qobject_cast<QgsLayerItem *>( selectedItems.at( 0 ) ) )
    {
      layerUrisWithDetails = layerItem->layerUrisWithDetails();
    }
  }

  if ( !layerUrisWithDetails.isEmpty() )
  {
    for ( const QgsLayerItem::LayerUriWithDetails &uri : std::as_const( layerUrisWithDetails ) )
    {
      const QString addText = tr( "Add %1 to Project" ).arg( uri.userFriendlyDescription );
      QAction *addAction = new QAction( addText, menu );
      connect( addAction, &QAction::triggered, this, [uri] { QgisApp::instance()->handleDropUriList( { uri.uri } ); } );
      menu->addAction( addAction );
    }
  }
  else
  {
    const QString addText = selectedItems.count() == 1 ? tr( "Add Layer to Project" ) : tr( "Add Selected Layers to Project" );
    QAction *addAction = new QAction( addText, menu );
    connect( addAction, &QAction::triggered, this, [this, selectedItems] { addLayersFromItems( selectedItems ); } );
    menu->addAction( addAction );
  }

  for ( QAction *action : menu->actions() )
  {
    const QString insertAfter = action->property( "insertAfter" ).toString();
    if ( !insertAfter.isEmpty() && insertAfter == "addLayerToProject" )
    {
      // temporarily unset the parent -- we don't want the action to be deleted automatically if it was parented to the menu
      QObject *prevParent = action->parent();
      action->setParent( nullptr );

      menu->removeAction( action );
      menu->addAction( action );

      action->setParent( prevParent );
    }
  }

  QAction *propertiesAction = new QAction( tr( "Layer Properties…" ), menu );
  connect( propertiesAction, &QAction::triggered, this, [this, layerItem, context] { showPropertiesForItem( layerItem, context ); } );
  menu->addAction( propertiesAction );
}

int QgsLayerItemGuiProvider::precedenceWhenPopulatingMenus() const
{
  // we want this provider to be called second last (last place is reserved for QgsAppFileItemGuiProvider)
  return std::numeric_limits<int>::max() - 1;
}

bool QgsLayerItemGuiProvider::handleDoubleClick( QgsDataItem *item, QgsDataItemGuiContext )
{
  if ( !item )
    return false;

  if ( QgsLayerItem *layerItem = qobject_cast<QgsLayerItem *>( item ) )
  {
    const QgsMimeDataUtils::UriList layerUriList = layerItem->mimeUris();
    QgisApp::instance()->handleDropUriList( layerUriList );
    return true;
  }
  return false;
}

void QgsLayerItemGuiProvider::addLayersFromItems( const QList<QgsDataItem *> &items )
{
  QgsTemporaryCursorOverride cursor( Qt::WaitCursor );

  // If any of the layer items are QGIS we just open and exit the loop
  // TODO - maybe this logic is wrong?
  for ( const QgsDataItem *item : items )
  {
    if ( item && item->type() == Qgis::BrowserItemType::Project )
    {
      if ( const QgsProjectItem *projectItem = qobject_cast<const QgsProjectItem *>( item ) )
        QgisApp::instance()->openProject( projectItem->path() );

      return;
    }
  }

  QgsMimeDataUtils::UriList layerUriList;
  layerUriList.reserve( items.size() );
  // add items in reverse order so they are in correct order in the layers dock
  for ( int i = items.size() - 1; i >= 0; i-- )
  {
    QgsDataItem *item = items.at( i );
    if ( item && item->type() == Qgis::BrowserItemType::Layer )
    {
      if ( QgsLayerItem *layerItem = qobject_cast<QgsLayerItem *>( item ) )
        layerUriList.append( layerItem->mimeUris() );
    }
  }
  if ( !layerUriList.isEmpty() )
    QgisApp::instance()->handleDropUriList( layerUriList );
}

void QgsLayerItemGuiProvider::deleteLayers( const QStringList &itemPaths, QgsDataItemGuiContext context )
{
  for ( const QString &itemPath : itemPaths )
  {
    //get the item from browserModel by its path
    QgsLayerItem *item = qobject_cast<QgsLayerItem *>( QgisApp::instance()->browserModel()->dataItem( QgisApp::instance()->browserModel()->findUri( itemPath ) ) );
    if ( !item )
    {
      QgsMessageLog::logMessage( tr( "Item with path %1 no longer exists." ).arg( itemPath ) );
      return;
    }

    // first try to use the new API - through QgsDataItemGuiProvider. If that fails, try to use the legacy API...
    bool usedNewApi = false;
    const QList<QgsDataItemGuiProvider *> providers = QgsGui::dataItemGuiProviderRegistry()->providers();
    for ( QgsDataItemGuiProvider *provider : providers )
    {
      if ( provider->deleteLayer( item, context ) )
      {
        usedNewApi = true;
        break;
      }
    }

    if ( !usedNewApi )
    {
      Q_NOWARN_DEPRECATED_PUSH
      bool res = item->deleteLayer();
      Q_NOWARN_DEPRECATED_POP

      if ( !res )
        notify( tr( "Delete Layer" ), tr( "Item Layer %1 cannot be deleted." ).arg( item->name() ), context, Qgis::MessageLevel::Warning );
    }
  }
}

void QgsLayerItemGuiProvider::showPropertiesForItem( QgsLayerItem *item, QgsDataItemGuiContext context )
{
  if ( !item )
    return;

  QgsBrowserPropertiesDialog *dialog = new QgsBrowserPropertiesDialog( u"browser"_s, QgisApp::instance() );
  dialog->setAttribute( Qt::WA_DeleteOnClose );
  dialog->setItem( item, context );
  dialog->show();
}

//
// QgsProjectItemGuiProvider
//

QString QgsProjectItemGuiProvider::name()
{
  return u"project_items"_s;
}

void QgsProjectItemGuiProvider::populateContextMenu( QgsDataItem *item, QMenu *menu, const QList<QgsDataItem *> &, QgsDataItemGuiContext context )
{
  if ( !item || item->type() != Qgis::BrowserItemType::Project )
    return;

  if ( QgsProjectItem *projectItem = qobject_cast<QgsProjectItem *>( item ) )
  {
    QAction *openAction = new QAction( tr( "Open Project" ), menu );
    const QString projectPath = projectItem->path();
    connect( openAction, &QAction::triggered, this, [projectPath] { QgisApp::instance()->openProject( projectPath ); } );
    menu->addAction( openAction );

    QAction *extractAction = new QAction( tr( "Extract Symbols…" ), menu );
    connect( extractAction, &QAction::triggered, this, [projectPath, context] {
      QgsStyle style;
      style.createMemoryDatabase();

      QgsSaveToStyleVisitor visitor( &style );

      QgsProject p( nullptr, Qgis::ProjectCapabilities() );
      QgsTemporaryCursorOverride override( Qt::WaitCursor );
      if ( p.read( projectPath, Qgis::ProjectReadFlag::DontResolveLayers | Qgis::ProjectReadFlag::DontStoreOriginalStyles | Qgis::ProjectReadFlag::DontLoad3DViews ) )
      {
        p.accept( &visitor );
        override.release();
        QgsStyleManagerDialog dlg( &style, QgisApp::instance(), Qt::WindowFlags(), true );
        dlg.setFavoritesGroupVisible( false );
        dlg.setSmartGroupsVisible( false );
        QFileInfo fi( projectPath );
        dlg.setBaseStyleName( fi.baseName() );
        dlg.exec();
      }
      else if ( context.messageBar() )
      {
        context.messageBar()->pushWarning( tr( "Extract Symbols" ), tr( "Could not read project file" ) );
      }
    } );
    menu->addAction( extractAction );
  }
}

bool QgsProjectItemGuiProvider::handleDoubleClick( QgsDataItem *item, QgsDataItemGuiContext )
{
  if ( !item || item->type() != Qgis::BrowserItemType::Project )
    return false;

  if ( QgsProjectItem *projectItem = qobject_cast<QgsProjectItem *>( item ) )
  {
    QgisApp::instance()->openProject( projectItem->path() );
    return true;
  }
  else
  {
    return false;
  }
}

QString QgsFieldsItemGuiProvider::name()
{
  return u"fields_item"_s;
}

void QgsFieldsItemGuiProvider::populateContextMenu( QgsDataItem *item, QMenu *menu, const QList<QgsDataItem *> &selectedItems, QgsDataItemGuiContext context )
{
  Q_UNUSED( selectedItems )

  if ( !item || item->type() != Qgis::BrowserItemType::Fields )
    return;


  if ( QgsFieldsItem *fieldsItem = qobject_cast<QgsFieldsItem *>( item ) )
  {
    QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( fieldsItem->providerKey() ) };
    if ( md )
    {
      std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( fieldsItem->connectionUri(), {} ) ) };
      // Check if it is supported
      if ( conn && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::AddField ) )
      {
        QAction *addColumnAction = new QAction( tr( "Add New Field…" ), menu );
        const QSet<QString> illegalFieldNames = conn->illegalFieldNames();

        connect( addColumnAction, &QAction::triggered, fieldsItem, [md, fieldsItem, context, itemPtr = QPointer<QgsDataItem> { item }, menu, illegalFieldNames] {
          std::unique_ptr<QgsVectorLayer> layer { fieldsItem->layer() };
          if ( layer )
          {
            QgsAddAttrDialog dialog( layer.get(), menu );
            dialog.setIllegalFieldNames( illegalFieldNames );
            if ( dialog.exec() == QDialog::Accepted )
            {
              std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn2 { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( fieldsItem->connectionUri(), {} ) ) };
              try
              {
                conn2->addField( dialog.field(), fieldsItem->schema(), fieldsItem->tableName() );
                if ( itemPtr )
                  itemPtr->refresh();
              }
              catch ( const QgsProviderConnectionException &ex )
              {
                notify( tr( "New Field" ), tr( "Failed to add the new field to '%1': %2" ).arg( fieldsItem->tableName(), ex.what() ), context, Qgis::MessageLevel::Critical );
              }
            }
          }
          else
          {
            notify( tr( "New Field" ), tr( "Failed to load layer '%1'. Check application logs and user permissions." ).arg( fieldsItem->tableName() ), context, Qgis::MessageLevel::Critical );
          }
        } );
        menu->addAction( addColumnAction );
      }
    }
  }
}

QWidget *QgsFieldsItemGuiProvider::createParamWidget( QgsDataItem *item, QgsDataItemGuiContext )
{
  if ( QgsFieldsItem *fieldsItem = qobject_cast<QgsFieldsItem *>( item ) )
  {
    return new QgsFieldsDetailsWidget( nullptr, fieldsItem->providerKey(), fieldsItem->connectionUri(), fieldsItem->schema(), fieldsItem->tableName() );
  }
  else
  {
    return nullptr;
  }
}

QString QgsFieldItemGuiProvider::name()
{
  return u"field_item"_s;
}

void QgsFieldItemGuiProvider::populateContextMenu( QgsDataItem *item, QMenu *menu, const QList<QgsDataItem *> &selectedItems, QgsDataItemGuiContext context )
{
  Q_UNUSED( selectedItems )

  if ( !item || item->type() != Qgis::BrowserItemType::Field )
    return;

  if ( QgsFieldItem *fieldItem = qobject_cast<QgsFieldItem *>( item ) )
  {
    // Retrieve the connection from the parent
    QPointer<QgsFieldsItem> fieldsItem { qobject_cast<QgsFieldsItem *>( fieldItem->parent() ) };
    if ( fieldsItem )
    {
      const QString connectionUri = fieldsItem->connectionUri();
      const QString providerKey = fieldsItem->providerKey();
      const QString schema = fieldsItem->schema();
      const QString tableName = fieldsItem->tableName();
      const QString fieldName = fieldItem->field().name();
      const QString domainName = fieldItem->field().constraints().domainName();
      const QString alias = fieldItem->field().alias();
      const QString comment = fieldItem->field().comment();

      // Check if it is supported
      QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( providerKey ) };
      if ( md )
      {
        std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, {} ) ) };

        if ( conn
             && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::SetFieldDomain )
             && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::ListFieldDomains ) )
        {
          const QStringList domains = conn->fieldDomainNames();
          if ( !domains.isEmpty() )
          {
            QMenu *setFieldDomainMenu = new QMenu( tr( "Set Field Domain" ), menu );
            menu->addMenu( setFieldDomainMenu );

            for ( const QString &domain : domains )
            {
              QAction *setDomainAction = new QAction( domain, setFieldDomainMenu );
              setFieldDomainMenu->addAction( setDomainAction );

              if ( domain == domainName )
              {
                // show current domain as checked
                setDomainAction->setCheckable( true );
                setDomainAction->setChecked( true );
              }

              connect( setDomainAction, &QAction::triggered, this, [connectionUri, providerKey, schema, tableName, fieldName, domain, context, fieldsItem] {
                if ( QMessageBox::question( nullptr, tr( "Set Field Domain" ), tr( "Set field domain for %1 to %2?" ).arg( fieldName, domain ), QMessageBox::Yes | QMessageBox::No ) == QMessageBox::Yes )
                {
                  QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( providerKey ) };
                  std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn2 { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, {} ) ) };
                  try
                  {
                    conn2->setFieldDomainName( fieldName, schema, tableName, domain );
                    if ( fieldsItem )
                      fieldsItem->refresh();
                  }
                  catch ( const QgsProviderConnectionException &ex )
                  {
                    notify( tr( "Set Field Domain" ), ex.what(), context, Qgis::MessageLevel::Critical );
                  }
                }
              } );
            }
          }
        }
        if ( !domainName.isEmpty() && conn && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::SetFieldDomain ) )
        {
          QAction *clearDomainAction = new QAction( tr( "Unset Field Domain (%1)…" ).arg( domainName ), menu );
          menu->addAction( clearDomainAction );

          connect( clearDomainAction, &QAction::triggered, this, [connectionUri, providerKey, schema, tableName, fieldName, domainName, context, fieldsItem] {
            if ( QMessageBox::question( nullptr, tr( "Unset Field Domain" ), tr( "Unset %1 field domain from %2?" ).arg( domainName, fieldName ), QMessageBox::Yes | QMessageBox::No ) == QMessageBox::Yes )
            {
              QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( providerKey ) };
              std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn2 { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, {} ) ) };
              try
              {
                conn2->setFieldDomainName( fieldName, schema, tableName, QString() );
                if ( fieldsItem )
                  fieldsItem->refresh();
              }
              catch ( const QgsProviderConnectionException &ex )
              {
                notify( tr( "Unset Field Domain" ), ex.what(), context, Qgis::MessageLevel::Critical );
              }
            }
          } );
        }

        if ( conn && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::RenameField ) )
        {
          QAction *renameFieldAction = new QAction( tr( "Rename Field…" ), menu );
          const QString itemName { item->name() };

          connect( renameFieldAction, &QAction::triggered, fieldsItem, [md, fieldsItem, itemName, providerKey, context] {
            if ( !QgsProjectUtils::layersMatchingUri( QgsProject::instance(), providerKey, fieldsItem->connectionUri() ).isEmpty() )
            {
              if ( context.messageBar() )
              {
                context.messageBar()->pushCritical( tr( "Rename Field" ), tr( "This table is open in the current QGIS project and cannot be modified" ) );
              }
              return;
            }

            const QgsFields existingFields = fieldsItem->fields();
            QStringList existingFieldNames = existingFields.names();
            existingFieldNames.removeAll( itemName );

            // Confirmation dialog
            QgsNewNameDialog dlg( tr( "field “%1”" ).arg( itemName ), itemName, {}, existingFieldNames );
            dlg.setOverwriteEnabled( false );
            dlg.setConflictingNameWarning( tr( "A field with this name already exists." ) );

            dlg.setWindowTitle( tr( "Rename Field" ) );
            if ( dlg.exec() != QDialog::Accepted || dlg.name() == itemName )
              return;

            std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn2 { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( fieldsItem->connectionUri(), {} ) ) };
            try
            {
              conn2->renameField( fieldsItem->schema(), fieldsItem->tableName(), itemName, dlg.name() );
              fieldsItem->refresh();
            }
            catch ( const QgsProviderConnectionException &ex )
            {
              notify( tr( "Rename Field" ), tr( "Failed to rename field '%1': %2" ).arg( itemName, ex.what() ), context, Qgis::MessageLevel::Critical );
            }
          } );

          menu->addAction( renameFieldAction );
        }

        if ( conn && conn->capabilities2().testFlag( Qgis::DatabaseProviderConnectionCapability2::SetFieldAlias ) )
        {
          QAction *setAliasAction = new QAction( tr( "Set Alias…" ), menu );
          const QString itemName { item->name() };

          connect( setAliasAction, &QAction::triggered, fieldsItem, [md, fieldsItem, itemName, alias, context] {
            bool ok = false;

            const QString newAlias = QInputDialog::getText( QgisApp::instance(), tr( "Set Alias For %1" ).arg( itemName ), tr( "Alias" ), QLineEdit::Normal, alias, &ok );
            if ( ok && alias != newAlias )
            {
              std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn2 { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( fieldsItem->connectionUri(), {} ) ) };
              try
              {
                conn2->setFieldAlias( itemName, fieldsItem->schema(), fieldsItem->tableName(), newAlias );
                fieldsItem->refresh();
              }
              catch ( const QgsProviderConnectionException &ex )
              {
                notify( tr( "Set Field Alias" ), tr( "Failed to set alias for field '%1': %2" ).arg( itemName, ex.what() ), context, Qgis::MessageLevel::Critical );
              }
            }
          } );

          menu->addAction( setAliasAction );
        }

        if ( conn && conn->capabilities2().testFlag( Qgis::DatabaseProviderConnectionCapability2::SetFieldComment ) )
        {
          QAction *setCommentAction = new QAction( tr( "Set Comment…" ), menu );
          const QString itemName { item->name() };

          connect( setCommentAction, &QAction::triggered, fieldsItem, [md, fieldsItem, itemName, comment, context] {
            bool ok = false;

            const QString newComment = QgsDialog::getMultiLineText( QgisApp::instance(), tr( "Set Comment For %1" ).arg( itemName ), tr( "Comment" ), comment, &ok );
            if ( ok && comment != newComment )
            {
              std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn2 { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( fieldsItem->connectionUri(), {} ) ) };
              try
              {
                conn2->setFieldComment( itemName, fieldsItem->schema(), fieldsItem->tableName(), newComment );
                fieldsItem->refresh();
              }
              catch ( const QgsProviderConnectionException &ex )
              {
                notify( tr( "Set Field Comment" ), tr( "Failed to set comment for field '%1': %2" ).arg( itemName, ex.what() ), context, Qgis::MessageLevel::Critical );
              }
            }
          } );

          menu->addAction( setCommentAction );
        }

        // skip the geometry column, as spatial indexes are handled by the dedicated "Create Spatial Index" entry
        const bool isGeometryColumn = fieldsItem->tableProperty() && fieldsItem->tableProperty()->geometryColumn().compare( item->name(), Qt::CaseInsensitive ) == 0;

        QMap<QString, QStringList> fieldIndexes;
        bool hasIndex = false;
        if ( conn && conn->capabilities2().testFlag( Qgis::DatabaseProviderConnectionCapability2::ListIndexes ) && !isGeometryColumn )
        {
          try
          {
            const QList<QgsAbstractDatabaseProviderConnection::Index> indexes = conn->indexes( fieldsItem->schema(), fieldsItem->tableName() );
            for ( QgsAbstractDatabaseProviderConnection::Index index : indexes )
            {
              if ( index.columns.contains( item->name(), Qt::CaseInsensitive ) )
              {
                fieldIndexes.insert( index.name, index.columns );
                if ( index.columns.size() == 1 )
                  hasIndex = true;
              }
            }
          }
          catch ( const QgsProviderConnectionException &ex )
          {
            QgsDebugError( u"Error getting indexes for %1.%2: %3"_s.arg( fieldsItem->schema(), fieldsItem->tableName(), ex.what() ) );
          }
        }

        if ( conn && conn->capabilities2().testFlag( Qgis::DatabaseProviderConnectionCapability2::CreateIndex ) && !isGeometryColumn && !hasIndex )
        {
          QAction *createIndexAction = new QAction( tr( "Create Index…" ), menu );
          const QString itemName { item->name() };

          connect( createIndexAction, &QAction::triggered, fieldsItem, [md, fieldsItem, itemName, context] {
            const QString defaultName = u"idx_%1_%2"_s.arg( fieldsItem->tableName(), itemName );
            bool ok = false;

            const QString indexName = QInputDialog::getText( QgisApp::instance(), tr( "Create Index On %1" ).arg( itemName ), tr( "Index name" ), QLineEdit::Normal, defaultName, &ok ).trimmed();
            if ( !ok || indexName.isEmpty() )
              return;

            std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn2 { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( fieldsItem->connectionUri(), {} ) ) };
            try
            {
              const QgsAbstractDatabaseProviderConnection::Index index( indexName, fieldsItem->schema(), fieldsItem->tableName(), QStringList( itemName ) );
              conn2->createIndex( index );
              if ( context.messageBar() )
                context.messageBar()->pushMessage( tr( "Index '%1' created on %2" ).arg( indexName, itemName ), Qgis::MessageLevel::Success );
            }
            catch ( const QgsProviderConnectionException &ex )
            {
              notify( tr( "Create Index" ), tr( "Failed to create index on field '%1': %2" ).arg( itemName, ex.what() ), context, Qgis::MessageLevel::Critical );
            }
          } );

          menu->addAction( createIndexAction );
        }

        if ( conn && conn->capabilities2().testFlag( Qgis::DatabaseProviderConnectionCapability2::DeleteIndex ) )
        {
          const QString itemName { item->name() };

          if ( !fieldIndexes.isEmpty() )
          {
            QAction *deleteIndexAction = new QAction( fieldIndexes.size() == 1 ? tr( "Delete Index…" ) : tr( "Delete Indexes…" ), menu );

            connect( deleteIndexAction, &QAction::triggered, fieldsItem, [md, fieldsItem, itemName, fieldIndexes, context] {
              QStringList labels;
              for ( auto it = fieldIndexes.constBegin(); it != fieldIndexes.constEnd(); ++it )
                labels.append( it.value().size() > 1 ? u"%1 (%2)"_s.arg( it.key(), it.value().join( ", "_L1 ) ) : it.key() );

              // from this simple menu action, there is no way to drop one specific index, so we drop all
              // in the future: consider an index manager to work around this issue, or a menu for the user to select by name which index to delete
              const QString message = tr( "Permanently delete all indexes on field '%1' permanently?\n\n%2" ).arg( itemName, labels.join( '\n'_L1 ) );
              if ( QMessageBox::warning( QgisApp::instance(), tr( "Delete Indexes" ), message, QMessageBox::Yes | QMessageBox::No, QMessageBox::No ) != QMessageBox::Yes )
                return;

              std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn2 { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( fieldsItem->connectionUri(), {} ) ) };

              // we are dropping all indexes on the column (there can be multiple)
              QStringList deleted;
              QStringList errors;
              for ( auto it = fieldIndexes.constBegin(); it != fieldIndexes.constEnd(); ++it )
              {
                try
                {
                  const QgsAbstractDatabaseProviderConnection::Index index( it.key(), fieldsItem->schema(), fieldsItem->tableName(), QStringList() );
                  conn2->deleteIndex( index );
                  deleted.append( it.key() );
                }
                catch ( const QgsProviderConnectionException &ex )
                {
                  errors.append( u"%1: %2"_s.arg( it.key(), ex.what() ) );
                }
              }

              if ( !errors.isEmpty() )
                notify( tr( "Delete Indexes" ), tr( "Failed to delete indexes on field '%1':\n%2" ).arg( itemName, errors.join( '\n'_L1 ) ), context, Qgis::MessageLevel::Critical );
              else if ( !deleted.isEmpty() && context.messageBar() )
                context.messageBar()->pushMessage( tr( "Deleted Indexes on %1: %2" ).arg( itemName, deleted.join( ", "_L1 ) ), Qgis::MessageLevel::Success );
            } );

            menu->addAction( deleteIndexAction );
          }
        }

        if ( conn && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::DeleteField ) )
        {
          QAction *deleteFieldAction = new QAction( tr( "Delete Field…" ), menu );
          const bool supportsCascade { conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::DeleteFieldCascade ) };
          const QString itemName { item->name() };

          connect( deleteFieldAction, &QAction::triggered, fieldsItem, [md, fieldsItem, itemName, providerKey, context, supportsCascade] {
            if ( !QgsProjectUtils::layersMatchingUri( QgsProject::instance(), providerKey, fieldsItem->connectionUri() ).isEmpty() )
            {
              if ( context.messageBar() )
              {
                context.messageBar()->pushCritical( tr( "Delete Field" ), tr( "This table is open in the current QGIS project and cannot be modified" ) );
              }
              return;
            }

            // Confirmation dialog
            QString message { tr( "Delete '%1' permanently?" ).arg( itemName ) };
            if ( fieldsItem->tableProperty() && fieldsItem->tableProperty()->primaryKeyColumns().contains( itemName ) )
            {
              message.append( tr( "\nThis field is part of a primary key, its removal may make the table unusable by QGIS!" ) );
            }
            if ( fieldsItem->tableProperty() && fieldsItem->tableProperty()->geometryColumn() == itemName )
            {
              message.append( tr( "\nThis field is a geometry column, its removal may make the table unusable by QGIS!" ) );
            }
            QMessageBox msgbox { QMessageBox::Icon::Question, tr( "Delete Field" ), message, QMessageBox::Ok | QMessageBox::Cancel };
            QCheckBox *cb = new QCheckBox( tr( "Delete all related objects (CASCADE)?" ) );
            msgbox.setCheckBox( cb );
            msgbox.setDefaultButton( QMessageBox::Cancel );

            if ( !supportsCascade )
            {
              cb->hide();
            }

            if ( msgbox.exec() == QMessageBox::Ok )
            {
              std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn2 { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( fieldsItem->connectionUri(), {} ) ) };
              try
              {
                conn2->deleteField( itemName, fieldsItem->schema(), fieldsItem->tableName(), supportsCascade && cb->isChecked() );
                fieldsItem->refresh();
              }
              catch ( const QgsProviderConnectionException &ex )
              {
                notify( tr( "Delete Field" ), tr( "Failed to delete field '%1': %2" ).arg( itemName, ex.what() ), context, Qgis::MessageLevel::Critical );
              }
            }
          } );
          if ( !menu->isEmpty() )
            menu->addSeparator();

          menu->addAction( deleteFieldAction );
        }
      }
    }
    else
    {
      // This should never happen!
      QgsDebugError( u"Error getting parent fields for %1"_s.arg( item->name() ) );
    }
  }
}

bool QgsFieldItemGuiProvider::rename( QgsDataItem *item, const QString &name, QgsDataItemGuiContext context )
{
  if ( QgsFieldItem *fieldItem = qobject_cast<QgsFieldItem *>( item ) )
  {
    QPointer<QgsFieldsItem> fieldsItem { qobject_cast<QgsFieldsItem *>( fieldItem->parent() ) };
    if ( fieldsItem )
    {
      const QString connectionUri = fieldsItem->connectionUri();
      const QString providerKey = fieldsItem->providerKey();

      // Check if it is supported
      QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( providerKey ) };
      if ( md )
      {
        std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, {} ) ) };
        if ( conn && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::RenameField ) )
        {
          const QString itemName { item->name() };

          try
          {
            conn->renameField( fieldsItem->schema(), fieldsItem->tableName(), itemName, name );
            fieldsItem->refresh();
          }
          catch ( const QgsProviderConnectionException &ex )
          {
            notify( tr( "Rename Field" ), tr( "Failed to rename field '%1': %2" ).arg( itemName, ex.what() ), context, Qgis::MessageLevel::Critical );
          }
        }
      }
    }
    return true;
  }
  return false;
}

QWidget *QgsFieldItemGuiProvider::createParamWidget( QgsDataItem *item, QgsDataItemGuiContext )
{
  if ( QgsFieldItem *fieldItem = qobject_cast<QgsFieldItem *>( item ) )
  {
    QgsFieldsItem *fieldsItem { static_cast<QgsFieldsItem *>( fieldItem->parent() ) };
    if ( fieldsItem )
    {
      return new QgsFieldDetailsWidget( nullptr, fieldsItem->providerKey(), fieldsItem->connectionUri(), fieldsItem->schema(), fieldsItem->tableName(), fieldItem->field() );
    }
  }
  return nullptr;
}

QgsDatabaseItemGuiProvider::QgsDatabaseItemGuiProvider()
{}

QString QgsDatabaseItemGuiProvider::name()
{
  return u"database"_s;
}

void QgsDatabaseItemGuiProvider::populateContextMenu( QgsDataItem *item, QMenu *menu, const QList<QgsDataItem *> &selectedItems, QgsDataItemGuiContext context )
{
  Q_UNUSED( selectedItems )

  // Add create new table for collection items but not not if it is a root item
  if ( !qobject_cast<QgsConnectionsRootItem *>( item ) )
  {
    std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn( item->databaseConnection() );

    if ( conn && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::CreateVectorTable ) )
    {
      QAction *newTableAction = new QAction( QObject::tr( "New Table…" ), menu );

      QObject::connect( newTableAction, &QAction::triggered, item, [item, context] {
        std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn2( item->databaseConnection() );
        // This should never happen but let's play safe
        if ( !conn2 )
        {
          QgsMessageLog::logMessage( tr( "Connection to the database (%1) was lost." ).arg( item->name() ) );
          return;
        }

        QgsNewVectorTableDialog dlg { conn2.get(), nullptr };
        dlg.setCrs( QgsProject::instance()->defaultCrsForNewLayers() );

        const bool isSchema { static_cast<bool>( qobject_cast<QgsDatabaseSchemaItem *>( item ) ) };

        if ( isSchema )
        {
          dlg.setSchemaName( item->name() );
        }

        if ( dlg.exec() == QgsNewVectorTableDialog::DialogCode::Accepted )
        {
          const QgsFields fields { dlg.fields() };
          const QString tableName { dlg.tableName() };
          const QString schemaName { dlg.schemaName() };
          const QString geometryColumn { dlg.geometryColumnName() };
          const Qgis::WkbType geometryType { dlg.geometryType() };
          const bool createSpatialIndex = dlg.createSpatialIndex() && geometryType != Qgis::WkbType::NoGeometry && geometryType != Qgis::WkbType::Unknown;
          const QgsCoordinateReferenceSystem crs { dlg.crs() };
          // This flag tells to the provider that field types do not need conversion
          // also prevents  GDAL to create a spatial index by default for GPKG, we are
          // going to create it afterwards in a unified manner for all providers.
          QMap<QString, QVariant> options { { u"skipConvertFields"_s, true }, { u"layerOptions"_s, u"SPATIAL_INDEX=NO"_s } };

          if ( !geometryColumn.isEmpty() )
          {
            options[u"geometryColumn"_s] = geometryColumn;
          }

          // Check for non-standard GeoPackage geometry types
          if ( !QgsGuiUtils::warnAboutNonStandardGeoPackageGeometryType( geometryType, nullptr, QObject::tr( "New Table" ) ) )
          {
            return;
          }

          try
          {
            conn2->createVectorTable( schemaName, tableName, fields, geometryType, crs, true, &options );
            if ( createSpatialIndex && conn2->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::CreateSpatialIndex ) )
            {
              try
              {
                QgsAbstractDatabaseProviderConnection::SpatialIndexOptions spatialIndexOptions;
                spatialIndexOptions.geometryColumnName = geometryColumn;
                conn2->createSpatialIndex( schemaName, tableName, spatialIndexOptions );
              }
              catch ( QgsProviderConnectionException &ex )
              {
                notify( QObject::tr( "Create Spatial Index" ), QObject::tr( "Could not create spatial index for table '%1':%2." ).arg( tableName, ex.what() ), context, Qgis::MessageLevel::Warning );
              }
            }
            // Ok, here is the trick: we cannot refresh the connection item because the refresh is not
            // recursive.
            // So, we check if the item is a schema or not, if it's not it means we initiated the new table from
            // the parent connection item, hence we search for the schema item and refresh it instead of refreshing
            // the connection item (the parent) with no effects.
            if ( !isSchema && conn2->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::Schemas ) )
            {
              const auto constChildren { item->children() };
              for ( const auto &c : constChildren )
              {
                if ( c->name() == schemaName )
                {
                  c->refresh();
                }
              }
            }
            else
            {
              item->refresh();
            }
            notify( QObject::tr( "New Table Created" ), QObject::tr( "Table '%1' was created successfully." ).arg( tableName ), context, Qgis::MessageLevel::Success );
          }
          catch ( QgsProviderConnectionException &ex )
          {
            notify( QObject::tr( "New Table Creation Error" ), QObject::tr( "Error creating new table '%1': %2" ).arg( tableName, ex.what() ), context, Qgis::MessageLevel::Critical );
          }
        }
      } );
      menu->addAction( newTableAction );

      if ( qobject_cast<QgsFileDataCollectionItem *>( item ) )
      {
        QAction *importVectorAction = new QAction( QObject::tr( "Import Vector Layer…" ), menu );
        menu->addAction( importVectorAction );
        QObject::connect( importVectorAction, &QAction::triggered, item, [item, context, this] { handleImportVector( item, context ); } );
      }
    }

    // SQL dialog
    if ( conn && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::ExecuteSql ) )
    {
      QAction *sqlAction = new QAction( QObject::tr( "Execute SQL…" ), menu );

      const QString connectionUri = conn->uri();
      const QString providerKey = conn->providerKey();
      const QString itemName = item->name();
      QString itemParentName;

      QString tableName;
      if ( qobject_cast<QgsLayerItem *>( item ) )
      {
        if ( QgsProviderSublayerItem *sublayerItem = qobject_cast<QgsProviderSublayerItem *>( item ) )
        {
          tableName = sublayerItem->sublayerDetails().name();
        }
        if ( tableName.isEmpty() )
        {
          tableName = itemName;
        }

        itemParentName = item->parent()->name();
      }

      QObject::connect( sqlAction, &QAction::triggered, item, [connectionUri, providerKey, itemName, tableName, itemParentName, context, this] {
        QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( providerKey ) };
        if ( !md )
          return;

        std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn2( qgis::down_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, QVariantMap() ) ) );

        // This should never happen but let's play safe
        if ( !conn2 )
        {
          QgsMessageLog::logMessage( tr( "Connection to the database (%1) was lost." ).arg( itemName ) );
          return;
        }

        // If this is a layer item (or below the hierarchy) we can pre-set the query to something
        // meaningful
        QString sql;

        if ( !itemParentName.isEmpty() )
        {
          std::unique_ptr<QgsProviderSqlQueryBuilder> queryBuilder( conn2->queryBuilder() );
          sql = queryBuilder->createLimitQueryForTable( conn2->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::Schemas ) ? itemParentName : QString(), tableName, 10 );
        }

        openSqlDialog( connectionUri, providerKey, sql, context, itemName );
      } );
      menu->addAction( sqlAction );
    }

    // Check if domain creation is supported
    if ( conn && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::Vacuum ) )
    {
      QAction *compactAction = new QAction( tr( "Compact Database (VACUUM)" ), menu );
      menu->addAction( compactAction );

      const QString connectionUri = conn->uri();
      const QString providerKey = conn->providerKey();

      connect( compactAction, &QAction::triggered, compactAction, [context, connectionUri, providerKey] {
        QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( providerKey ) };
        if ( !md )
          return;

        std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn( qgis::down_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, QVariantMap() ) ) );
        QString errCause;
        if ( conn )
        {
          try
          {
            QgsTemporaryCursorOverride override( Qt::WaitCursor );
            conn->vacuum( QString(), QString() );
          }
          catch ( QgsProviderConnectionException &ex )
          {
            errCause = ex.what();
          }
        }
        else
        {
          errCause = QObject::tr( "There was an error retrieving the connection to %1" ).arg( connectionUri );
        }

        if ( !errCause.isEmpty() )
        {
          notify( tr( "Database compact (VACUUM)" ), errCause, context, Qgis::MessageLevel::Critical );
        }
        else if ( context.messageBar() )
        {
          context.messageBar()->pushMessage( tr( "Database compacted" ), Qgis::MessageLevel::Success );
        }
      } );
    }

    // Move to schema should not be available for connections and schemata
    QgsLayerItem *layerItem = qobject_cast<QgsLayerItem *>( item );
    const bool isTable = static_cast< bool >( layerItem );
    if ( selectedItems.size() == 1
         && layerItem
         && layerItem->mapLayerType() == Qgis::LayerType::Vector
         && conn
         && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::RenameVectorTable ) )
    {
      // some providers implement their own Rename Table action, with provider-specific logic.
      // Until we can make the generic method flexible enough to handle that logic, hide the generic
      // action from these providers so we don't get two different Rename actions.

      const bool providerImplementsRename = layerItem->providerKey() == "postgresraster"_L1 || layerItem->providerKey() == "postgres"_L1 || qobject_cast< QgsGeoPackageVectorLayerItem * >( layerItem );
      if ( !providerImplementsRename )
      {
        QAction *renameTableAction = new QAction( tr( "Rename Table…" ), menu );
        const QString connectionUri = conn->uri();
        const QString providerKey = conn->providerKey();
        const QString schema = item->parent()->name();
        const QString tableName = item->name();

        QPointer< QgsLayerItem > layerItem( qobject_cast<QgsLayerItem *>( item ) );

        connect( renameTableAction, &QAction::triggered, renameTableAction, [providerKey, connectionUri, schema, tableName, context, layerItem = std::move( layerItem )] {
          if ( !QgsProjectUtils::layersMatchingUri( QgsProject::instance(), providerKey, layerItem->uri() ).isEmpty() )
          {
            if ( context.messageBar() )
            {
              context.messageBar()->pushCritical( tr( "Rename Table" ), tr( "This table is open in the current QGIS project and cannot be modified" ) );
            }
            return;
          }

          QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( providerKey ) };
          if ( !md )
            return;

          std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn2( qgis::down_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, QVariantMap() ) ) );

          QStringList existingTableNames;
          try
          {
            const QList<QgsAbstractDatabaseProviderConnection::TableProperty> existingTables = conn2->tables( schema );
            existingTableNames.reserve( existingTables.size() );
            for ( const QgsAbstractDatabaseProviderConnection::TableProperty &table : existingTables )
            {
              if ( table.tableName() != tableName )
              {
                existingTableNames.append( table.tableName() );
              }
            }
          }
          catch ( QgsProviderConnectionException &ex )
          {
            ( void ) ex;
          }

          QgsNewNameDialog dlg( tr( "Table %1.%2" ).arg( schema, tableName ), tableName, {}, existingTableNames );
          dlg.setWindowTitle( tr( "Rename Table" ) );
          dlg.setOverwriteEnabled( false );
          dlg.setConflictingNameWarning( tr( "A table with this name already exists." ) );
          if ( dlg.exec() != QDialog::Accepted || dlg.name() == tableName )
            return;

          QString errCause;
          try
          {
            conn2->renameVectorTable( schema, tableName, dlg.name() );
          }
          catch ( QgsProviderConnectionException &ex )
          {
            errCause = ex.what();
          }

          if ( !errCause.isEmpty() )
          {
            notify( tr( "Cannot rename table" ), errCause, context, Qgis::MessageLevel::Critical );
          }
          else if ( context.messageBar() )
          {
            context.messageBar()->pushMessage( tr( "Renamed table to %1" ).arg( dlg.name() ), Qgis::MessageLevel::Success );
          }

          if ( layerItem )
          {
            // it's not always the direct parent responsible for creating layer items -- ensure we refresh
            // the correct ancestor to get the newly renamed table showing
            if ( QgsDataItem *itemToRefresh = layerItem->ancestorAtDepth( layerItem->creatorAncestorDepth() ) )
            {
              itemToRefresh->refresh();
            }
          }
        } );

        QgsDataItemGuiProviderUtils::addToSubMenu( menu, renameTableAction, tr( "Manage" ) );
      }
    }

    if ( isTable && conn && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::MoveTableToSchema ) )
    {
      const QString connectionUri = conn->uri();
      const QString providerKey = conn->providerKey();

      bool allMovableLayers = true;
      bool allSameDatabase = true;

      if ( selectedItems.count() > 1 )
      {
        allMovableLayers = std::all_of( selectedItems.begin(), selectedItems.end(), []( QgsDataItem *item ) {
          QgsLayerItem *layerItem = qobject_cast<QgsLayerItem *>( item );
          if ( layerItem == nullptr )
          {
            return false;
          }
          return layerItem->mapLayerType() == Qgis::LayerType::Vector || layerItem->mapLayerType() == Qgis::LayerType::Raster;
        } );

        allSameDatabase = std::all_of( selectedItems.begin(), selectedItems.end(), [connectionUri]( QgsDataItem *item ) {
          QgsLayerItem *layerItem = qobject_cast<QgsLayerItem *>( item );
          if ( layerItem == nullptr )
          {
            return false;
          }
          QgsDataSourceUri layerUri( layerItem->uri() );
          QgsDataSourceUri mainUri( connectionUri );

          return layerUri.host() == mainUri.host() && layerUri.database() == mainUri.database();
        } );
      }

      QAction *moveToSchemaAction = new QAction( tr( "Move to Another Schema…" ), menu );

      connect( moveToSchemaAction, &QAction::triggered, this, [this, item, selectedItems, context, connectionUri, providerKey] {
        QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( providerKey ) };
        if ( !md )
          return;

        std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn2( qgis::down_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, QVariantMap() ) ) );

        QgsDatabaseSchemaSelectionDialog *dlg = new QgsDatabaseSchemaSelectionDialog( conn2.release() );

        if ( dlg->exec() == QDialog::Accepted )
        {
          std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn( qgis::down_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, QVariantMap() ) ) );
          const QString targetSchema = dlg->selectedSchema();
          QStringList existingTableNamesInTargetSchema;
          try
          {
            const QList<QgsAbstractDatabaseProviderConnection::TableProperty> existingTablesInTargetSchema = conn->tables( targetSchema );
            existingTableNamesInTargetSchema.reserve( existingTablesInTargetSchema.size() );
            for ( const QgsAbstractDatabaseProviderConnection::TableProperty &table : existingTablesInTargetSchema )
            {
              existingTableNamesInTargetSchema.append( table.tableName() );
            }
          }
          catch ( QgsProviderConnectionException &ex )
          {
            ( void ) ex;
          }

          if ( selectedItems.count() == 1 )
          {
            const QString tableName = item->name();
            if ( existingTableNamesInTargetSchema.contains( tableName ) )
            {
              if ( context.messageBar() )
              {
                context.messageBar()->pushCritical( QString(), tr( "Cannot move %1 to %2: a table with the same name already exists in the schema" ).arg( tableName, targetSchema ) );
              }
              return;
            }
            bool success = moveTableToSchema( conn.get(), item->parent()->name(), tableName, targetSchema, context, true );
            if ( !success )
              return;

            conn.reset();

            // refresh parent item (schema)
            if ( qobject_cast<QgsDatabaseSchemaItem *>( item->parent() ) )
              item->parent()->refresh();

            if ( !item->parent() || !qobject_cast<QgsDataCollectionItem *>( item->parent()->parent() ) )
              return;

            QgsDataItemGuiProviderUtils::refreshChildWithName( item->parent()->parent(), targetSchema );
          }
          else
          {
            int numberImported = 0;
            QSet<QString> schemasToRefresh;

            QStringList nameClashes;
            for ( const QgsDataItem *selectedItem : selectedItems )
            {
              const QString tableName = selectedItem->name();
              if ( existingTableNamesInTargetSchema.contains( tableName ) )
              {
                nameClashes.append( tableName );
              }
            }
            if ( !nameClashes.isEmpty() )
            {
              if ( context.messageBar() )
              {
                if ( nameClashes.size() == 1 )
                {
                  context.messageBar()->pushCritical( QString(), tr( "Cannot move %1 to %2: a table with the same name already exists in the schema" ).arg( nameClashes.at( 0 ), targetSchema ) );
                }
                else
                {
                  const QString names = nameClashes.join( tr( ", " ) );
                  context.messageBar()->pushCritical( QString(), tr( "Cannot move %1 to %2: tables with the same names already exists in the schema" ).arg( names, targetSchema ) );
                }
              }
              return;
            }

            for ( const QgsDataItem *selectedItem : selectedItems )
            {
              bool success = moveTableToSchema( conn.get(), selectedItem->parent()->name(), selectedItem->name(), targetSchema, context, false );

              if ( success )
              {
                numberImported++;

                if ( selectedItem->parent() && qobject_cast<QgsDatabaseSchemaItem *>( selectedItem->parent() ) )
                  schemasToRefresh.insert( selectedItem->parent()->name() );
              }
            }
            conn.reset();

            if ( !qobject_cast<QgsDatabaseSchemaItem *>( item->parent() ) )
              return;

            QgsDataCollectionItem *dbItem = qobject_cast<QgsDataCollectionItem *>( item->parent()->parent() );
            if ( !dbItem )
              return;

            // add target schema to schemas to refresh
            schemasToRefresh.insert( targetSchema );

            for ( const QString &schema : schemasToRefresh )
            {
              QgsDataItemGuiProviderUtils::refreshChildWithName( dbItem, schema );
            }

            notify( tr( "Move Tables" ), tr( "%1 tables moved to schema %2" ).arg( numberImported ).arg( targetSchema ), context, Qgis::MessageLevel::Success );
          }
        }
      } );

      if ( allMovableLayers && allSameDatabase )
      {
        QgsDataItemGuiProviderUtils::addToSubMenu( menu, moveToSchemaAction, tr( "Manage" ) );
      }
    }

    if ( isTable
         && conn
         && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::CreateSpatialIndex )
         && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::DeleteSpatialIndex ) )
    {
      bool canHaveIndex = false;
      bool indexExist = false;
      QgsAbstractDatabaseProviderConnection::TableProperty tableProperty;
      try
      {
        tableProperty = conn->table( item->parent()->name(), item->name() );
        canHaveIndex = tableProperty.geometryColumnCount() > 0 && layerItem->mapLayerType() == Qgis::LayerType::Vector;
        indexExist = conn->spatialIndexExists( tableProperty.schema(), tableProperty.tableName(), tableProperty.geometryColumn() );
      }
      catch ( QgsProviderConnectionException & )
      {
        canHaveIndex = false;
      }

      const QString connectionUri = conn->uri();
      const QString providerKey = conn->providerKey();

      if ( canHaveIndex && indexExist )
      {
        QAction *deleteSpatialIndexAction = new QAction( tr( "Delete Spatial Index…" ), menu );
        QgsDataItemGuiProviderUtils::addToSubMenu( menu, deleteSpatialIndexAction, tr( "Manage" ) );

        connect( deleteSpatialIndexAction, &QAction::triggered, deleteSpatialIndexAction, [providerKey, connectionUri, tableProperty, context] {
          if ( QMessageBox::
                 question( nullptr, tr( "Delete Spatial Index" ), tr( "Are you sure that you want to delete spatial index from %1.%2" ).arg( tableProperty.schema(), tableProperty.tableName() ), QMessageBox::Yes | QMessageBox::No, QMessageBox::No )
               == QMessageBox::Yes )
          {
            QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( providerKey ) };
            if ( !md )
              return;

            std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn2( qgis::down_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, QVariantMap() ) ) );

            QString errCause;
            try
            {
              QgsTemporaryCursorOverride override( Qt::WaitCursor );
              conn2->deleteSpatialIndex( tableProperty.schema(), tableProperty.tableName(), tableProperty.geometryColumn() );
            }
            catch ( QgsProviderConnectionException &ex )
            {
              errCause = ex.what();
            }

            if ( !errCause.isEmpty() )
            {
              notify( tr( "Cannot delete spatial index on %1.%2" ).arg( tableProperty.schema(), tableProperty.tableName() ), errCause, context, Qgis::MessageLevel::Critical );
              return;
            }
            else if ( context.messageBar() )
            {
              context.messageBar()->pushMessage( tr( "Spatial index deleted on %1.%2" ).arg( tableProperty.schema(), tableProperty.tableName() ), Qgis::MessageLevel::Success );
            }
          }
        } );
      }
      else if ( canHaveIndex && !indexExist )
      {
        QAction *createSpatialIndexAction = new QAction( tr( "Create Spatial Index" ), menu );
        QgsDataItemGuiProviderUtils::addToSubMenu( menu, createSpatialIndexAction, tr( "Manage" ) );

        connect( createSpatialIndexAction, &QAction::triggered, createSpatialIndexAction, [providerKey, connectionUri, tableProperty, context] {
          QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( providerKey ) };
          if ( !md )
            return;

          std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn2( qgis::down_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, QVariantMap() ) ) );

          QString errCause;
          try
          {
            QgsTemporaryCursorOverride override( Qt::WaitCursor );
            conn2->createSpatialIndex( tableProperty.schema(), tableProperty.tableName() );
          }
          catch ( QgsProviderConnectionException &ex )
          {
            errCause = ex.what();
          }

          if ( !errCause.isEmpty() )
          {
            notify( tr( "Cannot create spatial index on %1.%2" ).arg( tableProperty.schema(), tableProperty.tableName() ), errCause, context, Qgis::MessageLevel::Critical );
            return;
          }
          else if ( context.messageBar() )
          {
            context.messageBar()->pushMessage( tr( "Spatial index created on %1.%2" ).arg( tableProperty.schema(), tableProperty.tableName() ), Qgis::MessageLevel::Success );
          }
        } );
      }
    }

    if ( isTable
         && layerItem->layerCapabilities().testFlag( Qgis::LayerItemCapability::AddComments )
         && conn
         && conn->capabilities2().testFlag( Qgis::DatabaseProviderConnectionCapability2::SetTableComment ) )
    {
      QAction *editComment = new QAction( tr( "Set Comment…" ), menu );

      QgsDataItemGuiProviderUtils::addToSubMenu( menu, editComment, tr( "Manage" ) );

      const QString connectionUri = conn->uri();
      const QString providerKey = conn->providerKey();

      connect( editComment, &QAction::triggered, editComment, [connectionUri, providerKey, item, context] {
        QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( providerKey ) };
        if ( !md )
          return;

        std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn2( qgis::down_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, QVariantMap() ) ) );

        QString errCause;

        const QString schemaName = item->parent()->name();
        const QString tableName = item->name();

        QString fullName;
        if ( schemaName.isEmpty() )
          fullName = tableName;
        else
          fullName = u"%1.%2"_s.arg( schemaName, tableName );

        bool ok = false;

        if ( conn2 )
        {
          QString comment;
          QString newComment;

          try
          {
            comment = conn2->table( schemaName, tableName ).comment();
          }
          catch ( QgsProviderConnectionException &ex )
          {
            errCause = ex.what();
          }

          if ( errCause.isEmpty() )
            newComment = QgsDialog::getMultiLineText( QgisApp::instance(), tr( "Table Comment" ), tr( "Comment" ), comment, &ok );

          if ( ok && comment != newComment )
          {
            try
            {
              QgsTemporaryCursorOverride override( Qt::WaitCursor );
              conn2->setTableComment( schemaName, tableName, newComment );
            }
            catch ( QgsProviderConnectionException &ex )
            {
              errCause = ex.what();
            }
          }
        }
        else
        {
          errCause = QObject::tr( "There was an error retrieving the connection to %1" ).arg( connectionUri );
        }

        if ( !errCause.isEmpty() )
        {
          notify( tr( "Cannot edit comment on %1" ).arg( fullName ), errCause, context, Qgis::MessageLevel::Critical );
          return;
        }
        else if ( ok && context.messageBar() )
        {
          if ( item->parent() )
            item->parent()->refresh();
          context.messageBar()->pushMessage( tr( "Edited comment on %1" ).arg( fullName ), Qgis::MessageLevel::Success );
        }
      } );
    }
  }
}

bool QgsDatabaseItemGuiProvider::moveTableToSchema(
  QgsAbstractDatabaseProviderConnection *conn, const QString &originalSchema, const QString &table, const QString &targetSchema, const QgsDataItemGuiContext &context, bool notifyUser
)
{
  QString errCause;

  try
  {
    QgsTemporaryCursorOverride override( Qt::WaitCursor );
    conn->moveTableToSchema( originalSchema, table, targetSchema );
  }
  catch ( QgsProviderConnectionException &ex )
  {
    errCause = ex.what();
  }

  if ( !errCause.isEmpty() )
  {
    if ( notifyUser )
    {
      notify( tr( "Cannot move %1 to schema %2" ).arg( table, targetSchema ), errCause, context, Qgis::MessageLevel::Critical );
    }
    return false;
  }
  else if ( context.messageBar() && notifyUser )
  {
    context.messageBar()->pushMessage( tr( "Moved %1 to schema %2" ).arg( table, targetSchema ), Qgis::MessageLevel::Success );
  }

  return true;
}

bool QgsDatabaseItemGuiProvider::acceptDrop( QgsDataItem *item, QgsDataItemGuiContext )
{
  // WARNING: This method will be called from the MAIN THREAD AND WILL BLOCK QGIS WHILE THE
  // BROWSER IS BEING POPULATED
  // We are limited to VERY VERY cheap calculations only!!
  // DO NOT UNDER *****ANY***** CIRCUMSTANCES OPEN DATASETS HERE!!!!
  QgsFileDataCollectionItem *fileDataCollectionItem = qobject_cast<QgsFileDataCollectionItem *>( item );
  if ( !fileDataCollectionItem )
    return false;

  if ( qobject_cast<QgsGeoPackageCollectionItem *>( item ) )
    return false; // GPKG is handled elsewhere (QgsGeoPackageItemGuiProvider)

  if ( fileDataCollectionItem->canAddVectorLayers() )
  {
    return true;
  }

  // WARNING: This method will be called from the MAIN THREAD AND WILL BLOCK QGIS WHILE THE
  // BROWSER IS BEING POPULATED
  // We are limited to VERY VERY cheap calculations only!!
  // DO NOT UNDER *****ANY***** CIRCUMSTANCES OPEN DATASETS HERE!!!!
  return false;
}

bool QgsDatabaseItemGuiProvider::handleDrop( QgsDataItem *item, QgsDataItemGuiContext context, const QMimeData *data, Qt::DropAction )
{
  if ( !qobject_cast<QgsFileDataCollectionItem *>( item ) )
    return false;

  if ( qobject_cast<QgsGeoPackageCollectionItem *>( item ) )
    return false; // GPKG is handled elsewhere (QgsGeoPackageItemGuiProvider)

  if ( !QgsMimeDataUtils::isUriList( data ) )
    return false;

  const QgsMimeDataUtils::UriList sourceUris = QgsMimeDataUtils::decodeUriList( data );
  if ( sourceUris.size() == 1 && sourceUris.at( 0 ).layerType == "vector"_L1 )
  {
    return handleDropUri( item, sourceUris.at( 0 ), context );
  }

  std::unique_ptr<QgsAbstractDatabaseProviderConnection> databaseConnection( item->databaseConnection() );
  if ( !databaseConnection )
    return false;

  QString uri;

  QStringList importResults;
  bool hasError = false;

  // Main task
  auto mainTask = std::make_unique<QgsTaskWithSerialSubTasks>( tr( "Layer import" ) );
  bool hasSubTasks = false;

  for ( const QgsMimeDataUtils::Uri &dropUri : sourceUris )
  {
    // Check that we are not copying over self
    if ( dropUri.uri.startsWith( item->path() ) )
    {
      importResults.append( tr( "You cannot import layer %1 over itself!" ).arg( dropUri.name ) );
      hasError = true;
    }
    else
    {
      QgsVectorLayer *srcLayer = nullptr;
      bool owner;
      QString error;
      if ( dropUri.layerType == "vector"_L1 )
      {
        // open the source layer
        srcLayer = dropUri.vectorLayer( owner, error, QgsProject::instance() );
      }
      else
      {
        // unsupported
        hasError = true;
        continue;
      }

      if ( !srcLayer )
      {
        importResults.append( tr( "%1: %2" ).arg( dropUri.name, error ) );
        hasError = true;
        continue;
      }

      if ( srcLayer->isValid() )
      {
        uri = item->path();

        // check if the destination layer already exists
        bool exists = false;
        const QVector<QgsDataItem *> c( item->children() );
        for ( const QgsDataItem *child : c )
        {
          if ( child->name() == dropUri.name )
          {
            exists = true;
          }
        }

        if ( !exists
             || QMessageBox::question( nullptr, tr( "Overwrite Layer" ), tr( "Destination layer <b>%1</b> already exists. Do you want to overwrite it?" ).arg( dropUri.name ), QMessageBox::Yes | QMessageBox::No )
                  == QMessageBox::Yes )
        {
          QgsVectorLayer *vectorSrcLayer = qobject_cast<QgsVectorLayer *>( srcLayer );

          QgsAbstractDatabaseProviderConnection::VectorLayerExporterOptions exporterOptions;
          exporterOptions.layerName = dropUri.name;
          exporterOptions.wkbType = vectorSrcLayer->wkbType();

          QVariantMap providerOptions;
          providerOptions.insert( u"update"_s, true );
          providerOptions.insert( u"overwrite"_s, true );

          QgsVectorLayerExporterTask *exportTask = new QgsVectorLayerExporterTask( vectorSrcLayer, uri, u"ogr"_s, vectorSrcLayer->crs(), providerOptions, owner );
          mainTask->addSubTask( exportTask );
          hasSubTasks = true;
          // when export is successful:
          connect( exportTask, &QgsVectorLayerExporterTask::exportComplete, item, [item, context]() {
            notify( tr( "Import to database" ), tr( "Import was successful." ), context, Qgis::MessageLevel::Success );
            item->refresh();
          } );

          // when an error occurs:
          connect( exportTask, &QgsVectorLayerExporterTask::errorOccurred, item, []( Qgis::VectorExportResult error, const QString &errorMessage ) {
            if ( error != Qgis::VectorExportResult::UserCanceled )
            {
              QgsMessageOutput *output = QgsMessageOutput::createMessageOutput();
              output->setTitle( tr( "Import to database" ) );
              output->setMessage( tr( "Failed to import some vector layers!\n\n" ) + errorMessage, Qgis::StringFormat::PlainText );
              output->showMessage();
            }
          } );
        }
      }
      else
      {
        importResults.append( tr( "%1: Not a valid layer!" ).arg( dropUri.name ) );
        hasError = true;
      }
    }
  }

  if ( hasError )
  {
    QgsMessageOutput *output = QgsMessageOutput::createMessageOutput();
    output->setTitle( tr( "Import to database" ) );
    output->setMessage( tr( "Failed to import some layers!\n\n" ) + importResults.join( QLatin1Char( '\n' ) ), Qgis::StringFormat::PlainText );
    output->showMessage();
  }
  if ( hasSubTasks )
  {
    QgsApplication::taskManager()->addTask( mainTask.release() );
  }
  return true;
}

bool QgsDatabaseItemGuiProvider::handleDropUri( QgsDataItem *item, const QgsMimeDataUtils::Uri &sourceUri, QgsDataItemGuiContext context )
{
  QPointer< QgsDataItem > connectionItemPointer( item );
  std::unique_ptr<QgsAbstractDatabaseProviderConnection> databaseConnection( item->databaseConnection() );
  if ( !databaseConnection )
    return false;

  auto onSuccess = [connectionItemPointer]() {
    if ( connectionItemPointer )
    {
      connectionItemPointer->refresh();
    }
  };

  auto onFailure = [connectionItemPointer = std::move( connectionItemPointer )]( Qgis::VectorExportResult, const QString & ) {
    if ( connectionItemPointer )
    {
      connectionItemPointer->refresh();
    }
  };

  QVariantMap providerOptions;
  providerOptions.insert( u"update"_s, true );
  providerOptions.insert( u"overwrite"_s, true );

  return QgsDataItemGuiProviderUtils::
    handleDropUriForConnection( std::move( databaseConnection ), sourceUri, QString(), context, tr( "Database Import" ), tr( "Import to database" ), providerOptions, onSuccess, onFailure, this );
}

void QgsDatabaseItemGuiProvider::handleImportVector( QgsDataItem *item, QgsDataItemGuiContext context )
{
  if ( !qobject_cast<QgsFileDataCollectionItem *>( item ) )
    return;

  if ( qobject_cast<QgsGeoPackageCollectionItem *>( item ) )
    return; // GPKG is handled elsewhere (QgsGeoPackageItemGuiProvider)

  QPointer< QgsDataItem > connectionItemPointer( item );
  std::unique_ptr<QgsAbstractDatabaseProviderConnection> databaseConnection( item->databaseConnection() );
  if ( !databaseConnection )
    return;

  auto onSuccess = [connectionItemPointer]() {
    if ( connectionItemPointer )
    {
      connectionItemPointer->refresh();
    }
  };

  auto onFailure = [connectionItemPointer = std::move( connectionItemPointer )]( Qgis::VectorExportResult, const QString & ) {
    if ( connectionItemPointer )
    {
      connectionItemPointer->refresh();
    }
  };

  QVariantMap providerOptions;
  providerOptions.insert( u"update"_s, true );
  providerOptions.insert( u"overwrite"_s, true );

  return QgsDataItemGuiProviderUtils::
    handleImportVectorLayerForConnection( std::move( databaseConnection ), QString(), context, tr( "Database Import" ), tr( "Import to database" ), providerOptions, onSuccess, onFailure, this );
}

void QgsDatabaseItemGuiProvider::openSqlDialog( const QString &connectionUri, const QString &provider, const QString &query, QgsDataItemGuiContext context, const QString &identifierName )
{
  QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( provider ) };
  if ( !md )
    return;

  std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn( qgis::down_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, QVariantMap() ) ) );

  QgsQueryResultMainWindow *dialog = new QgsQueryResultMainWindow( conn.release(), identifierName );
  dialog->setAttribute( Qt::WA_DeleteOnClose );
  dialog->setStyleSheet( QgsGui::applicationStyleSheet() );

  dialog->resultWidget()->setQuery( query );

  connect( dialog->resultWidget(), &QgsQueryResultWidget::createSqlVectorLayer, dialog, [provider, connectionUri, context]( const QString &, const QString &, const QgsAbstractDatabaseProviderConnection::SqlVectorLayerOptions &options ) {
    QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( provider ) };
    if ( !md )
      return;

    std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn( qgis::down_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, QVariantMap() ) ) );
    if ( !conn )
      return;

    try
    {
      QgsMapLayer *sqlLayer { conn->createSqlVectorLayer( options ) };
      QgsProject::instance()->addMapLayers( { sqlLayer } );
    }
    catch ( QgsProviderConnectionException &ex )
    {
      notify( QObject::tr( "New SQL Layer Creation Error" ), QObject::tr( "Error creating new SQL layer: %1" ).arg( ex.what() ), context, Qgis::MessageLevel::Critical );
    }
  } );
  dialog->show();
}

void QgsDatabaseItemGuiProvider::openSqlDialogGeneric( const QString &connectionUri, const QString &provider, const QString &query )
{
  QgsDataItemGuiContext context;
  context.setMessageBar( QgisApp::instance()->messageBar() );
  context.setMapCanvas( QgisApp::instance()->mapCanvas() );

  openSqlDialog( connectionUri, provider, query, context );
}


//
// QgsFieldDomainItemGuiProvider
//

QString QgsFieldDomainItemGuiProvider::name()
{
  return u"field_domain_item"_s;
}

void QgsFieldDomainItemGuiProvider::populateContextMenu( QgsDataItem *item, QMenu *menu, const QList<QgsDataItem *> &, QgsDataItemGuiContext context )
{
  if ( qobject_cast<QgsFieldDomainsItem *>( item ) || qobject_cast<QgsGeoPackageCollectionItem *>( item ) || qobject_cast<QgsFileDataCollectionItem *>( item ) || qobject_cast<QgsFieldDomainItem *>( item ) )
  {
    QString providerKey;
    QString connectionUri;

    if ( QgsFieldDomainsItem *fieldDomainsItem = qobject_cast<QgsFieldDomainsItem *>( item ) )
    {
      providerKey = fieldDomainsItem->providerKey();
      connectionUri = fieldDomainsItem->connectionUri();
    }
    else if ( QgsFieldDomainItem *fieldDomainItem = qobject_cast<QgsFieldDomainItem *>( item ) )
    {
      providerKey = fieldDomainItem->providerKey();
      connectionUri = fieldDomainItem->connectionUri();
    }
    else if ( QgsGeoPackageCollectionItem *gpkgItem = qobject_cast<QgsGeoPackageCollectionItem *>( item ) )
    {
      providerKey = u"ogr"_s;
      connectionUri = gpkgItem->path().remove( u"gpkg:/"_s );
    }
    else if ( QgsFileDataCollectionItem *fileItem = qobject_cast<QgsFileDataCollectionItem *>( item ) )
    {
      providerKey = u"ogr"_s;
      connectionUri = fileItem->path();
    }

    bool policiesEditable = false;
    QgsDataProvider *provider = QgsProviderRegistry::instance()->createProvider( providerKey, connectionUri );
    if ( provider->isValid() )
    {
      if ( QgsVectorDataProvider *vectorProvider = qobject_cast<QgsVectorDataProvider *>( provider ) )
      {
        if ( vectorProvider->storageType() == "OpenFileGDB"_L1 )
        {
          policiesEditable = true;
        }
      }
    }

    // Check if domain creation is supported
    QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( providerKey ) };
    if ( md )
    {
      std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, {} ) ) };

      // for every object besides field domain item the menu actions are creation of field domain (different types)
      if ( !qobject_cast<QgsFieldDomainItem *>( item ) )
      {
        if ( conn && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::AddFieldDomain ) )
        {
          QMenu *createFieldDomainMenu = new QMenu( tr( "New Field Domain" ), menu );
          menu->addMenu( createFieldDomainMenu );

          auto createDomain = [context, itemWeakPointer = QPointer<QgsDataItem>( item ), md, connectionUri, policiesEditable]( Qgis::FieldDomainType type ) {
            QgsFieldDomainDialog dialog( type, QgisApp::instance() );
            dialog.setWindowTitle( tr( "New Field Domain" ) );
            dialog.setPoliciesEditable( policiesEditable );
            if ( dialog.exec() )
            {
              std::unique_ptr<QgsFieldDomain> newDomain( dialog.createFieldDomain() );
              std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, {} ) ) };
              try
              {
                conn->addFieldDomain( *newDomain, QString() );
                notify( QObject::tr( "New Field Domain Created" ), QObject::tr( "Field domain '%1' was created successfully." ).arg( newDomain->name() ), context, Qgis::MessageLevel::Success );
                if ( itemWeakPointer )
                {
                  itemWeakPointer->refresh();
                }
              }
              catch ( QgsProviderConnectionException &ex )
              {
                notify( QObject::tr( "Field Domain Creation Error" ), QObject::tr( "Error creating new field domain '%1': %2" ).arg( newDomain->name(), ex.what() ), context, Qgis::MessageLevel::Critical );
              }
            }
          };

          const QList<Qgis::FieldDomainType> supportedDomainTypes = conn->supportedFieldDomainTypes();

          if ( supportedDomainTypes.contains( Qgis::FieldDomainType::Range ) )
          {
            QAction *rangeDomainAction = new QAction( QObject::tr( "New Range Domain…" ) );
            createFieldDomainMenu->addAction( rangeDomainAction );
            connect( rangeDomainAction, &QAction::triggered, this, [createDomain] { createDomain( Qgis::FieldDomainType::Range ); } );
          }

          if ( supportedDomainTypes.contains( Qgis::FieldDomainType::Coded ) )
          {
            QAction *codedDomainAction = new QAction( QObject::tr( "New Coded Values Domain…" ) );
            createFieldDomainMenu->addAction( codedDomainAction );
            connect( codedDomainAction, &QAction::triggered, this, [createDomain] { createDomain( Qgis::FieldDomainType::Coded ); } );
          }

          if ( supportedDomainTypes.contains( Qgis::FieldDomainType::Glob ) )
          {
            QAction *globDomainAction = new QAction( QObject::tr( "New Glob Domain…" ) );
            createFieldDomainMenu->addAction( globDomainAction );
            connect( globDomainAction, &QAction::triggered, this, [createDomain] { createDomain( Qgis::FieldDomainType::Glob ); } );
          }
        }
      }
      // for field domain item the menu actions are edit and delete
      else
      {
        if ( conn && conn->capabilities2().testFlag( Qgis::DatabaseProviderConnectionCapability2::EditFieldDomain ) )
        {
          std::unique_ptr<QgsFieldDomain> fieldDomain( conn->fieldDomain( item->name() ) );

          if ( fieldDomain )
          {
            QAction *editFieldDomainAction = new QAction( QObject::tr( "Edit Field Domain…" ), menu );
            menu->addAction( editFieldDomainAction );

            connect( editFieldDomainAction, &QAction::triggered, this, [context, item, md, connectionUri, policiesEditable, fieldDomainLambda = std::move( fieldDomain )] {
              QgsFieldDomainDialog dialog( fieldDomainLambda->type(), QgisApp::instance() );
              dialog.setWindowTitle( tr( "Edit Field Domain" ) );
              dialog.setFieldDomain( fieldDomainLambda.get() );
              dialog.setNameEditable( false );
              dialog.setPoliciesEditable( policiesEditable );

              if ( dialog.exec() )
              {
                std::unique_ptr<QgsFieldDomain> updatedDomain( dialog.createFieldDomain() );
                std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, {} ) ) };
                try
                {
                  conn->updateFieldDomain( updatedDomain.get(), QString() );
                  notify( QObject::tr( "Field Domain Updated" ), QObject::tr( "Field domain '%1' was updated successfully." ).arg( updatedDomain->name() ), context, Qgis::MessageLevel::Success );
                  if ( item )
                  {
                    item->refresh();
                  }
                }
                catch ( QgsProviderConnectionException &ex )
                {
                  notify( QObject::tr( "Field Domain Update Error" ), QObject::tr( "Error updating field domain '%1': %2" ).arg( updatedDomain->name(), ex.what() ), context, Qgis::MessageLevel::Critical );
                }
              }
            } );
          }
        }

        if ( conn && conn->capabilities2().testFlag( Qgis::DatabaseProviderConnectionCapability2::DeleteFieldDomain ) )
        {
          QAction *deleteFieldDomainAction = new QAction( tr( "Delete Field Domain…" ), menu );
          menu->addAction( deleteFieldDomainAction );

          connect( deleteFieldDomainAction, &QAction::triggered, this, [md, item, connectionUri, context] {
            std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, {} ) ) };

            QMessageBox msgbox { QMessageBox::Icon::Question, tr( "Delete Field Domain" ), tr( "Delete field domain %1" ).arg( item->name() ), QMessageBox::Ok | QMessageBox::Cancel };

            if ( msgbox.exec() == QMessageBox::Ok )
            {
              try
              {
                conn->deleteFieldDomain( item->name(), QString() );
                notify( QObject::tr( "Delete Field Domain" ), QObject::tr( "Field domain '%1' was deleted successfully." ).arg( item->name() ), context, Qgis::MessageLevel::Success );
                if ( item->parent() )
                {
                  item->parent()->refresh();
                }
              }
              catch ( QgsProviderConnectionException &ex )
              {
                notify( QObject::tr( "Delete Field Domain Error" ), QObject::tr( "Error deleting field domain '%1': %2" ).arg( item->name(), ex.what() ), context, Qgis::MessageLevel::Critical );
              }
            }
          } );
        }
      }
    }
  }
}

QWidget *QgsFieldDomainItemGuiProvider::createParamWidget( QgsDataItem *item, QgsDataItemGuiContext )
{
  if ( QgsFieldDomainItem *fieldDomainItem = qobject_cast<QgsFieldDomainItem *>( item ) )
  {
    const QgsFieldDomain *domain = fieldDomainItem->fieldDomain();
    return new QgsFieldDomainDetailsWidget( nullptr, domain );
  }
  else if ( QgsFieldDomainsItem *fieldDomainsItem = qobject_cast<QgsFieldDomainsItem *>( item ) )
  {
    return new QgsFieldDomainsDetailsWidget( nullptr, fieldDomainsItem->providerKey(), fieldDomainsItem->connectionUri() );
  }
  else
  {
    return nullptr;
  }
}

//
// QgsFieldDomainDetailsWidget
//

QgsFieldDomainDetailsWidget::QgsFieldDomainDetailsWidget( QWidget *parent, const QgsFieldDomain *domain )
  : QWidget( parent )
{
  setupUi( this );

  mDomain.reset( domain->clone() );

  const QString style = QgsApplication::reportStyleSheet();
  mTextBrowser->document()->setDefaultStyleSheet( style );


  QString metadata = u"<html>\n<body>\n"_s;
  metadata += htmlMetadata( mDomain.get(), mDomain->name() );

  mTextBrowser->setHtml( metadata );
}

QString QgsFieldDomainDetailsWidget::htmlMetadata( QgsFieldDomain *domain, const QString &title )
{
  QString metadata;
  metadata += u"<h1>"_s + title + u"</h1>\n<hr>\n"_s + u"<table class=\"list-view\">\n"_s;

  if ( title != domain->name() )
    metadata += u"<tr><td class=\"highlight\">"_s + tr( "Name" ) + u"</td><td>"_s + domain->name() + u"</td></tr>\n"_s;

  metadata += u"<tr><td class=\"highlight\">"_s + tr( "Description" ) + u"</td><td>"_s + domain->description() + u"</td></tr>\n"_s;

  metadata += u"<tr><td class=\"highlight\">"_s + tr( "Type" ) + u"</td><td>"_s + domain->typeName() + u"</td></tr>\n"_s;

  metadata += u"<tr><td class=\"highlight\">"_s + tr( "Field type" ) + u"</td><td>"_s;
  metadata += QgsVariantUtils::typeToDisplayString( domain->fieldType() );
  metadata += "</td></tr>\n"_L1;

  metadata += u"<tr><td class=\"highlight\">"_s + tr( "Split policy" ) + u"</td><td>"_s;
  switch ( domain->splitPolicy() )
  {
    case Qgis::FieldDomainSplitPolicy::DefaultValue:
      metadata += tr( "Use default field value" );
      break;
    case Qgis::FieldDomainSplitPolicy::Duplicate:
      metadata += tr( "Duplicate field value" );
      break;
    case Qgis::FieldDomainSplitPolicy::GeometryRatio:
      metadata += tr( "Use geometry ratio" );
      break;
    case Qgis::FieldDomainSplitPolicy::UnsetField:
      metadata += tr( "Unset field" );
      break;
  }
  metadata += "</td></tr>\n"_L1;

  metadata += u"<tr><td class=\"highlight\">"_s + tr( "Merge policy" ) + u"</td><td>"_s;
  switch ( domain->mergePolicy() )
  {
    case Qgis::FieldDomainMergePolicy::DefaultValue:
      metadata += tr( "Use default field value" );
      break;
    case Qgis::FieldDomainMergePolicy::Sum:
      metadata += tr( "Sum field values" );
      break;
    case Qgis::FieldDomainMergePolicy::GeometryWeighted:
      metadata += tr( "Use geometry weighted value" );
      break;
    case Qgis::FieldDomainMergePolicy::UnsetField:
      metadata += tr( "Unset field" );
      break;
    case Qgis::FieldDomainMergePolicy::LargestGeometry:
      metadata += tr( "Largest geometry" );
      break;
    case Qgis::FieldDomainMergePolicy::MaximumValue:
      metadata += tr( "Maximum value" );
      break;
    case Qgis::FieldDomainMergePolicy::MinimumValue:
      metadata += tr( "Minimum value" );
      break;
    case Qgis::FieldDomainMergePolicy::SetToNull:
      metadata += tr( "Set attribute to NULL" );
      break;
  }

  metadata += "</table>\n<br><br>"_L1;

  switch ( domain->type() )
  {
    case Qgis::FieldDomainType::Coded:
    {
      metadata += u"<h1>"_s + tr( "Coded values" ) + u"</h1>\n<hr>\n"_s;
      metadata += "<table class=\"list-view\">\n"_L1;

      const QgsCodedFieldDomain *codedDomain = qgis::down_cast<QgsCodedFieldDomain *>( domain );
      const QList<QgsCodedValue> values = codedDomain->values();
      for ( const QgsCodedValue &value : values )
      {
        metadata += u"<tr><td class=\"highlight\">"_s + value.code().toString() + u"</td><td>"_s + value.value() + u"</td></tr>\n"_s;
      }
      metadata += "</table>\n<br><br>\n"_L1;
      break;
    }

    case Qgis::FieldDomainType::Range:
    {
      const QgsRangeFieldDomain *rangeDomain = qgis::down_cast<QgsRangeFieldDomain *>( domain );

      metadata += u"<h1>"_s + tr( "Range" ) + u"</h1>\n<hr>\n"_s;
      metadata += "<table class=\"list-view\">\n"_L1;


      metadata += u"<tr><td class=\"highlight\">"_s
                  + tr( "Minimum" )
                  + u"</td><td>"_s
                  + u"%1 %2"_s.arg( rangeDomain->minimum().toString(), rangeDomain->minimumIsInclusive() ? tr( "(inclusive)" ) : tr( "(exclusive)" ) )
                  + u"</td></tr>\n"_s;
      metadata += u"<tr><td class=\"highlight\">"_s
                  + tr( "Maximum" )
                  + u"</td><td>"_s
                  + u"%1 %2"_s.arg( rangeDomain->maximum().toString(), rangeDomain->maximumIsInclusive() ? tr( "(inclusive)" ) : tr( "(exclusive)" ) )
                  + u"</td></tr>\n"_s;

      metadata += "</table>\n<br><br>\n"_L1;
      break;
    }

    case Qgis::FieldDomainType::Glob:
    {
      const QgsGlobFieldDomain *globDomain = qgis::down_cast<QgsGlobFieldDomain *>( domain );

      metadata += u"<h1>"_s + tr( "Glob" ) + u"</h1>\n<hr>\n"_s;
      metadata += "<table class=\"list-view\">\n"_L1;

      metadata += u"<tr><td class=\"highlight\">"_s + tr( "Pattern" ) + u"</td><td>"_s + globDomain->glob() + u"</td></tr>\n"_s;

      metadata += "</table>\n<br><br>\n"_L1;
      break;
    }
  }
  return metadata;
}

QgsFieldDomainDetailsWidget::~QgsFieldDomainDetailsWidget() = default;

//
// QgsFieldDomainsDetailsWidget
//

QgsFieldDomainsDetailsWidget::QgsFieldDomainsDetailsWidget( QWidget *parent, const QString &providerKey, const QString &uri )
  : QWidget( parent )
{
  setupUi( this );

  const QString style = QgsApplication::reportStyleSheet();
  mTextBrowser->document()->setDefaultStyleSheet( style );

  try
  {
    QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( providerKey ) };
    if ( md )
    {
      std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( uri, {} ) ) };
      if ( conn && ( conn->capabilities() & QgsAbstractDatabaseProviderConnection::Capability::RetrieveFieldDomain ) )
      {
        QString domainError;
        QStringList fieldDomains;
        try
        {
          fieldDomains = conn->fieldDomainNames();
        }
        catch ( QgsProviderConnectionException &ex )
        {
          domainError = ex.what();
        }

        QString metadata = u"<html>\n<body>\n"_s;
        metadata += u"<h1>"_s + tr( "Field Domains" ) + u"</h1>\n<hr>\n"_s + u"<table class=\"list-view\">\n"_s;

        for ( const QString &name : std::as_const( fieldDomains ) )
        {
          try
          {
            std::unique_ptr<QgsFieldDomain> domain( conn->fieldDomain( name ) );
            if ( domain )
            {
              metadata += u"<tr><td class=\"highlight\">"_s + domain->name() + u"</td><td>"_s + domain->typeName() + u"</td><td>"_s + domain->description() + u"</td></tr>\n"_s;
            }
          }
          catch ( QgsProviderConnectionException &ex )
          {
            QgsMessageLog::logMessage( ex.what() );
          }
        }
        metadata += "</table>\n<br><br>\n"_L1;

        if ( !domainError.isEmpty() )
        {
          mTextBrowser->setPlainText( domainError );
        }
        else
        {
          mTextBrowser->setHtml( metadata );
        }
      }
    }
  }
  catch ( const QgsProviderConnectionException &ex )
  {
    mTextBrowser->setPlainText( ex.what() );
  }
}


//
// QgsRelationshipItemGuiProvider
//

QString QgsRelationshipItemGuiProvider::name()
{
  return u"relationship_item"_s;
}

void QgsRelationshipItemGuiProvider::populateContextMenu( QgsDataItem *item, QMenu *menu, const QList<QgsDataItem *> &, QgsDataItemGuiContext context )
{
  if ( QgsRelationshipItem *relationshipItem = qobject_cast<QgsRelationshipItem *>( item ) )
  {
    if ( QgsRelationshipsItem *relationshipsItem = qobject_cast<QgsRelationshipsItem *>( relationshipItem->parent() ) )
    {
      const QString providerKey = relationshipsItem->providerKey();
      const QString connectionUri = relationshipsItem->connectionUri();
      const QgsWeakRelation relation = relationshipItem->relation();

      // Check if relationship operations are supported
      if ( QgsProviderMetadata *md = QgsProviderRegistry::instance()->providerMetadata( providerKey ) )
      {
        std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, {} ) ) };
        if ( conn && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::UpdateRelationship ) )
        {
          QAction *editRelationshipAction = new QAction( tr( "Edit Relationship…" ), menu );

          QPointer<QgsDataItem> itemWeakPointer( item );

          connect( editRelationshipAction, &QAction::triggered, this, [md, itemWeakPointer = std::move( itemWeakPointer ), relation, connectionUri, context] {
            std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, {} ) ) };

            QgsDbRelationDialog dialog( conn.release(), QgisApp::instance() );
            dialog.setWindowTitle( tr( "Edit Relationship" ) );
            dialog.setRelationship( relation );
            if ( dialog.exec() )
            {
              QgsWeakRelation relation = dialog.relationship();
              std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, {} ) ) };
              try
              {
                conn->updateRelationship( relation );
                notify( QObject::tr( "Relationship Updated" ), QObject::tr( "Relationship '%1' was updated successfully." ).arg( relation.name() ), context, Qgis::MessageLevel::Success );
                if ( itemWeakPointer )
                {
                  itemWeakPointer->refresh();
                }
              }
              catch ( QgsProviderConnectionException &ex )
              {
                notify( QObject::tr( "Relationship Update Error" ), QObject::tr( "Error updating relationship '%1': %2" ).arg( relation.name(), ex.what() ), context, Qgis::MessageLevel::Critical );
              }
            }
          } );

          menu->addAction( editRelationshipAction );
        }
        if ( conn && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::DeleteRelationship ) )
        {
          QAction *deleteRelationshipAction = new QAction( tr( "Delete Relationship…" ), menu );

          QPointer<QgsDataItem> itemWeakPointer( item );

          connect( deleteRelationshipAction, &QAction::triggered, this, [relation, md, connectionUri, itemWeakPointer = std::move( itemWeakPointer ), context] {
            if ( QMessageBox::question( nullptr, tr( "Delete Relationship" ), tr( "Are you sure you want to delete the %1 relationship?" ).arg( relation.name() ), QMessageBox::Yes | QMessageBox::No )
                 == QMessageBox::Yes )
            {
              std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, {} ) ) };
              try
              {
                conn->deleteRelationship( relation );
                notify( QObject::tr( "Relationship Deleted" ), QObject::tr( "Relationship '%1' was deleted successfully." ).arg( relation.name() ), context, Qgis::MessageLevel::Success );
                if ( itemWeakPointer )
                {
                  itemWeakPointer->parent()->refresh();
                }
              }
              catch ( QgsProviderConnectionException &ex )
              {
                notify( QObject::tr( "Relationship Deletion Error" ), QObject::tr( "Error deleting relationship '%1': %2" ).arg( relation.name(), ex.what() ), context, Qgis::MessageLevel::Critical );
              }
            }
          } );

          menu->addAction( deleteRelationshipAction );
        }
      }
    }
  }
  else if ( qobject_cast<QgsRelationshipsItem *>( item ) || qobject_cast<QgsGeoPackageCollectionItem *>( item ) || qobject_cast<QgsFileDataCollectionItem *>( item ) )
  {
    QString providerKey;
    QString connectionUri;
    if ( QgsRelationshipsItem *relationshipsItem = qobject_cast<QgsRelationshipsItem *>( item ) )
    {
      providerKey = relationshipsItem->providerKey();
      connectionUri = relationshipsItem->connectionUri();
    }
    else if ( QgsGeoPackageCollectionItem *gpkgItem = qobject_cast<QgsGeoPackageCollectionItem *>( item ) )
    {
      providerKey = u"ogr"_s;
      connectionUri = gpkgItem->path().remove( u"gpkg:/"_s );
    }
    else if ( QgsFileDataCollectionItem *fileItem = qobject_cast<QgsFileDataCollectionItem *>( item ) )
    {
      providerKey = u"ogr"_s;
      connectionUri = fileItem->path();
    }

    // Check if relationship creation is supported
    QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( providerKey ) };
    if ( md )
    {
      std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, {} ) ) };

      if ( conn && conn->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Capability::AddRelationship ) )
      {
        QAction *createRelationshipAction = new QAction( tr( "New Relationship…" ), menu );

        connect( createRelationshipAction, &QAction::triggered, this, [itemWeakPointer = QPointer<QgsDataItem>( item ), context, md, connectionUri] {
          std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, {} ) ) };

          if ( conn->tables().isEmpty() )
          {
            notify( QString(), QObject::tr( "Relationships cannot be created in an empty database" ), context, Qgis::MessageLevel::Warning );
            return;
          }

          QgsDbRelationDialog dialog( conn.release(), QgisApp::instance() );
          dialog.setWindowTitle( tr( "New Relationship" ) );
          if ( dialog.exec() )
          {
            QgsWeakRelation relation = dialog.relationship();
            std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( connectionUri, {} ) ) };
            try
            {
              conn->addRelationship( relation );
              notify( QObject::tr( "New Relationship Created" ), QObject::tr( "Relationship '%1' was created successfully." ).arg( relation.name() ), context, Qgis::MessageLevel::Success );
              if ( itemWeakPointer )
              {
                itemWeakPointer->refresh();
              }
            }
            catch ( QgsProviderConnectionException &ex )
            {
              notify( QObject::tr( "Relationship Creation Error" ), QObject::tr( "Error creating new relationship '%1': %2" ).arg( relation.name(), ex.what() ), context, Qgis::MessageLevel::Critical );
            }
          }
        } );

        menu->addAction( createRelationshipAction );
      }
    }
  }
}

QWidget *QgsRelationshipItemGuiProvider::createParamWidget( QgsDataItem *item, QgsDataItemGuiContext )
{
  if ( QgsRelationshipItem *relationshipItem = qobject_cast<QgsRelationshipItem *>( item ) )
  {
    return new QgsRelationshipDetailsWidget( nullptr, relationshipItem->relation() );
  }
  else if ( QgsRelationshipsItem *relationsItem = qobject_cast<QgsRelationshipsItem *>( item ) )
  {
    return new QgsRelationshipsDetailsWidget( nullptr, relationsItem->providerKey(), relationsItem->connectionUri(), relationsItem->schema(), relationsItem->tableName() );
  }
  else
  {
    return nullptr;
  }
}

//
// QgsRelationshipDetailsWidget
//

QgsRelationshipDetailsWidget::QgsRelationshipDetailsWidget( QWidget *parent, const QgsWeakRelation &relation )
  : QWidget( parent )
  , mRelation( relation )
{
  setupUi( this );

  const QString style = QgsApplication::reportStyleSheet();
  mTextBrowser->document()->setDefaultStyleSheet( style );


  QString metadata = u"<html>\n<body>\n"_s;
  metadata += htmlMetadata( mRelation, mRelation.name() );

  mTextBrowser->setHtml( metadata );
}

QString QgsRelationshipDetailsWidget::htmlMetadata( const QgsWeakRelation &relation, const QString &title )
{
  QString metadata;
  metadata += u"<h1>"_s + title + u"</h1>\n<hr>\n"_s + u"<table class=\"list-view\">\n"_s;

  if ( title != relation.name() )
    metadata += u"<tr><td class=\"highlight\">"_s + tr( "Name" ) + u"</td><td>"_s + relation.name() + u"</td></tr>\n"_s;

  if ( relation.cardinality() != Qgis::RelationshipCardinality::ManyToMany )
  {
    metadata += u"<tr><td class=\"highlight\">"_s + tr( "Tables" ) + u"</td><td>"_s + u"%1 → %2"_s.arg( relation.referencedLayerName(), relation.referencingLayerName() ) + u"</td></tr>\n"_s;

    metadata += u"<tr><td class=\"highlight\">"_s + tr( "Fields" ) + u"</td><td>"_s;
    QStringList fieldMetadata;
    for ( int i = 0; i < std::min( relation.referencedLayerFields().size(), relation.referencingLayerFields().size() ); ++i )
    {
      fieldMetadata << u"%1.%2 → %3.%4"_s.arg( relation.referencedLayerName(), relation.referencedLayerFields().at( i ), relation.referencingLayerName(), relation.referencingLayerFields().at( i ) );
    }
    metadata += fieldMetadata.join( "<br>"_L1 );
    metadata += "</td></tr>\n"_L1;
  }
  else
  {
    metadata += u"<tr><td class=\"highlight\">"_s
                + tr( "Tables" )
                + u"</td><td>"_s
                + u"%1 → %2 → %3"_s.arg( relation.referencedLayerName(), relation.mappingTableName(), relation.referencingLayerName() )
                + u"</td></tr>\n"_s;

    metadata += u"<tr><td class=\"highlight\">"_s + tr( "Fields" ) + u"</td><td>"_s;
    QStringList fieldMetadata;
    for ( int i = 0; i < std::min( relation.referencedLayerFields().size(), relation.mappingReferencedLayerFields().size() ); ++i )
    {
      fieldMetadata << u"%1.%2 → %3.%4"_s.arg( relation.referencedLayerName(), relation.referencedLayerFields().at( i ), relation.mappingTableName(), relation.mappingReferencedLayerFields().at( i ) );
    }
    for ( int i = 0; i < std::min( relation.referencingLayerFields().size(), relation.mappingReferencingLayerFields().size() ); ++i )
    {
      fieldMetadata << u"%1.%2 → %3.%4"_s.arg( relation.mappingTableName(), relation.mappingReferencingLayerFields().at( i ), relation.referencingLayerName(), relation.referencingLayerFields().at( i ) );
    }
    metadata += fieldMetadata.join( "<br>"_L1 );
    metadata += "</td></tr>\n"_L1;
  }

  metadata += u"<tr><td class=\"highlight\">"_s + tr( "Cardinality" ) + u"</td><td>"_s + QgsRelation::cardinalityToDisplayString( relation.cardinality() ) + u"</td></tr>\n"_s;
  metadata += u"<tr><td class=\"highlight\">"_s + tr( "Strength" ) + u"</td><td>"_s + QgsRelation::strengthToDisplayString( relation.strength() ) + u"</td></tr>\n"_s;

  if ( !relation.forwardPathLabel().isEmpty() )
    metadata += u"<tr><td class=\"highlight\">"_s + tr( "Forward label" ) + u"</td><td>"_s + relation.forwardPathLabel() + u"</td></tr>\n"_s;
  if ( !relation.backwardPathLabel().isEmpty() )
    metadata += u"<tr><td class=\"highlight\">"_s + tr( "Backward label" ) + u"</td><td>"_s + relation.backwardPathLabel() + u"</td></tr>\n"_s;

  if ( !relation.relatedTableType().isEmpty() )
    metadata += u"<tr><td class=\"highlight\">"_s + tr( "Relation type" ) + u"</td><td>"_s + relation.relatedTableType() + u"</td></tr>\n"_s;

  metadata += "</table>"_L1;

  return metadata;
}

QgsRelationshipDetailsWidget::~QgsRelationshipDetailsWidget() = default;

//
// QgsRelationshipsDetailsWidget
//

QgsRelationshipsDetailsWidget::QgsRelationshipsDetailsWidget( QWidget *parent, const QString &providerKey, const QString &uri, const QString &schema, const QString &tableName )
  : QWidget( parent )
{
  setupUi( this );

  const QString style = QgsApplication::reportStyleSheet();
  mTextBrowser->document()->setDefaultStyleSheet( style );

  try
  {
    QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( providerKey ) };
    if ( md )
    {
      std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( uri, {} ) ) };
      if ( conn && ( conn->capabilities() & QgsAbstractDatabaseProviderConnection::Capability::RetrieveRelationships ) )
      {
        QString relationError;
        QList<QgsWeakRelation> relationships;
        try
        {
          relationships = conn->relationships( schema, tableName );
        }
        catch ( QgsProviderConnectionException &ex )
        {
          relationError = ex.what();
        }

        QString metadata = u"<html>\n<body>\n"_s;
        metadata += u"<h1>"_s + tr( "Relationships" ) + u"</h1>\n<hr>\n"_s + u"<table width=\"100%\" class=\"tabular-view\">\n"_s;

        int i = 0;

        for ( const QgsWeakRelation &relation : std::as_const( relationships ) )
        {
          QString rowClass;
          if ( i % 2 )
            rowClass = u"class=\"odd-row\""_s;

          metadata += u"<tr %1><td class=\"highlight\">"_s.arg( rowClass )
                      + relation.name()
                      + u"</td><td>"_s
                      + relation.referencedLayerName()
                      + u" → "_s
                      + relation.referencingLayerName()
                      + u"</td><td>"_s
                      + QObject::tr( "%1 (%2)" ).arg( QgsRelation::cardinalityToDisplayString( relation.cardinality() ), QgsRelation::strengthToDisplayString( relation.strength() ) )
                      + u"</td></tr>\n"_s;
          i++;
        }
        metadata += "</table>\n<br><br>\n"_L1;

        if ( !relationError.isEmpty() )
        {
          mTextBrowser->setPlainText( relationError );
        }
        else
        {
          mTextBrowser->setHtml( metadata );
        }
      }
    }
  }
  catch ( const QgsProviderConnectionException &ex )
  {
    mTextBrowser->setPlainText( ex.what() );
  }
}


//
// QgsFieldsDetailsWidget
//

QgsFieldsDetailsWidget::QgsFieldsDetailsWidget( QWidget *parent, const QString &providerKey, const QString &uri, const QString &schema, const QString &tableName )
  : QWidget( parent )
{
  setupUi( this );

  const QString style = QgsApplication::reportStyleSheet();
  mTextBrowser->document()->setDefaultStyleSheet( style );

  try
  {
    QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( providerKey ) };
    if ( md )
    {
      QString metadata = u"<html>\n<body>\n"_s;

      std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( uri, {} ) ) };
      if ( conn )
      {
        const QgsFields fields = conn->fields( schema, tableName );
        metadata += u"<h1>"_s + tr( "Fields" ) + u"</h1>\n<hr>\n"_s + u"<table class=\"list-view\">\n"_s;

        // count fields
        metadata += u"<tr><td class=\"highlight\">"_s + tr( "Count" ) + u"</td><td>"_s + QString::number( fields.size() ) + u"</td></tr>\n"_s;

        metadata += "</table>\n<br><table width=\"100%\" class=\"tabular-view\">\n"_L1;
        metadata += "<tr><th>"_L1 + tr( "Field" ) + "</th><th>"_L1 + tr( "Type" ) + "</th><th>"_L1 + tr( "Length" ) + "</th><th>"_L1 + tr( "Precision" ) + "</th><th>"_L1 + tr( "Comment" ) + "</th></tr>\n"_L1;

        for ( int i = 0; i < fields.size(); ++i )
        {
          QgsField myField = fields.at( i );
          QString rowClass;
          if ( i % 2 )
            rowClass = u"class=\"odd-row\""_s;
          metadata += "<tr "_L1
                      + rowClass
                      + "><td>"_L1
                      + myField.displayNameWithAlias()
                      + "</td><td>"_L1
                      + myField.typeName()
                      + "</td><td>"_L1
                      + QString::number( myField.length() )
                      + "</td><td>"_L1
                      + QString::number( myField.precision() )
                      + "</td><td>"_L1
                      + myField.comment()
                      + "</td></tr>\n"_L1;
        }
        metadata += "</table>\n<br><br>\n"_L1;

        mTextBrowser->setHtml( metadata );
      }
      else
      {
        mTextBrowser->setPlainText( tr( "Could not load layer fields" ) );
      }
    }
  }
  catch ( const QgsProviderConnectionException &ex )
  {
    mTextBrowser->setPlainText( ex.what() );
  }
}

//
// QgsFieldDetailsWidget
//

QgsFieldDetailsWidget::QgsFieldDetailsWidget( QWidget *parent, const QString &providerKey, const QString &uri, const QString &, const QString &, const QgsField &field )
  : QWidget( parent )
{
  setupUi( this );

  const QString style = QgsApplication::reportStyleSheet();
  mTextBrowser->document()->setDefaultStyleSheet( style );

  QgsProviderMetadata *md { QgsProviderRegistry::instance()->providerMetadata( providerKey ) };
  if ( md )
  {
    QString metadata = u"<html>\n<body>\n"_s;

    metadata += u"<h1>"_s + field.name() + u"</h1>\n<hr>\n"_s + u"<table class=\"list-view\">\n"_s;

    metadata += u"<tr><td class=\"highlight\">"_s + tr( "Alias" ) + u"</td><td>"_s + field.alias() + u"</td></tr>\n"_s;
    metadata += u"<tr><td class=\"highlight\">"_s + tr( "Type" ) + u"</td><td>"_s + field.displayType() + u"</td></tr>\n"_s;
    metadata += u"<tr><td class=\"highlight\">"_s + tr( "Comment" ) + u"</td><td>"_s + field.comment() + u"</td></tr>\n"_s;

    metadata += "</table>\n<br><br>\n"_L1;
    if ( !field.constraints().domainName().isEmpty() )
    {
      std::unique_ptr<QgsAbstractDatabaseProviderConnection> conn { static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( uri, {} ) ) };
      bool foundDomainMetadata = false;
      try
      {
        // try to retrieve full domain details if possible
        std::unique_ptr<QgsFieldDomain> domain( conn->fieldDomain( field.constraints().domainName() ) );
        if ( domain )
        {
          metadata += QgsFieldDomainDetailsWidget::htmlMetadata( domain.get(), tr( "Domain" ) );
          foundDomainMetadata = true;
        }
      }
      catch ( const QgsProviderConnectionException & )
      {}

      if ( !foundDomainMetadata )
      {
        metadata += u"<h1>"_s + tr( "Domain" ) + u"</h1>\n<hr>\n"_s + u"<table class=\"list-view\">\n"_s;
        metadata += u"<tr><td class=\"highlight\">"_s + tr( "Name" ) + u"</td><td>"_s + field.constraints().domainName() + u"</td></tr>\n"_s;
        metadata += "</table>\n<br><br>\n"_L1;
      }
    }
    mTextBrowser->setHtml( metadata );
  }
  else
  {
    mTextBrowser->setPlainText( tr( "Could not load field" ) );
  }
}
