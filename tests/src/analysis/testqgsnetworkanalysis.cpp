/***************************************************************************
  testqgsnetworkanalysis.cpp
  --------------------------
Date                 : November 2017
Copyright            : (C) 2017 by Nyall Dawson
Email                : nyall dot dawson at gmail dot com
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/
#include "qgstest.h"

#include <QString>

using namespace Qt::StringLiterals;

//header for class being tested
#include "qgis.h"
#include "qgsgeometry.h"
#include <qgsapplication.h>
#include "qgsvectordataprovider.h"
#include "qgsvectorlayer.h"
#include "qgsvectorlayerdirector.h"
#include "qgsnetworkdistancestrategy.h"
#include "qgsgraphbuilder.h"
#include "qgsgraph.h"
#include "qgsgraphanalyzer.h"
#include "qgsnetworkspeedstrategy.h"
#include "qgsgeos.h"

class TestQgsNetworkAnalysis : public QgsTest
{
    Q_OBJECT

  public:
    TestQgsNetworkAnalysis()
      : QgsTest( u"Network Analysis Tests"_s )
    {}

  private slots:
    void initTestCase();    // will be called before the first testfunction is executed.
    void cleanupTestCase(); // will be called after the last testfunction was executed.
    void init();            // will be called before each testfunction is executed.
    void cleanup();         // will be called after every testfunction.
    void testGraph();
    void testBuild();
    void testBuildRetainGeometries();
    void testBuildTolerance();
    void testBuildToleranceRetainGeometries();
    void dijkkjkjkskkjsktra();
    void testRouteFail();
    void testRouteFail2();
    void testSpeedStrategy();
    void testCurvedGeometries();
    void testCurvedGeometriesRetain();
    void testDjikstraShortcutEndPointVertices();
    void testVertexColoring();

  private:
    std::unique_ptr<QgsVectorLayer> buildNetwork();
};

class TestNetworkStrategy : public QgsNetworkStrategy
{
    QSet<int> requiredAttributes() const override { return QSet<int>() << 0; }
    QVariant cost( double, const QgsFeature &f ) const override { return f.attribute( 0 ); }
};

void TestQgsNetworkAnalysis::initTestCase()
{
  //
  // Runs once before any tests are run
  //
  // init QGIS's paths - true means that all path will be inited from prefix
  QgsApplication::init();
  QgsApplication::initQgis();
}
void TestQgsNetworkAnalysis::cleanupTestCase()
{
  QgsApplication::exitQgis();
}
void TestQgsNetworkAnalysis::init()
{}
void TestQgsNetworkAnalysis::cleanup()
{}

void TestQgsNetworkAnalysis::testGraph()
{
  QgsGraph graph;
  QCOMPARE( graph.vertexCount(), 0 );
  QCOMPARE( graph.edgeCount(), 0 );
  graph.addVertex( QgsPointXY( 1, 2 ) );
  QCOMPARE( graph.vertexCount(), 1 );
  QCOMPARE( graph.vertex( 0 ).point(), QgsPointXY( 1, 2 ) );
  QVERIFY( graph.vertex( 0 ).outgoingEdges().empty() );
  QVERIFY( graph.vertex( 0 ).incomingEdges().empty() );
  QCOMPARE( graph.findVertex( QgsPointXY( 1, 2 ) ), 0 );
  graph.addVertex( QgsPointXY( 3, 4 ) );
  QCOMPARE( graph.vertexCount(), 2 );
  QCOMPARE( graph.vertex( 1 ).point(), QgsPointXY( 3, 4 ) );
  QVERIFY( graph.vertex( 1 ).outgoingEdges().empty() );
  QVERIFY( graph.vertex( 1 ).incomingEdges().empty() );
  QCOMPARE( graph.findVertex( QgsPointXY( 1, 2 ) ), 0 );
  QCOMPARE( graph.findVertex( QgsPointXY( 3, 4 ) ), 1 );
  QCOMPARE( graph.edgeCount(), 0 );

  graph.addEdge( 0, 1, QVector<QVariant>() << 9 );
  QCOMPARE( graph.edgeCount(), 1 );
  QCOMPARE( graph.edge( 0 ).cost( 0 ).toInt(), 9 );
  QCOMPARE( graph.edge( 0 ).fromVertex(), 0 );
  QCOMPARE( graph.edge( 0 ).toVertex(), 1 );
  QCOMPARE( graph.vertex( 0 ).incomingEdges(), QList<qsizetype>() );
  QCOMPARE( graph.vertex( 0 ).outgoingEdges(), QList<qsizetype>() << 0 );
  QCOMPARE( graph.vertex( 1 ).incomingEdges(), QList<qsizetype>() << 0 );
  QCOMPARE( graph.vertex( 1 ).outgoingEdges(), QList<qsizetype>() );

  graph.addVertex( QgsPointXY( 7, 8 ) );
  QCOMPARE( graph.vertexCount(), 3 );
  QCOMPARE( graph.vertex( 2 ).point(), QgsPointXY( 7, 8 ) );
  QVERIFY( graph.vertex( 2 ).outgoingEdges().empty() );
  QVERIFY( graph.vertex( 2 ).incomingEdges().empty() );
  QCOMPARE( graph.edgeCount(), 1 );
  graph.addEdge( 1, 2, QVector<QVariant>() << 8 );

  QCOMPARE( graph.edge( 1 ).cost( 0 ).toInt(), 8 );
  QCOMPARE( graph.edge( 1 ).fromVertex(), 1 );
  QCOMPARE( graph.edge( 1 ).toVertex(), 2 );
  QCOMPARE( graph.vertex( 1 ).incomingEdges(), QList<qsizetype>() << 0 );
  QCOMPARE( graph.vertex( 1 ).outgoingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph.vertex( 2 ).incomingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph.vertex( 2 ).outgoingEdges(), QList<qsizetype>() );
}

std::unique_ptr<QgsVectorLayer> TestQgsNetworkAnalysis::buildNetwork()
{
  auto l = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:4326&field=cost:int"_s, u"x"_s, u"memory"_s );

  QgsFeature ff( 0 );
  const QgsGeometry refGeom = QgsGeometry::fromWkt( u"LineString(0 0, 10 0, 10 10)"_s );
  ff.setGeometry( refGeom );
  ff.setAttributes( QgsAttributes() << 1 );
  QgsFeatureList flist;
  flist << ff;
  l->dataProvider()->addFeatures( flist );

  return l;
}

void TestQgsNetworkAnalysis::testBuild()
{
  std::unique_ptr<QgsVectorLayer> network = buildNetwork();
  auto director = std::make_unique<QgsVectorLayerDirector>( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Both );
  auto strategy = std::make_unique<QgsNetworkDistanceStrategy>();
  director->addStrategy( strategy.release() );
  auto builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );

  QVector<QgsPointXY> snapped;
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 10, 10 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 10, 10 ) );
  std::unique_ptr<QgsGraph> graph( builder->takeGraph() );
  QCOMPARE( graph->vertexCount(), 3 );
  QCOMPARE( graph->edgeCount(), 4 );
  QCOMPARE( graph->vertex( 0 ).point(), QgsPointXY( 0, 0 ) );
  QCOMPARE( graph->vertex( 0 ).outgoingEdges(), QList<qsizetype>() << 0 );
  QCOMPARE( graph->edge( 0 ).fromVertex(), 0 );
  QCOMPARE( graph->edge( 0 ).toVertex(), 1 );
  QCOMPARE( graph->vertex( 0 ).incomingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph->edge( 1 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 1 ).toVertex(), 0 );
  QCOMPARE( graph->vertex( 1 ).point(), QgsPointXY( 10, 0 ) );
  QCOMPARE( graph->vertex( 1 ).outgoingEdges(), QList<qsizetype>() << 1 << 2 );
  QCOMPARE( graph->vertex( 1 ).incomingEdges(), QList<qsizetype>() << 0 << 3 );
  QCOMPARE( graph->edge( 3 ).fromVertex(), 2 );
  QCOMPARE( graph->edge( 3 ).toVertex(), 1 );
  QCOMPARE( graph->edge( 2 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 2 ).toVertex(), 2 );
  QCOMPARE( graph->vertex( 2 ).point(), QgsPointXY( 10, 10 ) );
  QCOMPARE( graph->vertex( 2 ).outgoingEdges(), QList<qsizetype>() << 3 );
  QCOMPARE( graph->vertex( 2 ).incomingEdges(), QList<qsizetype>() << 2 );

  // test sources for vertices
  {
    const std::vector< QgsVectorLayerDirector::VertexSourceInfo > &sources = director->sourcesForVertex( 0 );
    QCOMPARE( sources.size(), 1 );
    QCOMPARE( sources.at( 0 ).fid, 1 );
    QCOMPARE( sources.at( 0 ).partId, 0 );
  }
  {
    const std::vector< QgsVectorLayerDirector::VertexSourceInfo > &sources = director->sourcesForVertex( 1 );
    QCOMPARE( sources.size(), 1 );
    QCOMPARE( sources.at( 0 ).fid, 1 );
    QCOMPARE( sources.at( 0 ).partId, 0 );
  }
  {
    const std::vector< QgsVectorLayerDirector::VertexSourceInfo > &sources = director->sourcesForVertex( 2 );
    QCOMPARE( sources.size(), 1 );
    QCOMPARE( sources.at( 0 ).fid, 1 );
    QCOMPARE( sources.at( 0 ).partId, 0 );
  }

  builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 10, 0 ) << QgsPointXY( 10, 10 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 10, 0 ) << QgsPointXY( 10, 10 ) );

  builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );
  director->makeGraph( builder.get(), QVector<QgsPointXY>(), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() );

  builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 0.2, 0.1 ) << QgsPointXY( 10.1, 9 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 0.2, 0.0 ) << QgsPointXY( 10.0, 9 ) );
  graph = builder->takeGraph();
  QCOMPARE( graph->vertexCount(), 5 );
  QCOMPARE( graph->edgeCount(), 8 );
}

void TestQgsNetworkAnalysis::testBuildRetainGeometries()
{
  std::unique_ptr<QgsVectorLayer> network = buildNetwork();

  QgsFeature ff( 1 );
  const QgsGeometry refGeom = QgsGeometry::fromWkt( u"LineString(10 10, 30 10)"_s );
  ff.setGeometry( refGeom );
  ff.setAttributes( QgsAttributes() << 2 );
  QgsFeatureList flist;
  flist << ff;
  network->dataProvider()->addFeatures( flist );

  auto director = std::make_unique<QgsVectorLayerDirector>( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Both, Qgis::GraphDirectorFlags() );
  auto strategy = std::make_unique<QgsNetworkDistanceStrategy>();
  director->addStrategy( strategy.release() );
  auto builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );

  QVector<QgsPointXY> snapped;
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 10, 10 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 10, 10 ) );
  std::unique_ptr<QgsGraph> graph( builder->takeGraph() );
  QCOMPARE( graph->vertexCount(), 3 );
  QCOMPARE( graph->edgeCount(), 4 );
  QCOMPARE( graph->vertex( 0 ).point(), QgsPointXY( 0, 0 ) );
  QCOMPARE( graph->vertex( 0 ).outgoingEdges(), QList<qsizetype>() << 0 );
  QCOMPARE( graph->edge( 0 ).fromVertex(), 0 );
  QCOMPARE( graph->edge( 0 ).toVertex(), 1 );
  QCOMPARE( graph->edge( 0 ).geometry().asWkt(), u"LineString (0 0, 10 0, 10 10)"_s );
  QCOMPARE( graph->vertex( 0 ).incomingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph->edge( 1 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 1 ).toVertex(), 0 );
  QCOMPARE( graph->edge( 1 ).geometry().asWkt(), u"LineString (10 10, 10 0, 0 0)"_s );
  QCOMPARE( graph->vertex( 1 ).point(), QgsPointXY( 10, 10 ) );
  QCOMPARE( graph->vertex( 1 ).outgoingEdges(), QList<qsizetype>() << 1 << 2 );
  QCOMPARE( graph->vertex( 1 ).incomingEdges(), QList<qsizetype>() << 0 << 3 );

  QCOMPARE( graph->edge( 3 ).fromVertex(), 2 );
  QCOMPARE( graph->edge( 3 ).toVertex(), 1 );
  QCOMPARE( graph->edge( 3 ).geometry().asWkt(), u"LineString (30 10, 10 10)"_s );
  QCOMPARE( graph->edge( 2 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 2 ).toVertex(), 2 );
  QCOMPARE( graph->edge( 2 ).geometry().asWkt(), u"LineString (10 10, 30 10)"_s );
  QCOMPARE( graph->vertex( 2 ).point(), QgsPointXY( 30, 10 ) );
  QCOMPARE( graph->vertex( 2 ).outgoingEdges(), QList<qsizetype>() << 3 );
  QCOMPARE( graph->vertex( 2 ).incomingEdges(), QList<qsizetype>() << 2 );

  // test sources for vertices
  {
    const std::vector< QgsVectorLayerDirector::VertexSourceInfo > &sources = director->sourcesForVertex( 0 );
    QCOMPARE( sources.size(), 1 );
    QCOMPARE( sources.at( 0 ).fid, 1 );
    QCOMPARE( sources.at( 0 ).partId, 0 );
  }
  {
    const std::vector< QgsVectorLayerDirector::VertexSourceInfo > &sources = director->sourcesForVertex( 1 );
    QCOMPARE( sources.size(), 2 );
    QCOMPARE( sources.at( 0 ).fid, 1 );
    QCOMPARE( sources.at( 0 ).partId, 0 );
    QCOMPARE( sources.at( 1 ).fid, 2 );
    QCOMPARE( sources.at( 1 ).partId, 0 );
  }
  {
    const std::vector< QgsVectorLayerDirector::VertexSourceInfo > &sources = director->sourcesForVertex( 2 );
    QCOMPARE( sources.size(), 1 );
    QCOMPARE( sources.at( 0 ).fid, 2 );
    QCOMPARE( sources.at( 0 ).partId, 0 );
  }

  // with tie points
  builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 10, 0 ) << QgsPointXY( 10, 10 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 10, 0 ) << QgsPointXY( 10, 10 ) );

  graph = builder->takeGraph();
  QCOMPARE( graph->vertexCount(), 4 );
  QCOMPARE( graph->edgeCount(), 6 );
  QCOMPARE( graph->vertex( 0 ).point(), QgsPointXY( 0, 0 ) );
  QCOMPARE( graph->vertex( 0 ).outgoingEdges(), QList<qsizetype>() << 0 );
  QCOMPARE( graph->edge( 0 ).fromVertex(), 0 );
  QCOMPARE( graph->edge( 0 ).toVertex(), 3 );
  QCOMPARE( graph->edge( 0 ).geometry().asWkt(), u"LineString (0 0, 10 0)"_s );
  QCOMPARE( graph->vertex( 0 ).incomingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph->edge( 1 ).fromVertex(), 3 );
  QCOMPARE( graph->edge( 1 ).toVertex(), 0 );
  QCOMPARE( graph->edge( 1 ).geometry().asWkt(), u"LineString (10 0, 0 0)"_s );
  QCOMPARE( graph->vertex( 1 ).point(), QgsPointXY( 10, 10 ) );
  QCOMPARE( graph->vertex( 1 ).outgoingEdges(), QList<qsizetype>() << 3 << 4 );
  QCOMPARE( graph->vertex( 1 ).incomingEdges(), QList<qsizetype>() << 2 << 5 );
  QCOMPARE( graph->edge( 3 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 3 ).toVertex(), 3 );
  QCOMPARE( graph->edge( 3 ).geometry().asWkt(), u"LineString (10 10, 10 0)"_s );
  QCOMPARE( graph->edge( 2 ).fromVertex(), 3 );
  QCOMPARE( graph->edge( 2 ).toVertex(), 1 );
  QCOMPARE( graph->edge( 2 ).geometry().asWkt(), u"LineString (10 0, 10 10)"_s );
  QCOMPARE( graph->vertex( 2 ).point(), QgsPointXY( 30, 10 ) );
  QCOMPARE( graph->vertex( 2 ).outgoingEdges(), QList<qsizetype>() << 5 );
  QCOMPARE( graph->vertex( 2 ).incomingEdges(), QList<qsizetype>() << 4 );
  QCOMPARE( graph->edge( 4 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 4 ).toVertex(), 2 );
  QCOMPARE( graph->edge( 4 ).geometry().asWkt(), u"LineString (10 10, 30 10)"_s );
  QCOMPARE( graph->edge( 5 ).fromVertex(), 2 );
  QCOMPARE( graph->edge( 5 ).toVertex(), 1 );
  QCOMPARE( graph->edge( 5 ).geometry().asWkt(), u"LineString (30 10, 10 10)"_s );
  QCOMPARE( graph->vertex( 3 ).point(), QgsPointXY( 10, 0 ) );
  QCOMPARE( graph->vertex( 3 ).outgoingEdges(), QList<qsizetype>() << 1 << 2 );
  QCOMPARE( graph->vertex( 3 ).incomingEdges(), QList<qsizetype>() << 0 << 3 );

  builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );
  director->makeGraph( builder.get(), QVector<QgsPointXY>(), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() );

  builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 0.2, 0.1 ) << QgsPointXY( 10.1, 9 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 0.2, 0.0 ) << QgsPointXY( 10.0, 9 ) );
  graph = builder->takeGraph();
  QCOMPARE( graph->vertexCount(), 5 );
  QCOMPARE( graph->edgeCount(), 8 );

  QCOMPARE( graph->vertex( 0 ).point(), QgsPointXY( 0, 0 ) );
  QCOMPARE( graph->vertex( 0 ).outgoingEdges(), QList<qsizetype>() << 0 );
  QCOMPARE( graph->edge( 0 ).fromVertex(), 0 );
  QCOMPARE( graph->edge( 0 ).toVertex(), 3 );
  QCOMPARE( graph->edge( 0 ).geometry().asWkt( 1 ), u"LineString (0 0, 0.2 0)"_s );
  QCOMPARE( graph->vertex( 0 ).incomingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph->edge( 1 ).fromVertex(), 3 );
  QCOMPARE( graph->edge( 1 ).toVertex(), 0 );
  QCOMPARE( graph->edge( 1 ).geometry().asWkt( 1 ), u"LineString (0.2 0, 0 0)"_s );
  QCOMPARE( graph->vertex( 1 ).point(), QgsPointXY( 10, 10 ) );
  QCOMPARE( graph->vertex( 1 ).outgoingEdges(), QList<qsizetype>() << 5 << 6 );
  QCOMPARE( graph->vertex( 1 ).incomingEdges(), QList<qsizetype>() << 4 << 7 );
  QCOMPARE( graph->edge( 3 ).fromVertex(), 4 );
  QCOMPARE( graph->edge( 3 ).toVertex(), 3 );
  QCOMPARE( graph->edge( 3 ).geometry().asWkt( 1 ), u"LineString (10 9, 10 0, 0.2 0)"_s );
  QCOMPARE( graph->edge( 2 ).fromVertex(), 3 );
  QCOMPARE( graph->edge( 2 ).toVertex(), 4 );
  QCOMPARE( graph->edge( 2 ).geometry().asWkt( 1 ), u"LineString (0.2 0, 10 0, 10 9)"_s );
  QCOMPARE( graph->vertex( 2 ).point(), QgsPointXY( 30, 10 ) );
  QCOMPARE( graph->vertex( 2 ).outgoingEdges(), QList<qsizetype>() << 7 );
  QCOMPARE( graph->vertex( 2 ).incomingEdges(), QList<qsizetype>() << 6 );
  QCOMPARE( graph->edge( 4 ).fromVertex(), 4 );
  QCOMPARE( graph->edge( 4 ).toVertex(), 1 );
  QCOMPARE( graph->edge( 4 ).geometry().asWkt(), u"LineString (10 9, 10 10)"_s );
  QCOMPARE( graph->edge( 5 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 5 ).toVertex(), 4 );
  QCOMPARE( graph->edge( 5 ).geometry().asWkt(), u"LineString (10 10, 10 9)"_s );
  QCOMPARE( graph->vertex( 3 ).point(), QgsPointXY( 0.2, 0 ) );
  QCOMPARE( graph->vertex( 3 ).outgoingEdges(), QList<qsizetype>() << 1 << 2 );
  QCOMPARE( graph->vertex( 3 ).incomingEdges(), QList<qsizetype>() << 0 << 3 );
  QCOMPARE( graph->edge( 4 ).fromVertex(), 4 );
  QCOMPARE( graph->edge( 4 ).toVertex(), 1 );
  QCOMPARE( graph->edge( 4 ).geometry().asWkt(), u"LineString (10 9, 10 10)"_s );
  QCOMPARE( graph->edge( 5 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 5 ).toVertex(), 4 );
  QCOMPARE( graph->edge( 5 ).geometry().asWkt(), u"LineString (10 10, 10 9)"_s );
  QCOMPARE( graph->edge( 6 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 6 ).toVertex(), 2 );
  QCOMPARE( graph->edge( 6 ).geometry().asWkt(), u"LineString (10 10, 30 10)"_s );
  QCOMPARE( graph->edge( 7 ).fromVertex(), 2 );
  QCOMPARE( graph->edge( 7 ).toVertex(), 1 );
  QCOMPARE( graph->edge( 7 ).geometry().asWkt(), u"LineString (30 10, 10 10)"_s );
  QCOMPARE( graph->vertex( 3 ).point(), QgsPointXY( 0.2, 0 ) );
  QCOMPARE( graph->vertex( 3 ).outgoingEdges(), QList<qsizetype>() << 1 << 2 );
  QCOMPARE( graph->vertex( 3 ).incomingEdges(), QList<qsizetype>() << 0 << 3 );
}

void TestQgsNetworkAnalysis::testBuildTolerance()
{
  std::unique_ptr<QgsVectorLayer> network = buildNetwork();
  // has already a linestring LineString(0 0, 10 0, 10 10)

  QgsFeature ff( 0 );
  // 0.1 distance gap
  const QgsGeometry refGeom = QgsGeometry::fromWkt( u"LineString(10.1 10, 20 10 )"_s );
  ff.setGeometry( refGeom );
  QgsFeatureList flist;
  flist << ff;
  network->dataProvider()->addFeatures( flist );

  auto director = std::make_unique<QgsVectorLayerDirector>( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Both );
  auto strategy = std::make_unique<QgsNetworkDistanceStrategy>();
  director->addStrategy( strategy.release() );
  auto builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );

  QVector<QgsPointXY> snapped;
  director->makeGraph( builder.get(), QVector<QgsPointXY>(), snapped );
  std::unique_ptr<QgsGraph> graph( builder->takeGraph() );
  QCOMPARE( graph->vertexCount(), 5 );
  QCOMPARE( graph->edgeCount(), 6 );
  QCOMPARE( graph->vertex( 0 ).point(), QgsPointXY( 0, 0 ) );
  QCOMPARE( graph->vertex( 0 ).outgoingEdges(), QList<qsizetype>() << 0 );
  QCOMPARE( graph->edge( 0 ).fromVertex(), 0 );
  QCOMPARE( graph->edge( 0 ).toVertex(), 1 );
  QCOMPARE( graph->vertex( 0 ).incomingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph->edge( 1 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 1 ).toVertex(), 0 );
  QCOMPARE( graph->vertex( 1 ).point(), QgsPointXY( 10, 0 ) );
  QCOMPARE( graph->vertex( 1 ).outgoingEdges(), QList<qsizetype>() << 1 << 2 );
  QCOMPARE( graph->vertex( 1 ).incomingEdges(), QList<qsizetype>() << 0 << 3 );
  QCOMPARE( graph->edge( 3 ).fromVertex(), 2 );
  QCOMPARE( graph->edge( 3 ).toVertex(), 1 );
  QCOMPARE( graph->edge( 2 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 2 ).toVertex(), 2 );
  QCOMPARE( graph->vertex( 2 ).point(), QgsPointXY( 10, 10 ) );
  QCOMPARE( graph->vertex( 2 ).outgoingEdges(), QList<qsizetype>() << 3 );
  QCOMPARE( graph->vertex( 2 ).incomingEdges(), QList<qsizetype>() << 2 );
  QCOMPARE( graph->vertex( 3 ).point(), QgsPointXY( 10.1, 10 ) );
  QCOMPARE( graph->vertex( 3 ).outgoingEdges(), QList<qsizetype>() << 4 );
  QCOMPARE( graph->vertex( 3 ).incomingEdges(), QList<qsizetype>() << 5 );
  QCOMPARE( graph->vertex( 4 ).point(), QgsPointXY( 20, 10 ) );
  QCOMPARE( graph->edge( 5 ).fromVertex(), 4 );
  QCOMPARE( graph->edge( 5 ).toVertex(), 3 );
  QCOMPARE( graph->edge( 4 ).fromVertex(), 3 );
  QCOMPARE( graph->edge( 4 ).toVertex(), 4 );

  // with tolerance
  const double tolerance = 0.11;

  builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, tolerance );
  director->makeGraph( builder.get(), QVector<QgsPointXY>(), snapped );
  graph = builder->takeGraph();
  QCOMPARE( graph->vertexCount(), 4 );
  QCOMPARE( graph->edgeCount(), 6 );
  QCOMPARE( graph->vertex( 0 ).point(), QgsPointXY( 0, 0 ) );
  QCOMPARE( graph->vertex( 0 ).outgoingEdges(), QList<qsizetype>() << 0 );
  QCOMPARE( graph->edge( 0 ).fromVertex(), 0 );
  QCOMPARE( graph->edge( 0 ).toVertex(), 1 );
  QCOMPARE( graph->vertex( 0 ).incomingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph->edge( 1 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 1 ).toVertex(), 0 );
  QCOMPARE( graph->vertex( 1 ).point(), QgsPointXY( 10, 0 ) );
  QCOMPARE( graph->vertex( 1 ).outgoingEdges(), QList<qsizetype>() << 1 << 2 );
  QCOMPARE( graph->vertex( 1 ).incomingEdges(), QList<qsizetype>() << 0 << 3 );
  QCOMPARE( graph->edge( 3 ).fromVertex(), 2 );
  QCOMPARE( graph->edge( 3 ).toVertex(), 1 );
  QCOMPARE( graph->edge( 2 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 2 ).toVertex(), 2 );
  QCOMPARE( graph->vertex( 2 ).point(), QgsPointXY( 10, 10 ) );
  QCOMPARE( graph->vertex( 2 ).outgoingEdges(), QList<qsizetype>() << 3 << 4 );
  QCOMPARE( graph->vertex( 2 ).incomingEdges(), QList<qsizetype>() << 2 << 5 );
  QCOMPARE( graph->vertex( 3 ).point(), QgsPointXY( 20, 10 ) );
  QCOMPARE( graph->vertex( 3 ).outgoingEdges(), QList<qsizetype>() << 5 );
  QCOMPARE( graph->vertex( 3 ).incomingEdges(), QList<qsizetype>() << 4 );
  QCOMPARE( graph->edge( 5 ).fromVertex(), 3 );
  QCOMPARE( graph->edge( 5 ).toVertex(), 2 );
  QCOMPARE( graph->edge( 4 ).fromVertex(), 2 );
  QCOMPARE( graph->edge( 4 ).toVertex(), 3 );

  // test sources for vertices
  {
    const std::vector< QgsVectorLayerDirector::VertexSourceInfo > &sources = director->sourcesForVertex( 0 );
    QCOMPARE( sources.size(), 1 );
    QCOMPARE( sources.at( 0 ).fid, 1 );
    QCOMPARE( sources.at( 0 ).partId, 0 );
  }
  {
    const std::vector< QgsVectorLayerDirector::VertexSourceInfo > &sources = director->sourcesForVertex( 1 );
    QCOMPARE( sources.size(), 1 );
    QCOMPARE( sources.at( 0 ).fid, 1 );
    QCOMPARE( sources.at( 0 ).partId, 0 );
  }
  {
    const std::vector< QgsVectorLayerDirector::VertexSourceInfo > &sources = director->sourcesForVertex( 2 );
    QCOMPARE( sources.size(), 2 );
    QCOMPARE( sources.at( 0 ).fid, 1 );
    QCOMPARE( sources.at( 0 ).partId, 0 );
    QCOMPARE( sources.at( 1 ).fid, 2 );
    QCOMPARE( sources.at( 1 ).partId, 0 );
  }
  {
    const std::vector< QgsVectorLayerDirector::VertexSourceInfo > &sources = director->sourcesForVertex( 3 );
    QCOMPARE( sources.size(), 1 );
    QCOMPARE( sources.at( 0 ).fid, 2 );
    QCOMPARE( sources.at( 0 ).partId, 0 );
  }
}

void TestQgsNetworkAnalysis::testBuildToleranceRetainGeometries()
{
  std::unique_ptr<QgsVectorLayer> network = buildNetwork();
  // has already a linestring LineString(0 0, 10 0, 10 10)

  QgsFeature ff( 0 );
  // 0.1 distance gap
  const QgsGeometry refGeom = QgsGeometry::fromWkt( u"LineString(10.1 10, 20 10 )"_s );
  ff.setGeometry( refGeom );
  QgsFeatureList flist;
  flist << ff;
  network->dataProvider()->addFeatures( flist );

  auto director = std::make_unique<QgsVectorLayerDirector>( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Both, Qgis::GraphDirectorFlags() );
  auto strategy = std::make_unique<QgsNetworkDistanceStrategy>();
  director->addStrategy( strategy.release() );
  auto builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );

  QVector<QgsPointXY> snapped;
  director->makeGraph( builder.get(), QVector<QgsPointXY>(), snapped );
  std::unique_ptr<QgsGraph> graph( builder->takeGraph() );
  QCOMPARE( graph->vertexCount(), 4 );
  QCOMPARE( graph->edgeCount(), 4 );
  QCOMPARE( graph->vertex( 0 ).point(), QgsPointXY( 0, 0 ) );
  QCOMPARE( graph->vertex( 0 ).outgoingEdges(), QList<qsizetype>() << 0 );
  QCOMPARE( graph->edge( 0 ).fromVertex(), 0 );
  QCOMPARE( graph->edge( 0 ).toVertex(), 1 );
  QCOMPARE( graph->edge( 0 ).geometry().asWkt(), u"LineString (0 0, 10 0, 10 10)"_s );
  QCOMPARE( graph->vertex( 0 ).incomingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph->edge( 1 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 1 ).toVertex(), 0 );
  QCOMPARE( graph->edge( 1 ).geometry().asWkt(), u"LineString (10 10, 10 0, 0 0)"_s );
  QCOMPARE( graph->vertex( 1 ).point(), QgsPointXY( 10, 10 ) );
  QCOMPARE( graph->vertex( 1 ).outgoingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph->vertex( 1 ).incomingEdges(), QList<qsizetype>() << 0 );
  QCOMPARE( graph->edge( 3 ).fromVertex(), 3 );
  QCOMPARE( graph->edge( 3 ).toVertex(), 2 );
  QCOMPARE( graph->edge( 3 ).geometry().asWkt( 1 ), u"LineString (20 10, 10.1 10)"_s );
  QCOMPARE( graph->edge( 2 ).fromVertex(), 2 );
  QCOMPARE( graph->edge( 2 ).toVertex(), 3 );
  QCOMPARE( graph->edge( 2 ).geometry().asWkt( 1 ), u"LineString (10.1 10, 20 10)"_s );
  QCOMPARE( graph->vertex( 2 ).point(), QgsPointXY( 10.1, 10 ) );
  QCOMPARE( graph->vertex( 2 ).outgoingEdges(), QList<qsizetype>() << 2 );
  QCOMPARE( graph->vertex( 2 ).incomingEdges(), QList<qsizetype>() << 3 );
  QCOMPARE( graph->vertex( 3 ).point(), QgsPointXY( 20, 10 ) );
  QCOMPARE( graph->vertex( 3 ).outgoingEdges(), QList<qsizetype>() << 3 );
  QCOMPARE( graph->vertex( 3 ).incomingEdges(), QList<qsizetype>() << 2 );

  // with tolerance
  const double tolerance = 0.11;

  builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, tolerance );
  director->makeGraph( builder.get(), QVector<QgsPointXY>(), snapped );
  graph = builder->takeGraph();
  QCOMPARE( graph->vertexCount(), 3 );
  QCOMPARE( graph->edgeCount(), 4 );
  QCOMPARE( graph->vertex( 0 ).point(), QgsPointXY( 0, 0 ) );
  QCOMPARE( graph->vertex( 0 ).outgoingEdges(), QList<qsizetype>() << 0 );
  QCOMPARE( graph->edge( 0 ).fromVertex(), 0 );
  QCOMPARE( graph->edge( 0 ).toVertex(), 1 );
  QCOMPARE( graph->edge( 0 ).geometry().asWkt(), u"LineString (0 0, 10 0, 10 10)"_s );
  QCOMPARE( graph->vertex( 0 ).incomingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph->edge( 1 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 1 ).toVertex(), 0 );
  QCOMPARE( graph->edge( 1 ).geometry().asWkt(), u"LineString (10 10, 10 0, 0 0)"_s );
  QCOMPARE( graph->vertex( 1 ).point(), QgsPointXY( 10, 10 ) );
  QCOMPARE( graph->vertex( 1 ).outgoingEdges(), QList<qsizetype>() << 1 << 2 );
  QCOMPARE( graph->vertex( 1 ).incomingEdges(), QList<qsizetype>() << 0 << 3 );
  QCOMPARE( graph->edge( 3 ).fromVertex(), 2 );
  QCOMPARE( graph->edge( 3 ).toVertex(), 1 );
  QCOMPARE( graph->edge( 3 ).geometry().asWkt( 1 ), u"LineString (20 10, 10.1 10)"_s );
  QCOMPARE( graph->edge( 2 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 2 ).toVertex(), 2 );
  QCOMPARE( graph->edge( 2 ).geometry().asWkt( 1 ), u"LineString (10.1 10, 20 10)"_s );
  QCOMPARE( graph->vertex( 2 ).point(), QgsPointXY( 20, 10 ) );
  QCOMPARE( graph->vertex( 2 ).outgoingEdges(), QList<qsizetype>() << 3 );
  QCOMPARE( graph->vertex( 2 ).incomingEdges(), QList<qsizetype>() << 2 );

  // test sources for vertices
  {
    const std::vector< QgsVectorLayerDirector::VertexSourceInfo > &sources = director->sourcesForVertex( 0 );
    QCOMPARE( sources.size(), 1 );
    QCOMPARE( sources.at( 0 ).fid, 1 );
    QCOMPARE( sources.at( 0 ).partId, 0 );
  }
  {
    const std::vector< QgsVectorLayerDirector::VertexSourceInfo > &sources = director->sourcesForVertex( 1 );
    QCOMPARE( sources.size(), 2 );
    QCOMPARE( sources.at( 0 ).fid, 1 );
    QCOMPARE( sources.at( 0 ).partId, 0 );
    QCOMPARE( sources.at( 1 ).fid, 2 );
    QCOMPARE( sources.at( 1 ).partId, 0 );
  }
  {
    const std::vector< QgsVectorLayerDirector::VertexSourceInfo > &sources = director->sourcesForVertex( 2 );
    QCOMPARE( sources.size(), 1 );
    QCOMPARE( sources.at( 0 ).fid, 2 );
    QCOMPARE( sources.at( 0 ).partId, 0 );
  }
}

void TestQgsNetworkAnalysis::dijkkjkjkskkjsktra()
{
  std::unique_ptr<QgsVectorLayer> network = buildNetwork();
  // has already a linestring LineString(0 0, 10 0, 10 10)

  // add some more lines to network
  QgsFeature ff( 0 );
  QgsFeatureList flist;

  ff.setGeometry( QgsGeometry::fromWkt( u"LineString(10 10, 20 10 )"_s ) );
  ff.setAttributes( QgsAttributes() << 2 );
  flist << ff;
  ff.setGeometry( QgsGeometry::fromWkt( u"LineString(10 20, 10 10 )"_s ) );
  ff.setAttributes( QgsAttributes() << 3 );
  flist << ff;
  ff.setGeometry( QgsGeometry::fromWkt( u"LineString(20 -10, 20 10 )"_s ) );
  ff.setAttributes( QgsAttributes() << 4 );
  flist << ff;
  network->dataProvider()->addFeatures( flist );

  /*
   Out network is:
   Numbers in brackets are cost for segment

  20           o
               |
               v (3)
               |    (2)
  10           o---->----o
               |         |
          (1)  ^         ^
         (1)   |         |
  0 o---->-----.         |(4)
                         |
                         ^
                         |
  -10                    o

    0          10        20

  */

  // build graph
  auto director = std::make_unique<QgsVectorLayerDirector>( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Both );
  std::unique_ptr<QgsNetworkStrategy> strategy = std::make_unique<TestNetworkStrategy>();
  director->addStrategy( strategy.release() );
  auto builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );

  QVector<QgsPointXY> snapped;
  director->makeGraph( builder.get(), QVector<QgsPointXY>(), snapped );
  std::unique_ptr<QgsGraph> graph( builder->takeGraph() );

  int startVertexIdx = graph->findVertex( QgsPointXY( 20, -10 ) );
  QVERIFY( startVertexIdx != -1 );

  // both directions
  QVector<qsizetype> resultTree;
  QVector<double> resultCost;
  QgsGraphAnalyzer::dijkstra( graph.get(), startVertexIdx, 0, &resultTree, &resultCost );

  int point_0_0_idx = graph->findVertex( QgsPointXY( 0, 0 ) );
  QVERIFY( point_0_0_idx != -1 );
  int point_10_0_idx = graph->findVertex( QgsPointXY( 10, 0 ) );
  QVERIFY( point_10_0_idx != -1 );
  int point_10_10_idx = graph->findVertex( QgsPointXY( 10, 10 ) );
  QVERIFY( point_10_10_idx != -1 );
  int point_10_20_idx = graph->findVertex( QgsPointXY( 10, 20 ) );
  QVERIFY( point_10_20_idx != -1 );
  int point_20_10_idx = graph->findVertex( QgsPointXY( 20, 10 ) );
  QVERIFY( point_20_10_idx != -1 );

  QCOMPARE( resultTree.at( startVertexIdx ), -1 );
  QCOMPARE( resultCost.at( startVertexIdx ), 0.0 );

  QVERIFY( resultTree.at( point_20_10_idx ) != -1 );
  QCOMPARE( resultCost.at( point_20_10_idx ), 4.0 );
  QCOMPARE( graph->edge( resultTree.at( point_20_10_idx ) ).fromVertex(), startVertexIdx );
  QCOMPARE( graph->edge( resultTree.at( point_20_10_idx ) ).toVertex(), point_20_10_idx );
  QVERIFY( resultTree.at( point_10_10_idx ) != -1 );
  QCOMPARE( resultCost.at( point_10_10_idx ), 6.0 );
  QCOMPARE( graph->edge( resultTree.at( point_10_10_idx ) ).fromVertex(), point_20_10_idx );
  QCOMPARE( graph->edge( resultTree.at( point_10_10_idx ) ).toVertex(), point_10_10_idx );
  QVERIFY( resultTree.at( point_10_20_idx ) != -1 );
  QCOMPARE( resultCost.at( point_10_20_idx ), 9.0 );
  QCOMPARE( graph->edge( resultTree.at( point_10_20_idx ) ).fromVertex(), point_10_10_idx );
  QCOMPARE( graph->edge( resultTree.at( point_10_20_idx ) ).toVertex(), point_10_20_idx );
  QVERIFY( resultTree.at( point_10_0_idx ) != -1 );
  QCOMPARE( resultCost.at( point_10_0_idx ), 7.0 );
  QCOMPARE( graph->edge( resultTree.at( point_10_0_idx ) ).fromVertex(), point_10_10_idx );
  QCOMPARE( graph->edge( resultTree.at( point_10_0_idx ) ).toVertex(), point_10_0_idx );
  QVERIFY( resultTree.at( point_0_0_idx ) != -1 );
  QCOMPARE( resultCost.at( point_0_0_idx ), 8.0 );
  QCOMPARE( graph->edge( resultTree.at( point_0_0_idx ) ).fromVertex(), point_10_0_idx );
  QCOMPARE( graph->edge( resultTree.at( point_0_0_idx ) ).toVertex(), point_0_0_idx );

  // forward direction
  director = std::make_unique<QgsVectorLayerDirector>( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Forward );
  strategy = std::make_unique<TestNetworkStrategy>();
  director->addStrategy( strategy.release() );
  builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );
  director->makeGraph( builder.get(), QVector<QgsPointXY>(), snapped );
  graph = builder->takeGraph();
  startVertexIdx = graph->findVertex( QgsPointXY( 0, 0 ) );
  QVERIFY( startVertexIdx != -1 );
  resultTree.clear();
  resultCost.clear();
  QgsGraphAnalyzer::dijkstra( graph.get(), startVertexIdx, 0, &resultTree, &resultCost );
  point_0_0_idx = graph->findVertex( QgsPointXY( 0, 0 ) );
  QVERIFY( point_0_0_idx != -1 );
  point_10_0_idx = graph->findVertex( QgsPointXY( 10, 0 ) );
  QVERIFY( point_10_0_idx != -1 );
  point_10_10_idx = graph->findVertex( QgsPointXY( 10, 10 ) );
  QVERIFY( point_10_10_idx != -1 );
  point_10_20_idx = graph->findVertex( QgsPointXY( 10, 20 ) );
  QVERIFY( point_10_20_idx != -1 );
  point_20_10_idx = graph->findVertex( QgsPointXY( 20, 10 ) );
  QVERIFY( point_20_10_idx != -1 );
  int point_20_n10_idx = graph->findVertex( QgsPointXY( 20, -10 ) );
  QVERIFY( point_20_n10_idx != -1 );

  QCOMPARE( resultTree.at( startVertexIdx ), -1 );
  QCOMPARE( resultCost.at( startVertexIdx ), 0.0 );
  QVERIFY( resultTree.at( point_10_0_idx ) != -1 );
  QCOMPARE( resultCost.at( point_10_0_idx ), 1.0 );
  QCOMPARE( graph->edge( resultTree.at( point_10_0_idx ) ).fromVertex(), startVertexIdx );
  QCOMPARE( graph->edge( resultTree.at( point_10_0_idx ) ).toVertex(), point_10_0_idx );
  QVERIFY( resultTree.at( point_10_10_idx ) != -1 );
  QCOMPARE( resultCost.at( point_10_10_idx ), 2.0 );
  QCOMPARE( graph->edge( resultTree.at( point_10_10_idx ) ).fromVertex(), point_10_0_idx );
  QCOMPARE( graph->edge( resultTree.at( point_10_10_idx ) ).toVertex(), point_10_10_idx );
  QCOMPARE( resultTree.at( point_10_20_idx ), -1 ); // unreachable
  QVERIFY( resultTree.at( point_20_10_idx ) != -1 );
  QCOMPARE( resultCost.at( point_20_10_idx ), 4.0 );
  QCOMPARE( graph->edge( resultTree.at( point_20_10_idx ) ).fromVertex(), point_10_10_idx );
  QCOMPARE( graph->edge( resultTree.at( point_20_10_idx ) ).toVertex(), point_20_10_idx );
  QCOMPARE( resultTree.at( point_20_n10_idx ), -1 ); // unreachable

  // backward direction
  director = std::make_unique<QgsVectorLayerDirector>( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Backward );
  strategy = std::make_unique<TestNetworkStrategy>();
  director->addStrategy( strategy.release() );
  builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );
  director->makeGraph( builder.get(), QVector<QgsPointXY>(), snapped );
  graph = builder->takeGraph();
  startVertexIdx = graph->findVertex( QgsPointXY( 10, 10 ) );
  QVERIFY( startVertexIdx != -1 );
  resultTree.clear();
  resultCost.clear();
  QgsGraphAnalyzer::dijkstra( graph.get(), startVertexIdx, 0, &resultTree, &resultCost );
  point_0_0_idx = graph->findVertex( QgsPointXY( 0, 0 ) );
  QVERIFY( point_0_0_idx != -1 );
  point_10_0_idx = graph->findVertex( QgsPointXY( 10, 0 ) );
  QVERIFY( point_10_0_idx != -1 );
  point_10_10_idx = graph->findVertex( QgsPointXY( 10, 10 ) );
  QVERIFY( point_10_10_idx != -1 );
  point_10_20_idx = graph->findVertex( QgsPointXY( 10, 20 ) );
  QVERIFY( point_10_20_idx != -1 );
  point_20_10_idx = graph->findVertex( QgsPointXY( 20, 10 ) );
  QVERIFY( point_20_10_idx != -1 );
  point_20_n10_idx = graph->findVertex( QgsPointXY( 20, -10 ) );
  QVERIFY( point_20_n10_idx != -1 );

  QCOMPARE( resultTree.at( startVertexIdx ), -1 );
  QCOMPARE( resultCost.at( startVertexIdx ), 0.0 );
  QCOMPARE( resultTree.at( point_20_10_idx ), -1 );
  QCOMPARE( resultTree.at( point_20_n10_idx ), -1 );
  QVERIFY( resultTree.at( point_10_20_idx ) != -1 );
  QCOMPARE( resultCost.at( point_10_20_idx ), 3.0 );
  QCOMPARE( graph->edge( resultTree.at( point_10_20_idx ) ).fromVertex(), startVertexIdx );
  QCOMPARE( graph->edge( resultTree.at( point_10_20_idx ) ).toVertex(), point_10_20_idx );
  QVERIFY( resultTree.at( point_10_0_idx ) != -1 );
  QCOMPARE( resultCost.at( point_10_0_idx ), 1.0 );
  QCOMPARE( graph->edge( resultTree.at( point_10_0_idx ) ).fromVertex(), startVertexIdx );
  QCOMPARE( graph->edge( resultTree.at( point_10_0_idx ) ).toVertex(), point_10_0_idx );
  QVERIFY( resultTree.at( point_0_0_idx ) != -1 );
  QCOMPARE( resultCost.at( point_0_0_idx ), 2.0 );
  QCOMPARE( graph->edge( resultTree.at( point_0_0_idx ) ).fromVertex(), point_10_0_idx );
  QCOMPARE( graph->edge( resultTree.at( point_0_0_idx ) ).toVertex(), point_0_0_idx );
}

