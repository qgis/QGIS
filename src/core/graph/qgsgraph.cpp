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

#include "qgsgraph.h"

#include "qgscurve.h"
#include "qgsgraphedge.h"
#include "qgsgraphvertex.h"

#include <QSet>

qsizetype QgsGraph::addVertex( const QgsPointXY &pt, const QVector<double> &costs, const QVariantMap &metadata )
{
  if ( costs.size() > mVertexCostValues.size() )
  {
    const qsizetype oldCostCount = mVertexCostValues.size();
    const qsizetype currentVertexSlots = mVertexPoints.size();
    mVertexCostValues.resize( costs.size() );
    for ( qsizetype s = oldCostCount; s < costs.size(); ++s )
    {
      mVertexCostValues[s].resize( currentVertexSlots );
    }
  }

  if ( !metadata.isEmpty() && mVertexMetadata.isEmpty() )
  {
    mVertexMetadata.resize( mVertexPoints.size() );
  }

  qsizetype newVertexIndex = 0;
  if ( !mFreeVertices.isEmpty() )
  {
    // recycle a previously deleted vertex ID
    newVertexIndex = mFreeVertices.takeLast();
    mVertexPoints[newVertexIndex] = pt;
    mIncomingEdges[newVertexIndex].clear();
    mOutgoingEdges[newVertexIndex].clear();
    mVertexIsActive[newVertexIndex] = true;
    for ( qsizetype s = 0; s < mVertexCostValues.size(); ++s )
    {
      mVertexCostValues[s][newVertexIndex] = costs.value( s );
    }
    if ( !mVertexMetadata.isEmpty() )
    {
      mVertexMetadata[newVertexIndex] = metadata;
    }
  }
  else
  {
    newVertexIndex = mVertexPoints.size();
    mVertexPoints.push_back( pt );
    mIncomingEdges.push_back( {} );
    mOutgoingEdges.push_back( {} );
    mVertexIsActive.push_back( true );
    for ( qsizetype s = 0; s < mVertexCostValues.size(); ++s )
    {
      mVertexCostValues[s].push_back( costs.value( s ) );
    }
    if ( !mVertexMetadata.isEmpty() || !metadata.isEmpty() )
    {
      mVertexMetadata.push_back( metadata );
    }
  }

  ++mVertexCount;

  if ( !mPointIndexDirty )
  {
    mPointToVertexId.insert( pt, newVertexIndex );
  }

  return newVertexIndex;
}

qsizetype QgsGraph::addEdge( qsizetype fromVertexIdx, qsizetype toVertexIdx, const QVector<QVariant> &strategies, const QgsGeometry &geometry )
{
  if ( !hasVertex( fromVertexIdx ) || !hasVertex( toVertexIdx ) )
  {
    Q_ASSERT_X( false, "QgsGraph::addEdge()", "Invalid vertex ID" );
    return -1;
  }

  if ( strategies.size() > mEdgeStrategyValues.size() )
  {
    const qsizetype oldStrategyCount = mEdgeStrategyValues.size();
    const qsizetype currentEdgeSlots = mEdgeFrom.size();
    mEdgeStrategyValues.resize( strategies.size() );
    for ( qsizetype s = oldStrategyCount; s < strategies.size(); ++s )
    {
      mEdgeStrategyValues[s].resize( currentEdgeSlots );
    }
  }

  if ( !geometry.isNull() )
  {
    mEdgeGeometries.resize( mEdgeFrom.size() );
  }

  qsizetype newEdgeIndex = 0;
  if ( !mFreeEdges.isEmpty() )
  {
    // recycle a previously deleted edge ID
    newEdgeIndex = mFreeEdges.takeLast();
    mEdgeFrom[newEdgeIndex] = fromVertexIdx;
    mEdgeTo[newEdgeIndex] = toVertexIdx;
    for ( qsizetype s = 0; s < mEdgeStrategyValues.size(); ++s )
      mEdgeStrategyValues[s][newEdgeIndex] = strategies.value( s );
    mEdgeIsActive[newEdgeIndex] = true;
    if ( !geometry.isNull() || !mEdgeGeometries.isEmpty() )
    {
      mEdgeGeometries[newEdgeIndex] = geometry;
    }
  }
  else
  {
    newEdgeIndex = mEdgeFrom.size();
    mEdgeFrom.push_back( fromVertexIdx );
    mEdgeTo.push_back( toVertexIdx );
    for ( qsizetype s = 0; s < mEdgeStrategyValues.size(); ++s )
      mEdgeStrategyValues[s].push_back( strategies.value( s ) );
    mEdgeIsActive.push_back( true );
    if ( !geometry.isNull() || !mEdgeGeometries.isEmpty() )
    {
      mEdgeGeometries.push_back( geometry );
    }
  }

  ++mEdgeCount;
  mOutgoingEdges[fromVertexIdx].push_back( newEdgeIndex );
  mIncomingEdges[toVertexIdx].push_back( newEdgeIndex );
  return newEdgeIndex;
}

