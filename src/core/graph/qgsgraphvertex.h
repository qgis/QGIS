/***************************************************************************
  qgsgraphvertex.h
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

#ifndef QGSGRAPHVERTEX_H
#define QGSGRAPHVERTEX_H

#include "qgis_core.h"
#include "qgis_sip.h"
#include "qgspointxy.h"

#include <QString>
#include <QVariantMap>
#include <QVector>

using namespace Qt::StringLiterals;

/**
 * \ingroup core
 * \class QgsGraphVertex
 * \brief Represents vertex in a graph.
 *
 * \since QGIS 4.6. Prior to QGIS 4.6 this class was available in the analysis library.
 */
class CORE_EXPORT QgsGraphVertex
{
  public:
    /**
     * Constructor for QgsGraphVertex.
     *
     * The \a id argument was added in QGIS 4.6
     */
    explicit QgsGraphVertex( qsizetype id = 0 )
    SIP_HOLDGIL;

    /**
     * This constructor initializes QgsGraphVertex object and associates a vertex with a point.
     *
     * The \a id, \a costs and \a metadata arguments were added in QGIS 4.6
     */
    QgsGraphVertex( const QgsPointXY &point, qsizetype id = 0, const QVector<double>& costs = QVector<double>(), const QVariantMap& metadata = QVariantMap() ) SIP_HOLDGIL;

#ifdef SIP_RUN
    // clang-format off
    SIP_PYOBJECT __repr__() SIP_HOLDGIL;
    %MethodCode
        QString str;
    if ( !sipCpp->point().isEmpty() )
    {
      str = u"<QgsGraphVertex: %1 (%2, %3)>"_s.arg( sipCpp->id() ).arg( qgsDoubleToString( sipCpp->point().x() ), qgsDoubleToString( sipCpp->point().y() ) );
    }
    else
    {
      str = u"<QgsGraphVertex: %1>"_s.arg( sipCpp->id() );
    }

    sipRes = PyUnicode_FromString( str.toUtf8().constData() );
    %End
    // clang-format on
#endif

        /**
     * Returns the vertex ID.
     *
     * \since QGIS 4.6
     */
        qsizetype id() const SIP_HOLDGIL
    {
      return mId;
    }

    /**
     * Returns the incoming edge ids, i.e. edges which end at this node.
     * \see outgoingEdges()
     */
    QList<qsizetype> incomingEdges() const SIP_HOLDGIL;

    /**
     * Returns outgoing edge ids, i.e. edges which start at this node.
     * \see incomingEdges()
     */
    QList<qsizetype> outgoingEdges() const SIP_HOLDGIL;

    /**
     * Returns point associated with graph vertex.
     */
    QgsPointXY point() const SIP_HOLDGIL;

    /**
     * Returns the metadata attached to the vertex.
     *
     * \since QGIS 4.6
     */
    QVariantMap metadata() const SIP_HOLDGIL { return mMetadata; }

    /**
     * Returns the costs attached to the vertex.
     *
     * \since QGIS 4.6
     */
    QVector<double> costs() const SIP_HOLDGIL { return mCosts; }

  private:
    qsizetype mId = 0;
    QgsPointXY mCoordinate;
    QList<qsizetype> mIncomingEdges;
    QList<qsizetype> mOutgoingEdges;
    QVector<double> mCosts;
    QVariantMap mMetadata;

    friend class QgsGraph;
};

#endif // QGSGRAPHVERTEX_H