void TestQgsNetworkAnalysis::testRouteFail()
{
  auto network = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:28355&field=cost:int"_s, u"x"_s, u"memory"_s );

  const QStringList lines
    = QStringList()
      << u"LineString (302081.71116495534079149 5753475.15082756895571947, 302140.54234686412382871 5753417.70564490929245949, 302143.24717211339157075 5753412.57312887348234653, 302143.17789465241366997 5753406.77192200440913439, 302140.35127420048229396 5753401.70546196680516005, 302078.46200818457873538 5753338.31098813004791737, 302038.17299743194598705 5753309.50200006738305092)"_s
      << u"LineString (302081.70763194985920563 5753475.1403581602498889, 301978.24500802176771685 5753368.03299263771623373)"_s
      << u"LineString (302181.69117977644782513 5753576.27856593858450651, 302081.71834095334634185 5753475.14562766999006271)"_s;
  QgsFeatureList flist;
  for ( const QString &line : lines )
  {
    QgsFeature ff( 0 );
    const QgsGeometry refGeom = QgsGeometry::fromWkt( line );
    ff.setGeometry( refGeom );
    ff.setAttributes( QgsAttributes() << 1 );
    flist << ff;
  }
  network->dataProvider()->addFeatures( flist );

  // build graph
  auto director = std::make_unique<QgsVectorLayerDirector>( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Both );
  std::unique_ptr<QgsNetworkStrategy> strategy = std::make_unique<TestNetworkStrategy>();
  director->addStrategy( strategy.release() );
  auto builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 1 );

  const QgsPointXY start( 302131.1053754404, 5753392.757948928 );
  const QgsPointXY end( 302148.1636281528, 5753541.408436851 );

  QVector<QgsPointXY> snapped;
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << start << end, snapped );
  std::unique_ptr<QgsGraph> graph( builder->takeGraph() );

  const QgsPointXY snappedStart = snapped.at( 0 );
  QGSCOMPARENEAR( snappedStart.x(), 302131.3, 0.1 );
  QGSCOMPARENEAR( snappedStart.y(), 5753392.5, 0.1 );
  const int startVertexIdx = graph->findVertex( snappedStart );
  QVERIFY( startVertexIdx != -1 );
  const QgsPointXY snappedEnd = snapped.at( 1 );
  QGSCOMPARENEAR( snappedEnd.x(), 302147.68, 0.1 );
  QGSCOMPARENEAR( snappedEnd.y(), 5753541.88, 0.1 );
  const int endVertexIdx = graph->findVertex( snappedEnd );
  QVERIFY( endVertexIdx != -1 );

  // both directions
  QVector<qsizetype> resultTree;
  QVector<double> resultCost;
  QgsGraphAnalyzer::dijkstra( graph.get(), startVertexIdx, 0, &resultTree, &resultCost );

  QCOMPARE( resultTree.at( startVertexIdx ), -1 );
  QCOMPARE( resultCost.at( startVertexIdx ), 0.0 );
  QVERIFY( resultTree.at( endVertexIdx ) != -1 );
  QCOMPARE( resultCost.at( endVertexIdx ), 6.0 );
}

