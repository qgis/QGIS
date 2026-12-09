/***************************************************************************
  qgsgraph.h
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

#ifndef QGSGRAPH_H
#define QGSGRAPH_H

#include "qgis_core.h"
#include "qgis_sip.h"
#include "qgsgraphedge.h"
#include "qgsgraphvertex.h"
#include "qgspointxy.h"

#include <QVariant>
#include <QVector>

class QgsGraphVertex;
class QgsGraphEdge;

/**
 * \ingroup core
 * \class QgsGraph
 * \brief Mathematical graph representation.
 *
 * \since QGIS 4.6. Prior to QGIS 4.6 this class was available in the analysis library.
 */
class CORE_EXPORT QgsGraph
{
  public:
    QgsGraph() = default;

    // Graph constructing methods

    /**
     * Add a vertex to the graph.
     *
     * \returns the index of the newly added vertex.
     */
    qsizetype addVertex( const QgsPointXY &pt )
    SIP_HOLDGIL;

#ifndef SIP_RUN
    /**
     * Add an edge to the graph, going from the \a fromVertexIdx
     * to \a toVertexIdx.
     *
     * \returns the index of the newly added edge.
     */
    qsizetype addEdge( qsizetype fromVertexIdx, qsizetype toVertexIdx, const QVector<QVariant> &strategies );
#else
    /**
     * Add an edge to the graph, going from the \a fromVertexIdx
     * to \a toVertexIdx.
     *
     * \returns the index of the newly added edge.
     * \throws IndexError if the fromVertexIdx or toVertexIdx is not found.
     */
    qsizetype addEdge( qsizetype fromVertexIdx, qsizetype toVertexIdx, const QVector<QVariant> &strategies ) SIP_HOLDGIL;
    //%MethodCode
    if ( !sipCpp->hasVertex( a0 ) )
    {
      QString msg = QString( "Invalid index for from vertex: %1" ).arg( a0 );
      PyErr_SetString( PyExc_IndexError, msg.toLatin1().constData() );
      sipIsErr = 1;
    }
    else if ( !sipCpp->hasVertex( a1 ) )
    {
      QString msg = QString( "Invalid index for to vertex: %1" ).arg( a1 );
      PyErr_SetString( PyExc_IndexError, msg.toLatin1().constData() );
      sipIsErr = 1;
    }
    else
    {
      sipRes = sipCpp->addEdge( a0, a1, *a2 );
    }
    //%End
#endif

    /**
     * Returns number of graph vertices
     */
    qsizetype vertexCount() const SIP_HOLDGIL;

#ifndef SIP_RUN

    /**
     * Returns the vertex at the given index.
     */
    QgsGraphVertex vertex( qsizetype idx ) const;
#else

    /**
     * Returns the vertex at the given index.
     *
     * \throws IndexError if the vertex is not found.
     */
    QgsGraphVertex vertex( qsizetype idx ) const SIP_HOLDGIL;
    //%MethodCode
    if ( sipCpp->hasVertex( a0 ) )
    {
      return sipConvertFromNewType( new QgsGraphVertex( sipCpp->vertex( a0 ) ), sipType_QgsGraphVertex, Py_None );
    }
    else
    {
      PyErr_SetString( PyExc_IndexError, QByteArray::number( a0 ) );
      sipIsErr = 1;
    }
    //%End
#endif

#ifndef SIP_RUN

    /**
     * Removes the vertex at specified \a index.
     *
     * All edges which are incoming or outgoing edges for the vertex will also be removed.
     *
     * \since QGIS 3.24
     */
    void removeVertex( qsizetype index );
#else

    /**
     * Removes the vertex at specified \a index.
     *
     * All edges which are incoming or outgoing edges for the vertex will also be removed.
     *
     * \throws IndexError if the vertex is not found.
     * \since QGIS 3.24
     */
    void removeVertex( qsizetype index ) SIP_HOLDGIL;
    //%MethodCode
    if ( sipCpp->hasVertex( a0 ) )
    {
      sipCpp->removeVertex( a0 );
    }
    else
    {
      PyErr_SetString( PyExc_IndexError, QByteArray::number( a0 ) );
      sipIsErr = 1;
    }
    //%End
#endif