QgsGraphVertex QgsGraph::vertex( qsizetype idx ) const
{
  if ( !hasVertex( idx ) )
  {
    Q_ASSERT_X( false, "QgsGraph::vertex()", "Invalid vertex ID" );
    return QgsGraphVertex();
  }
  QgsGraphVertex res = QgsGraphVertex( mVertexPoints[idx], idx );
  res.mIncomingEdges = QgsGraphEdgeIds( mIncomingEdges[idx].cbegin(), mIncomingEdges[idx].cend() );
  res.mOutgoingEdges = QgsGraphEdgeIds( mOutgoingEdges[idx].cbegin(), mOutgoingEdges[idx].cend() );
  res.mMetadata = mVertexMetadata.value( idx );
  res.mCosts.resize( mVertexCostValues.size() );
  for ( qsizetype s = 0; s < mVertexCostValues.size(); ++s )
    res.mCosts[s] = mVertexCostValues[s][idx];
  return res;
}

void QgsGraph::removeVertex( qsizetype index )
{
  if ( !hasVertex( index ) )
    return;

  // temporarily store existing edges attached to this vertex, so we can clean these up
  const VertexEdgeList incoming = std::move( mIncomingEdges[index] );
  const VertexEdgeList outgoing = std::move( mOutgoingEdges[index] );

  mIncomingEdges[index].clear();
  mOutgoingEdges[index].clear();

  mVertexIsActive[index] = false;
  if ( !mVertexMetadata.isEmpty() )
  {
    mVertexMetadata[index] = QVariantMap();
  }
  for ( qsizetype s = 0; s < mVertexCostValues.size(); ++s )
  {
    mVertexCostValues[s][index] = 0;
  }
  mFreeVertices.push_back( index );
  --mVertexCount;

  auto eraseEdge = [this]( qsizetype edgeId, bool isIncomingEdge ) {
    if ( !hasEdge( edgeId ) )
      return;

    if ( isIncomingEdge )
    {
      // edge was incoming to the vertex being removed, so we need to remove
      // it from the outgoing edges of the "from" vertex
      const qsizetype fromV = mEdgeFrom[edgeId];
      mOutgoingEdges[fromV].removeOne( edgeId );
    }
    else
    {
      // edge was outcoming from the vertex being removed, so we need to remove
      // it from the incoming edges of the "to" vertex
      const qsizetype toV = mEdgeTo[edgeId];
      mIncomingEdges[toV].removeOne( edgeId );
    }

    for ( qsizetype s = 0; s < mEdgeStrategyValues.size(); ++s )
      mEdgeStrategyValues[s][edgeId] = QVariant();
    mEdgeIsActive[edgeId] = false;
    if ( !mEdgeGeometries.isEmpty() )
    {
      mEdgeGeometries[edgeId] = QgsGeometry();
    }

    mFreeEdges.push_back( edgeId );
    --mEdgeCount;
  };

  for ( qsizetype edgeId : incoming )
  {
    eraseEdge( edgeId, true );
  }
  for ( qsizetype edgeId : outgoing )
  {
    eraseEdge( edgeId, false );
  }
  mPointIndexDirty = true;
}

QgsGraphEdge QgsGraph::edge( qsizetype idx ) const
{
  if ( !hasEdge( idx ) )
  {
    Q_ASSERT_X( false, "QgsGraph::edge()", "Invalid edge ID" );
    return QgsGraphEdge();
  }
  QgsGraphEdge res( idx, mEdgeFrom[idx], mEdgeTo[idx], mEdgeGeometries.value( idx ) );
  res.mStrategies.resize( mEdgeStrategyValues.size() );
  for ( qsizetype s = 0; s < mEdgeStrategyValues.size(); ++s )
    res.mStrategies[s] = mEdgeStrategyValues[s][idx];
  return res;
}