void TestQgsNetworkAnalysis::testRouteFail2()
{
  auto network = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:4326&field=cost:double"_s, u"x"_s, u"memory"_s );

  const QStringList lines
    = QStringList()
      << u"LineString (11.25044997999680874 48.42605439713970128, 11.25044693759680925 48.42603339773970106, 11.25044760759680962 48.42591690773969759, 11.25052289759680946 48.42589190773969676)"_s
      << u"LineString (11.25052289759680946 48.42589190773969676, 11.25050350759680917 48.42586202773969717, 11.25047190759680937 48.42581754773969749, 11.2504146475968092 48.42573849773970096, 11.25038716759680923 48.42569834773969717, 11.2502920175968093 48.42557470773969897, 11.25019984759680902 48.42560406773969817, 11.25020393759680992 48.42571203773970012, 11.2502482875968095 48.42577478773969801, 11.25021922759680848 48.42578442773969982)"_s
      << u"LineString (11.2504146475968092 48.42573849773970096, 11.25048389759681022 48.42572031773969599, 11.25051325759680942 48.42570672773970131)"_s
      << u"LineString (11.25038716759680923 48.42569834773969717, 11.25055288759680927 48.42564748773969541, 11.25052296759680992 48.42560921773969795)"_s;
  QgsFeatureList flist;
  int i = 0;
  for ( const QString &line : lines )
  {
    QgsFeature ff( 0 );
    const QgsGeometry refGeom = QgsGeometry::fromWkt( line );
    ff.setGeometry( refGeom );
    ff.setAttributes( QgsAttributes() << 1 + 0.001 * i );
    i++;
    flist << ff;
  }
  network->dataProvider()->addFeatures( flist );

  // build graph
  auto director = std::make_unique<QgsVectorLayerDirector>( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Both );
  std::unique_ptr<QgsNetworkStrategy> strategy = std::make_unique<TestNetworkStrategy>();
  director->addStrategy( strategy.release() );
  auto builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );

  const QgsPointXY start( 11.250443581846053, 48.42605665308498 );
  const QgsPointXY end( 11.250525546822013, 48.42561343506683 );

  QVector<QgsPointXY> snapped;
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << start << end, snapped );
  std::unique_ptr<QgsGraph> graph( builder->takeGraph() );

  const QgsPointXY snappedStart = snapped.at( 0 );
  QGSCOMPARENEAR( snappedStart.x(), 11.250450, 0.000001 );
  QGSCOMPARENEAR( snappedStart.y(), 48.426054, 0.000001 );
  const int startVertexIdx = graph->findVertex( snappedStart );
  QVERIFY( startVertexIdx != -1 );
  const QgsPointXY snappedEnd = snapped.at( 1 );
  QGSCOMPARENEAR( snappedEnd.x(), 11.250526, 0.000001 );
  QGSCOMPARENEAR( snappedEnd.y(), 48.425613, 0.000001 );
  const int endVertexIdx = graph->findVertex( snappedEnd );
  QVERIFY( endVertexIdx != -1 );

  // both directions
  QVector<qsizetype> resultTree;
  QVector<double> resultCost;
  QgsGraphAnalyzer::dijkstra( graph.get(), startVertexIdx, 0, &resultTree, &resultCost );

  QCOMPARE( resultTree.at( startVertexIdx ), -1 );
  QCOMPARE( resultCost.at( startVertexIdx ), 0.0 );
  QVERIFY( resultTree.at( endVertexIdx ) != -1 );
  QCOMPARE( resultCost.at( endVertexIdx ), 9.01 );
}