    /**
      * Returns number of graph edges
      */
    qsizetype edgeCount() const SIP_HOLDGIL;

#ifdef SIP_RUN
    // clang-format off
    int __len__() const SIP_HOLDGIL;
    % Docstring
        Returns the number of edges in the graph.
      % End
      % MethodCode
        sipRes = sipCpp->edgeCount();
    % End

      //! Ensures that bool(obj) returns TRUE (otherwise __len__() would be used)
      int __bool__() const SIP_HOLDGIL;
    % MethodCode
        sipRes = true;
    % End
// clang-format on
#endif

#ifndef SIP_RUN

        /**
     * Returns the edge at the given index.
     */
        QgsGraphEdge edge( qsizetype idx ) const;
#else

    /**
     * Returns the edge at the given index.
     *
     * \throws IndexError if the edge is not found.
     */
    QgsGraphEdge edge( qsizetype idx ) const SIP_HOLDGIL;
    //%MethodCode
    if ( sipCpp->hasEdge( a0 ) )
    {
      return sipConvertFromNewType( new QgsGraphEdge( sipCpp->edge( a0 ) ), sipType_QgsGraphEdge, Py_None );
    }
    else
    {
      PyErr_SetString( PyExc_IndexError, QByteArray::number( a0 ) );
      sipIsErr = 1;
    }
    //%End
#endif


#ifndef SIP_RUN

    /**
     * Removes the edge at specified \a index.
     *
     * The incoming and outgoing edges for all graph vertices will be updated accordingly. Vertices which
     * no longer have any incoming or outgoing edges as a result will be removed from the graph automatically.
     *
     * \since QGIS 3.24
     */
    void removeEdge( qsizetype index );
#else

    /**
     * Removes the edge at specified \a index.
     *
     * The incoming and outgoing edges for all graph vertices will be updated accordingly. Vertices which
     * no longer have any incoming or outgoing edges as a result will be removed from the graph automatically.
     *
     * \throws IndexError if the edge is not found.
     * \since QGIS 3.24
     */
    void removeEdge( qsizetype index ) SIP_HOLDGIL;
    //%MethodCode
    if ( sipCpp->hasEdge( a0 ) )
    {
      sipCpp->removeEdge( a0 );
    }
    else
    {
      PyErr_SetString( PyExc_IndexError, QByteArray::number( a0 ) );
      sipIsErr = 1;
    }
    //%End
#endif

    /**
     * Find vertex by associated point
     * \returns vertex index
     */
    qsizetype findVertex( const QgsPointXY &pt ) const SIP_HOLDGIL;

#ifndef SIP_RUN

    /**
     * Finds the first edge which is the opposite of the edge with the specified index.
     *
     * This represents the edge which has the same vertices as the specified edge, but
     * the opposite direction in the graph.(I.e. the edge which starts at the "from" vertex
     * of the specified edge and ends at the "to" vertex.)
     *
     * Returns -1 if no opposite edge exists.
     *
     * \since QGIS 3.24
    */
    qsizetype findOppositeEdge( qsizetype index ) const;
#else

    /**
     * Finds the first edge which is the opposite of the edge with the specified index.
     *
     * This represents the edge which has the same vertices as the specified edge, but
     * the opposite direction in the graph.(I.e. the edge which starts at the "from" vertex
     * of the specified edge and ends at the "to" vertex.)
     *
     * Returns -1 if no opposite edge exists.
     *
     * \throws IndexError if the edge with the specified \a index is not found.
     *
     * \since QGIS 3.24
    */
    qsizetype findOppositeEdge( qsizetype index ) const SIP_HOLDGIL;
    //%MethodCode
    if ( sipCpp->hasEdge( a0 ) )
    {
      sipRes = sipCpp->findOppositeEdge( a0 );
    }
    else
    {
      PyErr_SetString( PyExc_IndexError, QByteArray::number( a0 ) );
      sipIsErr = 1;
    }
    //%End
#endif

    /**
     * Returns whether the edge of the given index exists.
     *
     * \since QGIS 3.24
     */
    bool hasEdge( qsizetype index ) const SIP_HOLDGIL;

