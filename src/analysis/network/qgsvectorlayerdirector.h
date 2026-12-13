/***************************************************************************
  qgsvectorlayerdirector.h
  --------------------------------------
  Date                 : 2010-10-20
  Copyright            : (C) 2010 by Yakushev Sergey
  Email                : YakushevS <at> list.ru
****************************************************************************
*                                                                          *
*   This program is free software; you can redistribute it and/or modify   *
*   it under the terms of the GNU General Public License as published by   *
*   the Free Software Foundation; either version 2 of the License, or      *
*   (at your option) any later version.                                    *
*                                                                          *
***************************************************************************/

#ifndef QGSVECTORLAYERDIRECTOR_H
#define QGSVECTORLAYERDIRECTOR_H

#include "qgis.h"
#include "qgis_analysis.h"
#include "qgsgraphdirector.h"

class QgsGraphBuilderInterface;
class QgsFeatureSource;

/**
* \ingroup analysis
* \class QgsVectorLayerDirector
* \brief Determines creating a graph from a vector line layer.
*/
class ANALYSIS_EXPORT QgsVectorLayerDirector : public QgsGraphDirector
{
  public:
    // TODO QGIS 5 - remove the UseSegmentsAsEdges flag, and remove all associated code
    // Callers who need this behavior should manually segment features before calling

    /**
     * Default constructor
     * \param source feature source representing network
     * \param directionFieldId field containing direction value
     * \param directDirectionValue value for direct one-way road
     * \param reverseDirectionValue value for reversed one-way road
     * \param bothDirectionValue value for two-way (bidirectional) road
     * \param defaultDirection default direction. Will be used if corresponding
     * attribute value is not set or does not equal to the given values
     * \param flags flags which control how the graph is built from the layer (added in QGIS 4.6). If non-default flags are specified then the graph builder must implement all non-deprecated methods.
     */
    QgsVectorLayerDirector(
      QgsFeatureSource *source,
      int directionFieldId,
      const QString &directDirectionValue,
      const QString &reverseDirectionValue,
      const QString &bothDirectionValue,
      Qgis::NetworkEdgeDirection defaultDirection,
      Qgis::GraphDirectorFlags flags = Qgis::GraphDirectorFlag::UseSegmentsAsEdges
    );

    /*
     * MANDATORY DIRECTOR PROPERTY DECLARATION
     */
    void makeGraph( QgsGraphBuilderInterface *builder, const QVector<QgsPointXY> &additionalPoints, QVector<QgsPointXY> &snappedPoints SIP_OUT, QgsFeedback *feedback = nullptr ) const override;

    QString name() const override;

#ifndef SIP_RUN
    /**
     * Represents information about a graph node's source vertex.
     *
     * \note Not available in Python bindings
     *
     * \since QGIS 4.0
     */
    struct VertexSourceInfo
    {
        /**
       * Constructor for VertexSourceInfo.
       */
        VertexSourceInfo( QgsFeatureId fid, int partId )
          : fid( fid )
          , partId( partId )
        {}

        //! Source feature ID
        QgsFeatureId fid = -1;
        //! Source part number
        int partId = 0;

        bool operator==( const VertexSourceInfo &other ) const = default;
    };

    /**
     * Returns the sources for the graph node vertex with specified index.
     *
     * \since QGIS 4.0
     */
    const std::vector< VertexSourceInfo > &sourcesForVertex( std::size_t vertexIndex ) const { return mVertexSources[vertexIndex]; }
#endif

  private:
    void makeGraphSegmentsAsEdges( QgsGraphBuilderInterface *builder, const QVector<QgsPointXY> &additionalPoints, QVector<QgsPointXY> &snappedPoints, QgsFeedback *feedback = nullptr ) const;
    void makeGraphRetainGeometry( QgsGraphBuilderInterface *builder, const QVector<QgsPointXY> &additionalPoints, QVector<QgsPointXY> &snappedPoints, QgsFeedback *feedback = nullptr ) const;

    QgsFeatureSource *mSource = nullptr;
    int mDirectionFieldId = -1;
    QString mDirectDirectionValue;
    QString mReverseDirectionValue;
    QString mBothDirectionValue;
    Qgis::NetworkEdgeDirection mDefaultDirection = Qgis::NetworkEdgeDirection::Both;
    Qgis::GraphDirectorFlags mFlags = Qgis::GraphDirectorFlags();

    mutable std::vector<std::vector<VertexSourceInfo>> mVertexSources;

    QgsAttributeList requiredAttributes() const;
    Qgis::NetworkEdgeDirection directionForFeature( const QgsFeature &feature ) const;
};

#endif // QGSVECTORLAYERDIRECTOR_H