void TestQgsNetworkAnalysis::testSpeedStrategy()
{
  constexpr double DISTANCE_IN_FEET { 100 };
  constexpr double FEET_TO_METERS { 0.3048 };
  constexpr double DISTANCE_IN_METERS { DISTANCE_IN_FEET * FEET_TO_METERS };

  QgsNetworkSpeedStrategy fixedSpeedStrategy( -1, 60, FEET_TO_METERS );
  QVERIFY( fixedSpeedStrategy.requiredAttributes().isEmpty() );
  QgsFeature f;
  f.initAttributes( 2 );
  f.setAttributes( QgsAttributes() << 5 << 10 );
  // attributes should be ignored, default speed (60) will be used
  QCOMPARE( fixedSpeedStrategy.cost( DISTANCE_IN_METERS, f ).toDouble(), DISTANCE_IN_FEET / 60 );

  QgsFeature featureWithNullAttributes;
  featureWithNullAttributes.initAttributes( 2 );
  featureWithNullAttributes.setAttributes( QgsAttributes() << QVariant() << QVariant() );

  QgsFeature featureWithNegativeAttributes;
  featureWithNegativeAttributes.initAttributes( 2 );
  featureWithNegativeAttributes.setAttributes( QgsAttributes() << -5 << -10 );

  QgsNetworkSpeedStrategy strategyAttribute0( 0, 60, FEET_TO_METERS );
  const QSet<int> expected0 = QSet( { 0 } );
  QCOMPARE( strategyAttribute0.requiredAttributes(), expected0 );
  QCOMPARE( strategyAttribute0.cost( DISTANCE_IN_METERS, f ).toDouble(), DISTANCE_IN_FEET / 5 );
  // should use default speed for null attributes values
  QCOMPARE( strategyAttribute0.cost( DISTANCE_IN_METERS, featureWithNullAttributes ).toDouble(), DISTANCE_IN_FEET / 60 );
  // should use default speed for negative values
  QCOMPARE( strategyAttribute0.cost( DISTANCE_IN_METERS, featureWithNegativeAttributes ).toDouble(), DISTANCE_IN_FEET / 60 );

  QgsNetworkSpeedStrategy strategyAttribute1( 1, 60, FEET_TO_METERS );
  const QSet<int> expected1 = QSet( { 1 } );
  QCOMPARE( strategyAttribute1.requiredAttributes(), expected1 );
  QCOMPARE( strategyAttribute1.cost( DISTANCE_IN_METERS, f ).toDouble(), DISTANCE_IN_FEET / 10 );
  // should use default speed for null attributes values
  QCOMPARE( strategyAttribute1.cost( DISTANCE_IN_METERS, featureWithNullAttributes ).toDouble(), DISTANCE_IN_FEET / 60 );
  // should use default speed for negative values
  QCOMPARE( strategyAttribute1.cost( DISTANCE_IN_METERS, featureWithNegativeAttributes ).toDouble(), DISTANCE_IN_FEET / 60 );
}

