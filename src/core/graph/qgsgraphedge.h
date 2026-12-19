/***************************************************************************
  qgsgraphedge.h
  --------------------------------------
  Date                 : 2011-04-01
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

#ifndef QGSGRAPHEDGE_H
#define QGSGRAPHEDGE_H

#include "qgis_core.h"
#include "qgis_sip.h"
#include "qgsgeometry.h"

#include <QString>
#include <QVariant>
#include <QVector>

using namespace Qt::StringLiterals;

/**
 * \ingroup core
 * \class QgsGraphEdge
 * \brief Represents an edge in a graph.
 *
 * \since QGIS 4.6. Prior to QGIS 4.6 this class was available in the analysis library.
 */
class CORE_EXPORT QgsGraphEdge
{
  public:
    /**
     * Constructor for QgsGraphEdge.
     *
     * \param id edge ID (since QGIS 4.6)
     * \param fromVertex from vertex ID (since QGIS 4.6)
     * \param toVertex to vertex ID (since QGIS 4.6)
     * \param geometry optional geometry which is associated with the edge, allowing for retaining a
     * full linestring or curved geometry representation of the edge (since QGIS 4.6)
     */
    explicit QgsGraphEdge( qsizetype id = 0, qsizetype fromVertex = 0, qsizetype toVertex = 0, const QgsGeometry &geometry = QgsGeometry() )
    SIP_HOLDGIL;

#ifdef SIP_RUN
    // clang-format off
    SIP_PYOBJECT __repr__() SIP_HOLDGIL;
    % MethodCode
        QString str= u"<QgsGraphEdge: %1 (%2 -> %3)>"_s.arg( sipCpp->id() ).arg( sipCpp->fromVertex() ).arg( sipCpp->toVertex() );
    sipRes = PyUnicode_FromString( str.toUtf8().constData() );
    % End
    // clang-format on
#endif

        /**
     * Returns the edge ID.
     *
     * \since QGIS 4.6
     */
        qsizetype id() const SIP_HOLDGIL
    {
      return mId;
    }

    /**
     * Returns edge cost calculated using specified strategy
     * \param strategyIndex strategy index
     */
    QVariant cost( int strategyIndex ) const SIP_HOLDGIL;

    /**
     * Returns array of available strategies
     */
    QVector<QVariant> strategies() const SIP_HOLDGIL;

    /**
     * Returns the index of the vertex at the end of this edge.
     * \see fromVertex()
     */
    qsizetype toVertex() const SIP_HOLDGIL;

    /**
     * Returns the index of the vertex at the start of this edge.
     * \see toVertex()
     */
    qsizetype fromVertex() const SIP_HOLDGIL;

    /**
     * Returns the geometry associated with the edge, if available.
     *
     * This allows for retrieving the full linestring or curved geometry
     * representation of the edge, if it was specified when constructing the edge.
     *
     * \since QGIS 4.6
     */
    QgsGeometry geometry() const SIP_HOLDGIL { return mGeometry; }

  private:
    qsizetype mId = 0;
    QVector<QVariant> mStrategies;

    qsizetype mFromIdx = 0;
    qsizetype mToIdx = 0;

    QgsGeometry mGeometry;

    friend class QgsGraph;
};


typedef QList<qsizetype> QgsGraphEdgeIds;

#endif // QGSGRAPHEDGE_H
