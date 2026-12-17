/***************************************************************************

               ----------------------------------------------------
              date                 : 16.5.2019
              copyright            : (C) 2019 by Matthias Kuhn
              email                : matthias@opengis.ch
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qgstemplateprojectsmodel.h"

#include <memory>

#include "qgis.h"
#include "qgisapp.h"
#include "qgsapplication.h"
#include "qgsproject.h"
#include "qgssettingsregistrycore.h"
#include "qgsziputils.h"

#include <QApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QPainter>
#include <QString>
#include <QUrl>

#include "moc_qgstemplateprojectsmodel.cpp"

using namespace Qt::StringLiterals;

QgsTemplateProjectsModel::QgsTemplateProjectsModel( QObject *parent )
  : QStandardItemModel( parent )
{
  setColumnCount( 1 );

  const QColor canvasColor = QgsSettingsRegistryCore::settingsDefaultCanvasColor->value();

  QString defaultProjectfileName = QgsApplication::qgisSettingsDirPath() + u"project_default.qgs"_s;
  const bool hasDefaultProject = QgisApp::settingsNewProjectDefault->value() && QFileInfo::exists( defaultProjectfileName );

  QStandardItem *emptyProjectItem = new QStandardItem();
  emptyProjectItem->setData( false, static_cast<int>( CustomRole::WritableRole ) );
  emptyProjectItem->setData( canvasColor, static_cast<int>( CustomRole::CanvasColorRole ) );
  if ( hasDefaultProject )
  {
    emptyProjectItem->setData( static_cast<int>( TemplateType::Default ), static_cast<int>( CustomRole::TypeRole ) );
    emptyProjectItem->setData( tr( "Default Project" ), static_cast<int>( CustomRole::TitleRole ) );
  }
  else
  {
    emptyProjectItem->setData( static_cast<int>( TemplateType::Blank ), static_cast<int>( CustomRole::TypeRole ) );
    emptyProjectItem->setData( tr( "Blank Project" ), static_cast<int>( CustomRole::TitleRole ) );
  }
  connect( QgsProject::instance(), &QgsProject::crsChanged, this, [emptyProjectItem]() {
    emptyProjectItem->setData( QgsProject::instance()->crs().userFriendlyIdentifier(), static_cast<int>( CustomRole::CrsRole ) );
  } );
  emptyProjectItem->setData( QgsProject::instance()->crs().userFriendlyIdentifier(), static_cast<int>( CustomRole::CrsRole ) );
  emptyProjectItem->setFlags( Qt::ItemFlag::ItemIsSelectable | Qt::ItemFlag::ItemIsEnabled );
  appendRow( emptyProjectItem );

  emptyProjectItem = new QStandardItem();
  emptyProjectItem->setData( false, static_cast<int>( CustomRole::WritableRole ) );
  emptyProjectItem->setData( canvasColor, static_cast<int>( CustomRole::CanvasColorRole ) );
  emptyProjectItem->setData( static_cast<int>( TemplateType::Basemap ), static_cast<int>( CustomRole::TypeRole ) );
  emptyProjectItem->setData( tr( "OpenStreetMap Basemap" ), static_cast<int>( CustomRole::TitleRole ) );
  emptyProjectItem->setData( QgsCoordinateReferenceSystem( u"EPSG:3857"_s ).userFriendlyIdentifier(), static_cast<int>( CustomRole::CrsRole ) );
  emptyProjectItem->setFlags( Qt::ItemFlag::ItemIsSelectable | Qt::ItemFlag::ItemIsEnabled );
  appendRow( emptyProjectItem );

  reload();
}

QHash<int, QByteArray> QgsTemplateProjectsModel::roleNames() const
{
  QHash<int, QByteArray> roles = QStandardItemModel::roleNames();
  roles[static_cast<int>( CustomRole::TypeRole )] = "Type";
  roles[static_cast<int>( CustomRole::TitleRole )] = "Title";
  roles[static_cast<int>( CustomRole::PathRole )] = "TemplatePath";
  roles[static_cast<int>( CustomRole::NativePathRole )] = "TemplateNativePath"; //#spellok
  roles[static_cast<int>( CustomRole::CrsRole )] = "Crs";
  roles[static_cast<int>( CustomRole::PreviewImagePathRole )] = "PreviewImagePath";
  roles[static_cast<int>( CustomRole::WritableRole )] = "Writable";
  roles[static_cast<int>( CustomRole::CanvasColorRole )] = "CanvasColor";
  roles[static_cast<int>( CustomRole::SectionRole )] = "Section";
  return roles;
}

QList<std::pair<QString, QString>> QgsTemplateProjectsModel::labelledTemplatePaths()
{
  const QStringList templatePaths = QgsApplication::projectTemplatePaths();

  QSet<QString> directoryNames;
  bool duplicateFound = false;
  for ( const QString &templatePath : templatePaths )
  {
    const QString dirName = QDir( templatePath ).dirName();
    if ( directoryNames.contains( dirName ) )
    {
      duplicateFound = true;
      break;
    }
    directoryNames << dirName;
  }

  QList<std::pair<QString, QString>> result;
  result.reserve( templatePaths.size() );
  for ( const QString &templatePath : templatePaths )
  {
    result.append( { duplicateFound ? QDir::toNativeSeparators( templatePath ) : QDir( templatePath ).dirName(), templatePath } );
  }
  return result;
}

void QgsTemplateProjectsModel::reload()
{
  // Skip the first two rows (blank/default and OSM basemap new project) and remove file templates only
  for ( int i = rowCount() - 2; i >= 0; --i )
  {
    if ( index( i, 0 ).data( static_cast<int>( CustomRole::TypeRole ) ).toInt() == static_cast<int>( TemplateType::File ) )
    {
      removeRow( i );
    }
  }

  // Use default canvas color when preview image is missing
  const QColor canvasColor = QgsSettingsRegistryCore::settingsDefaultCanvasColor->value();
  QString defaultProjectfileName = QgsApplication::qgisSettingsDirPath() + u"project_default.qgs"_s;
  const bool hasDefaultProject = QgisApp::settingsNewProjectDefault->value() && QFileInfo::exists( defaultProjectfileName );

  QModelIndex newProjectIndex = index( 0, 0 );
  setData( newProjectIndex, canvasColor, static_cast<int>( CustomRole::CanvasColorRole ) );
  if ( hasDefaultProject )
  {
    setData( newProjectIndex, static_cast<int>( TemplateType::Default ), static_cast<int>( CustomRole::TypeRole ) );
    setData( newProjectIndex, tr( "Default Project" ), static_cast<int>( CustomRole::TitleRole ) );
  }
  else
  {
    setData( newProjectIndex, static_cast<int>( TemplateType::Blank ), static_cast<int>( CustomRole::TypeRole ) );
    setData( newProjectIndex, tr( "Blank Project" ), static_cast<int>( CustomRole::TitleRole ) );
  }

  int row = 0;
  for ( const std::pair<QString, QString> &labelsPaths : QgsTemplateProjectsModel::labelledTemplatePaths() )
  {
    QString section = labelsPaths.first;
    QString templatePath = labelsPaths.second;
    const QDir dir( templatePath );
    if ( !dir.exists() )
      continue;

    const QFileInfoList files = dir.entryInfoList( QStringList() << u"*.qgs"_s << u"*.qgz"_s );
    for ( const QFileInfo &file : files )
    {
      auto item = std::make_unique<QStandardItem>( file.fileName() );
      item->setData( file.isWritable(), static_cast<int>( CustomRole::WritableRole ) );
      item->setData( canvasColor, static_cast<int>( CustomRole::CanvasColorRole ) );
      item->setData( static_cast<int>( TemplateType::File ), static_cast<int>( CustomRole::TypeRole ) );

      const QString fileId = QCryptographicHash::hash( file.filePath().toUtf8(), QCryptographicHash::Sha224 ).toHex();

      QStringList unzippedFiles;
      QDir().mkpath( mTemporaryDir.filePath( fileId ) );

      QgsZipUtils::unzip( file.filePath(), mTemporaryDir.filePath( fileId ), unzippedFiles );

      const QString filename( mTemporaryDir.filePath( fileId ) + QDir::separator() + u"preview.png"_s );
      item->setData( QFileInfo::exists( filename ) ? QUrl::fromLocalFile( filename ) : QString(), static_cast<int>( CustomRole::PreviewImagePathRole ) );
      item->setData( file.baseName(), static_cast<int>( CustomRole::TitleRole ) );
      item->setData( file.filePath(), static_cast<int>( CustomRole::NativePathRole ) );
      item->setData( section, static_cast<int>( CustomRole::SectionRole ) );

      item->setFlags( Qt::ItemFlag::ItemIsSelectable | Qt::ItemFlag::ItemIsEnabled );
      insertRow( row++, item.release() );
    }
  }
}