void TestQgsNetworkAnalysis::testCurvedGeometries()
{
  // CompoundCurve containing straight lines
  auto network = std::make_unique<QgsVectorLayer>( u"CompoundCurve?crs=epsg:4326&field=cost:int"_s, u"x"_s, u"memory"_s );

  QgsFeature ff( 0 );
  QgsGeometry refGeom = QgsGeometry::fromWkt( u"COMPOUNDCURVE((0 0, 10 0), (10 0, 10 10))"_s );
  ff.setGeometry( refGeom );
  ff.setAttributes( QgsAttributes() << 1 );
  network->dataProvider()->addFeatures( QgsFeatureList() << ff );

  auto director = std::make_unique<QgsVectorLayerDirector>( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Both );
  auto strategy = std::make_unique<QgsNetworkDistanceStrategy>();
  director->addStrategy( strategy.release() );
  auto builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );

  QVector<QgsPointXY> snapped;
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 10, 10 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 10, 10 ) );
  std::unique_ptr<QgsGraph> graph( builder->takeGraph() );
  QCOMPARE( graph->vertexCount(), 3 );
  QCOMPARE( graph->edgeCount(), 4 );

  QCOMPARE( graph->vertex( 0 ).point(), QgsPointXY( 0, 0 ) );
  QCOMPARE( graph->vertex( 0 ).outgoingEdges(), QList<qsizetype>() << 0 );
  QCOMPARE( graph->edge( 0 ).fromVertex(), 0 );
  QCOMPARE( graph->edge( 0 ).toVertex(), 1 );
  QCOMPARE( graph->vertex( 0 ).incomingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph->edge( 1 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 1 ).toVertex(), 0 );
  QCOMPARE( graph->vertex( 1 ).point(), QgsPointXY( 10, 0 ) );
  QCOMPARE( graph->vertex( 1 ).outgoingEdges(), QList<qsizetype>() << 1 << 2 );
  QCOMPARE( graph->vertex( 1 ).incomingEdges(), QList<qsizetype>() << 0 << 3 );
  QCOMPARE( graph->edge( 3 ).fromVertex(), 2 );
  QCOMPARE( graph->edge( 3 ).toVertex(), 1 );
  QCOMPARE( graph->edge( 2 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 2 ).toVertex(), 2 );
  QCOMPARE( graph->vertex( 2 ).point(), QgsPointXY( 10, 10 ) );
  QCOMPARE( graph->vertex( 2 ).outgoingEdges(), QList<qsizetype>() << 3 );
  QCOMPARE( graph->vertex( 2 ).incomingEdges(), QList<qsizetype>() << 2 );

  builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 10, 0 ) << QgsPointXY( 10, 10 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 10, 0 ) << QgsPointXY( 10, 10 ) );

  builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );
  director->makeGraph( builder.get(), QVector<QgsPointXY>(), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() );

  builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 0.2, 0.1 ) << QgsPointXY( 10.1, 9 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 0.2, 0.0 ) << QgsPointXY( 10.0, 9 ) );
  graph = builder->takeGraph();
  QCOMPARE( graph->vertexCount(), 5 );
  QCOMPARE( graph->edgeCount(), 8 );

  // CompoundCurve containing both straight line and CircularString
  network.reset( new QgsVectorLayer( u"CompoundCurve?crs=epsg:4326&field=cost:int"_s, u"x"_s, u"memory"_s ) );
  refGeom = QgsGeometry::fromWkt( u"CompoundCurve((0 0, 5 0), CircularString(5 0, 7.5 2.5, 10 0))"_s );
  ff.setGeometry( refGeom );
  network->dataProvider()->addFeatures( QgsFeatureList() << ff );

  director.reset( new QgsVectorLayerDirector( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Both ) );
  strategy.reset( new QgsNetworkDistanceStrategy() );
  director->addStrategy( strategy.release() );
  builder.reset( new QgsGraphBuilder( network->sourceCrs(), true, 0 ) );
  snapped.clear();
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 5, 0 ) << QgsPointXY( 10, 0 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 5, 0 ) << QgsPointXY( 10, 0 ) );
  graph = builder->takeGraph();
  // CircularString should be segmentized, creating multiple vertices
  QVERIFY( graph->vertexCount() > 3 );
  QVERIFY( graph->edgeCount() > 4 );
  QCOMPARE( graph->vertex( 0 ).point(), QgsPointXY( 0, 0 ) );
  QCOMPARE( graph->vertex( graph->vertexCount() - 1 ).point(), QgsPointXY( 10, 0 ) );
  // check that junction point (5, 0) exists in the graph
  bool junctionFound = false;
  for ( int i = 0; i < graph->vertexCount(); ++i )
  {
    if ( graph->vertex( i ).point() == QgsPointXY( 5, 0 ) )
    {
      junctionFound = true;
      QVERIFY( graph->vertex( i ).outgoingEdges().size() > 0 );
      QVERIFY( graph->vertex( i ).incomingEdges().size() > 0 );
      break;
    }
  }
  QVERIFY( junctionFound );

  // CircularString
  network.reset( new QgsVectorLayer( u"CircularString?crs=epsg:4326&field=cost:int"_s, u"x"_s, u"memory"_s ) );
  refGeom = QgsGeometry::fromWkt( u"CircularString(0 0, 5 5, 10 0)"_s );
  ff.setGeometry( refGeom );
  network->dataProvider()->addFeatures( QgsFeatureList() << ff );
  director.reset( new QgsVectorLayerDirector( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Both ) );
  strategy.reset( new QgsNetworkDistanceStrategy() );
  director->addStrategy( strategy.release() );
  builder.reset( new QgsGraphBuilder( network->sourceCrs(), true, 0 ) );
  snapped.clear();
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 10, 0 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 10, 0 ) );
  graph = builder->takeGraph();
  // CircularString should be segmentized, creating multiple vertices
  QVERIFY( graph->vertexCount() > 3 );
  QVERIFY( graph->edgeCount() > 4 );
  QCOMPARE( graph->vertex( 0 ).point(), QgsPointXY( 0, 0 ) );
  QCOMPARE( graph->vertex( graph->vertexCount() - 1 ).point(), QgsPointXY( 10, 0 ) );

  // check curve segmentization, the apex should be near (5, 5)
  bool apexFound = false;
  double maxY = 0.0;
  for ( int i = 0; i < graph->vertexCount(); ++i )
  {
    double y = graph->vertex( i ).point().y();
    if ( y > maxY )
    {
      maxY = y;
    }
    if ( std::abs( graph->vertex( i ).point().x() - 5.0 ) < 0.05 && y > 4.95 )
    {
      apexFound = true;
    }
  }
  QVERIFY( apexFound );
  QVERIFY( maxY > 4.95 );

  // total path length through the graph
  double totalLength = 0.0;
  for ( int i = 0; i < graph->edgeCount(); i += 2 ) // only forward edges
  {
    QVector<QVariant> edgeStrategies = graph->edge( i ).strategies();
    if ( !edgeStrategies.isEmpty() )
    {
      totalLength += edgeStrategies[0].toDouble();
    }
  }
  totalLength = builder->distanceArea()->convertLengthMeasurement( totalLength, Qgis::DistanceUnit::Degrees );
  const double expectedLength = M_PI * 5.0;
  const double tolerance = expectedLength * 0.05;
  QVERIFY2(
    std::abs( totalLength - expectedLength ) < tolerance,
    u"Path length %1 differs from expected %2 by more than tolerance %3"_s.arg( totalLength ).arg( expectedLength ).arg( tolerance ).toLatin1().constData()
  );

  // MultiCurve
  network.reset( new QgsVectorLayer( u"MultiCurve?crs=epsg:4326&field=cost:int"_s, u"x"_s, u"memory"_s ) );
  refGeom = QgsGeometry::fromWkt( u"MultiCurve(CircularString(0 0, 2.5 2.5, 5 0), CircularString(5 0, 7.5 -2.5, 10 0))"_s );
  ff.setGeometry( refGeom );
  network->dataProvider()->addFeatures( QgsFeatureList() << ff );
  director.reset( new QgsVectorLayerDirector( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Both ) );
  strategy.reset( new QgsNetworkDistanceStrategy() );
  director->addStrategy( strategy.release() );
  builder.reset( new QgsGraphBuilder( network->sourceCrs(), true, 0 ) );
  snapped.clear();
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 5, 0 ) << QgsPointXY( 10, 0 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 5, 0 ) << QgsPointXY( 10, 0 ) );
  graph = builder->takeGraph();
  // CircularStrings should be segmentized, creating multiple vertices
  QVERIFY( graph->vertexCount() > 6 );
  QVERIFY( graph->edgeCount() > 4 );
  QCOMPARE( graph->vertex( 0 ).point(), QgsPointXY( 0, 0 ) );
  QCOMPARE( graph->vertex( graph->vertexCount() - 1 ).point(), QgsPointXY( 10, 0 ) );
  // check that junction point (5, 0) exists in the graph
  junctionFound = false;
  for ( int i = 0; i < graph->vertexCount(); ++i )
  {
    if ( graph->vertex( i ).point() == QgsPointXY( 5, 0 ) )
    {
      junctionFound = true;
      QVERIFY( graph->vertex( i ).outgoingEdges().size() > 0 );
      QVERIFY( graph->vertex( i ).incomingEdges().size() > 0 );
      break;
    }
  }
  QVERIFY( junctionFound );
}

