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

#include <QVariant>
#include <QVector>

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
     * The \a id argument was added in QGIS 4.6
     */
    explicit QgsGraphEdge( qsizetype id = 0 );

    /**
     * Returns the edge ID.
     *
     * \since QGIS 4.6
     */
    qsizetype id() const { return mId; }

    /**
     * Returns edge cost calculated using specified strategy
     * \param strategyIndex strategy index
     */
    QVariant cost( int strategyIndex ) const;

    /**
     * Returns array of available strategies
     */
    QVector<QVariant> strategies() const;

    /**
     * Returns the index of the vertex at the end of this edge.
     * \see fromVertex()
     */
    qsizetype toVertex() const;

    /**
     * Returns the index of the vertex at the start of this edge.
     * \see toVertex()
     */
    qsizetype fromVertex() const;

  private:
    qsizetype mId = 0;
    QVector<QVariant> mStrategies;

    qsizetype mToIdx = 0;
    qsizetype mFromIdx = 0;

    friend class QgsGraph;
};


typedef QList<qsizetype> QgsGraphEdgeIds;

#endif // QGSGRAPHEDGE_H
