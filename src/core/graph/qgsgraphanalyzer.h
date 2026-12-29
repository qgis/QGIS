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
#include "qgsabstractgeometry.h"

#include <QVector>

class QgsGraph;
class QgsFeedback;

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
     * Reconstructs the path geometry from a start to end vertex, using a shortest path tree.
     *
     * If \a preserveCurves is TRUE, circular components are retained in a QgsCompoundCurve
     * when present, otherwise a QgsLineString is returned.
     *
     * Returns NULLPTR if no path exists between \a startVertexIdx and \a endVertexIdx.
     *
     * \since QGIS 4.6
     */
    static std::unique_ptr< QgsAbstractGeometry > constructPathGeometry(
      const QgsGraph &graph, const QVector<qsizetype> &tree, qsizetype startVertexIdx, qsizetype endVertexIdx, bool preserveCurves = false
    );

    /**
     * Returns shortest path tree with root-node in startVertexIdx
     * \param source source graph
     * \param startVertexIdx index of the start vertex
     * \param criterionNum index of the optimization strategy
     *
     * \warning Currently, vertex costs are not considered by this method
     */
    static std::unique_ptr< QgsGraph > shortestTree( const QgsGraph *source, qsizetype startVertexIdx, int criterionNum );

    /**
     * Methods for balancing vertex color assignment.
     *
     * \since QGIS 4.6
     */
    enum class BalanceMode
    {
      Count = 0,    //!< Balance the number of vertices assigned to each color
      Cost = 1,     //!< Balance the sum of vertex costs assigned to each color
      Distance = 2, //!< Maximize distance between vertex points with the same color
    };

    /**
     * Assigns colors to vertices in the graph.
     *
     * This method uses the DSATUR method for color assignment.
     *
     * \param graph source graph
     * \param mode color balancing mode
     * \param minColors minimum number of colors to assign
     * \param vertexCostIndex cost index to source vertex cost from, when Cost balance mode is used
     * \param colorCount will be set to the total number of colors assigned
     * \param feedback optional feedback for cancellation and progress reports
     * \returns vector of assigned colors (from 0 to colorCount - 1), retrieved by vertex indices, with -1 for invalid vertex ID elements
     *
     * \since QGIS 4.6
     */
    static QVector<int> assignVertexColors( const QgsGraph *graph, BalanceMode mode, int minColors = 4, int vertexCostIndex = 0, int *colorCount SIP_OUT = nullptr, QgsFeedback *feedback = nullptr );
};

#endif // QGSGRAPHANALYZER_H