void TestQgsNetworkAnalysis::testCurvedGeometriesRetain()
{
  // CompoundCurve containing straight lines
  auto network = std::make_unique<QgsVectorLayer>( u"CompoundCurve?crs=epsg:4326&field=cost:int"_s, u"x"_s, u"memory"_s );

  QgsFeature ff( 0 );
  QgsGeometry refGeom = QgsGeometry::fromWkt( u"COMPOUNDCURVE((0 0, 10 0), (10 0, 10 10))"_s );
  ff.setGeometry( refGeom );
  ff.setAttributes( QgsAttributes() << 1 );
  network->dataProvider()->addFeatures( QgsFeatureList() << ff );

  auto director = std::make_unique<QgsVectorLayerDirector>( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Both, Qgis::GraphDirectorFlags() );
  auto strategy = std::make_unique<QgsNetworkDistanceStrategy>();
  director->addStrategy( strategy.release() );
  auto builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );

  QVector<QgsPointXY> snapped;
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 10, 10 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 10, 10 ) );
  std::unique_ptr<QgsGraph> graph( builder->takeGraph() );
  QCOMPARE( graph->vertexCount(), 2 );
  QCOMPARE( graph->edgeCount(), 2 );
  QCOMPARE( graph->vertex( 0 ).point(), QgsPointXY( 0, 0 ) );
  QCOMPARE( graph->vertex( 0 ).outgoingEdges(), QList<qsizetype>() << 0 );
  QCOMPARE( graph->edge( 0 ).fromVertex(), 0 );
  QCOMPARE( graph->edge( 0 ).toVertex(), 1 );
  QCOMPARE( graph->edge( 0 ).geometry().asWkt(), u"CompoundCurve ((0 0, 10 0),(10 0, 10 10))"_s );
  QCOMPARE( graph->vertex( 0 ).incomingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph->edge( 1 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 1 ).toVertex(), 0 );
  QCOMPARE( graph->edge( 1 ).geometry().asWkt(), u"CompoundCurve ((10 10, 10 0),(10 0, 0 0))"_s );
  QCOMPARE( graph->vertex( 1 ).point(), QgsPointXY( 10, 10 ) );
  QCOMPARE( graph->vertex( 1 ).outgoingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph->vertex( 1 ).incomingEdges(), QList<qsizetype>() << 0 );

  builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 10, 0 ) << QgsPointXY( 10, 10 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 10, 0 ) << QgsPointXY( 10, 10 ) );

  builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );
  director->makeGraph( builder.get(), QVector<QgsPointXY>(), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() );

  builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 0.2, 0.1 ) << QgsPointXY( 10.1, 9 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 0.2, 0.0 ) << QgsPointXY( 10.0, 9 ) );
  graph = builder->takeGraph();
  QCOMPARE( graph->vertexCount(), 4 );
  QCOMPARE( graph->edgeCount(), 6 );

  // CompoundCurve containing both straight line and CircularString
  network.reset( new QgsVectorLayer( u"CompoundCurve?crs=epsg:4326&field=cost:int"_s, u"x"_s, u"memory"_s ) );
  refGeom = QgsGeometry::fromWkt( u"CompoundCurve((0 0, 5 0), CircularString(5 0, 7.5 2.5, 10 0))"_s );
  ff.setGeometry( refGeom );
  network->dataProvider()->addFeatures( QgsFeatureList() << ff );

  director.reset( new QgsVectorLayerDirector( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Both, Qgis::GraphDirectorFlags() ) );
  strategy.reset( new QgsNetworkDistanceStrategy() );
  director->addStrategy( strategy.release() );
  builder.reset( new QgsGraphBuilder( network->sourceCrs(), true, 0 ) );
  snapped.clear();
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 5, 0 ) << QgsPointXY( 10, 0 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 5, 0 ) << QgsPointXY( 10, 0 ) );
  graph = builder->takeGraph();
  QCOMPARE( graph->vertexCount(), 3 );
  QCOMPARE( graph->edgeCount(), 4 );
  QCOMPARE( graph->vertex( 0 ).point(), QgsPointXY( 0, 0 ) );
  QCOMPARE( graph->vertex( 0 ).outgoingEdges(), QList<qsizetype>() << 0 );
  QCOMPARE( graph->edge( 0 ).fromVertex(), 0 );
  QCOMPARE( graph->edge( 0 ).toVertex(), 2 );