void QgsGraph::removeEdge( qsizetype index )
{
  if ( !hasEdge( index ) )
    return;

  const qsizetype fromV = mEdgeFrom[index];
  const qsizetype toV = mEdgeTo[index];

  for ( qsizetype s = 0; s < mEdgeStrategyValues.size(); ++s )
    mEdgeStrategyValues[s][index] = QVariant();
  mEdgeIsActive[index] = false;
  if ( !mEdgeGeometries.isEmpty() )
  {
    mEdgeGeometries[index] = QgsGeometry();
  }

  mFreeEdges.push_back( index );
  --mEdgeCount;

  auto cleanupVertexIfOrphaned = [this]( qsizetype v ) {
    if ( hasVertex( v ) && mOutgoingEdges[v].isEmpty() && mIncomingEdges[v].isEmpty() )
    {
      mVertexIsActive[v] = false;
      if ( !mVertexMetadata.isEmpty() )
      {
        mVertexMetadata[v] = QVariantMap();
      }
      for ( qsizetype s = 0; s < mVertexCostValues.size(); ++s )
      {
        mVertexCostValues[s][v] = 0;
      }
      mFreeVertices.push_back( v );
      --mVertexCount;
      mPointIndexDirty = true;
    }
  };

  mOutgoingEdges[fromV].removeOne( index );
  mIncomingEdges[toV].removeOne( index );

  cleanupVertexIfOrphaned( fromV );
  if ( toV != fromV )
    cleanupVertexIfOrphaned( toV );
}

qsizetype QgsGraph::vertexCount() const
{
  return mVertexCount;
}

qsizetype QgsGraph::edgeCount() const
{
  return mEdgeCount;
}

qsizetype QgsGraph::findVertex( const QgsPointXY &pt ) const
{
  if ( mPointIndexDirty )
  {
    mPointToVertexId.clear();
    mPointToVertexId.reserve( mVertexCount );
    for ( qsizetype i = 0; i < mVertexIsActive.size(); ++i )
    {
      if ( mVertexIsActive[i] )
      {
        mPointToVertexId.insert( mVertexPoints[i], i );
      }
    }
    mPointIndexDirty = false;
  }
  return mPointToVertexId.value( pt, -1 );
}

bool QgsGraph::hasVertex( qsizetype index ) const
{
  return index >= 0 && index < mVertexIsActive.size() && mVertexIsActive[index];
}

