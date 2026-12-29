/***************************************************************************
                         qgsalgorithmexporttodatabase.h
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

#ifndef QGSALGORITHMEXPORTTODATABASE_H
#define QGSALGORITHMEXPORTTODATABASE_H


#include "qgis_sip.h"
#include "qgsabstractdatabaseproviderconnection.h"
#include "qgsapplication.h"
#include "qgsprocessingalgorithm.h"
#include "qgsvectorlayerexporter.h"

#include <QString>

#define SIP_NO_FILE

using namespace Qt::StringLiterals;

///@cond PRIVATE

/**
 * Native Export to database algorithm.
 */
class QgsExportToDatabaseAlgorithm : public QgsProcessingAlgorithm
{
  public:
    QgsExportToDatabaseAlgorithm() = default;
    void initAlgorithm( const QVariantMap &configuration = QVariantMap() ) override;
    QString name() const override;
    QString displayName() const override;
    QStringList tags() const override;
    QString group() const override;
    QString groupId() const override;
    QString shortHelpString() const override;
    QString shortDescription() const override;
    QgsExportToDatabaseAlgorithm *createInstance() const override SIP_FACTORY;

  protected:
    bool prepareAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback * ) override;
    QVariantMap processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback ) override;

  private:
    std::unique_ptr<QgsProcessingFeatureSource> mSource;
    std::unique_ptr<QgsAbstractDatabaseProviderConnection> mConn;
    QString mProviderName;
    QString mSchema;
    QString mTable = QString();
    QString mPrimaryKeyField = u"id"_s;
    QString mGeomColumn;
    bool mCreateIndex = true;
    bool mOverwrite = true;
    QMap<QString, QVariant> mOptions;
};

///@endcond PRIVATE

#endif // QGSALGORITHMEXPORTTODATABASE_H
