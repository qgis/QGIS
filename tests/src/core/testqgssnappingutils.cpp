/***************************************************************************
     testqgssnappingutils.cpp
     --------------------------------------
    Date                 : November 2014
    Copyright            : (C) 2014 by Martin Dobias
    Email                : wonder dot sk at gmail dot com
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qgsannotationlayer.h"
#include "qgsannotationlineitem.h"
#include "qgsapplication.h"
#include "qgscategorizedsymbolrenderer.h"
#include "qgsgeometry.h"
#include "qgslayertree.h"
#include "qgslayertreemodel.h"
#include "qgslinestring.h"
#include "qgsproject.h"
#include "qgsrasterlayer.h"
#include "qgssnappingconfig.h"
#include "qgssnappingutils.h"
#include "qgssymbol.h"
#include "qgstest.h"
#include "qgsvectordataprovider.h"
#include "qgsvectorlayer.h"

#include <QObject>
#include <QString>

using namespace Qt::StringLiterals;

struct FilterExcludePoint : public QgsPointLocator::MatchFilter
{
    explicit FilterExcludePoint( const QgsPointXY &p )
      : mPoint( p )
    {}

    bool acceptMatch( const QgsPointLocator::Match &match ) override { return match.point() != mPoint; }

    QgsPointXY mPoint;
};


class TestQgsSnappingUtils : public QObject
{
    Q_OBJECT
  public:
    TestQgsSnappingUtils() = default;

  private:
    QgsVectorLayer *mVL = nullptr;
    QgsFeature f1, f2;
  private slots:

    void initTestCase()
    {
      QgsApplication::init();
      QgsApplication::initQgis();
      // Will make sure the settings dir with the style file for color ramp is created
      QgsApplication::createDatabase();
      QgsApplication::showSettings();

      // vector layer with a triangle:
      // (0,1) +---+ (1,1)
      //        \  |
      //         \ |
      //          \|
      //           + (1,0)
      mVL = new QgsVectorLayer( u"Polygon?field=fld:int"_s, u"x"_s, u"memory"_s );
      const int idx = mVL->fields().indexFromName( u"fld"_s );
      QVERIFY( idx != -1 );
      f1.initAttributes( 1 );
      f2.initAttributes( 1 );

      QgsPolygonXY polygon;
      QgsPolylineXY polyline;
      polyline << QgsPointXY( 0, 1 ) << QgsPointXY( 1, 0 ) << QgsPointXY( 1, 1 ) << QgsPointXY( 0, 1 );
      polygon << polyline;
      const QgsGeometry polygonGeom = QgsGeometry::fromPolygonXY( polygon );
      f1.setGeometry( polygonGeom );
      f1.setAttribute( idx, QVariant( 2 ) );
      QgsFeatureList flist;
      flist << f1;

      mVL->dataProvider()->addFeatures( flist );

      QgsProject::instance()->addMapLayer( mVL );
    }

    void cleanupTestCase() { QgsApplication::exitQgis(); }

    void testSnapModeCurrent()
    {
      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 1, 1 ) );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      u.setMapSettings( mapSettings );
      u.setCurrentLayer( mVL );

      // first try with no snapping enabled
      QgsSnappingConfig snappingConfig = u.config();
      snappingConfig.setEnabled( false );
      snappingConfig.setTolerance( 10 );
      snappingConfig.setUnits( Qgis::MapToolUnit::Pixels );
      snappingConfig.setMode( Qgis::SnappingMode::ActiveLayer );
      u.setConfig( snappingConfig );

      const QgsPointLocator::Match m0 = u.snapToMap( QPoint( 100, 100 ) );
      QVERIFY( !m0.isValid() );
      QVERIFY( !m0.hasVertex() );

      // now enable snapping
      snappingConfig.setEnabled( true );
      snappingConfig.setTypeFlag( Qgis::SnappingType::Vertex );
      u.setConfig( snappingConfig );

      const QgsPointLocator::Match m = u.snapToMap( QPoint( 100, 100 ) );
      QVERIFY( m.isValid() );
      QVERIFY( m.hasVertex() );
      QCOMPARE( m.point(), QgsPointXY( 1, 0 ) );

      const QgsPointLocator::Match m2 = u.snapToMap( QPoint( 0, 100 ) );
      QVERIFY( !m2.isValid() );
      QVERIFY( !m2.hasVertex() );

      // do not consider edges in the following test - on 32-bit platforms
      // result was an edge match very close to (1,0) instead of being exactly (1,0)

      snappingConfig.setTypeFlag( Qgis::SnappingType::Vertex );
      u.setConfig( snappingConfig );

      // test with filtering
      FilterExcludePoint myFilter( QgsPointXY( 1, 0 ) );
      const QgsPointLocator::Match m3 = u.snapToMap( QPoint( 100, 100 ), &myFilter );
      QVERIFY( !m3.isValid() );
    }

    void testSnapInvisible()
    {
      QgsCategorizedSymbolRenderer *renderer = new QgsCategorizedSymbolRenderer();
      renderer->setClassAttribute( u"fld"_s );
      renderer->setSourceSymbol( QgsSymbol::defaultSymbol( Qgis::GeometryType::Polygon ).release() );
      renderer->addCategory( QgsRendererCategory( "2", QgsSymbol::defaultSymbol( Qgis::GeometryType::Polygon ).release(), u"2"_s ) );
      mVL->setRenderer( renderer );

      //create legend with symbology nodes for categorized renderer
      QgsLayerTree *root = new QgsLayerTree();
      QgsLayerTreeLayer *n = new QgsLayerTreeLayer( mVL );
      root->addChildNode( n );
      QgsLayerTreeModel *m = new QgsLayerTreeModel( root, nullptr );
      m->refreshLayerLegend( n );

      //test that all nodes are initially checked
      const QList<QgsLayerTreeModelLegendNode *> nodes = m->layerLegendNodes( n );
      QCOMPARE( nodes.length(), 1 );
      for ( QgsLayerTreeModelLegendNode *ln : nodes )
      {
        QVERIFY( ln->data( Qt::CheckStateRole ) == Qt::Checked );
      }


      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 1, 1 ) );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      u.setMapSettings( mapSettings );
      u.setEnableSnappingForInvisibleFeature( false );
      u.setCurrentLayer( mVL );

      // first try with no snapping enabled
      QgsSnappingConfig snappingConfig = u.config();
      snappingConfig.setEnabled( false );
      snappingConfig.setTolerance( 10 );
      snappingConfig.setUnits( Qgis::MapToolUnit::Pixels );
      snappingConfig.setMode( Qgis::SnappingMode::ActiveLayer );
      u.setConfig( snappingConfig );

      const QgsPointLocator::Match m0 = u.snapToMap( QPoint( 2, 2 ) );
      QVERIFY( !m0.isValid() );
      QVERIFY( !m0.hasVertex() );

      // now enable snapping
      snappingConfig.setEnabled( true );
      snappingConfig.setTypeFlag( Qgis::SnappingType::Vertex );
      u.setConfig( snappingConfig );

      QgsPointLocator::Match m5 = u.snapToMap( QPoint( 2, 2 ) );
      QVERIFY( m5.isValid() );
      QVERIFY( m5.hasVertex() );
      QCOMPARE( m5.point(), QgsPointXY( 0, 1 ) );

      //uncheck all and test that all nodes are unchecked
      static_cast<QgsSymbolLegendNode *>( nodes.at( 0 ) )->uncheckAllItems();
      for ( QgsLayerTreeModelLegendNode *ln : nodes )
      {
        QVERIFY( ln->data( Qt::CheckStateRole ) == Qt::Unchecked );
      }
      mVL->dataChanged(); /* refresh index */

      m5 = u.snapToMap( QPoint( 2, 2 ) );
      QVERIFY( !m5.isValid() );
      QVERIFY( !m5.hasVertex() );
    }

    void testSnapModeAll()
    {
      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 1, 1 ) );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      QgsSnappingConfig snappingConfig = u.config();
      u.setMapSettings( mapSettings );
      snappingConfig.setEnabled( true );
      snappingConfig.setTypeFlag( Qgis::SnappingType::Vertex );
      snappingConfig.setMode( Qgis::SnappingMode::AllLayers );
      u.setConfig( snappingConfig );

      // right now there are no layers in map settings - snapping will fail

      const QgsPointLocator::Match m = u.snapToMap( QPoint( 100, 100 ) );
      QVERIFY( !m.isValid() );

      // now check with our layer
      mapSettings.setLayers( QList<QgsMapLayer *>() << mVL );
      u.setMapSettings( mapSettings );

      const QgsPointLocator::Match m2 = u.snapToMap( QPoint( 100, 100 ) );
      QVERIFY( m2.isValid() );
      QCOMPARE( m2.point(), QgsPointXY( 1, 0 ) );
    }

    void testSnapModeAdvanced()
    {
      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 1, 1 ) );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      QgsSnappingConfig snappingConfig = u.config();
      u.setMapSettings( mapSettings );
      snappingConfig.setEnabled( true );
      snappingConfig.setMode( Qgis::SnappingMode::AdvancedConfiguration );
      snappingConfig.setIndividualLayerSettings( mVL, QgsSnappingConfig::IndividualLayerSettings( true, Qgis::SnappingType::Vertex, 10, Qgis::MapToolUnit::Pixels, -1.0, -1.0 ) );
      u.setConfig( snappingConfig );

      const QgsPointLocator::Match m = u.snapToMap( QPoint( 100, 100 ) );
      QVERIFY( m.isValid() );
      QVERIFY( m.hasVertex() );
      QCOMPARE( m.point(), QgsPointXY( 1, 0 ) );

      // test with filtering
      FilterExcludePoint myFilter( QgsPointXY( 1, 0 ) );
      const QgsPointLocator::Match m2 = u.snapToMap( QPoint( 100, 100 ), &myFilter );
      QVERIFY( !m2.isValid() );
    }

    void testSnapOnIntersection()
    {
      // testing with a layer with two crossing linestrings
      // (0,1)  x  x (1,1)
      //         \/
      //         /\    .
      // (0,0)  x  x (1,0)
      QgsVectorLayer *vl = new QgsVectorLayer( u"LineString"_s, u"x"_s, u"memory"_s );
      QgsPolylineXY polyline1, polyline2;
      polyline1 << QgsPointXY( 0, 0 ) << QgsPointXY( 1, 1 );
      polyline2 << QgsPointXY( 1, 0 ) << QgsPointXY( 0, 1 );
      QgsFeature f1;
      const QgsGeometry f1g = QgsGeometry::fromPolylineXY( polyline1 );
      f1.setGeometry( f1g );
      QgsFeature f2;
      const QgsGeometry f2g = QgsGeometry::fromPolylineXY( polyline2 );
      f2.setGeometry( f2g );
      QgsFeatureList flist;
      flist << f1 << f2;
      vl->dataProvider()->addFeatures( flist );

      QVERIFY( vl->dataProvider()->featureCount() == 2 );

      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 1, 1 ) );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      u.setMapSettings( mapSettings );
      QgsSnappingConfig snappingConfig = u.config();
      snappingConfig.setEnabled( true );
      snappingConfig.setMode( Qgis::SnappingMode::AdvancedConfiguration );
      const QgsSnappingConfig::IndividualLayerSettings layerSettings( true, Qgis::SnappingType::Vertex, 0.1, Qgis::MapToolUnit::Project, 0.0, 0.0 );
      snappingConfig.setIndividualLayerSettings( vl, layerSettings );
      u.setConfig( snappingConfig );

      // no snapping on intersections by default - should find nothing
      const QgsPointLocator::Match m = u.snapToMap( QgsPointXY( 0.45, 0.5 ) );
      QVERIFY( !m.isValid() );

      snappingConfig.setIntersectionSnapping( true );
      u.setConfig( snappingConfig );

      const QgsPointLocator::Match m2 = u.snapToMap( QgsPointXY( 0.45, 0.5 ) );
      QVERIFY( m2.isValid() );
      QCOMPARE( m2.type(), QgsPointLocator::Vertex );
      QCOMPARE( m2.point(), QgsPointXY( 0.5, 0.5 ) );

      delete vl;
    }

    void testSnapOnIntersectionCurveZ()
    {
      // testing with a layer with curve and Z
      auto vCurveZ = std::make_unique<QgsVectorLayer>( u"CircularStringZ"_s, u"x"_s, u"memory"_s );
      QgsFeature f1;
      const QgsGeometry f1g = QgsGeometry::fromWkt( "CircularStringZ (0 0 0, 5 5 5, 0 10 10)" );
      f1.setGeometry( f1g );
      QgsFeature f2;
      const QgsGeometry f2g = QgsGeometry::fromWkt( "CircularStringZ (8 0 20, 5 3 30, 8 10 40)" );
      f2.setGeometry( f2g );
      QgsFeature f3;
      const QgsGeometry f3g = QgsGeometry::fromWkt( "CircularStringZ" );
      f3.setGeometry( f3g );
      QgsFeature f4;
      // TODO: Issues with Curves, should/must(?) have at least two points.
      const QgsGeometry f4g = QgsGeometry::fromWkt( "CircularStringZ (1 2 3)" );
      f4.setGeometry( f4g );
      QgsFeatureList flist;
      flist << f1 << f2 << f3 << f4;
      vCurveZ->dataProvider()->addFeatures( flist );

      QVERIFY( vCurveZ->dataProvider()->featureCount() == 4 );

      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 10, 10 ) );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      u.setMapSettings( mapSettings );
      QgsSnappingConfig snappingConfig = u.config();
      snappingConfig.setEnabled( true );
      snappingConfig.setMode( Qgis::SnappingMode::AdvancedConfiguration );
      const QgsSnappingConfig::IndividualLayerSettings layerSettings( true, Qgis::SnappingType::Vertex, 0.2, Qgis::MapToolUnit::Project, 0.0, 0.0 );
      snappingConfig.setIntersectionSnapping( true );
      snappingConfig.setIndividualLayerSettings( vCurveZ.get(), layerSettings );
      u.setConfig( snappingConfig );

      const QgsPointLocator::Match m2 = u.snapToMap( QgsPointXY( 4.7, 3.7 ) );
      QVERIFY( m2.isValid() );
      QCOMPARE( m2.type(), QgsPointLocator::Vertex );
      QGSCOMPARENEAR( m2.point().x(), 4.8, 0.001 );
      QGSCOMPARENEAR( m2.point().y(), 3.6, 0.001 );
    }
    void testSnapOnIntersectionMultiGeom()
    {
      auto vMulti = std::make_unique<QgsVectorLayer>( u"MultiLineStringZ"_s, u"m"_s, u"memory"_s );
      QgsFeature f1;
      const QgsGeometry f1g = QgsGeometry::fromWkt( "MultiLineStringZ ((0 0 0, 0 5 5), (5 0 10, 5 5 10))" );
      f1.setGeometry( f1g );
      QgsFeature f2;
      const QgsGeometry f2g = QgsGeometry::fromWkt( "MultiLineStringZ ((-1 2.5 50, 10 2.5 55))" );
      f2.setGeometry( f2g );

      QgsFeatureList flist;
      flist << f1 << f2;
      vMulti->dataProvider()->addFeatures( flist );

      QVERIFY( vMulti->dataProvider()->featureCount() == 2 );

      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 10, 10 ) );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      u.setMapSettings( mapSettings );
      QgsSnappingConfig snappingConfig = u.config();
      snappingConfig.setEnabled( true );
      snappingConfig.setMode( Qgis::SnappingMode::AdvancedConfiguration );
      const QgsSnappingConfig::IndividualLayerSettings layerSettings( true, Qgis::SnappingType::Vertex, 0.2, Qgis::MapToolUnit::Project, 0.0, 0.0 );
      snappingConfig.setIntersectionSnapping( true );
      snappingConfig.setIndividualLayerSettings( vMulti.get(), layerSettings );
      u.setConfig( snappingConfig );

      const QgsPointLocator::Match m = u.snapToMap( QgsPointXY( 0, 2.6 ) );
      QVERIFY( m.isValid() );
      QCOMPARE( m.type(), QgsPointLocator::Vertex );
      QCOMPARE( m.point(), QgsPointXY( 0.0, 2.5 ) );

      const QgsPointLocator::Match m2 = u.snapToMap( QgsPointXY( 5, 2.6 ) );
      QVERIFY( m2.isValid() );
      QCOMPARE( m2.type(), QgsPointLocator::Vertex );
      QCOMPARE( m2.point(), QgsPointXY( 5.0, 2.5 ) );
    }
    void testSnapOnCentroidAndMiddleSegment()
    {
      auto vSnapCentroidMiddle = std::make_unique<QgsVectorLayer>( u"LineString"_s, u"m"_s, u"memory"_s );
      QgsFeature f1;
      const QgsGeometry f1g = QgsGeometry::fromWkt( "LineString (0 0, 0 5, 5 5, 5 0, 0 0)" );
      f1.setGeometry( f1g );

      QgsFeatureList flist;
      flist << f1;
      vSnapCentroidMiddle->dataProvider()->addFeatures( flist );
      QVERIFY( vSnapCentroidMiddle->dataProvider()->featureCount() == 1 );

      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 10, 10 ) );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      u.setMapSettings( mapSettings );
      QgsSnappingConfig snappingConfig = u.config();
      snappingConfig.setEnabled( true );
      snappingConfig.setMode( Qgis::SnappingMode::AdvancedConfiguration );
      const QgsSnappingConfig::IndividualLayerSettings
        layerSettings( true, static_cast<Qgis::SnappingTypes>( Qgis::SnappingType::MiddleOfSegment | Qgis::SnappingType::Centroid ), 0.2, Qgis::MapToolUnit::Project, 0.0, 0.0 );
      snappingConfig.setIndividualLayerSettings( vSnapCentroidMiddle.get(), layerSettings );
      u.setConfig( snappingConfig );

      const QgsPointLocator::Match m = u.snapToMap( QgsPointXY( 0, 2.6 ) );
      QVERIFY( m.isValid() );
      QCOMPARE( m.type(), QgsPointLocator::MiddleOfSegment );
      QCOMPARE( m.point(), QgsPointXY( 0.0, 2.5 ) );

      const QgsPointLocator::Match m2 = u.snapToMap( QgsPointXY( 2.5, 2.6 ) );
      QVERIFY( m2.isValid() );
      QCOMPARE( m2.type(), QgsPointLocator::Centroid );
      QCOMPARE( m2.point(), QgsPointXY( 2.5, 2.5 ) );
    }

    void testSnapOnLineEndpoints()
    {
      auto vSnapCentroidMiddle = std::make_unique<QgsVectorLayer>( u"LineString"_s, u"m"_s, u"memory"_s );
      QgsFeature f1;
      const QgsGeometry f1g = QgsGeometry::fromWkt( "LineString (0 0, 0 5, 5 5, 5 0)" );
      f1.setGeometry( f1g );

      QgsFeatureList flist;
      flist << f1;
      vSnapCentroidMiddle->dataProvider()->addFeatures( flist );
      QVERIFY( vSnapCentroidMiddle->dataProvider()->featureCount() == 1 );

      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 10, 10 ) );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      u.setMapSettings( mapSettings );
      QgsSnappingConfig snappingConfig = u.config();
      snappingConfig.setEnabled( true );
      snappingConfig.setMode( Qgis::SnappingMode::AdvancedConfiguration );
      const QgsSnappingConfig::IndividualLayerSettings layerSettings( true, static_cast<Qgis::SnappingTypes>( Qgis::SnappingType::LineEndpoint ), 0.2, Qgis::MapToolUnit::Project, 0.0, 0.0 );
      snappingConfig.setIndividualLayerSettings( vSnapCentroidMiddle.get(), layerSettings );
      u.setConfig( snappingConfig );

      // snap to start
      QgsPointLocator::Match m = u.snapToMap( QgsPointXY( 0, -0.1 ) );
      QVERIFY( m.isValid() );
      QCOMPARE( m.type(), QgsPointLocator::LineEndpoint );
      QCOMPARE( m.point(), QgsPointXY( 0.0, 0.0 ) );
      QVERIFY( m.hasLineEndpoint() );
      QVERIFY( !m.hasEdge() );
      QCOMPARE( m.vertexIndex(), 0 );

      // snap to end
      m = u.snapToMap( QgsPointXY( 5, -0.1 ) );
      QVERIFY( m.isValid() );
      QCOMPARE( m.type(), QgsPointLocator::LineEndpoint );
      QCOMPARE( m.point(), QgsPointXY( 5.0, 0.0 ) );
      QVERIFY( m.hasLineEndpoint() );
      QVERIFY( !m.hasEdge() );
      QCOMPARE( m.vertexIndex(), 3 );

      // try to snap to a non start/end vertex
      const QgsPointLocator::Match m2 = u.snapToMap( QgsPointXY( -0.1, 5 ) );
      QVERIFY( !m2.isValid() );
    }

    void testSnapOnLineEndpointsMultiLine()
    {
      auto vSnapCentroidMiddle = std::make_unique<QgsVectorLayer>( u"MultiLineString"_s, u"m"_s, u"memory"_s );
      QgsFeature f1;
      const QgsGeometry f1g = QgsGeometry::fromWkt( "MultiLineString ((0 0, 0 5, 5 5, 5 0), (0 -0.1, 0 -5, 5 -0.5))" );
      f1.setGeometry( f1g );

      QgsFeatureList flist;
      flist << f1;
      vSnapCentroidMiddle->dataProvider()->addFeatures( flist );
      QVERIFY( vSnapCentroidMiddle->dataProvider()->featureCount() == 1 );

      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 10, 10 ) );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      u.setMapSettings( mapSettings );
      QgsSnappingConfig snappingConfig = u.config();
      snappingConfig.setEnabled( true );
      snappingConfig.setMode( Qgis::SnappingMode::AdvancedConfiguration );
      const QgsSnappingConfig::IndividualLayerSettings layerSettings( true, static_cast<Qgis::SnappingTypes>( Qgis::SnappingType::LineEndpoint ), 0.2, Qgis::MapToolUnit::Project, 0.0, 0.0 );
      snappingConfig.setIndividualLayerSettings( vSnapCentroidMiddle.get(), layerSettings );
      u.setConfig( snappingConfig );

      // snap to start
      QgsPointLocator::Match m = u.snapToMap( QgsPointXY( 0, 0.1 ) );
      QVERIFY( m.isValid() );
      QCOMPARE( m.type(), QgsPointLocator::LineEndpoint );
      QCOMPARE( m.point(), QgsPointXY( 0.0, 0.0 ) );
      QVERIFY( m.hasLineEndpoint() );
      QVERIFY( !m.hasEdge() );
      QCOMPARE( m.vertexIndex(), 0 );

      m = u.snapToMap( QgsPointXY( 0, -0.07 ) );
      QVERIFY( m.isValid() );
      QCOMPARE( m.type(), QgsPointLocator::LineEndpoint );
      QCOMPARE( m.point(), QgsPointXY( 0.0, -0.1 ) );
      QVERIFY( m.hasLineEndpoint() );
      QVERIFY( !m.hasEdge() );
      QCOMPARE( m.vertexIndex(), 4 );

      // snap to end
      m = u.snapToMap( QgsPointXY( 5, -0.1 ) );
      QVERIFY( m.isValid() );
      QCOMPARE( m.type(), QgsPointLocator::LineEndpoint );
      QCOMPARE( m.point(), QgsPointXY( 5.0, 0.0 ) );
      QVERIFY( m.hasLineEndpoint() );
      QVERIFY( !m.hasEdge() );
      QCOMPARE( m.vertexIndex(), 3 );

      m = u.snapToMap( QgsPointXY( 5, -0.4 ) );
      QVERIFY( m.isValid() );
      QCOMPARE( m.type(), QgsPointLocator::LineEndpoint );
      QCOMPARE( m.point(), QgsPointXY( 5.0, -0.5 ) );
      QVERIFY( m.hasLineEndpoint() );
      QVERIFY( !m.hasEdge() );
      QCOMPARE( m.vertexIndex(), 6 );

      // try to snap to a non start/end vertex
      QgsPointLocator::Match m2 = u.snapToMap( QgsPointXY( -0.1, 5 ) );
      QVERIFY( !m2.isValid() );

      m2 = u.snapToMap( QgsPointXY( 0, -5 ) );
      QVERIFY( !m2.isValid() );
    }

    void testSnapOnPolygonEndpoints()
    {
      auto vSnapCentroidMiddle = std::make_unique<QgsVectorLayer>( u"Polygon"_s, u"m"_s, u"memory"_s );
      QgsFeature f1;
      const QgsGeometry f1g = QgsGeometry::fromWkt( "Polygon ((1 0, 0 5, 5 5, 5 0, 1 0),(3 2, 3.5 2, 3.5 3, 3 2))" );
      f1.setGeometry( f1g );

      QgsFeatureList flist;
      flist << f1;
      vSnapCentroidMiddle->dataProvider()->addFeatures( flist );
      QVERIFY( vSnapCentroidMiddle->dataProvider()->featureCount() == 1 );

      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 10, 10 ) );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      u.setMapSettings( mapSettings );
      QgsSnappingConfig snappingConfig = u.config();
      snappingConfig.setEnabled( true );
      snappingConfig.setMode( Qgis::SnappingMode::AdvancedConfiguration );
      const QgsSnappingConfig::IndividualLayerSettings layerSettings( true, static_cast<Qgis::SnappingTypes>( Qgis::SnappingType::LineEndpoint ), 0.2, Qgis::MapToolUnit::Project, 0.0, 0.0 );
      snappingConfig.setIndividualLayerSettings( vSnapCentroidMiddle.get(), layerSettings );
      u.setConfig( snappingConfig );

      // snap to start of exterior
      QgsPointLocator::Match m = u.snapToMap( QgsPointXY( 1, -0.1 ) );
      QVERIFY( m.isValid() );
      QCOMPARE( m.type(), QgsPointLocator::LineEndpoint );
      QCOMPARE( m.point(), QgsPointXY( 1.0, 0.0 ) );
      QVERIFY( m.hasLineEndpoint() );
      QVERIFY( !m.hasEdge() );
      QCOMPARE( m.vertexIndex(), 0 );

      // snap to ring start
      m = u.snapToMap( QgsPointXY( 3, 2.1 ) );
      QVERIFY( m.isValid() );
      QCOMPARE( m.type(), QgsPointLocator::LineEndpoint );
      QCOMPARE( m.point(), QgsPointXY( 3.0, 2.0 ) );
      QVERIFY( m.hasLineEndpoint() );
      QVERIFY( !m.hasEdge() );
      QCOMPARE( m.vertexIndex(), 5 );

      // try to snap to a non start/end vertex
      QgsPointLocator::Match m2 = u.snapToMap( QgsPointXY( -0.1, 5 ) );
      QVERIFY( !m2.isValid() );
      m2 = u.snapToMap( QgsPointXY( 3.51, 3 ) );
      QVERIFY( !m2.isValid() );
    }

    void testSnapOnMultiPolygonEndpoints()
    {
      auto vSnapCentroidMiddle = std::make_unique<QgsVectorLayer>( u"MultiPolygon"_s, u"m"_s, u"memory"_s );
      QgsFeature f1;
      const QgsGeometry f1g = QgsGeometry::fromWkt( "MultiPolygon (((1 0, 0 5, 5 5, 5 0, 1 0),(3 2, 3.5 2, 3.5 3, 3 2)), ((10 0, 10 5, 15 5, 15 0, 10 0),(13 2, 13.5 2, 13.5 3, 13 2)) )" );
      f1.setGeometry( f1g );

      QgsFeatureList flist;
      flist << f1;
      vSnapCentroidMiddle->dataProvider()->addFeatures( flist );
      QVERIFY( vSnapCentroidMiddle->dataProvider()->featureCount() == 1 );

      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 10, 10 ) );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      u.setMapSettings( mapSettings );
      QgsSnappingConfig snappingConfig = u.config();
      snappingConfig.setEnabled( true );
      snappingConfig.setMode( Qgis::SnappingMode::AdvancedConfiguration );
      const QgsSnappingConfig::IndividualLayerSettings layerSettings( true, static_cast<Qgis::SnappingTypes>( Qgis::SnappingType::LineEndpoint ), 0.2, Qgis::MapToolUnit::Project, 0.0, 0.0 );
      snappingConfig.setIndividualLayerSettings( vSnapCentroidMiddle.get(), layerSettings );
      u.setConfig( snappingConfig );

      // snap to start of exterior
      QgsPointLocator::Match m = u.snapToMap( QgsPointXY( 1, -0.1 ) );
      QVERIFY( m.isValid() );
      QCOMPARE( m.type(), QgsPointLocator::LineEndpoint );
      QCOMPARE( m.point(), QgsPointXY( 1.0, 0.0 ) );
      QVERIFY( m.hasLineEndpoint() );
      QVERIFY( !m.hasEdge() );
      QCOMPARE( m.vertexIndex(), 0 );

      m = u.snapToMap( QgsPointXY( 10, -0.1 ) );
      QVERIFY( m.isValid() );
      QCOMPARE( m.type(), QgsPointLocator::LineEndpoint );
      QCOMPARE( m.point(), QgsPointXY( 10.0, 0.0 ) );
      QVERIFY( m.hasLineEndpoint() );
      QVERIFY( !m.hasEdge() );
      QCOMPARE( m.vertexIndex(), 9 );

      // snap to ring start
      m = u.snapToMap( QgsPointXY( 3, 2.1 ) );
      QVERIFY( m.isValid() );
      QCOMPARE( m.type(), QgsPointLocator::LineEndpoint );
      QCOMPARE( m.point(), QgsPointXY( 3.0, 2.0 ) );
      QVERIFY( m.hasLineEndpoint() );
      QVERIFY( !m.hasEdge() );
      QCOMPARE( m.vertexIndex(), 5 );

      m = u.snapToMap( QgsPointXY( 13, 2.1 ) );
      QVERIFY( m.isValid() );
      QCOMPARE( m.type(), QgsPointLocator::LineEndpoint );
      QCOMPARE( m.point(), QgsPointXY( 13.0, 2.0 ) );
      QVERIFY( m.hasLineEndpoint() );
      QVERIFY( !m.hasEdge() );
      QCOMPARE( m.vertexIndex(), 14 );

      // try to snap to a non start/end vertex
      QgsPointLocator::Match m2 = u.snapToMap( QgsPointXY( -0.1, 5 ) );
      QVERIFY( !m2.isValid() );
      m2 = u.snapToMap( QgsPointXY( 3.51, 3 ) );
      QVERIFY( !m2.isValid() );
      m2 = u.snapToMap( QgsPointXY( 10, 5 ) );
      QVERIFY( !m2.isValid() );
      m2 = u.snapToMap( QgsPointXY( 13.51, 3 ) );
      QVERIFY( !m2.isValid() );
    }

    void testSnapOnCurrentLayer()
    {
      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 1, 1 ) );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u( nullptr, true );
      u.setMapSettings( mapSettings );
      u.setCurrentLayer( mVL );

      const QgsPointLocator::Match m = u.snapToCurrentLayer( QPoint( 100, 100 ), QgsPointLocator::Vertex );
      QVERIFY( m.isValid() );
      QVERIFY( m.hasVertex() );
      QCOMPARE( m.point(), QgsPointXY( 1, 0 ) );
    }

    void testSnapScaleDependency()
    {
      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 1, 1 ) );
      //Cannot set a specific scale directly, so play with Dpi in map settings, default scale is now 43295.7
      mapSettings.setOutputDpi( 1 );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      QgsSnappingConfig snappingConfig = u.config();
      u.setMapSettings( mapSettings );
      snappingConfig.setEnabled( true );
      snappingConfig.setMode( Qgis::SnappingMode::AdvancedConfiguration );
      snappingConfig.setScaleDependencyMode( QgsSnappingConfig::Disabled );
      snappingConfig.setIndividualLayerSettings( mVL, QgsSnappingConfig::IndividualLayerSettings( true, Qgis::SnappingType::Vertex, 10, Qgis::MapToolUnit::Pixels, -1.0, -1.0 ) );
      u.setConfig( snappingConfig );

      //No limit on scale
      const QgsPointLocator::Match m = u.snapToMap( QPoint( 100, 100 ) );
      QVERIFY( m.isValid() );
      QVERIFY( m.hasVertex() );
      QCOMPARE( m.point(), QgsPointXY( 1, 0 ) );

      snappingConfig.setScaleDependencyMode( QgsSnappingConfig::Global );
      snappingConfig.setMinimumScale( 0.0 );
      snappingConfig.setMaximumScale( 0.0 );
      u.setConfig( snappingConfig );

      //Global settings for scale limit, but scale are set to 0 -> snapping enabled
      const QgsPointLocator::Match m1 = u.snapToMap( QPoint( 100, 100 ) );
      QVERIFY( m1.isValid() );
      QVERIFY( m1.hasVertex() );

      snappingConfig.setScaleDependencyMode( QgsSnappingConfig::Global );
      snappingConfig.setMinimumScale( 10000.0 ); // 1/10000 scale
      snappingConfig.setMaximumScale( 1000.0 );  // 1/1000 scale
      u.setConfig( snappingConfig );

      //Global settings for scale limit, but scale outside min max range -> no snapping
      const QgsPointLocator::Match m2 = u.snapToMap( QPoint( 100, 100 ) );
      QVERIFY( m2.isValid() == false );
      QVERIFY( m2.hasVertex() == false );

      snappingConfig.setScaleDependencyMode( QgsSnappingConfig::Global );
      snappingConfig.setMinimumScale( 100000.0 );
      snappingConfig.setMaximumScale( 1000.0 );
      u.setConfig( snappingConfig );

      //Global settings for scale limit, scale inside min max range -> snapping enabled
      const QgsPointLocator::Match m3 = u.snapToMap( QPoint( 100, 100 ) );
      QVERIFY( m3.isValid() );
      QVERIFY( m3.hasVertex() );

      snappingConfig.setScaleDependencyMode( QgsSnappingConfig::PerLayer );
      snappingConfig.setIndividualLayerSettings( mVL, QgsSnappingConfig::IndividualLayerSettings( true, Qgis::SnappingType::Vertex, 10, Qgis::MapToolUnit::Pixels, 10000.0, 1000.0 ) );
      u.setConfig( snappingConfig );

      //Per layer settings, but scale outside min max range of layer -> no snapping
      const QgsPointLocator::Match m4 = u.snapToMap( QPoint( 100, 100 ) );
      QVERIFY( m4.isValid() == false );
      QVERIFY( m4.hasVertex() == false );

      snappingConfig.setScaleDependencyMode( QgsSnappingConfig::PerLayer );
      snappingConfig.setIndividualLayerSettings( mVL, QgsSnappingConfig::IndividualLayerSettings( true, Qgis::SnappingType::Vertex, 10, Qgis::MapToolUnit::Pixels, 100000.0, 1000.0 ) );
      u.setConfig( snappingConfig );

      //Per layer settings, scale inside min max range of layer -> snapping enabled
      const QgsPointLocator::Match m5 = u.snapToMap( QPoint( 100, 100 ) );
      QVERIFY( m5.isValid() );
      QVERIFY( m5.hasVertex() );
    }

    void testExtraSnapLayers()
    {
      // START COPYPASTE
      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 1, 1 ) );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      QgsSnappingConfig snappingConfig = u.config();
      u.setMapSettings( mapSettings );
      snappingConfig.setEnabled( true );
      snappingConfig.setTypeFlag( Qgis::SnappingType::Vertex );
      snappingConfig.setMode( Qgis::SnappingMode::AllLayers );
      snappingConfig.setTolerance( 5 );
      snappingConfig.setUnits( Qgis::MapToolUnit::Pixels );
      u.setConfig( snappingConfig );

      // additional vector layer
      QgsVectorLayer *extraVL = new QgsVectorLayer( u"Point?field=fId:int"_s, u"x"_s, u"memory"_s );
      extraVL->startEditing();

      // we start with one point: (5, 5) (at 50, 50 on screen)
      QgsFeature f3( extraVL->fields() );
      f3.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( 0.50, 0.50 ) ) );
      extraVL->addFeature( f3 );
      QVERIFY( extraVL->featureCount() == 1 );

      // Without the extra snapping layer, we have no snap
      const QgsPointLocator::Match m1 = u.snapToMap( QgsPointXY( 0.50, 0.50 ) );
      QVERIFY( !m1.isValid() );

      // We add the snapping layer, we have snap
      u.addExtraSnapLayer( extraVL );
      const QgsPointLocator::Match m2 = u.snapToMap( QgsPointXY( 0.50, 0.50 ) );
      QVERIFY( m2.isValid() );

      // We add to the snapping layer, the snap changed
      QgsFeature f4( extraVL->fields() );
      f4.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( 0.75, 0.75 ) ) );
      extraVL->addFeature( f4 );
      QVERIFY( extraVL->featureCount() == 2 );
      const QgsPointLocator::Match m3 = u.snapToMap( QgsPointXY( 0.50, 0.50 ) );
      const QgsPointLocator::Match m4 = u.snapToMap( QgsPointXY( 0.75, 0.75 ) );
      QVERIFY( m3.isValid() );
      QVERIFY( m4.isValid() );

      // We remove the snapping layer, we have no snap
      u.removeExtraSnapLayer( extraVL );
      const QgsPointLocator::Match m5 = u.snapToMap( QgsPointXY( 0.50, 0.50 ) );
      const QgsPointLocator::Match m6 = u.snapToMap( QgsPointXY( 0.75, 0.75 ) );
      QVERIFY( !m5.isValid() );
      QVERIFY( !m6.isValid() );
    }


    void testLocatorsCleaning()
    {
      auto vl = std::make_unique<QgsVectorLayer>( u"Polygon?field=fld:int"_s, u"x"_s, u"memory"_s );
      const int idx = mVL->fields().indexFromName( u"fld"_s );
      QVERIFY( idx != -1 );
      f1.initAttributes( 1 );
      f2.initAttributes( 1 );

      QgsPolygonXY polygon;
      QgsPolylineXY polyline;
      polyline << QgsPointXY( 0, 1 ) << QgsPointXY( 1, 0 ) << QgsPointXY( 1, 1 ) << QgsPointXY( 0, 1 );
      polygon << polyline;
      const QgsGeometry polygonGeom = QgsGeometry::fromPolygonXY( polygon );
      f1.setGeometry( polygonGeom );
      f1.setAttribute( idx, QVariant( 2 ) );
      QgsFeatureList flist;
      flist << f1;

      vl->dataProvider()->addFeatures( flist );

      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 1, 1 ) );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      u.setMapSettings( mapSettings );
      u.setCurrentLayer( vl.get() );

      // first try with no snapping enabled
      QgsSnappingConfig snappingConfig = u.config();
      snappingConfig.setEnabled( false );
      snappingConfig.setTolerance( 10 );
      snappingConfig.setUnits( Qgis::MapToolUnit::Pixels );
      snappingConfig.setMode( Qgis::SnappingMode::ActiveLayer );
      snappingConfig.setEnabled( true );
      snappingConfig.setTypeFlag( Qgis::SnappingType::Vertex );
      u.setConfig( snappingConfig );

      QCOMPARE( u.mLocators.count(), 0 );

      const QgsPointLocator::Match m = u.snapToMap( QPoint( 100, 100 ) );
      QVERIFY( m.isValid() );
      QVERIFY( m.hasVertex() );
      QCOMPARE( m.point(), QgsPointXY( 1, 0 ) );

      QCOMPARE( u.mLocators.count(), 1 );

      vl.reset();

      QCOMPARE( u.mLocators.count(), 0 );
    }

    // annotation layer with a single horizontal line (0.25,0.5) - (0.75,0.5),
    // i.e. pixels (25,50) - (75,50) for a 100x100 output over the unit square
    std::unique_ptr<QgsAnnotationLayer> buildAnnotationLayer()
    {
      auto layer = std::make_unique<QgsAnnotationLayer>( u"annotations"_s, QgsAnnotationLayer::LayerOptions( QgsCoordinateTransformContext() ) );
      layer->addItem( new QgsAnnotationLineItem( new QgsLineString( QVector<QgsPoint>() << QgsPoint( 0.25, 0.5 ) << QgsPoint( 0.75, 0.5 ) ) ) );
      return layer;
    }

    void testSnapModeAllAnnotation()
    {
      std::unique_ptr<QgsAnnotationLayer> al = buildAnnotationLayer();

      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 1, 1 ) );
      mapSettings.setLayers( QList<QgsMapLayer *>() << al.get() );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      QgsSnappingConfig snappingConfig = u.config();
      u.setMapSettings( mapSettings );
      snappingConfig.setEnabled( true );
      snappingConfig.setMode( Qgis::SnappingMode::AllLayers );
      snappingConfig.setTypeFlag( Qgis::SnappingType::Vertex );
      snappingConfig.setTolerance( 5 );
      snappingConfig.setUnits( Qgis::MapToolUnit::Pixels );
      u.setConfig( snappingConfig );

      const QgsPointLocator::Match m = u.snapToMap( QPoint( 77, 50 ) );
      QVERIFY( m.isValid() );
      QVERIFY( m.hasVertex() );
      QCOMPARE( m.point(), QgsPointXY( 0.75, 0.5 ) );
      QCOMPARE( m.layer(), al.get() );

      // out of tolerance
      QVERIFY( !u.snapToMap( QPoint( 90, 50 ) ).isValid() );
    }

    void testSnapModeCurrentAnnotation()
    {
      std::unique_ptr<QgsAnnotationLayer> al = buildAnnotationLayer();

      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 1, 1 ) );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      u.setMapSettings( mapSettings );
      u.setCurrentLayer( al.get() );
      QCOMPARE( u.currentLayer(), al.get() );

      QgsSnappingConfig snappingConfig = u.config();
      snappingConfig.setEnabled( true );
      snappingConfig.setMode( Qgis::SnappingMode::ActiveLayer );
      snappingConfig.setTypeFlag( Qgis::SnappingType::Segment );
      snappingConfig.setTolerance( 5 );
      snappingConfig.setUnits( Qgis::MapToolUnit::Pixels );
      u.setConfig( snappingConfig );

      const QgsPointLocator::Match m = u.snapToMap( QPoint( 50, 52 ) );
      QVERIFY( m.isValid() );
      QVERIFY( m.hasEdge() );
      QCOMPARE( m.point(), QgsPointXY( 0.5, 0.5 ) );
      QCOMPARE( m.layer(), al.get() );

      const QgsPointLocator::Match m2 = u.snapToCurrentLayer( QPoint( 26, 50 ), QgsPointLocator::Vertex );
      QVERIFY( m2.isValid() );
      QCOMPARE( m2.point(), QgsPointXY( 0.25, 0.5 ) );
      QCOMPARE( m2.layer(), al.get() );
    }

    void testSnapModeAdvancedAnnotation()
    {
      std::unique_ptr<QgsAnnotationLayer> al = buildAnnotationLayer();

      QgsMapSettings mapSettings;
      mapSettings.setOutputSize( QSize( 100, 100 ) );
      mapSettings.setExtent( QgsRectangle( 0, 0, 1, 1 ) );
      QVERIFY( mapSettings.hasValidSettings() );

      QgsSnappingUtils u;
      QgsSnappingConfig snappingConfig = u.config();
      u.setMapSettings( mapSettings );
      snappingConfig.setEnabled( true );
      snappingConfig.setMode( Qgis::SnappingMode::AdvancedConfiguration );
      snappingConfig.setIndividualLayerSettings( al.get(), QgsSnappingConfig::IndividualLayerSettings( true, Qgis::SnappingType::Vertex, 5, Qgis::MapToolUnit::Pixels, -1.0, -1.0 ) );
      u.setConfig( snappingConfig );

      QCOMPARE( u.layers().count(), 1 );
      QCOMPARE( u.layers().at( 0 ).layer, al.get() );

      const QgsPointLocator::Match m = u.snapToMap( QPoint( 77, 50 ) );
      QVERIFY( m.isValid() );
      QCOMPARE( m.point(), QgsPointXY( 0.75, 0.5 ) );
      QCOMPARE( m.layer(), al.get() );

      // disabling the layer's individual settings disables snapping to it
      snappingConfig.setIndividualLayerSettings( al.get(), QgsSnappingConfig::IndividualLayerSettings( false, Qgis::SnappingType::Vertex, 5, Qgis::MapToolUnit::Pixels, -1.0, -1.0 ) );
      u.setConfig( snappingConfig );
      QVERIFY( u.layers().isEmpty() );
      QVERIFY( !u.snapToMap( QPoint( 77, 50 ) ).isValid() );
    }

    void testAnnotationLocatorsCleaning()
    {
      std::unique_ptr<QgsAnnotationLayer> al = buildAnnotationLayer();

      QgsSnappingUtils u;
      QVERIFY( u.locatorForLayer( al.get() ) );
      QCOMPARE( u.mLocators.count(), 1 );

      al.reset();
      QCOMPARE( u.mLocators.count(), 0 );

      // layers which do not support snapping get no locator
      QgsRasterLayer rl;
      QVERIFY( !u.locatorForLayer( &rl ) );
      QCOMPARE( u.mLocators.count(), 0 );
    }

    void testSnappingConfigAnnotationLayer()
    {
      QgsProject project;
      QgsAnnotationLayer *al = buildAnnotationLayer().release();
      QgsVectorLayer *noGeomVl = new QgsVectorLayer( u"None?field=fld:int"_s, u"nogeom"_s, u"memory"_s );
      QgsRasterLayer *rl = new QgsRasterLayer();
      project.addMapLayers( QList<QgsMapLayer *>() << al << noGeomVl << rl );

      // reset() picks up all snappable layers of the project, and only those
      QgsSnappingConfig config( &project );
      config.reset();
      QVERIFY( config.individualLayerSettings().contains( al ) );
      QVERIFY( !config.individualLayerSettings().contains( noGeomVl ) );
      QVERIFY( !config.individualLayerSettings().contains( rl ) );

      config.clearIndividualLayerSettings();
      QVERIFY( config.addLayers( QList<QgsMapLayer *>() << al << noGeomVl << rl ) );
      QCOMPARE( config.individualLayerSettings().count(), 1 );
      QVERIFY( config.individualLayerSettings().contains( al ) );

      // non snappable layers are rejected
      const QgsSnappingConfig::IndividualLayerSettings settings( true, Qgis::SnappingType::Segment, 12, Qgis::MapToolUnit::Pixels, 0.0, 0.0 );
      config.setIndividualLayerSettings( rl, settings );
      config.setIndividualLayerSettings( noGeomVl, settings );
      QCOMPARE( config.individualLayerSettings().count(), 1 );

      config.setIndividualLayerSettings( al, settings );
      QCOMPARE( config.individualLayerSettings( al ), settings );

      // project write / read round trip
      QDomDocument doc;
      doc.appendChild( doc.createElement( u"qgis"_s ) );
      config.writeProject( doc );

      QgsSnappingConfig config2( &project );
      config2.readProject( doc );
      QCOMPARE( config2.individualLayerSettings().count(), 1 );
      QCOMPARE( config2.individualLayerSettings( al ), settings );

      // removing a layer which has no settings is not a change
      QVERIFY( !config.removeLayers( QList<QgsMapLayer *>() << rl ) );
      QVERIFY( config.removeLayers( QList<QgsMapLayer *>() << al ) );
      QVERIFY( config.individualLayerSettings().isEmpty() );
    }
};

QGSTEST_MAIN( TestQgsSnappingUtils )

#include "testqgssnappingutils.moc"