#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
  QCOMPARE( graph->edge( 0 ).geometry().asWkt( 1 ), u"CompoundCurve ((0 0, 5 0),CircularString (5 0, 5 0, 5 0))"_s );
#else
  QCOMPARE( graph->edge( 0 ).geometry().asWkt( 1 ), u"LineString (0 0, 5 0)"_s );
#endif
  QCOMPARE( graph->vertex( 0 ).incomingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph->edge( 1 ).fromVertex(), 2 );
  QCOMPARE( graph->edge( 1 ).toVertex(), 0 );
#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
  QCOMPARE( graph->edge( 1 ).geometry().asWkt( 1 ), u"CompoundCurve (CircularString (5 0, 5 0, 5 0),(5 0, 0 0))"_s );
#else
  QCOMPARE( graph->edge( 1 ).geometry().asWkt( 1 ), u"LineString (5 0, 0 0)"_s );
#endif
  QCOMPARE( graph->vertex( 1 ).point(), QgsPointXY( 10, 0 ) );
  QCOMPARE( graph->vertex( 1 ).outgoingEdges(), QList<qsizetype>() << 3 );
  QCOMPARE( graph->vertex( 1 ).incomingEdges(), QList<qsizetype>() << 2 );
  QCOMPARE( graph->vertex( 2 ).point(), QgsPointXY( 5, 0 ) );
  QCOMPARE( graph->vertex( 2 ).outgoingEdges(), QList<qsizetype>() << 1 << 2 );
  QCOMPARE( graph->vertex( 2 ).incomingEdges(), QList<qsizetype>() << 0 << 3 );
  QCOMPARE( graph->edge( 2 ).fromVertex(), 2 );
  QCOMPARE( graph->edge( 2 ).toVertex(), 1 );
#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
  QCOMPARE( graph->edge( 2 ).geometry().asWkt( 1 ), u"CompoundCurve ((5 0, 5 0),CircularString (5 0, 7.5 2.5, 10 0))"_s );
#else
  QCOMPARE( graph->edge( 2 ).geometry().asWkt( 1 ).left( 27 ), u"LineString (5 0, 5 0, 5 0.1"_s );
#endif
  QCOMPARE( graph->edge( 3 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 3 ).toVertex(), 2 );
#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
  QCOMPARE( graph->edge( 3 ).geometry().asWkt( 1 ), u"CompoundCurve (CircularString (10 0, 7.5 2.5, 5 0),(5 0, 5 0))"_s );
#else
  QCOMPARE( graph->edge( 3 ).geometry().asWkt( 1 ).left( 38 ), u"LineString (10 0, 10 0, 10 0.1, 10 0.1"_s );
#endif
  // CircularString
  network.reset( new QgsVectorLayer( u"CircularString?crs=epsg:4326&field=cost:int"_s, u"x"_s, u"memory"_s ) );
  refGeom = QgsGeometry::fromWkt( u"CircularString(0 0, 5 5, 10 0)"_s );
  ff.setGeometry( refGeom );
  network->dataProvider()->addFeatures( QgsFeatureList() << ff );
  director.reset( new QgsVectorLayerDirector( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Both, Qgis::GraphDirectorFlags() ) );
  strategy.reset( new QgsNetworkDistanceStrategy() );
  director->addStrategy( strategy.release() );
  builder.reset( new QgsGraphBuilder( network->sourceCrs(), true, 0 ) );
  snapped.clear();
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 10, 0 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 10, 0 ) );
  graph = builder->takeGraph();
  QCOMPARE( graph->vertexCount(), 2 );
  QCOMPARE( graph->edgeCount(), 2 );
  QCOMPARE( graph->vertex( 0 ).point(), QgsPointXY( 0, 0 ) );
  QCOMPARE( graph->vertex( 0 ).outgoingEdges(), QList<qsizetype>() << 0 );
  QCOMPARE( graph->edge( 0 ).fromVertex(), 0 );
  QCOMPARE( graph->edge( 0 ).toVertex(), 1 );
#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
  QCOMPARE( graph->edge( 0 ).geometry().asWkt( 1 ), u"CircularString (0 0, 5 5, 10 0)"_s );
#else
  QCOMPARE( graph->edge( 0 ).geometry().asWkt( 1 ).left( 36 ), u"LineString (0 0, 0 0.1, 0 0.2, 0 0.3"_s );
#endif
  QCOMPARE( graph->vertex( 0 ).incomingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph->edge( 1 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 1 ).toVertex(), 0 );
#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
  QCOMPARE( graph->edge( 1 ).geometry().asWkt( 1 ), u"CircularString (10 0, 5 5, 0 0)"_s );
#else
  QCOMPARE( graph->edge( 1 ).geometry().asWkt( 1 ).left( 40 ), u"LineString (10 0, 10 0.1, 10 0.2, 10 0.3"_s );
#endif
  QCOMPARE( graph->vertex( 1 ).point(), QgsPointXY( 10, 0 ) );
  QCOMPARE( graph->vertex( 1 ).outgoingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph->vertex( 1 ).incomingEdges(), QList<qsizetype>() << 0 );

  // MultiCurve
  network.reset( new QgsVectorLayer( u"MultiCurve?crs=epsg:4326&field=cost:int"_s, u"x"_s, u"memory"_s ) );
  refGeom = QgsGeometry::fromWkt( u"MultiCurve(CircularString(0 0, 2.5 2.5, 5 0), CircularString(5 0, 7.5 -2.5, 10 0))"_s );
  ff.setGeometry( refGeom );
  network->dataProvider()->addFeatures( QgsFeatureList() << ff );
  director.reset( new QgsVectorLayerDirector( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Both, Qgis::GraphDirectorFlags() ) );
  strategy.reset( new QgsNetworkDistanceStrategy() );
  director->addStrategy( strategy.release() );
  builder.reset( new QgsGraphBuilder( network->sourceCrs(), true, 0 ) );
  snapped.clear();
  director->makeGraph( builder.get(), QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 5, 0 ) << QgsPointXY( 10, 0 ), snapped );
  QCOMPARE( snapped, QVector<QgsPointXY>() << QgsPointXY( 0, 0 ) << QgsPointXY( 5, 0 ) << QgsPointXY( 10, 0 ) );
  graph = builder->takeGraph();
  QCOMPARE( graph->vertexCount(), 3 );
  QCOMPARE( graph->edgeCount(), 4 );
  QCOMPARE( graph->vertex( 0 ).point(), QgsPointXY( 0, 0 ) );
  QCOMPARE( graph->vertex( 0 ).outgoingEdges(), QList<qsizetype>() << 0 );
  QCOMPARE( graph->edge( 0 ).fromVertex(), 0 );
  QCOMPARE( graph->edge( 0 ).toVertex(), 1 );
#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
  QCOMPARE( graph->edge( 0 ).geometry().asWkt( 1 ), u"CircularString (0 0, 2.5 2.5, 5 0)"_s );
#else
  QCOMPARE( graph->edge( 0 ).geometry().asWkt( 1 ).left( 41 ), u"LineString (0 0, 0 0, 0 0.1, 0 0.1, 0 0.2"_s );
#endif
  QCOMPARE( graph->vertex( 0 ).incomingEdges(), QList<qsizetype>() << 1 );
  QCOMPARE( graph->edge( 1 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 1 ).toVertex(), 0 );
#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
  QCOMPARE( graph->edge( 1 ).geometry().asWkt( 1 ), u"CircularString (5 0, 2.5 2.5, 0 0)"_s );
#else
  QCOMPARE( graph->edge( 1 ).geometry().asWkt( 1 ).left( 41 ), u"LineString (5 0, 5 0, 5 0.1, 5 0.1, 5 0.2"_s );
#endif
  QCOMPARE( graph->vertex( 1 ).point(), QgsPointXY( 5, 0 ) );
  QCOMPARE( graph->vertex( 1 ).outgoingEdges(), QList<qsizetype>() << 1 << 2 );
  QCOMPARE( graph->vertex( 1 ).incomingEdges(), QList<qsizetype>() << 0 << 3 );
  QCOMPARE( graph->vertex( 2 ).point(), QgsPointXY( 10, 0 ) );
  QCOMPARE( graph->vertex( 2 ).outgoingEdges(), QList<qsizetype>() << 3 );
  QCOMPARE( graph->vertex( 2 ).incomingEdges(), QList<qsizetype>() << 2 );
  QCOMPARE( graph->edge( 2 ).fromVertex(), 1 );
  QCOMPARE( graph->edge( 2 ).toVertex(), 2 );
#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
  QCOMPARE( graph->edge( 2 ).geometry().asWkt( 1 ), u"CircularString (5 0, 7.5 -2.5, 10 0)"_s );
#else
  QCOMPARE( graph->edge( 2 ).geometry().asWkt( 1 ).left( 44 ), u"LineString (5 0, 5 0, 5 -0.1, 5 -0.1, 5 -0.2"_s );
