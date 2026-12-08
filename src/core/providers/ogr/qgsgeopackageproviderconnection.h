/***************************************************************************
  QgsGeoPackageProviderConnection.h - QgsGeoPackageProviderConnection

 ---------------------
 begin                : 6.8.2019
 copyright            : (C) 2019 by Alessandro Pasotti
 email                : elpaso at itopen dot it
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef QGSGEOPACKAGEPROVIDERCONNECTION_H
#define QGSGEOPACKAGEPROVIDERCONNECTION_H

#include "qgsabstractdatabaseproviderconnection.h"
#include "qgsogrproviderconnection.h"

#define SIP_NO_FILE

///@cond PRIVATE

class CORE_EXPORT QgsGeoPackageProviderConnection : public QgsOgrProviderConnection
{
  public:
    QgsGeoPackageProviderConnection( const QString &name );
    QgsGeoPackageProviderConnection( const QString &uri, const QVariantMap &configuration );


    // QgsAbstractProviderConnection interface
  public:
    void store( const QString &name ) const override;
    void remove( const QString &name ) const override;
    QgsAbstractDatabaseProviderConnection::TableProperty table( const QString &schema, const QString &table, QgsFeedback *feedback = nullptr ) const override;
    QString tableUri( const QString &schema, const QString &name ) const override;
    void dropRasterTable( const QString &schema, const QString &name ) const override;
    void renameVectorTable( const QString &schema, const QString &name, const QString &newName ) const override;
#if GDAL_VERSION_NUM >= GDAL_COMPUTE_VERSION( 3, 10, 0 )
    void renameRasterTable( const QString &schema, const QString &name, const QString &newName ) const override;
#endif
    void vacuum( const QString &schema, const QString &name ) const override;
    void createSpatialIndex(
      const QString &schema, const QString &name, const QgsAbstractDatabaseProviderConnection::SpatialIndexOptions &options = QgsAbstractDatabaseProviderConnection::SpatialIndexOptions()
    ) const override;
    bool spatialIndexExists( const QString &schema, const QString &name, const QString &geometryColumn ) const override;
    void deleteSpatialIndex( const QString &schema, const QString &name, const QString &geometryColumn ) const override;
    void createIndex( const QString &schema, const QString &table, const QString &column, const QString &name ) const override;
    QMap<QString, QStringList> tableIndexes( const QString &schema, const QString &table ) const override;
    void deleteIndex( const QString &schema, const QString &table, const QString &name ) const override;
    QList<QgsAbstractDatabaseProviderConnection::TableProperty> tables( const QString &schema = QString(), const TableFlags &flags = TableFlags(), QgsFeedback *feedback = nullptr ) const override;
    QIcon icon() const override;
    QgsFields fields( const QString &schema, const QString &table, QgsFeedback *feedback = nullptr ) const override;
    QMultiMap<Qgis::SqlKeywordCategory, QStringList> sqlDictionary() override;
    QList< Qgis::FieldDomainType > supportedFieldDomainTypes() const override;
    QList<QgsLayerMetadataProviderResult> searchLayerMetadata(
      const QgsMetadataSearchContext &searchContext, const QString &searchString, const QgsRectangle &geographicExtent, QgsFeedback *feedback
    ) const override;
    Qgis::DatabaseProviderTableImportCapabilities tableImportCapabilities() const override;

  protected:
    QString databaseQueryLogIdentifier() const override;
    QString primaryKeyColumnName( const QString &table ) const override;

  private:
    void setDefaultCapabilities();
    void renameTablePrivate( const QString &schema, const QString &name, const QString &newName ) const;
};


///@endcond
#endif // QGSGEOPACKAGEPROVIDERCONNECTION_H
