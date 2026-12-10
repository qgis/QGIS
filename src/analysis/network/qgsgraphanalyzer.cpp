/***************************************************************************
  qgsgraphanalyzer.cpp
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

#include "qgsgraphanalyzer.h"

#include <limits>
#include <vector>

#include "qgsgraph.h"

#include <QMap>
#include <QPair>
#include <QVector>
#include <queue>

void QgsGraphAnalyzer::dijkstra( const QgsGraph *source, qsizetype startPointIdx, int criterionNum, QVector<qsizetype> *resultTree, QVector<double> *resultCost, const QSet<qsizetype> &endVertexIndexes )
{
  if ( !source || !source->hasVertex( startPointIdx ) )
  {
    // invalid start point
    return;
  }

  QVector<double> *result = nullptr;
  if ( resultCost )
  {
    result = resultCost;
  }
  else
  {
    result = new QVector<double>();
  }

  result->clear();
  result->insert( result->begin(), source->vertexIdUpperBound(), std::numeric_limits<double>::infinity() );
  ( *result )[startPointIdx] = 0.0;

  if ( resultTree )
  {
    resultTree->clear();
    resultTree->insert( resultTree->begin(), source->vertexIdUpperBound(), -1 );
  }

  struct QueueItem
  {
      double cost;
      qsizetype vertex;
      bool operator>( const QueueItem &other ) const { return cost > other.cost; }
  };

  std::vector<QueueItem> queueStorage;
  queueStorage.reserve( source->vertexIdUpperBound() );
  std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<QueueItem>> vertexQueue( std::greater<QueueItem>(), std::move( queueStorage ) );

  vertexQueue.push( { 0.0, startPointIdx } );

  while ( !vertexQueue.empty() )
  {
    const QueueItem top = vertexQueue.top();
    const double curCost = top.cost;
    const qsizetype curVertex = top.vertex;
    vertexQueue.pop();

    // shortcut, if cheaper path to this vertex has already been found
    if ( curCost > ( *result )[curVertex] )
      continue;

    // edge index list
    const QgsGraph::VertexEdgeList &outgoingEdges = source->outgoingEdges( curVertex );
    for ( const qsizetype edgeId : outgoingEdges )
    {
      const double cost = source->edgeCost( edgeId, criterionNum ).toDouble() + curCost;

      const qsizetype edgeToVertex = source->edgeToVertex( edgeId );
      if ( cost < ( *result )[edgeToVertex] )
      {
        ( *result )[edgeToVertex] = cost;
        if ( resultTree )
        {
          ( *resultTree )[edgeToVertex] = edgeId;
        }
        vertexQueue.push( { cost, edgeToVertex } );
      }
    }
  }
  if ( !resultCost )
  {
    delete result;
  }
}

QgsGraph *QgsGraphAnalyzer::shortestTree( const QgsGraph *source, qsizetype startVertexIdx, int criterionNum )
{
  QgsGraph *treeResult = new QgsGraph();
  if ( !source || !source->hasVertex( startVertexIdx ) )
    return treeResult;

  QVector<qsizetype> tree;

  QgsGraphAnalyzer::dijkstra( source, startVertexIdx, criterionNum, &tree );

  // sourceVertexIdx2resultVertexIdx
  QVector<qsizetype> source2result( tree.size(), -1 );

  // Add reachable vertices to the result
  source2result[startVertexIdx] = treeResult->addVertex( source->vertexPoint( startVertexIdx ) );
  qsizetype i = 0;
  for ( i = 0; i < source->vertexIdUpperBound(); ++i )
  {
    if ( tree[i] != -1 )
    {
      source2result[i] = treeResult->addVertex( source->vertexPoint( i ) );
    }
  }

  // Add arcs to the result
  for ( i = 0; i < source->vertexIdUpperBound(); ++i )
  {
    if ( tree[i] != -1 )
    {
      const qsizetype fromVertex = source->edgeFromVertex( tree[i] );
      const qsizetype toVertex = source->edgeToVertex( tree[i] );
      treeResult->addEdge( source2result[fromVertex], source2result[toVertex], source->edgeStrategies( tree[i] ) );
    }
  }

  return treeResult;
}
