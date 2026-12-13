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

#include "qgsfeedback.h"
#include "qgsgraph.h"
#include "qgslogger.h"

#include <QMap>
#include <QPair>
#include <QString>
#include <QVector>
#include <queue>

using namespace Qt::StringLiterals;

void QgsGraphAnalyzer::dijkstra(
  const QgsGraph *source, qsizetype startPointIdx, int criterionNum, QVector<qsizetype> *resultTree, QVector<double> *resultCost, const QVector<qsizetype> &endVertexIndexesVector
)
{
  if ( !source || !source->hasVertex( startPointIdx ) )
  {
    // invalid start point
    return;
  }

  const QSet<qsizetype> endVertexIndexes = qgis::listToSet( endVertexIndexesVector );

  const bool usingEndVertexShortcut = !endVertexIndexes.isEmpty();
  std::vector<bool> isTarget;
  qsizetype remainingTargets = 0;
  if ( usingEndVertexShortcut )
  {
    isTarget.assign( source->vertexIdUpperBound(), false );
    for ( const qsizetype targetVertex : endVertexIndexes )
    {
      if ( source->hasVertex( targetVertex ) )
      {
        isTarget[targetVertex] = 1;
        ++remainingTargets;
      }
    }

    if ( remainingTargets == 0 )
    {
      // silly corner case: a list of end vertices was supplied, but none of them exist in the graph.
      // just abort early.
      QgsDebugError( u"Invalid endVertexIndexes set was supplied"_s );
      return;
    }
  }

  QVector<double> localCost;
  QVector<double> &result = resultCost ? *resultCost : localCost;

  result.fill( std::numeric_limits<double>::infinity(), source->vertexIdUpperBound() );
  double *resultData = result.data();
  resultData[startPointIdx] = 0.0;

  qsizetype *treeData = nullptr;
  if ( resultTree )
  {
    resultTree->fill( -1, source->vertexIdUpperBound() );
    treeData = resultTree->data();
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
    if ( curCost > resultData[curVertex] )
      continue;

    if ( usingEndVertexShortcut && isTarget[curVertex] )
    {
      isTarget[curVertex] = false;
      if ( --remainingTargets == 0 )
      {
        // we've traversed to all required end vertices, so no point in traversing further
        break;
      }
    }

    // edge index list
    const QgsGraph::VertexEdgeList &outgoingEdges = source->outgoingEdges( curVertex );
    for ( const qsizetype edgeId : outgoingEdges )
    {
      const double cost = source->edgeCost( edgeId, criterionNum ).toDouble() + curCost;

      const qsizetype edgeToVertex = source->edgeToVertex( edgeId );
      if ( cost < resultData[edgeToVertex] )
      {
        resultData[edgeToVertex] = cost;
        if ( resultTree )
        {
          treeData[edgeToVertex] = edgeId;
        }
        vertexQueue.push( { cost, edgeToVertex } );
      }
    }
  }
}

std::unique_ptr<QgsGraph> QgsGraphAnalyzer::shortestTree( const QgsGraph *source, qsizetype startVertexIdx, int criterionNum )
{
  auto treeResult = std::make_unique< QgsGraph >();
  if ( !source || !source->hasVertex( startVertexIdx ) )
    return treeResult;

  QVector<qsizetype> tree;

  QgsGraphAnalyzer::dijkstra( source, startVertexIdx, criterionNum, &tree );

  const qsizetype treeSize = tree.size();
  const qsizetype *treeData = tree.constData();

  // sourceVertexIdx2resultVertexIdx
  QVector<qsizetype> source2result( treeSize, -1 );
  qsizetype *source2resultData = source2result.data();

  // Add reachable vertices to the result
  source2resultData[startVertexIdx] = treeResult->addVertex( source->vertexPoint( startVertexIdx ) );
  for ( qsizetype i = 0; i < treeSize; ++i )
  {
    if ( treeData[i] != -1 )
    {
      source2resultData[i] = treeResult->addVertex( source->vertexPoint( i ) );
    }
  }

  // Add arcs to the result
  for ( qsizetype i = 0; i < treeSize; ++i )
  {
    const qsizetype edgeId = treeData[i];
    if ( edgeId != -1 )
    {
      const qsizetype fromVertex = source->edgeFromVertex( edgeId );
      const qsizetype toVertex = source->edgeToVertex( edgeId );
      treeResult->addEdge( source2resultData[fromVertex], source2resultData[toVertex], source->edgeStrategies( edgeId ) );
    }
  }

  return treeResult;
}

