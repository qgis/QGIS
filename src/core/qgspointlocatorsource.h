/***************************************************************************
  qgspointlocatorsource.h
  --------------------------------------
  Date                 : September 2026
  Copyright            : (C) 2026 by the QGIS project
  Email                : info at qgis dot org
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef QGSPOINTLOCATORSOURCE_H
#define QGSPOINTLOCATORSOURCE_H

/// @cond PRIVATE

//
//  W A R N I N G
//  -------------
//
// This file is not part of the QGIS API.  It exists purely as an
// implementation detail.  This header file may change from version to
// version without notice, or even be removed.
//


#include <memory>

#include "qgsfeatureid.h"
#include "qgsgeometry.h"

#include <QHash>
#include <QString>
#include <QVector>

#define SIP_NO_FILE

class QgsVectorLayer;
class QgsAnnotationLayer;
class QgsRectangle;
class QgsRenderContext;
class QgsFeatureRenderer;
class QgsVectorLayerFeatureSource;
class QgsCoordinateTransform;
class QgsFeedback;

/**
 * \ingroup core
 * \brief Abstract source of snappable geometries for QgsPointLocator.
 *
 * snappableGeometries() may run on a worker thread, so anything read from the layer
 * must be captured on the main thread, in the constructor.
 *
 * \note not available in Python bindings
 * \since QGIS 4.4
 */
class QgsPointLocatorSource
{
  public:
    virtual ~QgsPointLocatorSource() = default;

    //! A snappable geometry and its feature id
    struct Geometry
    {
        QgsFeatureId id = 0;
        QgsGeometry geometry;
    };

    /**
     * Returns the snappable geometries transformed with \a transform, limited to \a extent
     * and to \a maxFeaturesToIndex geometries (-1 for no limit).
     *
     * Sets \a ok to FALSE if the limit was exceeded or \a feedback was canceled.
     */
    virtual QVector<Geometry> snappableGeometries( const QgsRectangle *extent, const QgsCoordinateTransform &transform, int maxFeaturesToIndex, bool &ok, QgsFeedback *feedback = nullptr ) = 0;

    //! Returns the annotation item id for feature \a id, or an empty string
    virtual QString itemId( QgsFeatureId ) const { return QString(); }

    //! Returns an identifier for the source, used in the indexing task name
    virtual QString id() const = 0;

    //! Releases resources only needed while building the index
    virtual void releaseIndexingResources() {}
};

/**
 * \ingroup core
 * \brief QgsPointLocatorSource backed by a vector layer.
 * \note not available in Python bindings
 * \since QGIS 4.4
 */
class QgsPointLocatorVectorSource : public QgsPointLocatorSource
{
  public:
    //! Constructs a source for \a layer, must be called on the main thread
    QgsPointLocatorVectorSource( QgsVectorLayer *layer, const QgsRenderContext *context );
    ~QgsPointLocatorVectorSource() override;

    QVector<Geometry> snappableGeometries( const QgsRectangle *extent, const QgsCoordinateTransform &transform, int maxFeaturesToIndex, bool &ok, QgsFeedback *feedback = nullptr ) override;
    QString id() const override;
    void releaseIndexingResources() override;

  private:
    std::unique_ptr<QgsRenderContext> mContext;
    std::unique_ptr<QgsFeatureRenderer> mRenderer;
    std::unique_ptr<QgsVectorLayerFeatureSource> mSource;
};

/**
 * \ingroup core
 * \brief QgsPointLocatorSource backed by an annotation layer.
 *
 * \note not available in Python bindings
 * \since QGIS 4.4
 */
class QgsPointLocatorAnnotationSource : public QgsPointLocatorSource
{
  public:
    //! Constructs a source for \a layer, must be called on the main thread
    explicit QgsPointLocatorAnnotationSource( QgsAnnotationLayer *layer );

    QVector<Geometry> snappableGeometries( const QgsRectangle *extent, const QgsCoordinateTransform &transform, int maxFeaturesToIndex, bool &ok, QgsFeedback *feedback = nullptr ) override;
    QString itemId( QgsFeatureId id ) const override { return mItemIds.value( id ); }
    QString id() const override { return mLayerId; }
    void releaseIndexingResources() override;

  private:
    QString mLayerId;
    //! Snap geometries in layer CRS, freed by releaseIndexingResources()
    QHash<QgsFeatureId, QgsGeometry> mSnapshot;
    //! Annotation item id per feature id
    QHash<QgsFeatureId, QString> mItemIds;
};

/// @endcond

#endif // QGSPOINTLOCATORSOURCE_H