#endif
  QCOMPARE( graph->edge( 3 ).fromVertex(), 2 );
  QCOMPARE( graph->edge( 3 ).toVertex(), 1 );
#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
  QCOMPARE( graph->edge( 3 ).geometry().asWkt( 1 ), u"CircularString (10 0, 7.5 -2.5, 5 0)"_s );
#else
  QCOMPARE( graph->edge( 3 ).geometry().asWkt( 1 ).left( 49 ), u"LineString (10 0, 10 0, 10 -0.1, 10 -0.1, 10 -0.2"_s );
#endif
}

void TestQgsNetworkAnalysis::testDjikstraShortcutEndPointVertices()
{
  std::unique_ptr<QgsVectorLayer> network = buildNetwork();

  QgsFeature ff( 0 );
  QgsFeatureList flist;

  ff.setGeometry( QgsGeometry::fromWkt( u"LineString(10 10, 20 10)"_s ) );
  ff.setAttributes( QgsAttributes() << 2 );
  flist << ff;
  ff.setGeometry( QgsGeometry::fromWkt( u"LineString(10 20, 10 10)"_s ) );
  ff.setAttributes( QgsAttributes() << 3 );
  flist << ff;
  ff.setGeometry( QgsGeometry::fromWkt( u"LineString(20 -10, 20 10)"_s ) );
  ff.setAttributes( QgsAttributes() << 4 );
  flist << ff;
  network->dataProvider()->addFeatures( flist );

  auto director = std::make_unique<QgsVectorLayerDirector>( network.get(), -1, QString(), QString(), QString(), Qgis::NetworkEdgeDirection::Both );
  std::unique_ptr<QgsNetworkStrategy> strategy = std::make_unique<TestNetworkStrategy>();
  director->addStrategy( strategy.release() );
  auto builder = std::make_unique<QgsGraphBuilder>( network->sourceCrs(), true, 0 );

  QVector<QgsPointXY> snapped;
  director->makeGraph( builder.get(), QVector<QgsPointXY>(), snapped );
  std::unique_ptr<QgsGraph> graph( builder->takeGraph() );

  /*
    network looks like this: (edge costs are in square brackets)

                E (10,20)
                |
               [3]
                |
        (10,10) B ---[2]-- A (20,10)
                |          |
               [1]         |
                |         [4]
        D--[1]--C          |
      (0,0)   (10,0)       |
                           |
                           o (20,-10) we start here
  */

  const qsizetype startVertexIdx = graph->findVertex( QgsPointXY( 20, -10 ) );
  const qsizetype pointAidx = graph->findVertex( QgsPointXY( 20, 10 ) );
  const qsizetype pointBidx = graph->findVertex( QgsPointXY( 10, 10 ) );
  const qsizetype pointCidx = graph->findVertex( QgsPointXY( 10, 0 ) );
  const qsizetype pointDidx = graph->findVertex( QgsPointXY( 0, 0 ) );
  const qsizetype pointEidx = graph->findVertex( QgsPointXY( 10, 20 ) );

  QVERIFY( startVertexIdx != -1 );
  QVERIFY( pointAidx != -1 );
  QVERIFY( pointBidx != -1 );
  QVERIFY( pointCidx != -1 );
  QVERIFY( pointDidx != -1 );
  QVERIFY( pointEidx != -1 );

  // test one end point vertex that is close to the start
  QVector<qsizetype> resultTree;
  QVector<double> resultCost;
  QgsGraphAnalyzer::dijkstra( graph.get(), startVertexIdx, 0, &resultTree, &resultCost, { pointAidx } );

  QCOMPARE( resultTree.at( startVertexIdx ), -1 );
  QCOMPARE( resultCost.at( startVertexIdx ), 0.0 );
  QVERIFY( resultTree.at( pointAidx ) != -1 );
  QCOMPARE( resultCost.at( pointAidx ), 4.0 );
  // all these vertices should NOT have been traveled to
  QCOMPARE( resultTree.at( pointBidx ), -1 );
  QCOMPARE( resultCost.at( pointBidx ), std::numeric_limits<double>::infinity() );
  QCOMPARE( resultTree.at( pointCidx ), -1 );
  QCOMPARE( resultCost.at( pointCidx ), std::numeric_limits<double>::infinity() );
  QCOMPARE( resultTree.at( pointDidx ), -1 );
  QCOMPARE( resultCost.at( pointDidx ), std::numeric_limits<double>::infinity() );
  QCOMPARE( resultTree.at( pointEidx ), -1 );
  QCOMPARE( resultCost.at( pointEidx ), std::numeric_limits<double>::infinity() );

  // with two end points
  resultTree.clear();
  resultCost.clear();
  QgsGraphAnalyzer::dijkstra( graph.get(), startVertexIdx, 0, &resultTree, &resultCost, { pointAidx, pointCidx } );
  QVERIFY( resultTree.at( pointAidx ) != -1 );
  QCOMPARE( resultCost.at( pointAidx ), 4.0 );
  QVERIFY( resultTree.at( pointBidx ) != -1 );
  QCOMPARE( resultCost.at( pointBidx ), 6.0 );
  QVERIFY( resultTree.at( pointCidx ) != -1 );
  QCOMPARE( resultCost.at( pointCidx ), 7.0 );
  // vertex D should NOT have been traveled to
  QCOMPARE( resultTree.at( pointDidx ), -1 );
  QCOMPARE( resultCost.at( pointDidx ), std::numeric_limits<double>::infinity() );
  // (point E might be hit, even though we didn't need it, as it depends what order the edges were stored coming from vertex B)

  // try end vertex same as start
  resultTree.clear();
  resultCost.clear();
  QgsGraphAnalyzer::dijkstra( graph.get(), startVertexIdx, 0, &resultTree, &resultCost, { startVertexIdx } );

  QCOMPARE( resultTree.at( startVertexIdx ), -1 );
  QCOMPARE( resultCost.at( startVertexIdx ), 0.0 );
  // should not have hit any other vertices
  QCOMPARE( resultTree.at( pointAidx ), -1 );
  QCOMPARE( resultCost.at( pointAidx ), std::numeric_limits<double>::infinity() );
  QCOMPARE( resultTree.at( pointBidx ), -1 );
  QCOMPARE( resultCost.at( pointBidx ), std::numeric_limits<double>::infinity() );
  QCOMPARE( resultTree.at( pointCidx ), -1 );
  QCOMPARE( resultCost.at( pointCidx ), std::numeric_limits<double>::infinity() );
  QCOMPARE( resultTree.at( pointDidx ), -1 );
  QCOMPARE( resultCost.at( pointDidx ), std::numeric_limits<double>::infinity() );
  QCOMPARE( resultTree.at( pointEidx ), -1 );
  QCOMPARE( resultCost.at( pointEidx ), std::numeric_limits<double>::infinity() );

  // try invalid target IDs, should be no work done and more importantly no crash
  resultTree.clear();
  resultCost.clear();
  QgsGraphAnalyzer::dijkstra( graph.get(), startVertexIdx, 0, &resultTree, &resultCost, { -1, 9999 } );
  QVERIFY( resultTree.empty() );
  QVERIFY( resultCost.empty() );
  return;

  // some invalid IDs, some valid
  QgsGraphAnalyzer::dijkstra( graph.get(), startVertexIdx, 0, &resultTree, &resultCost, { pointAidx, 9999 } );
  QCOMPARE( resultTree.at( startVertexIdx ), -1 );
  QCOMPARE( resultCost.at( startVertexIdx ), 0.0 );
  QVERIFY( resultTree.at( pointAidx ) != -1 );
  // A should be hit, none others
  QCOMPARE( resultCost.at( pointAidx ), 4.0 );
  QCOMPARE( resultTree.at( pointBidx ), -1 );
  QCOMPARE( resultCost.at( pointBidx ), std::numeric_limits<double>::infinity() );
  QCOMPARE( resultTree.at( pointCidx ), -1 );
  QCOMPARE( resultCost.at( pointCidx ), std::numeric_limits<double>::infinity() );
  QCOMPARE( resultTree.at( pointDidx ), -1 );
  QCOMPARE( resultCost.at( pointDidx ), std::numeric_limits<double>::infinity() );
  QCOMPARE( resultTree.at( pointEidx ), -1 );
  QCOMPARE( resultCost.at( pointEidx ), std::numeric_limits<double>::infinity() );

  // check with an end vertex that can't be reached (isn't connected to the start)
  const qsizetype disconnectedIdx = graph->addVertex( QgsPointXY( 100, 100 ) );
  resultTree.clear();
  resultCost.clear();
  QgsGraphAnalyzer::dijkstra( graph.get(), startVertexIdx, 0, &resultTree, &resultCost, { disconnectedIdx } );
  QCOMPARE( resultTree.at( disconnectedIdx ), -1 );
  QCOMPARE( resultCost.at( disconnectedIdx ), std::numeric_limits<double>::infinity() );
  // all the other vertices should have been hit while we tried to get to the disconnected one
  QVERIFY( resultTree.at( pointAidx ) != -1 );
  QCOMPARE( resultCost.at( pointAidx ), 4.0 );
  QVERIFY( resultTree.at( pointBidx ) != -1 );
  QCOMPARE( resultCost.at( pointBidx ), 6.0 );
  QVERIFY( resultTree.at( pointCidx ) != -1 );
  QCOMPARE( resultCost.at( pointCidx ), 7.0 );
  QVERIFY( resultTree.at( pointDidx ) != -1 );
  QCOMPARE( resultCost.at( pointDidx ), 8.0 );
  QVERIFY( resultTree.at( pointEidx ) != -1 );
  QCOMPARE( resultCost.at( pointEidx ), 9.0 );
}

void TestQgsNetworkAnalysis::testVertexColoring()
{
  QgsGraph graph;
  qsizetype v1 = graph.addVertex( QgsPointXY() );
  qsizetype v2 = graph.addVertex( QgsPointXY() );
  qsizetype v3 = graph.addVertex( QgsPointXY() );
  qsizetype v4 = graph.addVertex( QgsPointXY() );

  graph.addEdge( v1, v2, {} );
  graph.addEdge( v1, v3, {} );
  graph.addEdge( v1, v4, {} );
  graph.addEdge( v2, v3, {} );
  graph.addEdge( v3, v4, {} );

  int colorCount = 0;
  QVector<int> colors = QgsGraphAnalyzer::assignVertexColors( &graph, QgsGraphAnalyzer::BalanceMode::Count, 1, 0, &colorCount );
  QCOMPARE( colorCount, 3 );
  QCOMPARE( colors[v1], 0 );
  QCOMPARE( colors[v2], 2 );
  QCOMPARE( colors[v3], 1 );
  QCOMPARE( colors[v4], 2 );

  graph.addEdge( v2, v4, {} );
  colors = QgsGraphAnalyzer::assignVertexColors( &graph, QgsGraphAnalyzer::BalanceMode::Count, 1, 0, &colorCount );
  QCOMPARE( colorCount, 4 );
  QCOMPARE( colors[v1], 0 );
  QCOMPARE( colors[v2], 1 );
  QCOMPARE( colors[v3], 2 );
  QCOMPARE( colors[v4], 3 );
}

QGSTEST_MAIN( TestQgsNetworkAnalysis )
#include "testqgsnetworkanalysis.moc"