QVector<int> QgsGraphAnalyzer::assignVertexColors( const QgsGraph *graph, BalanceMode mode, int minColors, int vertexCostIndex, int *colorCount, QgsFeedback *feedback )
{
  if ( colorCount )
    *colorCount = 0;

  if ( !graph )
    return {};

  QVector<int> vertexColors( graph->vertexIdUpperBound(), -1 );

  // calculate degree of vertices
  struct VertexDegree
  {
      qsizetype vertexId;
      qsizetype degree;
  };
  std::vector<VertexDegree> vertices;
  vertices.reserve( graph->vertexCount() );
  for ( qsizetype vertexId = 0; vertexId < graph->vertexIdUpperBound(); ++vertexId )
  {
    if ( feedback && feedback->isCanceled() )
      return {};

    if ( !graph->hasVertex( vertexId ) )
      continue;

    vertices.emplace_back( VertexDegree { vertexId, graph->outgoingEdges( vertexId ).length() + graph->incomingEdges( vertexId ).length() } );
  }

  if ( vertices.empty() )
  {
    return vertexColors;
  }

  // sort by descending neighbor count, we want to handle those with more neighbors first
  std::sort( vertices.begin(), vertices.end(), []( const VertexDegree &a, const VertexDegree &b ) {
    if ( a.degree != b.degree )
      return a.degree > b.degree;
    return a.vertexId < b.vertexId;
  } );

  // counts and costs for each color already assigned
  QVector< qsizetype > colorCounts;
  QVector< double > colorCosts;
  QVector<QVector<qsizetype>> verticesByColor;
  QVector< bool > colorUsedByNeighbor;
  int currentColorCount = std::max( 1, minColors );

  while ( true )
  {
    if ( feedback && feedback->isCanceled() )
    {
      return {};
    }

    std::fill( vertexColors.begin(), vertexColors.end(), -1 );

    colorCounts.assign( currentColorCount + 1, 0 );
    colorCosts.assign( currentColorCount + 1, 0.0 );

    colorUsedByNeighbor.assign( currentColorCount + 1, false );
    if ( mode == BalanceMode::Distance )
    {
      verticesByColor.assign( currentColorCount + 1, {} );
    }

    bool needMoreColors = false;
    int maxUsedColor = 0;

    const double step = 100.0 / static_cast<double>( vertices.size() );
    qsizetype i = 0;

    for ( const VertexDegree &vertex : std::as_const( vertices ) )
    {
      if ( feedback )
      {
        if ( feedback->isCanceled() )
        {
          return {};
        }
        feedback->setProgress( i * step );
      }
      i++;

      std::fill( colorUsedByNeighbor.begin(), colorUsedByNeighbor.end(), false );

      // first work out which already assigned colors are adjacent to this vertex
      for ( const qsizetype edgeId : graph->outgoingEdges( vertex.vertexId ) )
      {
        const int neighborColor = vertexColors[graph->edgeToVertex( edgeId )];
        if ( neighborColor >= 0 )
          colorUsedByNeighbor[neighborColor] = true;
      }
      for ( const qsizetype edgeId : graph->incomingEdges( vertex.vertexId ) )
      {
        const int neighborColor = vertexColors[graph->edgeFromVertex( edgeId )];
        if ( neighborColor >= 0 )
          colorUsedByNeighbor[neighborColor] = true;
      }

      int assignedColor = -1;

      switch ( mode )
      {
        case BalanceMode::Count:
        {
          // choose least used available color
          qsizetype bestCount = std::numeric_limits<qsizetype>::max();
          for ( int c = 0; c < currentColorCount; ++c )
          {
            if ( !colorUsedByNeighbor[c] && colorCounts[c] < bestCount )
            {
              bestCount = colorCounts[c];
              assignedColor = c;
            }
          }
          break;
        }

        case BalanceMode::Cost:
        {
          double bestCost = std::numeric_limits<double>::max();
          for ( int c = 0; c < currentColorCount; ++c )
          {
            if ( !colorUsedByNeighbor[c] && colorCosts[c] < bestCost )
            {
              bestCost = colorCosts[c];
              assignedColor = c;
            }
          }
          break;
        }

        case BalanceMode::Distance:
        {
          const QgsPointXY vertexPoint = graph->vertexPoint( vertex.vertexId );
          double bestDist = -1.0;

          // find vertices for all available colors, loop through these, and calculate the minimum
          // distance from this vertex to the nearest vertex with each assigned color
          for ( int c = 0; c < currentColorCount; ++c )
          {
            if ( colorUsedByNeighbor[c] )
              continue;

            double minSqrDistForColor = std::numeric_limits<double>::max();
            for ( const qsizetype otherVertex : verticesByColor[c] )
            {
              const double d2 = vertexPoint.sqrDist( graph->vertexPoint( otherVertex ) );
              if ( d2 < minSqrDistForColor )
                minSqrDistForColor = d2;
            }

            // choose color such that minimum distance is maximized! ie we want MAXIMAL separation between
            // vertices with the same color
            if ( minSqrDistForColor > bestDist )
            {
              bestDist = minSqrDistForColor;
              assignedColor = c;
            }
          }
          break;
        }
      }

      if ( assignedColor == -1 )
      {
        // no existing colors available for this feature, so add new color to pool and repeat
        ++currentColorCount;
        needMoreColors = true;
        break;
      }

      vertexColors[vertex.vertexId] = assignedColor;
      maxUsedColor = std::max( maxUsedColor, assignedColor );

      switch ( mode )
      {
        case BalanceMode::Count:
          colorCounts[assignedColor] += 1;
          break;
        case BalanceMode::Cost:
          colorCosts[assignedColor] += graph->vertexCost( vertex.vertexId, vertexCostIndex );
          break;
        case BalanceMode::Distance:
          verticesByColor[assignedColor].push_back( vertex.vertexId );
          break;
      }
    }

    if ( !needMoreColors )
    {
      if ( feedback )
      {
        feedback->setProgress( 100.0 );
      }
      if ( colorCount )
        *colorCount = maxUsedColor + 1;
      return vertexColors;
    }
  }
}
