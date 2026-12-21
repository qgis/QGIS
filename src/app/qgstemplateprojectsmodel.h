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

#ifndef QGSTEMPLATEPROJECTSMODEL_H
#define QGSTEMPLATEPROJECTSMODEL_H

#include <utility>

#include <QFileSystemWatcher>
#include <QStandardItemModel>
#include <QTemporaryDir>

class QgsTemplateProjectsModel : public QStandardItemModel
{
    Q_OBJECT

  public:
    /**
     * Custom model roles.
     * \since QGIS 4.0
     */
    enum class CustomRole : int
    {
      TypeRole = Qt::UserRole + 1,
      TitleRole,
      PathRole,
      NativePathRole,
      CrsRole,
      PreviewImagePathRole,
      WritableRole,
      CanvasColorRole,
      SectionRole,
    };
    Q_ENUM( CustomRole )

    /**
     * Template types
     * \since QGIS 4.0
     */
    enum class TemplateType : int
    {
      Blank,
      Default,
      Basemap,
      File,
    };
    Q_ENUM( TemplateType )

    QgsTemplateProjectsModel( QObject *parent = nullptr );

    QHash<int, QByteArray> roleNames() const override;

    /**
     * Removes all file templates and refills the model with the templates found in the
     * directories returned by QgsApplication::projectTemplatePaths()
     */
    void reload();

    /**
     * Returns the configured template directories as (label, path) pairs, in configuration order.
     * All the labels are the directory name, or the full native path when several directories share the same name.
     */
    static QList<std::pair<QString, QString>> labelledTemplatePaths();

  private:
    QTemporaryDir mTemporaryDir;
};


#endif // QGSTEMPLATEPROJECTSMODEL_H
