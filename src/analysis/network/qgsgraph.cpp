/***************************************************************************
  qgsgraph.cpp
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

/**
 * \file qgsgraph.cpp
 * \brief implementation QgsGraph, QgsGraphVertex, QgsGraphEdge
 */

#include "qgsgraph.h"

#include <QSet>

qsizetype QgsGraph::addVertex( const QgsPointXY &pt )
{
  mGraphVertices[mNextVertexId] = QgsGraphVertex( pt );
  mPointToVertexId[pt] = mNextVertexId;
  return mNextVertexId++;
}

qsizetype QgsGraph::addEdge( qsizetype fromVertexIdx, qsizetype toVertexIdx, const QVector<QVariant> &strategies )
{
  QgsGraphEdge e;

  e.mStrategies = strategies;
  e.mToIdx = toVertexIdx;
  e.mFromIdx = fromVertexIdx;

  const qsizetype edgeIdx = mNextEdgeId++;
  mGraphEdges[edgeIdx] = e;

  mGraphVertices[toVertexIdx].mIncomingEdges.push_back( edgeIdx );
  mGraphVertices[fromVertexIdx].mOutgoingEdges.push_back( edgeIdx );

  return edgeIdx;
}

const QgsGraphVertex &QgsGraph::vertex( qsizetype idx ) const
{
  auto it = mGraphVertices.constFind( idx );
  if ( it != mGraphVertices.constEnd() )
    return ( it ).value();
  Q_ASSERT_X( false, "QgsGraph::vertex()", "Invalid vertex ID" );

  // unreachable...
  return ( *const_cast<QHash<qsizetype, QgsGraphVertex> *>( &mGraphVertices ) )[idx];
}

void QgsGraph::removeVerticesFromEdge( qsizetype edgeIdx, qsizetype fromVertexIdx, qsizetype toVertexIdx )
{
  auto fromIt = mGraphVertices.find( fromVertexIdx );
  if ( fromIt != mGraphVertices.end() )
    fromIt->mOutgoingEdges.removeAll( edgeIdx );

  auto toIt = mGraphVertices.find( toVertexIdx );
  if ( toIt != mGraphVertices.end() )
    toIt->mIncomingEdges.removeAll( edgeIdx );
}

void QgsGraph::removeVertex( qsizetype index )
{
  auto it = mGraphVertices.constFind( index );
  if ( it != mGraphVertices.constEnd() )
  {
    mPointToVertexId.remove( it->point() );

    QSet<qsizetype> affectedEdges = qgis::listToSet( it->incomingEdges() );
    affectedEdges.unite( qgis::listToSet( it->outgoingEdges() ) );

    mGraphVertices.erase( it );

    // remove affected edges, and cleanup vertex references
    for ( qsizetype edgeId : std::as_const( affectedEdges ) )
    {
      auto edgeIt = mGraphEdges.find( edgeId );
      if ( edgeIt != mGraphEdges.end() )
      {
        removeVerticesFromEdge( edgeId, edgeIt->fromVertex(), edgeIt->toVertex() );
        mGraphEdges.erase( edgeIt );
      }
    }
  }
}

const QgsGraphEdge &QgsGraph::edge( qsizetype idx ) const
{
  auto it = mGraphEdges.constFind( idx );
  if ( it != mGraphEdges.constEnd() )
    return ( it ).value();
  Q_ASSERT_X( false, "QgsGraph::edge()", "Invalid edge ID" );

  // unreachable...
  return ( *const_cast<QHash<qsizetype, QgsGraphEdge> *>( &mGraphEdges ) )[idx];
}

void QgsGraph::removeEdge( qsizetype index )
{
  auto it = mGraphEdges.constFind( index );
  if ( it != mGraphEdges.constEnd() )
  {
    const qsizetype fromVertex = it->fromVertex();
    const qsizetype toVertex = it->toVertex();
    mGraphEdges.erase( it );

    // clean up affected vertices
    auto vertexIt = mGraphVertices.find( fromVertex );
    if ( vertexIt != mGraphVertices.end() )
    {
      vertexIt->mOutgoingEdges.removeAll( index );
      if ( vertexIt->mOutgoingEdges.empty() && vertexIt->mIncomingEdges.empty() )
      {
        mPointToVertexId.remove( vertexIt->point() );
        mGraphVertices.erase( vertexIt );
      }
    }

    vertexIt = mGraphVertices.find( toVertex );
    if ( vertexIt != mGraphVertices.end() )
    {
      vertexIt->mIncomingEdges.removeAll( index );
      if ( vertexIt->mOutgoingEdges.empty() && vertexIt->mIncomingEdges.empty() )
      {
        mPointToVertexId.remove( vertexIt->point() );
        mGraphVertices.erase( vertexIt );
      }
    }
  }
}

qsizetype QgsGraph::vertexCount() const
{
  return mGraphVertices.size();
}