bool QgsGraph::splitEdge( qsizetype edgeIdx, double fraction, qsizetype &newVertex, qsizetype &firstNewEdge, qsizetype &secondNewEdge, bool splitOpposite )
{
  if ( !hasEdge( edgeIdx ) )
    return false;

  const qsizetype fromIdx = mEdgeFrom[edgeIdx];
  const qsizetype toIdx = mEdgeTo[edgeIdx];
  if ( !hasVertex( fromIdx ) || !hasVertex( toIdx ) )
    return false;

  // linearly interpolate the new vertex position
  const double f1 = std::clamp( fraction, 0.0, 1.0 );
  const double f2 = 1.0 - f1;
  const QgsPointXY &fromPt = mVertexPoints[fromIdx];
  const QgsPointXY &toPt = mVertexPoints[toIdx];

  QgsPointXY splitPt;
  const QgsGeometry edgeGeometry = mEdgeGeometries.value( edgeIdx );
  QgsGeometry edge1Geometry;
  QgsGeometry edge2Geometry;
  if ( edgeGeometry.isNull() )
  {
    splitPt = QgsPointXY( fromPt.x() + f1 * ( toPt.x() - fromPt.x() ), fromPt.y() + f1 * ( toPt.y() - fromPt.y() ) );
  }
  else
  {
    // interpolate actual split point from edge geometry
    const double edgeLength = edgeGeometry.length();
    const double splitLength = f1 * edgeLength;
    splitPt = edgeGeometry.interpolate( splitLength ).asPoint();
    if ( const QgsCurve *edgeCurve = qgsgeometry_cast< const QgsCurve * >( edgeGeometry.constGet() ) )
    {
      edge1Geometry = QgsGeometry( edgeCurve->curveSubstring( 0, splitLength ) );
      edge2Geometry = QgsGeometry( edgeCurve->curveSubstring( splitLength, edgeLength ) );
    }
  }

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
  QVector<QVariant> edgeStrategies( mEdgeStrategyValues.size() );
  for ( qsizetype s = 0; s < mEdgeStrategyValues.size(); ++s )
  {
    edgeStrategies[s] = std::move( mEdgeStrategyValues[s][edgeIdx] );
    mEdgeStrategyValues[s][edgeIdx] = QVariant();
  }

  mOutgoingEdges[fromIdx].removeOne( edgeIdx );
  mIncomingEdges[toIdx].removeOne( edgeIdx );
  mEdgeIsActive[edgeIdx] = false;
  if ( !mEdgeGeometries.isEmpty() )
  {
    mEdgeGeometries[edgeIdx] = QgsGeometry();
  }
  mFreeEdges.push_back( edgeIdx );
  --mEdgeCount;

  firstNewEdge = addEdge( fromIdx, newVertex, scaleStrategies( edgeStrategies, f1 ), edge1Geometry );
  secondNewEdge = addEdge( newVertex, toIdx, scaleStrategies( edgeStrategies, f2 ), edge2Geometry );

  if ( oppositeEdgeIdx != -1 && hasEdge( oppositeEdgeIdx ) )
  {
    QVector<QVariant> oppositeEdgeStrategies( mEdgeStrategyValues.size() );
    for ( qsizetype s = 0; s < mEdgeStrategyValues.size(); ++s )
    {
      oppositeEdgeStrategies[s] = std::move( mEdgeStrategyValues[s][oppositeEdgeIdx] );
      mEdgeStrategyValues[s][oppositeEdgeIdx] = QVariant();
    }

    const QgsGeometry oppositeEdgeGeometry = mEdgeGeometries.value( oppositeEdgeIdx );
    QgsGeometry oppositeEdge1Geometry;
    QgsGeometry oppositeEdge2Geometry;
    if ( !oppositeEdgeGeometry.isNull() )
    {
      // interpolate actual split point from edge geometry
      const double edgeLength = oppositeEdgeGeometry.length();
      const double splitLength = f2 * edgeLength;
      if ( const QgsCurve *edgeCurve = qgsgeometry_cast< const QgsCurve * >( oppositeEdgeGeometry.constGet() ) )
      {
        oppositeEdge1Geometry = QgsGeometry( edgeCurve->curveSubstring( 0, splitLength ) );
        oppositeEdge2Geometry = QgsGeometry( edgeCurve->curveSubstring( splitLength, edgeLength ) );
      }
    }

    mOutgoingEdges[toIdx].removeOne( oppositeEdgeIdx );
    mIncomingEdges[fromIdx].removeOne( oppositeEdgeIdx );
    mEdgeIsActive[oppositeEdgeIdx] = false;
    if ( !mEdgeGeometries.isEmpty() )
    {
      mEdgeGeometries[oppositeEdgeIdx] = QgsGeometry();
    }
    mFreeEdges.push_back( oppositeEdgeIdx );
    --mEdgeCount;

    addEdge( toIdx, newVertex, scaleStrategies( oppositeEdgeStrategies, f2 ), oppositeEdge1Geometry );
    addEdge( newVertex, fromIdx, scaleStrategies( oppositeEdgeStrategies, f1 ), oppositeEdge2Geometry );
  }

  return true;
}

bool QgsGraph::hasEdge( qsizetype index ) const
{
  return index >= 0 && index < mEdgeIsActive.size() && mEdgeIsActive[index];
}

qsizetype QgsGraph::findOppositeEdge( qsizetype index ) const
{
  if ( !hasEdge( index ) )
    return -1;

  const qsizetype fromVertex = mEdgeFrom[index];
  const qsizetype toVertex = mEdgeTo[index];

  if ( !hasVertex( toVertex ) )
    return -1;

  // look for edges which start at toVertex
  for ( qsizetype candidate : mOutgoingEdges[toVertex] )
  {
    if ( mEdgeTo[candidate] == fromVertex )
      return candidate;
  }
  return -1;
}
