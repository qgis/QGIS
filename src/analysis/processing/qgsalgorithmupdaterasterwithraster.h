/***************************************************************************
                         qgsalgorithmupdaterasterwithraster.h
                         ---------------------
    begin                : November 2026
    copyright            : (C) 2026 by Dominik Cindric
    email                : viper dot miniq at gmail dot com
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef QGSALGORITHMUPDATERASTERWITHRASTER_H
#define QGSALGORITHMUPDATERASTERWITHRASTER_H


#include "qgis_sip.h"
#include "qgscoordinatereferencesystem.h"
#include "qgsprocessingalgorithm.h"

#define SIP_NO_FILE

///@cond PRIVATE

/**
 * Native update raster with raster algorithm: replaces the values of a base raster
 * with those of an update raster, blending the two over a band along the edge of the
 * updated area.
 */
class QgsUpdateRasterWithRasterAlgorithm : public QgsProcessingAlgorithm
{
  public:
    QgsUpdateRasterWithRasterAlgorithm() = default;
    void initAlgorithm( const QVariantMap &configuration = QVariantMap() ) override;
    QString name() const override;
    QString displayName() const override;
    QStringList tags() const override;
    QString group() const override;
    QString groupId() const override;
    QString shortHelpString() const override;
    QString shortDescription() const override;
    QgsUpdateRasterWithRasterAlgorithm *createInstance() const override SIP_FACTORY;
    bool checkParameterValues( const QVariantMap &parameters, QgsProcessingContext &context, QString *message ) const override;

  protected:
    bool prepareAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback ) override;
    QVariantMap processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback ) override;

  private:
    QString mBaseSource;
    QString mUpdateSource;
    QgsCoordinateReferenceSystem mUpdateCrs;
    double mUpdatePixelSize = 0;
};

///@endcond PRIVATE

#endif // QGSALGORITHMUPDATERASTERWITHRASTER_H