qsizetype QgsGraph::edgeCount() const
{
  return mGraphEdges.size();
}

qsizetype QgsGraph::findVertex( const QgsPointXY &pt ) const
{
  return mPointToVertexId.value( pt, -1 );
}

bool QgsGraph::hasVertex( qsizetype index ) const
{
  auto it = mGraphVertices.constFind( index );
  return it != mGraphVertices.constEnd();
}

bool QgsGraph::splitEdge( qsizetype edgeIdx, double fraction, qsizetype &newVertex, qsizetype &firstNewEdge, qsizetype &secondNewEdge, bool splitOpposite )
{
  auto edgeIt = mGraphEdges.constFind( edgeIdx );
  if ( edgeIt == mGraphEdges.constEnd() )
    return false;

  const qsizetype fromIdx = edgeIt->fromVertex();
  const qsizetype toIdx = edgeIt->toVertex();

  // linearly interpolate the new vertex position
  const double f1 = std::clamp( fraction, 0.0, 1.0 );
  const double f2 = 1.0 - f1;
  const QgsPointXY fromPt = mGraphVertices.value( fromIdx ).point();
  const QgsPointXY toPt = mGraphVertices.value( toIdx ).point();
  const QgsPointXY splitPt( fromPt.x() + f1 * ( toPt.x() - fromPt.x() ), fromPt.y() + f1 * ( toPt.y() - fromPt.y() ) );

  // have to retrieve opposite edge BEFORE doing any edge removal
  const qsizetype oppositeEdgeIdx = splitOpposite ? findOppositeEdge( edgeIdx ) : -1;

  auto scaleStrategies = []( const QVector<QVariant> &strategies, double factor ) -> QVector<QVariant> {
    QVector<QVariant> scaled;
    scaled.reserve( strategies.size() );
    for ( const QVariant &val : strategies )
    {
      if ( val.isValid() && val.canConvert<double>() )
        scaled.push_back( val.toDouble() * factor );
      else
        scaled.push_back( val );
    }
    return scaled;
  };

  newVertex = addVertex( splitPt );
  const QVector<QVariant> edgeStrategies = edgeIt->strategies();
  removeVerticesFromEdge( edgeIdx, fromIdx, toIdx );
  mGraphEdges.remove( edgeIdx );

  firstNewEdge = addEdge( fromIdx, newVertex, scaleStrategies( edgeStrategies, f1 ) );
  secondNewEdge = addEdge( newVertex, toIdx, scaleStrategies( edgeStrategies, f2 ) );

  if ( oppositeEdgeIdx != -1 )
  {
    auto oppIt = mGraphEdges.constFind( oppositeEdgeIdx );
    if ( oppIt != mGraphEdges.constEnd() )
    {
      const QVector<QVariant> oppositeEdgeStrategies = oppIt->strategies();
      removeVerticesFromEdge( oppositeEdgeIdx, toIdx, fromIdx );
      mGraphEdges.remove( oppositeEdgeIdx );

      addEdge( toIdx, newVertex, scaleStrategies( oppositeEdgeStrategies, f2 ) );
      addEdge( newVertex, fromIdx, scaleStrategies( oppositeEdgeStrategies, f1 ) );
    }
  }

  return true;
}

bool QgsGraph::hasEdge( qsizetype index ) const
{
  auto it = mGraphEdges.constFind( index );
  return it != mGraphEdges.constEnd();
}

qsizetype QgsGraph::findOppositeEdge( qsizetype index ) const
{
  auto it = mGraphEdges.constFind( index );
  if ( it != mGraphEdges.constEnd() )
  {
    const qsizetype fromVertex = it->fromVertex();
    const qsizetype toVertex = it->toVertex();

    // look for edges which start at toVertex
    const QgsGraphEdgeIds candidates = mGraphVertices.value( toVertex ).outgoingEdges();
    for ( qsizetype candidate : candidates )
    {
      if ( mGraphEdges.value( candidate ).toVertex() == fromVertex )
        return candidate;
    }
  }
  return -1;
}

QVariant QgsGraphEdge::cost( int i ) const
{
  return mStrategies[i];
}

QVector<QVariant> QgsGraphEdge::strategies() const
{
  return mStrategies;
}

qsizetype QgsGraphEdge::fromVertex() const
{
  return mFromIdx;
}

qsizetype QgsGraphEdge::toVertex() const
{
  return mToIdx;
}

QgsGraphVertex::QgsGraphVertex( const QgsPointXY &point )
  : mCoordinate( point )
{}

QgsGraphEdgeIds QgsGraphVertex::incomingEdges() const
{
  return mIncomingEdges;
}

QgsGraphEdgeIds QgsGraphVertex::outgoingEdges() const
{
  return mOutgoingEdges;
}

QgsPointXY QgsGraphVertex::point() const
{
  return mCoordinate;
}
