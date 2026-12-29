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
#include "qgslinestring.h"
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

std::unique_ptr<QgsAbstractGeometry> QgsGraphAnalyzer::constructPathGeometry( const QgsGraph &graph, const QVector<qsizetype> &tree, qsizetype startVertexIdx, qsizetype endVertexIdx, bool preserveCurves )
{
  if ( !graph.hasVertex( startVertexIdx ) || !graph.hasVertex( endVertexIdx ) )
    return nullptr;

  if ( startVertexIdx == endVertexIdx )
  {
    const QgsPointXY pt = graph.vertexPoint( startVertexIdx );
    return std::make_unique<QgsLineString>( QVector<QgsPointXY> { pt, pt } );
  }

  if ( endVertexIdx >= tree.size() || tree.at( endVertexIdx ) == -1 )
    return nullptr;

  // path is collected backwards from the end to the start
  QVector<QgsGeometry> paths;
  qsizetype currentVertex = endVertexIdx;
  while ( currentVertex != startVertexIdx )
  {
    if ( currentVertex < 0 || currentVertex >= tree.size() )
      return nullptr;

    const qsizetype edgeId = tree.at( currentVertex );
    if ( edgeId < 0 || !graph.hasEdge( edgeId ) )
      return nullptr;

    const qsizetype fromVertex = graph.edgeFromVertex( edgeId );
    QgsGeometry edgeGeom = graph.edgeGeometry( edgeId );
    if ( edgeGeom.isNull() )
    {
      // be tolerant if graph was created with edge geometries
      edgeGeom = QgsGeometry( new QgsLineString( QgsPoint( graph.vertexPoint( fromVertex ) ), QgsPoint( graph.vertexPoint( currentVertex ) ) ) );
    }
    paths.append( edgeGeom );
    currentVertex = fromVertex;
  }

  // reverse path components, so we build the path from START to END
  std::reverse( paths.begin(), paths.end() );

  std::unique_ptr<QgsCurve> pathGeometry;
  if ( preserveCurves )
  {
    pathGeometry = std::make_unique<QgsCompoundCurve>();
  }
  else
  {
    pathGeometry = std::make_unique<QgsLineString>();
  }

  for ( const QgsGeometry &edgeGeom : std::as_const( paths ) )
  {
    const QgsCurve *curve = qgsgeometry_cast<const QgsCurve *>( edgeGeom.constGet() );
    if ( !curve ) // should not happen
      continue;

    if ( auto simpleCurve = qgsgeometry_cast<QgsSimpleCurve *>( pathGeometry.get() ) )
    {
      if ( const QgsSimpleCurve *partSimple = qgsgeometry_cast<const QgsSimpleCurve *>( curve ) )
      {
        simpleCurve->append( partSimple );
      }
      else
      {
        std::unique_ptr<QgsLineString> segmentized( curve->curveToLine() );
        simpleCurve->append( segmentized.get() );
      }
    }
    else if ( auto compoundCurve = qgsgeometry_cast<QgsCompoundCurve *>( pathGeometry.get() ) )
    {
      if ( const QgsCompoundCurve *subPart = qgsgeometry_cast<const QgsCompoundCurve *>( curve ) )
      {
        for ( int i = 0; i < subPart->nCurves(); ++i )
        {
          compoundCurve->addCurve( subPart->curveAt( i )->clone() );
        }
      }
      else
      {
        compoundCurve->addCurve( curve->clone() );
      }
    }
  }

  return pathGeometry;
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

  const qsizetype vertexIdUpperBound = graph->vertexIdUpperBound();
  QVector<int> vertexColors( vertexIdUpperBound, -1 );

  // "DSATUR" coloring method
  QVector<qsizetype> activeVertices;
  activeVertices.reserve( graph->vertexCount() );
  QVector<QVector<qsizetype>> neighbors( vertexIdUpperBound );
  QVector<qsizetype> seen( vertexIdUpperBound, -1 );

  // convert to an undirected graph -- we don't want duplicate edges for DSATUR
  for ( qsizetype vertexId = 0; vertexId < vertexIdUpperBound; ++vertexId )
  {
    if ( feedback && feedback->isCanceled() )
      return {};

    if ( !graph->hasVertex( vertexId ) )
      continue;

    activeVertices.push_back( vertexId );

    QVector<qsizetype> &vertexNeighbors = neighbors[vertexId];
    for ( const qsizetype edgeId : graph->outgoingEdges( vertexId ) )
    {
      const qsizetype other = graph->edgeToVertex( edgeId );
      if ( other != vertexId && seen[other] != vertexId )
      {
        seen[other] = vertexId;
        vertexNeighbors.push_back( other );
      }
    }
    for ( const qsizetype edgeId : graph->incomingEdges( vertexId ) )
    {
      const qsizetype other = graph->edgeFromVertex( edgeId );
      if ( other != vertexId && seen[other] != vertexId )
      {
        seen[other] = vertexId;
        vertexNeighbors.push_back( other );
      }
    }
  }

  if ( activeVertices.isEmpty() )
  {
    if ( feedback )
      feedback->setProgress( 100.0 );
    return vertexColors;
  }

  // sort by descending neighbor count, this is used as tie-breaker in DSATUR
  std::sort( activeVertices.begin(), activeVertices.end(), [&neighbors]( qsizetype a, qsizetype b ) {
    const qsizetype degreeA = neighbors[a].size();
    const qsizetype degreeB = neighbors[b].size();
    return ( degreeA != degreeB ) ? ( degreeA > degreeB ) : ( a < b );
  } );

  const qsizetype totalVertices = activeVertices.size();
  const double step = 100.0 / static_cast<double>( totalVertices );

  // counts and costs for each color already assigned
  QVector<qsizetype> colorCounts;
  QVector<double> colorCosts;
  QVector<QVector<qsizetype>> verticesByColor;
  // DSATUR state for vertices
  QVector<bool> isColored( vertexIdUpperBound, false );
  // saturation degree = "number of unique color already assigned to the vertex's neighbors"
  QVector<int> saturationDegree( vertexIdUpperBound, 0 );
  // tracks which colors are in use by neighbors
  QVector<bool> neighborHasColor;

  int currentColorCount = std::max( 1, minColors );

  while ( true )
  {
    if ( feedback && feedback->isCanceled() )
    {
      return {};
    }

    // reset state for this iteration of currentColorCount
    std::fill( vertexColors.begin(), vertexColors.end(), -1 );
    std::fill( isColored.begin(), isColored.end(), false );
    std::fill( saturationDegree.begin(), saturationDegree.end(), 0 );
    neighborHasColor.assign( vertexIdUpperBound * currentColorCount, false );
    colorCounts.assign( currentColorCount, 0 );
    colorCosts.assign( currentColorCount, 0.0 );
    if ( mode == BalanceMode::Distance )
    {
      verticesByColor.assign( currentColorCount, {} );
    }

    bool needMoreColors = false;
    int maxUsedColor = 0;

    for ( qsizetype coloredCount = 0; coloredCount < totalVertices; ++coloredCount )
    {
      if ( feedback )
      {
        if ( feedback->isCanceled() )
        {
          return {};
        }
        feedback->setProgress( coloredCount * step );
      }

      // DSATUR algorithm - pick the uncolored vertex with highest saturation degree,
      // (using vertex degree if multiple ties)
      qsizetype currentVertexId = -1;
      int maximumSaturation = -1;
      for ( const qsizetype vertexId : std::as_const( activeVertices ) )
      {
        if ( isColored[vertexId] )
          continue;

        if ( saturationDegree[vertexId] > maximumSaturation )
        {
          maximumSaturation = saturationDegree[vertexId];
          currentVertexId = vertexId;
        }
      }

      const bool *colorsUsedByNeighbors = neighborHasColor.constData() + currentVertexId * currentColorCount;
      int assignedColor = -1;

      switch ( mode )
      {
        case BalanceMode::Count:
        {
          // choose least used available color
          qsizetype bestCount = std::numeric_limits<qsizetype>::max();
          for ( int c = 0; c < currentColorCount; ++c )
          {
            if ( !colorsUsedByNeighbors[c] && colorCounts[c] < bestCount )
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
            if ( !colorsUsedByNeighbors[c] && colorCosts[c] < bestCost )
            {
              bestCost = colorCosts[c];
              assignedColor = c;
            }
          }
          break;
        }

        case BalanceMode::Distance:
        {
          const QgsPointXY vertexPoint = graph->vertexPoint( currentVertexId );
          double bestDist = -1.0;

          // find vertices for all available colors, loop through these, and calculate the minimum
          // distance from this vertex to the nearest vertex with each assigned color
          for ( int c = 0; c < currentColorCount; ++c )
          {
            if ( colorsUsedByNeighbors[c] )
              continue;

            double minSqrDistForColor = std::numeric_limits<double>::max();
            for ( const qsizetype otherVertex : std::as_const( verticesByColor[c] ) )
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

      vertexColors[currentVertexId] = assignedColor;
      isColored[currentVertexId] = true;
      maxUsedColor = std::max( maxUsedColor, assignedColor );

      switch ( mode )
      {
        case BalanceMode::Count:
          colorCounts[assignedColor] += 1;
          break;
        case BalanceMode::Cost:
          colorCosts[assignedColor] += graph->vertexCost( currentVertexId, vertexCostIndex );
          break;
        case BalanceMode::Distance:
          verticesByColor[assignedColor].push_back( currentVertexId );
          break;
      }

      // update saturation for uncolored neighbors
      for ( const qsizetype neighbor : std::as_const( neighbors[currentVertexId] ) )
      {
        if ( isColored[neighbor] )
          continue;

        if ( !neighborHasColor[neighbor * currentColorCount + assignedColor] )
        {
          neighborHasColor[neighbor * currentColorCount + assignedColor] = true;
          saturationDegree[neighbor] += 1;
        }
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