    /**
     * Returns whether the vertex of the given index exists.
     *
     * \since QGIS 3.24
     */
    bool hasVertex( qsizetype index ) const SIP_HOLDGIL;

    /**
     * Splits an existing edge into two edges.
     *
     * A new vertex will be added to the graph, placed at \a fraction along the existing
     * edge. The strategy costs for the edge will be linearly interpolated for the new
     * remaining line segments.
     *
     * \param edgeIndex index of edge to split
     * \param fraction fraction of edge to place the split point at (between 0 and 1)
     * \param newVertex will be set to the ID of the newly created vertex
     * \param firstNewEdge will be set to the ID of the first new edge created
     * \param secondNewEdge will be set to the ID of the second new edge created
     * \param splitOpposite if set to TRUE and an opposite edge exists, it is also split at
     * the new vertex (with opposite fraction).
     *
     * \returns TRUE if the edge was successfully split
     *
     * \since QGIS 4.6
     */
    bool splitEdge( qsizetype edgeIndex, double fraction, qsizetype &newVertex SIP_OUT, qsizetype &firstNewEdge SIP_OUT, qsizetype &secondNewEdge SIP_OUT, bool splitOpposite = true ) SIP_HOLDGIL;

#ifndef SIP_RUN
    /**
     * Directly returns the point geometry associated with a \a vertex ID.
     *
     * \note Not available in Python bindings
     *
     * \since QGIS 4.6
     */
    QgsPointXY vertexPoint( qsizetype vertex ) const { return mGraphVertices[vertex].point(); }

    /**
     * Directly returns the incoming edges associated with a \a vertex ID.
     *
     * \note Not available in Python bindings
     *
     * \see outgoingEdges()
     * \since QGIS 4.6
     */
    QgsGraphEdgeIds incomingEdges( qsizetype vertex ) const { return mGraphVertices[vertex].incomingEdges(); }

    /**
     * Directly returns the outgoing edges associated with a \a vertex ID.
     *
     * \note Not available in Python bindings
     *
     * \see incomingEdges()
     * \since QGIS 4.6
     */
    QgsGraphEdgeIds outgoingEdges( qsizetype vertex ) const { return mGraphVertices[vertex].outgoingEdges(); }

    /**
     * Directly returns the "from" vertex ID for an \a edge.
     *
     * \note Not available in Python bindings
     *
     * \see edgeToVertex()
     * \since QGIS 4.6
     */
    qsizetype edgeFromVertex( qsizetype edge ) const { return mGraphEdges[edge].fromVertex(); }

    /**
     * Directly returns the "to" vertex ID for an \a edge.
     *
     * \note Not available in Python bindings
     *
     * \see edgeFromVertex()
     * \since QGIS 4.6
     */
    qsizetype edgeToVertex( qsizetype edge ) const { return mGraphEdges[edge].toVertex(); }

    /**
     * Directly returns the edge strategies for an \a edge.
     *
     * \note Not available in Python bindings
     *
     * \see edgeCost()
     * \since QGIS 4.6
     */
    QVector<QVariant> edgeStrategies( qsizetype edge ) const { return mGraphEdges[edge].strategies(); }

    /**
     * Directly returns the edge cost for a specific strategy for an \a edge.
     *
     * \note Not available in Python bindings
     *
     * \see edgeStrategies()
     * \since QGIS 4.6
     */
    QVariant edgeCost( qsizetype edge, int strategyIndex ) const { return mGraphEdges[edge].strategies().value( strategyIndex ); }
#endif

  protected:
#ifndef SIP_RUN

    //! Graph vertices
    QHash<qsizetype, QgsGraphVertex> mGraphVertices;

    mutable QHash<QgsPointXY, qsizetype> mPointToVertexId;
    mutable bool mPointIndexDirty = true;

    //! Graph edges
    QHash<qsizetype, QgsGraphEdge> mGraphEdges;
#endif

  private:
    void removeVerticesFromEdge( qsizetype edgeIdx, qsizetype fromVertexIdx, qsizetype toVertexIdx );

    qsizetype mNextVertexId = 0;
    qsizetype mNextEdgeId = 0;
};

#endif // QGSGRAPH_H
