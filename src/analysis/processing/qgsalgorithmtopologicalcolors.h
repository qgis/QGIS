/***************************************************************************
                         qgsalgorithmtopologicalcolors.h
                         ---------------------
    begin                : December 2026
    copyright            : (C) 2026 by Nyall Dawson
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

#ifndef QGSALGORITHMTOPOLOGICALCOLORS_H
#define QGSALGORITHMTOPOLOGICALCOLORS_H


#include "qgis_sip.h"
#include "qgsprocessingalgorithm.h"

#define SIP_NO_FILE

class QgsGraph;

///@cond PRIVATE

/**
 * Native topological coloring algorithm.
 */
class QgsTopologicalColoringAlgorithm : public QgsProcessingAlgorithm
{
  public:
    QgsTopologicalColoringAlgorithm() = default;
    void initAlgorithm( const QVariantMap &configuration = QVariantMap() ) override;
    QString name() const override;
    QString displayName() const override;
    QStringList tags() const override;
    QString group() const override;
    QString groupId() const override;
    QString shortDescription() const override;
    QString shortHelpString() const override;
    QList<QgsAcademicReference> academicReferences() const override;
    QgsTopologicalColoringAlgorithm *createInstance() const override SIP_FACTORY;

  protected:
    QVariantMap processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback ) override;

  private:
    static QgsGraph computeGraph( const QHash< QgsFeatureId, QgsFeature > &features, QgsProcessingFeedback *feedback, double minDistance, QHash< QgsFeatureId, qsizetype > &featureIdToVertexId );
};

///@endcond PRIVATE

#endif // QGSALGORITHMTOPOLOGICALCOLORS_H
