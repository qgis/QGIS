/***************************************************************************
  qgsgraphanalyzer.h
  --------------------------------------
  Date                 : 2011-04-14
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

#ifndef QGSGRAPHANALYZER_H
#define QGSGRAPHANALYZER_H

#include "qgis_core.h"
#include "qgis_sip.h"

#include <QVector>

class QgsGraph;

/**
 * \ingroup core
 * \brief Performs graph analysis, e.g. calculates shortest path between two
 * points using different strategies with Dijkstra's algorithm.
 *
 * \since QGIS 4.6. Prior to QGIS 4.6 this class was available in the analysis library.
 */
class CORE_EXPORT QgsGraphAnalyzer
{
  public:
    /**
     * Solve shortest path problem using Dijkstra algorithm
     * \param source source graph
     * \param startVertexIdx index of the start vertex
     * \param criterionNum index of the optimization strategy
     * \param resultTree array that represents shortest path tree. resultTree[ vertexIndex ] == inboundingArcIndex if vertex reachable, otherwise resultTree[ vertexIndex ] == -1.
     * Note that the startVertexIdx will also have a value of -1 and may need special handling by callers.
     * \param resultCost array of the path's costs
     * \param endVertexIndexes optional set of desired end vertex indices. If specified the algorithm will be terminated as soon as the shortest path to all these vertices are found, potentially saving a lot of unwanted computation. Added in QGIS 4.6.
     *
     * \warning Currently, vertex costs are not considered by this method
     */
#ifndef SIP_RUN
    static void dijkstra(
      const QgsGraph *source,
      qsizetype startVertexIdx,
      int criterionNum,
      QVector<qsizetype> *resultTree = nullptr,
      QVector<double> *resultCost = nullptr,
      const QVector<qsizetype> &endVertexIndexes = QVector<qsizetype>()
    );
#else

    /**
     * Solve shortest path problem using Dijkstra algorithm
     * \param source source graph
     * \param startVertexIdx index of the start vertex
     * \param criterionNum index of the optimization strategy
     * \param endVertexIndexes optional set of desired end vertex indices. If specified the algorithm will be terminated as soon as the shortest path to all these vertices are found, potentially saving a lot of unwanted computation. Added in QGIS 4.6.
     * \returns a tuple of (resultTree, resultCost) where resultTree is a list of vertex indices representing the shortest path tree and resultCost is a list of path costs
     *
     * \warning Currently, vertex costs are not considered by this method
     */
    static SIP_PYOBJECT dijkstra(
      const QgsGraph *source,
      qsizetype startVertexIdx,
      int criterionNum,
      const QVector<qsizetype> &endVertexIndexes = QVector<qsizetype>(),
      QVector<qsizetype> *resultTree SIP_DOCSTRING_OUT = nullptr,
      QVector<double> *resultCost SIP_DOCSTRING_OUT = nullptr
    ) SIP_TYPEHINT( Tuple[List[qsizetype], List[float]] );
    //%MethodCode
    QVector<qsizetype> treeResult;
    QVector<double> costResult;
    QgsGraphAnalyzer::dijkstra( a0, a1, a2, &treeResult, &costResult, *a3 );

    PyObject *l1 = PyList_New( treeResult.size() );
    if ( l1 == NULL )
    {
      return NULL;
    }
    PyObject *l2 = PyList_New( costResult.size() );
    if ( l2 == NULL )
    {
      return NULL;
    }
    qsizetype i;
    for ( i = 0; i < costResult.size(); ++i )
    {
      PyObject *Int = PyLong_FromLong( treeResult[i] );
      PyList_SET_ITEM( l1, i, Int );
      PyObject *Float = PyFloat_FromDouble( costResult[i] );
      PyList_SET_ITEM( l2, i, Float );
    }

    sipRes = PyTuple_New( 2 );
    PyTuple_SET_ITEM( sipRes, 0, l1 );
    PyTuple_SET_ITEM( sipRes, 1, l2 );
    //%End
#endif

    /**
     * Returns shortest path tree with root-node in startVertexIdx
     * \param source source graph
     * \param startVertexIdx index of the start vertex
     * \param criterionNum index of the optimization strategy
     *
     * \warning Currently, vertex costs are not considered by this method
     */
    static std::unique_ptr< QgsGraph > shortestTree( const QgsGraph *source, qsizetype startVertexIdx, int criterionNum );
};

#endif // QGSGRAPHANALYZER_H
