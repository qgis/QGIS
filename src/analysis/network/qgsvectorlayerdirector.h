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
#include "qgscoordinatetransformcontext.h"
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
    /**
     * \ingroup analysis
     * \brief Encapsulates parameters for layer to graph conversions.
     * \since QGIS 4.6
     */
    class ANALYSIS_EXPORT DirectorParameters
    {
      public:
        /**
       * Constructor for DirectorParameters, with the specified coordinate transform context.
       */
        DirectorParameters( const QgsCoordinateTransformContext &transformContext )
          : mTransformContext( transformContext )
        {}

        //! Index for the field containing direction values
        int directionFieldId = -1;

        /**
       * String representing a line which can be traversed in the forward direction only.
       *
       * \see directionFieldId
       * \see defaultDirection
       */
        QString forwardDirectionValue;

        /**
       * String representing a line which can be traversed in the reverse direction only.
       *
       * \see directionFieldId
       * \see defaultDirection
       */
        QString reverseDirectionValue;

        /**
       * String representing a line which can be traversed in both directions.
       *
       * \see directionFieldId
       * \see defaultDirection
       */
        QString bothDirectionsValue;

        /**
       * Default direction which lines can be traversed in.
       */
        Qgis::NetworkEdgeDirection defaultDirection = Qgis::NetworkEdgeDirection::Both;

        /**
       * Graph director flags.
       */
        Qgis::GraphDirectorFlags flags;

        /**
         * Returns the associated transform context.
         */
        QgsCoordinateTransformContext transformContext() const { return mTransformContext; }

      private:
        QgsCoordinateTransformContext mTransformContext;
    };

    /**
     * Constructor for QgsVectorLayerDirector.
     *
     * \param source feature source representing network
     * \param directionFieldId field containing direction value
     * \param directDirectionValue value for direct one-way road
     * \param reverseDirectionValue value for reversed one-way road
     * \param bothDirectionValue value for two-way (bidirectional) road
     * \param defaultDirection default direction. Will be used if corresponding
     * attribute value is not set or does not equal to the given values
     *
     * \deprecated QGIS 4.6. Use the constructor with DirectorParameters argument instead.
     */
    Q_DECL_DEPRECATED QgsVectorLayerDirector(
      QgsFeatureSource *source, int directionFieldId, const QString &directDirectionValue, const QString &reverseDirectionValue, const QString &bothDirectionValue, Qgis::NetworkEdgeDirection defaultDirection
    ) SIP_DEPRECATED;

    /**
     * Constructor for QgsVectorLayerDirector.
     *
     * \param source feature source representing network
     * \param parameters parameters which control graph building
     *
     * \since QGIS 4.6
     */
    QgsVectorLayerDirector( QgsFeatureSource *source, const QgsVectorLayerDirector::DirectorParameters &parameters );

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
    QgsCoordinateTransformContext mTransformContext;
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
