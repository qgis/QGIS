/***************************************************************************
  testqgslabelingengine.cpp
  --------------------------------------
  Date                 : September 2015
  Copyright            : (C) 2015 by Martin Dobias
  Email                : wonder dot sk at gmail dot com
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "pointset.h"
#include "qgsapplication.h"
#include "qgscallout.h"
#include "qgsfillsymbol.h"
#include "qgsfontutils.h"
#include "qgslabelingengine.h"
#include "qgslabelingresults.h"
#include "qgslinesymbol.h"
#include "qgsmaprenderersequentialjob.h"
#include "qgsmarkersymbol.h"
#include "qgsmarkersymbollayer.h"
#include "qgsnullsymbolrenderer.h"
#include "qgsproject.h"
#include "qgsreadwritecontext.h"
#include "qgsrulebasedlabeling.h"
#include "qgssinglesymbolrenderer.h"
#include "qgssymbol.h"
#include "qgstest.h"
#include "qgsvectorlayer.h"
#include "qgsvectorlayerdiagramprovider.h"
#include "qgsvectorlayerlabeling.h"
#include "qgsvectorlayerlabelprovider.h"

#include <QString>

using namespace Qt::StringLiterals;

class TestQgsLabelingEngine : public QgsTest
{
    Q_OBJECT
  public:
    TestQgsLabelingEngine()
      : QgsTest( u"Labeling Engine Tests"_s, u"labelingengine"_s )
    {}

  private slots:
    void initTestCase();
    void cleanupTestCase();
    void init();    // will be called before each testfunction is executed.
    void cleanup(); // will be called after every testfunction.
    void testEngineSettings();
    void testScaledFont();
    void testBasic();
    void testDiagrams();
    void testRuleBased();
    void testSelectedState();
    void zOrder(); //test that labels are stacked correctly
    void testEncodeDecodePositionOrder();
    void testEncodeDecodeLinePlacement();
    void testSubstitutions();
    void testCapitalization();
    void testNumberFormat();
    void testParticipatingLayers();
    void testRegisterFeatureUnprojectible();
    void testRotateHidePartial();
    void testParallelLabelSmallFeature();
    void testAllowDegradedPlacements();
    void testOverlapHandling();
    void testAllowOverlapsIgnoresObstacles();
    void testAdjacentParts();
    void testTouchingParts();
    void testMergingLinesWithForks();
    void testMergingLinesWithMinimumSize();
    void testCurvedLabelsHtmlFormatting();
    void testCurvedPerimeterLabelsHtmlFormatting();
    void testCurvedLabelsHtmlSuperSubscript();
    void testCurvedLabelsHtmlWordSpacing();
    void testCurvedLabelsTabs();
    void testCurvedLabelsTabPositions();
    void testPointLabelTabs();
    void testPointLabelTabsHtml();
    void testPointLabelHtmlFormatting();
    void testPointLabelHtmlFormattingDataDefinedSize();
    void testPointLabelHtmlImages();
    void testCurvedLabelsWithTinySegments();
    void testCurvedLabelCorrectLinePlacement();
    void testCurvedLabelNegativeDistance();
    void testCurvedLabelOnSmallLineNearCenter();
    void testCurvedLabelLineOrientationAbove();
    void testCurvedLabelLineOrientationBelow();
    void testCurvedLabelAllowUpsideDownAbove();
    void testCurvedLabelAllowUpsideDownBelow();
    void testCurvedLabelAllowUpsideDownAbovePositiveOffset();
    void testCurvedLabelAllowUpsideDownAboveNegativeOffset();
    void testCurvedLabelAllowUpsideDownLeftPositiveOffset();
    void testCurvedLabelAllowUpsideDownLeftNegativeOffset();
    void testCurvedLabelAllowUpsideDownRightPositiveOffset();
    void testCurvedLabelAllowUpsideDownRightNegativeOffset();


    void testCurvedLabelAllowUpsideDownHintAbove();
    void testCurvedLabelAllowUpsideDownHintBelow();
    void testCurvedLabelAllowUpsideDownHintAbovePositiveOffset();
    void testCurvedLabelAllowUpsideDownHintAboveNegativeOffset();
    void testCurvedLabelAllowUpsideDownHintLeftPositiveOffset();
    void testCurvedLabelAllowUpsideDownHintLeftNegativeOffset();
    void testCurvedLabelAllowUpsideDownHintRightPositiveOffset();
    void testCurvedLabelAllowUpsideDownHintRightNegativeOffset();


    void testRepeatDistanceWithSmallLine();
    void testParallelPlacementPreferAbove();
    void testLabelBoundary();
    void testLabelBlockingRegion();
    void testLabelRotationWithReprojection();
    void testLabelRotationUnit();
    void testLabelRotationStart();
    void drawUnplaced();
    void labelingResults();
    void labelingResultsCurved();
    void labelingResultsWithCallouts();
    void pointsetExtend();
    void curvedOverrun();
    void parallelOverrun();
    void testDataDefinedLabelAllParts();
    void testDataDefinedMultipartBehavior();
    void testDataDefinedMultipartSplitLines();
    void testDataDefinedPlacementPositionPoint();
    void testDataDefinedLabelTabs();
    void testVerticalOrientation();
    void testVerticalOrientationLetterLineSpacing();
    void testRotationBasedOrientationPoint();
    void testRotationBasedOrientationPointHtmlLabel();
    void testRotationBasedOrientationLine();
    void testHorizontalRotation_data();
    void testHorizontalRotation();
    void testMapUnitLetterSpacing();
    void testMapUnitWordSpacing();
    void testLineHeightAbsolute();
    void testLineHeightDataDefined();
    void testReferencedFields();
    void testClipping();
    void testLineAnchorParallel();
    void testLineAnchorParallelConstraints();
    void testLineAnchorDataDefinedType();
    void testLineAnchorCurved();
    void testLineAnchorCurvedStrictOnLine();
    void testLineAnchorCurvedConstraints();
    void testLineAnchorCurvedOverrun();
    void testLineAnchorCurvedStrictAllUpsideDown();
    void testLineAnchorHorizontal();
    void testLineAnchorHorizontalConstraints();
    void testLineAnchorClipping();
    void testShowAllLabelsWhenALabelHasNoCandidates();
    void testSymbologyScalingFactor();
    void testSymbologyScalingFactor2();

    void testLineDirectionSymbolRight();
    void testLineDirectionSymbolLeft();
    void testLineDirectionSymbolAbove();
    void testLineDirectionSymbolBelow();

    void testCurvedLabelCharactersAtVertices();
    void testCurvedLabelCharactersAtVerticesShowPartial();
    void testCurvedLabelCharactersAtVerticesNoSimplification();

    void testCurvedStretchCharacterSpacingPositive();
    void testCurvedStretchCharacterSpacingNegative();
    void testCurvedStretchWordSpacingPositive();
    void testCurvedStretchWordSpacingNegative();

    void testMultiLineStringLinesOnPartsMorePartsThanLines();
    void testMultiLineStringLinesOnPartsLessPartsThanLines();
    void testMultiPolygonLinesOnPartsMorePartsThanLines();
    void testMultiPolygonLinesOnPartsLessPartsThanLines();
    void testMultiPointLinesOnPartsMorePartsThanLines();
    void testMultiPointLinesOnPartsLessPartsThanLines();

    void testCurvedIgnoreWhitespaceCollisions();

  private:
    QgsVectorLayer *vl = nullptr;

    void setDefaultLabelParams( QgsPalLayerSettings &settings );
    QgsLabelingEngineSettings createLabelEngineSettings();
};

void TestQgsLabelingEngine::initTestCase()
{
  QgsApplication::init();
  QgsApplication::initQgis();
  QgsApplication::showSettings();
  QgsFontUtils::loadStandardTestFonts( QStringList() << u"Bold"_s );
}

void TestQgsLabelingEngine::cleanupTestCase()
{
  QgsApplication::exitQgis();
}

void TestQgsLabelingEngine::init()
{
  const QString filename = QStringLiteral( TEST_DATA_DIR ) + "/points.shp";
  vl = new QgsVectorLayer( filename, u"points"_s, u"ogr"_s );
  QVERIFY( vl->isValid() );
  QgsProject::instance()->addMapLayer( vl );
}

void TestQgsLabelingEngine::cleanup()
{
  QgsProject::instance()->removeMapLayer( vl->id() );
  vl = nullptr;
}

void TestQgsLabelingEngine::testEngineSettings()
{
  // test labeling engine settings

  // getters/setters
  QgsLabelingEngineSettings settings;

  // default for new projects should be placement engine v2
  QCOMPARE( settings.placementVersion(), Qgis::LabelPlacementEngineVersion::Version2 );

  settings.setDefaultTextRenderFormat( Qgis::TextRenderFormat::AlwaysText );
  QCOMPARE( settings.defaultTextRenderFormat(), Qgis::TextRenderFormat::AlwaysText );
  settings.setDefaultTextRenderFormat( Qgis::TextRenderFormat::AlwaysOutlines );
  QCOMPARE( settings.defaultTextRenderFormat(), Qgis::TextRenderFormat::AlwaysOutlines );

  settings.setPlacementVersion( Qgis::LabelPlacementEngineVersion::Version1 );
  QCOMPARE( settings.placementVersion(), Qgis::LabelPlacementEngineVersion::Version1 );

  settings.setFlag( Qgis::LabelingFlag::DrawUnplacedLabels, true );
  QVERIFY( settings.testFlag( Qgis::LabelingFlag::DrawUnplacedLabels ) );
  settings.setFlag( Qgis::LabelingFlag::DrawUnplacedLabels, false );
  QVERIFY( !settings.testFlag( Qgis::LabelingFlag::DrawUnplacedLabels ) );

  settings.setUnplacedLabelColor( QColor( 0, 255, 0 ) );
  QCOMPARE( settings.unplacedLabelColor().name(), u"#00ff00"_s );

  // reading from project
  QgsProject p;
  settings.setDefaultTextRenderFormat( Qgis::TextRenderFormat::AlwaysText );
  settings.setFlag( Qgis::LabelingFlag::DrawUnplacedLabels, true );
  settings.setUnplacedLabelColor( QColor( 0, 255, 0 ) );
  settings.setPlacementVersion( Qgis::LabelPlacementEngineVersion::Version1 );
  settings.writeSettingsToProject( &p );
  QgsLabelingEngineSettings settings2;
  settings2.readSettingsFromProject( &p );
  QCOMPARE( settings2.defaultTextRenderFormat(), Qgis::TextRenderFormat::AlwaysText );
  QVERIFY( settings2.testFlag( Qgis::LabelingFlag::DrawUnplacedLabels ) );
  QCOMPARE( settings2.unplacedLabelColor().name(), u"#00ff00"_s );

  settings.setDefaultTextRenderFormat( Qgis::TextRenderFormat::AlwaysOutlines );
  settings.setFlag( Qgis::LabelingFlag::DrawUnplacedLabels, false );
  settings.writeSettingsToProject( &p );
  settings2.readSettingsFromProject( &p );
  QCOMPARE( settings2.defaultTextRenderFormat(), Qgis::TextRenderFormat::AlwaysOutlines );
  QVERIFY( !settings2.testFlag( Qgis::LabelingFlag::DrawUnplacedLabels ) );
  QCOMPARE( settings2.placementVersion(), Qgis::LabelPlacementEngineVersion::Version1 );

  // test that older setting is still respected as a fallback
  QgsProject p2;
  QgsLabelingEngineSettings settings3;
  p2.writeEntry( u"PAL"_s, u"/DrawOutlineLabels"_s, false );
  settings3.readSettingsFromProject( &p2 );
  QCOMPARE( settings3.defaultTextRenderFormat(), Qgis::TextRenderFormat::AlwaysText );

  p2.writeEntry( u"PAL"_s, u"/DrawOutlineLabels"_s, true );
  settings3.readSettingsFromProject( &p2 );
  QCOMPARE( settings3.defaultTextRenderFormat(), Qgis::TextRenderFormat::AlwaysOutlines );

  // when opening an older project, labeling engine version should be 1
  p2.removeEntry( u"PAL"_s, u"/PlacementEngineVersion"_s );
  settings3.readSettingsFromProject( &p2 );
  QCOMPARE( settings3.placementVersion(), Qgis::LabelPlacementEngineVersion::Version1 );
}

void TestQgsLabelingEngine::testScaledFont()
{
  QgsTextFormat format;
  format.setFont( QgsFontUtils::getStandardTestFont( u"Bold"_s ).family() );
  format.setSize( 9.9 );
  format.setSizeUnit( Qgis::RenderUnit::Pixels );

  bool isNullSize = true;

  QgsRenderContext context;
  QFont f = format.scaledFont( context, 1.0, &isNullSize );
  QCOMPARE( f.pixelSize(), 10 );
  QVERIFY( !isNullSize );

  isNullSize = true;
  f = format.scaledFont( context, 10.0, &isNullSize );
  QCOMPARE( f.pixelSize(), 100 );
  QVERIFY( !isNullSize );

  isNullSize = false;
  format.setSize( 0 );
  format.scaledFont( context, 1.0, &isNullSize );
  QVERIFY( isNullSize );

  isNullSize = false;
  format.scaledFont( context, 10.0, &isNullSize );
  QVERIFY( isNullSize );
};


void TestQgsLabelingEngine::setDefaultLabelParams( QgsPalLayerSettings &settings )
{
  QgsTextFormat format;
  format.setFont( QgsFontUtils::getStandardTestFont( u"Bold"_s ).family() );
  format.setSize( 12 );
  format.setNamedStyle( u"Bold"_s );
  format.setColor( QColor( 200, 0, 200 ) );
  settings.setFormat( format );
}

QgsLabelingEngineSettings TestQgsLabelingEngine::createLabelEngineSettings()
{
  QgsLabelingEngineSettings settings;
  settings.setPlacementVersion( Qgis::LabelPlacementEngineVersion::Version2 );
  return settings;
}

void TestQgsLabelingEngine::testBasic()
{
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl );
  mapSettings.setOutputDpi( 96 );

  // first render the map and labeling separately

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();

  QPainter p( &img );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  context.setPainter( &p );

  QgsPalLayerSettings settings;
  settings.fieldName = u"Class"_s;
  setDefaultLabelParams( settings );

  vl->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl->setLabelsEnabled( true );

  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( new QgsVectorLayerLabelProvider( vl, QString(), true, &settings ) );
  //engine.setFlags( QgsLabelingEngine::RenderOutlineLabels | QgsLabelingEngine::DrawLabelRectOnly );
  engine.run( context );

  p.end();

  QGSVERIFYIMAGECHECK( "labeling_basic", "labeling_basic", img, QString(), 20, QSize( 0, 0 ), 2 );

  // now let's test the variant when integrated into rendering loop
  //note the reference images are slightly different due to use of renderer for this test

  job.start();
  job.waitForFinished();
  QImage img2 = job.renderedImage();

  vl->setLabeling( nullptr );

  QGSVERIFYIMAGECHECK( "labeling_basic", "labeling_basic", img2, QString(), 20, QSize( 0, 0 ), 2 );
}


void TestQgsLabelingEngine::testDiagrams()
{
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl );
  mapSettings.setOutputDpi( 96 );

  // first render the map and diagrams separately

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();

  QPainter p( &img );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  context.setPainter( &p );

  bool res;
  vl->loadNamedStyle( QStringLiteral( TEST_DATA_DIR ) + "/points_diagrams.qml", res );
  QVERIFY( res );

  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( new QgsVectorLayerDiagramProvider( vl ) );
  engine.run( context );

  p.end();

  QGSVERIFYIMAGECHECK( "labeling_point_diagrams", "labeling_point_diagrams", img, QString(), 20, QSize( 0, 0 ), 2 );

  // now let's test the variant when integrated into rendering loop
  job.start();
  job.waitForFinished();
  QImage img2 = job.renderedImage();

  vl->loadDefaultStyle( res );
  QGSVERIFYIMAGECHECK( "labeling_point_diagrams", "labeling_point_diagrams", img2, QString(), 20, QSize( 0, 0 ), 2 );
}


void TestQgsLabelingEngine::testRuleBased()
{
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl );
  mapSettings.setOutputDpi( 96 );

  // set up most basic rule-based labeling for layer
  QgsRuleBasedLabeling::Rule *root = new QgsRuleBasedLabeling::Rule( nullptr );

  QgsPalLayerSettings s1;
  s1.fieldName = u"Class"_s;
  s1.obstacleSettings().setIsObstacle( false );
  s1.dist = 2;
  QgsTextFormat format = s1.format();
  format.setColor( QColor( 200, 0, 200 ) );
  QFont font = QgsFontUtils::getStandardTestFont( u"Bold"_s );
#if QT_VERSION >= QT_VERSION_CHECK( 6, 3, 0 )
  font.setStretch( 100 );
#endif
  format.setFont( font );
  format.setSize( 12 );
  s1.setFormat( format );
  s1.placement = Qgis::LabelPlacement::OverPoint;
  s1.pointSettings().setQuadrant( Qgis::LabelQuadrantPosition::AboveLeft );
  s1.placementSettings().setAllowDegradedPlacement( true );
  s1.placementSettings().setOverlapHandling( Qgis::LabelOverlapHandling::AllowOverlapIfRequired );

  root->appendChild( new QgsRuleBasedLabeling::Rule( new QgsPalLayerSettings( s1 ) ) );

  QgsPalLayerSettings s2;
  s2.fieldName = u"Class"_s;
  s2.obstacleSettings().setIsObstacle( false );
  s2.dist = 2;
  format = s2.format();
  format.setColor( Qt::red );
  format.setFont( font );

  s2.setFormat( format );
  s2.placement = Qgis::LabelPlacement::OverPoint;
  s2.pointSettings().setQuadrant( Qgis::LabelQuadrantPosition::BelowRight );
  s2.placementSettings().setAllowDegradedPlacement( true );
  s2.placementSettings().setOverlapHandling( Qgis::LabelOverlapHandling::AllowOverlapIfRequired );

  s2.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::Size, QgsProperty::fromValue( u"18"_s ) );

  root->appendChild( new QgsRuleBasedLabeling::Rule( new QgsPalLayerSettings( s2 ), 0, 0, u"Class = 'Jet'"_s ) );

  vl->setLabeling( new QgsRuleBasedLabeling( root ) );
  vl->setLabelsEnabled( true );
  //setDefaultLabelParams( vl );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();
  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "labeling_rulebased", "labeling_rulebased", img, QString(), 20, QSize( 0, 0 ), 2 );

  // test read/write rules
  QDomDocument doc, doc2, doc3;
  const QDomElement e = vl->labeling()->save( doc, QgsReadWriteContext() );
  doc.appendChild( e );
  // read saved rules
  doc2.setContent( doc.toString() );
  const QDomElement e2 = doc2.documentElement();
  std::unique_ptr<QgsRuleBasedLabeling> rl2 = QgsRuleBasedLabeling::create( e2, QgsReadWriteContext() );
  QVERIFY( rl2 );
  // check that another save will keep the data the same
  const QDomElement e3 = rl2->save( doc3, QgsReadWriteContext() );
  doc3.appendChild( e3 );
  QCOMPARE( doc.toString(), doc3.toString() );

  vl->setLabeling( nullptr );

#if 0
  QPainter p( &img );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  context.setPainter( &p );

  QgsLabelingEngine engine;

  engine.addProvider( new QgsRuleBasedLabelProvider(, vl ) );
  engine.run( context );
#endif
}

void TestQgsLabelingEngine::testSelectedState()
{
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl );
  mapSettings.setOutputDpi( 96 );
  mapSettings.setFlag( Qgis::MapSettingsFlag::DrawLabelSelection );

  QgsPalLayerSettings settings;
  settings.fieldName = u"Class"_s;
  setDefaultLabelParams( settings );

  vl->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl->setLabelsEnabled( true );
  vl->selectByExpression( u"Class='B52'"_s );
  QCOMPARE( vl->selectedFeatureCount(), 4 );

  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( new QgsVectorLayerLabelProvider( vl, QString(), true, &settings ) );

  QgsMapRendererSequentialJob job( mapSettings );

  job.start();
  job.waitForFinished();
  QImage img = job.renderedImage();

  QGSVERIFYIMAGECHECK( "labeling_selection", "labeling_selection", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::zOrder()
{
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl );
  mapSettings.setOutputDpi( 96 );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();

  QPainter p( &img );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  context.setPainter( &p );

  QgsPalLayerSettings pls1;
  pls1.fieldName = u"Class"_s;
  pls1.placement = Qgis::LabelPlacement::OverPoint;
  pls1.pointSettings().setQuadrant( Qgis::LabelQuadrantPosition::AboveRight );
  pls1.placementSettings().setAllowDegradedPlacement( true );
  pls1.placementSettings().setOverlapHandling( Qgis::LabelOverlapHandling::AllowOverlapIfRequired );

  QgsTextFormat format = pls1.format();
  format.setFont( QgsFontUtils::getStandardTestFont( u"Bold"_s ) );
  format.setSize( 70 );
  pls1.setFormat( format );

  //use data defined coloring and font size so that stacking order of labels can be determined
  pls1.dataDefinedProperties()
    .setProperty( QgsPalLayerSettings::Property::Color, QgsProperty::fromExpression( u"case when \"Class\"='Jet' then '#ff5500' when \"Class\"='B52' then '#00ffff' else '#ff00ff' end"_s ) );
  pls1.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::Size, QgsProperty::fromExpression( u"case when \"Class\"='Jet' then 100 when \"Class\"='B52' then 30 else 50 end"_s ) );

  QgsVectorLayerLabelProvider *provider1 = new QgsVectorLayerLabelProvider( vl, QString(), true, &pls1 );
  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( provider1 );
  //engine.setFlags( QgsLabelingEngine::RenderOutlineLabels | QgsLabelingEngine::DrawLabelRectOnly );
  engine.run( context );
  p.end();
  engine.removeProvider( provider1 );

  // since labels are all from same layer and have same z-index then smaller labels should be stacked on top of larger
  // labels. For example: B52 > Biplane > Jet
  QGSVERIFYIMAGECHECK( "label_order_size", "label_order_size", img, QString(), 20, QSize( 0, 0 ), 2 );
  img = job.renderedImage();

  //test data defined z-index
  pls1.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::ZIndex, QgsProperty::fromExpression( u"case when \"Class\"='Jet' then 3 when \"Class\"='B52' then 1 else 2 end"_s ) );
  provider1 = new QgsVectorLayerLabelProvider( vl, QString(), true, &pls1 );
  engine.addProvider( provider1 );
  p.begin( &img );
  engine.run( context );
  p.end();
  engine.removeProvider( provider1 );

  // z-index will take preference over label size, so labels should be stacked Jet > Biplane > B52
  QGSVERIFYIMAGECHECK( "label_order_zindex", "label_order_zindex", img, QString(), 20, QSize( 0, 0 ), 2 );
  img = job.renderedImage();

  pls1.dataDefinedProperties().clear();
  format = pls1.format();
  format.setColor( QColor( 255, 50, 100 ) );
  format.setSize( 30 );
  pls1.setFormat( format );
  provider1 = new QgsVectorLayerLabelProvider( vl, QString(), true, &pls1 );
  engine.addProvider( provider1 );

  //add a second layer
  const QString filename = QStringLiteral( TEST_DATA_DIR ) + "/points.shp";
  QgsVectorLayer *vl2 = new QgsVectorLayer( filename, u"points"_s, u"ogr"_s );
  QVERIFY( vl2->isValid() );
  QgsProject::instance()->addMapLayer( vl2 );

  QgsPalLayerSettings pls2( pls1 );
  format = pls2.format();
  format.setColor( QColor( 0, 0, 0 ) );
  pls2.setFormat( format );
  QgsVectorLayerLabelProvider *provider2 = new QgsVectorLayerLabelProvider( vl2, QString(), true, &pls2 );
  engine.addProvider( provider2 );

  mapSettings.setLayers( QList<QgsMapLayer *>() << vl << vl2 );
  engine.setMapSettings( mapSettings );

  p.begin( &img );
  engine.run( context );
  p.end();

  // labels have same z-index, so layer order will be used
  QGSVERIFYIMAGECHECK( "label_order_layer1", "label_order_layer1", img, QString(), 20, QSize( 0, 0 ), 2 );
  img = job.renderedImage();

  //flip layer order and re-test
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2 << vl );
  engine.setMapSettings( mapSettings );

  p.begin( &img );
  engine.run( context );
  p.end();

  // label order should be reversed
  QGSVERIFYIMAGECHECK( "label_order_layer2", "label_order_layer2", img, QString(), 20, QSize( 0, 0 ), 2 );
  img = job.renderedImage();

  //try mixing layer order and z-index
  engine.removeProvider( provider1 );
  pls1.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::ZIndex, QgsProperty::fromExpression( u"if(\"Class\"='Jet',3,0)"_s ) );
  provider1 = new QgsVectorLayerLabelProvider( vl, QString(), true, &pls1 );
  engine.addProvider( provider1 );

  p.begin( &img );
  engine.run( context );
  p.end();

  // label order should be most labels from layer 1, then labels from layer 2, then "Jet"s from layer 1
  QGSVERIFYIMAGECHECK( "label_order_mixed", "label_order_mixed", img, QString(), 20, QSize( 0, 0 ), 2 );
  img = job.renderedImage();

  //cleanup
  QgsProject::instance()->removeMapLayer( vl2 );
}

void TestQgsLabelingEngine::testEncodeDecodePositionOrder()
{
  //create an ordered position list
  QVector<Qgis::LabelPredefinedPointPosition> original;
  //make sure all placements are added here
  original
    << Qgis::LabelPredefinedPointPosition::BottomLeft
    << Qgis::LabelPredefinedPointPosition::BottomSlightlyLeft
    << Qgis::LabelPredefinedPointPosition::BottomMiddle
    << Qgis::LabelPredefinedPointPosition::BottomSlightlyRight
    << Qgis::LabelPredefinedPointPosition::BottomRight
    << Qgis::LabelPredefinedPointPosition::MiddleRight
    << Qgis::LabelPredefinedPointPosition::MiddleLeft
    << Qgis::LabelPredefinedPointPosition::TopLeft
    << Qgis::LabelPredefinedPointPosition::TopSlightlyLeft
    << Qgis::LabelPredefinedPointPosition::TopMiddle
    << Qgis::LabelPredefinedPointPosition::TopSlightlyRight
    << Qgis::LabelPredefinedPointPosition::TopRight;
  //encode list
  const QString encoded = QgsLabelingUtils::encodePredefinedPositionOrder( original );
  QVERIFY( !encoded.isEmpty() );

  //decode
  QVector<Qgis::LabelPredefinedPointPosition> decoded = QgsLabelingUtils::decodePredefinedPositionOrder( encoded );
  QCOMPARE( decoded, original );

  //test decoding with a messy string
  decoded = QgsLabelingUtils::decodePredefinedPositionOrder( u",tr,x,BSR, L, t,,"_s );
  QVector<Qgis::LabelPredefinedPointPosition> expected;
  expected << Qgis::LabelPredefinedPointPosition::TopRight << Qgis::LabelPredefinedPointPosition::BottomSlightlyRight << Qgis::LabelPredefinedPointPosition::MiddleLeft << Qgis::LabelPredefinedPointPosition::TopMiddle;
  QCOMPARE( decoded, expected );
}

void TestQgsLabelingEngine::testEncodeDecodeLinePlacement()
{
  QString encoded = QgsLabelingUtils::encodeLinePlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::OnLine );
  QVERIFY( !encoded.isEmpty() );
  QCOMPARE( QgsLabelingUtils::decodeLinePlacementFlags( encoded ), Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::OnLine );
  encoded = QgsLabelingUtils::encodeLinePlacementFlags( Qgis::LabelLinePlacementFlag::OnLine | Qgis::LabelLinePlacementFlag::MapOrientation );
  QVERIFY( !encoded.isEmpty() );
  QCOMPARE( QgsLabelingUtils::decodeLinePlacementFlags( encoded ), Qgis::LabelLinePlacementFlag::OnLine | Qgis::LabelLinePlacementFlag::MapOrientation );

  //test decoding with a messy string
  QCOMPARE( QgsLabelingUtils::decodeLinePlacementFlags( u",ol,,"_s ), Qgis::LabelLinePlacementFlag::OnLine | Qgis::LabelLinePlacementFlag::MapOrientation );
  QCOMPARE( QgsLabelingUtils::decodeLinePlacementFlags( u",ol,BL,  al"_s ), Qgis::LabelLinePlacementFlag::OnLine | Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::BelowLine | Qgis::LabelLinePlacementFlag::MapOrientation );
  QCOMPARE( QgsLabelingUtils::decodeLinePlacementFlags( u",ol,BL, LO,  al"_s ), Qgis::LabelLinePlacementFlag::OnLine | Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::BelowLine );
}

void TestQgsLabelingEngine::testSubstitutions()
{
  QgsPalLayerSettings settings;
  settings.useSubstitutions = false;
  const QgsStringReplacementCollection collection( QList<QgsStringReplacement>() << QgsStringReplacement( u"aa"_s, u"bb"_s ) );
  settings.substitutions = collection;
  settings.fieldName = u"'aa label'"_s;
  settings.isExpression = true;

  QgsVectorLayerLabelProvider *provider = new QgsVectorLayerLabelProvider( vl, u"test"_s, true, &settings );
  QgsFeature f( vl->fields(), 1 );
  f.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( -100, 30 ) ) );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl );
  mapSettings.setOutputDpi( 96 );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  QSet<QString> attributes;
  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( provider );
  provider->prepare( context, attributes );

  provider->registerFeature( f, context );
  QCOMPARE( provider->mLabels.at( 0 )->labelText(), QString( "aa label" ) );

  //with substitution
  settings.useSubstitutions = true;
  QgsVectorLayerLabelProvider *provider2 = new QgsVectorLayerLabelProvider( vl, u"test2"_s, true, &settings );
  engine.addProvider( provider2 );
  provider2->prepare( context, attributes );

  provider2->registerFeature( f, context );
  QCOMPARE( provider2->mLabels.at( 0 )->labelText(), QString( "bb label" ) );
}

void TestQgsLabelingEngine::testCapitalization()
{
  QgsFeature f( vl->fields(), 1 );
  f.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( -100, 30 ) ) );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl );
  mapSettings.setOutputDpi( 96 );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  QSet<QString> attributes;
  QgsDefaultLabelingEngine engine( mapSettings );


  // no change
  QgsPalLayerSettings settings;
  QgsTextFormat format = settings.format();
  QFont font = format.font();
  font.setCapitalization( QFont::MixedCase );
  format.setFont( font );
  settings.setFormat( format );
  settings.fieldName = u"'a teSt LABEL'"_s;
  settings.isExpression = true;

  QgsVectorLayerLabelProvider *provider = new QgsVectorLayerLabelProvider( vl, u"test"_s, true, &settings );
  engine.addProvider( provider );
  provider->prepare( context, attributes );
  provider->registerFeature( f, context );
  QCOMPARE( provider->mLabels.at( 0 )->labelText(), QString( "a teSt LABEL" ) );

  //uppercase
  font.setCapitalization( QFont::AllUppercase );
  format.setFont( font );
  settings.setFormat( format );
  QgsVectorLayerLabelProvider *provider2 = new QgsVectorLayerLabelProvider( vl, u"test2"_s, true, &settings );
  engine.addProvider( provider2 );
  provider2->prepare( context, attributes );
  provider2->registerFeature( f, context );
  QCOMPARE( provider2->mLabels.at( 0 )->labelText(), QString( "A TEST LABEL" ) );

  font.setCapitalization( QFont::MixedCase );
  format.setCapitalization( Qgis::Capitalization::AllUppercase );
  format.setFont( font );
  settings.setFormat( format );
  QgsVectorLayerLabelProvider *provider2b = new QgsVectorLayerLabelProvider( vl, u"test2"_s, true, &settings );
  engine.addProvider( provider2b );
  provider2b->prepare( context, attributes );
  provider2b->registerFeature( f, context );
  QCOMPARE( provider2b->mLabels.at( 0 )->labelText(), QString( "A TEST LABEL" ) );

  //lowercase
  font.setCapitalization( QFont::AllLowercase );
  format.setCapitalization( Qgis::Capitalization::MixedCase );
  format.setFont( font );
  settings.setFormat( format );
  QgsVectorLayerLabelProvider *provider3 = new QgsVectorLayerLabelProvider( vl, u"test3"_s, true, &settings );
  engine.addProvider( provider3 );
  provider3->prepare( context, attributes );
  provider3->registerFeature( f, context );
  QCOMPARE( provider3->mLabels.at( 0 )->labelText(), QString( "a test label" ) );

  font.setCapitalization( QFont::MixedCase );
  format.setCapitalization( Qgis::Capitalization::AllLowercase );
  format.setFont( font );
  settings.setFormat( format );
  QgsVectorLayerLabelProvider *provider3b = new QgsVectorLayerLabelProvider( vl, u"test3"_s, true, &settings );
  engine.addProvider( provider3b );
  provider3b->prepare( context, attributes );
  provider3b->registerFeature( f, context );
  QCOMPARE( provider3b->mLabels.at( 0 )->labelText(), QString( "a test label" ) );

  //first letter uppercase
  font.setCapitalization( QFont::Capitalize );
  format.setCapitalization( Qgis::Capitalization::MixedCase );
  format.setFont( font );
  settings.setFormat( format );
  QgsVectorLayerLabelProvider *provider4 = new QgsVectorLayerLabelProvider( vl, u"test4"_s, true, &settings );
  engine.addProvider( provider4 );
  provider4->prepare( context, attributes );
  provider4->registerFeature( f, context );
  QCOMPARE( provider4->mLabels.at( 0 )->labelText(), QString( "A TeSt LABEL" ) );

  font.setCapitalization( QFont::MixedCase );
  format.setCapitalization( Qgis::Capitalization::ForceFirstLetterToCapital );
  format.setFont( font );
  settings.setFormat( format );
  QgsVectorLayerLabelProvider *provider4b = new QgsVectorLayerLabelProvider( vl, u"test4"_s, true, &settings );
  engine.addProvider( provider4b );
  provider4b->prepare( context, attributes );
  provider4b->registerFeature( f, context );
  QCOMPARE( provider4b->mLabels.at( 0 )->labelText(), QString( "A TeSt LABEL" ) );

  settings.fieldName = u"'A TEST LABEL'"_s;
  format.setCapitalization( Qgis::Capitalization::TitleCase );
  format.setFont( font );
  settings.setFormat( format );
  QgsVectorLayerLabelProvider *provider5 = new QgsVectorLayerLabelProvider( vl, u"test4"_s, true, &settings );
  engine.addProvider( provider5 );
  provider5->prepare( context, attributes );
  provider5->registerFeature( f, context );
  QCOMPARE( provider5->mLabels.at( 0 )->labelText(), QString( "A Test Label" ) );
}

void TestQgsLabelingEngine::testNumberFormat()
{
  QgsFeature f( vl->fields(), 1 );
  f.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( -100, 30 ) ) );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl );
  mapSettings.setOutputDpi( 96 );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  QSet<QString> attributes;
  QgsDefaultLabelingEngine engine( mapSettings );


  // no change
  QgsPalLayerSettings settings;
  settings.fieldName = u"110.112"_s;
  settings.isExpression = true;

  QgsVectorLayerLabelProvider *provider = new QgsVectorLayerLabelProvider( vl, u"test"_s, true, &settings );
  engine.addProvider( provider );
  provider->prepare( context, attributes );
  provider->registerFeature( f, context );
  QCOMPARE( provider->mLabels.at( 0 )->labelText(), u"110.112"_s );

  settings.fieldName = u"-110.112"_s;
  QgsVectorLayerLabelProvider *provider2 = new QgsVectorLayerLabelProvider( vl, u"test"_s, true, &settings );
  engine.addProvider( provider2 );
  provider2->prepare( context, attributes );
  provider2->registerFeature( f, context );
  QCOMPARE( provider2->mLabels.at( 0 )->labelText(), u"-110.112"_s );

  settings.fieldName = u"110.112"_s;
  settings.formatNumbers = true;
  settings.decimals = 6;
  QgsVectorLayerLabelProvider *provider3 = new QgsVectorLayerLabelProvider( vl, u"test"_s, true, &settings );
  engine.addProvider( provider3 );
  provider3->prepare( context, attributes );
  provider3->registerFeature( f, context );
  QCOMPARE( provider3->mLabels.at( 0 )->labelText(), u"110.112000"_s );

  settings.fieldName = u"-110.112"_s;
  QgsVectorLayerLabelProvider *provider4 = new QgsVectorLayerLabelProvider( vl, u"test"_s, true, &settings );
  engine.addProvider( provider4 );
  provider4->prepare( context, attributes );
  provider4->registerFeature( f, context );
  QCOMPARE( provider4->mLabels.at( 0 )->labelText(), u"-110.112000"_s );

  settings.fieldName = u"110.112"_s;
  settings.formatNumbers = true;
  settings.plusSign = true;
  QgsVectorLayerLabelProvider *provider5 = new QgsVectorLayerLabelProvider( vl, u"test"_s, true, &settings );
  engine.addProvider( provider5 );
  provider5->prepare( context, attributes );
  provider5->registerFeature( f, context );
  QCOMPARE( provider5->mLabels.at( 0 )->labelText(), u"+110.112000"_s );

  settings.fieldName = u"-110.112"_s;
  QgsVectorLayerLabelProvider *provider6 = new QgsVectorLayerLabelProvider( vl, u"test"_s, true, &settings );
  engine.addProvider( provider6 );
  provider6->prepare( context, attributes );
  provider6->registerFeature( f, context );
  QCOMPARE( provider6->mLabels.at( 0 )->labelText(), u"-110.112000"_s );

  settings.formatNumbers = false;
  settings.fieldName = u"110.112"_s;
  QgsVectorLayerLabelProvider *provider7 = new QgsVectorLayerLabelProvider( vl, u"test"_s, true, &settings );
  engine.addProvider( provider7 );
  provider7->prepare( context, attributes );
  provider7->registerFeature( f, context );
  QCOMPARE( provider7->mLabels.at( 0 )->labelText(), u"110.112"_s );
}

void TestQgsLabelingEngine::testParticipatingLayers()
{
  QgsMapSettings mapSettings;
  QgsDefaultLabelingEngine engine( mapSettings );
  QVERIFY( engine.participatingLayers().isEmpty() );

  const QgsPalLayerSettings settings1;
  QgsVectorLayerLabelProvider *provider = new QgsVectorLayerLabelProvider( vl, u"test"_s, true, &settings1 );
  engine.addProvider( provider );
  QCOMPARE( engine.participatingLayers(), QList<QgsMapLayer *>() << vl );

  QgsVectorLayer *layer2 = new QgsVectorLayer( u"Point?field=col1:integer"_s, u"layer2"_s, u"memory"_s );
  const QgsPalLayerSettings settings2;
  QgsVectorLayerLabelProvider *provider2 = new QgsVectorLayerLabelProvider( layer2, u"test2"_s, true, &settings2 );
  engine.addProvider( provider2 );
  QCOMPARE( qgis::listToSet( engine.participatingLayers() ), QSet<QgsMapLayer *>() << vl << layer2 );

  // add a rule-based labeling node
  QgsRuleBasedLabeling::Rule *root = new QgsRuleBasedLabeling::Rule( nullptr );
  const QgsPalLayerSettings s1;
  root->appendChild( new QgsRuleBasedLabeling::Rule( new QgsPalLayerSettings( s1 ) ) );
  const QgsPalLayerSettings s2;
  root->appendChild( new QgsRuleBasedLabeling::Rule( new QgsPalLayerSettings( s2 ) ) );

  QgsVectorLayer *layer3 = new QgsVectorLayer( u"Point?field=col1:integer"_s, u"layer3"_s, u"memory"_s );
  QgsRuleBasedLabelProvider *ruleProvider = new QgsRuleBasedLabelProvider( QgsRuleBasedLabeling( root ), layer3 );
  engine.addProvider( ruleProvider );
  QCOMPARE( qgis::listToSet( engine.participatingLayers() ), QSet<QgsMapLayer *>() << vl << layer2 << layer3 );
}

// See https://github.com/qgis/QGIS/issues/23431
void TestQgsLabelingEngine::testRegisterFeatureUnprojectible()
{
  QgsPalLayerSettings settings;
  settings.fieldName = u"'aa label'"_s;
  settings.isExpression = true;
  settings.fitInPolygonOnly = true;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"polygon?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  QgsVectorLayerLabelProvider *provider = new QgsVectorLayerLabelProvider( vl2.get(), u"test"_s, true, &settings );
  QgsFeature f( vl2->fields(), 1 );

  const QString wkt1 = u"POLYGON((0 0,8 0,8 -91,0 0))"_s;
  f.setGeometry( QgsGeometry::fromWkt( wkt1 ) );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  QgsCoordinateReferenceSystem tgtCrs;
  tgtCrs.createFromString( u"EPSG:3857"_s );
  mapSettings.setDestinationCrs( tgtCrs );
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( tgtCrs.bounds() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  QSet<QString> attributes;
  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( provider );
  provider->prepare( context, attributes );

  provider->registerFeature( f, context );
  QCOMPARE( provider->mLabels.size(), 0 );
}

void TestQgsLabelingEngine::testRotateHidePartial()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'label'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"polygon?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsVectorLayerLabelProvider *provider = new QgsVectorLayerLabelProvider( vl2.get(), u"test"_s, true, &settings );
  QgsFeature f( vl2->fields(), 1 );

  f.setGeometry( QgsGeometry::fromWkt( u"POLYGON((0 0,8 0,8 8,0 8,0 0))"_s ) );
  vl2->dataProvider()->addFeature( f );
  f.setGeometry( QgsGeometry::fromWkt( u"POLYGON((20 20,28 20,28 28,20 28,20 20))"_s ) );
  vl2->dataProvider()->addFeature( f );
  f.setGeometry( QgsGeometry::fromWkt( u"POLYGON((0 20,8 20,8 28,0 28,0 20))"_s ) );
  vl2->dataProvider()->addFeature( f );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  QgsCoordinateReferenceSystem tgtCrs;
  tgtCrs.createFromString( u"EPSG:4326"_s );
  mapSettings.setDestinationCrs( tgtCrs );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl2->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );
  mapSettings.setRotation( 45 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();

  QPainter p( &img );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  context.setPainter( &p );

  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( provider );

  engine.run( context );
  p.end();
  engine.removeProvider( provider );

  QGSVERIFYIMAGECHECK( "label_rotate_hide_partial", "label_rotate_hide_partial", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testParallelLabelSmallFeature()
{
  // Test rendering a small, closed linestring using parallel labeling
  // This test assumes that NO label is drawn in this situation. In future we may want
  // to revisit this and e.g. draw a centered horizontal label over the feature -- in which
  // case the reference image here should be freely revised. But for now, we just don't
  // want a hang/crash such as described in https://github.com/qgis/QGIS/issues/26174

  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'long label which doesn\\'t fit'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Line;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"linestring?crs=epsg:3148&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsVectorLayerLabelProvider *provider = new QgsVectorLayerLabelProvider( vl2.get(), u"test"_s, true, &settings );
  QgsFeature f( vl2->fields(), 1 );

  f.setGeometry(
    QgsGeometry::fromWkt(
      u"MultiLineString ((491176.796876200591214 1277565.39028006233274937, 491172.03128372476203367 1277562.45040752924978733, 491167.67935446038609371 1277557.28786265244707465, 491165.36599104333436117 1277550.97473702346906066, 491165.35308923490811139 1277544.24074512091465294, 491166.8345245998352766 1277539.49665334494784474, 491169.47186020453227684 1277535.27191955596208572, 491173.11253597546601668 1277531.85408334922976792, 491179.02124191814800724 1277528.94421873707324266, 491185.57387020520400256 1277528.15719766705296934, 491192.01811734877992421 1277529.57064539520069957, 491197.62341773137450218 1277533.02997340611182153, 491201.74636711279163137 1277538.15941766835749149, 491203.92884904221864417 1277544.35095247370190918, 491203.9633954341406934 1277550.5652371181640774, 491202.02436481812037528 1277556.4815535971429199, 491198.296930403157603 1277561.48062952468171716, 491193.17346247035311535 1277565.0647635399363935, 491187.82046439842088148 1277566.747082503978163, 491182.21622701874002814 1277566.85931688314303756, 491176.796876200591214 1277565.39028006233274937))"_s
    )
  );
  vl2->dataProvider()->addFeature( f );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  QgsCoordinateReferenceSystem tgtCrs;
  tgtCrs.createFromString( u"EPSG:3148"_s );
  mapSettings.setDestinationCrs( tgtCrs );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 490359.7, 1276862.1, 492587.8, 1278500.0 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();

  QPainter p( &img );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  context.setPainter( &p );

  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( provider );

  engine.run( context );
  p.end();
  engine.removeProvider( provider );

  // no need to actually check the result here -- we were just testing that no hang/crash occurred
  //  QGSVERIFYIMAGECHECK( "label_rotate_hide_partial", "label_rotate_hide_partial", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testAllowDegradedPlacements()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'long label which doesn\\'t fit'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Line;

  // start without degraded placement -- no label should be shown
  settings.placementSettings().setAllowDegradedPlacement( false );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"linestring?crs=epsg:3148&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsVectorLayerLabelProvider *provider = new QgsVectorLayerLabelProvider( vl2.get(), u"test"_s, true, &settings );
  QgsFeature f( vl2->fields(), 1 );

  f.setGeometry( QgsGeometry::fromWkt( u"MultiLineString ((491129.07640071882633492 1277548.62886608019471169, 491238.41896284645190462 1277549.61172057129442692))"_s ) );
  vl2->dataProvider()->addFeature( f );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  QgsCoordinateReferenceSystem tgtCrs;
  tgtCrs.createFromString( u"EPSG:3148"_s );
  mapSettings.setDestinationCrs( tgtCrs );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 490359.7, 1276862.1, 492587.8, 1278500.0 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();

  QPainter p( &img );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  context.setPainter( &p );

  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( provider );

  engine.run( context );
  p.end();
  engine.removeProvider( provider );

  QGSVERIFYIMAGECHECK( "label_long_text_short_line_no_degraded", "label_long_text_short_line_no_degraded", img, QString(), 20, QSize( 0, 0 ), 2 );

  // allow degraded placement, label should be shown
  settings.placementSettings().setAllowDegradedPlacement( true );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_long_text_short_line_with_degraded", "label_long_text_short_line_with_degraded", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testOverlapHandling()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'a label'"_s;
  settings.isExpression = true;
  // start with a placement mode which allows label to move
  settings.placement = Qgis::LabelPlacement::OrderedPositionsAroundPoint;
  settings.priority = 5;

  auto vl1 = std::make_unique<QgsVectorLayer>( u"point?crs=epsg:3148&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl1->setRenderer( new QgsSingleSymbolRenderer( QgsMarkerSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0 }, { u"outline_style"_s, u"no"_s } } ).release() ) );

  QgsVectorLayerLabelProvider *provider = new QgsVectorLayerLabelProvider( vl1.get(), u"test"_s, true, &settings );
  QgsFeature f( vl1->fields(), 1 );

  f.setGeometry( QgsGeometry::fromWkt( u"Point (491004 1277640)"_s ) );
  vl1->dataProvider()->addFeature( f );

  vl1->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl1->setLabelsEnabled( true );

  // this layer has fixed labels, they can't move
  settings.placement = Qgis::LabelPlacement::OverPoint;
  settings.pointSettings().setQuadrant( Qgis::LabelQuadrantPosition::AboveLeft );
  settings.priority = 10;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"point?crs=epsg:3148&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsMarkerSymbol::createSimple( { { u"color"_s, u"#ff0000"_s }, { u"outline_width"_s, 0 }, { u"outline_style"_s, u"no"_s } } ).release() ) );

  QgsVectorLayerLabelProvider *provider2 = new QgsVectorLayerLabelProvider( vl2.get(), u"test"_s, true, &settings );
  f = QgsFeature( vl2->fields(), 1 );

  f.setGeometry( QgsGeometry::fromWkt( u"Point (491192 1277700)"_s ) );
  vl2->dataProvider()->addFeature( f );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  QgsCoordinateReferenceSystem tgtCrs;
  tgtCrs.createFromString( u"EPSG:3148"_s );
  mapSettings.setDestinationCrs( tgtCrs );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 490359.7, 1276862.1, 492587.8, 1278500.0 ) );
  mapSettings.setLayers( { vl1.get(), vl2.get() } );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();

  QPainter p( &img );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  context.setPainter( &p );

  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( provider );
  engine.addProvider( provider2 );

  engine.run( context );
  p.end();
  engine.removeProvider( provider );
  engine.removeProvider( provider2 );

  // overlaps are avoidable if we move the first label to a downgraded position

  // test first with default "no overlaps" mode
  QGSVERIFYIMAGECHECK( "label_overlap_flexible_placement", "label_overlap_flexible_placement", img, QString(), 20, QSize( 0, 0 ), 2 );

  // test again with allow overlap if required mode (but overlaps are NOT required in this case!)
  settings.placement = Qgis::LabelPlacement::OrderedPositionsAroundPoint;
  settings.placementSettings().setOverlapHandling( Qgis::LabelOverlapHandling::AllowOverlapIfRequired );
  settings.priority = 5;

  vl1->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();

  // should be the same result
  QGSVERIFYIMAGECHECK( "label_overlap_flexible_placement", "label_overlap_flexible_placement", img, QString(), 20, QSize( 0, 0 ), 2 );

  // if we allow overlaps without cost, then the labels should overlap so that they both get their best candidate placement
  settings.placementSettings().setOverlapHandling( Qgis::LabelOverlapHandling::AllowOverlapAtNoCost );
  vl1->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );

  QgsMapRendererSequentialJob job3( mapSettings );
  job3.start();
  job3.waitForFinished();

  img = job3.renderedImage();

  QGSVERIFYIMAGECHECK( "label_allow_overlap_flexible_placement", "label_allow_overlap_flexible_placement", img, QString(), 20, QSize( 0, 0 ), 2 );

  // force a fixed position for the label instead of flexible placement
  settings.placementSettings().setOverlapHandling( Qgis::LabelOverlapHandling::PreventOverlap );
  settings.placement = Qgis::LabelPlacement::OverPoint;
  settings.pointSettings().setQuadrant( Qgis::LabelQuadrantPosition::AboveRight );

  vl1->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );

  QgsMapRendererSequentialJob job4( mapSettings );
  job4.start();
  job4.waitForFinished();

  img = job4.renderedImage();

  // now only the one label should be visible when preventing overlaps
  QGSVERIFYIMAGECHECK( "label_overlap_nonflexible_placement", "label_overlap_nonflexible_placement", img, QString(), 20, QSize( 0, 0 ), 2 );

  // allow overlap if required (in this case, they are -- there's no alternative positions)
  settings.placementSettings().setOverlapHandling( Qgis::LabelOverlapHandling::AllowOverlapIfRequired );

  vl1->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );

  QgsMapRendererSequentialJob job5( mapSettings );
  job5.start();
  job5.waitForFinished();

  img = job5.renderedImage();

  // now only the one label should be visible when preventing overlaps
  QGSVERIFYIMAGECHECK( "label_forced_overlap_nonflexible_placement", "label_forced_overlap_nonflexible_placement", img, QString(), 20, QSize( 0, 0 ), 2 );

  // we should get the same result now if we allow overlaps without cost
  settings.placementSettings().setOverlapHandling( Qgis::LabelOverlapHandling::AllowOverlapAtNoCost );

  vl1->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );

  QgsMapRendererSequentialJob job6( mapSettings );
  job6.start();
  job6.waitForFinished();

  img = job6.renderedImage();

  // now only the one label should be visible when preventing overlaps
  QGSVERIFYIMAGECHECK( "label_allow_overlap_nonflexible_placement", "label_allow_overlap_nonflexible_placement", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testAllowOverlapsIgnoresObstacles()
{
  // test that when a layer is set to allow overlaps at no cost, this includes obstacles as well as other labels
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'a label'"_s;
  settings.isExpression = true;
  // use a placement mode with only one candidate
  settings.placement = Qgis::LabelPlacement::OverPoint;
  settings.pointSettings().setQuadrant( Qgis::LabelQuadrantPosition::AboveRight );
  settings.priority = 2;

  auto vl1 = std::make_unique<QgsVectorLayer>( u"point?crs=epsg:3148&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl1->setRenderer( new QgsSingleSymbolRenderer( QgsMarkerSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0 }, { u"outline_style"_s, u"no"_s } } ).release() ) );

  QgsVectorLayerLabelProvider *provider = new QgsVectorLayerLabelProvider( vl1.get(), u"test"_s, true, &settings );
  QgsFeature f( vl1->fields(), 1 );

  f.setGeometry( QgsGeometry::fromWkt( u"Point (491004 1277640)"_s ) );
  vl1->dataProvider()->addFeature( f );

  vl1->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl1->setLabelsEnabled( true );

  // this layer is an obstacle only
  settings.drawLabels = false;
  settings.obstacleSettings().setIsObstacle( true );
  settings.obstacleSettings().setFactor( 10 );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"point?crs=epsg:3148&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsMarkerSymbol::createSimple( { { u"color"_s, u"#ff0000"_s }, { u"outline_width"_s, 0 }, { u"outline_style"_s, u"no"_s } } ).release() ) );

  QgsVectorLayerLabelProvider *provider2 = new QgsVectorLayerLabelProvider( vl2.get(), u"test"_s, true, &settings );
  f = QgsFeature( vl2->fields(), 1 );

  f.setGeometry( QgsGeometry::fromWkt( u"Point (491192 1277700)"_s ) );
  vl2->dataProvider()->addFeature( f );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  QgsCoordinateReferenceSystem tgtCrs;
  tgtCrs.createFromString( u"EPSG:3148"_s );
  mapSettings.setDestinationCrs( tgtCrs );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 490359.7, 1276862.1, 492587.8, 1278500.0 ) );
  mapSettings.setLayers( { vl1.get(), vl2.get() } );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();

  QPainter p( &img );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  context.setPainter( &p );

  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( provider );
  engine.addProvider( provider2 );

  engine.run( context );
  p.end();
  engine.removeProvider( provider );
  engine.removeProvider( provider2 );

  // overlaps are avoidable if we move the first label to a downgraded position

  // test first with default "no overlaps" mode -- should be no label placed
  QGSVERIFYIMAGECHECK( "label_avoid_overlap_with_obstacle", "label_avoid_overlap_with_obstacle", img, QString(), 20, QSize( 0, 0 ), 2 );

  // test again with allow overlap at no cost
  settings = vl1->labeling()->settings();
  settings.placementSettings().setOverlapHandling( Qgis::LabelOverlapHandling::AllowOverlapAtNoCost );

  vl1->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();

  // label should be placed -- it doesn't care about the obstacle anymore
  QGSVERIFYIMAGECHECK( "label_allow_overlap_with_obstacle", "label_allow_overlap_with_obstacle", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testAdjacentParts()
{
  // test polygon layer with multipart feature with adjacent parts
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'X'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelEveryPartWithEntireLabel );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"Polygon?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry(
    QgsGeometry::fromWkt(
      u"MultiPolygon (((1967901.6872910603415221 5162590.11975561361759901, 1967905.31832842249423265 5162591.80023225769400597, 1967907.63076798897236586 5162586.43503414187580347, 1967903.84105980419553816 5162584.57283254805952311, 1967901.6872910603415221 5162590.11975561361759901)),((1967901.64785283687524498 5162598.3270823871716857, 1967904.82891705213114619 5162601.06552503909915686, 1967910.82140435534529388 5162587.99774718284606934, 1967907.63076798897236586 5162586.43503414187580347, 1967905.31832842249423265 5162591.80023225769400597, 1967901.6872910603415221 5162590.11975561361759901, 1967899.27472299290820956 5162596.28855143301188946, 1967901.64785283687524498 5162598.3270823871716857)),((1967904.82891705213114619 5162601.06552503909915686, 1967901.64785283687524498 5162598.3270823871716857, 1967884.28552994946949184 5162626.09785370342433453, 1967895.81538487318903208 5162633.84423183929175138, 1967901.64141261484473944 5162624.63927845563739538, 1967906.47453573765233159 5162616.87410452589392662, 1967913.7844126324634999 5162604.47178338281810284, 1967909.58057221467606723 5162602.89022256527096033, 1967904.82891705213114619 5162601.06552503909915686)))"_s
    )
  );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_adjacent_parts", "label_adjacent_parts", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testTouchingParts()
{
  // test line layer with multipart feature with touching (but unmerged) parts
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXXXXXXXXXXXXXXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setMergeLines( true );

  // if treated individually, none of these parts are long enough for the label to fit -- but the label should be rendered if the mergeLines setting is true,
  // because the parts should be merged into a single linestring
  auto vl2 = std::make_unique<QgsVectorLayer>( u"MultiLineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"MultiLineString ((190000 5000010, 190050 5000000), (190050 5000000, 190100 5000000), (190200 5000000, 190150 5000000), (190150 5000000, 190100 5000000))"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_multipart_touching_lines", "label_multipart_touching_lines", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testMergingLinesWithForks()
{
  // test that the "merge connected features" setting works well with line networks
  // containing forks and small side branches
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXXXXXXXXXXXXXXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.dist = 1;
  settings.lineSettings().setMergeLines( true );

  // if treated individually, none of these parts are long enough for the label to fit -- but the label should be rendered if the mergeLines setting is true
  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190100 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  // side branch
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000000, 190100 5000010)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  // side branch
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000000, 190100 4999995)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  // main road continues, note that we deliberately split this up into non-consecutive sections, just for extra checks!
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190120 5000000, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190120 5000000, 190100 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl2->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_multipart_touching_branches", "label_multipart_touching_branches", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testMergingLinesWithMinimumSize()
{
  // test that the "merge connected features" setting works well with
  // a non-zero minimum feature size value
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setMergeLines( true );
  settings.thinningSettings().setMinimumFeatureSize( 90.0 );

  // if treated individually, none of these parts exceed the minimum feature size set above -- but the label should be rendered if the mergeLines setting is true
  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190100 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  // side branch
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000000, 190100 5000010)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  // side branch
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000000, 190100 4999995)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  // main road continues, note that we deliberately split this up into non-consecutive sections, just for extra checks!
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190120 5000000, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190120 5000000, 190100 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl2->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_merged_minimum_size", "label_merged_minimum_size", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testPointLabelTabs()
{
  // test point label rendering with tab characters
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 40 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'test\ttabs'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"Point?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  const QgsGeometry refGeom = QgsGeometry::fromWkt( u"LineString (190000 5000010, 190100 5000000, 190200 5000000)"_s );
  f.setGeometry( refGeom.centroid() );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( refGeom.boundingBox() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_point_tabs", "label_point_tabs", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testPointLabelTabsHtml()
{
  // test point label rendering with tab characters
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setTabStopDistance( 11.8 );
  format.setColor( QColor( 0, 0, 0 ) );
  format.setAllowHtmlFormatting( true );
  settings.setFormat( format );

  settings.fieldName = u"'<span style=\"font-size: 40pt\">test\ttabs</span>'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"Point?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  const QgsGeometry refGeom = QgsGeometry::fromWkt( u"LineString (190000 5000010, 190100 5000000, 190200 5000000)"_s );
  f.setGeometry( refGeom.centroid() );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( refGeom.boundingBox() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_point_tabs", "label_point_tabs", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testPointLabelHtmlFormatting()
{
  // test point label rendering with HTML formatting
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  format.setAllowHtmlFormatting( true );
  settings.setFormat( format );

  settings.fieldName
    = u"'<i>test</i> <b style=\"font-size: 30pt\">HTML</b> <span style=\"color: red\">label<p><span style=\"color: rgba(255,0,0,0.5); text-decoration: underline; font-size:60pt\">point</span></span>'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"Point?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  const QgsGeometry refGeom = QgsGeometry::fromWkt( u"LineString (190000 5000010, 190100 5000000, 190200 5000000)"_s );
  f.setGeometry( refGeom.centroid() );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( refGeom.boundingBox() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_point_html_rendering", "label_point_html_rendering", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testPointLabelHtmlFormattingDataDefinedSize()
{
  // test point label rendering with HTML formatting
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 10 );
  format.setColor( QColor( 0, 0, 0 ) );
  format.setAllowHtmlFormatting( true );
  settings.setFormat( format );
  settings.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::Size, QgsProperty::fromExpression( u"10+10"_s ) );

  settings.fieldName
    = u"'<i>test</i> <b style=\"font-size: 30pt\">HTML</b> <span style=\"color: red\">label<p><span style=\"color: rgba(255,0,0,0.5); text-decoration: underline; font-size:60pt\">point</span></span>'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"Point?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  const QgsGeometry refGeom = QgsGeometry::fromWkt( u"LineString (190000 5000010, 190100 5000000, 190200 5000000)"_s );
  f.setGeometry( refGeom.centroid() );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( refGeom.boundingBox() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_point_html_rendering", "label_point_html_rendering", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testPointLabelHtmlImages()
{
  // test point label rendering with HTML images
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  format.setAllowHtmlFormatting( true );
  settings.setFormat( format );

  settings.fieldName = u"'<i>test</i> <img src=\"%1/small_sample_image.png\" width=\"80\" height=\"200\"> <b style=\"font-size: 30pt\">HTML</b>'"_s.arg( TEST_DATA_DIR );
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"Point?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  const QgsGeometry refGeom = QgsGeometry::fromWkt( u"LineString (190000 5000010, 190100 5000000, 190200 5000000)"_s );
  f.setGeometry( refGeom.centroid() );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( refGeom.boundingBox() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "html_images", "html_images", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelsHtmlSuperSubscript()
{
  // test line label rendering with HTML formatting
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 50 );
  format.setColor( QColor( 0, 0, 0 ) );
  format.setAllowHtmlFormatting( true );
  settings.setFormat( format );

  settings.fieldName = u"'<sub>sub</sub>n<sup>sup</sup>'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setLineAnchorPercent( 0.5 );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::MapOrientation );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190100 5000000, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_html_supersubscript", "label_curved_html_supersubscript", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelsHtmlWordSpacing()
{
  // test line label rendering with HTML formatting
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 30 );
  format.setColor( QColor( 0, 0, 0 ) );
  format.setAllowHtmlFormatting( true );
  settings.setFormat( format );

  settings.fieldName = u"'test of <span style=\"word-spacing: 20.5\">wo space</span>'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setLineAnchorPercent( 0.5 );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::MapOrientation );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190100 5000000, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_html_wordspacing", "curved_html_wordspacing", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelsTabs()
{
  // test curved label rendering with tab characters
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 30 );
  format.setColor( QColor( 0, 0, 0 ) );
  format.setTabStopDistance( 28 );
  format.setTabStopDistanceUnit( Qgis::RenderUnit::Millimeters );
  settings.setFormat( format );

  settings.fieldName = u"'test of\ttab\ttext'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setLineAnchorPercent( 0.5 );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::MapOrientation );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190100 5000000, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_tabs", "curved_tabs", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelsTabPositions()
{
  // test curved label rendering with tab characters
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 30 );
  format.setColor( QColor( 0, 0, 0 ) );
  format.setTabPositions( { QgsTextFormat::Tab( 55 ), QgsTextFormat::Tab( 82 ) } );
  format.setTabStopDistanceUnit( Qgis::RenderUnit::Millimeters );
  settings.setFormat( format );

  settings.fieldName = u"'test of\ttab\ttext'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setLineAnchorPercent( 0.5 );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::MapOrientation );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190100 5000000, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_tab_positions", "curved_tab_positions", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelsHtmlFormatting()
{
  // test line label rendering with HTML formatting
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  format.setAllowHtmlFormatting( true );
  settings.setFormat( format );

  settings.fieldName
    = u"'<i>test</i> <b style=\"font-size: 30pt\">HTML</b> <span style=\"color: red\">label <span style=\"color: rgba(255,0,0,0.5); text-decoration: underline; font-size:60pt\">curve</span></span>'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setLineAnchorPercent( 0.5 );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::MapOrientation );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190100 5000000, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_html_rendering", "label_curved_html_rendering", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedPerimeterLabelsHtmlFormatting()
{
  // test line label rendering with HTML formatting
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  format.setAllowHtmlFormatting( true );
  settings.setFormat( format );

  settings.fieldName = u"'<i>test</i> <b style=\"color: red;font-size: 30pt\">HTML</b>'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::PerimeterCurved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.maxCurvedCharAngleIn = 45;
  settings.maxCurvedCharAngleOut = 45;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::BelowLine );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"Polygon?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry(
    QgsGeometry::fromWkt(
      u"Polygon ((189999.00790438248077407 5000025.93351394217461348, 190045.43212749005760998 5000092.01976095419377089, 190116.98004780878545716 5000103.4892748985439539, 190168.8659442231291905 5000086.0119203170761466, 190197.8128127490344923 5000022.11034262739121914, 190202.18215139443054795 4999983.33246214967221022, 190136.64207171316957101 4999950.56242230907082558, 190084.75617529882583767 4999935.81590438075363636, 190017.57759362552314997 4999968.03977689053863287, 190001.19257370519335382 4999987.15563346445560455, 189999.00790438248077407 5000025.93351394217461348))"_s
    )
  );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( f.geometry().boundingBox().width() * 0.1 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_perimeter_curved_html_rendering", "label_perimeter_curved_html_rendering", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelsWithTinySegments()
{
  // test drawing curved labels when input linestring has many small segments
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXXXXXXXXXXXXXXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  // our geometry starts with many small segments, followed by long ones
  QgsGeometry g( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190100 5000000)"_s ) );
  g = g.densifyByCount( 100 );
  qgsgeometry_cast<QgsLineString *>( g.get() )->addVertex( QgsPoint( 190200, 5000000 ) );
  f.setGeometry( g );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( g.boundingBox() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );
  mapSettings.setFlag( Qgis::MapSettingsFlag::UseRenderingOptimization, false );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_label_small_segments", "label_curved_label_small_segments", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelCorrectLinePlacement()
{
  // test drawing curved labels when input linestring has many small segments
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXXXXXXXXXXXXXXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::MapOrientation );
  settings.maxCurvedCharAngleIn = 99;
  settings.maxCurvedCharAngleOut = 99;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  // Geometry which roughly curves around from "1 o'clock" anticlockwise to 6 o'clock.
  const QgsGeometry g(
    QgsGeometry::fromWkt(
      u"LineString (0.30541596873255172 0.3835845896147404, -0.08989391401451696 0.21831379117811278, -0.33668341708542704 -0.01619207146845336, -0.156895589056393 -0.20714684533780003, 0.02735901730876611 -0.21496370742601911)"_s
    )
  );
  f.setGeometry( g );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( g.boundingBox() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_label_above_1", "label_curved_label_above_1", img, QString(), 20, QSize( 0, 0 ), 2 );

  // and below...
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::BelowLine | Qgis::LabelLinePlacementFlag::MapOrientation );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_label_below_1", "label_curved_label_below_1", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelNegativeDistance()
{
  // test line label rendering with negative distance
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXXXXXXXXXXXXXXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.dist = -5;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190100 5000000, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_negative_distance", "label_curved_negative_distance", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelOnSmallLineNearCenter()
{
  // test a small line relative to label size still gives sufficient candidates to ensure more centered placements
  // are found
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190080 5000010, 190100 5000000, 190120 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190000, 5000000, 190200, 5000010 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_small_feature_centered", "label_curved_small_feature_centered", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelLineOrientationAbove()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_orientation_above", "label_curved_line_orientation_above", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );


  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_orientation_reversed_above", "label_curved_line_orientation_reversed_above", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelLineOrientationBelow()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::BelowLine );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_orientation_below", "label_curved_line_orientation_below", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );


  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_orientation_reversed_below", "label_curved_line_orientation_reversed_below", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelAllowUpsideDownAbove()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'X'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.upsidedownLabels = Qgis::UpsideDownLabelHandling::AlwaysAllowUpsideDown;
  settings.lineSettings().setLineAnchorPercent( 0.05 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::MapOrientation );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_above", "label_curved_line_allow_upside_down_above", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_reversed_above", "label_curved_line_allow_upside_down_reversed_above", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelAllowUpsideDownBelow()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'X'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.upsidedownLabels = Qgis::UpsideDownLabelHandling::AlwaysAllowUpsideDown;
  settings.lineSettings().setLineAnchorPercent( 0.05 );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::BelowLine | Qgis::LabelLinePlacementFlag::MapOrientation );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_below", "label_curved_line_allow_upside_down_below", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_reversed_below", "label_curved_line_allow_upside_down_reversed_below", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelAllowUpsideDownAbovePositiveOffset()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'ABC'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.upsidedownLabels = Qgis::UpsideDownLabelHandling::AlwaysAllowUpsideDown;
  settings.dist = 20;
  settings.lineSettings().setLineAnchorPercent( 0.05 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::MapOrientation );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_above_positive_offset", "label_curved_line_allow_upside_down_above_positive_offset", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_reversed_above_positive_offset", "label_curved_line_allow_upside_down_reversed_above_positive_offset", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelAllowUpsideDownAboveNegativeOffset()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'ABC'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.upsidedownLabels = Qgis::UpsideDownLabelHandling::AlwaysAllowUpsideDown;
  // large enough negative distance to get label to be placed below line
  settings.dist = -20;
  settings.lineSettings().setLineAnchorPercent( 0.05 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::MapOrientation );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_above_negative_offset", "label_curved_line_allow_upside_down_above_negative_offset", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_reversed_above_negative_offset", "label_curved_line_allow_upside_down_reversed_above_negative_offset", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelAllowUpsideDownLeftPositiveOffset()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'ABC'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.upsidedownLabels = Qgis::UpsideDownLabelHandling::AlwaysAllowUpsideDown;
  settings.dist = 20;
  settings.lineSettings().setLineAnchorPercent( 0.05 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_left_positive_offset", "label_curved_line_allow_upside_down_left_positive_offset", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_reversed_left_positive_offset", "label_curved_line_allow_upside_down_reversed_left_positive_offset", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelAllowUpsideDownLeftNegativeOffset()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'ABC'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.upsidedownLabels = Qgis::UpsideDownLabelHandling::AlwaysAllowUpsideDown;
  // large enough negative distance to get label to be placed below line
  settings.dist = -20;
  settings.lineSettings().setLineAnchorPercent( 0.05 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_left_negative_offset", "label_curved_line_allow_upside_down_left_negative_offset", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_reversed_left_negative_offset", "label_curved_line_allow_upside_down_reversed_left_negative_offset", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelAllowUpsideDownRightPositiveOffset()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'ABC'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.upsidedownLabels = Qgis::UpsideDownLabelHandling::AlwaysAllowUpsideDown;
  settings.dist = 20;
  settings.lineSettings().setLineAnchorPercent( 0.05 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::BelowLine );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_right_positive_offset", "label_curved_line_allow_upside_down_right_positive_offset", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_reversed_right_positive_offset", "label_curved_line_allow_upside_down_reversed_right_positive_offset", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelAllowUpsideDownRightNegativeOffset()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'ABC'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.upsidedownLabels = Qgis::UpsideDownLabelHandling::AlwaysAllowUpsideDown;
  // large enough negative distance to get label to be placed below line
  settings.dist = -20;
  settings.lineSettings().setLineAnchorPercent( 0.05 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::BelowLine );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_right_negative_offset", "label_curved_line_allow_upside_down_right_negative_offset", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_reversed_right_negative_offset", "label_curved_line_allow_upside_down_reversed_right_negative_offset", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelAllowUpsideDownHintAbove()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'a'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.upsidedownLabels = Qgis::UpsideDownLabelHandling::AlwaysAllowUpsideDown;
  settings.lineSettings().setLineAnchorPercent( 0.05 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::HintOnly );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::MapOrientation );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_hint_above", "label_curved_line_allow_upside_down_hint_above", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_hint_reversed_above", "label_curved_line_allow_upside_down_hint_reversed_above", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelAllowUpsideDownHintBelow()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'a'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.upsidedownLabels = Qgis::UpsideDownLabelHandling::AlwaysAllowUpsideDown;
  settings.lineSettings().setLineAnchorPercent( 0.05 );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::HintOnly );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::BelowLine | Qgis::LabelLinePlacementFlag::MapOrientation );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_hint_below", "label_curved_line_allow_upside_down_hint_below", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_hint_reversed_below", "label_curved_line_allow_upside_down_hint_reversed_below", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelAllowUpsideDownHintAbovePositiveOffset()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'ABC'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.upsidedownLabels = Qgis::UpsideDownLabelHandling::AlwaysAllowUpsideDown;
  settings.dist = 10;
  settings.lineSettings().setLineAnchorPercent( 0.0 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::HintOnly );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::MapOrientation );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_hint_above_positive_offset", "label_curved_line_allow_upside_down_hint_above_positive_offset", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_hint_reversed_above_positive_offset", "label_curved_line_allow_upside_down_hint_reversed_above_positive_offset", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelAllowUpsideDownHintAboveNegativeOffset()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'ABC'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.upsidedownLabels = Qgis::UpsideDownLabelHandling::AlwaysAllowUpsideDown;
  // large enough negative distance to get label to be placed below line
  settings.dist = -20;
  settings.lineSettings().setLineAnchorPercent( 0.05 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::HintOnly );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::MapOrientation );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_hint_above_negative_offset", "label_curved_line_allow_upside_down_hint_above_negative_offset", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_hint_reversed_above_negative_offset", "label_curved_line_allow_upside_down_hint_reversed_above_negative_offset", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelAllowUpsideDownHintLeftPositiveOffset()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'ABC'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.upsidedownLabels = Qgis::UpsideDownLabelHandling::AlwaysAllowUpsideDown;
  settings.dist = 10;
  settings.lineSettings().setLineAnchorPercent( 0.05 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::HintOnly );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_hint_left_positive_offset", "label_curved_line_allow_upside_down_hint_left_positive_offset", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_hint_reversed_left_positive_offset", "label_curved_line_allow_upside_down_hint_reversed_left_positive_offset", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelAllowUpsideDownHintLeftNegativeOffset()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'ABC'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.upsidedownLabels = Qgis::UpsideDownLabelHandling::AlwaysAllowUpsideDown;
  // large enough negative distance to get label to be placed below line
  settings.dist = -20;
  settings.lineSettings().setLineAnchorPercent( 0.05 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::HintOnly );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_hint_left_negative_offset", "label_curved_line_allow_upside_down_hint_left_negative_offset", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_hint_reversed_left_negative_offset", "label_curved_line_allow_upside_down_hint_reversed_left_negative_offset", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelAllowUpsideDownHintRightPositiveOffset()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'ABC'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.upsidedownLabels = Qgis::UpsideDownLabelHandling::AlwaysAllowUpsideDown;
  settings.dist = 10;
  settings.lineSettings().setLineAnchorPercent( 0.05 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::HintOnly );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::BelowLine );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_hint_right_positive_offset", "label_curved_line_allow_upside_down_hint_right_positive_offset", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_hint_reversed_right_positive_offset", "label_curved_line_allow_upside_down_hint_reversed_right_positive_offset", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelAllowUpsideDownHintRightNegativeOffset()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'ABC'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.upsidedownLabels = Qgis::UpsideDownLabelHandling::AlwaysAllowUpsideDown;
  // large enough negative distance to get label to be placed below line
  settings.dist = -20;
  settings.lineSettings().setLineAnchorPercent( 0.05 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::HintOnly );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::BelowLine );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190100 5000007, 190094 5000012, 190096 5000019, 190103 5000024, 190111 5000023, 190114 5000018)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190080, 5000000, 190130, 5000030 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_hint_right_negative_offset", "label_curved_line_allow_upside_down_hint_right_negative_offset", img, QString(), 20, QSize( 0, 0 ), 2 );

  // reverse line and retry, label should be flipped to other side of line
  f.setGeometry( QgsGeometry( qgsgeometry_cast<const QgsLineString *>( f.geometry().constGet() )->reversed() ) );
  vl2->dataProvider()->truncate();
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_line_allow_upside_down_hint_reversed_right_negative_offset", "label_curved_line_allow_upside_down_hint_reversed_right_negative_offset", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testRepeatDistanceWithSmallLine()
{
  // test a small line relative to label size still gives sufficient candidates to ensure more centered placements
  // are found
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.repeatDistance = 55;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190050 5000000, 190150 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190000, 5000000, 190200, 5000010 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawUnplacedLabels, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_repeat_distance_with_small_line", "label_repeat_distance_with_small_line", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testParallelPlacementPreferAbove()
{
  // given the choice of above or below placement, labels should always be placed above
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Line;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::BelowLine | Qgis::LabelLinePlacementFlag::MapOrientation );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_prefer_above", "parallel_prefer_above", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLabelBoundary()
{
  // test that no labels are drawn outside of the specified label boundary
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'X'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"Point?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f( vl2->fields(), 1 );

  for ( int x = 0; x < 15; x++ )
  {
    for ( int y = 0; y < 12; y++ )
    {
      f.setGeometry( std::make_unique<QgsPoint>( x, y ) );
      vl2->dataProvider()->addFeature( f );
    }
  }

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  QgsCoordinateReferenceSystem tgtCrs;
  tgtCrs.createFromString( u"EPSG:4326"_s );
  mapSettings.setDestinationCrs( tgtCrs );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl2->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  mapSettings.setLabelBoundaryGeometry( QgsGeometry::fromWkt( u"Polygon((3 1, 12 1, 12 9, 3 9, 3 1),(8 4, 10 4, 10 7, 8 7, 8 4))"_s ) );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_boundary_geometry", "label_boundary_geometry", img, QString(), 20, QSize( 0, 0 ), 2 );

  // with rotation
  mapSettings.setRotation( 45 );
  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "rotated_label_boundary_geometry", "rotated_label_boundary_geometry", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLabelBlockingRegion()
{
  // test that no labels are drawn inside blocking regions
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'X'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"Point?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f( vl2->fields(), 1 );

  for ( int x = 0; x < 15; x++ )
  {
    for ( int y = 0; y < 12; y++ )
    {
      f.setGeometry( std::make_unique<QgsPoint>( x, y ) );
      vl2->dataProvider()->addFeature( f );
    }
  }

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  QgsCoordinateReferenceSystem tgtCrs;
  tgtCrs.createFromString( u"EPSG:4326"_s );
  mapSettings.setDestinationCrs( tgtCrs );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl2->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QList<QgsLabelBlockingRegion> regions;
  regions << QgsLabelBlockingRegion( QgsGeometry::fromWkt( u"Polygon((6 1, 12 1, 12 9, 6 9, 6 1),(8 4, 10 4, 10 7, 8 7, 8 4))"_s ) );
  regions << QgsLabelBlockingRegion( QgsGeometry::fromWkt( u"Polygon((0 0, 3 0, 3 3, 0 3, 0 0))"_s ) );
  mapSettings.setLabelBlockingRegions( regions );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_blocking_geometry", "label_blocking_geometry", img, QString(), 20, QSize( 0, 0 ), 2 );

  // with rotation
  mapSettings.setRotation( 45 );
  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "rotated_label_blocking_geometry", "rotated_label_blocking_geometry", img, QString(), 20, QSize( 0, 0 ), 2 );

  // blocking regions WITH label margin
  mapSettings.setRotation( 0 );
  mapSettings.setLabelBoundaryGeometry( QgsGeometry::fromWkt( u"Polygon((1 1, 14 1, 14 9, 1 9, 1 1))"_s ) );

  QgsMapRendererSequentialJob job3( mapSettings );
  job3.start();
  job3.waitForFinished();

  img = job3.renderedImage();
  QGSVERIFYIMAGECHECK( "label_blocking_boundary_geometry", "label_blocking_boundary_geometry", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLabelRotationWithReprojection()
{
  // test combination of map rotation with reprojected layer
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'X'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"Point?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( -6.250851540391068, 53.335006994584944 ) ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  f.setAttributes( QgsAttributes() << 2 );
  f.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( -21.950014487179544, 64.150023619739216 ) ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  f.setAttributes( QgsAttributes() << 3 );
  f.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( -0.118667702475932, 51.5019405883275 ) ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  const QgsCoordinateReferenceSystem tgtCrs( u"EPSG:3857"_s );
  mapSettings.setDestinationCrs( tgtCrs );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( -4348530.5, 5618594.3, 2516176.1, 12412237.9 ) );
  mapSettings.setRotation( 60 );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_rotate_with_reproject", "label_rotate_with_reproject", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLabelRotationUnit()
{
  QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl );
  mapSettings.setOutputDpi( 96 );

  // first render the map and labeling separately

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();

  QPainter p( &img );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  context.setPainter( &p );

  QgsPalLayerSettings settings;
  settings.fieldName = u"Class"_s;
  setDefaultLabelParams( settings );

  settings.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::LabelRotation, QgsProperty::fromExpression( QString::number( 3.14 / 2.0 ) ) );
  settings.setRotationUnit( Qgis::AngleUnit::Radians );

  vl->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl->setLabelsEnabled( true );

  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( new QgsVectorLayerLabelProvider( vl, QString(), true, &settings ) );
  engine.run( context );

  p.end();

  QGSVERIFYIMAGECHECK( "label_rotate_unit", "label_rotate_unit", img, QString(), 20, QSize( 0, 0 ), 2 );

  vl->setLabeling( nullptr );
}

void TestQgsLabelingEngine::testLabelRotationStart()
{
  QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl );
  mapSettings.setOutputDpi( 96 );

  // first render the map and labeling separately

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();

  QPainter p( &img );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  context.setPainter( &p );

  QgsPalLayerSettings settings;
  settings.fieldName = u"Class"_s;
  setDefaultLabelParams( settings );

  settings.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::LabelRotation, QgsProperty::fromExpression( QString::number( 100 ) ) );
  settings.setRotationUnit( Qgis::AngleUnit::Gon );
  settings.setRotationStart( Qgis::CardinalDirection::North );
  settings.setRotationDirection( Qgis::AngularDirection::CounterClockwise );

  vl->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl->setLabelsEnabled( true );

  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( new QgsVectorLayerLabelProvider( vl, QString(), true, &settings ) );
  engine.run( context );

  p.end();

  QGSVERIFYIMAGECHECK( "label_rotate_start", "label_rotate_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  vl->setLabeling( nullptr );
}

void TestQgsLabelingEngine::drawUnplaced()
{
  // test drawing unplaced labels
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  // first create two overlapping point labels
  QgsTextFormat format = settings.format();
  format.setSize( 50 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;
  settings.priority = 3;
  settings.obstacleSettings().setFactor( 0 );

  auto vl1 = std::make_unique<QgsVectorLayer>( u"Point?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl1->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( -6.250851540391068, 53.335006994584944 ) ) );
  QVERIFY( vl1->dataProvider()->addFeature( f ) );

  vl1->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl1->setLabelsEnabled( true );

  // second layer
  settings.fieldName = u"'YY'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;
  settings.priority = 5; // higher priority - YY should be placed, not XX
  settings.obstacleSettings().setFactor( 0 );
  format.setSize( 90 );
  settings.setFormat( format );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"Point?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // test a label with 0 candidates (line is too short for label)
  auto vl3 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl3->setRenderer( new QgsNullSymbolRenderer() );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString(-6.250851540391068 60.6, -6.250851640391068 60.6 )"_s ) );
  QVERIFY( vl3->dataProvider()->addFeature( f ) );

  settings.placement = Qgis::LabelPlacement::Curved;
  vl3->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl3->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  const QgsCoordinateReferenceSystem tgtCrs( u"EPSG:3857"_s );
  mapSettings.setDestinationCrs( tgtCrs );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( -4348530.5, 5618594.3, 2516176.1, 12412237.9 ) );
  mapSettings.setRotation( 60 );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl1.get() << vl2.get() << vl3.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawUnplacedLabels, true );
  engineSettings.setUnplacedLabelColor( QColor( 255, 0, 255 ) );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "unplaced_labels", "unplaced_labels", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::labelingResults()
{
  // test retrieval of labeling results
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"\"id\""_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;
  settings.priority = 10;
  settings.angleOffset = 3;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"Point?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( -6.250851540391068, 53.335006994584944 ) ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  f.setAttributes( QgsAttributes() << 8888 );
  f.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( -21.950014487179544, 64.150023619739216 ) ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  f.setAttributes( QgsAttributes() << 33333 );
  f.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( -0.118667702475932, 51.5019405883275 ) ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  vl2->updateExtents();

  std::unique_ptr<QgsVectorLayer> vl3( vl2->clone() );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  const QgsCoordinateReferenceSystem tgtCrs( u"EPSG:3857"_s );
  mapSettings.setDestinationCrs( tgtCrs );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( -4137976.6, 6557092.6, 1585557.4, 9656515.0 ) );
  // mapSettings.setRotation( 60 );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() << vl3.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  std::unique_ptr<QgsLabelingResults> results( job.takeLabelingResults() );
  QVERIFY( results );

  // retrieve some labels
  QList<QgsLabelPosition> labels = results->allLabels();
  QCOMPARE( labels.count(), 3 );
  std::sort( labels.begin(), labels.end(), []( const QgsLabelPosition &a, const QgsLabelPosition &b ) { return a.labelText.compare( b.labelText ) < 0; } );
  QCOMPARE( labels.at( 0 ).labelText, u"1"_s );
  QCOMPARE( labels.at( 1 ).labelText, u"33333"_s );
  QCOMPARE( labels.at( 2 ).labelText, u"8888"_s );

  labels = results->labelsAtPosition( QgsPointXY( -654732, 7003282 ) );
  QCOMPARE( labels.count(), 1 );
  QCOMPARE( labels.at( 0 ).featureId, 1 );
  QCOMPARE( labels.at( 0 ).labelText, u"1"_s );
  QGSCOMPARENEAR( labels.at( 0 ).width, 167961, 500 ); // tolerance will probably need tweaking, to account for cross-platform font diffs
  QGSCOMPARENEAR( labels.at( 0 ).height, 280866, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.xMinimum(), -787429, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.xMaximum(), -604253, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.yMinimum(), 6900571, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.yMaximum(), 7189843, 500 );
  QCOMPARE( labels.at( 0 ).rotation, -357 );

  labels = results->labelsAtPosition( QgsPointXY( -769822, 6927647 ) );
  QCOMPARE( labels.count(), 1 );
  QCOMPARE( labels.at( 0 ).featureId, 1 );
  labels = results->labelsAtPosition( QgsPointXY( -615861, 7132767 ) );
  QCOMPARE( labels.count(), 1 );
  QCOMPARE( labels.at( 0 ).featureId, 1 );

  labels = results->labelsAtPosition( QgsPointXY( -2463392, 9361711 ) );
  QCOMPARE( labels.count(), 1 );
  QCOMPARE( labels.at( 0 ).featureId, 2 );
  QCOMPARE( labels.at( 0 ).labelText, u"8888"_s );
  QGSCOMPARENEAR( labels.at( 0 ).width, 671844, 500 ); // tolerance will probably need tweaking, to account for cross-platform font diffs
  QGSCOMPARENEAR( labels.at( 0 ).height, 280866, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.xMinimum(), -2786649, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.xMaximum(), -2100279, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.yMinimum(), 9230141, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.yMaximum(), 9545785, 500 );
  QCOMPARE( labels.at( 0 ).rotation, -357 );
  labels = results->labelsAtPosition( QgsPointXY( -1383, 6708478 ) );
  QCOMPARE( labels.count(), 1 );
  QCOMPARE( labels.at( 0 ).featureId, 3 );
  QCOMPARE( labels.at( 0 ).labelText, u"33333"_s );
  QGSCOMPARENEAR( labels.at( 0 ).width, 839805, 500 ); // tolerance will probably need tweaking, to account for cross-platform font diffs
  QGSCOMPARENEAR( labels.at( 0 ).height, 280866, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.xMinimum(), -440260, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.xMaximum(), 413840, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.yMinimum(), 6548349, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.yMaximum(), 6872783, 500 );
  QCOMPARE( labels.at( 0 ).rotation, -357 );
  labels = results->labelsAtPosition( QgsPointXY( -2463392, 6708478 ) );
  QCOMPARE( labels.count(), 0 );

  // with unplaced labels -- all vl3 labels will be unplaced, because they are conflicting with those in vl2
  settings.priority = 1;
  vl3->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl3->setLabelsEnabled( true );
  engineSettings.setFlag( Qgis::LabelingFlag::CollectUnplacedLabels, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob jobB( mapSettings );
  jobB.start();
  jobB.waitForFinished();

  results.reset( jobB.takeLabelingResults() );
  QVERIFY( results );

  labels = results->allLabels();
  QCOMPARE( labels.count(), 6 );
  std::sort( labels.begin(), labels.end(), []( const QgsLabelPosition &a, const QgsLabelPosition &b ) {
    return a.isUnplaced == b.isUnplaced ? a.labelText.compare( b.labelText ) < 0 : a.isUnplaced < b.isUnplaced;
  } );
  QCOMPARE( labels.at( 0 ).labelText, u"1"_s );
  QVERIFY( !labels.at( 0 ).isUnplaced );
  QCOMPARE( labels.at( 1 ).labelText, u"33333"_s );
  QVERIFY( !labels.at( 1 ).isUnplaced );
  QCOMPARE( labels.at( 2 ).labelText, u"8888"_s );
  QVERIFY( !labels.at( 2 ).isUnplaced );
  QCOMPARE( labels.at( 3 ).labelText, u"1"_s );
  QVERIFY( labels.at( 3 ).isUnplaced );
  QCOMPARE( labels.at( 4 ).labelText, u"33333"_s );
  QVERIFY( labels.at( 4 ).isUnplaced );
  QCOMPARE( labels.at( 5 ).labelText, u"8888"_s );
  QVERIFY( labels.at( 5 ).isUnplaced );

  mapSettings.setLayers( { vl2.get() } );

  // with map rotation
  settings.angleOffset = 0;
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );
  mapSettings.setRotation( 60 );
  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();
  results.reset( job2.takeLabelingResults() );
  QVERIFY( results );
  labels = results->labelsAtPosition( QgsPointXY( -654732, 7003282 ) );
  QCOMPARE( labels.count(), 1 );
  QCOMPARE( labels.at( 0 ).featureId, 1 );
  QgsDebugError( labels.at( 0 ).labelGeometry.asWkt() );
  QCOMPARE( labels.at( 0 ).labelText, u"1"_s );
  QGSCOMPARENEAR( labels.at( 0 ).width, 167961, 500 ); // tolerance will probably need tweaking, to account for cross-platform font diffs
  QGSCOMPARENEAR( labels.at( 0 ).height, 280866, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.xMinimum(), -859450, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.xMaximum(), -532232, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.yMinimum(), 6902261, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.yMaximum(), 7188153, 500 );
  QCOMPARE( labels.at( 0 ).rotation, 60.0 );

  // should fall outside of rotated bounding box!
  labels = results->labelsAtPosition( QgsPointXY( -769822, 6927647 ) );
  QCOMPARE( labels.count(), 0 );
  labels = results->labelsAtPosition( QgsPointXY( -615861, 7132767 ) );
  QCOMPARE( labels.count(), 0 );
  // just on corner, should only work if rotation of label's bounding box is handled correctly
  labels = results->labelsAtPosition( QgsPointXY( -616328, 6902635 ) );
  QCOMPARE( labels.count(), 1 );
  QCOMPARE( labels.at( 0 ).featureId, 1 );

  labels = results->labelsAtPosition( QgsPointXY( -2463392, 9361711 ) );
  QCOMPARE( labels.count(), 1 );
  QCOMPARE( labels.at( 0 ).featureId, 2 );
  QCOMPARE( labels.at( 0 ).labelText, u"8888"_s );
  QGSCOMPARENEAR( labels.at( 0 ).width, 671844, 500 ); // tolerance will probably need tweaking, to account for cross-platform font diffs
  QGSCOMPARENEAR( labels.at( 0 ).height, 280866, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.xMinimum(), -2733044, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.xMaximum(), -2153884, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.yMinimum(), 9026829, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.yMaximum(), 9749097, 500 );
  QCOMPARE( labels.at( 0 ).rotation, 60.0 );
  labels = results->labelsAtPosition( QgsPointXY( -1383, 6708478 ) );
  QCOMPARE( labels.count(), 1 );
  QCOMPARE( labels.at( 0 ).featureId, 3 );
  QCOMPARE( labels.at( 0 ).labelText, u"33333"_s );
  QGSCOMPARENEAR( labels.at( 0 ).width, 839805, 500 ); // tolerance will probably need tweaking, to account for cross-platform font diffs
  QGSCOMPARENEAR( labels.at( 0 ).height, 280866, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.xMinimum(), -344780, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.xMaximum(), 318360, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.yMinimum(), 6276702, 500 );
  QGSCOMPARENEAR( labels.at( 0 ).labelRect.yMaximum(), 7144429, 500 );
  QCOMPARE( labels.at( 0 ).rotation, 60.0 );
  labels = results->labelsAtPosition( QgsPointXY( -2463392, 6708478 ) );
  QCOMPARE( labels.count(), 0 );
}

void TestQgsLabelingEngine::labelingResultsCurved()
{
  // test retrieval of labeling results for curved placement
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"\"id\""_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.priority = 10;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (-23.48732038587919746 58.94708170839115979, -11.017713405345674 60.99534928128858979)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  f.setAttributes( QgsAttributes() << 8888 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (-16.22889244198655234 57.45670302419525655, -5.39708458725444817 57.53670918909697463)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  f.setAttributes( QgsAttributes() << 33333 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (-23.52454309328377136 55.7985199122237816, -12.24606274969673869 53.62741130396216249)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  vl2->updateExtents();

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  const QgsCoordinateReferenceSystem tgtCrs( u"EPSG:3857"_s );
  mapSettings.setDestinationCrs( tgtCrs );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( -4137976.6, 6557092.6, 1585557.4, 9656515.0 ) );
  // mapSettings.setRotation( 60 );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  std::unique_ptr<QgsLabelingResults> results( job.takeLabelingResults() );
  QVERIFY( results );

  // retrieve some labels
  QList<QgsLabelPosition> labels = results->allLabels();
  QCOMPARE( labels.count(), 10 );
  std::sort( labels.begin(), labels.end(), []( const QgsLabelPosition &a, const QgsLabelPosition &b ) { return a.labelText.compare( b.labelText ) < 0; } );
  QCOMPARE( labels.at( 0 ).labelText, u"1"_s );
  QCOMPARE( labels.at( 1 ).labelText, u"33333"_s );
  QCOMPARE( labels.at( 1 ).groupedPositionIndex, 0 );
  long long group2 = labels.at( 1 ).groupedLabelId;
  QCOMPARE( labels.at( 2 ).labelText, u"33333"_s );
  QCOMPARE( labels.at( 2 ).groupedLabelId, group2 );
  QCOMPARE( labels.at( 2 ).groupedPositionIndex, 1 );
  QCOMPARE( labels.at( 3 ).labelText, u"33333"_s );
  QCOMPARE( labels.at( 3 ).groupedLabelId, group2 );
  QCOMPARE( labels.at( 3 ).groupedPositionIndex, 2 );
  QCOMPARE( labels.at( 4 ).labelText, u"33333"_s );
  QCOMPARE( labels.at( 4 ).groupedLabelId, group2 );
  QCOMPARE( labels.at( 4 ).groupedPositionIndex, 3 );
  QCOMPARE( labels.at( 5 ).labelText, u"33333"_s );
  QCOMPARE( labels.at( 5 ).groupedLabelId, group2 );
  QCOMPARE( labels.at( 5 ).groupedPositionIndex, 4 );
  long long group3 = labels.at( 6 ).groupedLabelId;
  QCOMPARE( labels.at( 6 ).labelText, u"8888"_s );
  QCOMPARE( labels.at( 6 ).groupedPositionIndex, 0 );
  QCOMPARE( labels.at( 7 ).labelText, u"8888"_s );
  QCOMPARE( labels.at( 7 ).groupedLabelId, group3 );
  QCOMPARE( labels.at( 7 ).groupedPositionIndex, 1 );
  QCOMPARE( labels.at( 8 ).labelText, u"8888"_s );
  QCOMPARE( labels.at( 8 ).groupedLabelId, group3 );
  QCOMPARE( labels.at( 8 ).groupedPositionIndex, 2 );
  QCOMPARE( labels.at( 9 ).labelText, u"8888"_s );
  QCOMPARE( labels.at( 9 ).groupedLabelId, group3 );
  QCOMPARE( labels.at( 9 ).groupedPositionIndex, 3 );

  labels = results->groupedLabelPositions( group2 );
  QCOMPARE( labels.size(), 5 );
  QCOMPARE( labels.at( 0 ).labelText, u"33333"_s );
  QCOMPARE( labels.at( 1 ).labelText, u"33333"_s );
  QCOMPARE( labels.at( 2 ).labelText, u"33333"_s );
  QCOMPARE( labels.at( 3 ).labelText, u"33333"_s );
  QCOMPARE( labels.at( 4 ).labelText, u"33333"_s );

  labels = results->groupedLabelPositions( group3 );
  QCOMPARE( labels.size(), 4 );
  QCOMPARE( labels.at( 0 ).labelText, u"8888"_s );
  QCOMPARE( labels.at( 1 ).labelText, u"8888"_s );
  QCOMPARE( labels.at( 2 ).labelText, u"8888"_s );
  QCOMPARE( labels.at( 3 ).labelText, u"8888"_s );
}

void TestQgsLabelingEngine::labelingResultsWithCallouts()
{
  // test retrieval of rendered callout properties from labeling results
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"\"id\""_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;
  QgsPropertyCollection labelProps;
  labelProps.setProperty( QgsPalLayerSettings::Property::PositionX, QgsProperty::fromField( u"labelx"_s ) );
  labelProps.setProperty( QgsPalLayerSettings::Property::PositionY, QgsProperty::fromField( u"labely"_s ) );
  settings.setDataDefinedProperties( labelProps );

  settings.setCallout( new QgsSimpleLineCallout() );
  settings.callout()->setEnabled( true );
  QgsPropertyCollection calloutProps;
  calloutProps.setProperty( QgsCallout::Property::OriginX, QgsProperty::fromField( u"calloutoriginx"_s ) );
  calloutProps.setProperty( QgsCallout::Property::OriginY, QgsProperty::fromField( u"calloutoriginy"_s ) );
  calloutProps.setProperty( QgsCallout::Property::DestinationX, QgsProperty::fromField( u"calloutdestx"_s ) );
  calloutProps.setProperty( QgsCallout::Property::DestinationY, QgsProperty::fromField( u"calloutdesty"_s ) );

  settings.callout()->setDataDefinedProperties( calloutProps );

  auto vl2 = std::make_unique<
    QgsVectorLayer>( u"Point?crs=epsg:4326&field=id:integer&field=labelx:double&field=labely:double&field=calloutoriginx:double&field=calloutoriginy:double&field=calloutdestx:double&field=calloutdesty:double"_s, u"vl"_s, u"memory"_s );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 << -20.173 << 58.624 << -11.160 << 58.001 << -3.814 << 56.046 );
  f.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( -6.250851540391068, 53.335006994584944 ) ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  vl2->updateExtents();

  settings.setCallout( new QgsManhattanLineCallout() );
  settings.callout()->setEnabled( true );
  settings.callout()->setDataDefinedProperties( calloutProps );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // another layer
  auto vl3 = std::make_unique<
    QgsVectorLayer>( u"Point?crs=epsg:3857&field=id:integer&field=labelx:double&field=labely:double&field=calloutoriginx:double&field=calloutoriginy:double&field=calloutdestx:double&field=calloutdesty:double"_s, u"vl"_s, u"memory"_s );

  f.setAttributes( QgsAttributes() << 2 << -3424024 << 7849709 << -2713442 << 7628322 << -2567040 << 6974872 );
  f.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( -2995532, 7242679 ) ) );
  QVERIFY( vl3->dataProvider()->addFeature( f ) );

  f.setAttributes( QgsAttributes() << 3 << -4024024 << 7849709 << QVariant() << QVariant() << QVariant() << QVariant() );
  f.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( -2995532, 7242679 ) ) );
  QVERIFY( vl3->dataProvider()->addFeature( f ) );

  vl3->updateExtents();

  vl3->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl3->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  const QgsCoordinateReferenceSystem tgtCrs( u"EPSG:3857"_s );
  mapSettings.setDestinationCrs( tgtCrs );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( -4137976.6, 6557092.6, 1585557.4, 9656515.0 ) );
  // mapSettings.setRotation( 60 );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() << vl3.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  job.renderedImage().save( QDir::tempPath() + u"/labelingResultsWithCallouts_renderer.png"_s );

  std::unique_ptr<QgsLabelingResults> results( job.takeLabelingResults() );
  QVERIFY( results );

  // retrieve some callouts
  QList<QgsCalloutPosition> callouts = results->calloutsWithinRectangle( QgsRectangle( -2713542, 7628122, -2713142, 7628822 ) );
  QCOMPARE( callouts.count(), 1 );
  QCOMPARE( callouts.at( 0 ).featureId, 1 );
  QCOMPARE( callouts.at( 0 ).layerID, vl3->id() );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().x(), -2713442.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().y(), 7628322.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().x(), -2567040.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().y(), 6974872.0, 10 );
  QVERIFY( callouts.at( 0 ).originIsPinned() );
  QVERIFY( callouts.at( 0 ).destinationIsPinned() );

  callouts = results->calloutsWithinRectangle( QgsRectangle( -2567340, 6974572, -2566740, 6975172 ) );
  QCOMPARE( callouts.count(), 1 );
  QCOMPARE( callouts.at( 0 ).featureId, 1 );
  QCOMPARE( callouts.at( 0 ).layerID, vl3->id() );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().x(), -2713442.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().y(), 7628322.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().x(), -2567040.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().y(), 6974872.0, 10 );
  QVERIFY( callouts.at( 0 ).originIsPinned() );
  QVERIFY( callouts.at( 0 ).destinationIsPinned() );

  callouts = results->calloutsWithinRectangle( QgsRectangle( -1242625, 7967227, -1242025, 7967827 ) );
  QCOMPARE( callouts.count(), 1 );
  QCOMPARE( callouts.at( 0 ).featureId, 1 );
  QCOMPARE( callouts.at( 0 ).layerID, vl2->id() );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().x(), -1242325.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().y(), 7967527.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().x(), -424572.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().y(), 7567578.0, 10 );
  QVERIFY( callouts.at( 0 ).originIsPinned() );
  QVERIFY( callouts.at( 0 ).destinationIsPinned() );

  callouts = results->calloutsWithinRectangle( QgsRectangle( -424872, 7567278, -424272, 7567878 ) );
  QCOMPARE( callouts.count(), 1 );
  QCOMPARE( callouts.at( 0 ).featureId, 1 );
  QCOMPARE( callouts.at( 0 ).layerID, vl2->id() );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().x(), -1242325.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().y(), 7967527.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().x(), -424572.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().y(), 7567578.0, 10 );
  QVERIFY( callouts.at( 0 ).originIsPinned() );
  QVERIFY( callouts.at( 0 ).destinationIsPinned() );

  callouts = results->calloutsWithinRectangle( QgsRectangle( -4104024, 7609709, -3804024, 8249709 ) );
  QCOMPARE( callouts.count(), 1 );
  QCOMPARE( callouts.at( 0 ).featureId, 2 );
  QCOMPARE( callouts.at( 0 ).layerID, vl3->id() );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().x(), -3856062.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().y(), 7849709.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().x(), -2995532.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().y(), 7242679.0, 10 );
  QVERIFY( !callouts.at( 0 ).originIsPinned() );
  QVERIFY( !callouts.at( 0 ).destinationIsPinned() );

  callouts = results->calloutsWithinRectangle( mapSettings.visibleExtent() );
  QCOMPARE( callouts.count(), 3 );
  const int callout1Index = callouts.at( 0 ).layerID == vl2->id() ? 0 : callouts.at( 1 ).layerID == vl2->id() ? 1 : 2;
  const int callout2Index = callouts.at( 0 ).layerID == vl3->id() && callouts.at( 0 ).featureId == 1 ? 0 : callouts.at( 1 ).layerID == vl3->id() && callouts.at( 1 ).featureId == 1 ? 1 : 2;
  const int callout3Index = callouts.at( 0 ).layerID == vl3->id() && callouts.at( 0 ).featureId == 2 ? 0 : callouts.at( 1 ).layerID == vl3->id() && callouts.at( 1 ).featureId == 2 ? 1 : 2;
  QCOMPARE( callouts.at( callout1Index ).featureId, 1 );
  QCOMPARE( callouts.at( callout1Index ).layerID, vl2->id() );
  QGSCOMPARENEAR( callouts.at( callout1Index ).origin().x(), -1242325.0, 10 );
  QGSCOMPARENEAR( callouts.at( callout1Index ).origin().y(), 7967527.0, 10 );
  QGSCOMPARENEAR( callouts.at( callout1Index ).destination().x(), -424572.0, 10 );
  QGSCOMPARENEAR( callouts.at( callout1Index ).destination().y(), 7567578.0, 10 );
  QVERIFY( callouts.at( callout1Index ).originIsPinned() );
  QVERIFY( callouts.at( callout1Index ).destinationIsPinned() );
  QCOMPARE( callouts.at( callout2Index ).featureId, 1 );
  QCOMPARE( callouts.at( callout2Index ).layerID, vl3->id() );
  QGSCOMPARENEAR( callouts.at( callout2Index ).origin().x(), -2713442.0, 10 );
  QGSCOMPARENEAR( callouts.at( callout2Index ).origin().y(), 7628322.0, 10 );
  QGSCOMPARENEAR( callouts.at( callout2Index ).destination().x(), -2567040.0, 10 );
  QGSCOMPARENEAR( callouts.at( callout2Index ).destination().y(), 6974872.0, 10 );
  QVERIFY( callouts.at( callout2Index ).originIsPinned() );
  QVERIFY( callouts.at( callout2Index ).destinationIsPinned() );
  QCOMPARE( callouts.at( callout3Index ).featureId, 2 );
  QCOMPARE( callouts.at( callout3Index ).layerID, vl3->id() );
  QGSCOMPARENEAR( callouts.at( callout3Index ).origin().x(), -3856062.0, 10 );
  QGSCOMPARENEAR( callouts.at( callout3Index ).origin().y(), 7849709.0, 10 );
  QGSCOMPARENEAR( callouts.at( callout3Index ).destination().x(), -2995532.0, 10 );
  QGSCOMPARENEAR( callouts.at( callout3Index ).destination().y(), 7242679.0, 10 );
  QVERIFY( !callouts.at( callout3Index ).originIsPinned() );
  QVERIFY( !callouts.at( callout3Index ).destinationIsPinned() );

  // with rotation
  mapSettings.setRotation( 60 );
  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  results.reset( job2.takeLabelingResults() );
  QVERIFY( results );

  callouts = results->calloutsWithinRectangle( QgsRectangle( -2713542, 7628122, -2713142, 7628822 ) );
  QCOMPARE( callouts.count(), 1 );
  QCOMPARE( callouts.at( 0 ).featureId, 1 );
  QCOMPARE( callouts.at( 0 ).layerID, vl3->id() );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().x(), -2713442.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().y(), 7628322.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().x(), -2567040.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().y(), 6974872.0, 10 );

  callouts = results->calloutsWithinRectangle( QgsRectangle( -2567340, 6974572, -2566740, 6975172 ) );
  QCOMPARE( callouts.count(), 1 );
  QCOMPARE( callouts.at( 0 ).featureId, 1 );
  QCOMPARE( callouts.at( 0 ).layerID, vl3->id() );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().x(), -2713442.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().y(), 7628322.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().x(), -2567040.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().y(), 6974872.0, 10 );

  callouts = results->calloutsWithinRectangle( QgsRectangle( -1242625, 7967227, -1242025, 7967827 ) );
  QCOMPARE( callouts.count(), 1 );
  QCOMPARE( callouts.at( 0 ).featureId, 1 );
  QCOMPARE( callouts.at( 0 ).layerID, vl2->id() );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().x(), -1242325.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().y(), 7967527.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().x(), -424572.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().y(), 7567578.0, 10 );

  callouts = results->calloutsWithinRectangle( QgsRectangle( -424872, 7567278, -424272, 7567878 ) );
  QCOMPARE( callouts.count(), 1 );
  QCOMPARE( callouts.at( 0 ).featureId, 1 );
  QCOMPARE( callouts.at( 0 ).layerID, vl2->id() );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().x(), -1242325.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).origin().y(), 7967527.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().x(), -424572.0, 10 );
  QGSCOMPARENEAR( callouts.at( 0 ).destination().y(), 7567578.0, 10 );

  callouts = results->calloutsWithinRectangle( mapSettings.visibleExtent() );
  QCOMPARE( callouts.count(), 2 );
  const bool callout1IsFirstLayer = callouts.at( 0 ).layerID == vl2->id();
  QCOMPARE( callouts.at( callout1IsFirstLayer ? 0 : 1 ).featureId, 1 );
  QCOMPARE( callouts.at( callout1IsFirstLayer ? 0 : 1 ).layerID, vl2->id() );
  QGSCOMPARENEAR( callouts.at( callout1IsFirstLayer ? 0 : 1 ).origin().x(), -1242325.0, 10 );
  QGSCOMPARENEAR( callouts.at( callout1IsFirstLayer ? 0 : 1 ).origin().y(), 7967527.0, 10 );
  QGSCOMPARENEAR( callouts.at( callout1IsFirstLayer ? 0 : 1 ).destination().x(), -424572.0, 10 );
  QGSCOMPARENEAR( callouts.at( callout1IsFirstLayer ? 0 : 1 ).destination().y(), 7567578.0, 10 );
  QCOMPARE( callouts.at( callout1IsFirstLayer ? 1 : 0 ).featureId, 1 );
  QCOMPARE( callouts.at( callout1IsFirstLayer ? 1 : 0 ).layerID, vl3->id() );
  QGSCOMPARENEAR( callouts.at( callout1IsFirstLayer ? 1 : 0 ).origin().x(), -2713442.0, 10 );
  QGSCOMPARENEAR( callouts.at( callout1IsFirstLayer ? 1 : 0 ).origin().y(), 7628322.0, 10 );
  QGSCOMPARENEAR( callouts.at( callout1IsFirstLayer ? 1 : 0 ).destination().x(), -2567040.0, 10 );
  QGSCOMPARENEAR( callouts.at( callout1IsFirstLayer ? 1 : 0 ).destination().y(), 6974872.0, 10 );
}

void TestQgsLabelingEngine::pointsetExtend()
{
  // test extending pointsets by distance
  {
    QVector<double> x;
    x << 1 << 9;
    QVector<double> y;
    y << 2 << 2;
    pal::PointSet set( 2, x.data(), y.data() );

    set.extendLineByDistance( 1, 3, 0 );
    QCOMPARE( set.getNumPoints(), 4 );
    QCOMPARE( set.x.at( 0 ), 0.0 );
    QCOMPARE( set.y.at( 0 ), 2.0 );
    QCOMPARE( set.x.at( 1 ), 1.0 );
    QCOMPARE( set.y.at( 1 ), 2.0 );
    QCOMPARE( set.x.at( 2 ), 9.0 );
    QCOMPARE( set.y.at( 2 ), 2.0 );
    QCOMPARE( set.x.at( 3 ), 12.0 );
    QCOMPARE( set.y.at( 3 ), 2.0 );
  }

  {
    QVector<double> x;
    x << 1 << 9;
    QVector<double> y;
    y << 2 << 2;
    pal::PointSet set( 2, x.data(), y.data() );
    set.extendLineByDistance( 0, 0, 0 );
    QCOMPARE( set.getNumPoints(), 2 );
    QCOMPARE( set.x.at( 0 ), 1.0 );
    QCOMPARE( set.y.at( 0 ), 2.0 );
    QCOMPARE( set.x.at( 1 ), 9.0 );
    QCOMPARE( set.y.at( 1 ), 2.0 );
  }

  {
    pal::PointSet set( 0, nullptr, nullptr );
    set.extendLineByDistance( 1, 3, 0 );
    QCOMPARE( set.getNumPoints(), 0 );
  }

  {
    QVector<double> x;
    x << 1;
    QVector<double> y;
    y << 2;
    pal::PointSet set( 1, x.data(), y.data() );
    set.extendLineByDistance( 1, 3, 0 );
    QCOMPARE( set.getNumPoints(), 1 );
  }

  {
    QVector<double> x;
    x << 1 << 2 << 8 << 9;
    QVector<double> y;
    y << 2 << 3 << 3 << 2;
    pal::PointSet set( 4, x.data(), y.data() );
    set.extendLineByDistance( 1, 3, 0 );
    QCOMPARE( set.getNumPoints(), 6 );
    QGSCOMPARENEAR( set.x.at( 0 ), 0.292893, 0.00001 );
    QGSCOMPARENEAR( set.y.at( 0 ), 1.29289, 0.00001 );
    QCOMPARE( set.x.at( 1 ), 1.0 );
    QCOMPARE( set.y.at( 1 ), 2.0 );
    QCOMPARE( set.x.at( 2 ), 2.0 );
    QCOMPARE( set.y.at( 2 ), 3.0 );
    QCOMPARE( set.x.at( 3 ), 8.0 );
    QCOMPARE( set.y.at( 3 ), 3.0 );
    QCOMPARE( set.x.at( 4 ), 9.0 );
    QCOMPARE( set.y.at( 4 ), 2.0 );
    QGSCOMPARENEAR( set.x.at( 5 ), 11.121320, 0.00001 );
    QGSCOMPARENEAR( set.y.at( 5 ), -0.121320, 0.00001 );
  }

  {
    QVector<double> x;
    x << 9 << 8 << 2 << 1;
    QVector<double> y;
    y << 2 << 3 << 3 << 2;
    pal::PointSet set( 4, x.data(), y.data() );
    set.extendLineByDistance( 1, 3, 0 );
    QCOMPARE( set.getNumPoints(), 6 );
    QGSCOMPARENEAR( set.x.at( 0 ), 9.707107, 0.00001 );
    QGSCOMPARENEAR( set.y.at( 0 ), 1.29289, 0.00001 );
    QCOMPARE( set.x.at( 1 ), 9.0 );
    QCOMPARE( set.y.at( 1 ), 2.0 );
    QCOMPARE( set.x.at( 2 ), 8.0 );
    QCOMPARE( set.y.at( 2 ), 3.0 );
    QCOMPARE( set.x.at( 3 ), 2.0 );
    QCOMPARE( set.y.at( 3 ), 3.0 );
    QCOMPARE( set.x.at( 4 ), 1.0 );
    QCOMPARE( set.y.at( 4 ), 2.0 );
    QGSCOMPARENEAR( set.x.at( 5 ), -1.121320, 0.00001 );
    QGSCOMPARENEAR( set.y.at( 5 ), -0.121320, 0.00001 );
  }

  {
    // with averaging
    QVector<double> x;
    x << 1 << 2 << 8 << 9;
    QVector<double> y;
    y << 2 << 3 << 3 << 2;
    pal::PointSet set( 4, x.data(), y.data() );
    set.extendLineByDistance( 1, 3, 0.5 );
    QCOMPARE( set.getNumPoints(), 6 );
    QGSCOMPARENEAR( set.x.at( 0 ), 0.292893, 0.00001 );
    QGSCOMPARENEAR( set.y.at( 0 ), 1.29289, 0.00001 );
    QCOMPARE( set.x.at( 1 ), 1.0 );
    QCOMPARE( set.y.at( 1 ), 2.0 );
    QCOMPARE( set.x.at( 2 ), 2.0 );
    QCOMPARE( set.y.at( 2 ), 3.0 );
    QCOMPARE( set.x.at( 3 ), 8.0 );
    QCOMPARE( set.y.at( 3 ), 3.0 );
    QCOMPARE( set.x.at( 4 ), 9.0 );
    QCOMPARE( set.y.at( 4 ), 2.0 );
    QGSCOMPARENEAR( set.x.at( 5 ), 11.573264, 0.00001 );
    QGSCOMPARENEAR( set.y.at( 5 ), 0.457821, 0.00001 );
  }

  {
    QVector<double> x;
    x << 1 << 2 << 8 << 9;
    QVector<double> y;
    y << 2 << 3 << 3 << 2;
    pal::PointSet set( 4, x.data(), y.data() );
    set.extendLineByDistance( 1, 3, 1 );
    QCOMPARE( set.getNumPoints(), 6 );
    QGSCOMPARENEAR( set.x.at( 0 ), 0.292893, 0.00001 );
    QGSCOMPARENEAR( set.y.at( 0 ), 1.29289, 0.00001 );
    QCOMPARE( set.x.at( 1 ), 1.0 );
    QCOMPARE( set.y.at( 1 ), 2.0 );
    QCOMPARE( set.x.at( 2 ), 2.0 );
    QCOMPARE( set.y.at( 2 ), 3.0 );
    QCOMPARE( set.x.at( 3 ), 8.0 );
    QCOMPARE( set.y.at( 3 ), 3.0 );
    QCOMPARE( set.x.at( 4 ), 9.0 );
    QCOMPARE( set.y.at( 4 ), 2.0 );
    QGSCOMPARENEAR( set.x.at( 5 ), 11.788722, 0.00001 );
    QGSCOMPARENEAR( set.y.at( 5 ), 0.894094, 0.00001 );
  }

  {
    QVector<double> x;
    x << 1 << 2 << 8 << 9;
    QVector<double> y;
    y << 2 << 3 << 3 << 2;
    pal::PointSet set( 4, x.data(), y.data() );
    set.extendLineByDistance( 1, 3, 2 );
    QCOMPARE( set.getNumPoints(), 6 );
    QGSCOMPARENEAR( set.x.at( 0 ), 0.011936, 0.00001 );
    QGSCOMPARENEAR( set.y.at( 0 ), 1.845957, 0.00001 );
    QCOMPARE( set.x.at( 1 ), 1.0 );
    QCOMPARE( set.y.at( 1 ), 2.0 );
    QCOMPARE( set.x.at( 2 ), 2.0 );
    QCOMPARE( set.y.at( 2 ), 3.0 );
    QCOMPARE( set.x.at( 3 ), 8.0 );
    QCOMPARE( set.y.at( 3 ), 3.0 );
    QCOMPARE( set.x.at( 4 ), 9.0 );
    QCOMPARE( set.y.at( 4 ), 2.0 );
    QGSCOMPARENEAR( set.x.at( 5 ), 11.917393, 0.00001 );
    QGSCOMPARENEAR( set.y.at( 5 ), 1.300845, 0.00001 );
  }

  {
    QVector<double> x;
    x << 1 << 2 << 8 << 9;
    QVector<double> y;
    y << 2 << 3 << 3 << 2;
    pal::PointSet set( 4, x.data(), y.data() );
    set.extendLineByDistance( 1, 3, 4 );
    QCOMPARE( set.getNumPoints(), 6 );
    QGSCOMPARENEAR( set.x.at( 0 ), 0.024713, 0.00001 );
    QGSCOMPARENEAR( set.y.at( 0 ), 1.779058, 0.00001 );
    QCOMPARE( set.x.at( 1 ), 1.0 );
    QCOMPARE( set.y.at( 1 ), 2.0 );
    QCOMPARE( set.x.at( 2 ), 2.0 );
    QCOMPARE( set.y.at( 2 ), 3.0 );
    QCOMPARE( set.x.at( 3 ), 8.0 );
    QCOMPARE( set.y.at( 3 ), 3.0 );
    QCOMPARE( set.x.at( 4 ), 9.0 );
    QCOMPARE( set.y.at( 4 ), 2.0 );
    QGSCOMPARENEAR( set.x.at( 5 ), 11.990524, 0.00001 );
    QGSCOMPARENEAR( set.y.at( 5 ), 1.761739, 0.00001 );
  }

  {
    QVector<double> x;
    x << 1 << 2 << 8 << 9;
    QVector<double> y;
    y << 2 << 3 << 3 << 2;
    pal::PointSet set( 4, x.data(), y.data() );
    set.extendLineByDistance( 1, 3, 5 );
    QCOMPARE( set.getNumPoints(), 6 );
    QGSCOMPARENEAR( set.x.at( 0 ), 0.040317, 0.00001 );
    QGSCOMPARENEAR( set.y.at( 0 ), 1.718915, 0.00001 );
    QCOMPARE( set.x.at( 1 ), 1.0 );
    QCOMPARE( set.y.at( 1 ), 2.0 );
    QCOMPARE( set.x.at( 2 ), 2.0 );
    QCOMPARE( set.y.at( 2 ), 3.0 );
    QCOMPARE( set.x.at( 3 ), 8.0 );
    QCOMPARE( set.y.at( 3 ), 3.0 );
    QCOMPARE( set.x.at( 4 ), 9.0 );
    QCOMPARE( set.y.at( 4 ), 2.0 );
    QGSCOMPARENEAR( set.x.at( 5 ), 11.998204, 0.00001 );
    QGSCOMPARENEAR( set.y.at( 5 ), 1.896217, 0.00001 );
  }

  {
    QVector<double> x;
    x << 1 << 2 << 8 << 9;
    QVector<double> y;
    y << 2 << 3 << 3 << 2;
    pal::PointSet set( 4, x.data(), y.data() );
    set.extendLineByDistance( 1, 3, 15 );
    QCOMPARE( set.getNumPoints(), 6 );
    QGSCOMPARENEAR( set.x.at( 0 ), 0.292893, 0.00001 );
    QGSCOMPARENEAR( set.y.at( 0 ), 1.292893, 0.00001 );
    QCOMPARE( set.x.at( 1 ), 1.0 );
    QCOMPARE( set.y.at( 1 ), 2.0 );
    QCOMPARE( set.x.at( 2 ), 2.0 );
    QCOMPARE( set.y.at( 2 ), 3.0 );
    QCOMPARE( set.x.at( 3 ), 8.0 );
    QCOMPARE( set.y.at( 3 ), 3.0 );
    QCOMPARE( set.x.at( 4 ), 9.0 );
    QCOMPARE( set.y.at( 4 ), 2.0 );
    QGSCOMPARENEAR( set.x.at( 5 ), 11.982541, 0.00001 );
    QGSCOMPARENEAR( set.y.at( 5 ), 1.676812, 0.00001 );
  }
}

void TestQgsLabelingEngine::curvedOverrun()
{
  // test a small line with curved labels allows overruns when specified
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setOverrunDistance( 0 );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190079.9 5000000.3, 190080 5000000, 190085 5000005, 190110 5000005)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190000, 5000000, 190200, 5000010 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_no_overrun", "label_curved_no_overrun", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setOverrunDistance( 11 );
  settings.maxCurvedCharAngleIn = 99;
  settings.maxCurvedCharAngleOut = 99;
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );
  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_overrun", "label_curved_overrun", img, QString(), 20, QSize( 0, 0 ), 2 );

  // too short for what's required...
  settings.lineSettings().setOverrunDistance( 3 );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );
  QgsMapRendererSequentialJob job3( mapSettings );
  job3.start();
  job3.waitForFinished();

  img = job3.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_no_overrun", "label_curved_no_overrun", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::parallelOverrun()
{
  // test a small line with curved labels allows overruns when specified
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Line;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setOverrunDistance( 0 );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190079.9 5000000.3, 190080 5000000, 190085 5000005, 190110 5000005)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190000, 5000000, 190200, 5000010 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_no_overrun", "label_curved_no_overrun", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setOverrunDistance( 10 );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );
  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_parallel_overrun", "label_parallel_overrun", img, QString(), 20, QSize( 0, 0 ), 2 );

  // too short for what's required...
  settings.lineSettings().setOverrunDistance( 3 );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );
  QgsMapRendererSequentialJob job3( mapSettings );
  job3.start();
  job3.waitForFinished();

  img = job3.renderedImage();
  QGSVERIFYIMAGECHECK( "label_curved_no_overrun", "label_curved_no_overrun", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testDataDefinedLabelAllParts()
{
  // testing the compatibility with the older boolean approach for LabelAllParts
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'X'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"MultiPolygon?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"MultiPoint (190030 5000000, 190080 5000000, 190084 5000000 )"_s ).buffer( 10, 5 ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  f.setAttributes( QgsAttributes() << 2 );
  f.setGeometry( QgsGeometry::fromWkt( u"MultiPoint (190030 5000060, 190080 5000060, 190084 5000060 )"_s ).buffer( 10, 5 ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  settings.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::LabelAllParts, QgsProperty::fromExpression( u"\"id\" = 2"_s ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190000, 5000000, 190200, 5000010 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_datadefined_label_all_parts", "label_datadefined_label_all_parts", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testDataDefinedMultipartBehavior()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'X'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"MultiPolygon?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"MultiPoint (190030 5000000, 190080 5000000, 190084 5000000 )"_s ).buffer( 10, 5 ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  f.setAttributes( QgsAttributes() << 2 );
  f.setGeometry( QgsGeometry::fromWkt( u"MultiPoint (190030 5000060, 190080 5000060, 190084 5000060 )"_s ).buffer( 10, 5 ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  settings.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::LabelAllParts, QgsProperty::fromExpression( u"case when \"id\" = 2 then 'LabelEveryPart' end"_s ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190000, 5000000, 190200, 5000010 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_datadefined_label_all_parts", "label_datadefined_label_all_parts", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testDataDefinedMultipartSplitLines()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  QFont font = format.font();
  font.setWordSpacing( 30 );
  format.setFont( font );
  settings.setFormat( format );

  settings.fieldName = u"'my test\nstring\nto label'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.maxCurvedCharAngleIn = 60;
  settings.maxCurvedCharAngleOut = 60;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"MultiLineString?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry(
    QgsGeometry::fromWkt(
      u"MultiLineString ((101.36043884425350825 17.97904740969172721, 101.67952775399869836 17.98606699778232354, 101.72629078387514312 17.9044468597669848, 101.89683830460103309 17.90883600811571696, 101.96285669972073151 17.93867929923298021),(101.81614915501030794 18.16234115921816183, 101.9188444363076087 18.11763185039755086, 102.03987816069370353 18.09834191277112581, 102.18383493894081937 18.07992678630736449, 102.226930280199511 18.08518845066139136),(101.19326078940432012 18.21607150851293255, 101.41057134000665485 18.23184304155954294, 101.86243591715063417 18.31190112945987636),(101.47529651789130867 18.50155118463337445, 101.59312916963286 18.45899630610079001, 101.72383605968596498 18.41101495157586143, 101.80427106894943279 18.42061230666118732, 101.91688008191826498 18.41293446592931815),(102.46430545659615063 18.38272202050648829, 102.68982768489939872 18.48810300438521992))"_s
    )
  );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  settings.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::LabelAllParts, QgsProperty::fromExpression( u"'SplitLabelTextLinesOverParts'"_s ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl2->setLabelsEnabled( true );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 0.1 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "multilinestring_on_parts_more_parts", "multilinestring_on_parts_more_parts", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testDataDefinedPlacementPositionPoint()
{
  QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl );
  mapSettings.setOutputDpi( 96 );

  // first render the map and labeling separately

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();

  QPainter p( &img );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  context.setPainter( &p );

  QgsPalLayerSettings settings;
  settings.fieldName = u"Class"_s;
  setDefaultLabelParams( settings );

  settings.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::PositionPoint, QgsProperty::fromExpression( u"translate($geometry, 1, 0.5)"_s ) );

  vl->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl->setLabelsEnabled( true );

  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( new QgsVectorLayerLabelProvider( vl, QString(), true, &settings ) );
  engine.run( context );

  p.end();

  QGSVERIFYIMAGECHECK( "label_datadefined_placement_position_point", "label_datadefined_placement_position_point", img, QString(), 20, QSize( 0, 0 ), 2 );

  vl->setLabeling( nullptr );
}

void TestQgsLabelingEngine::testDataDefinedLabelTabs()
{
  // test curved label rendering with tab characters
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 30 );
  format.setColor( QColor( 0, 0, 0 ) );
  format.setTabStopDistance( 28 );
  format.setTabStopDistanceUnit( Qgis::RenderUnit::Millimeters );
  settings.setFormat( format );
  settings.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::TabStopDistance, QgsProperty::fromExpression( u"48"_s ) );

  settings.fieldName = u"'test of\ttab\ttext'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Horizontal;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setLineAnchorPercent( 0.5 );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::MapOrientation );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190100 5000000, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "data_defined_tabs", "data_defined_tabs", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testVerticalOrientation()
{
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl );
  mapSettings.setOutputDpi( 96 );

  // first render the map and labeling separately

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();

  QPainter p( &img );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  context.setPainter( &p );

  QgsPalLayerSettings settings;
  settings.fieldName = u"Class"_s;
  setDefaultLabelParams( settings );
  QgsTextFormat format = settings.format();
  format.setOrientation( Qgis::TextOrientation::Vertical );
  settings.setFormat( format );

  vl->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl->setLabelsEnabled( true );

  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( new QgsVectorLayerLabelProvider( vl, QString(), true, &settings ) );
  //engine.setFlags( QgsLabelingEngine::RenderOutlineLabels | QgsLabelingEngine::DrawLabelRectOnly );
  engine.run( context );

  p.end();

  QGSVERIFYIMAGECHECK( "labeling_vertical", "labeling_vertical", img, QString(), 20, QSize( 0, 0 ), 2 );

  vl->setLabeling( nullptr );
}

void TestQgsLabelingEngine::testVerticalOrientationLetterLineSpacing()
{
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl );
  mapSettings.setOutputDpi( 96 );

  // first render the map and labeling separately

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();

  QPainter p( &img );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  context.setPainter( &p );

  QgsPalLayerSettings settings;
  settings.fieldName = u"\"Class\" || '\n' || \"Heading\""_s;
  settings.isExpression = true;
  setDefaultLabelParams( settings );
  QgsTextFormat format = settings.format();
  format.setOrientation( Qgis::TextOrientation::Vertical );
  format.setLineHeight( 1.5 );
  QFont font = format.font();
  font.setLetterSpacing( QFont::AbsoluteSpacing, 3.75 );
  format.setFont( font );
  settings.setFormat( format );

  vl->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl->setLabelsEnabled( true );

  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( new QgsVectorLayerLabelProvider( vl, QString(), true, &settings ) );
  //engine.setFlags( QgsLabelingEngine::RenderOutlineLabels | QgsLabelingEngine::DrawLabelRectOnly );
  engine.run( context );

  p.end();

  QGSVERIFYIMAGECHECK( "labeling_vertical_letter_line_spacing", "labeling_vertical_letter_line_spacing", img, QString(), 20, QSize( 0, 0 ), 2 );

  vl->setLabeling( nullptr );
}

void TestQgsLabelingEngine::testRotationBasedOrientationPoint()
{
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl );
  mapSettings.setOutputDpi( 96 );

  // first render the map and labeling separately

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();

  QPainter p( &img );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  context.setPainter( &p );

  QgsPalLayerSettings settings;
  settings.fieldName = u"Class"_s;
  setDefaultLabelParams( settings );
  settings.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::LabelRotation, QgsProperty::fromExpression( u"\"Heading\""_s ) );
  QgsTextFormat format = settings.format();
  format.setOrientation( Qgis::TextOrientation::RotationBased );
  settings.setFormat( format );

  vl->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl->setLabelsEnabled( true );

  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( new QgsVectorLayerLabelProvider( vl, QString(), true, &settings ) );
  //engine.setFlags( QgsLabelingEngine::RenderOutlineLabels | QgsLabelingEngine::DrawLabelRectOnly );
  engine.run( context );

  p.end();

  QGSVERIFYIMAGECHECK( "labeling_rotation_based_orientation_point", "labeling_rotation_based_orientation_point", img, QString(), 20, QSize( 0, 0 ), 2 );

  vl->setLabeling( nullptr );
}

void TestQgsLabelingEngine::testRotationBasedOrientationPointHtmlLabel()
{
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl );
  mapSettings.setOutputDpi( 96 );

  // first render the map and labeling separately

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();

  QPainter p( &img );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  context.setPainter( &p );

  QgsPalLayerSettings settings;
  settings.fieldName = u"'<span style=\"font-size: 12.3pt\">' || \"Class\" || '</span>'"_s;
  settings.isExpression = true;
  setDefaultLabelParams( settings );
  settings.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::LabelRotation, QgsProperty::fromExpression( u"\"Heading\""_s ) );
  QgsTextFormat format = settings.format();
  format.setSize( 26 );
  format.setOrientation( Qgis::TextOrientation::RotationBased );
  format.setAllowHtmlFormatting( true );
  settings.setFormat( format );

  vl->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl->setLabelsEnabled( true );

  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( new QgsVectorLayerLabelProvider( vl, QString(), true, &settings ) );
  engine.run( context );

  p.end();

  QGSVERIFYIMAGECHECK( "labeling_rotation_based_orientation_point", "labeling_rotation_based_orientation_point", img, QString(), 20, QSize( 0, 0 ), 2 );

  vl->setLabeling( nullptr );
}

void TestQgsLabelingEngine::testRotationBasedOrientationLine()
{
  const QString filename = QStringLiteral( TEST_DATA_DIR ) + "/lines.shp";
  QgsVectorLayer *vl2 = new QgsVectorLayer( filename, u"lines"_s, u"ogr"_s );
  QVERIFY( vl2->isValid() );
  QgsProject::instance()->addMapLayer( vl2 );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl2->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2 );
  mapSettings.setOutputDpi( 96 );

  // first render the map and labeling separately

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();

  QPainter p( &img );
  QgsRenderContext context = QgsRenderContext::fromMapSettings( mapSettings );
  context.setPainter( &p );

  QgsPalLayerSettings settings;
  settings.fieldName = u"'1234'"_s;
  settings.isExpression = true;
  setDefaultLabelParams( settings );
  settings.placement = Qgis::LabelPlacement::Line;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  QgsTextFormat format = settings.format();
  format.setOrientation( Qgis::TextOrientation::RotationBased );
  settings.setFormat( format );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  QgsDefaultLabelingEngine engine( mapSettings );

  engine.addProvider( new QgsVectorLayerLabelProvider( vl2, QString(), true, &settings ) );
  //engine.setFlags( QgsLabelingEngine::RenderOutlineLabels | QgsLabelingEngine::DrawLabelRectOnly );
  engine.run( context );

  p.end();

  QGSVERIFYIMAGECHECK( "labeling_rotation_based_orientation_line", "labeling_rotation_based_orientation_line", img, QString(), 20, QSize( 0, 0 ), 2 );

  vl2->setLabeling( nullptr );
  QgsProject::instance()->removeMapLayer( vl2 );
}

void TestQgsLabelingEngine::testHorizontalRotation_data()
{
  QTest::addColumn<Qgis::TextAnchorPoint>( "textAnchor" );
  QTest::addColumn<double>( "angle" );
  QTest::addColumn<QString>( "referenceImage" );

  QTest::newRow( "center 45 degrees" ) << Qgis::TextAnchorPoint::CenterOfText << 45.0 << "horizontal_angle_center_45";
  QTest::newRow( "center -45 degrees" ) << Qgis::TextAnchorPoint::CenterOfText << -45.0 << "horizontal_angle_center_neg45";
  QTest::newRow( "end 45 degrees" ) << Qgis::TextAnchorPoint::EndOfText << 45.0 << "horizontal_angle_end_45";
  QTest::newRow( "start 45 degrees" ) << Qgis::TextAnchorPoint::StartOfText << 45.0 << "horizontal_angle_start_45";
}

void TestQgsLabelingEngine::testHorizontalRotation()
{
  QFETCH( Qgis::TextAnchorPoint, textAnchor );
  QFETCH( double, angle );
  QFETCH( QString, referenceImage );

  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Horizontal;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setAnchorTextPoint( textAnchor );
  settings.angleOffset = angle;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 10 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  // engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( referenceImage, referenceImage, img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testMapUnitLetterSpacing()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 50 );
  format.setSizeUnit( Qgis::RenderUnit::MapUnits );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Line;
  QFont font = format.font();
  font.setLetterSpacing( QFont::AbsoluteSpacing, 30 );
  format.setFont( font );
  settings.setFormat( format );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190020 5000000, 190180 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190000, 5000000, 190200, 5000010 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_letter_spacing_map_units", "label_letter_spacing_map_units", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testMapUnitWordSpacing()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 50 );
  format.setSizeUnit( Qgis::RenderUnit::MapUnits );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'X X'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Line;
  QFont font = format.font();
  font.setWordSpacing( 30 );
  format.setFont( font );
  settings.setFormat( format );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190020 5000000, 190180 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190000, 5000000, 190200, 5000010 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_word_spacing_map_units", "label_word_spacing_map_units", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLineHeightAbsolute()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 26 );
  format.setSizeUnit( Qgis::RenderUnit::Points );
  format.setColor( QColor( 0, 0, 0 ) );
  format.setLineHeight( 20 );
  format.setLineHeightUnit( Qgis::RenderUnit::Points );
  settings.setFormat( format );

  settings.fieldName = u"'X\nX\nX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Horizontal;
  settings.setFormat( format );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190020 5000000, 190180 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190000, 5000000, 190200, 5000010 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_absolute_line_spacing", "label_absolute_line_spacing", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLineHeightDataDefined()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 26 );
  format.setSizeUnit( Qgis::RenderUnit::Points );
  format.setColor( QColor( 0, 0, 0 ) );
  // To be overwritten below
  format.setLineHeight( 0.85 );
  format.setLineHeightUnit( Qgis::RenderUnit::Percentage );
  settings.setFormat( format );

  settings.fieldName = u"'X\nX\nX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Horizontal;
  settings.setFormat( format );
  settings.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::MultiLineHeight, QgsProperty::fromExpression( u"0.65"_s ) );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsNullSymbolRenderer() );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190020 5000000, 190180 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 190000, 5000000, 190200, 5000010 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_datadefined_line_spacing", "label_datadefined_line_spacing", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testReferencedFields()
{
  QgsPalLayerSettings settings;
  settings.fieldName = u"hello+world"_s;
  settings.isExpression = false;

  QCOMPARE( settings.referencedFields( QgsRenderContext() ), QSet<QString>() << u"hello+world"_s );

  settings.isExpression = true;

  QCOMPARE( settings.referencedFields( QgsRenderContext() ), QSet<QString>() << u"hello"_s << u"world"_s );

  settings.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::Size, QgsProperty::fromField( u"my_dd_size"_s ) );

  QCOMPARE( settings.referencedFields( QgsRenderContext() ), QSet<QString>() << u"hello"_s << u"world"_s << u"my_dd_size"_s );
}

void TestQgsLabelingEngine::testClipping()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 12 );
  format.setSizeUnit( Qgis::RenderUnit::Points );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"Name"_s;
  settings.placement = Qgis::LabelPlacement::Line;

  const QString filename = QStringLiteral( TEST_DATA_DIR ) + "/lines.shp";
  auto vl2 = std::make_unique<QgsVectorLayer>( filename, u"lines"_s, u"ogr"_s );

  QVariantMap props;
  props.insert( u"outline_color"_s, u"#487bb6"_s );
  props.insert( u"outline_width"_s, u"1"_s );
  std::unique_ptr<QgsLineSymbol> symbol( QgsLineSymbol::createSimple( props ) );
  vl2->setRenderer( new QgsSingleSymbolRenderer( symbol.release() ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( -117.543, 49.438, -82.323, 21.839 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsMapClippingRegion region1( QgsGeometry::fromWkt( "Polygon ((-92 45, -99 36, -94 29, -82 29, -81 45, -92 45))" ) );
  region1.setFeatureClip( QgsMapClippingRegion::FeatureClippingType::ClipToIntersection );
  mapSettings.addClippingRegion( region1 );

  QgsMapClippingRegion region2( QgsGeometry::fromWkt( "Polygon ((-85 36, -85 46, -107 47, -108 28, -85 28, -85 36))" ) );
  region2.setFeatureClip( QgsMapClippingRegion::FeatureClippingType::ClipPainterOnly );
  mapSettings.addClippingRegion( region2 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  //engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "label_feature_clipping", "label_feature_clipping", img, QString(), 20, QSize( 0, 0 ), 2 );

  // also check with symbol levels
  vl2->renderer()->setUsingSymbolLevels( true );
  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "label_feature_clipping", "label_feature_clipping", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLineAnchorParallel()
{
  // test line label anchor with parallel labels
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Line;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setLineAnchorPercent( 0.0 );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 10 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  // engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_anchor_start", "parallel_anchor_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setLineAnchorPercent( 1.0 );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_anchor_end", "parallel_anchor_end", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLineAnchorParallelConstraints()
{
  // test line label anchor with parallel labels
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Line;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setLineAnchorPercent( 0.0 );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::HintOnly );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000000, 190010 5000010, 190190 5000010, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 10 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  // engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_hint_anchor_start", "parallel_hint_anchor_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setLineAnchorPercent( 1.0 );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_hint_anchor_end", "parallel_hint_anchor_end", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setLineAnchorPercent( 0.0 );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job3( mapSettings );
  job3.start();
  job3.waitForFinished();

  img = job3.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_strict_anchor_start", "parallel_strict_anchor_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setLineAnchorPercent( 1.0 );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job4( mapSettings );
  job4.start();
  job4.waitForFinished();

  img = job4.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_strict_anchor_end", "parallel_strict_anchor_end", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.fieldName = u"'XXXXX'"_s;
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setLineAnchorPercent( 0.20 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job5( mapSettings );
  job5.start();
  job5.waitForFinished();

  img = job5.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_strict_anchor_20_center", "parallel_strict_anchor_20_center", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::StartOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job6( mapSettings );
  job6.start();
  job6.waitForFinished();

  img = job6.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_strict_anchor_20_start", "parallel_strict_anchor_20_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::EndOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job7( mapSettings );
  job7.start();
  job7.waitForFinished();

  img = job7.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_strict_anchor_20_end", "parallel_strict_anchor_20_end", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::FollowPlacement );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job8( mapSettings );
  job8.start();
  job8.waitForFinished();

  img = job8.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_strict_anchor_20_start", "parallel_strict_anchor_20_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setLineAnchorPercent( 0.40 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job9( mapSettings );
  job9.start();
  job9.waitForFinished();

  img = job9.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_strict_anchor_40_center", "parallel_strict_anchor_40_center", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::StartOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job10( mapSettings );
  job10.start();
  job10.waitForFinished();

  img = job10.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_strict_anchor_40_start", "parallel_strict_anchor_40_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::EndOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job11( mapSettings );
  job11.start();
  job11.waitForFinished();

  img = job11.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_strict_anchor_40_end", "parallel_strict_anchor_40_end", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::FollowPlacement );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job12( mapSettings );
  job12.start();
  job12.waitForFinished();

  img = job12.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_strict_anchor_40_center", "parallel_strict_anchor_40_center", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setLineAnchorPercent( 0.80 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job13( mapSettings );
  job13.start();
  job13.waitForFinished();

  img = job13.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_strict_anchor_80_center", "parallel_strict_anchor_80_center", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::StartOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job14( mapSettings );
  job14.start();
  job14.waitForFinished();

  img = job14.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_strict_anchor_80_start", "parallel_strict_anchor_80_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::EndOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job15( mapSettings );
  job15.start();
  job15.waitForFinished();

  img = job15.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_strict_anchor_80_end", "parallel_strict_anchor_80_end", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::FollowPlacement );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job16( mapSettings );
  job16.start();
  job16.waitForFinished();

  img = job16.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_strict_anchor_80_end", "parallel_strict_anchor_80_end", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLineAnchorDataDefinedType()
{
  // test data defined line anchor types
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Line;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setLineAnchorPercent( 0.0 );
  // override hint by strict!
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::HintOnly );
  settings.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::LineAnchorType, QgsProperty::fromExpression( u"'strict'"_s ) );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000000, 190010 5000010, 190190 5000010, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 10 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  // engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_strict_anchor_start", "parallel_strict_anchor_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  // override strict by hint
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.dataDefinedProperties().setProperty( QgsPalLayerSettings::Property::LineAnchorType, QgsProperty::fromExpression( u"'hi' || 'nt'"_s ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job3( mapSettings );
  job3.start();
  job3.waitForFinished();

  img = job3.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_hint_anchor_start", "parallel_hint_anchor_start", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLineAnchorCurved()
{
  // test line label anchor with curved labels
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setLineAnchorPercent( 0.0 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 10 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  // engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_anchor_start", "curved_anchor_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setLineAnchorPercent( 1.0 );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_anchor_end", "curved_anchor_end", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setLineAnchorPercent( 0.3 );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job3( mapSettings );
  job3.start();
  job3.waitForFinished();

  img = job3.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_anchor_30_above", "curved_anchor_30_above", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::BelowLine );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job4( mapSettings );
  job4.start();
  job4.waitForFinished();

  img = job4.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_anchor_30_below", "curved_anchor_30_below", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::OnLine );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job5( mapSettings );
  job5.start();
  job5.waitForFinished();

  img = job5.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_anchor_30_on_line", "curved_anchor_30_on_line", img, QString(), 20, QSize( 0, 0 ), 2 );
}


void TestQgsLabelingEngine::testLineAnchorCurvedStrictOnLine()
{
  // test line label anchor with curved labels, strict mode, on-line placement
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::OnLine );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setLineAnchorPercent( 0.0 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::StartOfText );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 10 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  // engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_anchor_start_on_line", "curved_anchor_start_on_line", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setLineAnchorPercent( 1.0 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::EndOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_anchor_end_on_line", "curved_anchor_end_on_line", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLineAnchorCurvedConstraints()
{
  // test line label anchor with parallel labels
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setLineAnchorPercent( 0.0 );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::HintOnly );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000000, 190010 5000010, 190190 5000010, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 10 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  // engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_hint_anchor_start", "curved_hint_anchor_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setLineAnchorPercent( 1.0 );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_hint_anchor_end", "curved_hint_anchor_end", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setLineAnchorPercent( 0.0 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::StartOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job3( mapSettings );
  job3.start();
  job3.waitForFinished();

  img = job3.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_strict_anchor_start", "curved_strict_anchor_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setLineAnchorPercent( 1.0 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::EndOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job4( mapSettings );
  job4.start();
  job4.waitForFinished();

  img = job4.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_strict_anchor_end", "curved_strict_anchor_end", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.fieldName = u"'XXXXX'"_s;
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setLineAnchorPercent( 0.20 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job5( mapSettings );
  job5.start();
  job5.waitForFinished();

  img = job5.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_strict_anchor_20_center", "curved_strict_anchor_20_center", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::StartOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job6( mapSettings );
  job6.start();
  job6.waitForFinished();

  img = job6.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_strict_anchor_20_start", "curved_strict_anchor_20_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::EndOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job7( mapSettings );
  job7.start();
  job7.waitForFinished();

  img = job7.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_strict_anchor_20_end", "curved_strict_anchor_20_end", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::FollowPlacement );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job8( mapSettings );
  job8.start();
  job8.waitForFinished();

  img = job8.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_strict_anchor_20_start", "curved_strict_anchor_20_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setLineAnchorPercent( 0.40 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job9( mapSettings );
  job9.start();
  job9.waitForFinished();

  img = job9.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_strict_anchor_40_center", "curved_strict_anchor_40_center", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::StartOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job10( mapSettings );
  job10.start();
  job10.waitForFinished();

  img = job10.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_strict_anchor_40_start", "curved_strict_anchor_40_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::EndOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job11( mapSettings );
  job11.start();
  job11.waitForFinished();

  img = job11.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_strict_anchor_40_end", "curved_strict_anchor_40_end", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::FollowPlacement );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job12( mapSettings );
  job12.start();
  job12.waitForFinished();

  img = job12.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_strict_anchor_40_center", "curved_strict_anchor_40_center", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setLineAnchorPercent( 0.80 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job13( mapSettings );
  job13.start();
  job13.waitForFinished();

  img = job13.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_strict_anchor_80_center", "curved_strict_anchor_80_center", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::StartOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job14( mapSettings );
  job14.start();
  job14.waitForFinished();

  img = job14.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_strict_anchor_80_start", "curved_strict_anchor_80_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::EndOfText );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job15( mapSettings );
  job15.start();
  job15.waitForFinished();

  img = job15.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_strict_anchor_80_end", "curved_strict_anchor_80_end", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::FollowPlacement );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job16( mapSettings );
  job16.start();
  job16.waitForFinished();

  img = job16.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_strict_anchor_80_end", "curved_strict_anchor_80_end", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLineAnchorCurvedOverrun()
{
  // strict anchor type should imply sufficient overrun to fit label in, regardless of where it's placed
  // test line label anchor with parallel labels
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );

  settings.lineSettings().setLineAnchorPercent( 0.0 );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::EndOfText );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000000, 190010 5000010, 190190 5000010, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 100 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  // engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_strict_anchor_overrun_start", "curved_strict_anchor_overrun_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setLineAnchorPercent( 1.0 );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::StartOfText );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_strict_anchor_overrun_end", "curved_strict_anchor_overrun_end", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLineAnchorCurvedStrictAllUpsideDown()
{
  // test curved labels with strict placement, when no upright candidates can be generated
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine | Qgis::LabelLinePlacementFlag::MapOrientation );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.upsidedownLabels = Qgis::UpsideDownLabelHandling::FlipUpsideDownLabels;

  settings.lineSettings().setLineAnchorPercent( 0.5 );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::StartOfText );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry(
    QgsGeometry::fromWkt( u"LineString (190088.74697824331815355 4999955.67284447979182005, 190121.74456083800760098 5000011.17647058796137571, 190090.26994359385571443 5000072.94117647036910057)"_s )
  );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 100 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  // engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_strict_anchor_all_upside_down", "curved_strict_anchor_all_upside_down", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLineAnchorHorizontal()
{
  // test line label anchor with horizontal labels
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Horizontal;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setLineAnchorPercent( 0.0 );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 10 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  // engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "horizontal_anchor_start", "horizontal_anchor_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setLineAnchorPercent( 1.0 );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "horizontal_anchor_end", "horizontal_anchor_end", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLineAnchorHorizontalConstraints()
{
  // test line label anchor with parallel labels
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"l"_s;
  settings.isExpression = false;
  settings.placement = Qgis::LabelPlacement::Horizontal;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setLineAnchorPercent( 0.0 );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::HintOnly );
  settings.lineSettings().setAnchorTextPoint( Qgis::TextAnchorPoint::CenterOfText );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=l:string"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << QVariant() );

  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190030 5000000, 190030 5000010)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190170 5000000, 190170 5000010)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  f.setAttributes( QgsAttributes() << u"XXXXXXXX"_s );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190020 5000000, 190030 5000010, 190170 5000010, 190190 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 40 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  // engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "horizontal_hint_anchor_start", "horizontal_hint_anchor_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setLineAnchorPercent( 1.0 );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "horizontal_hint_anchor_end", "horizontal_hint_anchor_end", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setLineAnchorPercent( 0.0 );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job3( mapSettings );
  job3.start();
  job3.waitForFinished();

  img = job3.renderedImage();
  QGSVERIFYIMAGECHECK( "horizontal_strict_anchor_start", "horizontal_strict_anchor_start", img, QString(), 20, QSize( 0, 0 ), 2 );

  settings.lineSettings().setLineAnchorPercent( 1.0 );
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  QgsMapRendererSequentialJob job4( mapSettings );
  job4.start();
  job4.waitForFinished();

  img = job4.renderedImage();
  QGSVERIFYIMAGECHECK( "horizontal_strict_anchor_end", "horizontal_strict_anchor_end", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLineAnchorClipping()
{
  // test line label anchor with no clipping
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'x'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Horizontal;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setLineAnchorPercent( 0.5 );
  settings.lineSettings().setAnchorType( QgsLabelLineSettings::AnchorType::Strict );
  settings.lineSettings().setAnchorClipping( QgsLabelLineSettings::AnchorClipping::UseEntireLine );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=l:string"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#ff0000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (189950 5000000, 190100 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 189999, 4999999, 190101, 5000001 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  // engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "line_anchor_no_clipping", "line_anchor_no_clipping", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testShowAllLabelsWhenALabelHasNoCandidates()
{
  // test that showing all labels when a label has no candidate placements doesn't
  // result in a crash
  // refs https://github.com/qgis/QGIS/issues/38093

  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'xxxxxxxxxxxxxx'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Line;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::OnLine );
  settings.obstacleSettings().setFactor( 10 );
  settings.lineSettings().setOverrunDistance( 50 );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:23700&field=l:string"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << QVariant() );

  f.setGeometry( QgsGeometry::fromWkt( u"LineString (-2446233 -5204828, -2342845 -5203825)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  f.setGeometry( QgsGeometry::fromWkt( u"LineString (-2439207 -5198806, -2331302 -5197802)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( -3328044.9, -5963176., -1127782.7, -4276844.3 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelRectOnly, true );
  engineSettings.setFlag( Qgis::LabelingFlag::UseAllLabels, true );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawUnplacedLabels, true );
  // engineSettings.setFlag( Qgis::LabelingFlag::DrawCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "show_all_labels_when_no_candidates", "show_all_labels_when_no_candidates", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testSymbologyScalingFactor()
{
  // test rendering labels with a layer with a reference scale set (with callout)
  auto vl = std::make_unique<QgsVectorLayer>( QStringLiteral( TEST_DATA_DIR ) + "/points.shp", u"points"_s, u"ogr"_s );
  QVERIFY( vl->isValid() );
  auto marker = qgis::unique_ptr_static_cast<QgsMarkerSymbol>( QgsSymbol::defaultSymbol( Qgis::GeometryType::Point ) );
  marker->setColor( QColor( 255, 0, 0 ) );
  marker->setSize( 3 );
  static_cast<QgsSimpleMarkerSymbolLayer *>( marker->symbolLayer( 0 ) )->setStrokeStyle( Qt::NoPen );

  vl->setRenderer( new QgsSingleSymbolRenderer( marker.release() ) );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl.get() );
  mapSettings.setOutputDpi( 96 );

  QgsPalLayerSettings settings;
  settings.fieldName = u"Class"_s;
  settings.placement = Qgis::LabelPlacement::AroundPoint;
  settings.dist = 7;

  QgsTextFormat format;
  format.setFont( QgsFontUtils::getStandardTestFont( u"Bold"_s ).family() );
  format.setSize( 12 );
  format.setNamedStyle( u"Bold"_s );
  format.setColor( QColor( 200, 0, 200 ) );

  format.buffer().setEnabled( true );
  format.buffer().setSize( 3 );
  format.buffer().setColor( QColor( 200, 255, 200 ) );

  settings.setFormat( format );

  QgsBalloonCallout *callout = new QgsBalloonCallout();
  callout->setEnabled( true );
  callout->setFillSymbol( QgsFillSymbol::createSimple( QVariantMap( { { "color", "#ffcccc" }, { "outline-width", "1" } } ) ).release() );
  callout->setMargins( QgsMargins( 2, 2, 2, 2 ) );

  settings.setCallout( callout );

  vl->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl->setLabelsEnabled( true );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "labeling_reference_scale_not_set", "labeling_reference_scale_not_set", img, QString(), 20, QSize( 0, 0 ), 2 );

  // with reference scale set
  vl->renderer()->setReferenceScale( mapSettings.scale() * 2 );
  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "labeling_reference_scale_set", "labeling_reference_scale_set", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testSymbologyScalingFactor2()
{
  // test rendering labels with a layer with a reference scale set (with label background)
  auto vl = std::make_unique<QgsVectorLayer>( QStringLiteral( TEST_DATA_DIR ) + "/points.shp", u"points"_s, u"ogr"_s );
  QVERIFY( vl->isValid() );
  auto marker = qgis::unique_ptr_static_cast<QgsMarkerSymbol>( QgsSymbol::defaultSymbol( Qgis::GeometryType::Point ) );
  marker->setColor( QColor( 255, 0, 0 ) );
  marker->setSize( 3 );
  static_cast<QgsSimpleMarkerSymbolLayer *>( marker->symbolLayer( 0 ) )->setStrokeStyle( Qt::NoPen );

  vl->setRenderer( new QgsSingleSymbolRenderer( marker.release() ) );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setOutputSize( size );
  mapSettings.setExtent( vl->extent() );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl.get() );
  mapSettings.setOutputDpi( 96 );

  QgsPalLayerSettings settings;
  settings.fieldName = u"Class"_s;
  settings.placement = Qgis::LabelPlacement::AroundPoint;
  settings.dist = 7;

  QgsTextFormat format;
  format.setFont( QgsFontUtils::getStandardTestFont( u"Bold"_s ).family() );
  format.setSize( 12 );
  format.setNamedStyle( u"Bold"_s );
  format.setColor( QColor( 200, 0, 200 ) );

  format.buffer().setEnabled( true );
  format.buffer().setSize( 3 );
  format.buffer().setColor( QColor( 200, 255, 200 ) );

  format.background().setEnabled( true );
  format.background().setFillSymbol( QgsFillSymbol::createSimple( QVariantMap( { { "color", "#ffcccc" }, { "outline-width", "1" } } ) ).release() );
  format.background().setSize( QSizeF( 2, 3 ) );

  settings.setFormat( format );

  vl->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl->setLabelsEnabled( true );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "labeling_reference_scale2_not_set", "labeling_reference_scale2_not_set", img, QString(), 20, QSize( 0, 0 ), 2 );

  // with reference scale set
  vl->renderer()->setReferenceScale( mapSettings.scale() * 2 );
  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "labeling_reference_scale2_set", "labeling_reference_scale2_set", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLineDirectionSymbolRight()
{
  // test line label parallel labels with direction symbols
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Line;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setAddDirectionSymbol( true );
  settings.lineSettings().setDirectionSymbolPlacement( QgsLabelLineSettings::DirectionSymbolPlacement::SymbolLeftRight );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 10 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelMetrics, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_direction_symbol_right", "parallel_direction_symbol_right", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLineDirectionSymbolLeft()
{
  // test line label parallel labels with direction symbols
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Line;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setAddDirectionSymbol( true );
  settings.lineSettings().setDirectionSymbolPlacement( QgsLabelLineSettings::DirectionSymbolPlacement::SymbolLeftRight );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190200 5000000, 190000 5000010)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 10 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelMetrics, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_direction_symbol_left", "parallel_direction_symbol_left", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLineDirectionSymbolAbove()
{
  // test line label parallel labels with direction symbols
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Line;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setAddDirectionSymbol( true );
  settings.lineSettings().setDirectionSymbolPlacement( QgsLabelLineSettings::DirectionSymbolPlacement::SymbolAbove );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 10 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelMetrics, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_direction_symbol_above", "parallel_direction_symbol_above", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testLineDirectionSymbolBelow()
{
  // test line label parallel labels with direction symbols
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'XXXXXXXX'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Line;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.lineSettings().setAddDirectionSymbol( true );
  settings.lineSettings().setDirectionSymbolPlacement( QgsLabelLineSettings::DirectionSymbolPlacement::SymbolBelow );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) ); // TODO: this should not be necessary!
  vl2->setLabelsEnabled( true );

  // make a fake render context
  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 10 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  engineSettings.setFlag( Qgis::LabelingFlag::DrawLabelMetrics, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "parallel_direction_symbol_below", "parallel_direction_symbol_below", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelCharactersAtVertices()
{
  // test line curved labels, characters at vertices
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'Chars at vertices'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.lineSettings().setCurvedLabelMode( Qgis::CurvedLabelMode::PlaceCharactersAtVertices );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:32613&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (607476 4824011, 608595 4824472, 609187 4825302, 610143 4825284, 610567 4825218, 610931 4825037, 611737 4825162, 612171 4825671)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl2->setLabelsEnabled( true );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 1000 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_chars_at_vertices_long_string", "curved_chars_at_vertices_long_string", img, QString(), 20, QSize( 0, 0 ), 2 );

  // try with a short string, less than geometry vertex count
  settings.fieldName = u"'Chars'"_s;
  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );

  QgsMapRendererSequentialJob job2( mapSettings );
  job2.start();
  job2.waitForFinished();

  img = job2.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_chars_at_vertices_short_string", "curved_chars_at_vertices_short_string", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelCharactersAtVerticesShowPartial()
{
  // test line curved labels, characters at vertices
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'Chars at vertices'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.lineSettings().setCurvedLabelMode( Qgis::CurvedLabelMode::PlaceCharactersAtVertices );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:32613&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  // some vertices fall outside the rendered map area. For this curved mode we should NOT ever trim the line to the visible portion, or vertices
  // will get out-of-sync with their corresponding characters
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (507476 4824011, 608595 4824472, 609187 4825302, 610143 4825284, 610567 4825218, 610931 4825037, 611737 4825162, 712171 4825671)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl2->setLabelsEnabled( true );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( QgsRectangle( 607476, 4824011, 612171, 4825671 ).buffered( -2000 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, true );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_chars_at_vertices_no_clip_geometry", "curved_chars_at_vertices_no_clip_geometry", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedLabelCharactersAtVerticesNoSimplification()
{
  // test line curved labels, characters at vertices
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'Chars at vertices'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.lineSettings().setCurvedLabelMode( Qgis::CurvedLabelMode::PlaceCharactersAtVertices );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:32613&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry(
    QgsGeometry::fromWkt(
      u"LineString (607476 4824011, 608021 4824235, 608595 4824472, 608888 4824882, 609187 4825302, 609411 4825300, 609814 4825288, 610143 4825284, 610567 4825218, 610931 4825037, 611737 4825162, 612171 4825671)"_s
    )
  );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl2->setLabelsEnabled( true );

  QgsVectorSimplifyMethod simplifyMethod;
  simplifyMethod.setSimplifyAlgorithm( Qgis::VectorSimplificationAlgorithm::Distance );
  simplifyMethod.setTolerance( 2000 );
  simplifyMethod.setThreshold( 2000 );
  simplifyMethod.setForceLocalOptimization( true );
  simplifyMethod.setMaximumScale( 0 );
  vl2->setSimplifyMethod( simplifyMethod );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );
  mapSettings.setFlag( Qgis::MapSettingsFlag::UseRenderingOptimization, true );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 1000 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_chars_at_vertices_no_simplify", "curved_chars_at_vertices_no_simplify", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedStretchCharacterSpacingPositive()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'my test string'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.lineSettings().setCurvedLabelMode( Qgis::CurvedLabelMode::StretchCharacterSpacingToFitLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.maxCurvedCharAngleIn = 60;
  settings.maxCurvedCharAngleOut = 60;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry(
    QgsGeometry::fromWkt(
      u"LineString (190000 5000010, 190035.62814070351305418 5000016.93781406991183758, 190060.29522613066365011 5000004.67022613063454628, 190071.24371859297389165 4999986.59861809015274048, 190117.14824120604316704 4999979.21168341673910618, 190165.69095477386144921 4999985.14761306531727314, 190200 5000000)"_s
    )
  );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl2->setLabelsEnabled( true );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 20 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_expand_character_spacing", "curved_expand_character_spacing", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedStretchCharacterSpacingNegative()
{
  // test line label anchor with curved labels
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'this is a very very long string to fit in here so squash it'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.lineSettings().setCurvedLabelMode( Qgis::CurvedLabelMode::StretchCharacterSpacingToFitLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.maxCurvedCharAngleIn = 60;
  settings.maxCurvedCharAngleOut = 60;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry(
    QgsGeometry::fromWkt(
      u"LineString (190000 5000010, 190035.62814070351305418 5000016.93781406991183758, 190060.29522613066365011 5000004.67022613063454628, 190071.24371859297389165 4999986.59861809015274048, 190117.14824120604316704 4999979.21168341673910618, 190165.69095477386144921 4999985.14761306531727314, 190200 5000000)"_s
    )
  );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl2->setLabelsEnabled( true );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 20 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_contract_character_spacing", "curved_contract_character_spacing", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedStretchWordSpacingPositive()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  settings.setFormat( format );

  settings.fieldName = u"'my test string'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.lineSettings().setCurvedLabelMode( Qgis::CurvedLabelMode::StretchWordSpacingToFitLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.maxCurvedCharAngleIn = 60;
  settings.maxCurvedCharAngleOut = 60;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry(
    QgsGeometry::fromWkt(
      u"LineString (190000 5000010, 190035.62814070351305418 5000016.93781406991183758, 190060.29522613066365011 5000004.67022613063454628, 190071.24371859297389165 4999986.59861809015274048, 190117.14824120604316704 4999979.21168341673910618, 190165.69095477386144921 4999985.14761306531727314, 190200 5000000)"_s
    )
  );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl2->setLabelsEnabled( true );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 20 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_expand_word_spacing", "curved_expand_word_spacing", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedStretchWordSpacingNegative()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  QFont font = format.font();
  font.setWordSpacing( 30 );
  format.setFont( font );
  settings.setFormat( format );

  settings.fieldName = u"'my test string to contract space'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.lineSettings().setPlacementFlags( Qgis::LabelLinePlacementFlag::AboveLine );
  settings.lineSettings().setCurvedLabelMode( Qgis::CurvedLabelMode::StretchWordSpacingToFitLine );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::LabelLargestPartOnly );
  settings.maxCurvedCharAngleIn = 60;
  settings.maxCurvedCharAngleOut = 60;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry(
    QgsGeometry::fromWkt(
      u"LineString (190000 5000010, 190035.62814070351305418 5000016.93781406991183758, 190060.29522613066365011 5000004.67022613063454628, 190071.24371859297389165 4999986.59861809015274048, 190117.14824120604316704 4999979.21168341673910618, 190165.69095477386144921 4999985.14761306531727314, 190200 5000000)"_s
    )
  );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl2->setLabelsEnabled( true );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 20 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_contract_word_spacing", "curved_contract_word_spacing", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testMultiLineStringLinesOnPartsMorePartsThanLines()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  QFont font = format.font();
  font.setWordSpacing( 30 );
  format.setFont( font );
  settings.setFormat( format );

  settings.fieldName = u"'my test\nstring\nto label'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::SplitLabelTextLinesOverParts );
  settings.maxCurvedCharAngleIn = 60;
  settings.maxCurvedCharAngleOut = 60;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"MultiLineString?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry(
    QgsGeometry::fromWkt(
      u"MultiLineString ((101.36043884425350825 17.97904740969172721, 101.67952775399869836 17.98606699778232354, 101.72629078387514312 17.9044468597669848, 101.89683830460103309 17.90883600811571696, 101.96285669972073151 17.93867929923298021),(101.81614915501030794 18.16234115921816183, 101.9188444363076087 18.11763185039755086, 102.03987816069370353 18.09834191277112581, 102.18383493894081937 18.07992678630736449, 102.226930280199511 18.08518845066139136),(101.19326078940432012 18.21607150851293255, 101.41057134000665485 18.23184304155954294, 101.86243591715063417 18.31190112945987636),(101.47529651789130867 18.50155118463337445, 101.59312916963286 18.45899630610079001, 101.72383605968596498 18.41101495157586143, 101.80427106894943279 18.42061230666118732, 101.91688008191826498 18.41293446592931815),(102.46430545659615063 18.38272202050648829, 102.68982768489939872 18.48810300438521992))"_s
    )
  );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl2->setLabelsEnabled( true );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 0.1 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "multilinestring_on_parts_more_parts", "multilinestring_on_parts_more_parts", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testMultiLineStringLinesOnPartsLessPartsThanLines()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  QFont font = format.font();
  font.setWordSpacing( 30 );
  format.setFont( font );
  settings.setFormat( format );

  settings.fieldName = u"'my test\nstring\nto label'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::SplitLabelTextLinesOverParts );
  settings.maxCurvedCharAngleIn = 60;
  settings.maxCurvedCharAngleOut = 60;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"MultiLineString?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry(
    QgsGeometry::fromWkt(
      u"MultiLineString ((101.36043884425350825 17.97904740969172721, 101.67952775399869836 17.98606699778232354, 101.72629078387514312 17.9044468597669848, 101.89683830460103309 17.90883600811571696, 101.96285669972073151 17.93867929923298021),(101.81614915501030794 18.16234115921816183, 101.9188444363076087 18.11763185039755086, 102.03987816069370353 18.09834191277112581, 102.18383493894081937 18.07992678630736449, 102.226930280199511 18.08518845066139136))"_s
    )
  );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl2->setLabelsEnabled( true );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 0.1 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "multilinestring_on_parts_less_parts", "multilinestring_on_parts_less_parts", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testMultiPolygonLinesOnPartsMorePartsThanLines()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  QFont font = format.font();
  format.setFont( font );
  settings.setFormat( format );

  settings.fieldName = u"'my test\nstring\nto label'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Horizontal;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::SplitLabelTextLinesOverParts );
  settings.maxCurvedCharAngleIn = 60;
  settings.maxCurvedCharAngleOut = 60;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"MultiPolygon?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsFillSymbol::createSimple( { { u"color"_s, u"#f0f000"_s }, { u"outline_color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry(
    QgsGeometry::fromWkt(
      u"MultiPolygon (((101.51490506884536558 18.12538079280190573, 101.40151967537335054 17.97486211777747656, 101.45936936592029554 17.85523995990675772, 101.72779193005814591 17.79318154715269529, 101.83192137304264691 17.90841545096855825, 101.79026959584885503 18.05235125454834488, 101.70465205383936791 18.12538079280190573, 101.51490506884536558 18.12538079280190573)),((102.12579780102116445 18.23818395394268421, 101.90596897694274503 18.26692587816689795, 101.78332763298321595 18.25145005543057408, 101.78564162060509091 18.1298058357659535, 101.9429927788928012 18.05013775815233501, 102.1859614791899844 18.01029000273560499, 102.38033643942773665 18.0412834905413213, 102.35719656320895865 18.18953282177025699, 102.20215939254313753 18.21828288103036897, 102.12579780102116445 18.23818395394268421)),((101.49176519262660179 18.39951840599663768, 101.2765643437919465 18.36417046507282791, 101.23722655422001537 18.21828288103036897, 101.30433219525447441 18.1563537144701499, 101.55655684603917166 18.19174453522777668, 101.68151217762058991 18.23376169242204625, 101.70233806621747874 18.35533233435207023, 101.66068628902368687 18.39068210843588957, 101.49176519262660179 18.39951840599663768)),((102.49140784527787673 18.5253857089271996, 102.33405668699018065 18.46356783180409167, 102.28314895930886053 18.33765469964056649, 102.41273226613402869 18.26250435696296748, 102.67652685502812915 18.26250435696296748, 102.74594648368446315 18.36637992619664672, 102.49140784527787673 18.5253857089271996)),((102.07257608571796936 18.58718097579153294, 101.95919069224594011 18.50551813969627091, 102.03323829614603824 18.3928912258245596, 102.17670552870247036 18.40393638275365973, 102.24843914498069353 18.51876344530154483, 102.07257608571796936 18.58718097579153294)))"_s
    )
  );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl2->setLabelsEnabled( true );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 0.1 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "multipolygon_on_parts_more_parts", "multipolygon_on_parts_more_parts", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testMultiPolygonLinesOnPartsLessPartsThanLines()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  QFont font = format.font();
  format.setFont( font );
  settings.setFormat( format );

  settings.fieldName = u"'my test\nstring\nto label'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::Horizontal;
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::SplitLabelTextLinesOverParts );
  settings.maxCurvedCharAngleIn = 60;
  settings.maxCurvedCharAngleOut = 60;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"MultiPolygon?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsFillSymbol::createSimple( { { u"color"_s, u"#f0f000"_s }, { u"outline_color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry(
    QgsGeometry::fromWkt(
      u"MultiPolygon (((101.51490506884536558 18.12538079280190573, 101.40151967537335054 17.97486211777747656, 101.45936936592029554 17.85523995990675772, 101.72779193005814591 17.79318154715269529, 101.83192137304264691 17.90841545096855825, 101.79026959584885503 18.05235125454834488, 101.70465205383936791 18.12538079280190573, 101.51490506884536558 18.12538079280190573)),((102.12579780102116445 18.23818395394268421, 101.90596897694274503 18.26692587816689795, 101.78332763298321595 18.25145005543057408, 101.78564162060509091 18.1298058357659535, 101.9429927788928012 18.05013775815233501, 102.1859614791899844 18.01029000273560499, 102.38033643942773665 18.0412834905413213, 102.35719656320895865 18.18953282177025699, 102.20215939254313753 18.21828288103036897, 102.12579780102116445 18.23818395394268421)))"_s
    )
  );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl2->setLabelsEnabled( true );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 0.1 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "multipolygon_on_parts_less_parts", "multipolygon_on_parts_less_parts", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testMultiPointLinesOnPartsMorePartsThanLines()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  QFont font = format.font();
  format.setFont( font );
  settings.setFormat( format );

  settings.fieldName = u"'my test\nstring\nto label'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;
  settings.pointSettings().setQuadrant( Qgis::LabelQuadrantPosition::AboveRight );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::SplitLabelTextLinesOverParts );
  settings.maxCurvedCharAngleIn = 60;
  settings.maxCurvedCharAngleOut = 60;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"MultiPoint?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsMarkerSymbol::createSimple( { { u"color"_s, u"#f0f000"_s }, { u"outline_color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry(
    QgsGeometry::fromWkt(
      u"MultiPoint ((101.61672052420800583 17.96600402188107637),(102.06794811047421945 18.12980583576594995),(101.48250924213908775 18.25587186148978702),(102.10497191242424719 18.49227179681258448),(102.51223373387477977 18.38405458431701334))"_s
    )
  );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl2->setLabelsEnabled( true );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 0.1 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "multipoint_on_parts_more_parts", "multipoint_on_parts_more_parts", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testMultiPointLinesOnPartsLessPartsThanLines()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  QFont font = format.font();
  format.setFont( font );
  settings.setFormat( format );

  settings.fieldName = u"'my test\nstring\nto label'"_s;
  settings.isExpression = true;
  settings.placement = Qgis::LabelPlacement::OverPoint;
  settings.pointSettings().setQuadrant( Qgis::LabelQuadrantPosition::AboveRight );
  settings.placementSettings().setMultiPartBehavior( Qgis::MultiPartLabelingBehavior::SplitLabelTextLinesOverParts );
  settings.maxCurvedCharAngleIn = 60;
  settings.maxCurvedCharAngleOut = 60;

  auto vl2 = std::make_unique<QgsVectorLayer>( u"MultiPoint?crs=epsg:4326&field=id:integer"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsMarkerSymbol::createSimple( { { u"color"_s, u"#f0f000"_s }, { u"outline_color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << 1 );
  f.setGeometry( QgsGeometry::fromWkt( u"MultiPoint ((101.61672052420800583 17.96600402188107637),(102.06794811047421945 18.12980583576594995))"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl2->setLabelsEnabled( true );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 0.1 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "multipoint_on_parts_less_parts", "multipoint_on_parts_less_parts", img, QString(), 20, QSize( 0, 0 ), 2 );
}

void TestQgsLabelingEngine::testCurvedIgnoreWhitespaceCollisions()
{
  QgsPalLayerSettings settings;
  setDefaultLabelParams( settings );

  QgsTextFormat format = settings.format();
  format.setSize( 20 );
  format.setColor( QColor( 0, 0, 0 ) );
  QFont font = format.font();
  font.setWordSpacing( 60 );
  format.setFont( font );
  settings.setFormat( format );

  settings.fieldName = u"text"_s;
  settings.isExpression = false;
  settings.placement = Qgis::LabelPlacement::Curved;
  settings.placementSettings().setWhitespaceCollisionHandling( Qgis::LabelWhitespaceCollisionHandling::IgnoreWhitespaceCollisions );

  auto vl2 = std::make_unique<QgsVectorLayer>( u"LineString?crs=epsg:3946&field=text:string"_s, u"vl"_s, u"memory"_s );
  vl2->setRenderer( new QgsSingleSymbolRenderer( QgsLineSymbol::createSimple( { { u"color"_s, u"#000000"_s }, { u"outline_width"_s, 0.6 } } ).release() ) );

  QgsFeature f;
  f.setAttributes( QgsAttributes() << u"first string"_s );
  f.setGeometry( QgsGeometry::fromWkt( u"LineString (190000 5000010, 190099.66235672758193687 4999988.57451337017118931, 190200 5000000)"_s ) );
  QVERIFY( vl2->dataProvider()->addFeature( f ) );
  QgsFeature f2;
  f2.setAttributes( QgsAttributes() << u"2nd string"_s );
  f2.setGeometry(
    QgsGeometry::fromWkt( u"LineString (190113.12299852291471325 5000074.53032597713172436, 190092.93203582993010059 4999993.57418032269924879, 190099.85465161039610393 4999921.65589415933936834)"_s )
  );
  QVERIFY( vl2->dataProvider()->addFeature( f2 ) );

  vl2->setLabeling( new QgsVectorLayerSimpleLabeling( settings ) );
  vl2->setLabelsEnabled( true );

  const QSize size( 640, 480 );
  QgsMapSettings mapSettings;
  mapSettings.setLabelingEngineSettings( createLabelEngineSettings() );
  mapSettings.setDestinationCrs( vl2->crs() );

  mapSettings.setOutputSize( size );
  mapSettings.setExtent( f.geometry().boundingBox().buffered( 20 ) );
  mapSettings.setLayers( QList<QgsMapLayer *>() << vl2.get() );
  mapSettings.setOutputDpi( 96 );

  QgsLabelingEngineSettings engineSettings = mapSettings.labelingEngineSettings();
  engineSettings.setFlag( Qgis::LabelingFlag::UsePartialCandidates, false );
  mapSettings.setLabelingEngineSettings( engineSettings );

  QgsMapRendererSequentialJob job( mapSettings );
  job.start();
  job.waitForFinished();

  QImage img = job.renderedImage();
  QGSVERIFYIMAGECHECK( "curved_ignore_whitespace_collisions", "curved_ignore_whitespace_collisions", img, QString(), 20, QSize( 0, 0 ), 2 );
}

QGSTEST_MAIN( TestQgsLabelingEngine )
#include "testqgslabelingengine.moc"
