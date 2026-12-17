/***************************************************************************
     testqgsgeometry.cpp
     --------------------------------------
    Date                 : 20 Jan 2008
    Copyright            : (C) 2008 by Tim Sutton
    Email                : tim @ linfiniti.com
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/
#include <cmath>
#include <limits>
#include <memory>

#include "qgstest.h"

#include <QApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QObject>
#include <QPainter>
#include <QPointF>
#include <QString>
#include <QStringList>
#include <QVector>

using namespace Qt::StringLiterals;

//qgis includes...
#include <qgsapplication.h>
#include "qgscompoundcurve.h"
#include <qgsgeometry.h>
#include "qgspoint.h"
#include "qgslinestring.h"
#include "qgspolygon.h"
#include "qgstriangle.h"
#include "qgstriangulatedsurface.h"
#include "qgspolyhedralsurface.h"
#include "qgsgeometryengine.h"
#include "qgscircle.h"
#include "qgsmultipoint.h"
#include "qgsmultilinestring.h"
#include "qgsmultipolygon.h"
#include "qgscircularstring.h"
#include "qgsgeometrycollection.h"
#include "qgsgeometryfactory.h"
#include "qgscurvepolygon.h"
#include "qgsgeos.h"
#include "qgsreferencedgeometry.h"

//qgs unit test utility class

#include "testtransformer.h"
#include "testgeometryutils.h"

/**
 * \ingroup UnitTests
 * This is a unit test for the different geometry operations on vector features.
 */
class TestQgsGeometry : public QgsTest
{
    Q_OBJECT

  public:
    TestQgsGeometry();

    static QgsAbstractGeometry *createEmpty( QgsAbstractGeometry *geom ) { return geom->createEmptyWithSameType(); }

  private slots:
    void initTestCase();    // will be called before the first testfunction is executed.
    void cleanupTestCase(); // will be called after the last testfunction was executed.
    void cleanup();         // will be called after every testfunction.
    void copy();
    void assignment();
    void asVariant(); //test conversion to and from a QVariant
    void referenced();
    void isEmpty();
    void isValid();
    void equality();
    void vertexIterator();
    void partIterator();

    void curveIndexOf_data();
    void curveIndexOf();
    void splitCurve_data();
    void splitCurve();
    void splitToDisjointXYParts();

    void fromBox3d();
    void fromPoint();
    void fromQgsPointXY();
    void fromQPoint();
    void fromQPolygonF();
    void fromPolyline();
    void fromRect();
    void asQPointF();
    void asQPolygonF();

    void comparePolylines();
    void comparePolygons();

    void createEmptyWithSameType();

    void compareTo_data();
    void compareTo();

    void scroll_data();
    void scroll();

    void normalize_data();
    void normalize();

    void simplifiedTypeRef_data();
    void simplifiedTypeRef();

    // MK, Disabled 14.11.2014
    // Too unclear what exactly should be tested and which variations are allowed for the line
#if 0
    void simplifyCheck1();
#endif

    void intersectionCheck1();
    void intersectionCheck2();
    void translateCheck1();
    void rotateCheck1();
    void unionCheck1();
    void unionCheck2();
    void differenceCheck1();
    void differenceCheck2();
    void bufferCheck();
    void smoothCheck();
    void shortestLineEmptyGeometry();
    void distanceCheck();

    void unaryUnion();

    void dataStream();

    void exportToGeoJSON();

    void wkbInOut();

    void directionNeutralSegmentation();
    void poleOfInaccessibility();

    void makeValid_data();
    void makeValid();

    void isSimple_data();
    void isSimple();

    void contains();

    void reshapeGeometryLineMerge();
    void createCollectionOfType();

    void orientedMinimumBoundingBox();
    void boundingBox();
    void boundingBox3D();
    void minimalEnclosingCircle();
    void splitGeometry();
    void splitGeometryByCurve();
    void snappedToGrid();

    void convertGeometryCollectionToSubclass();

    void emptyJson();

    void testRandomPointsInPolygon();

    void wktParser();

    void chamferFillet();

    void collectTinPatches();
    void prepareCurve();

  private:
    //! Must be called before each render test
    void initPainterTest();

    //! A helper method to dump to qdebug the geometry of a multipolygon
    void dumpMultiPolygon( QgsMultiPolygonXY &multiPolygon );
    void paintMultiPolygon( QgsMultiPolygonXY &multiPolygon );
    //! A helper method to dump to qdebug the geometry of a polygon
    void dumpPolygon( QgsPolygonXY &polygon );
    void paintPolygon( QgsPolygonXY &polygon );
    //! A helper method to dump to qdebug the geometry of a polyline
    void dumpPolyline( QgsPolylineXY &polyline );

    // Release return with delete []
    unsigned char *hex2bytes( const char *hex, int *size )
    {
      QByteArray ba = QByteArray::fromHex( hex );
      unsigned char *out = new unsigned char[ba.size()];
      memcpy( out, ba.data(), ba.size() );
      *size = ba.size();
      return out;
    }

    QString bytes2hex( const unsigned char *bytes, int size )
    {
      QByteArray ba( ( const char * ) bytes, size );
      QString out = ba.toHex();
      return out;
    }


    QgsPointXY mPoint1;
    QgsPointXY mPoint2;
    QgsPointXY mPoint3;
    QgsPointXY mPoint4;
    QgsPointXY mPointA;
    QgsPointXY mPointB;
    QgsPointXY mPointC;
    QgsPointXY mPointD;
    QgsPointXY mPointW;
    QgsPointXY mPointX;
    QgsPointXY mPointY;
    QgsPointXY mPointZ;
    QgsPolylineXY mPolylineA;
    QgsPolylineXY mPolylineB;
    QgsPolylineXY mPolylineC;
    QgsGeometry mpPolylineGeometryD;
    QgsPolygonXY mPolygonA;
    QgsPolygonXY mPolygonB;
    QgsPolygonXY mPolygonC;
    QgsGeometry mpPolygonGeometryA;
    QgsGeometry mpPolygonGeometryB;
    QgsGeometry mpPolygonGeometryC;
    QString mWktLine;
    QString mTestDataDir;
    QImage mImage;
    QPainter *mpPainter = nullptr;
    QPen mPen1;
    QPen mPen2;
};

TestQgsGeometry::TestQgsGeometry()
  : QgsTest( u"Geometry Tests"_s )
  , mpPolylineGeometryD( nullptr )
  , mpPolygonGeometryA( nullptr )
  , mpPolygonGeometryB( nullptr )
  , mpPolygonGeometryC( nullptr )
{}

void TestQgsGeometry::initTestCase()
{
  // Runs once before any tests are run
  // init QGIS's paths - true means that all path will be inited from prefix
  QgsApplication::init();
  QgsApplication::initQgis();
  QgsApplication::showSettings();
}


void TestQgsGeometry::cleanupTestCase()
{
  delete mpPainter;
  mpPainter = nullptr;
  QgsApplication::exitQgis();
}

void TestQgsGeometry::initPainterTest()
{
  delete mpPainter;
  mpPainter = nullptr;
  //
  // Reset / reinitialize the geometries before each test is run
  //
  mPoint1 = QgsPointXY( 20.0, 20.0 );
  mPoint2 = QgsPointXY( 80.0, 20.0 );
  mPoint3 = QgsPointXY( 80.0, 80.0 );
  mPoint4 = QgsPointXY( 20.0, 80.0 );
  mPointA = QgsPointXY( 40.0, 40.0 );
  mPointB = QgsPointXY( 100.0, 40.0 );
  mPointC = QgsPointXY( 100.0, 100.0 );
  mPointD = QgsPointXY( 40.0, 100.0 );
  mPointW = QgsPointXY( 200.0, 200.0 );
  mPointX = QgsPointXY( 240.0, 200.0 );
  mPointY = QgsPointXY( 240.0, 240.0 );
  mPointZ = QgsPointXY( 200.0, 240.0 );

  mWktLine = u"LINESTRING(117.623198 35.198654, 117.581274 35.198654, 117.078178 35.324427, 116.868555 35.534051, 116.617007 35.869448, 116.491233 35.953297, 116.155836 36.288694, 116.071987 36.372544, 115.443117 36.749865, 114.814247 37.043338, 114.311152 37.169112, 113.388810 37.378735, 113.095337 37.378735, 112.592241 37.378735, 111.753748 37.294886, 111.502201 37.252961, 111.082954 37.127187, 110.747557 37.127187, 110.160612 36.917564, 110.034838 36.833715, 109.741366 36.749865, 109.573667 36.666016, 109.238270 36.498317, 109.070571 36.414468, 108.819023 36.288694, 108.693250 36.246770, 108.483626 36.162920, 107.645134 35.911372, 106.597017 35.869448, 106.051997 35.701749, 105.800449 35.617900, 105.590826 35.575975, 105.297354 35.575975, 104.961956 35.575975, 104.710409 35.534051, 104.458861 35.492126, 103.871916 35.492126, 103.788066 35.492126, 103.326895 35.408277, 102.949574 35.408277, 102.488402 35.450201, 102.069156 35.450201, 101.482211 35.450201, 100.937191 35.659825, 100.308321 35.869448, 100.056773 36.037146, 99.050582 36.079071, 97.667069 35.743674, 97.163973 35.617900, 96.115857 35.534051, 95.612761 35.534051, 94.396947 35.911372, 93.684228 36.288694, 92.929584 36.833715, 92.258790 37.169112, 91.629920 37.504509, 90.414105 37.881831, 90.414105 37.881831, 90.246407 37.923755, 89.491763 37.839906, 89.156366 37.672207, 88.485572 37.504509, 87.814778 37.252961, 87.563230 37.169112, 87.143983 37.043338, 85.970093 36.875639, 85.802395 36.875639, 84.083484 36.959489, 84.041560 37.043338, 82.951519 37.546433, 82.699971 37.630283)"_s;

  mPolygonA.clear();
  mPolygonB.clear();
  mPolygonC.clear();
  mPolylineA.clear();
  mPolylineB.clear();
  mPolylineC.clear();
  mPolylineA << mPoint1 << mPoint2 << mPoint3 << mPoint4 << mPoint1;
  mPolygonA << mPolylineA;
  //Polygon B intersects Polygon A
  mPolylineB << mPointA << mPointB << mPointC << mPointD << mPointA;
  mPolygonB << mPolylineB;
  // Polygon C should intersect no other polys
  mPolylineC << mPointW << mPointX << mPointY << mPointZ << mPointW;
  mPolygonC << mPolylineC;

  mpPolylineGeometryD = QgsGeometry::fromWkt( mWktLine );

  //polygon: first item of the list is outer ring,
  // inner rings (if any) start from second item
  mpPolygonGeometryA = QgsGeometry::fromPolygonXY( mPolygonA );
  mpPolygonGeometryB = QgsGeometry::fromPolygonXY( mPolygonB );
  mpPolygonGeometryC = QgsGeometry::fromPolygonXY( mPolygonC );

  mImage = QImage( 250, 250, QImage::Format_RGB32 );
  mImage.fill( qRgb( 152, 219, 249 ) );
  mpPainter = new QPainter( &mImage );

  // Draw the test shapes first
  mPen1 = QPen();
  mPen1.setWidth( 5 );
  mPen1.setBrush( Qt::green );
  mpPainter->setPen( mPen1 );
  paintPolygon( mPolygonA );
  mPen1.setBrush( Qt::red );
  mpPainter->setPen( mPen1 );
  paintPolygon( mPolygonB );
  mPen1.setBrush( Qt::blue );
  mpPainter->setPen( mPen1 );
  paintPolygon( mPolygonC );

  mPen2 = QPen();
  mPen2.setWidth( 1 );
  mPen2.setBrush( Qt::black );
  QBrush myBrush( Qt::DiagCrossPattern );


  //set the pen to a different color -
  //any test outs will be drawn in pen2
  mpPainter->setPen( mPen2 );
  mpPainter->setBrush( myBrush );
}

void TestQgsGeometry::cleanup()
{
  // will be called after every testfunction.
}

void TestQgsGeometry::copy()
{
  //create a point geometry
  QgsGeometry original( new QgsPoint( 1.0, 2.0 ) );
  QCOMPARE( original.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).x(), 1.0 );
  QCOMPARE( original.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).y(), 2.0 );

  //implicitly shared copy
  QgsGeometry copy( original );
  QCOMPARE( copy.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).x(), 1.0 );
  QCOMPARE( copy.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).y(), 2.0 );

  //trigger a detach
  copy.set( new QgsPoint( 3.0, 4.0 ) );
  QCOMPARE( copy.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).x(), 3.0 );
  QCOMPARE( copy.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).y(), 4.0 );

  //make sure original was untouched
  QCOMPARE( original.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).x(), 1.0 );
  QCOMPARE( original.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).y(), 2.0 );
}

void TestQgsGeometry::assignment()
{
  //create a point geometry
  QgsGeometry original( new QgsPoint( 1.0, 2.0 ) );
  QCOMPARE( original.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).x(), 1.0 );
  QCOMPARE( original.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).y(), 2.0 );

  //assign to implicitly shared copy
  QgsGeometry copy;
  copy = original;
  QCOMPARE( copy.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).x(), 1.0 );
  QCOMPARE( copy.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).y(), 2.0 );

  //trigger a detach
  copy.set( new QgsPoint( 3.0, 4.0 ) );
  QCOMPARE( copy.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).x(), 3.0 );
  QCOMPARE( copy.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).y(), 4.0 );

  //make sure original was untouched
  QCOMPARE( original.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).x(), 1.0 );
  QCOMPARE( original.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).y(), 2.0 );
}

void TestQgsGeometry::asVariant()
{
  //create a point geometry
  QgsGeometry original( new QgsPoint( 1.0, 2.0 ) );
  QCOMPARE( original.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).x(), 1.0 );
  QCOMPARE( original.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).y(), 2.0 );

  //convert to and from a QVariant
  QVariant var = QVariant::fromValue( original );
  QVERIFY( var.isValid() );
  QCOMPARE( var.userType(), qMetaTypeId<QgsGeometry>() );

  QgsGeometry fromVar = qvariant_cast<QgsGeometry>( var );
  QCOMPARE( fromVar.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).x(), 1.0 );
  QCOMPARE( fromVar.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).y(), 2.0 );

  //also check copying variant
  const QVariant &var2 = var;
  QVERIFY( var2.isValid() );
  QgsGeometry fromVar2 = qvariant_cast<QgsGeometry>( var2 );
  QCOMPARE( fromVar2.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).x(), 1.0 );
  QCOMPARE( fromVar2.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).y(), 2.0 );

  //modify original and check detachment
  original.set( new QgsPoint( 3.0, 4.0 ) );
  QgsGeometry fromVar3 = qvariant_cast<QgsGeometry>( var );
  QCOMPARE( fromVar3.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).x(), 1.0 );
  QCOMPARE( fromVar3.constGet()->vertexAt( QgsVertexId( 0, 0, 0 ) ).y(), 2.0 );
}


void TestQgsGeometry::referenced()
{
  QgsReferencedGeometry geom1 = QgsReferencedGeometry( QgsGeometry::fromPointXY( QgsPointXY( 1, 2 ) ), QgsCoordinateReferenceSystem( u"EPSG:3111"_s ) );
  QCOMPARE( geom1.crs().authid(), u"EPSG:3111"_s );
  geom1.setCrs( QgsCoordinateReferenceSystem( u"EPSG:28356"_s ) );
  QCOMPARE( geom1.crs().authid(), u"EPSG:28356"_s );

  //convert to and from a QVariant
  QVariant var = QVariant::fromValue( geom1 );
  QVERIFY( var.isValid() );

  QCOMPARE( var.userType(), qMetaTypeId<QgsReferencedGeometry>() );

  QgsReferencedGeometry geom2 = qvariant_cast<QgsReferencedGeometry>( var );
  QCOMPARE( geom2.asWkt(), geom1.asWkt() );
  QCOMPARE( geom2.crs().authid(), u"EPSG:28356"_s );
}


void TestQgsGeometry::isEmpty()
{
  QgsGeometry geom;
  QVERIFY( geom.isNull() );

  geom.set( new QgsPoint() );
  QVERIFY( geom.isEmpty() );

  geom.set( new QgsPoint( 1.0, 2.0 ) );
  QVERIFY( !geom.isNull() );

  geom.set( nullptr );
  QVERIFY( geom.isNull() );

  QgsGeometryCollection collection;
  QVERIFY( collection.isEmpty() );
}

void TestQgsGeometry::isValid()
{
  QString error;
  // LineString
  QgsLineString line;
  QVERIFY( line.isValid( error ) );
  line.addVertex( QgsPoint( 0, 0 ) );
  QVERIFY( !line.isValid( error ) );
  QCOMPARE( error, u"LineString has less than 2 points and is not empty."_s );
  line.addVertex( QgsPoint( 1, 1 ) );
  QVERIFY( line.isValid( error ) );

  // CircularString
  QgsCircularString circ;
  QVERIFY( circ.isValid( error ) );
  QgsPointSequence pts = QgsPointSequence() << QgsPoint( 0, 0 ) << QgsPoint( 2.5, 2.3 );
  circ.setPoints( pts );
  QVERIFY( !circ.isValid( error ) );
  QCOMPARE( error, u"CircularString has less than 3 points and is not empty."_s );
  pts.append( QgsPoint( 5, 5 ) );
  circ.setPoints( pts );
  QVERIFY( circ.isValid( error ) );

  // CompoundCurve
  QgsCompoundCurve curve;
  QVERIFY( curve.isValid( error ) );
  curve.addCurve( line.clone() );
  QVERIFY( curve.isValid( error ) );
  curve.addCurve( circ.clone() );
#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
  // The curve at this point is no longer valid, as the circle's start coords differ from the line's end coors.
  // (From GEOS: Sections of CompoundCurve are not contiguous: curve 0 ends at 1 1 ; curve 1 begins at 0 0)
  QVERIFY( !curve.isValid( error ) );
  QCOMPARE( error, u"QGIS geometry cannot be converted to a GEOS geometry"_s );
#else
  QVERIFY( curve.isValid( error ) );
#endif
  QgsLineString invalidLine;
  invalidLine.addVertex( QgsPoint( 0, 0 ) );
  curve.addCurve( invalidLine.clone() );
  QVERIFY( !curve.isValid( error ) );
  QCOMPARE( error, u"Curve[3]: LineString has less than 2 points and is not empty."_s );
}

void TestQgsGeometry::equality()
{
  // null geometries
  QVERIFY( !QgsGeometry().isExactlyEqual( QgsGeometry() ) );

  // ========= POINT
  {
    // compare to null
    QgsGeometry g1 = QgsGeometry::fromWkt( "Point( 1.0 2.0 )" );
    QVERIFY( !g1.isExactlyEqual( QgsGeometry() ) );
    QVERIFY( !QgsGeometry().isExactlyEqual( g1 ) );

    // compare implicitly shared copies
    QgsGeometry g2( g1 );
    QVERIFY( g2.isExactlyEqual( g1 ) );
    QVERIFY( g1.isExactlyEqual( g2 ) );
    QVERIFY( g1.isExactlyEqual( g1 ) );

    // equal geometry, but different internal data
    g2 = QgsGeometry::fromWkt( "Point( 1.0 2.0 )" );
    QVERIFY( g2.isExactlyEqual( g1, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( g1.isExactlyEqual( g2, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( g2.isExactlyEqual( g1, Qgis::GeometryBackend::GEOS ) );
    QVERIFY( g1.isExactlyEqual( g2, Qgis::GeometryBackend::GEOS ) );

    // topologically equal
    g2 = QgsGeometry::fromWkt( "MultiPoint(( 1.0 2.0 ))" );
    QVERIFY( g2.isTopologicallyEqual( g1 ) );
    QVERIFY( g1.isTopologicallyEqual( g2 ) );

    // topologically equal - duplicated data
    g2 = QgsGeometry::fromWkt( "MultiPoint(( 1.0 2.0 ), ( 1.0 2.0 ))" );
    QVERIFY( g2.isTopologicallyEqual( g1 ) );
    QVERIFY( g1.isTopologicallyEqual( g2 ) );

    // topologically equal - not the same at all
    g2 = QgsGeometry::fromWkt( "MultiPoint(( 1.0 2.0 ), ( -1.0 2.0 ))" );
    QVERIFY( !g2.isTopologicallyEqual( g1 ) );
    QVERIFY( !g1.isTopologicallyEqual( g2 ) );

    // fuzzy equal
    g2 = QgsGeometry::fromWkt( "Point( 1.5 2.5 ))" );
    QVERIFY( g2.isFuzzyEqual( g1, 0.50, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( g1.isFuzzyEqual( g2, 0.50, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( g2.isFuzzyEqual( g1, 0.71, Qgis::GeometryBackend::GEOS ) );
    QVERIFY( g1.isFuzzyEqual( g2, 0.71, Qgis::GeometryBackend::GEOS ) );

    // fuzzy equal - below threshold
    QVERIFY( !g2.isFuzzyEqual( g1, 0.49, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( !g2.isFuzzyEqual( g1, 0.70, Qgis::GeometryBackend::GEOS ) );

    // different dimensionality
    g2 = QgsGeometry::fromWkt( "PointM( 1.0 2.0 3.0 )" );
    QVERIFY( !g2.isExactlyEqual( g1 ) );
    QVERIFY( !g1.isExactlyEqual( g2 ) );

    // different type
    g2 = QgsGeometry::fromWkt( "LineString( 1.0 2.0, 3.0 4.0 )" );
    QVERIFY( !g2.isExactlyEqual( g1 ) );
    QVERIFY( !g1.isExactlyEqual( g2 ) );
  }

  // ========= LINESTRING
  {
    // compare to null
    QgsGeometry g1 = QgsGeometry::fromWkt( "LineString( 1.0 2.0, 10.0 20.0 )" );
    QVERIFY( !g1.isExactlyEqual( QgsGeometry() ) );
    QVERIFY( !QgsGeometry().isExactlyEqual( g1 ) );

    // compare implicitly shared copies
    QgsGeometry g2( g1 );
    QVERIFY( g2.isExactlyEqual( g1 ) );
    QVERIFY( g1.isExactlyEqual( g2 ) );
    QVERIFY( g1.isExactlyEqual( g1 ) );

    // equal geometry, but different internal data
    g2 = QgsGeometry::fromWkt( "LineString( 1.0 2.0, 10.0 20.0 )" );
    QVERIFY( g2.isExactlyEqual( g1, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( g1.isExactlyEqual( g2, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( g2.isExactlyEqual( g1, Qgis::GeometryBackend::GEOS ) );
    QVERIFY( g1.isExactlyEqual( g2, Qgis::GeometryBackend::GEOS ) );

    // topologically equal
    g2 = QgsGeometry::fromWkt( "MultiLineString(( 1.0 2.0, 10.0 20.0 ))" );
    QVERIFY( g2.isTopologicallyEqual( g1 ) );
    QVERIFY( g1.isTopologicallyEqual( g2 ) );

    // topologically equal - duplicated data
    g2 = QgsGeometry::fromWkt( "MultiLineString(( 1.0 2.0, 10.0 20.0 ), ( 1.0 2.0, 10.0 20.0 ))" );
    QVERIFY( g2.isTopologicallyEqual( g1 ) );
    QVERIFY( g1.isTopologicallyEqual( g2 ) );

    // topologically equal - duplicated data inverted
    g2 = QgsGeometry::fromWkt( "MultiLineString(( 1.0 2.0, 10.0 20.0 ), ( 10.0 20.0, 1.0 2.0 ))" );
    QVERIFY( g2.isTopologicallyEqual( g1 ) );
    QVERIFY( g1.isTopologicallyEqual( g2 ) );

    // topologically equal - not the same at all
    g2 = QgsGeometry::fromWkt( "MultiLineString(( 1.0 2.0, 10.0 20.0 ), ( -1.0 2.0, 10.0 20.0 ))" );
    QVERIFY( !g2.isTopologicallyEqual( g1 ) );
    QVERIFY( !g1.isTopologicallyEqual( g2 ) );

    // fuzzy equal
    g2 = QgsGeometry::fromWkt( "LineString( 1.5 2.5, 10.5 20.5 )" );
    QVERIFY( g2.isFuzzyEqual( g1, 0.50, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( g1.isFuzzyEqual( g2, 0.50, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( g2.isFuzzyEqual( g1, 0.71, Qgis::GeometryBackend::GEOS ) );
    QVERIFY( g1.isFuzzyEqual( g2, 0.71, Qgis::GeometryBackend::GEOS ) );

    // fuzzy equal - below threshold
    QVERIFY( !g2.isFuzzyEqual( g1, 0.49, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( !g2.isFuzzyEqual( g1, 0.70, Qgis::GeometryBackend::GEOS ) );

    // different dimensionality
    g2 = QgsGeometry::fromWkt( "LineStringM( 1.0 2.0 3.0 )" );
    QVERIFY( !g2.isExactlyEqual( g1 ) );
    QVERIFY( !g1.isExactlyEqual( g2 ) );

    // different type
    g2 = QgsGeometry::fromWkt( "Point( 1.0 2.0, 3.0 4.0 )" );
    QVERIFY( !g2.isExactlyEqual( g1 ) );
    QVERIFY( !g1.isExactlyEqual( g2 ) );

    // different direction
    g2 = QgsGeometry::fromWkt( "LineString( 10.0 20.0, 1.0 2.0 )" );
    QVERIFY( !g2.isExactlyEqual( g1 ) );
    QVERIFY( !g1.isExactlyEqual( g2 ) );
    QVERIFY( g2.isTopologicallyEqual( g1 ) );
    QVERIFY( g1.isTopologicallyEqual( g2 ) );

    // ============ 3D
    g1 = QgsGeometry::fromWkt( "LineStringZ( 1.0 2.0 3.0, 10.0 20.0 30.0 )" );

    // equal geometry, but different internal data
    g2 = QgsGeometry::fromWkt( "LineStringZ( 1.0 2.0 3.0, 10.0 20.0 30.0 )" );
    QVERIFY( g2.isExactlyEqual( g1, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( g1.isExactlyEqual( g2, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( g2.isExactlyEqual( g1, Qgis::GeometryBackend::GEOS ) );
    QVERIFY( g1.isExactlyEqual( g2, Qgis::GeometryBackend::GEOS ) );

    g2 = QgsGeometry::fromWkt( "LineStringZ( 1.0 2.0 3.0, 10.0 20.0 3.0 )" );
    QVERIFY( !g2.isExactlyEqual( g1, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( !g1.isExactlyEqual( g2, Qgis::GeometryBackend::QGIS ) );
    // check passes because GEOS works only on 2D components
    QVERIFY( g2.isExactlyEqual( g1, Qgis::GeometryBackend::GEOS ) );
    QVERIFY( g1.isExactlyEqual( g2, Qgis::GeometryBackend::GEOS ) );

    // topologically equal
    g2 = QgsGeometry::fromWkt( "MultiLineStringZ(( 1.0 2.0 3.0, 10.0 20.0 30.0 ))" );
    QVERIFY( g2.isTopologicallyEqual( g1 ) );
    QVERIFY( g1.isTopologicallyEqual( g2 ) );

    // topologically equal - duplicated data
    g2 = QgsGeometry::fromWkt( "MultiLineStringZ(( 1.0 2.0 3.0, 10.0 20.0 30.0 ), ( 1.0 2.0 3.0, 10.0 20.0 30.0 ))" );
    QVERIFY( g2.isTopologicallyEqual( g1 ) );
    QVERIFY( g1.isTopologicallyEqual( g2 ) );

    // topologically equal - different direction
    g2 = QgsGeometry::fromWkt( "MultiLineStringZ(( 10.0 20.0 30.0, 1.0 2.0 3.0 ))" );
    QVERIFY( g2.isTopologicallyEqual( g1 ) );
    QVERIFY( g1.isTopologicallyEqual( g2 ) );

    // topologically equal - bad Z
    g2 = QgsGeometry::fromWkt( "MultiLineStringZ(( 1.0 2.0 3.0, 10.0 20.0 -1.0 ))" );
    // check passes because GEOS works only on 2D components
    QVERIFY( g2.isTopologicallyEqual( g1 ) );
    QVERIFY( g1.isTopologicallyEqual( g2 ) );

    // topologically equal - not the same at all
    g2 = QgsGeometry::fromWkt( "MultiLineStringZ(( 1.0 2.0 3.0, 10.0 20.0 30.0 ), ( -1.0 2.0 3.0, 10.0 20.0 30.0 ))" );
    QVERIFY( !g2.isTopologicallyEqual( g1 ) );
    QVERIFY( !g1.isTopologicallyEqual( g2 ) );

    // fuzzy equal - good Z
    g2 = QgsGeometry::fromWkt( "LineStringZ( 1.5 2.5 3.5, 10.5 20.5 30.5 )" );
    QVERIFY( g2.isFuzzyEqual( g1, 0.50, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( g1.isFuzzyEqual( g2, 0.50, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( g2.isFuzzyEqual( g1, 0.71, Qgis::GeometryBackend::GEOS ) );
    QVERIFY( g1.isFuzzyEqual( g2, 0.71, Qgis::GeometryBackend::GEOS ) );

    // fuzzy equal - below threshold
    QVERIFY( !g2.isFuzzyEqual( g1, 0.49, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( !g2.isFuzzyEqual( g1, 0.70, Qgis::GeometryBackend::GEOS ) );

    // fuzzy equal - bad Z
    g2 = QgsGeometry::fromWkt( "LineStringZ( 1.5 2.5 3.5, 10.5 20.5 -1.0 )" );
    // QGIS fails as expected
    QVERIFY( !g2.isFuzzyEqual( g1, 0.50, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( !g1.isFuzzyEqual( g2, 0.50, Qgis::GeometryBackend::QGIS ) );
    // check passes because GEOS works only on 2D components
    QVERIFY( g2.isFuzzyEqual( g1, 0.71, Qgis::GeometryBackend::GEOS ) );
    QVERIFY( g1.isFuzzyEqual( g2, 0.71, Qgis::GeometryBackend::GEOS ) );

    // fuzzy equal - below threshold
    QVERIFY( !g2.isFuzzyEqual( g1, 0.70, Qgis::GeometryBackend::GEOS ) );

    // ============ 3D+M
    g1 = QgsGeometry::fromWkt( "LineStringZM( 1.0 2.0 3.0 4.0, 10.0 20.0 30.0 40.0)" );

    // equal geometry, but different internal data
    g2 = QgsGeometry::fromWkt( "LineStringZM( 1.0 2.0 3.0 4.0, 10.0 20.0 30.0 40.0 )" );
    QVERIFY( g2.isExactlyEqual( g1, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( g1.isExactlyEqual( g2, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( g2.isExactlyEqual( g1, Qgis::GeometryBackend::GEOS ) );
    QVERIFY( g1.isExactlyEqual( g2, Qgis::GeometryBackend::GEOS ) );

    g2 = QgsGeometry::fromWkt( "LineStringZM( 1.0 2.0 3.0 4.0, 10.0 20.0 30.0 -1.0 )" );
    QVERIFY( !g2.isExactlyEqual( g1, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( !g1.isExactlyEqual( g2, Qgis::GeometryBackend::QGIS ) );
    // check passes because GEOS works only on 2D components
    QVERIFY( g2.isExactlyEqual( g1, Qgis::GeometryBackend::GEOS ) );
    QVERIFY( g1.isExactlyEqual( g2, Qgis::GeometryBackend::GEOS ) );

    // topologically equal
    g2 = QgsGeometry::fromWkt( "MultiLineStringZM(( 1.0 2.0 3.0 4.0, 10.0 20.0 30.0 40.0 ))" );
    QVERIFY( g2.isTopologicallyEqual( g1 ) );
    QVERIFY( g1.isTopologicallyEqual( g2 ) );

    // topologically equal - duplicated data
    g2 = QgsGeometry::fromWkt( "MultiLineStringZM(( 1.0 2.0 3.0 4.0, 10.0 20.0 30.0 40.0 ), ( 1.0 2.0 3.0 4.0, 10.0 20.0 30.0 40.0 ))" );
    QVERIFY( g2.isTopologicallyEqual( g1 ) );
    QVERIFY( g1.isTopologicallyEqual( g2 ) );

    // topologically equal - different direction
    g2 = QgsGeometry::fromWkt( "MultiLineStringZM(( 10.0 20.0 30.0 40.0, 1.0 2.0 3.0 4.0 ))" );
    QVERIFY( g2.isTopologicallyEqual( g1 ) );
    QVERIFY( g1.isTopologicallyEqual( g2 ) );

    // topologically equal - bad M
    g2 = QgsGeometry::fromWkt( "MultiLineStringZM(( 1.0 2.0 3.0 4.0, 10.0 20.0 30.0 -1.0 ))" );
    // check passes because GEOS works only on 2D components
    QVERIFY( g2.isTopologicallyEqual( g1 ) );
    QVERIFY( g1.isTopologicallyEqual( g2 ) );

    // topologically equal - not the same at all
    g2 = QgsGeometry::fromWkt( "MultiLineStringZM(( 1.0 2.0 3.0 4.0, 10.0 20.0 30.0 40.0 ), ( -1.0 2.0 3.0 4.0, 10.0 20.0 30.0 40.0 ))" );
    QVERIFY( !g2.isTopologicallyEqual( g1 ) );
    QVERIFY( !g1.isTopologicallyEqual( g2 ) );

    // fuzzy equal - good M
    g2 = QgsGeometry::fromWkt( "LineStringZM( 1.5 2.5 3.5 4.5, 10.5 20.5 30.5 40.5 )" );
    QVERIFY( g2.isFuzzyEqual( g1, 0.50, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( g1.isFuzzyEqual( g2, 0.50, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( g2.isFuzzyEqual( g1, 0.71, Qgis::GeometryBackend::GEOS ) );
    QVERIFY( g1.isFuzzyEqual( g2, 0.71, Qgis::GeometryBackend::GEOS ) );

    // fuzzy equal - below threshold
    QVERIFY( !g2.isFuzzyEqual( g1, 0.49, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( !g2.isFuzzyEqual( g1, 0.70, Qgis::GeometryBackend::GEOS ) );

    // fuzzy equal - bad M
    g2 = QgsGeometry::fromWkt( "LineStringZM( 1.5 2.5 3.5 4.5, 10.5 20.5 30.5 -1.0 )" );
    // QGIS fails as expected
    QVERIFY( !g2.isFuzzyEqual( g1, 0.50, Qgis::GeometryBackend::QGIS ) );
    QVERIFY( !g1.isFuzzyEqual( g2, 0.50, Qgis::GeometryBackend::QGIS ) );
    // check passes because GEOS works only on 2D components
    QVERIFY( g2.isFuzzyEqual( g1, 0.71, Qgis::GeometryBackend::GEOS ) );
    QVERIFY( g1.isFuzzyEqual( g2, 0.71, Qgis::GeometryBackend::GEOS ) );

    // fuzzy equal - below threshold
    QVERIFY( !g2.isFuzzyEqual( g1, 0.70, Qgis::GeometryBackend::GEOS ) );
  }
}

void TestQgsGeometry::vertexIterator()
{
  QgsGeometry geom;
  QgsVertexIterator it = geom.vertices();
  QVERIFY( !it.hasNext() );

  QgsPolylineXY polyline;
  polyline << QgsPoint( 1, 2 ) << QgsPoint( 3, 4 );
  QgsGeometry geom2 = QgsGeometry::fromPolylineXY( polyline );
  QgsVertexIterator it2 = geom2.vertices();
  QVERIFY( it2.hasNext() );
  QCOMPARE( it2.next(), QgsPoint( 1, 2 ) );
  QVERIFY( it2.hasNext() );
  QCOMPARE( it2.next(), QgsPoint( 3, 4 ) );
  QVERIFY( !it2.hasNext() );

  QgsGeometry emptyGeom = QgsGeometry::fromWkt( "LINESTRING EMPTY" );
  QgsVertexIterator it3 = emptyGeom.vertices();
  QVERIFY( !it3.hasNext() );
  emptyGeom = QgsGeometry::fromWkt( "POINT EMPTY" );
  QgsVertexIterator it4 = emptyGeom.vertices();
  QVERIFY( !it4.hasNext() );
}

void TestQgsGeometry::partIterator()
{
  QgsGeometry geom;
  QgsGeometryPartIterator it = geom.parts();
  QVERIFY( !it.hasNext() );

  geom = QgsGeometry::fromWkt( u"Point( 1 2 )"_s );
  QgsGeometryConstPartIterator it2 = geom.constParts();
  QVERIFY( it2.hasNext() );
  QCOMPARE( it2.next()->asWkt(), u"Point (1 2)"_s );
  QVERIFY( !it2.hasNext() );

  // test that non-const iterator detaches
  QgsGeometry geom2 = geom;
  it = geom2.parts();
  QVERIFY( it.hasNext() );
  QgsAbstractGeometry *part = it.next();
  QCOMPARE( part->asWkt(), u"Point (1 2)"_s );
  static_cast<QgsPoint *>( part )->setX( 100 );
  QCOMPARE( geom2.asWkt(), u"Point (100 2)"_s );
  QVERIFY( !it.hasNext() );
  // geom2 should have adetached, geom should be unaffected by change
  QCOMPARE( geom.asWkt(), u"Point (1 2)"_s );

  // See test_qgsgeometry.py for geometry-type specific checks!
}

void TestQgsGeometry::curveIndexOf_data()
{
  QTest::addColumn<QString>( "curve" );
  QTest::addColumn<QString>( "point" );
  QTest::addColumn<int>( "expected" );

  QTest::newRow( "linestring empty" ) << u"LINESTRING()"_s << u"Point( 1 2 )"_s << -1;
  QTest::newRow( "linestring one point no match" ) << u"LINESTRING( 1 3 )"_s << u"Point( 1 2 )"_s << -1;
  QTest::newRow( "linestring one point match" ) << u"LINESTRING( 1 2 )"_s << u"Point( 1 2 )"_s << 0;
  QTest::newRow( "linestring match 0" ) << u"LINESTRING( 1 2, 2 3, 3 4)"_s << u"Point( 1 2 )"_s << 0;
  QTest::newRow( "linestring match 1" ) << u"LINESTRING( 1 2, 2 3, 3 4)"_s << u"Point( 2 3 )"_s << 1;
  QTest::newRow( "linestring match 2" ) << u"LINESTRING( 1 2, 2 3, 3 4)"_s << u"Point( 3 4 )"_s << 2;
  QTest::newRow( "linestring no match" ) << u"LINESTRING( 1 2, 2 3, 3 4)"_s << u"Point( 3 3 )"_s << -1;
  QTest::newRow( "linestringz no match" ) << u"LINESTRING Z( 1 2 11, 2 3 12, 3 4 13)"_s << u"Point Z( 2 3 11)"_s << -1;
  QTest::newRow( "linestringz match" ) << u"LINESTRING Z( 1 2 11, 2 3 12, 3 4 13)"_s << u"Point Z( 2 3 12)"_s << 1;
  QTest::newRow( "linestringm no match" ) << u"LINESTRING M( 1 2 11, 2 3 12, 3 4 13)"_s << u"Point M( 2 3 11)"_s << -1;
  QTest::newRow( "linestringm match" ) << u"LINESTRING M( 1 2 11, 2 3 12, 3 4 13)"_s << u"Point M( 2 3 12)"_s << 1;
  QTest::newRow( "linestringzm no match z" ) << u"LINESTRING ZM( 1 2 11 21, 2 3 12 22, 3 4 13 23)"_s << u"Point M( 2 3 11 22)"_s << -1;
  QTest::newRow( "linestringzm no match m" ) << u"LINESTRING ZM( 1 2 11 21, 2 3 12 22, 3 4 13 23)"_s << u"Point M( 2 3 12 23)"_s << -1;
  QTest::newRow( "linestringzm match" ) << u"LINESTRING ZM( 1 2 11 21, 2 3 12 22, 3 4 13 23)"_s << u"Point ZM( 2 3 12 22)"_s << 1;

  QTest::newRow( "circularstring empty" ) << u"CIRCULARSTRING()"_s << u"Point( 1 2 )"_s << -1;
  QTest::newRow( "circularstring match 0" ) << u"CIRCULARSTRING( 1 2, 2 3, 3 4)"_s << u"Point( 1 2 )"_s << 0;
  // should not match -- we only consider segment points, not curve points
  QTest::newRow( "circularstring match 1" ) << u"CIRCULARSTRING( 1 2, 2 3, 3 4)"_s << u"Point( 2 3 )"_s << -1;
  QTest::newRow( "circularstring match 2" ) << u"CIRCULARSTRING( 1 2, 2 3, 3 4)"_s << u"Point( 3 4 )"_s << 2;
  QTest::newRow( "circularstring no match" ) << u"CIRCULARSTRING( 1 2, 2 3, 3 4)"_s << u"Point( 3 3 )"_s << -1;
  QTest::newRow( "circularstringz no match" ) << u"CIRCULARSTRING Z( 1 2 11, 2 3 12, 3 4 13)"_s << u"Point Z( 3 4 12)"_s << -1;
  QTest::newRow( "circularstringz match" ) << u"CIRCULARSTRING Z( 1 2 11, 2 3 12, 3 4 13)"_s << u"Point Z( 3 4 13)"_s << 2;
  QTest::newRow( "circularstringm no match" ) << u"CIRCULARSTRING M( 1 2 11, 2 3 12, 3 4 13)"_s << u"Point M( 3 4 12)"_s << -1;
  QTest::newRow( "circularstringm match" ) << u"CIRCULARSTRING M( 1 2 11, 2 3 12, 3 4 13)"_s << u"PointM( 3 4 13)"_s << 2;
  QTest::newRow( "circularstringzm no match z" ) << u"CIRCULARSTRING ZM( 1 2 11 21, 2 3 12 22, 3 4 13 23)"_s << u"Point M( 3 4 14 23)"_s << -1;
  QTest::newRow( "circularstringzm no match m" ) << u"CIRCULARSTRING ZM( 1 2 11 21, 2 3 12 22, 3 4 13 23)"_s << u"Point M( 3 4 13 24)"_s << -1;
  QTest::newRow( "circularstringzm match" ) << u"CIRCULARSTRING ZM( 1 2 11 21, 2 3 12 22, 3 4 13 23)"_s << u"Point ZM( 3 4 13 23)"_s << 2;

  QTest::newRow( "compound curve empty" ) << u"COMPOUNDCURVE()"_s << u"Point( 1 2 )"_s << -1;
  QTest::newRow( "compound curve no match" ) << u"COMPOUNDCURVE((1 1, 2 3, 3 4),(3 4, 5 6, 7 8))"_s << u"Point( 1 21 )"_s << -1;
  QTest::newRow( "compound curve match 0" ) << u"COMPOUNDCURVE((1 1, 2 3, 3 4),(3 4, 5 6, 7 8))"_s << u"Point( 1 1 )"_s << 0;
  QTest::newRow( "compound curve match 1" ) << u"COMPOUNDCURVE((1 1, 2 3, 3 4),(3 4, 5 6, 7 8))"_s << u"Point( 2 3 )"_s << 1;
  QTest::newRow( "compound curve match 2" ) << u"COMPOUNDCURVE((1 1, 2 3, 3 4),(3 4, 5 6, 7 8))"_s << u"Point( 3 4 )"_s << 2;
  QTest::newRow( "compound curve match 3" ) << u"COMPOUNDCURVE((1 1, 2 3, 3 4),(3 4, 5 6, 7 8))"_s << u"Point( 5 6 )"_s << 3;
  QTest::newRow( "compound curve match 4" ) << u"COMPOUNDCURVE((1 1, 2 3, 3 4),(3 4, 5 6, 7 8))"_s << u"Point( 7 8 )"_s << 4;
  QTest::newRow( "compound curve match 5" ) << u"COMPOUNDCURVE((1 1, 2 3, 3 4),(3 4, 5 6, 7 8),(7 8, 9 10))"_s << u"Point( 9 10 )"_s << 5;
  QTest::newRow( "compound curve circular string match" ) << u"COMPOUNDCURVE((1 1, 2 3, 3 4),CIRCULARSTRING(3 4, 5 6, 7 8))"_s << u"Point( 7 8 )"_s << 4;
  QTest::newRow( "compound curve circular string no match" ) << u"COMPOUNDCURVE((1 1, 2 3, 3 4),CIRCULARSTRING(3 4, 5 6, 7 8))"_s << u"Point( 5 6 )"_s << -1;
  QTest::newRow( "compound curve z match" ) << u"COMPOUNDCURVE Z((1 1 11, 2 3 12, 3 4 13),(3 4 13, 5 6 14, 7 8 15))"_s << u"Point Z( 7 8 15)"_s << 4;
  QTest::newRow( "compound curve z nomatch" ) << u"COMPOUNDCURVE Z((1 1 11, 2 3 12, 3 4 13),(3 4 13, 5 6 14, 7 8 15))"_s << u"Point Z( 7 8 16)"_s << -1;
  QTest::newRow( "compound curve m match" ) << u"COMPOUNDCURVE M((1 1 11, 2 3 12, 3 4 13),(3 4 13, 5 6 14, 7 8 15))"_s << u"Point M( 7 8 15)"_s << 4;
  QTest::newRow( "compound curve m nomatch" ) << u"COMPOUNDCURVE M((1 1 11, 2 3 12, 3 4 13),(3 4 13, 5 6 14, 7 8 15))"_s << u"Point M( 7 8 16)"_s << -1;
  QTest::newRow( "compound curve zm match" ) << u"COMPOUNDCURVE ZM((1 1 11 22, 2 3 12 23, 3 4 13 24),(3 4 13 24, 5 6 14 25, 7 8 15 26))"_s << u"Point ZM( 7 8 15 26)"_s << 4;
  QTest::newRow( "compound curve zm nomatch z" ) << u"COMPOUNDCURVE ZM((1 1 11 22, 2 3 12 23, 3 4 13 24),(3 4 13 24, 5 6 14 25, 7 8 15 26))"_s << u"Point ZM( 7 8 16 26)"_s << -1;
  QTest::newRow( "compound curve zm nomatch m" ) << u"COMPOUNDCURVE ZM((1 1 11 22, 2 3 12 23, 3 4 13 24),(3 4 13 24, 5 6 14 25, 7 8 15 26))"_s << u"Point ZM( 7 8 15 27)"_s << -1;
}

void TestQgsGeometry::curveIndexOf()
{
  QFETCH( QString, curve );
  QFETCH( QString, point );
  QFETCH( int, expected );

  QgsGeometry g = QgsGeometry::fromWkt( curve );
  QgsPoint p;
  p.fromWkt( point );
  QCOMPARE( qgsgeometry_cast<const QgsCurve *>( g.constGet() )->indexOf( p ), expected );
}

void TestQgsGeometry::splitCurve_data()
{
  QTest::addColumn<QString>( "wkt" );
  QTest::addColumn<int>( "vertex" );
  QTest::addColumn<QString>( "curve1" );
  QTest::addColumn<QString>( "curve2" );

  QTest::newRow( "linestring empty" ) << u"LINESTRING()"_s << 0 << u"LineString EMPTY"_s << u"LineString EMPTY"_s;
  QTest::newRow( "linestring empty 1" ) << u"LINESTRING()"_s << 1 << u"LineString EMPTY"_s << u"LineString EMPTY"_s;
  QTest::newRow( "linestring one vertex 0" ) << u"LINESTRING( 1 2)"_s << 0 << u"LineString (1 2)"_s << u"LineString EMPTY"_s;
  QTest::newRow( "linestring one vertex 1 " ) << u"LINESTRING( 1 2)"_s << 1 << u"LineString (1 2)"_s << u"LineString EMPTY"_s;
  QTest::newRow( "linestring one vertex 2" ) << u"LINESTRING( 1 2)"_s << 2 << u"LineString (1 2)"_s << u"LineString EMPTY"_s;
  QTest::newRow( "linestring two 0" ) << u"LINESTRING( 1 2, 2 3)"_s << 0 << u"LineString EMPTY"_s << u"LineString (1 2, 2 3)"_s;
  QTest::newRow( "linestring two 1" ) << u"LINESTRING( 1 2, 2 3)"_s << 1 << u"LineString (1 2, 2 3)"_s << u"LineString EMPTY"_s;
  QTest::newRow( "linestring two 2" ) << u"LINESTRING( 1 2, 2 3)"_s << 2 << u"LineString (1 2, 2 3)"_s << u"LineString EMPTY"_s;
  QTest::newRow( "linestring three 0" ) << u"LINESTRING( 1 2, 2 3, 3 4)"_s << 0 << u"LineString EMPTY"_s << u"LineString (1 2, 2 3, 3 4)"_s;
  QTest::newRow( "linestring three 1" ) << u"LINESTRING( 1 2, 2 3, 3 4)"_s << 1 << u"LineString (1 2, 2 3)"_s << u"LineString (2 3, 3 4)"_s;
  QTest::newRow( "linestring three 2" ) << u"LINESTRING( 1 2, 2 3, 3 4)"_s << 2 << u"LineString (1 2, 2 3, 3 4)"_s << u"LineString EMPTY"_s;
  QTest::newRow( "linestring three 3" ) << u"LINESTRING( 1 2, 2 3, 3 4)"_s << 3 << u"LineString (1 2, 2 3, 3 4)"_s << u"LineString EMPTY"_s;
  QTest::newRow( "linestring four 0" ) << u"LINESTRING( 1 2, 2 3, 3 4, 5 6)"_s << 0 << u"LineString EMPTY"_s << u"LineString (1 2, 2 3, 3 4, 5 6)"_s;
  QTest::newRow( "linestring four 1" ) << u"LINESTRING( 1 2, 2 3, 3 4, 5 6)"_s << 1 << u"LineString (1 2, 2 3)"_s << u"LineString (2 3, 3 4, 5 6)"_s;
  QTest::newRow( "linestring four 2" ) << u"LINESTRING( 1 2, 2 3, 3 4, 5 6)"_s << 2 << u"LineString (1 2, 2 3, 3 4)"_s << u"LineString (3 4, 5 6)"_s;
  QTest::newRow( "linestring four 3" ) << u"LINESTRING( 1 2, 2 3, 3 4, 5 6)"_s << 3 << u"LineString (1 2, 2 3, 3 4, 5 6)"_s << u"LineString EMPTY"_s;
  QTest::newRow( "linestringz" ) << u"LINESTRING Z( 1 2 11, 2 3 12, 3 4 13, 5 6 14)"_s << 1 << u"LineString Z (1 2 11, 2 3 12)"_s << u"LineString Z (2 3 12, 3 4 13, 5 6 14)"_s;
  QTest::newRow( "linestringm" ) << u"LINESTRING M( 1 2 11, 2 3 12, 3 4 13, 5 6 14)"_s << 1 << u"LineString M (1 2 11, 2 3 12)"_s << u"LineString M (2 3 12, 3 4 13, 5 6 14)"_s;
  QTest::newRow( "linestringzm" ) << u"LINESTRING ZM( 1 2 11 21, 2 3 12 22, 3 4 13 23, 5 6 14 24)"_s << 1 << u"LineString ZM (1 2 11 21, 2 3 12 22)"_s << u"LineString ZM (2 3 12 22, 3 4 13 23, 5 6 14 24)"_s;

  QTest::newRow( "CircularString empty" ) << u"CircularString()"_s << 0 << u"CircularString EMPTY"_s << u"CircularString EMPTY"_s;
  QTest::newRow( "CircularString empty 1" ) << u"CircularString()"_s << 1 << u"CircularString EMPTY"_s << u"CircularString EMPTY"_s;
  QTest::newRow( "CircularString one vertex 0" ) << u"CircularString( 1 2)"_s << 0 << u"CircularString (1 2)"_s << u"CircularString EMPTY"_s;
  QTest::newRow( "CircularString one vertex 1 " ) << u"CircularString( 1 2)"_s << 1 << u"CircularString (1 2)"_s << u"CircularString EMPTY"_s;
  QTest::newRow( "CircularString one vertex 2" ) << u"CircularString( 1 2)"_s << 2 << u"CircularString (1 2)"_s << u"CircularString EMPTY"_s;
  QTest::newRow( "CircularString three 0" ) << u"CircularString( 1 2, 2 3, 3 4)"_s << 0 << u"CircularString EMPTY"_s << u"CircularString (1 2, 2 3, 3 4)"_s;
  QTest::newRow( "CircularString three 1" ) << u"CircularString( 1 2, 2 3, 3 4)"_s << 1 << u"CircularString (1 2, 2 3)"_s << u"CircularString (2 3, 3 4)"_s;
  QTest::newRow( "CircularString three 2" ) << u"CircularString( 1 2, 2 3, 3 4)"_s << 2 << u"CircularString (1 2, 2 3, 3 4)"_s << u"CircularString EMPTY"_s;
  QTest::newRow( "CircularString three 3" ) << u"CircularString( 1 2, 2 3, 3 4)"_s << 3 << u"CircularString (1 2, 2 3, 3 4)"_s << u"CircularString EMPTY"_s;
  QTest::newRow( "CircularString five 0" ) << u"CircularString( 1 2, 2 3, 3 4, 5 6, 7 8)"_s << 0 << u"CircularString EMPTY"_s << u"CircularString (1 2, 2 3, 3 4, 5 6, 7 8)"_s;
  QTest::newRow( "CircularString five 1" ) << u"CircularString( 1 2, 2 3, 3 4, 5 6, 7 8)"_s << 1 << u"CircularString (1 2, 2 3)"_s << u"CircularString (2 3, 3 4, 5 6, 7 8)"_s;
  QTest::newRow( "CircularString five 2" ) << u"CircularString( 1 2, 2 3, 3 4, 5 6, 7 8)"_s << 2 << u"CircularString (1 2, 2 3, 3 4)"_s << u"CircularString (3 4, 5 6, 7 8)"_s;
  QTest::newRow( "CircularString five 3" ) << u"CircularString( 1 2, 2 3, 3 4, 5 6, 7 8)"_s << 3 << u"CircularString (1 2, 2 3, 3 4, 5 6)"_s << u"CircularString (5 6, 7 8)"_s;
  QTest::newRow( "CircularString five 4" ) << u"CircularString( 1 2, 2 3, 3 4, 5 6, 7 8)"_s << 4 << u"CircularString (1 2, 2 3, 3 4, 5 6, 7 8)"_s << u"CircularString EMPTY"_s;
  QTest::newRow( "CircularStringz" ) << u"CircularString Z( 1 2 11, 2 3 12, 3 4 13, 5 6 14, 7 8 15)"_s << 1 << u"CircularString Z (1 2 11, 2 3 12)"_s << u"CircularString Z (2 3 12, 3 4 13, 5 6 14, 7 8 15)"_s;
  QTest::newRow( "CircularStringm" ) << u"CircularString M( 1 2 11, 2 3 12, 3 4 13, 5 6 14, 7 8 15)"_s << 1 << u"CircularString M (1 2 11, 2 3 12)"_s << u"CircularString M (2 3 12, 3 4 13, 5 6 14, 7 8 15)"_s;
  QTest::newRow( "CircularStringzm" )
    << u"CircularString ZM( 1 2 11 21, 2 3 12 22, 3 4 13 23, 5 6 14 24, 7 8 15 25)"_s
    << 1
    << u"CircularString ZM (1 2 11 21, 2 3 12 22)"_s
    << u"CircularString ZM (2 3 12 22, 3 4 13 23, 5 6 14 24, 7 8 15 25)"_s;

  QTest::newRow( "CompoundCurve empty" ) << u"CompoundCurve()"_s << 0 << u"CompoundCurve EMPTY"_s << u"CompoundCurve EMPTY"_s;
  QTest::newRow( "CompoundCurve 0" )
    << u"CompoundCurve((1 2, 3 4, 5 6),CircularString(5 6, 7 8, 9 10, 11 12, 13 14))"_s
    << 0
    << u"CompoundCurve EMPTY"_s
    << u"CompoundCurve ((1 2, 3 4, 5 6),CircularString (5 6, 7 8, 9 10, 11 12, 13 14))"_s;
  QTest::newRow( "CompoundCurve 1" )
    << u"CompoundCurve((1 2, 3 4, 5 6),CircularString(5 6, 7 8, 9 10, 11 12, 13 14))"_s
    << 1
    << u"CompoundCurve ((1 2, 3 4))"_s
    << u"CompoundCurve ((3 4, 5 6),CircularString (5 6, 7 8, 9 10, 11 12, 13 14))"_s;
  QTest::newRow( "CompoundCurve 2" )
    << u"CompoundCurve((1 2, 3 4, 5 6),CircularString(5 6, 7 8, 9 10, 11 12, 13 14))"_s
    << 2
    << u"CompoundCurve ((1 2, 3 4, 5 6))"_s
    << u"CompoundCurve (CircularString (5 6, 7 8, 9 10, 11 12, 13 14))"_s;
  QTest::newRow( "CompoundCurve 4" )
    << u"CompoundCurve((1 2, 3 4, 5 6),CircularString(5 6, 7 8, 9 10, 11 12, 13 14))"_s
    << 4
    << u"CompoundCurve ((1 2, 3 4, 5 6),CircularString (5 6, 7 8, 9 10))"_s
    << u"CompoundCurve (CircularString (9 10, 11 12, 13 14))"_s;
  QTest::newRow( "CompoundCurve 6" )
    << u"CompoundCurve((1 2, 3 4, 5 6), CircularString(5 6, 7 8, 9 10, 11 12, 13 14))"_s
    << 6
    << u"CompoundCurve ((1 2, 3 4, 5 6),CircularString (5 6, 7 8, 9 10, 11 12, 13 14))"_s
    << u"CompoundCurve EMPTY"_s;
  QTest::newRow( "CompoundCurve 10" )
    << u"CompoundCurve((1 2, 3 4, 5 6), CircularString(5 6, 7 8, 9 10, 11 12, 13 14))"_s
    << 10
    << u"CompoundCurve ((1 2, 3 4, 5 6),CircularString (5 6, 7 8, 9 10, 11 12, 13 14))"_s
    << u"CompoundCurve EMPTY"_s;
  QTest::newRow( "CompoundCurve three parts 6" )
    << u"CompoundCurve((1 2, 3 4, 5 6), CircularString(5 6, 7 8, 9 10, 11 12, 13 14), (13 14, 15 16, 17 18))"_s
    << 6
    << u"CompoundCurve ((1 2, 3 4, 5 6),CircularString (5 6, 7 8, 9 10, 11 12, 13 14))"_s
    << u"CompoundCurve ((13 14, 15 16, 17 18))"_s;
  QTest::newRow( "CompoundCurve three parts 7" )
    << u"CompoundCurve((1 2, 3 4, 5 6), CircularString(5 6, 7 8, 9 10, 11 12, 13 14), (13 14, 15 16, 17 18))"_s
    << 7
    << u"CompoundCurve ((1 2, 3 4, 5 6),CircularString (5 6, 7 8, 9 10, 11 12, 13 14),(13 14, 15 16))"_s
    << u"CompoundCurve ((15 16, 17 18))"_s;
  QTest::newRow( "CompoundCurve three parts 7" )
    << u"CompoundCurve((1 2, 3 4, 5 6), CircularString(5 6, 7 8, 9 10, 11 12, 13 14), (13 14, 15 16, 17 18))"_s
    << 8
    << u"CompoundCurve ((1 2, 3 4, 5 6),CircularString (5 6, 7 8, 9 10, 11 12, 13 14),(13 14, 15 16, 17 18))"_s
    << u"CompoundCurve EMPTY"_s;
  QTest::newRow( "CompoundCurve three parts 1" )
    << u"CompoundCurve((1 2, 3 4, 5 6), CircularString(5 6, 7 8, 9 10, 11 12, 13 14), (13 14, 15 16, 17 18))"_s
    << 1
    << u"CompoundCurve ((1 2, 3 4))"_s
    << u"CompoundCurve ((3 4, 5 6),CircularString (5 6, 7 8, 9 10, 11 12, 13 14),(13 14, 15 16, 17 18))"_s;
}

void TestQgsGeometry::splitCurve()
{
  QFETCH( QString, wkt );
  QFETCH( int, vertex );
  QFETCH( QString, curve1 );
  QFETCH( QString, curve2 );

  QgsGeometry curve( QgsGeometry::fromWkt( wkt ) );
  auto [p1, p2] = qgsgeometry_cast<const QgsCurve *>( curve.constGet() )->splitCurveAtVertex( vertex );
  QCOMPARE( p1->asWkt(), curve1 );
  QCOMPARE( p2->asWkt(), curve2 );
}

void TestQgsGeometry::splitToDisjointXYParts()
{
  QgsLineString onePartLine( QgsPoint( 1.0, 1.0 ), QgsPoint( 2.0, 2.0 ) );
  QVector<QgsLineString *> onePartParts = onePartLine.splitToDisjointXYParts();
  QCOMPARE( onePartParts.size(), 1 );
  QCOMPARE( onePartParts[0]->asWkt(), onePartLine.asWkt() );
  for ( QgsLineString *part : onePartParts )
    delete part;

  QgsLineString onePointLine( QVector<QgsPoint> { QgsPoint( 1.0, 1.0 ) } );
  QVector<QgsLineString *> onePointParts = onePointLine.splitToDisjointXYParts();
  QCOMPARE( onePointParts.size(), 1 );
  QCOMPARE( onePointParts[0]->asWkt(), onePointLine.asWkt() );
  for ( QgsLineString *part : onePointParts )
    delete part;

  QgsLineString emptyLine( QVector<QgsPoint> {} );
  QVector<QgsLineString *> emptyParts = emptyLine.splitToDisjointXYParts();
  QCOMPARE( emptyParts.size(), 1 );
  QCOMPARE( emptyParts[0]->asWkt(), emptyLine.asWkt() );
  for ( QgsLineString *part : emptyParts )
    delete part;

  QgsLineString triangle( QVector<QgsPoint> { QgsPoint( 0.0, 0.0 ), QgsPoint( 1.0, 0.0 ), QgsPoint( 1.0, 1.0 ), QgsPoint( 0.0, 0.0 ) } );
  QVector<QgsLineString *> triangleParts = triangle.splitToDisjointXYParts();
  QCOMPARE( triangleParts.size(), 2 );
  QCOMPARE( triangleParts[0]->asWkt(), "LineString (0 0, 1 0, 1 1)" );
  QCOMPARE( triangleParts[1]->asWkt(), "LineString (1 1, 0 0)" );
  for ( QgsLineString *part : triangleParts )
    delete part;
}

void TestQgsGeometry::fromBox3d()
{
  QgsBox3D box3d( 1.0, 2.0, 3.0, 4.0, 5.0, 6.0 );
  QgsGeometry result( QgsGeometry::fromBox3D( box3d ) );
  QCOMPARE( result.asWkt(), "PolyhedralSurface Z (((1 2 3, 1 5 3, 4 5 3, 4 2 3, 1 2 3)),((1 2 3, 1 5 3, 1 5 6, 1 2 6, 1 2 3)),((1 2 3, 4 2 3, 4 2 6, 1 2 6, 1 2 3)),((4 5 6, 4 2 6, 1 2 6, 1 5 6, 4 5 6)),((4 5 6, 4 2 6, 4 2 3, 4 5 3, 4 5 6)),((4 5 6, 4 5 3, 1 5 3, 1 5 6, 4 5 6)))" );
}

void TestQgsGeometry::fromPoint()
{
  QgsPoint point( 1.0, 2.0, 3.0 );
  QgsGeometry result( QgsGeometry::fromPoint( point ) );
  QCOMPARE( result.wkbType(), Qgis::WkbType::PointZ );
  QgsPoint resultPoint = result.vertexAt( 0 );
  QCOMPARE( resultPoint, point );
}

void TestQgsGeometry::fromQgsPointXY()
{
  QgsPointXY point( 1.0, 2.0 );
  QgsGeometry result( QgsGeometry::fromPointXY( point ) );
  QCOMPARE( result.wkbType(), Qgis::WkbType::Point );
  QgsPointXY resultPoint = result.asPoint();
  QCOMPARE( resultPoint, point );
}

void TestQgsGeometry::fromQPoint()
{
  QPointF point( 1.0, 2.0 );
  QgsGeometry result( QgsGeometry::fromQPointF( point ) );
  QCOMPARE( result.wkbType(), Qgis::WkbType::Point );
  QgsPointXY resultPoint = result.asPoint();
  QCOMPARE( resultPoint.x(), 1.0 );
  QCOMPARE( resultPoint.y(), 2.0 );
}

void TestQgsGeometry::fromQPolygonF()
{
  //test with a polyline
  QPolygonF polyline;
  polyline << QPointF( 1.0, 2.0 ) << QPointF( 4.0, 6.0 ) << QPointF( 4.0, 3.0 ) << QPointF( 2.0, 2.0 );
  QgsGeometry result( QgsGeometry::fromQPolygonF( polyline ) );
  QCOMPARE( result.wkbType(), Qgis::WkbType::LineString );
  QgsPolylineXY resultLine = result.asPolyline();
  QCOMPARE( resultLine.size(), 4 );
  QCOMPARE( resultLine.at( 0 ), QgsPointXY( 1.0, 2.0 ) );
  QCOMPARE( resultLine.at( 1 ), QgsPointXY( 4.0, 6.0 ) );
  QCOMPARE( resultLine.at( 2 ), QgsPointXY( 4.0, 3.0 ) );
  QCOMPARE( resultLine.at( 3 ), QgsPointXY( 2.0, 2.0 ) );

  //test with a closed polygon
  QPolygonF polygon;
  polygon << QPointF( 1.0, 2.0 ) << QPointF( 4.0, 6.0 ) << QPointF( 4.0, 3.0 ) << QPointF( 2.0, 2.0 ) << QPointF( 1.0, 2.0 );
  QgsGeometry result2( QgsGeometry::fromQPolygonF( polygon ) );
  QCOMPARE( result2.wkbType(), Qgis::WkbType::Polygon );
  QgsPolygonXY resultPolygon = result2.asPolygon();
  QCOMPARE( resultPolygon.size(), 1 );
  QCOMPARE( resultPolygon.at( 0 ).at( 0 ), QgsPointXY( 1.0, 2.0 ) );
  QCOMPARE( resultPolygon.at( 0 ).at( 1 ), QgsPointXY( 4.0, 6.0 ) );
  QCOMPARE( resultPolygon.at( 0 ).at( 2 ), QgsPointXY( 4.0, 3.0 ) );
  QCOMPARE( resultPolygon.at( 0 ).at( 3 ), QgsPointXY( 2.0, 2.0 ) );
  QCOMPARE( resultPolygon.at( 0 ).at( 4 ), QgsPointXY( 1.0, 2.0 ) );
}

void TestQgsGeometry::fromPolyline()
{
  QgsPolyline polyline;
  QgsGeometry fromPolyline = QgsGeometry::fromPolyline( polyline );
  QVERIFY( fromPolyline.isEmpty() );
  QCOMPARE( fromPolyline.wkbType(), Qgis::WkbType::LineString );
  polyline << QgsPoint( 10, 20 ) << QgsPoint( 30, 40 );
  fromPolyline = QgsGeometry::fromPolyline( polyline );
  QCOMPARE( fromPolyline.asWkt(), u"LineString (10 20, 30 40)"_s );
  QgsPolyline polyline3d;
  polyline3d << QgsPoint( Qgis::WkbType::PointZ, 10, 20, 100 ) << QgsPoint( Qgis::WkbType::PointZ, 30, 40, 200 );
  fromPolyline = QgsGeometry::fromPolyline( polyline3d );
  QCOMPARE( fromPolyline.asWkt(), u"LineString Z (10 20 100, 30 40 200)"_s );
  QgsPolyline polylineM;
  polylineM << QgsPoint( Qgis::WkbType::PointM, 10, 20, 0, 100 ) << QgsPoint( Qgis::WkbType::PointM, 30, 40, 0, 200 );
  fromPolyline = QgsGeometry::fromPolyline( polylineM );
  QCOMPARE( fromPolyline.asWkt(), u"LineString M (10 20 100, 30 40 200)"_s );
  QgsPolyline polylineZM;
  polylineZM << QgsPoint( Qgis::WkbType::PointZM, 10, 20, 4, 100 ) << QgsPoint( Qgis::WkbType::PointZM, 30, 40, 5, 200 );
  fromPolyline = QgsGeometry::fromPolyline( polylineZM );
  QCOMPARE( fromPolyline.asWkt(), u"LineString ZM (10 20 4 100, 30 40 5 200)"_s );
}

void TestQgsGeometry::fromRect()
{
  QgsRectangle rectNull;

  QgsGeometry fromRect = QgsGeometry::fromRect( rectNull );
  QVERIFY( fromRect.isNull() );

  fromRect = QgsGeometry::fromRect( QgsRectangle( 1, 2, 3, 4 ) );
  QCOMPARE( fromRect.asWkt(), u"Polygon ((1 2, 3 2, 3 4, 1 4, 1 2))"_s );
}

void TestQgsGeometry::asQPointF()
{
  QPointF point( 1.0, 2.0 );
  QgsGeometry geom( QgsGeometry::fromQPointF( point ) );
  QPointF resultPoint = geom.asQPointF();
  QCOMPARE( resultPoint, point );

  //non point geom
  QPointF badPoint = mpPolygonGeometryA.asQPointF();
  QVERIFY( badPoint.isNull() );
}

void TestQgsGeometry::asQPolygonF()
{
  QgsPointXY point1 = QgsPointXY( 20.0, 20.0 );
  QgsPointXY point2 = QgsPointXY( 80.0, 20.0 );
  QgsPointXY point3 = QgsPointXY( 80.0, 80.0 );
  QgsPointXY point4 = QgsPointXY( 20.0, 80.0 );

  QgsGeometry polygonGeometryA = QgsGeometry::fromPolygonXY( QgsPolygonXY() << ( QgsPolylineXY() << point1 << point2 << point3 << point4 << point1 ) );

  //test polygon
  QPolygonF fromPoly = polygonGeometryA.asQPolygonF();
  QVERIFY( fromPoly.isClosed() );
  QCOMPARE( fromPoly.size(), 5 );
  QCOMPARE( fromPoly.at( 0 ).x(), point1.x() );
  QCOMPARE( fromPoly.at( 0 ).y(), point1.y() );
  QCOMPARE( fromPoly.at( 1 ).x(), point2.x() );
  QCOMPARE( fromPoly.at( 1 ).y(), point2.y() );
  QCOMPARE( fromPoly.at( 2 ).x(), point3.x() );
  QCOMPARE( fromPoly.at( 2 ).y(), point3.y() );
  QCOMPARE( fromPoly.at( 3 ).x(), point4.x() );
  QCOMPARE( fromPoly.at( 3 ).y(), point4.y() );
  QCOMPARE( fromPoly.at( 4 ).x(), point1.x() );
  QCOMPARE( fromPoly.at( 4 ).y(), point1.y() );

  //test polyline
  QgsPolylineXY testline;
  testline << point1 << point2 << point3;
  QgsGeometry lineGeom( QgsGeometry::fromPolylineXY( testline ) );
  QPolygonF fromLine = lineGeom.asQPolygonF();
  QVERIFY( !fromLine.isClosed() );
  QCOMPARE( fromLine.size(), 3 );
  QCOMPARE( fromLine.at( 0 ).x(), point1.x() );
  QCOMPARE( fromLine.at( 0 ).y(), point1.y() );
  QCOMPARE( fromLine.at( 1 ).x(), point2.x() );
  QCOMPARE( fromLine.at( 1 ).y(), point2.y() );
  QCOMPARE( fromLine.at( 2 ).x(), point3.x() );
  QCOMPARE( fromLine.at( 2 ).y(), point3.y() );

  //test a bad geometry
  QgsGeometry badGeom( QgsGeometry::fromPointXY( point1 ) );
  QPolygonF fromBad = badGeom.asQPolygonF();
  QVERIFY( fromBad.isEmpty() );

  // test a multipolygon
  QPolygonF res = QgsGeometry::fromWkt( u"MultiPolygon (((0 0, 10 0, 10 10, 0 10, 0 0 )),((2 2, 4 2, 4 4, 2 4, 2 2)))"_s ).asQPolygonF();
  QVERIFY( res.isClosed() );
  QCOMPARE( res.size(), 5 );
  QCOMPARE( res.at( 0 ).x(), 0.0 );
  QCOMPARE( res.at( 0 ).y(), 0.0 );
  QCOMPARE( res.at( 1 ).x(), 10.0 );
  QCOMPARE( res.at( 1 ).y(), 0.0 );
  QCOMPARE( res.at( 2 ).x(), 10.0 );
  QCOMPARE( res.at( 2 ).y(), 10.0 );
  QCOMPARE( res.at( 3 ).x(), 0.0 );
  QCOMPARE( res.at( 3 ).y(), 10.0 );
  QCOMPARE( res.at( 4 ).x(), 0.0 );
  QCOMPARE( res.at( 4 ).y(), 0.0 );

  // test a multilinestring
  res = QgsGeometry::fromWkt( u"MultiLineString((0 0, 10 0, 10 10, 0 10 ),(2 2, 4 2, 4 4, 2 4))"_s ).asQPolygonF();
  QVERIFY( !res.isClosed() );
  QCOMPARE( res.size(), 4 );
  QCOMPARE( res.at( 0 ).x(), 0.0 );
  QCOMPARE( res.at( 0 ).y(), 0.0 );
  QCOMPARE( res.at( 1 ).x(), 10.0 );
  QCOMPARE( res.at( 1 ).y(), 0.0 );
  QCOMPARE( res.at( 2 ).x(), 10.0 );
  QCOMPARE( res.at( 2 ).y(), 10.0 );
  QCOMPARE( res.at( 3 ).x(), 0.0 );
  QCOMPARE( res.at( 3 ).y(), 10.0 );
}

void TestQgsGeometry::comparePolylines()
{
  QgsPointXY point1 = QgsPointXY( 20.0, 20.0 );
  QgsPointXY point2 = QgsPointXY( 80.0, 20.0 );
  QgsPointXY point3 = QgsPointXY( 80.0, 80.0 );
  QgsPointXY point4 = QgsPointXY( 20.0, 80.0 );
  QgsPointXY pointA = QgsPointXY( 40.0, 40.0 );

  QgsPolylineXY line1;
  line1 << point1 << point2 << point3;
  QgsPolylineXY line2;
  line2 << point1 << point2 << point3;
  QVERIFY( QgsGeometry::compare( line1, line2 ) );

  //different number of nodes
  QgsPolylineXY line3;
  line3 << point1 << point2 << point3 << point4;
  QVERIFY( !QgsGeometry::compare( line1, line3 ) );

  //different nodes
  QgsPolylineXY line4;
  line3 << point1 << pointA << point3 << point4;
  QVERIFY( !QgsGeometry::compare( line3, line4 ) );
}

void TestQgsGeometry::comparePolygons()
{
  QgsPointXY point1 = QgsPointXY( 20.0, 20.0 );
  QgsPointXY point2 = QgsPointXY( 80.0, 20.0 );
  QgsPointXY point3 = QgsPointXY( 80.0, 80.0 );
  QgsPointXY point4 = QgsPointXY( 20.0, 80.0 );
  QgsPointXY pointA = QgsPointXY( 40.0, 40.0 );
  QgsPointXY pointB = QgsPointXY( 100.0, 40.0 );

  QgsPolylineXY ring1;
  ring1 << point1 << point2 << point3 << point1;
  QgsPolylineXY ring2;
  ring2 << point4 << pointA << pointB << point4;
  QgsPolygonXY poly1;
  poly1 << ring1 << ring2;
  QgsPolygonXY poly2;
  poly2 << ring1 << ring2;
  QVERIFY( QgsGeometry::compare( poly1, poly2 ) );

  //different number of rings
  QgsPolygonXY poly3;
  poly3 << ring1;
  QVERIFY( !QgsGeometry::compare( poly1, poly3 ) );

  //different rings
  QgsPolygonXY poly4;
  poly4 << ring2;
  QVERIFY( !QgsGeometry::compare( poly3, poly4 ) );
}

#if defined( __clang__ ) || defined( __GNUG__ )
#include <cxxabi.h>
#include <ctime>

QString generateSpacesString( int numberOfSpace )
{
  QStringList spaces;
  spaces << QString( " " ) << QString( "\t" ) << QString( "\n" ) << QString( "\r" );

  QString ret;
  for ( int i = 0; i < numberOfSpace; ++i )
  {
    int r = rand() % ( spaces.count() );
    ret += spaces.at( r );
  }
  return ret;
}

#endif
// Helper function (in anonymous namespace to prevent possible link with the extirior)
namespace
{
  template<typename T> inline void testCreateEmptyWithSameType()
  {
    std::unique_ptr<QgsAbstractGeometry> geom { new T() };
    std::unique_ptr<QgsAbstractGeometry> geomResult { new T() };
    std::unique_ptr<QgsAbstractGeometry> created { TestQgsGeometry::createEmpty( geom.get() ) };
    QVERIFY( created->isEmpty() );
#if defined( __clang__ ) || defined( __GNUG__ )
    srand( ( unsigned ) time( nullptr ) );

    const std::type_info &ti = typeid( T );
    int status;
    char *realname = abi::__cxa_demangle( ti.name(), nullptr, nullptr, &status );

    QString type = realname;
    // remove Qgs prefix
    type = type.right( type.count() - 3 );
    QStringList extensionZM;
    extensionZM << QString() << QString( "Z" ) << QString( "M" ) << QString( "ZM" ) << QString( " Z" ) << QString( " M" ) << QString( " ZM" ) << QString( "Z M" ) << QString( " Z M" );
    for ( const QString &ext : extensionZM )
    {
      QString wkt = type + ext;
      QString result = wkt + " EMPTY"_L1;

      QStringList emptyStringList;
      emptyStringList << QString( "EMPTY" ) << QString( "Empty" ) << QString( "empty" ) << QString( "EmptY" ) << QString( "EmPtY" );
      for ( int i = 0; i < 10; ++i )
      {
        QString spacesBefore = generateSpacesString( i );
        QString spacesMiddle = i == 0 ? u" "_s : generateSpacesString( i );
        QString spacesAfter = generateSpacesString( i );
        for ( int j = 0; j < emptyStringList.count(); ++j )
        {
          QString generatedWkt = spacesBefore + wkt + spacesMiddle + emptyStringList.at( j ) + spacesAfter;

          QgsGeometry gWkt = QgsGeometry::fromWkt( generatedWkt );

          QVERIFY( geom->fromWkt( generatedWkt ) );
          QVERIFY( geomResult->fromWkt( result ) );
          QCOMPARE( geom->asWkt(), geomResult->asWkt() );
        }
      }
    }
    free( realname );
#endif


    // Check that it is the correct type
    QVERIFY( static_cast<T *>( created.get() ) != nullptr );
  }
} // namespace

void TestQgsGeometry::createEmptyWithSameType()
{
  testCreateEmptyWithSameType<QgsCircularString>();
  testCreateEmptyWithSameType<QgsCompoundCurve>();
  testCreateEmptyWithSameType<QgsLineString>();
  testCreateEmptyWithSameType<QgsGeometryCollection>();
  testCreateEmptyWithSameType<QgsMultiCurve>();
  testCreateEmptyWithSameType<QgsMultiLineString>();
  testCreateEmptyWithSameType<QgsMultiPoint>();
  testCreateEmptyWithSameType<QgsMultiSurface>();
  testCreateEmptyWithSameType<QgsPoint>();
  testCreateEmptyWithSameType<QgsCurvePolygon>();
  testCreateEmptyWithSameType<QgsPolygon>();
  testCreateEmptyWithSameType<QgsTriangle>();
}

void TestQgsGeometry::compareTo_data()
{
  QTest::addColumn<QString>( "geom1" );
  QTest::addColumn<QString>( "geom2" );
  QTest::addColumn<int>( "expected" );

  QTest::newRow( "point vs multipoint" ) << u"POINT( 1 2 )"_s << u"MULTIPOINT((1 2))"_s << -1;
  QTest::newRow( "multipoint vs point" ) << u"MULTIPOINT((1 2))"_s << u"POINT( 1 2 )"_s << 1;
  QTest::newRow( "empty point vs empty point" ) << u"POINT EMPTY"_s << u"POINT EMPTY"_s << 0;
  QTest::newRow( "empty point vs non-empty point" ) << u"POINT EMPTY"_s << u"POINT (1 2)"_s << -1;
  QTest::newRow( "non-empty point vs empty point" ) << u"POINT (1 2)"_s << u"POINT EMPTY"_s << 1;
  QTest::newRow( "point vs point" ) << u"POINT( 1 2 )"_s << u"POINT(1 2)"_s << 0;
  QTest::newRow( "point vs point greater x" ) << u"POINT( 2 2 )"_s << u"POINT(1 2)"_s << 1;
  QTest::newRow( "point vs point lesser x" ) << u"POINT( 0 2 )"_s << u"POINT(1 2)"_s << -1;
  QTest::newRow( "point vs point greater y" ) << u"POINT( 1 3 )"_s << u"POINT(1 2)"_s << 1;
  QTest::newRow( "point vs point lesser y" ) << u"POINT( 1 1 )"_s << u"POINT(1 2)"_s << -1;
  QTest::newRow( "point vs point first with z" ) << u"POINTZ( 2 1 3 )"_s << u"POINT(2 1)"_s << 1;
  QTest::newRow( "point vs point second with z" ) << u"POINT( 2 1 )"_s << u"POINTZ(2 1 3)"_s << -1;
  QTest::newRow( "point vs point equal z" ) << u"POINTZ( 2 1 3 )"_s << u"POINTZ(2 1 3)"_s << 0;
  QTest::newRow( "point vs point greater z" ) << u"POINTZ( 2 1 4 )"_s << u"POINTZ(2 1 3)"_s << 1;
  QTest::newRow( "point vs point lower z" ) << u"POINTZ(2 1 2)"_s << u"POINTZ(2 1 3)"_s << -1;
  QTest::newRow( "point vs point first with m" ) << u"POINTM( 2 1 3 )"_s << u"POINT(2 1)"_s << 1;
  QTest::newRow( "point vs point second with m" ) << u"POINT( 2 1 )"_s << u"POINTM(2 1 3)"_s << -1;
  QTest::newRow( "point vs point equal m" ) << u"POINTM( 2 1 3 )"_s << u"POINTM(2 1 3)"_s << 0;
  QTest::newRow( "point vs point greater m" ) << u"POINTM( 2 1 4 )"_s << u"POINTM(2 1 3)"_s << 1;
  QTest::newRow( "point vs point lower m" ) << u"POINTM(2 1 2)"_s << u"POINTM(2 1 3)"_s << -1;
  QTest::newRow( "point vs point first with z second with m" ) << u"POINTZ( 2 1 3 )"_s << u"POINTM(2 1 3)"_s << 1;
  QTest::newRow( "point vs point first with m second with z" ) << u"POINTM( 2 1 3 )"_s << u"POINTZ(2 1 3)"_s << -1;
  QTest::newRow( "point vs point zm" ) << u"POINTZM( 2 1 3 4 )"_s << u"POINTZM(2 1 4 4)"_s << -1;
  QTest::newRow( "point vs point zm second" ) << u"POINTZM( 2 1 3 4 )"_s << u"POINTM(2 1 3 5)"_s << -1;
  QTest::newRow( "linestring empty vs polygon empty" ) << u"LINESTRING()"_s << u"POLYGON(())"_s << -1;
  QTest::newRow( "polygon empty vs linesting empty" ) << u"POLYGON(())"_s << u"LINESTRING(())"_s << 1;
  QTest::newRow( "linestring empty vs non empty" ) << u"LINESTRING()"_s << u"LINESTRING(1 1, 2 2)"_s << -1;
  QTest::newRow( "linestring non empty vs empty" ) << u"LINESTRING( 1 1, 2 2)"_s << u"LINESTRING()"_s << 1;
  QTest::newRow( "linestring empty vs empty" ) << u"LINESTRING()"_s << u"LINESTRING()"_s << 0;
  QTest::newRow( "linestring equal" ) << u"LINESTRING( 1 1, 2 2)"_s << u"LINESTRING( 1 1, 2 2)"_s << 0;
  QTest::newRow( "linestring longer vs shorter" ) << u"LINESTRING( 1 1, 2 2, 3 3)"_s << u"LINESTRING( 1 1, 2 2)"_s << 1;
  QTest::newRow( "linestring shorter vs longer" ) << u"LINESTRING( 1 1, 2 2)"_s << u"LINESTRING( 1 1, 2 2, 3 3)"_s << -1;
  QTest::newRow( "linestring x less" ) << u"LINESTRING( 1 1, 1 2)"_s << u"LINESTRING( 1 1, 2 2)"_s << -1;
  QTest::newRow( "linestring x greater" ) << u"LINESTRING( 1 1, 3 2)"_s << u"LINESTRING( 1 1, 2 2)"_s << 1;
  QTest::newRow( "linestring y less" ) << u"LINESTRING( 1 1, 1 0)"_s << u"LINESTRING( 1 1, 1 2)"_s << -1;
  QTest::newRow( "linestring y greater" ) << u"LINESTRING( 1 1, 3 2)"_s << u"LINESTRING( 1 1, 3 1)"_s << 1;
  QTest::newRow( "linestring z vs no z" ) << u"LINESTRINGZ( 1 1 3, 2 2 4)"_s << u"LINESTRING( 1 1, 2 2)"_s << 1;
  QTest::newRow( "linestring no z vs z" ) << u"LINESTRING( 1 1, 2 2)"_s << u"LINESTRINGZ( 1 1 3, 2 2 4)"_s << -1;
  QTest::newRow( "linestring z vs z" ) << u"LINESTRINGZ( 1 1 3, 2 2 4)"_s << u"LINESTRINGZ( 1 1 3, 2 2 4)"_s << 0;
  QTest::newRow( "linestring z less" ) << u"LINESTRINGZ( 1 1 3, 2 2 0)"_s << u"LINESTRINGZ( 1 1 3, 2 2 4)"_s << -1;
  QTest::newRow( "linestring z greater" ) << u"LINESTRINGZ( 1 1 3, 2 2 6)"_s << u"LINESTRINGZ( 1 1 3, 2 2 4)"_s << 1;
  QTest::newRow( "linestring m vs no m" ) << u"LINESTRINGM( 1 1 3, 2 2 4)"_s << u"LINESTRING( 1 1, 2 2)"_s << 1;
  QTest::newRow( "linestring no m vs m" ) << u"LINESTRING( 1 1, 2 2)"_s << u"LINESTRINGM( 1 1 3, 2 2 4)"_s << -1;
  QTest::newRow( "linestring m vs m" ) << u"LINESTRINGM( 1 1 3, 2 2 4)"_s << u"LINESTRINGM( 1 1 3, 2 2 4)"_s << 0;
  QTest::newRow( "linestring m less" ) << u"LINESTRINGM( 1 1 3, 2 2 0)"_s << u"LINESTRINGM( 1 1 3, 2 2 4)"_s << -1;
  QTest::newRow( "linestring m greater" ) << u"LINESTRINGM( 1 1 3, 2 2 6)"_s << u"LINESTRINGM( 1 1 3, 2 2 4)"_s << 1;
  QTest::newRow( "linestring first with z vs second with m" ) << u"LINESTRINGZ( 1 1 3, 2 2 4)"_s << u"LINESTRINGM( 1 1 3, 2 2 4)"_s << 1;
  QTest::newRow( "linestring first with m vs second with z" ) << u"LINESTRINGM( 1 1 3, 2 2 4)"_s << u"LINESTRINGZ( 1 1 3, 2 2 4)"_s << -1;
  QTest::newRow( "linestring zm" ) << u"LINESTRINGZM( 1 1 3 5, 2 2 4 6)"_s << u"LINESTRINGZM( 1 1 3 5, 2 2 4 6)"_s << 0;
  QTest::newRow( "linestring zm second" ) << u"LINESTRINGZM( 1 1 3 5, 2 2 4 5)"_s << u"LINESTRINGZM( 1 1 3 5, 2 2 4 6)"_s << -1;
  QTest::newRow( "linestring zm third" ) << u"LINESTRINGZM( 1 1 3 5, 2 2 4 7)"_s << u"LINESTRINGZM( 1 1 3 5, 2 2 4 3)"_s << 1;
  QTest::newRow( "linestring vs circular string" ) << u"LINESTRING( 1 1, 2 1, 2 3)"_s << u"CIRCULARSTRING( 1 1, 2 1, 2 3)"_s << -1;
  QTest::newRow( "circular string vs linestring" ) << u"CIRCULARSTRING( 1 1, 2 1, 2 3)"_s << u"LINESTRING( 1 1, 2 1, 2 3)"_s << 1;
  QTest::newRow( "circular string empty vs non empty" ) << u"CIRCULARSTRING()"_s << u"CIRCULARSTRING(1 1, 2 2, 2 3)"_s << -1;
  QTest::newRow( "circular string non empty vs empty" ) << u"CIRCULARSTRING( 1 1, 2 2, 2 3)"_s << u"CIRCULARSTRING()"_s << 1;
  QTest::newRow( "circular string empty vs empty" ) << u"CIRCULARSTRING()"_s << u"CIRCULARSTRING()"_s << 0;
  QTest::newRow( "circular string equal" ) << u"CIRCULARSTRING( 1 1, 2 2, 2 3)"_s << u"CIRCULARSTRING( 1 1, 2 2, 2 3)"_s << 0;
  QTest::newRow( "circular string longer vs shorter" ) << u"CIRCULARSTRING( 1 1, 2 2, 2 3, 4 3, 4 4)"_s << u"CIRCULARSTRING( 1 1, 2 2, 2 3)"_s << 1;
  QTest::newRow( "circular string shorter vs longer" ) << u"CIRCULARSTRING( 1 1, 2 2, 2 3)"_s << u"CIRCULARSTRING( 1 1, 2 2, 2 3, 4 3, 4 4)"_s << -1;
  QTest::newRow( "circular string x less" ) << u"CIRCULARSTRING( 1 1, 1 2, 2 2)"_s << u"CIRCULARSTRING( 1 1, 1 2, 4 2)"_s << -1;
  QTest::newRow( "circular string x greater" ) << u"CIRCULARSTRING( 1 1, 1 2, 4 2)"_s << u"CIRCULARSTRING( 1 1, 1 2, 2 2)"_s << 1;
  QTest::newRow( "circular string y less" ) << u"CIRCULARSTRING( 1 1, 1 0, 2 1)"_s << u"CIRCULARSTRING( 1 1, 1 2, 2 1)"_s << -1;
  QTest::newRow( "circular string y greater" ) << u"CIRCULARSTRING( 1 1, 3 2, 2 1)"_s << u"CIRCULARSTRING( 1 1, 3 1, 2 1)"_s << 1;
  QTest::newRow( "circular string z vs no z" ) << u"CIRCULARSTRINGZ( 1 1 3, 2 2 4, 2 3 4)"_s << u"CIRCULARSTRING( 1 1, 2 2, 2 3)"_s << 1;
  QTest::newRow( "circular string no z vs z" ) << u"CIRCULARSTRING( 1 1, 2 2, 2 3)"_s << u"CIRCULARSTRINGZ( 1 1 3, 2 2 4, 2 3 4)"_s << -1;
  QTest::newRow( "circular string z vs z" ) << u"CIRCULARSTRINGZ( 1 1 3, 2 2 4, 2 3 5)"_s << u"CIRCULARSTRINGZ( 1 1 3, 2 2 4, 2 3 5)"_s << 0;
  QTest::newRow( "circular string z less" ) << u"CIRCULARSTRINGZ( 1 1 3, 2 2 0, 2 3 5)"_s << u"CIRCULARSTRINGZ( 1 1 3, 2 2 4, 2 3 5)"_s << -1;
  QTest::newRow( "circular string z greater" ) << u"CIRCULARSTRINGZ( 1 1 3, 2 2 6, 2 3 5)"_s << u"CIRCULARSTRINGZ( 1 1 3, 2 2 4, 2 3 5)"_s << 1;
  QTest::newRow( "circular string m vs no m" ) << u"CIRCULARSTRINGM( 1 1 3, 2 2 4, 2 3 5)"_s << u"CIRCULARSTRING( 1 1, 2 2, 2 3)"_s << 1;
  QTest::newRow( "circular string no m vs m" ) << u"CIRCULARSTRING( 1 1, 2 2, 2 3)"_s << u"CIRCULARSTRINGM( 1 1 3, 2 2 4, 2 3 5)"_s << -1;
  QTest::newRow( "circular string m vs m" ) << u"CIRCULARSTRINGM( 1 1 3, 2 2 4, 2 3 5)"_s << u"CIRCULARSTRINGM( 1 1 3, 2 2 4, 2 3 5)"_s << 0;
  QTest::newRow( "circular string m less" ) << u"CIRCULARSTRINGM( 1 1 3, 2 2 0, 2 3 5)"_s << u"CIRCULARSTRINGM( 1 1 3, 2 2 4, 2 3 5)"_s << -1;
  QTest::newRow( "circular string m greater" ) << u"CIRCULARSTRINGM( 1 1 3, 2 2 6, 2 3 5)"_s << u"CIRCULARSTRINGM( 1 1 3, 2 2 4, 2 3 5)"_s << 1;
  QTest::newRow( "circular string first with z vs second with m" ) << u"CIRCULARSTRINGZ( 1 1 3, 2 2 4, 2 3 5)"_s << u"CIRCULARSTRINGM( 1 1 3, 2 2 4, 2 3 5)"_s << 1;
  QTest::newRow( "circular string first with m vs second with z" ) << u"CIRCULARSTRINGM( 1 1 3, 2 2 4, 2 3 5)"_s << u"CIRCULARSTRINGZ( 1 1 3, 2 2 4, 2 3 5)"_s << -1;
  QTest::newRow( "circular string zm" ) << u"CIRCULARSTRINGZM( 1 1 3 5, 2 2 4 6, 2 3 5 6)"_s << u"CIRCULARSTRINGZM( 1 1 3 5, 2 2 4 6, 2 3 5 6)"_s << 0;
  QTest::newRow( "circular string zm second" ) << u"CIRCULARSTRINGZM( 1 1 3 5, 2 2 4 5, 2 3 5 6)"_s << u"CIRCULARSTRINGZM( 1 1 3 5, 2 2 4 6, 2 3 5 6)"_s << -1;
  QTest::newRow( "circular string zm third" ) << u"CIRCULARSTRINGZM( 1 1 3 5, 2 2 4 7, 2 3 5 6)"_s << u"CIRCULARSTRINGZM( 1 1 3 5, 2 2 4 3, 2 3 5 6)"_s << 1;

  QTest::newRow( "linestring vs compound curve" ) << u"LINESTRING( 1 1, 2 1, 2 3)"_s << u"COMPOUNDCURVE((1 1, 2 1, 2 3))"_s << -1;
  QTest::newRow( "compound curve vs linestring" ) << u"COMPOUNDCURVE(( 1 1, 2 1, 2 3 ))"_s << u"LINESTRING( 1 1, 2 1, 2 3)"_s << 1;
  QTest::newRow( "compound curve empty vs non empty" ) << u"COMPOUNDCURVE()"_s << u"COMPOUNDCURVE((1 1, 2 2, 2 3))"_s << -1;
  QTest::newRow( "compound curve non empty vs empty" ) << u"COMPOUNDCURVE( (1 1, 2 2, 2 3))"_s << u"COMPOUNDCURVE()"_s << 1;
  QTest::newRow( "compound curve empty vs empty" ) << u"COMPOUNDCURVE()"_s << u"COMPOUNDCURVE()"_s << 0;
  QTest::newRow( "compound curve equal" ) << u"COMPOUNDCURVE((1 1, 2 2, 2 3))"_s << u"COMPOUNDCURVE((1 1, 2 2, 2 3))"_s << 0;
  QTest::newRow( "compound curve longer vs shorter" ) << u"COMPOUNDCURVE(( 1 1, 2 2, 2 3, 4 3, 4 4))"_s << u"COMPOUNDCURVE((1 1, 2 2, 2 3))"_s << 1;
  QTest::newRow( "compound curve shorter vs longer" ) << u"COMPOUNDCURVE(( 1 1, 2 2, 2 3))"_s << u"COMPOUNDCURVE(( 1 1, 2 2, 2 3, 4 3, 4 4))"_s << -1;
  QTest::newRow( "compound curve x less" ) << u"COMPOUNDCURVE(( 1 1, 1 2, 2 2))"_s << u"COMPOUNDCURVE(( 1 1, 1 2, 4 2))"_s << -1;
  QTest::newRow( "compound curve x greater" ) << u"COMPOUNDCURVE(( 1 1, 1 2, 4 2))"_s << u"COMPOUNDCURVE(( 1 1, 1 2, 2 2))"_s << 1;
  QTest::newRow( "compound curve y less" ) << u"COMPOUNDCURVE(( 1 1, 1 0, 2 1))"_s << u"COMPOUNDCURVE(( 1 1, 1 2, 2 1))"_s << -1;
  QTest::newRow( "compound curve y greater" ) << u"COMPOUNDCURVE(( 1 1, 3 2, 2 1))"_s << u"COMPOUNDCURVE(( 1 1, 3 1, 2 1))"_s << 1;
  QTest::newRow( "compound curve z vs no z" ) << u"COMPOUNDCURVEZ(( 1 1 3, 2 2 4, 2 3 4))"_s << u"COMPOUNDCURVE(( 1 1, 2 2, 2 3))"_s << 1;
  QTest::newRow( "compound curve no z vs z" ) << u"COMPOUNDCURVE(( 1 1, 2 2, 2 3))"_s << u"COMPOUNDCURVEZ(( 1 1 3, 2 2 4, 2 3 4))"_s << -1;
  QTest::newRow( "compound curve z vs z" ) << u"COMPOUNDCURVEZ(( 1 1 3, 2 2 4, 2 3 5))"_s << u"COMPOUNDCURVEZ(( 1 1 3, 2 2 4, 2 3 5))"_s << 0;
  QTest::newRow( "compound curve z less" ) << u"COMPOUNDCURVEZ(( 1 1 3, 2 2 0, 2 3 5))"_s << u"COMPOUNDCURVEZ(( 1 1 3, 2 2 4, 2 3 5))"_s << -1;
  QTest::newRow( "compound curve z greater" ) << u"COMPOUNDCURVEZ(( 1 1 3, 2 2 6, 2 3 5))"_s << u"COMPOUNDCURVEZ(( 1 1 3, 2 2 4, 2 3 5))"_s << 1;
  QTest::newRow( "compound curve m vs no m" ) << u"COMPOUNDCURVEM(( 1 1 3, 2 2 4, 2 3 5))"_s << u"COMPOUNDCURVE(( 1 1, 2 2, 2 3))"_s << 1;
  QTest::newRow( "compound curve no m vs m" ) << u"COMPOUNDCURVE(( 1 1, 2 2, 2 3))"_s << u"COMPOUNDCURVEM(( 1 1 3, 2 2 4, 2 3 5))"_s << -1;
  QTest::newRow( "compound curve m vs m" ) << u"COMPOUNDCURVEM(( 1 1 3, 2 2 4, 2 3 5))"_s << u"COMPOUNDCURVEM(( 1 1 3, 2 2 4, 2 3 5))"_s << 0;
  QTest::newRow( "compound curve m less" ) << u"COMPOUNDCURVEM(( 1 1 3, 2 2 0, 2 3 5))"_s << u"COMPOUNDCURVEM(( 1 1 3, 2 2 4, 2 3 5))"_s << -1;
  QTest::newRow( "compound curve m greater" ) << u"COMPOUNDCURVEM(( 1 1 3, 2 2 6, 2 3 5))"_s << u"COMPOUNDCURVEM(( 1 1 3, 2 2 4, 2 3 5))"_s << 1;
  QTest::newRow( "compound curve first with z vs second with m" ) << u"COMPOUNDCURVEZ(( 1 1 3, 2 2 4, 2 3 5))"_s << u"COMPOUNDCURVEM(( 1 1 3, 2 2 4, 2 3 5))"_s << 1;
  QTest::newRow( "compound curve first with m vs second with z" ) << u"COMPOUNDCURVEM(( 1 1 3, 2 2 4, 2 3 5))"_s << u"COMPOUNDCURVEZ(( 1 1 3, 2 2 4, 2 3 5))"_s << -1;
  QTest::newRow( "compound curve zm" ) << u"COMPOUNDCURVEZM(( 1 1 3 5, 2 2 4 6, 2 3 5 6))"_s << u"COMPOUNDCURVEZM(( 1 1 3 5, 2 2 4 6, 2 3 5 6))"_s << 0;
  QTest::newRow( "compound curve zm second" ) << u"COMPOUNDCURVEZM(( 1 1 3 5, 2 2 4 5, 2 3 5 6))"_s << u"COMPOUNDCURVEZM(( 1 1 3 5, 2 2 4 6, 2 3 5 6))"_s << -1;
  QTest::newRow( "compound curve zm third" ) << u"COMPOUNDCURVEZM(( 1 1 3 5, 2 2 4 7, 2 3 5 6))"_s << u"COMPOUNDCURVEZM(( 1 1 3 5, 2 2 4 3, 2 3 5 6))"_s << 1;

  // same code is used for all CurvePolygon derivates!
  QTest::newRow( "polygon empty vs non empty" ) << u"POLYGON()"_s << u"POLYGON((1 1, 2 2, 2 3, 1 1))"_s << -1;
  QTest::newRow( "polygon non empty vs empty" ) << u"POLYGON( (1 1, 2 2, 2 3, 1 1))"_s << u"POLYGON()"_s << 1;
  QTest::newRow( "polygon equal" ) << u"POLYGON( (1 1, 2 2, 2 3, 1 1))"_s << u"POLYGON((1 1, 2 2, 2 3, 1 1))"_s << 0;
  QTest::newRow( "polygon exterior less" ) << u"POLYGON( (1 1, 2 2, 2 3, 1 1))"_s << u"POLYGON((1 10, 2 12, 2 13, 1 10))"_s << -1;
  QTest::newRow( "polygon exterior greater" ) << u"POLYGON( (1 11, 2 12, 2 13, 1 11))"_s << u"POLYGON((1 1, 2 1, 2 1, 1 1))"_s << 1;
  QTest::newRow( "polygon less rings" ) << u"POLYGON( (1 1, 2 2, 2 3, 1 1))"_s << u"POLYGON((1 1, 2 2, 2 3, 1 1),(1.1 1.1, 1.2 1.1, 1.1 1.2, 1.1 1.1))"_s << -1;
  QTest::newRow( "polygon less equal" ) << u"POLYGON( (1 1, 2 2, 2 3, 1 1),(1.1 1.1, 1.2 1.1, 1.1 1.2, 1.1 1.1))"_s << u"POLYGON((1 1, 2 2, 2 3, 1 1),(1.1 1.1, 1.2 1.1, 1.1 1.2, 1.1 1.1))"_s << 0;
  QTest::newRow( "polygon less more" ) << u"POLYGON( (1 1, 2 2, 2 3, 1 1),(1.1 1.1, 1.2 1.1, 1.1 1.2, 1.1 1.1))"_s << u"POLYGON((1 1, 2 2, 2 3, 1 1))"_s << 1;
  QTest::newRow( "polygon ring lesser" ) << u"POLYGON( (1 1, 2 2, 2 3, 1 1),(1.1 1.1, 1.2 1.1, 1.1 1.2, 1.1 1.1))"_s << u"POLYGON((1 1, 2 2, 2 3, 1 1),(1.1 1.1, 1.2 1.1, 1.1 1.3, 1.1 1.1))"_s << -1;
  QTest::newRow( "polygon ring greater" ) << u"POLYGON( (1 1, 2 2, 2 3, 1 1),(1.1 1.1, 1.2 1.1, 1.1 1.3, 1.1 1.1))"_s << u"POLYGON((1 1, 2 2, 2 3, 1 1),(1.1 1.1, 1.2 1.1, 1.1 1.2, 1.1 1.1))"_s << 1;

  // same code is used for all geometry collection derivates!
  QTest::newRow( "collection empty vs non empty" ) << u"GEOMETRYCOLLECTION()"_s << u"GEOMETRYCOLLECTION(LINESTRING(1 1, 2 2, 2 3, 1 1))"_s << -1;
  QTest::newRow( "collection non empty vs empty" ) << u"GEOMETRYCOLLECTION( LINESTRING(1 1, 2 2, 2 3, 1 1))"_s << u"GEOMETRYCOLLECTION()"_s << 1;
  QTest::newRow( "collection equal" ) << u"GEOMETRYCOLLECTION( LINESTRING(1 1, 2 2, 2 3, 1 1))"_s << u"GEOMETRYCOLLECTION(LINESTRING(1 1, 2 2, 2 3, 1 1))"_s << 0;
  QTest::newRow( "collection different types" ) << u"GEOMETRYCOLLECTION( LINESTRING(1 1, 2 2, 2 3))"_s << u"GEOMETRYCOLLECTION(CIRCULARSTRING(1 1, 2 2, 2 3))"_s << -1;
  QTest::newRow( "collection same" ) << u"GEOMETRYCOLLECTION( LINESTRING(1 1, 2 2, 2 3), POINT( 1 3))"_s << u"GEOMETRYCOLLECTION(LINESTRING(1 1, 2 2, 2 3), POINT( 1 3)"_s << 0;
  QTest::newRow( "collection less members" ) << u"GEOMETRYCOLLECTION( LINESTRING(1 1, 2 2, 2 3))"_s << u"GEOMETRYCOLLECTION(LINESTRING(1 1, 2 2, 2 3), POINT( 1 3)"_s << -1;
  QTest::newRow( "collection more members" ) << u"GEOMETRYCOLLECTION( LINESTRING(1 1, 2 2, 2 3), POINT( 1 3))"_s << u"GEOMETRYCOLLECTION(POINT( 1 3)"_s << 1;
  QTest::newRow( "collection member less" ) << u"GEOMETRYCOLLECTION( LINESTRING(1 1, 2 2, 2 3), POINT( 1 3))"_s << u"GEOMETRYCOLLECTION(LINESTRING(1 1, 2 2, 2 3), POINT( 1 4)"_s << -1;
  QTest::newRow( "collection member greater" ) << u"GEOMETRYCOLLECTION( LINESTRING(1 1, 2 2, 2 3), POINT( 1 3))"_s << u"GEOMETRYCOLLECTION(LINESTRING(1 1, 2 2, 2 3), POINT( 1 1)"_s << 1;
}

void TestQgsGeometry::compareTo()
{
  QFETCH( QString, geom1 );
  QFETCH( QString, geom2 );
  QFETCH( int, expected );

  QCOMPARE( QgsGeometry::fromWkt( geom1 ).get()->compareTo( QgsGeometry::fromWkt( geom2 ).get() ), expected );
}

void TestQgsGeometry::scroll_data()
{
  QTest::addColumn<QString>( "curve" );
  QTest::addColumn<int>( "vertex" );
  QTest::addColumn<QString>( "expected" );

  QTest::newRow( "linestring empty" ) << u"LINESTRING()"_s << 2 << u"LineString EMPTY"_s;
  QTest::newRow( "linestring no matching point" ) << u"LINESTRING( 1 1, 1 2, 1 3)"_s << 4 << u"LineString (1 1, 1 2, 1 3)"_s;
  QTest::newRow( "linestring one vertex" ) << u"LINESTRING( 1 1)"_s << 0 << u"LineString (1 1)"_s;
  QTest::newRow( "linestring match first" ) << u"LINESTRING( 1 1, 1 2, 1 3, 1 4, 1 1)"_s << 0 << u"LineString (1 1, 1 2, 1 3, 1 4, 1 1)"_s;
  QTest::newRow( "linestring match second" ) << u"LINESTRING( 1 1, 1 2, 1 3, 1 4, 1 1)"_s << 1 << u"LineString (1 2, 1 3, 1 4, 1 1, 1 2)"_s;
  QTest::newRow( "linestring match third" ) << u"LINESTRING( 1 1, 1 2, 1 3, 1 4, 1 1)"_s << 2 << u"LineString (1 3, 1 4, 1 1, 1 2, 1 3)"_s;
  QTest::newRow( "linestring match forth" ) << u"LINESTRING( 1 1, 1 2, 1 3, 1 4, 1 1)"_s << 3 << u"LineString (1 4, 1 1, 1 2, 1 3, 1 4)"_s;
  QTest::newRow( "linestring match last" ) << u"LINESTRING( 1 1, 1 2, 1 3, 1 4, 1 1)"_s << 4 << u"LineString (1 1, 1 2, 1 3, 1 4, 1 1)"_s;
  QTest::newRow( "linestringz" ) << u"LINESTRING Z( 1 1 3 , 1 2 4, 1 3 5 , 1 4 6, 1 1 3)"_s << 2 << u"LineString Z (1 3 5, 1 4 6, 1 1 3, 1 2 4, 1 3 5)"_s;
  QTest::newRow( "linestringm" ) << u"LINESTRING M( 1 1 3 , 1 2 4, 1 3 5 , 1 4 6, 1 1 3)"_s << 2 << u"LineString M (1 3 5, 1 4 6, 1 1 3, 1 2 4, 1 3 5)"_s;
  QTest::newRow( "linestringzm" ) << u"LINESTRING ZM( 1 1 3 5, 1 2 4 6, 1 3 5 7, 1 4 6 8, 1 1 3 5)"_s << 2 << u"LineString ZM (1 3 5 7, 1 4 6 8, 1 1 3 5, 1 2 4 6, 1 3 5 7)"_s;

  QTest::newRow( "circularstring empty" ) << u"CIRCULARSTRING()"_s << 2 << u"CircularString EMPTY"_s;
  QTest::newRow( "circularstring no matching point" ) << u"CIRCULARSTRING( 1 1, 1 2, 1 3)"_s << 4 << u"CircularString (1 1, 1 2, 1 3)"_s;
  // technically not valid, but we don't want a crash
  QTest::newRow( "circularstring one vertex" ) << u"CIRCULARSTRING( 1 1)"_s << 0 << u"CircularString (1 1)"_s;
  QTest::newRow( "circularstring match first" ) << u"CIRCULARSTRING( 1 1, 2 1, 2 2, 1 4, 1 1)"_s << 0 << u"CircularString (1 1, 2 1, 2 2, 1 4, 1 1)"_s;
  QTest::newRow( "circularstring match third" ) << u"CIRCULARSTRING( 1 1, 2 1, 2 2, 1 4, 1 1)"_s << 2 << u"CircularString (2 2, 1 4, 1 1, 2 1, 2 2)"_s;
  QTest::newRow( "circularstring match 5th" ) << u"CIRCULARSTRING( 1 1, 2 1, 2 2, 3 4, 2 4, 1 4, 1 1)"_s << 4 << u"CircularString (2 4, 1 4, 1 1, 2 1, 2 2, 3 4, 2 4)"_s;
  QTest::newRow( "circularstring match last" ) << u"CIRCULARSTRING( 1 1, 2 1, 2 2, 3 4, 2 4, 1 4, 1 1)"_s << 6 << u"CircularString (1 1, 2 1, 2 2, 3 4, 2 4, 1 4, 1 1)"_s;
  QTest::newRow( "circularstringz" ) << u"CIRCULARSTRING Z( 1 1 3 , 2 1 4, 2 2 5 , 1 4 6, 1 1 3)"_s << 2 << u"CircularString Z (2 2 5, 1 4 6, 1 1 3, 2 1 4, 2 2 5)"_s;
  QTest::newRow( "circularstringm" ) << u"CIRCULARSTRING M( 1 1 3 , 2 1 4, 2 2 5 , 1 4 6, 1 1 3)"_s << 2 << u"CircularString M (2 2 5, 1 4 6, 1 1 3, 2 1 4, 2 2 5)"_s;
  QTest::newRow( "circularstringzm" ) << u"CIRCULARSTRING ZM( 1 1 3 5, 2 1 4 6, 2 2 5 7, 1 4 6 8, 1 1 3 5)"_s << 2 << u"CircularString ZM (2 2 5 7, 1 4 6 8, 1 1 3 5, 2 1 4 6, 2 2 5 7)"_s;

  QTest::newRow( "compoundcurve empty" ) << u"COMPOUNDCURVE()"_s << 2 << u"CompoundCurve EMPTY"_s;
  QTest::newRow( "compoundcurve no matching point" ) << u"COMPOUNDCURVE(( 1 1, 1 2, 1 3))"_s << 4 << u"CompoundCurve ((1 1, 1 2, 1 3))"_s;
  QTest::newRow( "compoundcurve one vertex" ) << u"COMPOUNDCURVE(( 1 1))"_s << 0 << u"CompoundCurve ((1 1))"_s;
  QTest::newRow( "compoundcurve match first" ) << u"COMPOUNDCURVE(( 1 1, 1 2),( 1 2, 1 3, 1 4, 1 1))"_s << 0 << u"CompoundCurve ((1 1, 1 2),(1 2, 1 3, 1 4, 1 1))"_s;
  QTest::newRow( "compoundcurve match second" ) << u"COMPOUNDCURVE(( 1 1, 1 2),( 1 2, 1 3, 1 4, 1 1))"_s << 1 << u"CompoundCurve ((1 2, 1 3, 1 4, 1 1),(1 1, 1 2))"_s;
  QTest::newRow( "compoundcurve match third" ) << u"COMPOUNDCURVE(( 1 1, 1 2),( 1 2, 1 3, 1 4, 1 1))"_s << 2 << u"CompoundCurve ((1 3, 1 4, 1 1),(1 1, 1 2),(1 2, 1 3))"_s;
  QTest::newRow( "compoundcurve match forth" ) << u"COMPOUNDCURVE(( 1 1, 1 2),( 1 2, 1 3, 1 4, 1 1))"_s << 3 << u"CompoundCurve ((1 4, 1 1),(1 1, 1 2),(1 2, 1 3, 1 4))"_s;
  QTest::newRow( "compoundcurve match last" ) << u"COMPOUNDCURVE(( 1 1, 1 2),( 1 2, 1 3, 1 4, 1 1))"_s << 4 << u"CompoundCurve ((1 1, 1 2),(1 2, 1 3, 1 4, 1 1))"_s;
  QTest::newRow( "compoundcurvez" ) << u"COMPOUNDCURVE Z(( 1 1 3 , 1 2 4, 1 3 5 , 1 4 6, 1 1 3))"_s << 2 << u"CompoundCurve Z ((1 3 5, 1 4 6, 1 1 3),(1 1 3, 1 2 4, 1 3 5))"_s;
  QTest::newRow( "compoundcurvem" ) << u"COMPOUNDCURVE M(( 1 1 3 , 1 2 4, 1 3 5 , 1 4 6, 1 1 3))"_s << 2 << u"CompoundCurve M ((1 3 5, 1 4 6, 1 1 3),(1 1 3, 1 2 4, 1 3 5))"_s;
  QTest::newRow( "compoundcurvezm" ) << u"COMPOUNDCURVE ZM(( 1 1 3 5, 1 2 4 6, 1 3 5 7, 1 4 6 8, 1 1 3 5))"_s << 2 << u"CompoundCurve ZM ((1 3 5 7, 1 4 6 8, 1 1 3 5),(1 1 3 5, 1 2 4 6, 1 3 5 7))"_s;
}

void TestQgsGeometry::scroll()
{
  QFETCH( QString, curve );
  QFETCH( int, vertex );
  QFETCH( QString, expected );

  QgsGeometry geom = QgsGeometry::fromWkt( curve );
  qgsgeometry_cast<QgsCurve *>( geom.get() )->scroll( vertex );

  QCOMPARE( geom.get()->asWkt(), expected );
}

void TestQgsGeometry::normalize_data()
{
  QTest::addColumn<QString>( "wkt" );
  QTest::addColumn<QString>( "expected" );

  QTest::newRow( "empty" ) << QString() << QString();
  QTest::newRow( "point empty" ) << u"POINT EMPTY"_s << u"Point EMPTY"_s;
  QTest::newRow( "point" ) << u"POINT (1 2)"_s << u"Point (1 2)"_s;
  // same code paths are used for all curve derivatives
  QTest::newRow( "line empty" ) << u"LINESTRING EMPTY"_s << u"LineString EMPTY"_s;
  QTest::newRow( "line open" ) << u"LINESTRING (1 1, 1 2, 1 3)"_s << u"LineString (1 1, 1 2, 1 3)"_s;
  QTest::newRow( "line closed" ) << u"LINESTRING (1 1, 1 0, 0 0, 0 1, 1 1)"_s << u"LineString (0 0, 0 1, 1 1, 1 0, 0 0)"_s;
  QTest::newRow( "circular string closed" ) << u"CIRCULARSTRING ZM (1 1 11 21, 1 0 12 22, 0 0 13 23, 0 1 14 24, 1 1 11 21)"_s << u"CircularString ZM (0 0 13 23, 0 1 14 24, 1 1 11 21, 1 0 12 22, 0 0 13 23)"_s;
  // same code paths are used for all curve polygon derivatives
  QTest::newRow( "polygon empty" ) << u"POLYGON EMPTY"_s << u"Polygon EMPTY"_s;
  QTest::newRow( "polygon exterior" ) << u"POLYGON ((1 1, 0 1, 0 0, 1 0, 1 1))"_s << u"Polygon ((0 0, 0 1, 1 1, 1 0, 0 0))"_s;
  QTest::newRow( "polygon rings" )
    << u"POLYGON ((1 1, 0 1, 0 0, 1 0, 1 1),(0.1 0.2,  0.2 0.2, 0.2 0.1, 0.1 0.1, 0.1 0.2),(0.8 0.8, 0.8 0.7, 0.7 0.7, 0.7 0.8, 0.8 0.8))"_s
    << u"Polygon ((0 0, 0 1, 1 1, 1 0, 0 0),(0.7 0.7, 0.8 0.7, 0.8 0.8, 0.7 0.8, 0.7 0.7),(0.1 0.1, 0.2 0.1, 0.2 0.2, 0.1 0.2, 0.1 0.1))"_s;
  // same code paths are used for all collection derivatives
  QTest::newRow( "collection empty" ) << u"GEOMETRYCOLLECTION EMPTY"_s << u"GeometryCollection EMPTY"_s;
  QTest::newRow( "multipoint" ) << u"MULTIPOINT(1 1, 3 4, 1 3, 2 2)"_s << u"MultiPoint ((3 4),(2 2),(1 3),(1 1))"_s;
}

void TestQgsGeometry::normalize()
{
  QFETCH( QString, wkt );
  QFETCH( QString, expected );

  QgsGeometry geom = QgsGeometry::fromWkt( wkt );
  geom.normalize();

  QCOMPARE( geom.asWkt( 1 ), expected );
}


void TestQgsGeometry::simplifiedTypeRef_data()
{
  QTest::addColumn<QString>( "wkt" );
  QTest::addColumn<QString>( "expected" );

  QTest::newRow( "point empty" ) << u"POINT EMPTY"_s << u"Point EMPTY"_s;
  QTest::newRow( "point" ) << u"POINT (1 2)"_s << u"Point (1 2)"_s;
  QTest::newRow( "line empty" ) << u"LINESTRING EMPTY"_s << u"LineString EMPTY"_s;
  QTest::newRow( "line" ) << u"LINESTRING (1 1, 1 2, 1 3)"_s << u"LineString (1 1, 1 2, 1 3)"_s;
  QTest::newRow( "circular string" ) << u"CIRCULARSTRING ZM (1 1 11 21, 1 0 12 22, 0 0 13 23, 0 1 14 24, 1 1 11 21)"_s << u"CircularString ZM (1 1 11 21, 1 0 12 22, 0 0 13 23, 0 1 14 24, 1 1 11 21)"_s;
  QTest::newRow( "compound curve empty" ) << u"COMPOUNDCURVE EMPTY"_s << u"CompoundCurve EMPTY"_s;
  QTest::newRow( "compound curve one curve" ) << u"COMPOUNDCURVE ((1 1, 1 2, 2 3))"_s << u"LineString (1 1, 1 2, 2 3)"_s;
  QTest::newRow( "compound curve two curves" ) << u"COMPOUNDCURVE ((1 1, 1 2, 2 3),(2 3, 4 4))"_s << u"CompoundCurve ((1 1, 1 2, 2 3),(2 3, 4 4))"_s;
  QTest::newRow( "polygon empty" ) << u"POLYGON EMPTY"_s << u"Polygon EMPTY"_s;
  QTest::newRow( "polygon exterior" ) << u"POLYGON ((1 1, 0 1, 0 0, 1 0, 1 1))"_s << u"Polygon ((1 1, 0 1, 0 0, 1 0, 1 1))"_s;
  QTest::newRow( "collection empty" ) << u"GEOMETRYCOLLECTION EMPTY"_s << u"GeometryCollection EMPTY"_s;
  QTest::newRow( "multipoint one point" ) << u"MULTIPOINT(1 1)"_s << u"Point (1 1)"_s;
  QTest::newRow( "multipoint" ) << u"MULTIPOINT(1 1, 3 4, 1 3, 2 2)"_s << u"MultiPoint ((1 1),(3 4),(1 3),(2 2))"_s;
}

void TestQgsGeometry::simplifiedTypeRef()
{
  QFETCH( QString, wkt );
  QFETCH( QString, expected );

  QgsGeometry geom = QgsGeometry::fromWkt( wkt );
  QCOMPARE( geom.constGet()->simplifiedTypeRef()->asWkt( 1 ), expected );
}

// MK, Disabled 14.11.2014
// Too unclear what exactly should be tested and which variations are allowed for the line
#if 0
void TestQgsGeometry::simplifyCheck1()
{
  initPainterTest();
  QVERIFY( mpPolylineGeometryD->simplify( 0.5 ) );
  // should be a single polygon as A intersect B
  QgsGeometry *mypSimplifyGeometry = mpPolylineGeometryD->simplify( 0.5 );
  qDebug( "Geometry Type: %s", Qgis::WkbType::displayString( mypSimplifyGeometry->wkbType() ) );
  QVERIFY( mypSimplifyGeometry->wkbType() == Qgis::WkbType::LineString );
  QgsPolyline myLine = mypSimplifyGeometry->asPolyline();
  QVERIFY( myLine.size() > 0 ); //check that the union created a feature
  dumpPolyline( myLine );
  delete mypSimplifyGeometry;
  QGSVERIFYIMAGECHECK( "Checking simplify of line", "geometry_simplifyCheck1", mImage, QString(), 0 ) );
}
#endif

void TestQgsGeometry::intersectionCheck1()
{
  initPainterTest();
  QVERIFY( mpPolygonGeometryA.intersects( mpPolygonGeometryB ) );

  std::unique_ptr<QgsGeometryEngine> engine( QgsGeometry::createGeometryEngine( mpPolygonGeometryA.constGet() ) );
  QVERIFY( engine->intersects( mpPolygonGeometryB.constGet() ) );
  engine->prepareGeometry();
  QVERIFY( engine->intersects( mpPolygonGeometryB.constGet() ) );

  // should be a single polygon as A intersect B
  QgsGeometry mypIntersectionGeometry = mpPolygonGeometryA.intersection( mpPolygonGeometryB );
  QVERIFY( mypIntersectionGeometry.wkbType() == Qgis::WkbType::Polygon );
  QgsPolygonXY myPolygon = mypIntersectionGeometry.asPolygon();
  QVERIFY( myPolygon.size() > 0 ); //check that the union created a feature
  paintPolygon( myPolygon );
  QGSVERIFYIMAGECHECK( "Checking if A intersects B", "geometry_intersectionCheck1", mImage, QString(), 0 );
}
void TestQgsGeometry::intersectionCheck2()
{
  QVERIFY( !mpPolygonGeometryA.intersects( mpPolygonGeometryC ) );
}

void TestQgsGeometry::translateCheck1()
{
  QString wkt = u"LineString (0 0, 10 0, 10 10)"_s;
  QgsGeometry geom( QgsGeometry::fromWkt( wkt ) );
  geom.translate( 10, -5 );
  QString obtained = geom.asWkt();
  QString expected = u"LineString (10 -5, 20 -5, 20 5)"_s;
  QCOMPARE( obtained, expected );
  geom.translate( -10, 5 );
  obtained = geom.asWkt();
  QCOMPARE( obtained, wkt );

  wkt = u"Polygon ((-2 4, -2 -10, 2 3, -2 4),(1 1, -1 1, -1 -1, 1 1))"_s;
  geom = QgsGeometry::fromWkt( wkt );
  geom.translate( -2, 10 );
  obtained = geom.asWkt();
  expected = u"Polygon ((-4 14, -4 0, 0 13, -4 14),(-1 11, -3 11, -3 9, -1 11))"_s;
  QCOMPARE( obtained, expected );
  geom.translate( 2, -10 );
  obtained = geom.asWkt();
  QCOMPARE( obtained, wkt );

  wkt = u"Point (40 50)"_s;
  geom = QgsGeometry::fromWkt( wkt );
  geom.translate( -2, 10 );
  obtained = geom.asWkt();
  expected = u"Point (38 60)"_s;
  QCOMPARE( obtained, expected );
  geom.translate( 2, -10 );
  obtained = geom.asWkt();
  QCOMPARE( obtained, wkt );
}

void TestQgsGeometry::rotateCheck1()
{
  QString wkt = u"LineString (0 0, 10 0, 10 10)"_s;
  QgsGeometry geom( QgsGeometry::fromWkt( wkt ) );
  geom.rotate( 90, QgsPointXY( 0, 0 ) );
  QString obtained = geom.asWkt();
  QString expected = u"LineString (0 0, 0 -10, 10 -10)"_s;
  QCOMPARE( obtained, expected );
  geom.rotate( -90, QgsPointXY( 0, 0 ) );
  obtained = geom.asWkt();
  QCOMPARE( obtained, wkt );

  wkt = u"Polygon ((-2 4, -2 -10, 2 3, -2 4),(1 1, -1 1, -1 -1, 1 1))"_s;
  geom = QgsGeometry::fromWkt( wkt );
  geom.rotate( 90, QgsPointXY( 0, 0 ) );
  obtained = geom.asWkt();
  expected = u"Polygon ((4 2, -10 2, 3 -2, 4 2),(1 -1, 1 1, -1 1, 1 -1))"_s;
  QCOMPARE( obtained, expected );
  geom.rotate( -90, QgsPointXY( 0, 0 ) );
  obtained = geom.asWkt();
  QCOMPARE( obtained, wkt );

  wkt = u"Point (40 50)"_s;
  geom = QgsGeometry::fromWkt( wkt );
  geom.rotate( 90, QgsPointXY( 0, 0 ) );
  obtained = geom.asWkt();
  expected = u"Point (50 -40)"_s;
  QCOMPARE( obtained, expected );
  geom.rotate( -90, QgsPointXY( 0, 0 ) );
  obtained = geom.asWkt();
  QCOMPARE( obtained, wkt );
  geom.rotate( 180, QgsPointXY( 40, 0 ) );
  expected = u"Point (40 -50)"_s;
  obtained = geom.asWkt();
  QCOMPARE( obtained, expected );
  geom.rotate( 180, QgsPointXY( 40, 0 ) ); // round-trip
  obtained = geom.asWkt();
  QCOMPARE( obtained, wkt );
}

void TestQgsGeometry::unionCheck1()
{
  initPainterTest();
  // should be a multipolygon with 2 parts as A does not intersect C
  QgsGeometry mypUnionGeometry = mpPolygonGeometryA.combine( mpPolygonGeometryC );
  QVERIFY( mypUnionGeometry.wkbType() == Qgis::WkbType::MultiPolygon );
  QgsMultiPolygonXY myMultiPolygon = mypUnionGeometry.asMultiPolygon();
  QVERIFY( myMultiPolygon.size() > 0 ); //check that the union did not fail
  paintMultiPolygon( myMultiPolygon );
  QGSVERIFYIMAGECHECK( "Checking A union C produces 2 polys", "geometry_unionCheck1", mImage, QString(), 0 );
}

void TestQgsGeometry::unionCheck2()
{
  initPainterTest();
  // should be a single polygon as A intersect B
  QgsGeometry mypUnionGeometry = mpPolygonGeometryA.combine( mpPolygonGeometryB );
  QVERIFY( mypUnionGeometry.wkbType() == Qgis::WkbType::Polygon );
  QgsPolygonXY myPolygon = mypUnionGeometry.asPolygon();
  QVERIFY( myPolygon.size() > 0 ); //check that the union created a feature
  paintPolygon( myPolygon );
  QGSVERIFYIMAGECHECK( "Checking A union B produces single union poly", "geometry_unionCheck2", mImage, QString(), 0 );
}

void TestQgsGeometry::differenceCheck1()
{
  initPainterTest();
  // should be same as A since A does not intersect C so diff is 100% of A
  QgsGeometry mypDifferenceGeometry( mpPolygonGeometryA.difference( mpPolygonGeometryC ) );
  QVERIFY( mypDifferenceGeometry.wkbType() == Qgis::WkbType::Polygon );
  QgsPolygonXY myPolygon = mypDifferenceGeometry.asPolygon();
  QVERIFY( myPolygon.size() > 0 ); //check that the union did not fail
  paintPolygon( myPolygon );
  QGSVERIFYIMAGECHECK( "Checking (A - C) = A", "geometry_differenceCheck1", mImage, QString(), 0 );
}

void TestQgsGeometry::differenceCheck2()
{
  initPainterTest();
  // should be a single polygon as (A - B) = subset of A
  QgsGeometry mypDifferenceGeometry( mpPolygonGeometryA.difference( mpPolygonGeometryB ) );
  QVERIFY( mypDifferenceGeometry.wkbType() == Qgis::WkbType::Polygon );
  QgsPolygonXY myPolygon = mypDifferenceGeometry.asPolygon();
  QVERIFY( myPolygon.size() > 0 ); //check that the union created a feature
  paintPolygon( myPolygon );
  QGSVERIFYIMAGECHECK( "Checking (A - B) = subset of A", "geometry_differenceCheck2", mImage, QString(), 0 );
}
void TestQgsGeometry::bufferCheck()
{
  initPainterTest();
  // should be a single polygon
  QgsGeometry mypBufferGeometry( mpPolygonGeometryB.buffer( 10, 10 ) );
  QVERIFY( mypBufferGeometry.wkbType() == Qgis::WkbType::Polygon );
  QgsPolygonXY myPolygon = mypBufferGeometry.asPolygon();
  QVERIFY( myPolygon.size() > 0 ); //check that the buffer created a feature
  paintPolygon( myPolygon );
  QGSVERIFYIMAGECHECK( "Checking buffer(10,10) of B", "geometry_bufferCheck", mImage, QString(), 0 );
}

void TestQgsGeometry::smoothCheck()
{
  //can't smooth a point
  QString wkt = u"Point (40 50)"_s;
  QgsGeometry geom( QgsGeometry::fromWkt( wkt ) );
  QgsGeometry result = geom.smooth( 1, 0.25 );
  QString obtained = result.asWkt();
  QCOMPARE( obtained, wkt );

  //linestring
  wkt = u"LineString(0 0, 10 0, 10 10, 20 10)"_s;
  geom = QgsGeometry::fromWkt( wkt );
  result = geom.smooth( 1, 0.25 );
  QgsPolylineXY line = result.asPolyline();
  QgsPolylineXY expectedLine;
  expectedLine << QgsPointXY( 0, 0 ) << QgsPointXY( 7.5, 0 ) << QgsPointXY( 10.0, 2.5 ) << QgsPointXY( 10.0, 7.5 ) << QgsPointXY( 12.5, 10.0 ) << QgsPointXY( 20.0, 10.0 );
  QVERIFY( QgsGeometry::compare( line, expectedLine ) );

  //linestringM
  wkt = u"LineString M(0 0 1, 10 0 2, 10 10 6, 20 10 4)"_s;
  geom = QgsGeometry::fromWkt( wkt );
  result = geom.smooth( 1, 0.25 );
  QCOMPARE( result.asWkt(), u"LineString M (0 0 1, 7.5 0 1.75, 10 2.5 3, 10 7.5 5, 12.5 10 5.5, 20 10 4)"_s );

  //linestringZ
  wkt = u"LineString Z(0 0 1, 10 0 2, 10 10 6, 20 10 4)"_s;
  geom = QgsGeometry::fromWkt( wkt );
  result = geom.smooth( 1, 0.25 );
  QCOMPARE( result.asWkt(), u"LineString Z (0 0 1, 7.5 0 1.75, 10 2.5 3, 10 7.5 5, 12.5 10 5.5, 20 10 4)"_s );

  //linestringZM
  wkt = u"LineString ZM(0 0 1 4, 10 0 2 8, 10 10 6 2, 20 10 4 0)"_s;
  geom = QgsGeometry::fromWkt( wkt );
  result = geom.smooth( 1, 0.25 );
  QCOMPARE( result.asWkt(), u"LineString ZM (0 0 1 4, 7.5 0 1.75 7, 10 2.5 3 6.5, 10 7.5 5 3.5, 12.5 10 5.5 1.5, 20 10 4 0)"_s );

  //linestring, with min distance
  wkt = u"LineString(0 0, 10 0, 10 10, 15 10, 15 20)"_s;
  geom = QgsGeometry::fromWkt( wkt );
  result = geom.smooth( 1, 0.25, 6 );
  line = result.asPolyline();
  expectedLine.clear();
  expectedLine << QgsPointXY( 0, 0 ) << QgsPointXY( 7.5, 0 ) << QgsPointXY( 10.0, 2.5 ) << QgsPointXY( 10.0, 7.5 ) << QgsPointXY( 15, 12.5 ) << QgsPointXY( 15.0, 20.0 );
  QVERIFY( QgsGeometry::compare( line, expectedLine ) );

  //linestring, with max angle
  wkt = u"LineString(0 0, 10 0, 15 5, 25 -5, 30 -5 )"_s;
  geom = QgsGeometry::fromWkt( wkt );
  result = geom.smooth( 1, 0.25, 0, 50 );
  line = result.asPolyline();
  expectedLine.clear();
  expectedLine << QgsPointXY( 0, 0 ) << QgsPointXY( 7.5, 0 ) << QgsPointXY( 11.25, 1.25 ) << QgsPointXY( 15.0, 5.0 ) << QgsPointXY( 22.5, -2.5 ) << QgsPointXY( 26.25, -5 ) << QgsPointXY( 30, -5 );
  QVERIFY( QgsGeometry::compare( line, expectedLine ) );

  //linestring, with max angle, other direction
  wkt = u"LineString( 30 -5, 25 -5, 15 5, 10 0, 0 0 )"_s;
  geom = QgsGeometry::fromWkt( wkt );
  result = geom.smooth( 1, 0.25, 0, 50 );
  line = result.asPolyline();
  expectedLine.clear();
  expectedLine << QgsPointXY( 30, -5 ) << QgsPointXY( 26.25, -5 ) << QgsPointXY( 22.5, -2.5 ) << QgsPointXY( 15.0, 5.0 ) << QgsPointXY( 11.25, 1.25 ) << QgsPointXY( 7.5, 0 ) << QgsPointXY( 0, 0 );
  QVERIFY( QgsGeometry::compare( line, expectedLine ) );

  //linestring, max angle, first corner sharp
  wkt = u"LineString(0 0, 10 0, 10 10 )"_s;
  geom = QgsGeometry::fromWkt( wkt );
  result = geom.smooth( 1, 0.25, 0, 50 );
  line = result.asPolyline();
  expectedLine.clear();
  expectedLine << QgsPointXY( 0, 0 ) << QgsPointXY( 10, 0 ) << QgsPointXY( 10, 10 );
  QVERIFY( QgsGeometry::compare( line, expectedLine ) );

  wkt = u"MultiLineString ((0 0, 10 0, 10 10, 20 10),(30 30, 40 30, 40 40, 50 40))"_s;
  geom = QgsGeometry::fromWkt( wkt );
  result = geom.smooth( 1, 0.25 );
  QgsMultiPolylineXY multiLine = result.asMultiPolyline();
  QgsMultiPolylineXY expectedMultiline;
  expectedMultiline
    << ( QgsPolylineXY() << QgsPointXY( 0, 0 ) << QgsPointXY( 7.5, 0 ) << QgsPointXY( 10.0, 2.5 ) << QgsPointXY( 10.0, 7.5 ) << QgsPointXY( 12.5, 10.0 ) << QgsPointXY( 20.0, 10.0 ) )
    << ( QgsPolylineXY() << QgsPointXY( 30.0, 30.0 ) << QgsPointXY( 37.5, 30.0 ) << QgsPointXY( 40.0, 32.5 ) << QgsPointXY( 40.0, 37.5 ) << QgsPointXY( 42.5, 40.0 ) << QgsPointXY( 50.0, 40.0 ) );
  QVERIFY( QgsGeometry::compare( multiLine, expectedMultiline ) );

  //polygon
  wkt = u"Polygon ((0 0, 10 0, 10 10, 0 10, 0 0 ),(2 2, 4 2, 4 4, 2 4, 2 2))"_s;
  geom = QgsGeometry::fromWkt( wkt );
  result = geom.smooth( 1, 0.25 );
  QgsPolygonXY poly = result.asPolygon();
  QgsPolygonXY expectedPolygon;
  expectedPolygon
    << ( QgsPolylineXY()
         << QgsPointXY( 2.5, 0 )
         << QgsPointXY( 7.5, 0 )
         << QgsPointXY( 10.0, 2.5 )
         << QgsPointXY( 10.0, 7.5 )
         << QgsPointXY( 7.5, 10.0 )
         << QgsPointXY( 2.5, 10.0 )
         << QgsPointXY( 0, 7.5 )
         << QgsPointXY( 0, 2.5 )
         << QgsPointXY( 2.5, 0 ) )
    << ( QgsPolylineXY()
         << QgsPointXY( 2.5, 2.0 )
         << QgsPointXY( 3.5, 2.0 )
         << QgsPointXY( 4.0, 2.5 )
         << QgsPointXY( 4.0, 3.5 )
         << QgsPointXY( 3.5, 4.0 )
         << QgsPointXY( 2.5, 4.0 )
         << QgsPointXY( 2.0, 3.5 )
         << QgsPointXY( 2.0, 2.5 )
         << QgsPointXY( 2.5, 2.0 ) );
  QVERIFY( QgsGeometry::compare( poly, expectedPolygon ) );

  //polygonM
  wkt = u"Polygon M ((0 0 1, 10 0 4, 10 10 6, 0 10 8, 0 0 1 ),(2 2 3, 4 2 5, 4 4 7, 2 4 9, 2 2 3))"_s;
  geom = QgsGeometry::fromWkt( wkt );
  result = geom.smooth( 1, 0.25 );
  QCOMPARE( result.asWkt(), u"Polygon M ((2.5 0 1.75, 7.5 0 3.25, 10 2.5 4.5, 10 7.5 5.5, 7.5 10 6.5, 2.5 10 7.5, 0 7.5 6.25, 0 2.5 2.75, 2.5 0 1.75),(2.5 2 3.5, 3.5 2 4.5, 4 2.5 5.5, 4 3.5 6.5, 3.5 4 7.5, 2.5 4 8.5, 2 3.5 7.5, 2 2.5 4.5, 2.5 2 3.5))"_s );

  //polygonZ
  wkt = u"Polygon Z ((0 0 1, 10 0 4, 10 10 6, 0 10 8, 0 0 1 ),(2 2 3, 4 2 5, 4 4 7, 2 4 9, 2 2 3))"_s;
  geom = QgsGeometry::fromWkt( wkt );
  result = geom.smooth( 1, 0.25 );
  QCOMPARE( result.asWkt(), u"Polygon Z ((2.5 0 1.75, 7.5 0 3.25, 10 2.5 4.5, 10 7.5 5.5, 7.5 10 6.5, 2.5 10 7.5, 0 7.5 6.25, 0 2.5 2.75, 2.5 0 1.75),(2.5 2 3.5, 3.5 2 4.5, 4 2.5 5.5, 4 3.5 6.5, 3.5 4 7.5, 2.5 4 8.5, 2 3.5 7.5, 2 2.5 4.5, 2.5 2 3.5))"_s );

  //polygonZM
  wkt = u"Polygon Z ((0 0 1 6, 10 0 4 2, 10 10 6 0, 0 10 8 4, 0 0 1 6 ))"_s;
  geom = QgsGeometry::fromWkt( wkt );
  result = geom.smooth( 1, 0.25 );
  QCOMPARE( result.asWkt(), u"Polygon ZM ((2.5 0 1.75 5, 7.5 0 3.25 3, 10 2.5 4.5 1.5, 10 7.5 5.5 0.5, 7.5 10 6.5 1, 2.5 10 7.5 3, 0 7.5 6.25 4.5, 0 2.5 2.75 5.5, 2.5 0 1.75 5))"_s );

  //polygon with max angle - should be unchanged
  wkt = u"Polygon ((0 0, 10 0, 10 10, 0 10, 0 0))"_s;
  geom = QgsGeometry::fromWkt( wkt );
  result = geom.smooth( 1, 0.25, -1, 50 );
  poly = result.asPolygon();
  expectedPolygon.clear();
  expectedPolygon << ( QgsPolylineXY() << QgsPointXY( 0, 0 ) << QgsPointXY( 10, 0 ) << QgsPointXY( 10.0, 10 ) << QgsPointXY( 0, 10 ) << QgsPointXY( 0, 0 ) );
  QVERIFY( QgsGeometry::compare( poly, expectedPolygon ) );

  //multipolygon)
  wkt = u"MultiPolygon (((0 0, 10 0, 10 10, 0 10, 0 0 )),((2 2, 4 2, 4 4, 2 4, 2 2)))"_s;
  geom = QgsGeometry::fromWkt( wkt );
  result = geom.smooth( 1, 0.1 );
  QgsMultiPolygonXY multipoly = result.asMultiPolygon();
  QgsMultiPolygonXY expectedMultiPoly;
  expectedMultiPoly
    << ( QgsPolygonXY()
         << ( QgsPolylineXY()
              << QgsPointXY( 1.0, 0 )
              << QgsPointXY( 9, 0 )
              << QgsPointXY( 10.0, 1 )
              << QgsPointXY( 10.0, 9 )
              << QgsPointXY( 9, 10.0 )
              << QgsPointXY( 1, 10.0 )
              << QgsPointXY( 0, 9 )
              << QgsPointXY( 0, 1 )
              << QgsPointXY( 1, 0 ) ) )
    << ( QgsPolygonXY()
         << ( QgsPolylineXY()
              << QgsPointXY( 2.2, 2.0 )
              << QgsPointXY( 3.8, 2.0 )
              << QgsPointXY( 4.0, 2.2 )
              << QgsPointXY( 4.0, 3.8 )
              << QgsPointXY( 3.8, 4.0 )
              << QgsPointXY( 2.2, 4.0 )
              << QgsPointXY( 2.0, 3.8 )
              << QgsPointXY( 2, 2.2 )
              << QgsPointXY( 2.2, 2 ) ) );
  QVERIFY( QgsGeometry::compare( multipoly, expectedMultiPoly ) );

  // curved geometry
  wkt = u"CurvePolygon (CompoundCurve (CircularString (-70.75639028391421448 42.11076979194393743, -70.75300889449444242 42.10738840252416537, -70.75639028391421448 42.10400701310439331, -70.75977167333398654 42.10738840252416537, -70.75639028391421448 42.11076979194393743)))	1"_s;
  geom = QgsGeometry::fromWkt( wkt );
  result = geom.smooth( 3 );
  QCOMPARE( result.wkbType(), Qgis::WkbType::Polygon );
}

void TestQgsGeometry::shortestLineEmptyGeometry()
{
  // test calculating distance to an empty geometry
  // refs https://github.com/qgis/QGIS/issues/41968
  QgsGeometry geom1( QgsGeometry::fromWkt( u"Polygon ((0 0, 10 0, 10 10, 0 10, 0 0 ))"_s ) );
  QgsGeometry geom2( new QgsPoint() );
  QgsGeos geos( geom1.constGet() );
  QVERIFY( !geos.shortestLine( geom2.constGet() ) );
}

void TestQgsGeometry::distanceCheck()
{
  QgsGeometry polygon( QgsGeometry::fromWkt( u"Polygon ((0 0, 10 0, 10 10, 0 10, 0 0 ))"_s ) );
  std::unique_ptr<QgsGeometryEngine> polygonEngine( QgsGeometry::createGeometryEngine( polygon.constGet() ) );
  polygonEngine->prepareGeometry();

  /**
   * Test polygon and 2D line
   */
  QgsGeometry line2D( QgsGeometry::fromWkt( u"LineString (15.05 25.2, 13.2 14.1, 17.05 18.1, 15.5 25.2)"_s ) );
  std::unique_ptr<QgsGeometryEngine> line2DEngine( QgsGeometry::createGeometryEngine( line2D.constGet() ) );
  line2DEngine->prepareGeometry();

  const double distanceToLine2D = 5.20;
  QGSCOMPARENEAR( polygonEngine->distance( line2D.constGet() ), distanceToLine2D, 0.01 );
  QGSCOMPARENEAR( line2DEngine->distance( polygon.constGet() ), distanceToLine2D, 0.01 );
  QGSCOMPARENEAR( polygon.distance( line2D ), distanceToLine2D, 0.01 );
  QGSCOMPARENEAR( line2D.distance( polygon ), distanceToLine2D, 0.01 );
  QVERIFY( polygonEngine->distanceWithin( line2D.constGet(), distanceToLine2D + 0.01 ) );
  QVERIFY( line2DEngine->distanceWithin( polygon.constGet(), distanceToLine2D + 0.01 ) );

  /**
   * Test polygon and 3D line
   */
  QgsGeometry line3D( QgsGeometry::fromWkt( u"LineString Z(40 50 1, -30 10 30, -70 80 20, 40 50 1)"_s ) );
  std::unique_ptr<QgsGeometryEngine> line3DEngine( QgsGeometry::createGeometryEngine( line3D.constGet() ) );
  line3DEngine->prepareGeometry();

  const double distanceToLine3D = 14.88;
  QGSCOMPARENEAR( polygonEngine->distance( line3D.constGet() ), distanceToLine3D, 0.01 );
  QGSCOMPARENEAR( line3DEngine->distance( polygon.constGet() ), distanceToLine3D, 0.01 );
  QGSCOMPARENEAR( polygon.distance( line3D ), distanceToLine3D, 0.01 );
  QGSCOMPARENEAR( line3D.distance( polygon ), distanceToLine3D, 0.01 );
  QVERIFY( polygonEngine->distanceWithin( line3D.constGet(), distanceToLine3D + 0.01 ) );
  QVERIFY( line3DEngine->distanceWithin( polygon.constGet(), distanceToLine3D + 0.01 ) );

  /**
   * Test polygon and 3D point
   */
  QgsGeometry point3D( QgsGeometry::fromWkt( u"Point Z(40.3 50.1 10.2)"_s ) );
  std::unique_ptr<QgsGeometryEngine> point3DEngine( QgsGeometry::createGeometryEngine( point3D.constGet() ) );
  point3DEngine->prepareGeometry();
  const double distanceToPoint3D = 50.26;
  QGSCOMPARENEAR( polygonEngine->distance( point3D.constGet() ), distanceToPoint3D, 0.01 );
  QGSCOMPARENEAR( point3DEngine->distance( polygon.constGet() ), distanceToPoint3D, 0.01 );
  QGSCOMPARENEAR( polygon.distance( point3D ), distanceToPoint3D, 0.01 );
  QGSCOMPARENEAR( point3D.distance( polygon ), distanceToPoint3D, 0.01 );
  QVERIFY( polygonEngine->distanceWithin( point3D.constGet(), distanceToPoint3D + 0.01 ) );
  QVERIFY( point3DEngine->distanceWithin( polygon.constGet(), distanceToPoint3D + 0.01 ) );

  /**
   * Test polygon and 3D vertical line ((X Y Z1, X Y Z2, ..., X Y ZN, X Y Z1))
   */
  QgsGeometry line3DVertical( QgsGeometry::fromWkt( u"LineString Z(40.3 50.1 10, 40.3 50.1 -2, 40.3 50.1 -46, 40.3 50.1 10)"_s ) );
  std::unique_ptr<QgsGeometryEngine> line3DVerticalEngine( QgsGeometry::createGeometryEngine( line3DVertical.constGet() ) );
  line3DVerticalEngine->prepareGeometry();
  QGSCOMPARENEAR( polygonEngine->distance( line3DVertical.constGet() ), distanceToPoint3D, 0.01 );
  QGSCOMPARENEAR( line3DVerticalEngine->distance( polygon.constGet() ), distanceToPoint3D, 0.01 );
  QGSCOMPARENEAR( polygon.distance( line3DVertical ), distanceToPoint3D, 0.01 );
  QGSCOMPARENEAR( line3DVertical.distance( polygon ), distanceToPoint3D, 0.01 );
  QVERIFY( polygonEngine->distanceWithin( line3DVertical.constGet(), distanceToPoint3D + 0.01 ) );
  QVERIFY( line3DVerticalEngine->distanceWithin( polygon.constGet(), distanceToPoint3D + 0.01 ) );

  /**
   * Test polygon and 3D vertical line of two points ((X Y Z1, X Y Z2))
   */
  QgsGeometry line3DVertical2( QgsGeometry::fromWkt( u"LineString Z(40.3 50.1 10, 40.3 50.1 -2)"_s ) );
  std::unique_ptr<QgsGeometryEngine> line3DVertical2Engine( QgsGeometry::createGeometryEngine( line3DVertical2.constGet() ) );
  line3DVertical2Engine->prepareGeometry();
  QGSCOMPARENEAR( polygonEngine->distance( line3DVertical2.constGet() ), distanceToPoint3D, 0.01 );
  QGSCOMPARENEAR( line3DVertical2Engine->distance( polygon.constGet() ), distanceToPoint3D, 0.01 );
  QGSCOMPARENEAR( polygon.distance( line3DVertical2 ), distanceToPoint3D, 0.01 );
  QGSCOMPARENEAR( line3DVertical2.distance( polygon ), distanceToPoint3D, 0.01 );
  QVERIFY( polygonEngine->distanceWithin( line3DVertical2.constGet(), distanceToPoint3D + 0.01 ) );
  QVERIFY( line3DVertical2Engine->distanceWithin( polygon.constGet(), distanceToPoint3D + 0.01 ) );
}

void TestQgsGeometry::unaryUnion()
{
  //test QgsGeometry::unaryUnion with null geometry
  QString wkt1 = u"Polygon ((0 0, 10 0, 10 10, 0 10, 0 0 ))"_s;
  QString wkt2 = u"Polygon ((2 2, 4 2, 4 4, 2 4, 2 2))"_s;
  QgsGeometry geom1( QgsGeometry::fromWkt( wkt1 ) );
  QgsGeometry geom2( QgsGeometry::fromWkt( wkt2 ) );
  QgsGeometry empty;
  QVector<QgsGeometry> list;
  list << geom1 << empty << geom2;

  QgsGeometry result( QgsGeometry::unaryUnion( list ) );
  Q_UNUSED( result );
}

void TestQgsGeometry::dataStream()
{
  QString wkt = u"Point (40 50)"_s;
  QgsGeometry geom( QgsGeometry::fromWkt( wkt ) );

  QByteArray ba;
  QDataStream ds( &ba, QIODevice::ReadWrite );
  ds << geom;

  QgsGeometry resultGeometry;
  ds.device()->seek( 0 );
  ds >> resultGeometry;

  QCOMPARE( geom.constGet()->asWkt(), resultGeometry.constGet()->asWkt() );

  //also test with geometry without data
  QgsGeometry emptyGeom;

  QByteArray ba2;
  QDataStream ds2( &ba2, QIODevice::ReadWrite );
  ds2 << emptyGeom;

  ds2.device()->seek( 0 );
  ds2 >> resultGeometry;

  QVERIFY( resultGeometry.isNull() );
}

void TestQgsGeometry::exportToGeoJSON()
{
  //Point
  QString wkt = u"Point (40 50)"_s;
  QgsGeometry geom( QgsGeometry::fromWkt( wkt ) );
  QString obtained = geom.asJson();
  QString geojson = u"{\"coordinates\":[40.0,50.0],\"type\":\"Point\"}"_s;
  QCOMPARE( obtained, geojson );

  //MultiPoint
  wkt = u"MultiPoint (0 0, 10 0, 10 10, 20 10)"_s;
  geom = QgsGeometry::fromWkt( wkt );
  obtained = geom.asJson();
  geojson = u"{\"coordinates\":[[0.0,0.0],[10.0,0.0],[10.0,10.0],[20.0,10.0]],\"type\":\"MultiPoint\"}"_s;
  QCOMPARE( obtained, geojson );

  //Linestring
  wkt = u"LineString(0 0, 10 0, 10 10, 20 10)"_s;
  geom = QgsGeometry::fromWkt( wkt );
  obtained = geom.asJson();
  geojson = u"{\"coordinates\":[[0.0,0.0],[10.0,0.0],[10.0,10.0],[20.0,10.0]],\"type\":\"LineString\"}"_s;
  QCOMPARE( obtained, geojson );

  //MultiLineString
  wkt = u"MultiLineString ((0 0, 10 0, 10 10, 20 10),(30 30, 40 30, 40 40, 50 40))"_s;
  geom = QgsGeometry::fromWkt( wkt );
  obtained = geom.asJson();
  geojson = u"{\"coordinates\":[[[0.0,0.0],[10.0,0.0],[10.0,10.0],[20.0,10.0]],[[30.0,30.0],[40.0,30.0],[40.0,40.0],[50.0,40.0]]],\"type\":\"MultiLineString\"}"_s;
  QCOMPARE( obtained, geojson );

  //Polygon
  wkt = u"Polygon ((0 0, 10 0, 10 10, 0 10, 0 0 ),(2 2, 4 2, 4 4, 2 4, 2 2))"_s;
  geom = QgsGeometry::fromWkt( wkt );
  obtained = geom.asJson();
  geojson = u"{\"coordinates\":[[[0.0,0.0],[10.0,0.0],[10.0,10.0],[0.0,10.0],[0.0,0.0]],[[2.0,2.0],[4.0,2.0],[4.0,4.0],[2.0,4.0],[2.0,2.0]]],\"type\":\"Polygon\"}"_s;
  QCOMPARE( obtained, geojson );

  //MultiPolygon
  wkt = u"MultiPolygon (((0 0, 10 0, 10 10, 0 10, 0 0 )),((2 2, 4 2, 4 4, 2 4, 2 2)))"_s;
  geom = QgsGeometry::fromWkt( wkt );
  obtained = geom.asJson();
  geojson = u"{\"coordinates\":[[[[0.0,0.0],[10.0,0.0],[10.0,10.0],[0.0,10.0],[0.0,0.0]]],[[[2.0,2.0],[4.0,2.0],[4.0,4.0],[2.0,4.0],[2.0,2.0]]]],\"type\":\"MultiPolygon\"}"_s;
  QCOMPARE( obtained, geojson );

  // no geometry
  QgsGeometry nullGeom( nullptr );
  obtained = nullGeom.asJson();
  geojson = u"null"_s;
  QCOMPARE( obtained, geojson );
}

void TestQgsGeometry::dumpMultiPolygon( QgsMultiPolygonXY &multiPolygon )
{
  qDebug( "Multipolygon Geometry Dump" );
  for ( int i = 0; i < multiPolygon.size(); i++ )
  {
    QgsPolygonXY myPolygon = multiPolygon.at( i );
    qDebug( "\tPolygon in multipolygon: %d", i );
    dumpPolygon( myPolygon );
  }
}

void TestQgsGeometry::paintMultiPolygon( QgsMultiPolygonXY &multiPolygon )
{
  for ( int i = 0; i < multiPolygon.size(); i++ )
  {
    QgsPolygonXY myPolygon = multiPolygon.at( i );
    paintPolygon( myPolygon );
  }
}

void TestQgsGeometry::dumpPolygon( QgsPolygonXY &polygon )
{
  for ( int j = 0; j < polygon.size(); j++ )
  {
    const QgsPolylineXY &myPolyline = polygon.at( j ); //rings of polygon
    qDebug( "\t\tRing in polygon: %d", j );

    for ( int k = 0; k < myPolyline.size(); k++ )
    {
      const QgsPointXY &myPoint = myPolyline.at( k );
      qDebug( "\t\t\tPoint in ring %d : %s", k, myPoint.toString().toLocal8Bit().constData() );
    }
  }
}

void TestQgsGeometry::paintPolygon( QgsPolygonXY &polygon )
{
  QVector<QPointF> myPoints;
  for ( int j = 0; j < polygon.size(); j++ )
  {
    const QgsPolylineXY &myPolyline = polygon.at( j ); //rings of polygon
    for ( int k = 0; k < myPolyline.size(); k++ )
    {
      const QgsPointXY &myPoint = myPolyline.at( k );
      myPoints << QPointF( myPoint.x(), myPoint.y() );
    }
  }
  mpPainter->drawPolygon( myPoints );
}

void TestQgsGeometry::dumpPolyline( QgsPolylineXY &polyline )
{
  QVector<QPointF> myPoints;
  //  QgsPolyline myPolyline = polyline.at( j ); //rings of polygon
  for ( int j = 0; j < polyline.size(); j++ )
  {
    const QgsPointXY &myPoint = polyline.at( j );
    //    QgsPolyline myPolyline = polygon.at( j ); //rings of polygon
    myPoints << QPointF( myPoint.x(), myPoint.y() );
    qDebug( "\t\tPoint in line: %d", j );

    //    for ( int k = 0; k < myPolyline.size(); k++ )
    //    {
    //      QgsPointXY myPoint = myPolyline.at( k );
    //      qDebug( "\t\t\tPoint in ring %d : %s", k, myPoint.toString().toLocal8Bit().constData() );
    //      myPoints << QPointF( myPoint.x(), myPoint.y() );
    //    }
  }
  mpPainter->drawPolyline( myPoints );
}

void TestQgsGeometry::wkbInOut()
{
  // Premature end of WKB
  // See https://github.com/qgis/QGIS/issues/22184
  const char *hexwkb = "0102000000EF0000000000000000000000000000000000000000000000000000000000000000000000";
  int size;
  unsigned char *wkb = hex2bytes( hexwkb, &size );
  QgsGeometry g14182;
  // NOTE: wkb onwership transferred to QgsGeometry
  g14182.fromWkb( wkb, size );
  //QList<QgsGeometry::Error> errors;
  //g14182.validateGeometry(errors);
  // Check with valgrind !
  QString wkt = g14182.asWkt();
  QCOMPARE( wkt, QString() );

  //WKB with a truncated header
  const char *badHeaderHexwkb = "0102";
  wkb = hex2bytes( badHeaderHexwkb, &size );
  QgsGeometry badHeader;
  // NOTE: wkb onwership transferred to QgsGeometry
  badHeader.fromWkb( wkb, size );
  QVERIFY( badHeader.isNull() );
  QCOMPARE( badHeader.wkbType(), Qgis::WkbType::Unknown );
}

void TestQgsGeometry::directionNeutralSegmentation()
{
  //Tests, if segmentation of a circularstring is the same in both directions
  QString CWCircularStringWkt( u"CIRCULARSTRING( 0 0, 0.5 0.5, 0.83 7.33 )"_s );
  QgsCircularString *CWCircularString = static_cast<QgsCircularString *>( QgsGeometryFactory::geomFromWkt( CWCircularStringWkt ).release() );
  QgsLineString *CWLineString = CWCircularString->curveToLine();

  QString CCWCircularStringWkt( u"CIRCULARSTRING( 0.83 7.33, 0.5 0.5, 0 0 )"_s );
  QgsCircularString *CCWCircularString = static_cast<QgsCircularString *>( QgsGeometryFactory::geomFromWkt( CCWCircularStringWkt ).release() );
  QgsLineString *CCWLineString = CCWCircularString->curveToLine();
  QgsLineString *reversedCCWLineString = CCWLineString->reversed();

  QCOMPARE( CWLineString->asWkt(), reversedCCWLineString->asWkt() );
  bool equal = ( *CWLineString == *reversedCCWLineString );

  delete CWCircularString;
  delete CCWCircularString;
  delete CWLineString;
  delete CCWLineString;
  delete reversedCCWLineString;

  QVERIFY( equal );
}

void TestQgsGeometry::poleOfInaccessibility()
{
  QString poly1Wkt(
    "Polygon ((3116 3071, 3394 3431, 3563 3362, 3611 3205, 3599 3181, 3477 3281, 3449 3160, 3570 3127, 3354 3116,"
    " 3436 3008, 3158 2907, 2831 2438, 3269 2916, 3438 2885, 3295 2799, 3407 2772, 3278 2629, 3411 2689, 3329 2611,"
    " 3360 2531, 3603 2800, 3598 2501, 3317 2429, 3329 2401, 3170 2340, 3142 2291, 3524 2403, 3598 2233, 3460 2117,"
    " 3590 1931, 3364 1753, 3597 1875, 3639 1835, 3660 1733, 3600 1771, 3538 1694, 3661 1732, 3359 1554, 3334 1554,"
    " 3341 1588, 3317 1588, 3305 1644, 3286 1656, 3115 1255, 3072 1252, 3078 1335, 3046 1355, 2984 1234, 2983 1409,"
    " 2876 1222, 2525 1161, 2488 787, 2162 913, 2079 661, 2270 380, 2188 823, 2510 592, 2659 992, 2911 1118, 2943 938,"
    " 2957 1097, 3092 1002, 3006 1097, 3233 1282, 3325 1291, 3296 1116, 3333 1115, 3391 1333, 3434 1274, 3413 1326,"
    " 3449 1327, 3473 1408, 3490 1430, 3526 1434, 3198 -112, 3263 -87, 3289 -128, 4224 -128, 4224 -128, 3474 -128,"
    " 3475 -116, 3486 -120, 3458 -49, 3523 -78, 3513 -128, 3509 -119, 3509 -128, 3717 -128, 3705 -60, 3735 -16,"
    " 3714 38, 3758 88, 3825 47, 3812 -11, 3859 -51, 3871 49, 3760 149, 3636 -74, 3510 126, 3501 245, 3504 270,"
    " 3511 284, 3582 16, 3631 19, 3569 125, 3570 193, 3610 212, 3583 119, 3655 29, 3738 170, 3561 466, 3826 549,"
    " 3527 604, 3609 833, 3681 798, 3956 1127, 3917 964, 4043 850, 4049 1096, 4193 1052, 4191 1078, 4208 1106,"
    " 4222 1110, 4224 1109, 4224 1144, 4202 1158, 4177 1161, 4182 1181, 4075 1201, 4141 1275, 4215 1215, 4221 1223,"
    " 4219 1231, 4224 1243, 4224 1257, 4224 1262, 4224 1345, 4224 1339, 4224 1328, 4215 1335, 4203 1355, 4215 1369,"
    " 4224 1363, 4215 1377, 4208 1387, 4217 1401, 4224 1403, 4224 1520, 4219 1535, 4221 1544, 4199 1593, 4223 1595,"
    " 4206 1626, 4214 1648, 4224 1645, 4224 1640, 4224 2108, 4220 2125, 4224 2125, 4224 2143, 4205 2141, 4180 2159,"
    " 4201 2182, 4163 2189, 4176 2229, 4199 2211, 4210 2218, 4212 2210, 4223 2214, 4224 2207, 4224 2216, 4217 2225,"
    " 4221 2233, 4203 2227, 4209 2248, 4185 2240, 4198 2276, 4144 2218, 4091 2343, 4119 2332, 4121 2347, 4155 2337,"
    " 4180 2355, 4200 2342, 4201 2354, 4213 2352, 4224 2348, 4224 2356, 4207 2361, 4184 2358, 4176 2367, 4106 2355,"
    " 3983 2765, 4050 3151, 4139 2720, 4209 2589, 4211 2600, 4219 2599, 4224 2592, 4224 2574, 4223 2566, 4224 2562,"
    " 4224 2553, 4224 2552, 4224 -128, 4224 4224, 4205 4224, 4015 3513, 3993 3494, 3873 3533, 3887 3539, 3923 3524,"
    " 3950 3529, 4018 3572, 3987 3633, 3983 3571, 3955 3583, 3936 3547, 3882 3539, 3913 3557, 3920 3598, 3901 3596,"
    " 3923 3631, 3914 3628, 3919 3647, 3922 3656, 3917 3666, 3523 3438, 3631 3564, 3527 3597, 3718 3655, 3578 3672,"
    " 3660 3867, 3543 3628, 3416 3725, 3487 3503, 3274 3583, 3271 3644, 3197 3671, 3210 3775, 3184 3788, 3181 3672,"
    " 3306 3521, 3292 3508, 3229 3565, 3219 3564, 3216 3574, 3192 3578, 3297 3444, 3089 3395, 3029 3028, 2973 3133,"
    " 2529 2945, 2538 2811, 2461 2901, 2170 2839, 2121 2797, 2156 2733, 2105 2709, 2096 2695, 2114 2621, 2102 2693,"
    " 2168 2738, 2167 2778, 2447 2765, 2441 2866, 2527 2793, 2670 2938, 2626 2651, 2688 2623, 2740 2922, 3084 2960,"
    " 3116 3071),(4016 1878, 4029 1859, 4008 1839, 4006 1863, 4016 1878),(3315 1339, 3331 1324, 3290 1293, 3305 1315,"
    " 3315 1339),(4136 3071, 4136 3080, 4143 3020, 4137 3036, 4136 3071),(4218 3073, 4183 3114, 4117 3157, 4159 3147,"
    " 4218 3073),(3912 3542, 3934 3536, 3955 3536, 3937 3527, 3900 3540, 3912 3542),(4050 3172, 4043 3210, 4085 3209,"
    " 4090 3179, 4050 3172),(4151 2998, 4158 2977, 4159 2946, 4147 2988, 4151 2998),(2920 3005, 2935 2994, 2864 2973,"
    " 2905 3016, 2920 3005),(3571 2424, 3545 2469, 3608 2480, 3596 2434, 3571 2424),(4095 1229, 4073 1234, 4076 1293,"
    " 4121 1285, 4095 1229),(4173 1536, 4153 1576, 4166 1585, 4198 1571, 4188 1532, 4213 1535, 4224 1512, 4224 1511,"
    " 4209 1511, 4198 1506, 4190 1517, 4194 1509, 4192 1499, 4200 1496, 4202 1504, 4224 1510, 4224 1488, 4215 1486,"
    " 4216 1478, 4224 1472, 4224 1464, 4207 1458, 4193 1464, 4173 1536),(3934 1537, 3968 1630, 3960 1666, 3968 1673,"
    " 3975 1562, 3934 1537),(4182 1653, 4196 1624, 4166 1614, 4157 1674, 4216 1671, 4182 1653),(4200 1619, 4196 1620,"
    " 4200 1632, 4195 1642, 4207 1648, 4200 1619),(4026 1835, 4025 1830, 4016 1808, 4007 1836, 4026 1835),(4199 1384,"
    " 4182 1389, 4206 1412, 4216 1401, 4199 1384),(3926 1251, 3969 1206, 3913 1149, 3878 1173, 3876 1229, 3926 1251),"
    " (3926 1354, 3958 1389, 3997 1384, 3991 1352, 3960 1322, 3955 1299, 3926 1354),(3964 1319, 3974 1329, 3984 1285,"
    " 3963 1301, 3964 1319),(3687 959, 3696 903, 3678 885, 3665 930, 3687 959),(3452 79, 3437 124, 3456 149, 3476 141,"
    " 3452 79),(3751 927, 3738 906, 3719 942, 3739 929, 3751 927))"
  );

  QString poly2Wkt(
    "Polygon ((-128 4224, -128 2734, -11 2643, -101 2919, 120 2654, 19 2846, 217 2897, -13 2873, -79 2998, -106 2989,"
    " -128 3002, -128 4224, -128 4224, 1249 4224, 1247 4199, 1231 4132, 909 3902, 775 3278, 509 2903, 470 2603, 663 2311,"
    " 889 2134, 989 2146, 534 2585, 575 2880, 833 3112, 833 3037, 1025 2977, 834 3096, 946 3217, 923 3153, 971 3094,"
    " 997 3103, 1166 3423, 1198 3329, 1233 3367, 1270 3327, 1274 3354, 1290 3360, 1321 3322, 1331 3318, 1343 3325,"
    " 1310 3073, 1363 3093, 1413 3186, 1325 3398, 1458 3364, 1493 3426, 1526 3394, 1588 3465, 1417 3824, 1458 3825,"
    " 1522 3849, 1729 3488, 2018 3223, 1908 3291, 1924 3238, 1899 3187, 1913 3150, 2070 3041, 2102 3063, 2112 3053,"
    " 2168 3085, 2101 2994, 2265 2863, 1890 2593, 2106 2713, 2130 2706, 2108 2678, 2117 2647, 2105 2636, 2099 2604,"
    " 2094 2591, 2088 2575, 2088 2564, 2249 2751, 2441 2618, 2689 1728, 2681 2323, 2776 1685, 2711 1708, 2673 1680,"
    " 2675 1639, 2810 1522, 2765 1535, 2734 1510, 2850 1332, 2863 1186, 2847 1025, 2832 985, 2739 1025, 2850 1090,"
    " 2859 1174, 2853 1235, 2827 1235, 2839 1279, 2811 1286, 2751 1272, 2851 1160, 2788 1159, 2724 1204, 2713 1198,"
    " 2708 1213, 2699 1221, 2724 1179, 2797 1145, 2785 1123, 2848 1143, 2821 1092, 2284 980, 2288 963, 2264 962,"
    " 2261 948, 2247 958, 2194 947, 2120 900, 2047 809, 2434 923, 2450 817, 2528 737, 2527 667, 2641 544, 2641 460,"
    " 2710 452, 2687 447, 2681 435, 2693 330, 2772 327, 2766 291, 2779 245, 2769 219, 2771 198, 2816 219, 2781 342,"
    " 2612 647, 2903 188, 2803 539, 2950 206, 2927 342, 3123 339, 3092 300, 3073 175, 3082 160, 3412 -103, 4224 -128,"
    " 4032 167, 3572 63, 3554 109, 3606 211, 3604 232, 3454 124, 3332 345, 3237 212, 3181 415, 2953 364, 2761 692,"
    " 2819 788, 2997 769, 2997 626, 3199 659, 3155 730, 2929 805, 2908 841, 3218 717, 3276 744, 3246 723, 3270 658,"
    " 4223 473, 4224 589, 3906 681, 3818 677, 3915 686, 4224 592, 4224 4224, -128 4224, -128 4224),(2049 3181,"
    " 2224 3084, 2204 3040, 2169 3036, 2174 3084, 2155 3102, 2126 3123, 2109 3127, 2103 3102, 2049 3181),(1578 3811,"
    " 1567 3883, 1675 3768, 1658 3712, 1659 3751, 1578 3811),(2304 2930, 2335 2918, 2287 2880, 2279 2926, 2304 2930),"
    " (2316 2895, 2317 2895, 2316 2901, 2331 2901, 2332 2889, 2316 2895),(2304 2850, 2335 2861, 2344 2910, 2357 2828,"
    " 2304 2850),(1714 3583, 1725 3638, 1682 3717, 1797 3564, 1714 3583),(1537 3873, 1456 3827, 1405 3876, 1461 3898,"
    " 1537 3873),(2547 2560, 2375 2815, 2384 2825, 2470 2722, 2685 2336, 2648 2310, 2547 2560),(2107 3073, 2107 3098,"
    " 2144 3086, 2122 3073, 2113 3059, 2107 3073),(2117 3120, 2156 3099, 2164 3083, 2106 3103, 2117 3120),(2303 2981,"
    " 2226 3010, 2232 3064, 2286 3012, 2344 2928, 2303 2981),(2304 2858, 2291 2864, 2303 2885, 2324 2870, 2304 2858),"
    " (2175 3002, 2179 2983, 2152 2991, 2175 3002, 2175 3002),(2175 3022, 2150 3017, 2144 3048, 2159 3031, 2184 3030,"
    " 2175 3022),(2265 2953, 2270 2950, 2262 2950, 2254 2963, 2253 2979, 2265 2953),(2229 2928, 2250 2928, 2241 2922,"
    " 2239 2914, 2224 2900, 2237 2914, 2229 2928),(2531 2473, 2520 2466, 2521 2474, 2511 2503, 2531 2473),(2547 2526,"
    " 2529 2519, 2528 2541, 2544 2538, 2547 2526),(2559 646, 2513 810, 2463 835, 2462 930, 2746 731, 2559 646),(3840 653,"
    " 3809 641, 3718 689, 3547 733, 3553 712, 3440 780, 3840 653),(3327 741, 3242 750, 3195 745, 3180 758, 3326 764,"
    " 3440 742, 3327 741),(3282 702, 3265 699, 3273 721, 3290 714, 3282 702),(3762 662, 3783 654, 3786 638, 3742 653,"
    " 3762 662),(3071 703, 3082 741, 3079 655, 3064 657, 3071 703),(3881 637, 3904 647, 3914 626, 3861 638, 3881 637))"
  );

  QgsGeometry poly1 = QgsGeometry::fromWkt( poly1Wkt );
  QgsGeometry poly2 = QgsGeometry::fromWkt( poly2Wkt );

  double distance;
  QgsPointXY point = poly1.poleOfInaccessibility( 1, &distance ).asPoint();
  QGSCOMPARENEAR( point.x(), 3867.37, 0.01 );
  QGSCOMPARENEAR( point.y(), 2126.45, 0.01 );
  QGSCOMPARENEAR( distance, 289.51, 0.01 );

  point = poly1.poleOfInaccessibility( 50 ).asPoint();
  QGSCOMPARENEAR( point.x(), 3855.33, 0.01 );
  QGSCOMPARENEAR( point.y(), 2117.55, 0.01 );

  point = poly2.poleOfInaccessibility( 1 ).asPoint();
  QGSCOMPARENEAR( point.x(), 3263.50, 0.01 );
  QGSCOMPARENEAR( point.y(), 3263.50, 0.01 );

  //test degenerate polygons
  QgsGeometry degen1 = QgsGeometry::fromWkt( u"Polygon(( 0 0, 1 0, 2 0, 0 0 ))"_s );
  point = degen1.poleOfInaccessibility( 1 ).asPoint();
  QGSCOMPARENEAR( point.x(), 0, 0.01 );
  QGSCOMPARENEAR( point.y(), 0, 0.01 );

  QgsGeometry degen2 = QgsGeometry::fromWkt( u"Polygon(( 0 0, 1 0, 1 1 , 1 0, 0 0 ))"_s );
  point = degen2.poleOfInaccessibility( 1 ).asPoint();
  QGSCOMPARENEAR( point.x(), 0, 0.01 );
  QGSCOMPARENEAR( point.y(), 0, 0.01 );

  //empty geometry
  QVERIFY( QgsGeometry().poleOfInaccessibility( 1 ).isNull() );

  // not a polygon
  QgsGeometry lineString = QgsGeometry::fromWkt( u"LineString(1 0, 2 2 )"_s );
  QVERIFY( lineString.poleOfInaccessibility( 1 ).isNull() );

  // invalid threshold
  QVERIFY( poly1.poleOfInaccessibility( -1 ).isNull() );
  QVERIFY( poly1.poleOfInaccessibility( 0 ).isNull() );

  // curved geometry
  QgsGeometry curved = QgsGeometry::fromWkt(
    "CurvePolygon( CompoundCurve( CircularString(-0.44 0.35, 0.51 0.34, 0.56 0.21, 0.11 -0.33, 0.15 -0.35,"
    "-0.93 -0.30, -1.02 -0.22, -0.49 0.01, -0.23 -0.04),(-0.23 -0.04, -0.44, 0.35)))"
  );
  point = curved.poleOfInaccessibility( 0.01 ).asPoint();
  QGSCOMPARENEAR( point.x(), -0.4324, 0.0001 );
  QGSCOMPARENEAR( point.y(), -0.2434, 0.0001 );

  // multipolygon
  QgsGeometry multiPoly = QgsGeometry::fromWkt( u"MultiPolygon (((0 0, 10 0, 10 10, 0 10, 0 0)),((30 30, 50 30, 50 60, 30 60, 30 30)))"_s );
  point = multiPoly.poleOfInaccessibility( 0.01, &distance ).asPoint();
  QGSCOMPARENEAR( point.x(), 40, 0.0001 );
  QGSCOMPARENEAR( point.y(), 45, 0.0001 );
  QGSCOMPARENEAR( distance, 10.0, 0.00001 );
}

void TestQgsGeometry::makeValid_data()
{
  QTest::addColumn<QString>( "input" );
  QTest::addColumn<QString>( "expected" );

  QTest::newRow( "dimension collapse" ) << u"LINESTRING(0 0)"_s << QString();
  QTest::newRow( "unclosed ring" ) << u"POLYGON((10 22,10 32,20 32,20 22))"_s << u"Polygon ((10 22, 10 32, 20 32, 20 22, 10 22))"_s;
  QTest::newRow( "butterfly polygon (self-intersecting ring)" ) << u"POLYGON((0 0, 10 10, 10 0, 0 10, 0 0))"_s << u"MultiPolygon (((5 5, 10 10, 10 0, 5 5)),((0 0, 0 10, 5 5, 0 0)))"_s;
  QTest::newRow( "polygon with extra tail (a part of the ring does not form any area)" )
    << u"POLYGON((0 0, 1 0, 1 1, 0 1, 0 0, -1 0, 0 0))"_s
    << u"GeometryCollection (Polygon ((0 0, 0 1, 1 1, 1 0, 0 0)),LineString (0 0, -1 0))"_s;
  QTest::newRow( "collection with invalid geometries" )
    << u"GEOMETRYCOLLECTION(LINESTRING(0 0, 0 0), POLYGON((0 0, 10 10, 10 0, 0 10, 0 0)), LINESTRING(10 0, 10 10))"_s
    << u"GeometryCollection (MultiPolygon (((5 5, 10 10, 10 0, 5 5)),((0 0, 0 10, 5 5, 0 0))),LineString (10 0, 10 10),Point (0 0))"_s;
  QTest::newRow( "null line (#18077)" ) << u"MultiLineString ((356984.0625 6300089, 356984.0625 6300089))"_s << u"Point (356984.0625 6300089)"_s;
}

void TestQgsGeometry::makeValid()
{
  QFETCH( QString, input );
  QFETCH( QString, expected );

  QgsGeometry gInput = QgsGeometry::fromWkt( input );
  QVERIFY( !gInput.isNull() );

  QgsGeometry gValid = gInput.makeValid();
  gValid.normalize();
  QCOMPARE( gValid.asWkt(), expected );
}

void TestQgsGeometry::isSimple_data()
{
  QTest::addColumn<QString>( "wkt" );
  QTest::addColumn<bool>( "simple" );

  QTest::newRow( "linestring" ) << u"LINESTRING(0 0, 1 0, 1 1)"_s << true;
  QTest::newRow( "may be closed (linear ring)" ) << u"LINESTRING(0 0, 1 0, 1 1, 0 0)"_s << true;
  QTest::newRow( "self-intersection" ) << u"LINESTRING(0 0, 1 0, 1 1, 0 -1)"_s << false;
  QTest::newRow( "self-tangency" ) << u"LINESTRING(0 0, 1 0, 1 1, 0.5 0, 0 1)"_s << false;
  QTest::newRow( "points are simple" ) << u"POINT(1 1)"_s << true;
  QTest::newRow( "multipoint" ) << u"MULTIPOINT((1 1), (2 2))"_s << true;
  QTest::newRow( "must not contain the same point twice" ) << u"MULTIPOINT((1 1), (1 1))"_s << false;
  QTest::newRow( "multiline string simple" ) << u"MULTILINESTRING((0 0, 1 0), (0 1, 1 1))"_s << true;
  QTest::newRow( "must not intersect each other" ) << u"MULTILINESTRING((0 0, 1 1), (0 1, 1 0))"_s << false;
}

void TestQgsGeometry::isSimple()
{
  QFETCH( QString, wkt );
  QFETCH( bool, simple );

  QgsGeometry gInput = QgsGeometry::fromWkt( wkt );
  QVERIFY( !gInput.isNull() );

  bool res = gInput.isSimple();
  QCOMPARE( res, simple );
}

void TestQgsGeometry::contains()
{
  QgsGeometry geomTest = QgsGeometry::fromWkt( u"Polygon((0 0, 5 5, -2.1 12.1, -7.1 7.1))"_s );

  QgsPointXY pointInside( 1, 2 );
  QVERIFY( geomTest.contains( &pointInside ) );
  QVERIFY( geomTest.contains( QgsGeometry::fromWkt( u"Point(1 2)"_s ) ) );
  QVERIFY( geomTest.contains( pointInside.x(), pointInside.y() ) );

  QgsPointXY pointOutside( 3, 1 );
  QVERIFY( !geomTest.contains( &pointOutside ) );
  QVERIFY( !geomTest.contains( QgsGeometry::fromWkt( u"Point(3 1)"_s ) ) );
  QVERIFY( !geomTest.contains( pointOutside.x(), pointOutside.y() ) );
}

void TestQgsGeometry::reshapeGeometryLineMerge()
{
  int res;
  QgsGeometry g2D = QgsGeometry::fromWkt( u"LINESTRING(10 10, 20 20)"_s );
  QgsGeometry g3D = QgsGeometry::fromWkt( u"LINESTRING Z(10 10 1, 20 20 2)"_s );

  // prepare 2D reshaping line
  QgsPointSequence v2D_1, v2D_2;
  v2D_1 << QgsPoint( 20, 20 ) << QgsPoint( 30, 30 );
  v2D_2 << QgsPoint( 10, 10 ) << QgsPoint( -10, -10 );
  QgsLineString line2D_1( v2D_1 ), line2D_2( v2D_2 );

  // prepare 3D reshaping line
  QgsPointSequence v3D_1, v3D_2;
  v3D_1 << QgsPoint( Qgis::WkbType::PointZ, 20, 20, 2 ) << QgsPoint( Qgis::WkbType::PointZ, 30, 30, 3 );
  v3D_2 << QgsPoint( Qgis::WkbType::PointZ, 10, 10, 1 ) << QgsPoint( Qgis::WkbType::PointZ, -10, -10, -1 );
  QgsLineString line3D_1( v3D_1 ), line3D_2( v3D_2 );

  // append with 2D line
  QgsGeometry g2D_1 = g2D;
  res = static_cast<int>( g2D_1.reshapeGeometry( line2D_1 ) );
  QCOMPARE( res, 0 );
  QCOMPARE( g2D_1.asWkt(), QString( "LineString (10 10, 20 20, 30 30)" ) );

  // prepend with 2D line
  QgsGeometry g2D_2 = g2D;
  res = static_cast<int>( g2D_2.reshapeGeometry( line2D_2 ) );
  QCOMPARE( res, 0 );
  QCOMPARE( g2D_2.asWkt(), QString( "LineString (-10 -10, 10 10, 20 20)" ) );

  // append with 3D line
  QgsGeometry g3D_1 = g3D;
  res = static_cast<int>( g3D_1.reshapeGeometry( line3D_1 ) );
  QCOMPARE( res, 0 );
  QCOMPARE( g3D_1.asWkt(), QString( "LineString Z (10 10 1, 20 20 2, 30 30 3)" ) );

  // prepend with 3D line
  QgsGeometry g3D_2 = g3D;
  res = static_cast<int>( g3D_2.reshapeGeometry( line3D_2 ) );
  QCOMPARE( res, 0 );
  QCOMPARE( g3D_2.asWkt(), QString( "LineString Z (-10 -10 -1, 10 10 1, 20 20 2)" ) );
}

void TestQgsGeometry::createCollectionOfType()
{
  std::unique_ptr<QgsGeometryCollection> collect( QgsGeometryFactory::createCollectionOfType( Qgis::WkbType::Unknown ) );
  QVERIFY( !collect );
  collect = QgsGeometryFactory::createCollectionOfType( Qgis::WkbType::Point );
  QCOMPARE( collect->wkbType(), Qgis::WkbType::MultiPoint );
  QVERIFY( dynamic_cast<QgsMultiPoint *>( collect.get() ) );
  collect = QgsGeometryFactory::createCollectionOfType( Qgis::WkbType::PointM );
  QCOMPARE( collect->wkbType(), Qgis::WkbType::MultiPointM );
  QVERIFY( dynamic_cast<QgsMultiPoint *>( collect.get() ) );
  collect = QgsGeometryFactory::createCollectionOfType( Qgis::WkbType::PointZM );
  QCOMPARE( collect->wkbType(), Qgis::WkbType::MultiPointZM );
  QVERIFY( dynamic_cast<QgsMultiPoint *>( collect.get() ) );
  collect = QgsGeometryFactory::createCollectionOfType( Qgis::WkbType::PointZ );
  QCOMPARE( collect->wkbType(), Qgis::WkbType::MultiPointZ );
  QVERIFY( dynamic_cast<QgsMultiPoint *>( collect.get() ) );
  collect = QgsGeometryFactory::createCollectionOfType( Qgis::WkbType::MultiPoint );
  QCOMPARE( collect->wkbType(), Qgis::WkbType::MultiPoint );
  QVERIFY( dynamic_cast<QgsMultiPoint *>( collect.get() ) );
  collect = QgsGeometryFactory::createCollectionOfType( Qgis::WkbType::LineStringZ );
  QCOMPARE( collect->wkbType(), Qgis::WkbType::MultiLineStringZ );
  QVERIFY( dynamic_cast<QgsMultiLineString *>( collect.get() ) );
  collect = QgsGeometryFactory::createCollectionOfType( Qgis::WkbType::PolygonM );
  QCOMPARE( collect->wkbType(), Qgis::WkbType::MultiPolygonM );
  QVERIFY( dynamic_cast<QgsMultiPolygon *>( collect.get() ) );
  collect = QgsGeometryFactory::createCollectionOfType( Qgis::WkbType::GeometryCollectionZ );
  QCOMPARE( collect->wkbType(), Qgis::WkbType::GeometryCollectionZ );
  QVERIFY( dynamic_cast<QgsGeometryCollection *>( collect.get() ) );
  collect = QgsGeometryFactory::createCollectionOfType( Qgis::WkbType::CurvePolygonM );
  QCOMPARE( collect->wkbType(), Qgis::WkbType::MultiSurfaceM );
  QVERIFY( dynamic_cast<QgsMultiSurface *>( collect.get() ) );
}

void TestQgsGeometry::orientedMinimumBoundingBox()
{
  QgsGeometry geomTest;
  QgsGeometry result, resultTest;
  // empty
  result = geomTest.orientedMinimumBoundingBox();
  QVERIFY( result.isEmpty() );

  // oriented rectangle
  geomTest = QgsGeometry::fromWkt( u" Polygon((0 0, 5 5, -2.07106781186547462 12.07106781186547551, -7.07106781186547462 7.07106781186547551, 0 0)) "_s );
  result = geomTest.orientedMinimumBoundingBox();
  QgsGeometry expectedGeom = QgsGeometry::fromWkt(
    u" Polygon((-7.07106781186547462 7.07106781186547551, 0 0, 5 5, -2.07106781186547462 12.07106781186547551, -7.07106781186547462 7.07106781186547551)) "_s
  );
  QCOMPARE( result.asWkt( 3 ), u"Polygon ((-7.071 7.071, 0 0, 5 5, -2.071 12.071, -7.071 7.071))"_s );

  // Issue https://github.com/qgis/QGIS/issues/33532
  geomTest = QgsGeometry::fromWkt(
    u" Polygon ((264 -525, 248 -521, 244 -519, 233 -508, 231 -504, 210 -445, 196 -396, 180 -332, 178 -322, 176 -310, 174 -296, 174 -261, 176 -257, 178 -255, 183 -251, 193 -245, 197 -243, 413 -176, 439 -168, 447 -166, 465 -164, 548 -164, 552 -166, 561 -175, 567 -187, 602 -304, 618 -379, 618 -400, 616 -406, 612 -414, 606 -420, 587 -430, 575 -436, 547 -446, 451 -474, 437 -478, 321 -511, 283 -521, 275 -523, 266 -525, 264 -525)) "_s
  );
  result = geomTest.orientedMinimumBoundingBox();
  QString resultTestWKT = u"Polygon ((635.86 -420.08, 552.66 -134.85, 153.5 -251.27, 236.69 -536.51, 635.86 -420.08))"_s;
  QCOMPARE( result.asWkt( 2 ), resultTestWKT );

  // Issue https://github.com/qgis/QGIS/issues/47726
  geomTest = QgsGeometry::fromWkt(
    u"MultiPolygon (((-57 -30, -56.5 -30, -56 -30, -55.5 -30, -55.5 -29.6667, -55.5 -29.333, -55.5 -29, -56 -29, -56.5 -29, -57 -29, -57 -29.3333, -57 -29.6666, -57 -30)))"_s
  );
  result = geomTest.orientedMinimumBoundingBox();
  resultTestWKT = u"Polygon ((-57 -30, -55.5 -30, -55.5 -29, -57 -29, -57 -30))"_s;
  QCOMPARE( result.asWkt( 2 ), resultTestWKT );

  // Issue https://github.com/qgis/QGIS/issues/62126
  geomTest = QgsGeometry::fromWkt( u"Point (10 10)"_s );
  result = geomTest.orientedMinimumBoundingBox();
  resultTestWKT = u"Polygon ((10 10, 10 10, 10 10, 10 10, 10 10))"_s;
  QCOMPARE( result.asWkt( 2 ), resultTestWKT );

  geomTest = QgsGeometry::fromWkt( u"Point (10 20)"_s );
  double area, angle, width, height;
  result = geomTest.orientedMinimumBoundingBox( area, angle, width, height );
  resultTestWKT = u"Polygon ((10 20, 10 20, 10 20, 10 20, 10 20))"_s;
  QCOMPARE( result.asWkt( 2 ), resultTestWKT );
  QCOMPARE( area, 0.0 );
  QCOMPARE( angle, 0.0 );
  QCOMPARE( width, 0.0 );
  QCOMPARE( height, 0.0 );

  // Multipoint with multipart geometry
  geomTest = QgsGeometry::fromWkt( u"MULTIPOINT( 0 5, 0 -5, 0 0 )"_s );
  result = geomTest.orientedMinimumBoundingBox();
  resultTestWKT = u"Polygon ((0 -5, 0 -5, 0 5, 0 5, 0 -5))"_s;
  QCOMPARE( result.asWkt( 2 ), resultTestWKT );

  geomTest = QgsGeometry::fromWkt( u"MULTIPOINT( 0 5, 0 -5, 0 0 )"_s );
  result = geomTest.orientedMinimumBoundingBox( area, angle, width, height );
  resultTestWKT = u"Polygon ((0 -5, 0 -5, 0 5, 0 5, 0 -5))"_s;
  QCOMPARE( result.asWkt( 2 ), resultTestWKT );
  QCOMPARE( area, 0.0 );
  QCOMPARE( angle, 0.0 );
  QCOMPARE( width, 0.0 );
  QCOMPARE( height, 10 );

  // Multipoint with singlepart geometry
  geomTest = QgsGeometry::fromWkt( u"MULTIPOINT( 0 5 )"_s );
  result = geomTest.orientedMinimumBoundingBox();
  resultTestWKT = u"Polygon ((0 5, 0 5, 0 5, 0 5, 0 5))"_s;
  QCOMPARE( result.asWkt( 2 ), resultTestWKT );

  geomTest = QgsGeometry::fromWkt( u"MULTIPOINT( 0 5 )"_s );
  result = geomTest.orientedMinimumBoundingBox( area, angle, width, height );
  resultTestWKT = u"Polygon ((0 5, 0 5, 0 5, 0 5, 0 5))"_s;
  QCOMPARE( result.asWkt( 2 ), resultTestWKT );
  QCOMPARE( area, 0.0 );
  QCOMPARE( angle, 0.0 );
  QCOMPARE( width, 0.0 );
  QCOMPARE( height, 0.0 );

  geomTest = QgsGeometry::fromWkt( u"Point EMPTY"_s );
  result = geomTest.orientedMinimumBoundingBox();
  QCOMPARE( result.asWkt( 2 ), QString() );
}

void TestQgsGeometry::boundingBox()
{
  QgsGeometry geomTest;
  QgsRectangle nullRect;
  QCOMPARE( geomTest.boundingBox(), nullRect );

  geomTest = QgsGeometry::fromWkt( u"LINESTRING(-1 -2, 4 5)"_s );
  QCOMPARE( geomTest.boundingBox(), QgsRectangle( -1, -2, 4, 5 ) );
  QCOMPARE( geomTest.boundingBox3D(), QgsBox3D( QgsRectangle( -1, -2, 4, 5 ) ) );
}

void TestQgsGeometry::boundingBox3D()
{
  QgsGeometry geomTest;
  QCOMPARE( geomTest.boundingBox3D(), QgsBox3D() );

  QgsGeometry geomTest2D = QgsGeometry::fromWkt( u"Polygon((0 0, 5 5, -2.07106781186547462 12.07106781186547551, -7.07106781186547462 7.07106781186547551))"_s );
  QgsBox3D expectedResult2D = QgsBox3D( -7.07106781186547462, 0, std::numeric_limits<double>::quiet_NaN(), 5, 12.07106781186547551, std::numeric_limits<double>::quiet_NaN() );
  QCOMPARE( geomTest2D.boundingBox3D(), expectedResult2D );

  QgsGeometry geomTest3D = QgsGeometry::fromWkt( u"Polygon((0 0 0, 5 5 3, -2.07106781186547462 12.07106781186547551 4.3489, -7.07106781186547462 7.07106781186547551 -7.8909))"_s );
  QgsBox3D expectedResult3D = QgsBox3D( -7.07106781186547462, 0, -7.8909, 5, 12.07106781186547551, 4.3489 );
  QCOMPARE( geomTest3D.boundingBox3D(), expectedResult3D );
}

void TestQgsGeometry::minimalEnclosingCircle()
{
  QgsGeometry geomTest;
  QgsGeometry result, resultTest;
  QgsPointXY center;
  double radius;

  // empty
  result = geomTest.minimalEnclosingCircle( center, radius );
  QCOMPARE( center, QgsPointXY() );
  QCOMPARE( radius, 0.0 );
  QVERIFY( result.isNull() );

  // case 1
  geomTest = QgsGeometry::fromPointXY( QgsPointXY( 5, 5 ) );
  result = geomTest.minimalEnclosingCircle( center, radius );
  QCOMPARE( center, QgsPointXY( 5, 5 ) );
  QCOMPARE( radius, 0.0 );
  resultTest.set( QgsCircle( QgsPoint( center ), radius ).toPolygon( 36 ) );
  QCOMPARE( result.asWkt(), resultTest.asWkt() );

  // case 2
  geomTest = QgsGeometry::fromWkt( u"MULTIPOINT( 3 8, 7 4 )"_s );
  result = geomTest.minimalEnclosingCircle( center, radius, 6 );
  QGSCOMPARENEARPOINT( center, QgsPointXY( 5, 6 ), 0.0001 );
  QGSCOMPARENEAR( radius, sqrt( 2 ) * 2, 0.0001 );
  QCOMPARE( result.asWkt( 1 ), u"Polygon ((7 4, 4.3 3.3, 2.3 5.3, 3 8, 5.7 8.7, 7.7 6.7, 7 4))"_s );

  geomTest = QgsGeometry::fromWkt( u"LINESTRING( 0 5, 2 2, 0 -5, -1 -1 )"_s );
  result = geomTest.minimalEnclosingCircle( center, radius, 6 );
  QGSCOMPARENEARPOINT( center, QgsPointXY( 0, 0 ), 0.0001 );
  QGSCOMPARENEAR( radius, 5, 0.0001 );
  QCOMPARE( result.asWkt( 1 ), u"Polygon ((0 5, 4.3 2.5, 4.3 -2.5, 0 -5, -4.3 -2.5, -4.3 2.5, 0 5))"_s );

  geomTest = QgsGeometry::fromWkt( u"MULTIPOINT( 0 5, 2 2, 0 -5, -1 -1 )"_s );
  result = geomTest.minimalEnclosingCircle( center, radius, 6 );
  QGSCOMPARENEARPOINT( center, QgsPointXY( 0, 0 ), 0.0001 );
  QGSCOMPARENEAR( radius, 5, 0.0001 );
  QCOMPARE( result.asWkt( 1 ), u"Polygon ((0 5, 4.3 2.5, 4.3 -2.5, 0 -5, -4.3 -2.5, -4.3 2.5, 0 5))"_s );

  geomTest = QgsGeometry::fromWkt( u"POLYGON(( 0 5, 2 2, 0 -5, -1 -1 ))"_s );
  result = geomTest.minimalEnclosingCircle( center, radius, 6 );
  QGSCOMPARENEARPOINT( center, QgsPointXY( 0, 0 ), 0.0001 );
  QGSCOMPARENEAR( radius, 5, 0.0001 );
  resultTest.set( QgsCircle( QgsPoint( center ), radius ).toPolygon( 36 ) );
  QCOMPARE( result.asWkt( 1 ), u"Polygon ((0 5, 4.3 2.5, 4.3 -2.5, 0 -5, -4.3 -2.5, -4.3 2.5, 0 5))"_s );

  geomTest = QgsGeometry::fromWkt( u"MULTIPOINT( 0 5, 0 -5, 0 0 )"_s );
  result = geomTest.minimalEnclosingCircle( center, radius, 6 );
  QGSCOMPARENEARPOINT( center, QgsPointXY( 0, 0 ), 0.0001 );
  QGSCOMPARENEAR( radius, 5, 0.0001 );
  resultTest.set( QgsCircle( QgsPoint( center ), radius ).toPolygon( 36 ) );
  QCOMPARE( result.asWkt( 1 ), u"Polygon ((0 5, 4.3 2.5, 4.3 -2.5, 0 -5, -4.3 -2.5, -4.3 2.5, 0 5))"_s );

  // case 3
  geomTest = QgsGeometry::fromWkt( u"MULTIPOINT((0 0), (5 5), (0 -5), (0 5), (-5 0))"_s );
  result = geomTest.minimalEnclosingCircle( center, radius, 6 );
  QGSCOMPARENEARPOINT( center, QgsPointXY( 0.8333, 0.8333 ), 0.0001 );
  QGSCOMPARENEAR( radius, 5.8926, 0.0001 );
  resultTest.set( QgsCircle( QgsPoint( center ), radius ).toPolygon( 36 ) );
  QCOMPARE( result.asWkt( 1 ), u"Polygon ((0.8 6.7, 5.9 3.8, 5.9 -2.1, 0.8 -5.1, -4.3 -2.1, -4.3 3.8, 0.8 6.7))"_s );
}

void TestQgsGeometry::splitGeometry()
{
  QVector<QgsGeometry> newGeoms;
  QgsPointSequence testPoints;
  qDebug() << GEOSversion() << "\n";
  QgsGeometry g1 = QgsGeometry::fromWkt(
    u"Polygon ((492980.38648063864093274 7082334.45244149677455425, 493082.65415841294452548 7082319.87918917648494244, 492980.38648063858272508 7082334.45244149677455425, 492980.38648063864093274 7082334.45244149677455425))"_s
  );
#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
  // This test was added back in the days for checking that a crash was no longer present.
  // Now, GEOS 3.15's geometry splitter returns an engine error ("Splitting polygonal geometry failed to preserve area").
  // Note that the base geometry is and has always been valid.
  Qgis::GeometryOperationResult result = Qgis::GeometryOperationResult::GeometryEngineError;
#else
  Qgis::GeometryOperationResult result = Qgis::GeometryOperationResult::InvalidBaseGeometry;
#endif
  QCOMPARE( g1.splitGeometry( QgsPointSequence() << QgsPoint( 493825.46541286131832749, 7082214.02779923938214779 ) << QgsPoint( 492955.04876351181883365, 7082338.06309300474822521 ), newGeoms, false, testPoints ), result );
  QVERIFY( newGeoms.isEmpty() );

  // Bug https://github.com/qgis/QGIS/issues/33489
  QgsGeometry g2 = QgsGeometry::fromWkt( "CompoundCurveZ ((2749546.2003820720128715 1262904.45356595050543547 100, 2749557.82053794478997588 1262920.05570670193992555 200))" );
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( QgsPointSequence() << QgsPoint( 2749544.19, 1262914.79, 0 ) << QgsPoint( 2749557.64, 1262897.30, 0 ), newGeoms, false, testPoints ), Qgis::GeometryOperationResult::Success );
  QVERIFY( newGeoms.count() == 1 );
  QCOMPARE( newGeoms[0].asWkt( 2 ), u"LineString Z (2749549.12 1262908.38 125.14, 2749557.82 1262920.06 200)"_s );

  // This should obviously not crash
  g2 = QgsGeometry::fromWkt( "CompoundCurve ((1 1, 2 2, 3 3))" );
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( QgsPointSequence() << QgsPoint( 2, 2 ), newGeoms, false, testPoints ), Qgis::GeometryOperationResult::Success );
  QVERIFY( newGeoms.count() == 1 );
  QCOMPARE( newGeoms[0].asWkt( 2 ), u"LineString (2 2, 3 3)"_s );

  // Do not split on self-intersections - https://github.com/qgis/QGIS/issues/14070
  g2 = QgsGeometry::fromWkt( "LineString (0 0, 10 0, 10 2, 6 2, 6 -2, 3 -2, 3 2, 0 2, 0 0)" );
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( QgsPointSequence() << QgsPoint( 0, 1 ) << QgsPoint( 11, 1 ) << QgsPoint( 11, -1 ) << QgsPoint( 0, -1 ), newGeoms, false, testPoints ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 6 );
  QCOMPARE( newGeoms[0].asWkt( 2 ), u"LineString (10 1, 10 2, 6 2, 6 1)"_s );
  QCOMPARE( newGeoms[1].asWkt( 2 ), u"LineString (6 1, 6 -1)"_s );
  QCOMPARE( newGeoms[2].asWkt( 2 ), u"LineString (6 -1, 6 -2, 3 -2, 3 -1)"_s );
  QCOMPARE( newGeoms[3].asWkt( 2 ), u"LineString (3 -1, 3 1)"_s );
  QCOMPARE( newGeoms[4].asWkt( 2 ), u"LineString (3 1, 3 2, 0 2, 0 1)"_s );
  QCOMPARE( newGeoms[5].asWkt( 2 ), u"LineString (0 1, 0 0)"_s );

  // Same, but with a single split point on an existing vertex
  g2 = QgsGeometry::fromWkt( "LineString (0 0, 10 0, 10 2, 6 2, 6 -2, 3 -2, 3 2, 0 2, 0 0)" );
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( QgsPointSequence() << QgsPoint( 6, 2 ), newGeoms, false, testPoints ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 1 );
  QCOMPARE( newGeoms[0].asWkt( 2 ), u"LineString (6 2, 6 -2, 3 -2, 3 2, 0 2, 0 0)"_s );

  // Test splitting Z enabled line on an existing vertex - https://github.com/qgis/QGIS/issues/49403
  g2 = QgsGeometry::fromWkt( "LineString Z (0 0 0, 1 1 1, 2 2 2 )" );
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( QgsPointSequence() << QgsPoint( 1, 1 ), newGeoms, false, testPoints ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 1 );
  QCOMPARE( newGeoms[0].asWkt( 2 ), u"LineString Z (1 1 1, 2 2 2)"_s );

  // Test split geometry with topological editing
  QVector<QgsPointXY> testPointsXY;
  testPoints.clear();
  newGeoms.clear();
  g1 = QgsGeometry::fromWkt( u"Polygon ((1.0 1.0, 1.0 100.0, 100.0 100.0, 100.0 1.0, 1.0 1.0))"_s );
  QCOMPARE( g1.splitGeometry( QgsPointSequence() << QgsPoint( 0.0, 42.0 ) << QgsPoint( 101.0, 42.0 ), newGeoms, true, testPoints ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 1 );
  QCOMPARE( testPoints.count(), 2 );
  QgsGeometry::convertPointList( testPoints, testPointsXY );
  QVERIFY( QgsGeometry::fromWkt( u"Linestring (1.0 42.0, 100.0 42.0)"_s ).touches( QgsGeometry::fromPointXY( testPointsXY.at( 0 ) ) ) );
  QVERIFY( QgsGeometry::fromWkt( u"Linestring (1.0 42.0, 100.0 42.0)"_s ).touches( QgsGeometry::fromPointXY( testPointsXY.at( 1 ) ) ) );

  testPointsXY.clear();
  testPoints.clear();
  newGeoms.clear();
  g1 = QgsGeometry::fromWkt( u"Linestring (1.0 1.0, 1.0 100.0, 100.0 100.0, 100.0 1.0, 1.0 1.0)"_s );
  QCOMPARE( g1.splitGeometry( QgsPointSequence() << QgsPoint( 0.0, 42.0 ) << QgsPoint( 101.0, 42.0 ), newGeoms, true, testPoints ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 2 );
  QCOMPARE( testPoints.count(), 2 );
  QgsGeometry::convertPointList( testPoints, testPointsXY );
  QVERIFY( QgsGeometry::fromWkt( u"Linestring (1.0 42.0, 100.0 42.0)"_s ).touches( QgsGeometry::fromPointXY( testPointsXY.at( 0 ) ) ) );
  QVERIFY( QgsGeometry::fromWkt( u"Linestring (1.0 42.0, 100.0 42.0)"_s ).touches( QgsGeometry::fromPointXY( testPointsXY.at( 1 ) ) ) );

  // Test split parts with topological editing
  testPointsXY.clear();
  testPoints.clear();
  newGeoms.clear();
  g1 = QgsGeometry::fromWkt( u"Polygon ((1.0 1.0, 1.0 100.0, 100.0 100.0, 100.0 1.0, 1.0 1.0))"_s );
  QCOMPARE( g1.splitGeometry( QgsPointSequence() << QgsPoint( 0.0, 42.0 ) << QgsPoint( 101.0, 42.0 ), newGeoms, true, testPoints, false ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 2 );
  QCOMPARE( testPoints.count(), 2 );
  QgsGeometry::convertPointList( testPoints, testPointsXY );
  QVERIFY( QgsGeometry::fromWkt( u"Linestring (1.0 42.0, 100.0 42.0)"_s ).touches( QgsGeometry::fromPointXY( testPointsXY.at( 0 ) ) ) );
  QVERIFY( QgsGeometry::fromWkt( u"Linestring (1.0 42.0, 100.0 42.0)"_s ).touches( QgsGeometry::fromPointXY( testPointsXY.at( 1 ) ) ) );

  testPointsXY.clear();
  testPoints.clear();
  newGeoms.clear();
  g1 = QgsGeometry::fromWkt( u"Linestring (1.0 1.0, 1.0 100.0, 100.0 100.0, 100.0 1.0, 1.0 1.0)"_s );
  QCOMPARE( g1.splitGeometry( QgsPointSequence() << QgsPoint( 0.0, 42.0 ) << QgsPoint( 101.0, 42.0 ), newGeoms, true, testPoints, false ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 3 );
  QCOMPARE( testPoints.count(), 2 );
  QgsGeometry::convertPointList( testPoints, testPointsXY );
  QVERIFY( QgsGeometry::fromWkt( u"Linestring (1.0 42.0, 100.0 42.0)"_s ).touches( QgsGeometry::fromPointXY( testPointsXY.at( 0 ) ) ) );
  QVERIFY( QgsGeometry::fromWkt( u"Linestring (1.0 42.0, 100.0 42.0)"_s ).touches( QgsGeometry::fromPointXY( testPointsXY.at( 1 ) ) ) );

  // Repeat previous tests with QVector<QgsPointXY> instead of QgsPointSequence
  // Those tests are for the deprecated QgsGeometry::splitGeometry() variant and should be removed in QGIS 5.0
  Q_NOWARN_DEPRECATED_PUSH
  // Test splitting Z enabled line on an existing vertex - https://github.com/qgis/QGIS/issues/49403
  g2 = QgsGeometry::fromWkt( "LineString Z (0 0 0, 1 1 1, 2 2 2 )" );
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( QgsPolylineXY() << QgsPointXY( 1, 1 ), newGeoms, false, testPointsXY ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 1 );
  QCOMPARE( newGeoms[0].asWkt( 2 ), u"LineString Z (1 1 1, 2 2 2)"_s );

  // Test split geometry with topological editing
  testPointsXY.clear();
  newGeoms.clear();
  g1 = QgsGeometry::fromWkt( u"Polygon ((1.0 1.0, 1.0 100.0, 100.0 100.0, 100.0 1.0, 1.0 1.0))"_s );
  QCOMPARE( g1.splitGeometry( QgsPolylineXY() << QgsPointXY( 0.0, 42.0 ) << QgsPointXY( 101.0, 42.0 ), newGeoms, true, testPointsXY ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 1 );
  QCOMPARE( testPointsXY.count(), 2 );
  QVERIFY( QgsGeometry::fromWkt( u"Linestring (1.0 42.0, 100.0 42.0)"_s ).touches( QgsGeometry::fromPointXY( testPointsXY.at( 0 ) ) ) );
  QVERIFY( QgsGeometry::fromWkt( u"Linestring (1.0 42.0, 100.0 42.0)"_s ).touches( QgsGeometry::fromPointXY( testPointsXY.at( 1 ) ) ) );

  testPointsXY.clear();
  newGeoms.clear();
  g1 = QgsGeometry::fromWkt( u"Linestring (1.0 1.0, 1.0 100.0, 100.0 100.0, 100.0 1.0, 1.0 1.0)"_s );
  QCOMPARE( g1.splitGeometry( QgsPolylineXY() << QgsPointXY( 0.0, 42.0 ) << QgsPointXY( 101.0, 42.0 ), newGeoms, true, testPointsXY ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 2 );
  QCOMPARE( testPointsXY.count(), 2 );
  QVERIFY( QgsGeometry::fromWkt( u"Linestring (1.0 42.0, 100.0 42.0)"_s ).touches( QgsGeometry::fromPointXY( testPointsXY.at( 0 ) ) ) );
  QVERIFY( QgsGeometry::fromWkt( u"Linestring (1.0 42.0, 100.0 42.0)"_s ).touches( QgsGeometry::fromPointXY( testPointsXY.at( 1 ) ) ) );

  // Test split parts with topological editing
  testPointsXY.clear();
  newGeoms.clear();
  g1 = QgsGeometry::fromWkt( u"Polygon ((1.0 1.0, 1.0 100.0, 100.0 100.0, 100.0 1.0, 1.0 1.0))"_s );
  QCOMPARE( g1.splitGeometry( QgsPolylineXY() << QgsPointXY( 0.0, 42.0 ) << QgsPointXY( 101.0, 42.0 ), newGeoms, true, testPointsXY, false ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 2 );
  QCOMPARE( testPointsXY.count(), 2 );
  QVERIFY( QgsGeometry::fromWkt( u"Linestring (1.0 42.0, 100.0 42.0)"_s ).touches( QgsGeometry::fromPointXY( testPointsXY.at( 0 ) ) ) );
  QVERIFY( QgsGeometry::fromWkt( u"Linestring (1.0 42.0, 100.0 42.0)"_s ).touches( QgsGeometry::fromPointXY( testPointsXY.at( 1 ) ) ) );

  testPointsXY.clear();
  newGeoms.clear();
  g1 = QgsGeometry::fromWkt( u"Linestring (1.0 1.0, 1.0 100.0, 100.0 100.0, 100.0 1.0, 1.0 1.0)"_s );
  QCOMPARE( g1.splitGeometry( QgsPolylineXY() << QgsPointXY( 0.0, 42.0 ) << QgsPointXY( 101.0, 42.0 ), newGeoms, true, testPointsXY, false ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 3 );
  QCOMPARE( testPointsXY.count(), 2 );
  QVERIFY( QgsGeometry::fromWkt( u"Linestring (1.0 42.0, 100.0 42.0)"_s ).touches( QgsGeometry::fromPointXY( testPointsXY.at( 0 ) ) ) );
  QVERIFY( QgsGeometry::fromWkt( u"Linestring (1.0 42.0, 100.0 42.0)"_s ).touches( QgsGeometry::fromPointXY( testPointsXY.at( 1 ) ) ) );
  Q_NOWARN_DEPRECATED_POP

  // Should not crash - https://github.com/qgis/QGIS/issues/50948
  g2 = QgsGeometry::fromWkt( "LineString ( -63294.10966012725839391 -79156.27234554117603693, -63290.25259721937618451 -79162.78533450335089583, -63290.25259721936890855 -79162.78533450335089583)" );
#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
  QString g2WktBefore = g2.asWkt( 17 );
#endif
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( QgsPointSequence() << QgsPoint( -63290.25259721936890855, -79165.28533450335089583 ) << QgsPoint( -63290.25259721936890855, -79160.28533450335089583 ), newGeoms, false, testPoints ), Qgis::GeometryOperationResult::Success );
#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
  // The blade should not really cut the line, since the line's endpoint lies on the blade.
  QCOMPARE( newGeoms.count(), 0 );
  // Since split returned success and splitFeature param was implicitly true, the base geom was supposed to be split.
  // Check that the resulting (split) geometry still matches the original one.
  QCOMPARE( g2.asWkt( 17 ), g2WktBefore );
#else
  QCOMPARE( newGeoms.count(), 1 );
  QCOMPARE( newGeoms[0].asWkt( 17 ), u"LineString (-63290.25259721937618451 -79162.78533450335089583, -63290.25259721936890855 -79162.78533450335089583)"_s );
#endif

  // Should not split the first part - https://github.com/qgis/QGIS/issues/54155
  g2 = QgsGeometry::fromWkt( "MultiLinestring((0 1, 1 0),(0 2, 2 0))" );
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( QgsPointSequence() << QgsPoint( 0.8, 0.8 ) << QgsPoint( 1.2, 1.2 ), newGeoms, false, testPoints, false ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 3 );
#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
  QStringList newGeomWkts;
  newGeomWkts << newGeoms[0].asWkt( 0 ) << newGeoms[1].asWkt( 0 ) << newGeoms[2].asWkt( 0 );

  QVERIFY( newGeomWkts.contains( u"MultiLineString ((0 2, 1 1))"_s ) );
  QVERIFY( newGeomWkts.contains( u"MultiLineString ((1 1, 2 0))"_s ) );
  QVERIFY( newGeomWkts.contains( u"MultiLineString ((0 1, 1 0))"_s ) );
#else
  QCOMPARE( newGeoms[0].asWkt( 0 ), u"MultiLineString ((0 2, 1 1))"_s );
  QCOMPARE( newGeoms[1].asWkt( 0 ), u"MultiLineString ((1 1, 2 0))"_s );
  QCOMPARE( newGeoms[2].asWkt( 0 ), u"MultiLineString ((0 1, 1 0))"_s );
#endif

  // Split point with no Z should not affect the Z of new geoms
  g2 = QgsGeometry::fromWkt( "LineString Z (0 0 0, 10 10 10)" );
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( QgsPointSequence() << QgsPoint( 2, 2 ), newGeoms, false, testPoints, false ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 2 );
  QCOMPARE( newGeoms[0].asWkt( 0 ), u"LineString Z (0 0 0, 2 2 2)"_s );
  QCOMPARE( newGeoms[1].asWkt( 0 ), u"LineString Z (2 2 2, 10 10 10)"_s );

  // Split point Z should not propagate to new geoms
  g2 = QgsGeometry::fromWkt( "LineString Z (0 0 0, 10 10 10)" );
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( QgsPointSequence() << QgsPoint( 2, 2, 42 ), newGeoms, false, testPoints, false ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 2 );
  QCOMPARE( newGeoms[0].asWkt( 0 ), u"LineString Z (0 0 0, 2 2 2)"_s );
  QCOMPARE( newGeoms[1].asWkt( 0 ), u"LineString Z (2 2 2, 10 10 10)"_s );

  // Split point Z should not affect a 2d geometry
  g2 = QgsGeometry::fromWkt( "LineString (0 0, 10 10)" );
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( QgsPointSequence() << QgsPoint( 2, 2, 42 ), newGeoms, false, testPoints, false ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 2 );
  QCOMPARE( newGeoms[0].asWkt( 0 ), u"LineString (0 0, 2 2)"_s );
  QCOMPARE( newGeoms[1].asWkt( 0 ), u"LineString (2 2, 10 10)"_s );

  // Splitting 3d polygon with 2d line should interpolate Z values
  g2 = QgsGeometry::fromWkt( "PolygonZ ((0 5 10, 0 10 20, 10 10 30, 10 5 20, 0 5 10))" );
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( QgsPointSequence() << QgsPoint( 1, 11 ) << QgsPoint( 1, 5 ), newGeoms, false, testPoints, false ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 2 );
  QgsGeometry geom = newGeoms[0];
  geom.normalize();
  QCOMPARE( geom.asWkt( 0 ), u"Polygon Z ((0 5 10, 0 10 20, 1 10 21, 1 5 11, 0 5 10))"_s );
  geom = newGeoms[1];
  geom.normalize();
  QCOMPARE( geom.asWkt( 0 ), u"Polygon Z ((1 5 11, 1 10 21, 10 10 30, 10 5 20, 1 5 11))"_s );

  // Splitting 3d polygon with 3d line should interpolate Z values from geometry and ignore ones from split line
  g2 = QgsGeometry::fromWkt( "PolygonZ ((0 5 10, 0 10 20, 10 10 30, 10 5 20, 0 5 10))" );
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( QgsPointSequence() << QgsPoint( 1, 11, 42 ) << QgsPoint( 1, 5, 42 ), newGeoms, false, testPoints, false ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 2 );
  geom = newGeoms[0];
  geom.normalize();
  QCOMPARE( geom.asWkt( 0 ), u"Polygon Z ((0 5 10, 0 10 20, 1 10 21, 1 5 11, 0 5 10))"_s );
  geom = newGeoms[1];
  geom.normalize();
  QCOMPARE( geom.asWkt( 0 ), u"Polygon Z ((1 5 11, 1 10 21, 10 10 30, 10 5 20, 1 5 11))"_s );

#ifdef GEOS_SUPPORTS_ZM
  // Issue #40796: Loss of M values when splitting features
  g2 = QgsGeometry::fromWkt( "LineString ZM (100 100 10 20, 110 110 11 21, 120 120 12 22)" );
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( QgsPointSequence() << QgsPoint( 110, 110 ) << QgsPoint( 110, 110.5 ), newGeoms, false, testPoints, true ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 1 );
  QCOMPARE( newGeoms[0].asWkt( 0 ), u"LineString ZM (110 110 11 21, 120 120 12 22)"_s );
  QCOMPARE( g2.asWkt( 0 ), u"LineString ZM (100 100 10 20, 110 110 11 21)"_s );
#endif

#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
  // Empty GEOMETRY COLLECTION result
  g2 = QgsGeometry::fromWkt( "CURVEPOLYGON ((295 -161, 218 -315, 437 -251, 295 -161))" );
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( QgsPointSequence() << QgsPoint( 0, 0 ) << QgsPoint( 1, 1 ), newGeoms, false, testPoints, false ), Qgis::GeometryOperationResult::NothingHappened );
  QCOMPARE( newGeoms.count(), 0 );
#endif
}

void TestQgsGeometry::splitGeometryByCurve()
{
  QVector<QgsGeometry> newGeoms;
  QgsPointSequence testPoints;
  QgsGeometry geom;
  QgsGeometry g2;

#if GEOS_VERSION_NUM >= GEOS_COMPUTE_VERSION( 3, 15, 0 )
  // Splitting 2d polygon with 2d circular string should return curved geometries
  g2 = QgsGeometry::fromWkt( "Polygon ((0 5, 0 10, 10 10, 10 5, 0 5))" );
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( new QgsCircularString( QgsPoint( 1, 10 ), QgsPoint( 3, 7 ), QgsPoint( 1, 5 ) ), newGeoms, false, false, testPoints, false ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 2 );
  geom = newGeoms[0];
  QCOMPARE( geom.asWkt(), u"CurvePolygon (CompoundCurve ((0 5, 0 10, 1 10),CircularString (1 10, 3 7, 1 5),(1 5, 0 5)))"_s );
  geom = newGeoms[1];
  QCOMPARE( geom.asWkt(), u"CurvePolygon (CompoundCurve ((1 10, 10 10, 10 5, 1 5),CircularString (1 5, 3 7, 1 10)))"_s );
#endif

  // Splitting 3d polygon with 2d line should interpolate Z values
  g2 = QgsGeometry::fromWkt( "PolygonZ ((0 5 10, 0 10 20, 10 10 30, 10 5 20, 0 5 10))" );
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( new QgsLineString( QgsPoint( 1, 11 ), QgsPoint( 1, 5 ) ), newGeoms, false, false, testPoints, false ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 2 );
  geom = newGeoms[0];
  geom.normalize();
  QCOMPARE( geom.asWkt( 0 ), u"Polygon Z ((0 5 10, 0 10 20, 1 10 21, 1 5 11, 0 5 10))"_s );
  geom = newGeoms[1];
  geom.normalize();
  QCOMPARE( geom.asWkt( 0 ), u"Polygon Z ((1 5 11, 1 10 21, 10 10 30, 10 5 20, 1 5 11))"_s );

  // Splitting 3d polygon with 3d line should interpolate Z values from geometry and ignore ones from split line
  g2 = QgsGeometry::fromWkt( "PolygonZ ((0 5 10, 0 10 20, 10 10 30, 10 5 20, 0 5 10))" );
  testPoints.clear();
  newGeoms.clear();
  QCOMPARE( g2.splitGeometry( new QgsLineString( QgsPoint( 1, 11, 42 ), QgsPoint( 1, 5, 42 ) ), newGeoms, false, false, testPoints, false ), Qgis::GeometryOperationResult::Success );
  QCOMPARE( newGeoms.count(), 2 );
  geom = newGeoms[0];
  geom.normalize();
  QCOMPARE( geom.asWkt( 0 ), u"Polygon Z ((0 5 10, 0 10 20, 1 10 21, 1 5 11, 0 5 10))"_s );
  geom = newGeoms[1];
  geom.normalize();
  QCOMPARE( geom.asWkt( 0 ), u"Polygon Z ((1 5 11, 1 10 21, 10 10 30, 10 5 20, 1 5 11))"_s );
}

void TestQgsGeometry::snappedToGrid()
{
  // points
  {
    auto check = []( QgsPoint *_a, QgsPoint const &b ) {
      std::unique_ptr<QgsPoint> a { _a };
      // because it is to check after snapping, there shouldn't be small precision errors

      if ( !std::isnan( b.x() ) )
        QVERIFY( ( float ) a->x() == ( float ) b.x() );

      if ( !std::isnan( b.y() ) )
        QVERIFY( ( float ) a->y() == ( float ) b.y() );

      if ( !std::isnan( b.z() ) )
        QVERIFY( ( float ) a->z() == ( float ) b.z() );

      if ( !std::isnan( b.m() ) )
        QVERIFY( ( float ) a->m() == ( float ) b.m() );
    };


    check( QgsPoint( 0, 0 ).snappedToGrid( 1, 1 ), QgsPoint( 0, 0 ) );

    check( QgsPoint( 1, 2.732 ).snappedToGrid( 1, 1 ), QgsPoint( 1, 3 ) );

    check( QgsPoint( 1.3, 6.4 ).snappedToGrid( 1, 1 ), QgsPoint( 1, 6 ) );

    check( QgsPoint( 1.3, 6.4 ).snappedToGrid( 1, 0 ), QgsPoint( 1, 6.4 ) );


    // multiple checks with the same point
    auto p1 = QgsPoint( 1.38, 2.4432 );

    check( p1.snappedToGrid( 1, 1 ), QgsPoint( 1, 2 ) );

    check( p1.snappedToGrid( 1, 0.1 ), QgsPoint( 1, 2.4 ) );

    check( p1.snappedToGrid( 1, 0.01 ), QgsPoint( 1, 2.44 ) );

    // Let's test more dimensions
    auto p2 = QgsPoint( 4.2134212, 543.1231, 0.123, 12.944145 );

    check( p2.snappedToGrid( 0, 0, 0, 0 ), p2 );

    check( p2.snappedToGrid( 0, 0, 1, 1 ), QgsPoint( 4.2134212, 543.1231, 0, 13 ) );

    check( p2.snappedToGrid( 1, 0.1, 0.01, 0.001 ), QgsPoint( 4, 543.1, 0.12, 12.944 ) );
  }

  // MultiPolygon (testing QgsCollection, QgsCurvePolygon and QgsLineString)
  {
    /*
     * List of tested edge cases:
     *
     * - QgsLineString becoming a point
     * - QgsLineString losing enough points so it is no longer closed
     * - QgsCurvePolygon losing its external ring
     * - QgsCurvePolygon losing an internal ring
     * - QgsCurvePolygon losing all internal rings
     * - QgsCollection losing one of its members
     * - QgsCollection losing all its members
     */

    auto in = QString(
      "MultiPolygon (((-1.2 -0.87, -0.943 0.8, 0.82 1.4, 1.2 0.9, 0.9 -0.6, -1.2 -0.87),(0.4 0, -0.4 0, 0 0.2, 0.4 0)),((2 0, 2.2 0.2, 2.2 -0.2)),((3 0, 4 0.2, 4 -0.2, 3 0)),((4 8, 3.6 4.1, 0.3 4.9, "
      "-0.2 7.8, 4 8),(6.7 7.3, 7 6.4, 5.6 5.9, 6.2 6.8, 6.7 7.3),(6 5.2, 4.9 5.3, 4.8 6.2, 6 5.2)))"
    );
    auto out = QString( "MultiPolygon (((-1 -1, -1 1, 1 1, 1 -1, -1 -1)),((4 8, 4 4, 0 5, 0 8, 4 8),(7 7, 7 6, 6 6, 6 7, 7 7),(6 5, 5 5, 5 6, 6 5)))" );

    auto inGeom = QgsGeometryFactory::geomFromWkt( in );

    std::unique_ptr<QgsAbstractGeometry> snapped { inGeom->snappedToGrid( 1, 1 ) };
    QCOMPARE( snapped->asWkt( 5 ), out );
  }

  {
    // Curves
    QgsGeometry curve = QgsGeometry::fromWkt( "CircularString( 68.1 415.2, 27.1 505.2, 27.1 406.2 )" );
    std::unique_ptr<QgsAbstractGeometry> snapped { curve.constGet()->snappedToGrid( 1, 1 ) };
    QCOMPARE( snapped->asWkt( 5 ), u"CircularString (68 415, 27 505, 27 406)"_s );
    snapped.reset( curve.constGet()->snappedToGrid( 10, 1 ) );
    QCOMPARE( snapped->asWkt( 5 ), u"CircularString (70 415, 30 505, 30 406)"_s );
    snapped.reset( curve.constGet()->snappedToGrid( 1, 10 ) );
    QCOMPARE( snapped->asWkt( 5 ), u"CircularString (68 420, 27 510, 27 410)"_s );
    snapped.reset( curve.constGet()->snappedToGrid( 0, 0 ) );
    QCOMPARE( snapped->asWkt( 5 ), u"CircularString (68.1 415.2, 27.1 505.2, 27.1 406.2)"_s );

    curve = QgsGeometry::fromWkt( "CircularString (68.1 415.2, 27.1 505.2, 27.1 406.2, 35.1 410.1, 39.2 403.2)" );
    snapped.reset( curve.constGet()->snappedToGrid( 1, 1 ) );
    QCOMPARE( snapped->asWkt( 5 ), u"CircularString (68 415, 27 505, 27 406, 35 410, 39 403)"_s );
  }

  {
    // Lines
    QgsGeometry curve = QgsGeometry::fromWkt( "LineString( 68.1 415.2, 27.1 505.2, 27.1 406.2 )" );
    std::unique_ptr<QgsAbstractGeometry> snapped { curve.constGet()->snappedToGrid( 1, 1 ) };
    QCOMPARE( snapped->asWkt( 5 ), u"LineString (68 415, 27 505, 27 406)"_s );
    snapped.reset( curve.constGet()->snappedToGrid( 10, 1 ) );
    QCOMPARE( snapped->asWkt( 5 ), u"LineString (70 415, 30 505, 30 406)"_s );
    snapped.reset( curve.constGet()->snappedToGrid( 1, 10 ) );
    QCOMPARE( snapped->asWkt( 5 ), u"LineString (68 420, 27 510, 27 410)"_s );

    snapped.reset( curve.constGet()->snappedToGrid( 0, 1 ) );
    QCOMPARE( snapped->asWkt( 5 ), u"LineString (68.1 415, 27.1 505, 27.1 406)"_s );
    snapped.reset( curve.constGet()->snappedToGrid( 1, 0 ) );
    QCOMPARE( snapped->asWkt( 5 ), u"LineString (68 415.2, 27 505.2, 27 406.2)"_s );

    curve = QgsGeometry::fromWkt( "LineStringZ (68.1 415.2 11.2, 27.1 505.2 23.6, 27.1 406.2 39.9)" );
    snapped.reset( curve.constGet()->snappedToGrid( 1, 1 ) );
    QCOMPARE( snapped->asWkt( 5 ), u"LineString Z (68 415 11.2, 27 505 23.6, 27 406 39.9)"_s );
    snapped.reset( curve.constGet()->snappedToGrid( 1, 1, 1 ) );
    QCOMPARE( snapped->asWkt( 5 ), u"LineString Z (68 415 11, 27 505 24, 27 406 40)"_s );
    snapped.reset( curve.constGet()->snappedToGrid( 1, 1, 10 ) );
    QCOMPARE( snapped->asWkt( 5 ), u"LineString Z (68 415 10, 27 505 20, 27 406 40)"_s );

    curve = QgsGeometry::fromWkt( "LineString M (68.1 415.2 11.2, 27.1 505.2 23.6, 27.1 406.2 39.9)" );
    snapped.reset( curve.constGet()->snappedToGrid( 1, 1 ) );
    QCOMPARE( snapped->asWkt( 5 ), u"LineString M (68 415 11.2, 27 505 23.6, 27 406 39.9)"_s );
    snapped.reset( curve.constGet()->snappedToGrid( 1, 1, 0, 1 ) );
    QCOMPARE( snapped->asWkt( 5 ), u"LineString M (68 415 11, 27 505 24, 27 406 40)"_s );
    snapped.reset( curve.constGet()->snappedToGrid( 1, 1, 0, 10 ) );
    QCOMPARE( snapped->asWkt( 5 ), u"LineString M (68 415 10, 27 505 20, 27 406 40)"_s );

    curve = QgsGeometry::fromWkt( "LineString ZM (68.1 415.2 11.2 56.7, 27.1 505.2 23.6 49.1, 27.1 406.2 39.9 32.4)" );
    snapped.reset( curve.constGet()->snappedToGrid( 1, 1 ) );
    QCOMPARE( snapped->asWkt( 5 ), u"LineString ZM (68 415 11.2 56.7, 27 505 23.6 49.1, 27 406 39.9 32.4)"_s );
    snapped.reset( curve.constGet()->snappedToGrid( 1, 1, 1, 1 ) );
    QCOMPARE( snapped->asWkt( 5 ), u"LineString ZM (68 415 11 57, 27 505 24 49, 27 406 40 32)"_s );
    snapped.reset( curve.constGet()->snappedToGrid( 1, 1, 10, 10 ) );
    QCOMPARE( snapped->asWkt( 5 ), u"LineString ZM (68 415 10 60, 27 505 20 50, 27 406 40 30)"_s );

    // with removal of redundant vertices
    curve = QgsGeometry::fromWkt( "LineString( 68.1 415.2, 68.1 505.2, 27.1 505.2 )" );
    curve = curve.densifyByCount( 10 );
    // no removal of redundant vertices
    snapped.reset( curve.constGet()->snappedToGrid( 1, 1, 0, 0, false ) );
    QCOMPARE( snapped->nCoordinates(), 23 );
    // removal of redundant vertices
    snapped.reset( curve.constGet()->snappedToGrid( 1, 1, 0, 0, true ) );
    QCOMPARE( snapped->asWkt( 5 ), u"LineString (68 415, 68 505, 27 505)"_s );
    curve = curve.densifyByCount( 1000 );
    snapped.reset( curve.constGet()->snappedToGrid( 1, 1, 0, 0, true ) );
    QCOMPARE( snapped->asWkt( 5 ), u"LineString (68 415, 68 505, 27 505)"_s );

    // closed linestring, where the first vertex becomes redundant
    curve = QgsGeometry::fromWkt( "LineString( 68.1 415.2, 90.1 415.2, 90.1 505.2, 27.1 505.2, 27.3 414.9, 68.1 415.2 )" );
    snapped.reset( curve.constGet()->snappedToGrid( 1, 1, 0, 0, true ) );
    QCOMPARE( snapped->asWkt( 5 ), u"LineString (90 415, 90 505, 27 505, 27 415, 90 415)"_s );
    curve = curve.densifyByCount( 10 );
    snapped.reset( curve.constGet()->snappedToGrid( 1, 1, 0, 0, true ) );
    QCOMPARE( snapped->asWkt( 5 ), u"LineString (90 415, 90 505, 27 505, 27 415, 90 415)"_s );
  }

  //compound curve
  {
    // Curves
    QgsGeometry curve = QgsGeometry::fromWkt( "CompoundCurve(LineString(59.1 402.1, 68.1 415.2),CircularString( 68.1 415.2, 27.1 505.2, 27.1 406.2))" );
    std::unique_ptr<QgsAbstractGeometry> snapped { curve.constGet()->snappedToGrid( 1, 1 ) };
    QCOMPARE( snapped->asWkt(), u"CompoundCurve ((59 402, 68 415),CircularString (68 415, 27 505, 27 406))"_s );
  }

  {
    // PolyhedralSurface
    QgsGeometry polyhedralSurface = QgsGeometry::fromWkt( "PolyhedralSurface (((0.2 0.3, 0.2 1.4, 2.1 2.4, 1.3 0.2, 0.2 0.3)))" );
    std::unique_ptr<QgsAbstractGeometry> snapped { polyhedralSurface.constGet()->snappedToGrid( 1, 1 ) };
    QCOMPARE( snapped->asWkt( 5 ), u"PolyhedralSurface (((0 0, 0 1, 2 2, 1 0, 0 0)))"_s );

    QgsGeometry polyhedralSurfaceZ = QgsGeometry::fromWkt(
      "PolyhedralSurfaceZ (((0.1 0.1 10.2,1.13 0.2 10.3,0.4 2.3 10.4,0.1 0.1 10.2)),((0.3 0.2 10.4,1.2 0.2 10.2,1.4 0.10 20.2,0.3 0.2 20.1,0.3 0.2 10.4)),((1.13 0.2 10.3,0.4 2.3 10.4,0.1 2.3 "
      "20.2,1.2 0.1 20.1,1.13 0.2 10.3)),((0.4 2.3 10.4,0.1 0.1 10.2,0.2 0.1 20.3,0.1 2.3 20.2,0.4 2.3 10.4)),((0.2 0.1 20.3,1.2 0.1 20.1,0.1 2.3 20.2,0.2 0.1 20.3)))"
    );
    qDebug() << polyhedralSurfaceZ.isEmpty();
    std::unique_ptr<QgsAbstractGeometry> snappedZ { polyhedralSurfaceZ.constGet()->snappedToGrid( 1, 1, 10 ) };
    QCOMPARE( snappedZ->asWkt( 5 ), u"PolyhedralSurface Z (((0 0 10, 1 0 10, 0 2 10, 0 0 10)),((0 0 10, 1 0 10, 1 0 20, 0 0 20, 0 0 10)),((1 0 10, 0 2 10, 0 2 20, 1 0 20, 1 0 10)),((0 2 10, 0 0 10, 0 0 20, 0 2 20, 0 2 10)),((0 0 20, 1 0 20, 0 2 20, 0 0 20)))"_s );

    QgsGeometry polyhedralSurfaceM = QgsGeometry::fromWkt( "PolyhedralSurfaceM (((0.1 0.1 3.2, 0.3 1.2 3.2, 1.1 1.05 3.2, 0.1 0.1 3.2)))" );
    std::unique_ptr<QgsAbstractGeometry> snappedM { polyhedralSurfaceM.constGet()->snappedToGrid( 1, 1, 0, 1 ) };
    QCOMPARE( snappedM->asWkt( 5 ), u"PolyhedralSurface M (((0 0 3, 0 1 3, 1 1 3, 0 0 3)))"_s );

    QgsGeometry polyhedralSurfaceZM = QgsGeometry::fromWkt(
      "PolyhedralSurfaceZM (((0.2 0.1 1.1 2.2, 0.2 1.2 1.2 2.2, 1.3 1.2 1.4 2.1, 0.2 0.1 1.1 2.2)),((10.1 10.2 0.2 0.3, 10.1 11.1 0.1 0.1, 11.2 11.2 0.1 0.3, 10.1 10.2 0.2 0.3)))"
    );
    std::unique_ptr<QgsAbstractGeometry> snappedZM { polyhedralSurfaceZM.constGet()->snappedToGrid( 1, 1, 1, 1 ) };
    QCOMPARE( snappedZM->asWkt( 5 ), u"PolyhedralSurface ZM (((0 0 1 2, 0 1 1 2, 1 1 1 2, 0 0 1 2)),((10 10 0 0, 10 11 0 0, 11 11 0 0, 10 10 0 0)))"_s );
  }

  {
    // TIN
    QgsGeometry triangulatedSurface = QgsGeometry::fromWkt( "TIN (((0.2 0.3, 0.2 1.4, 2.1 2.4, 0.2 0.3)))" );
    std::unique_ptr<QgsAbstractGeometry> snapped { triangulatedSurface.constGet()->snappedToGrid( 1, 1 ) };
    QCOMPARE( snapped->asWkt( 5 ), u"TIN (((0 0, 0 1, 2 2, 0 0)))"_s );

    QgsGeometry triangulatedSurfaceZ = QgsGeometry::fromWkt(
      "TINZ (((0.1 0.1 10.2,1.13 0.2 10.3,0.4 2.3 10.4,0.1 0.1 10.2)),((0.3 0.2 10.4,1.2 0.2 10.2,1.4 0.10 20.2,0.3 0.2 10.4)),((1.13 0.2 10.3,0.4 2.3 10.4,0.1 2.3 20.2,1.13 0.2 10.3)),((0.4 2.3 "
      "10.4,0.1 0.1 10.2,0.2 0.1 20.3,0.4 2.3 10.4)),((0.2 0.1 20.3,1.2 0.1 20.1,0.1 2.3 20.2,0.2 0.1 20.3)))"
    );
    qDebug() << triangulatedSurfaceZ.isEmpty();
    std::unique_ptr<QgsAbstractGeometry> snappedZ { triangulatedSurfaceZ.constGet()->snappedToGrid( 1, 1, 10 ) };
    QCOMPARE( snappedZ->asWkt( 5 ), u"TIN Z (((0 0 10, 1 0 10, 0 2 10, 0 0 10)),((0 0 10, 1 0 10, 1 0 20, 0 0 10)),((1 0 10, 0 2 10, 0 2 20, 1 0 10)),((0 2 10, 0 0 10, 0 0 20, 0 2 10)),((0 0 20, 1 0 20, 0 2 20, 0 0 20)))"_s );

    QgsGeometry triangulatedSurfaceM = QgsGeometry::fromWkt( "TINM (((0.1 0.1 3.2, 0.3 1.2 3.2, 1.1 1.05 3.2, 0.1 0.1 3.2)))" );
    std::unique_ptr<QgsAbstractGeometry> snappedM { triangulatedSurfaceM.constGet()->snappedToGrid( 1, 1, 0, 1 ) };
    QCOMPARE( snappedM->asWkt( 5 ), u"TIN M (((0 0 3, 0 1 3, 1 1 3, 0 0 3)))"_s );

    QgsGeometry triangulatedSurfaceZM = QgsGeometry::fromWkt(
      "TINZM (((0.2 0.1 1.1 2.2, 0.2 1.2 1.2 2.2, 1.3 1.2 1.4 2.1, 0.2 0.1 1.1 2.2)),((10.1 10.2 0.2 0.3, 10.1 11.1 0.1 0.1, 11.2 11.2 0.1 0.3, 10.1 10.2 0.2 0.3)))"
    );
    std::unique_ptr<QgsAbstractGeometry> snappedZM { triangulatedSurfaceZM.constGet()->snappedToGrid( 1, 1, 1, 1 ) };
    QCOMPARE( snappedZM->asWkt( 5 ), u"TIN ZM (((0 0 1 2, 0 1 1 2, 1 1 1 2, 0 0 1 2)),((10 10 0 0, 10 11 0 0, 11 11 0 0, 10 10 0 0)))"_s );
  }
}

void TestQgsGeometry::convertGeometryCollectionToSubclass()
{
  QgsGeometry gc0 = QgsGeometry::fromWkt( u"GeometryCollection(Point(1 1), Polygon((2 2, 3 3, 2 3, 2 2)))"_s );

  QgsGeometry gc1 = gc0;
  QVERIFY( gc1.convertGeometryCollectionToSubclass( Qgis::GeometryType::Point ) );
  QCOMPARE( gc1.asWkt(), u"MultiPoint ((1 1))"_s );

  QgsGeometry gc2 = gc0;
  QVERIFY( gc2.convertGeometryCollectionToSubclass( Qgis::GeometryType::Polygon ) );
  QCOMPARE( gc2.asWkt(), u"MultiPolygon (((2 2, 3 3, 2 3, 2 2)))"_s );

  QgsGeometry gc3 = gc0;
  QVERIFY( gc3.convertGeometryCollectionToSubclass( Qgis::GeometryType::Line ) );
  QCOMPARE( gc3.asWkt(), u"MultiLineString EMPTY"_s );
  QVERIFY( gc3.isEmpty() );

  // trying to convert a geometry that is not a geometry collection
  QgsGeometry wrong = QgsGeometry::fromWkt( u"Point(1 2)"_s );
  QVERIFY( !wrong.convertGeometryCollectionToSubclass( Qgis::GeometryType::Polygon ) );
}

void TestQgsGeometry::emptyJson()
{
  QString expected;
  expected = u"{\"coordinates\":[],\"type\":\"LineString\"}"_s;
  QCOMPARE( QgsCircularString().asJson(), expected );
  QCOMPARE( QgsCompoundCurve().asJson(), expected );
  QCOMPARE( QgsLineString().asJson(), expected );

  expected = u"{\"geometries\":[],\"type\":\"GeometryCollection\"}"_s;
  QCOMPARE( QgsGeometryCollection().asJson(), expected );

  expected = u"{\"coordinates\":[],\"type\":\"MultiLineString\"}"_s;
  QCOMPARE( QgsMultiCurve().asJson(), expected );
  QCOMPARE( QgsMultiLineString().asJson(), expected );

  expected = u"{\"coordinates\":[],\"type\":\"MultiPoint\"}"_s;
  QCOMPARE( QgsMultiPoint().asJson(), expected );

  expected = u"{\"coordinates\":[],\"type\":\"MultiPolygon\"}"_s;
  QCOMPARE( QgsMultiSurface().asJson(), expected );

  expected = u"{\"coordinates\":[],\"type\":\"Point\"}"_s;
  QCOMPARE( QgsPoint().asJson(), expected );

  expected = u"{\"coordinates\":[],\"type\":\"Polygon\"}"_s;
  QCOMPARE( QgsCurvePolygon().asJson(), expected );
  QCOMPARE( QgsPolygon().asJson(), expected );
  QCOMPARE( QgsTriangle().asJson(), expected );
}

void TestQgsGeometry::testRandomPointsInPolygon()
{
  // null geometry
  QVector<QgsPointXY> points = QgsGeometry().randomPointsInPolygon( 100 );
  QVERIFY( points.empty() );

  // not polygon geometry
  points = QgsGeometry::fromWkt( u"Point( 4 5 )"_s ).randomPointsInPolygon( 100 );
  QVERIFY( points.empty() );
  points = QgsGeometry::fromWkt( u"LineString( 4 5, 6 7 )"_s ).randomPointsInPolygon( 100 );
  QVERIFY( points.empty() );

  // zero point count
  points = QgsGeometry::fromWkt( u"Polygon(( 5 15, 10 15, 10 20, 5 20, 5 15 ))"_s ).randomPointsInPolygon( 0 );
  QVERIFY( points.empty() );

  // valid polygon
  QgsGeometry g = QgsGeometry::fromWkt( u"Polygon(( 5 15, 10 15, 10 20, 5 20, 5 15 ), (6 16, 8 16, 8 18, 6 16 ))"_s );
  points = g.randomPointsInPolygon( 10000 );
  QCOMPARE( points.count(), 10000 );
  for ( const QgsPointXY &p : std::as_const( points ) )
    QVERIFY( g.intersects( QgsGeometry::fromPointXY( p ) ) );

  // valid multipolygon
  g = QgsGeometry::fromWkt( u"MultiPolygon((( 5 15, 10 15, 10 20, 5 20, 5 15 ), (6 16, 8 16, 8 18, 6 16 )), (( 105 115, 110 115, 110 120, 105 120, 105 115 ), (106 116, 108 116, 108 118, 106 116 )))"_s );
  points = g.randomPointsInPolygon( 10000 );
  QCOMPARE( points.count(), 10000 );
  bool foundp1Point = false;
  bool foundp2Point = false;
  for ( const QgsPointXY &p : std::as_const( points ) )
  {
    QVERIFY( g.intersects( QgsGeometry::fromPointXY( p ) ) );
    foundp1Point |= p.x() < 100;
    foundp2Point |= p.x() > 100;
  }
  QVERIFY( foundp1Point );
  QVERIFY( foundp2Point );

  // with seed
  g = QgsGeometry::fromWkt( u"MultiPolygon((( 5 15, 10 15, 10 20, 5 20, 5 15 ), (6 16, 8 16, 8 18, 6 16 )), (( 105 115, 110 115, 110 120, 105 120, 105 115 ), (106 116, 108 116, 108 118, 106 116 )))"_s );
  QVector<QgsPointXY> points1 = g.randomPointsInPolygon( 100, 200 );
  QCOMPARE( points1.count(), 100 );
  QVector<QgsPointXY> points2 = g.randomPointsInPolygon( 100, 200 );
  QCOMPARE( points2.count(), 100 );
  QCOMPARE( points1, points2 );

  // no seed
  points1 = g.randomPointsInPolygon( 100 );
  QCOMPARE( points1.count(), 100 );
  points2 = g.randomPointsInPolygon( 100 );
  QCOMPARE( points2.count(), 100 );
  QVERIFY( points1 != points2 );

  // with filter
  points = g.randomPointsInPolygon( 10000, []( const QgsPointXY &p ) -> bool { return p.x() > 100; } );
  QCOMPARE( points.count(), 10000 );
  foundp1Point = false;
  foundp2Point = false;
  for ( const QgsPointXY &p : std::as_const( points ) )
  {
    QVERIFY( g.intersects( QgsGeometry::fromPointXY( p ) ) );
    foundp1Point |= p.x() < 100;
    foundp2Point |= p.x() > 100;
  }
  QVERIFY( !foundp1Point );
  QVERIFY( foundp2Point );
}

void TestQgsGeometry::wktParser()
{
  // POINT
  // unbalanced parentheses
  QVERIFY( QgsPoint().fromWkt( "POINT((0 1)" ) );
  QVERIFY( QgsPoint().fromWkt( "POINT(0 1) )" ) );
  QVERIFY( QgsPoint().fromWkt( "POINT ((0 1)" ) );
  QVERIFY( QgsPoint().fromWkt( "POINT (0 1) )" ) );
  // extra parentheses
  QVERIFY( QgsPoint().fromWkt( "POINT ( (5 1) )" ) );
  // not a number
  QVERIFY( !QgsPoint().fromWkt( "POINT (a, b)" ) );
  QVERIFY( !QgsPoint().fromWkt( "POINT (a b)" ) );
  QVERIFY( !QgsPoint().fromWkt( "POINT((0, 1)" ) );
  QVERIFY( !QgsPoint().fromWkt( "POINT(0, 1) )" ) );
  QVERIFY( !QgsPoint().fromWkt( "POINT ((0, 1)" ) );
  QVERIFY( !QgsPoint().fromWkt( "POINT (0, 1) )" ) );
  QVERIFY( !QgsPoint().fromWkt( "POINT ( (5, 1) )" ) );

  // valid
  QgsPoint p;
  QVERIFY( p.fromWkt( "POINT (5 1)" ) );
  QCOMPARE( p.asWkt(), u"Point (5 1)"_s );
  // extra parentheses
  QVERIFY( p.fromWkt( "POINT ( (5 1) )" ) );
  // unbalanced parentheses
  QVERIFY( p.fromWkt( "POINT ( (5 1)" ) );
  QCOMPARE( p.asWkt(), u"Point (5 1)"_s );
  QVERIFY( p.fromWkt( "POINT (5 1) )" ) );
  QCOMPARE( p.asWkt(), u"Point (5 1)"_s );

  QVERIFY( p.fromWkt( "POINT (5.1234 1.4321)" ) );
  QCOMPARE( p.asWkt( 4 ), u"Point (5.1234 1.4321)"_s );
  QVERIFY( p.fromWkt( "POINT (-5.1234 -1.4321)" ) );
  QCOMPARE( p.asWkt( 4 ), u"Point (-5.1234 -1.4321)"_s );
  QVERIFY( p.fromWkt( "POINT (-12e4 -1.4e-1)" ) );
  QCOMPARE( p.asWkt( 2 ), u"Point (-120000 -0.14)"_s );

  QVERIFY( p.fromWkt( "POINT ( )" ) );
  QCOMPARE( p.asWkt(), u"Point EMPTY"_s );
  QVERIFY( !p.fromWkt( "POINT (a, b)" ) );
  QCOMPARE( p.asWkt(), u"Point EMPTY"_s );
  // LINESTRING
  QVERIFY( QgsLineString().fromWkt( "LineString(0 1, 1 2) )" ) );
  QVERIFY( QgsLineString().fromWkt( "LineString (0 1, 1 2) )" ) );
  QVERIFY( QgsLineString().fromWkt( "LineString ( (0 1) )" ) );
  QVERIFY( QgsLineString().fromWkt( "LineString ( ( 0 1, 2 3 ) )" ) );
  QVERIFY( QgsMultiLineString().fromWkt( "MULTILINESTRING ((((1 2, 2 4, 4 5))" ) );
  QVERIFY( QgsMultiLineString().fromWkt( "MULTILINESTRING((((1 2, 2 4, 4 5))" ) );
  // not a number
  QVERIFY( !QgsLineString().fromWkt( "LineString(0, 1) )" ) );
  QVERIFY( !QgsLineString().fromWkt( "LineString (0, 1) )" ) );
  QVERIFY( !QgsLineString().fromWkt( "LineString (a b, 3 4)" ) );
  QVERIFY( !QgsMultiLineString().fromWkt( "MULTILINESTRING ((1 2, 2 a, 4 b))" ) );
  // valid
  QgsLineString l;
  QVERIFY( l.fromWkt( "LINESTRING ( 1 2, 3 4 )" ) );
  QCOMPARE( l.asWkt(), u"LineString (1 2, 3 4)"_s );
  // unbalanced parentheses
  QVERIFY( l.fromWkt( "LINESTRING ( ( 1 2, 3 4 )" ) );
  QCOMPARE( l.asWkt(), u"LineString (1 2, 3 4)"_s );
  QVERIFY( l.fromWkt( "LINESTRING ( 1 2, 3 4 ) )" ) );
  QCOMPARE( l.asWkt(), u"LineString (1 2, 3 4)"_s );
  // extra parentheses
  QVERIFY( l.fromWkt( "LINESTRING( ( 1 2, 3 4 ) )" ) );
  QCOMPARE( l.asWkt(), u"LineString (1 2, 3 4)"_s );
  // empty
  QVERIFY( l.fromWkt( "LINESTRING (  )" ) );
  QCOMPARE( l.asWkt(), u"LineString EMPTY"_s );
  QVERIFY( !l.fromWkt( "LINESTRING ( a b, 2 3  )" ) );
  QCOMPARE( l.asWkt(), u"LineString EMPTY"_s );
  QVERIFY( l.fromWkt( "LINESTRING ( 1e4 -2, 3 +4.5 )" ) );
  QCOMPARE( l.asWkt( 1 ), u"LineString (10000 -2, 3 4.5)"_s );
  QgsMultiLineString m;
  m.fromWkt( "MULTILINESTRING ((1 2, 2 3, 4 5))" );
  QVERIFY( m.fromWkt( "MULTILINESTRING ((1 2, 2 3, 4 5))" ) );
  QCOMPARE( m.asWkt( 1 ), u"MultiLineString ((1 2, 2 3, 4 5))"_s );

  // TRIANGLE
  // unbalanced parenthesis
  QVERIFY( QgsTriangle().fromWkt( "Triangle( (0 1, 1 2, 3 3) )) " ) );
  QVERIFY( QgsTriangle().fromWkt( "Triangle ( (0 1, 1 2, 3 3) )) " ) );
  QVERIFY( !QgsTriangle().fromWkt( "Triangle(0 1, 1 2, 3 3) )" ) );
  QVERIFY( !QgsTriangle().fromWkt( "Triangle (0 1, 1 2, 3 3) )" ) );
  // not a number
  QVERIFY( !QgsTriangle().fromWkt( "Triangle ( (0 a, b 2, 3 3 )) " ) );
  QVERIFY( !QgsTriangle().fromWkt( "Triangle ( (0 a, b 2, 3 3, 0 a )) " ) );
  // incorrect number of points
  QVERIFY( !QgsTriangle().fromWkt( "Triangle (( 0 0, 1 1))" ) );
  QVERIFY( !QgsTriangle().fromWkt( "Triangle (( 0 0, 1 1, 1 0, 2 3, 4 5))" ) );
  QVERIFY( !QgsTriangle().fromWkt( "Triangle (( 0 1, 2 3, 3 4, 1 0))" ) ); // four points but start and last points are different
  // valid
  QgsTriangle t;
  QVERIFY( t.fromWkt( "TRIANGLE(( 0 1, 2 3, 3 4))" ) );
  QCOMPARE( t.asWkt(), u"Triangle ((0 1, 2 3, 3 4))"_s );
  QVERIFY( t.fromWkt( "TRIANGLE(( 0 1, 2 3, 3 4, 0 1))" ) );
  QCOMPARE( t.asWkt(), u"Triangle ((0 1, 2 3, 3 4, 0 1))"_s );
  QVERIFY( t.fromWkt( "TRIANGLE(( 0 1, 2 3, 3 4, 0 1))" ) );
  QCOMPARE( t.asWkt(), u"Triangle ((0 1, 2 3, 3 4, 0 1))"_s );
  QVERIFY( !t.fromWkt( "TRIANGLE(( 0 1, 2 3, 3 4, 0 3))" ) );
  QCOMPARE( t.asWkt(), u"Triangle EMPTY"_s );
  QVERIFY( !t.fromWkt( "TRIANGLE(( 0 1, 2 3, 3 4, 0 3, 4 5))" ) );
  QCOMPARE( t.asWkt(), u"Triangle EMPTY"_s );
  QVERIFY( !t.fromWkt( "TRIANGLE(( 0 1, 2 3 ))" ) );
  QCOMPARE( t.asWkt(), u"Triangle EMPTY"_s );
  QVERIFY( t.fromWkt( "TRIANGLE((0 1e3, -2 3, +3 4, 0 1e3))" ) );
  QCOMPARE( t.asWkt(), u"Triangle ((0 1000, -2 3, 3 4, 0 1000))"_s );

  // POLYGON
  // unbalanced parenthesis
  QVERIFY( QgsPolygon().fromWkt( "Polygon( (0 1, 1 2, 3 3) )) " ) );
  QVERIFY( QgsPolygon().fromWkt( "Polygon ( (0 1, 1 2, 3 3) )) " ) );
  QVERIFY( !QgsPolygon().fromWkt( "Polygon(0 1, 1 2, 3 3) )" ) );
  QVERIFY( !QgsPolygon().fromWkt( "Polygon (0 1, 1 2, 3 3) )" ) );
  // not a number
  QVERIFY( !QgsPolygon().fromWkt( "Polygon ( (0 a, b 2, 3 3 )) " ) );
  QVERIFY( !QgsPolygon().fromWkt( "Polygon ( (0 a, b 2, 3 3, 0 a )) " ) );
  // valid
  QgsPolygon poly;
  QVERIFY( poly.fromWkt( "Polygon(( 0 1, 2 3, 3 4))" ) );
  QCOMPARE( poly.asWkt(), u"Polygon ((0 1, 2 3, 3 4))"_s ); // TODO: A polygon must be closed
  QVERIFY( poly.fromWkt( "Polygon(( 0 1, 2 3, 3 4, 0 1))" ) );
  QCOMPARE( poly.asWkt(), u"Polygon ((0 1, 2 3, 3 4, 0 1))"_s );
  QVERIFY( poly.fromWkt( "Polygon((0 1e3, -2 3, +3 4, 0 1))" ) );
  QCOMPARE( poly.asWkt(), u"Polygon ((0 1000, -2 3, 3 4, 0 1))"_s );

  // Circular string
  // unbalanced parenthesis
  QVERIFY( QgsCircularString().fromWkt( "CircularString(0 1, 1 2, 3 3) )" ) );
  QVERIFY( QgsCircularString().fromWkt( "CircularString (0 1, 1 2, 3 3) )" ) );
  QVERIFY( QgsCircularString().fromWkt( "CircularString( (0 1, 1 2, 3 3) )) " ) );
  QVERIFY( QgsCircularString().fromWkt( "CircularString ( (0 1, 1 2, 3 3) )) " ) );
  // not a number
  QVERIFY( !QgsCircularString().fromWkt( "CircularString (0 a, b 2, 3 3) " ) );
  QVERIFY( !QgsCircularString().fromWkt( "CircularString (0 a, b 2, 3 3, 0 a) " ) );
  // valid
  QgsCircularString c;
  QVERIFY( c.fromWkt( "CircularString( 0 1, 2 3, 3 4)" ) );
  QCOMPARE( c.asWkt(), u"CircularString (0 1, 2 3, 3 4)"_s );
  QVERIFY( c.fromWkt( "CircularString(0 1e3, -2 3, +3 4)" ) );
  QCOMPARE( c.asWkt(), u"CircularString (0 1000, -2 3, 3 4)"_s );

  QVERIFY(
    c.fromWkt( "CircularString ((0 0,1 1,2 0))" )
  ); // Added from an old test with an invalid wkt, but allowed in QGIS https://github.com/qgis/QGIS/pull/38439/files/59aab9dc9cc58bdc98e6d8091840bc129564ed2f#diff-fe3aa1328ee04f0eb00a1b1d59c0ea71L4247
  QCOMPARE( c.asWkt(), u"CircularString (0 0, 1 1, 2 0)"_s );

  // multipoint
  QgsMultiPoint mp;
  QVERIFY( !mp.fromWkt( "MULTIPOINT (((10 40), (40 30), (20 20), (30 10))" ) );
  QVERIFY( !mp.fromWkt( "MULTIPOINT (((10 40), (40 30), (xx20 20), (30 10))" ) );
  QVERIFY( !mp.fromWkt( "MULTIPOINT ((10 40, 40 30, 20 20, 30 10)" ) );
  QVERIFY( mp.fromWkt( "MULTIPOINT ((10 40), (40 30), (20 20), (30 10))))" ) );
  QVERIFY( mp.fromWkt( "MULTIPOINT ( )" ) );
  QVERIFY( mp.fromWkt( "MULTIPOINT EMPTY" ) );
  QVERIFY( mp.fromWkt( "MULTIPOINT ((10 40), (40 30), (20 20), (30 10))" ) );
  QCOMPARE( mp.asWkt(), u"MultiPoint ((10 40),(40 30),(20 20),(30 10))"_s );
  QVERIFY( mp.fromWkt( "MULTIPOINT (10 40, 40 30, 20 20, 30 10)" ) );
  QCOMPARE( mp.asWkt(), u"MultiPoint ((10 40),(40 30),(20 20),(30 10))"_s );
  QVERIFY( mp.fromWkt( "MULTIPOINT ((10 40), (40 30), (20 20), (30 10))))" ) );
  QCOMPARE( mp.asWkt(), u"MultiPoint ((10 40),(40 30),(20 20),(30 10))"_s );
  QVERIFY( mp.fromWkt( "MULTIPOINT ( )" ) );
  QCOMPARE( mp.asWkt(), u"MultiPoint EMPTY"_s );
  QVERIFY( mp.fromWkt( "MULTIPOINT EMPTY" ) );
  QCOMPARE( mp.asWkt(), u"MultiPoint EMPTY"_s );
  // Added from an old test with an invalid wkt, but allowed in QGIS https://github.com/qgis/QGIS/pull/38439/files/59aab9dc9cc58bdc98e6d8091840bc129564ed2f#diff-4444b5a772b35be43721b71a4b95d785R50
  QVERIFY( mp.fromWkt( "MULTIPOINT(0 20,20 20))" ) );
  QCOMPARE( mp.asWkt(), u"MultiPoint ((0 20),(20 20))"_s );

  // compoundcurve
  QgsCompoundCurve cc;
  QVERIFY( !cc.fromWkt( "COMPOUNDCURVE((CIRCULARSTRING( 0 0, 1 1, 2 2))" ) );
  QVERIFY( cc.fromWkt( "COMPOUNDCURVE(CIRCULARSTRING( 0 0, 1 1, 2 2)))" ) );
  QCOMPARE( cc.asWkt(), u"CompoundCurve (CircularString (0 0, 1 1, 2 2))"_s );
  QVERIFY( cc.fromWkt( "COMPOUNDCURVE(CIRCULARSTRING( 0 0, 1 1, 2 2))" ) );
  QCOMPARE( cc.asWkt(), u"CompoundCurve (CircularString (0 0, 1 1, 2 2))"_s );
  QVERIFY( cc.fromWkt( "COMPOUNDCURVE(CIRCULARSTRING( 0 0, 1 1, 2 2), LINESTRING((2 2, 3 3)))" ) );
  QCOMPARE( cc.asWkt(), u"CompoundCurve (CircularString (0 0, 1 1, 2 2),(2 2, 3 3))"_s );
  QVERIFY( cc.fromWkt( "COMPOUNDCURVE ( )" ) );
  QCOMPARE( cc.asWkt(), u"CompoundCurve EMPTY"_s );
  QVERIFY( cc.fromWkt( "COMPOUNDCURVE EMPTY" ) );
  QCOMPARE( cc.asWkt(), u"CompoundCurve EMPTY"_s );
  // geometrycollection
  QgsGeometryCollection gc;
  QVERIFY( gc.fromWkt( "GeometryCollection((CIRCULARSTRING( 0 0, 1 1, 2 2))" ) );
  QCOMPARE( gc.asWkt(), u"GeometryCollection (GeometryCollection (CircularString (0 0, 1 1, 2 2)))"_s );
  QVERIFY( gc.fromWkt( "GeometryCollection(CIRCULARSTRING( 0 0, 1 1, 2 2)))" ) );
  QCOMPARE( gc.asWkt(), u"GeometryCollection (CircularString (0 0, 1 1, 2 2))"_s );
  QVERIFY( gc.fromWkt( "GeometryCollection(CIRCULARSTRING( 0 0, 1 1, 2 2))" ) );
  QCOMPARE( gc.asWkt(), u"GeometryCollection (CircularString (0 0, 1 1, 2 2))"_s );
  QVERIFY( gc.fromWkt( "GeometryCollection(CIRCULARSTRING( 0 0, 1 1, 2 2), LINESTRING((2 2, 3 3)))" ) );
  QCOMPARE( gc.asWkt(), u"GeometryCollection (CircularString (0 0, 1 1, 2 2),LineString (2 2, 3 3))"_s );
  QVERIFY( gc.fromWkt( "GeometryCollection ( )" ) );
  QCOMPARE( gc.asWkt(), u"GeometryCollection EMPTY"_s );
  QVERIFY( gc.fromWkt( "GeometryCollection EMPTY" ) );
  QCOMPARE( gc.asWkt(), u"GeometryCollection EMPTY"_s );
  // curvepolygon
  QgsCurvePolygon cp;
  QVERIFY( !cp.fromWkt( "CurvePolygon((CIRCULARSTRING( 0 0, 1 1, 2 2))" ) );
  QVERIFY( cp.fromWkt( "CurvePolygon(CIRCULARSTRING( 0 0, 1 1, 2 2)))" ) );
  QCOMPARE( cp.asWkt(), u"CurvePolygon (CircularString (0 0, 1 1, 2 2))"_s );
  QVERIFY( cp.fromWkt( "CurvePolygon(CIRCULARSTRING( 0 0, 1 1, 2 2))" ) );
  QCOMPARE( cp.asWkt(), u"CurvePolygon (CircularString (0 0, 1 1, 2 2))"_s );
  QVERIFY( cp.fromWkt( "CurvePolygon(CIRCULARSTRING( 0 0, 1 1, 2 2), LINESTRING((2 2, 3 3)))" ) );
  QCOMPARE( cp.asWkt(), u"CurvePolygon (CircularString (0 0, 1 1, 2 2),(2 2, 3 3))"_s );
  QVERIFY( cp.fromWkt( "CurvePolygon ( )" ) );
  QCOMPARE( cp.asWkt(), u"CurvePolygon EMPTY"_s );
  QVERIFY( cp.fromWkt( "CurvePolygon EMPTY" ) );
  QCOMPARE( cp.asWkt(), u"CurvePolygon EMPTY"_s );
  // multicurve
  QgsMultiCurve mc;
  QVERIFY( !mc.fromWkt( "MultiCurve((CIRCULARSTRING( 0 0, 1 1, 2 2))" ) );
  QVERIFY( mc.fromWkt( "MultiCurve(CIRCULARSTRING( 0 0, 1 1, 2 2)))" ) );
  QCOMPARE( mc.asWkt(), u"MultiCurve (CircularString (0 0, 1 1, 2 2))"_s );
  QVERIFY( mc.fromWkt( "MultiCurve(CIRCULARSTRING( 0 0, 1 1, 2 2))" ) );
  QCOMPARE( mc.asWkt(), u"MultiCurve (CircularString (0 0, 1 1, 2 2))"_s );
  QVERIFY( mc.fromWkt( "MultiCurve(CIRCULARSTRING( 0 0, 1 1, 2 2), LINESTRING((2 2, 3 3)))" ) );
  QCOMPARE( mc.asWkt(), u"MultiCurve (CircularString (0 0, 1 1, 2 2),LineString (2 2, 3 3))"_s );
  QVERIFY( mc.fromWkt( "MultiCurve(CIRCULARSTRING( 0 0, 1 1, 2 2), LINESTRING((2 2, 3 3)), COMPOUNDCURVE(CIRCULARSTRING(0 0, 1 1, 2 0)))" ) );
  QCOMPARE( mc.asWkt(), u"MultiCurve (CircularString (0 0, 1 1, 2 2),LineString (2 2, 3 3),CompoundCurve (CircularString (0 0, 1 1, 2 0)))"_s );
  QVERIFY( mc.fromWkt( "MultiCurve ( )" ) );
  QCOMPARE( mc.asWkt(), u"MultiCurve EMPTY"_s );
  QVERIFY( mc.fromWkt( "MultiCurve EMPTY" ) );
  QCOMPARE( mc.asWkt(), u"MultiCurve EMPTY"_s );
  // multisurface
  QgsMultiSurface ms;
  QVERIFY( !ms.fromWkt( "MultiSurface((Polygon( 0 0, 1 1, 2 2))" ) );
  QVERIFY( ms.fromWkt( "MultiSurface(Polygon(( 0 0, 1 1, 2 2)))" ) );
  QCOMPARE( ms.asWkt(), u"MultiSurface (Polygon ((0 0, 1 1, 2 2)))"_s );
  QVERIFY( ms.fromWkt( "MultiSurface(Polygon(( 0 0, 1 1, 2 2)))" ) );
  QCOMPARE( ms.asWkt(), u"MultiSurface (Polygon ((0 0, 1 1, 2 2)))"_s );
  QVERIFY( ms.fromWkt( "MultiSurface(Polygon(( 0 0, 1 1, 2 2)), Polygon((2 2, 3 3, 3 2)))" ) );
  QCOMPARE( ms.asWkt(), u"MultiSurface (Polygon ((0 0, 1 1, 2 2)),Polygon ((2 2, 3 3, 3 2)))"_s );
  QVERIFY( ms.fromWkt( "MultiSurface ( )" ) );
  QCOMPARE( ms.asWkt(), u"MultiSurface EMPTY"_s );
  QVERIFY( ms.fromWkt( "MultiSurface EMPTY" ) );
  QCOMPARE( ms.asWkt(), u"MultiSurface EMPTY"_s );
  // multipolygon
  QgsMultiPolygon mpoly;
  QVERIFY( !mpoly.fromWkt( "MultiPolygon((Polygon( 0 0, 1 1, 2 2))" ) );
  QVERIFY( mpoly.fromWkt( "MultiPolygon(Polygon(( 0 0, 1 1, 2 2)))" ) );
  QCOMPARE( mpoly.asWkt(), u"MultiPolygon (((0 0, 1 1, 2 2)))"_s );
  QVERIFY( mpoly.fromWkt( "MultiPolygon(Polygon(( 0 0, 1 1, 2 2)))" ) );
  QCOMPARE( mpoly.asWkt(), u"MultiPolygon (((0 0, 1 1, 2 2)))"_s );
  QVERIFY( mpoly.fromWkt( "MultiPolygon(Polygon(( 0 0, 1 1, 2 2)), Polygon((2 2, 3 3, 3 2)))" ) );
  QCOMPARE( mpoly.asWkt(), u"MultiPolygon (((0 0, 1 1, 2 2)),((2 2, 3 3, 3 2)))"_s );
  QVERIFY( mpoly.fromWkt( "MultiPolygon ( )" ) );
  QCOMPARE( mpoly.asWkt(), u"MultiPolygon EMPTY"_s );
  QVERIFY( mpoly.fromWkt( "MultiPolygon EMPTY" ) );
  QCOMPARE( mpoly.asWkt(), u"MultiPolygon EMPTY"_s );

  // multilinestring
  QgsMultiLineString mline;
  QVERIFY( !mline.fromWkt( "MultiLineString((LineString( 0 0, 1 1, 2 2))" ) );
  QVERIFY( mline.fromWkt( "MultiLineString(LineString(( 0 0, 1 1, 2 2)))" ) );
  QCOMPARE( mline.asWkt(), u"MultiLineString ((0 0, 1 1, 2 2))"_s );
  QVERIFY( mline.fromWkt( "MultiLineString(LineString(( 0 0, 1 1, 2 2)))" ) );
  QCOMPARE( mline.asWkt(), u"MultiLineString ((0 0, 1 1, 2 2))"_s );
  QVERIFY( mline.fromWkt( "MultiLineString(LineString(( 0 0, 1 1, 2 2)), LineString((2 2, 3 3, 3 2)))" ) );
  QCOMPARE( mline.asWkt(), u"MultiLineString ((0 0, 1 1, 2 2),(2 2, 3 3, 3 2))"_s );
  QVERIFY( mline.fromWkt( "MultiLineString ( )" ) );
  QCOMPARE( mline.asWkt(), u"MultiLineString EMPTY"_s );
  QVERIFY( mline.fromWkt( "MultiLineString EMPTY" ) );
  QCOMPARE( mline.asWkt(), u"MultiLineString EMPTY"_s );
}

void TestQgsGeometry::chamferFillet()
{
  QgsGeometry g, g2;

  g = QgsGeometry::fromWkt( u"Point( 4 5 )"_s );
  QCOMPARE( g.lastError(), "" );
  g.chamfer( 0, 0.5, 0.5 );
  QCOMPARE( g.lastError(), "Operation 'Chamfer' needs curve geometry." );

  g = QgsGeometry::fromWkt( u"LineString(0 1, 1 2))"_s );
  QCOMPARE( g.lastError(), "" );
  g2 = g.chamfer( 1, 0.5, 0.5 );
  QCOMPARE( g.lastError(), "Opened curve must have at least 3 points. Requested vertex: 1 was resolved as: [part: -1, ring: -1, vertex: 1]" );

  g = QgsGeometry::fromWkt( u"LineString(0 1, 1 2, 3 1))"_s );
  QCOMPARE( g.lastError(), "" );
  g2 = g.chamfer( 5, 0.5, 0.5 );
  QCOMPARE( g.lastError(), "Invalid vertex index" );

  g = QgsGeometry::fromWkt( u"LineString(0 1, 1 2, 3 1))"_s );
  QCOMPARE( g.lastError(), "" );
  g2 = g.chamfer( 1, 0.5, 0.5 );
  QCOMPARE( g.lastError(), "" );
  QCOMPARE( g2.asWkt( 2 ), "LineString (0 1, 0.65 1.65, 1.45 1.78, 3 1)" );

  // chamfer square
  g = QgsGeometry::fromWkt( u"Polygon(( 5 15, 10 15, 10 20, 5 20, 5 15 ))"_s );
  QCOMPARE( g.lastError(), "" );
  g2 = g.chamfer( 1, 3.0, 2.5 );
  QCOMPARE( g.lastError(), "" );
  QCOMPARE( g2.asWkt( 2 ), "Polygon ((5 15, 7 15, 10 17.5, 10 20, 5 20, 5 15))" );

  // chamfer square with big values will lost a point and become a triangle
  g = QgsGeometry::fromWkt( u"Polygon(( 5 15, 10 15, 10 20, 5 20, 5 15 ))"_s );
  QCOMPARE( g.lastError(), "" );
  g2 = g.chamfer( 1, 30.0, 25.0 );
  QCOMPARE( g.lastError(), "" );
  QCOMPARE( g2.asWkt( 2 ), "Polygon ((5 15, 10 20, 5 20, 5 15))" );

  // chamfer first vertex
  g = QgsGeometry::fromWkt( u"Polygon(( 5 15, 10 15, 10 20, 5 20, 5 15 ))"_s );
  QCOMPARE( g.lastError(), "" );
  g2 = g.chamfer( 0, 3.0, 2.5 );
  QCOMPARE( g.lastError(), "" );
  QCOMPARE( g2.asWkt( 2 ), "Polygon ((5 18, 7.5 15, 10 15, 10 20, 5 20, 5 18))" );

  // chamfer last vertex
  g = QgsGeometry::fromWkt( u"Polygon(( 5 15, 10 15, 10 20, 5 20, 5 15 ))"_s );
  QCOMPARE( g.lastError(), "" );
  g2 = g.chamfer( 4, 3.0, 2.5 );
  QCOMPARE( g.lastError(), "" );
  QCOMPARE( g2.asWkt( 2 ), "Polygon ((10 15, 10 20, 5 20, 5 18, 7.5 15, 10 15))" );

  // chamfer outer ring preserve hole
  g = QgsGeometry::fromWkt( u"Polygon(( 5 15, 10 15, 10 20, 5 20, 5 15),(6 16, 8 16, 8 18, 6 16))"_s );
  QCOMPARE( g.lastError(), "" );
  g2 = g.chamfer( 1, 3.0, 2.5 );
  QCOMPARE( g.lastError(), "" );
  QCOMPARE( g2.asWkt( 2 ), "Polygon ((5 15, 7 15, 10 17.5, 10 20, 5 20, 5 15),(6 16, 8 16, 8 18, 6 16))" );

  // chamfer hole, preserve outer ring
  g = QgsGeometry::fromWkt( u"Polygon(( 5 15, 10 15, 10 20, 5 20, 5 15),(6 16, 8 16, 8 18, 6 16))"_s );
  QCOMPARE( g.lastError(), "" );
  g2 = g.chamfer( 6, 1.0, 1.5 );
  QCOMPARE( g.lastError(), "" );
  QCOMPARE( g2.asWkt( 2 ), "Polygon ((5 15, 10 15, 10 20, 5 20, 5 15),(6 16, 7 16, 8 17.5, 8 18, 6 16))" );

  g = QgsGeometry::fromWkt( u"Polygon(( 5 15, 10 15, 10 20, 5 20, 5 15 ))"_s );
  QCOMPARE( g.lastError(), "" );
  g2 = g.fillet( 1, 2.0, 4 );
  QCOMPARE( g.lastError(), "" );
  QCOMPARE( g2.asWkt( 2 ), "Polygon ((5 15, 8 15, 8.77 15.15, 9.41 15.59, 9.85 16.23, 10 17, 10 20, 5 20, 5 15))" );

  // check fillet discretisation respect segment number
  g = QgsGeometry::fromWkt( u"Polygon(( 5 15, 10 15, 12 20, 7 20, 5 15 ))"_s );
  QCOMPARE( g.lastError(), "" );
  for ( int nbSegment = 1; nbSegment < 5; ++nbSegment )
  {
    for ( int vertIdx = 0; vertIdx < 5; ++vertIdx )
    {
      g2 = g.fillet( vertIdx, 3.0, nbSegment );
      QCOMPARE( g.lastError(), "" );
      QCOMPARE( qgsgeometry_cast<const QgsPolygon *>( g2.get() )->exteriorRing()->childCount(), 5 + nbSegment );
    }
  }

  // with Z coordinates
  g = QgsGeometry::fromWkt( u"PolygonZ(( 5 15 0, 10 15 10, 10 20 -5, 5 20 -1 , 5 15 0))"_s );
  QCOMPARE( g.lastError(), "" );
  g2 = g.fillet( 1, 2.0, 4 );
  QCOMPARE( g.lastError(), "" );
  QCOMPARE( g2.asWkt( 2 ), "Polygon Z ((5 15 0, 8 15 6, 8.77 15.15 5.5, 9.41 15.59 5, 9.85 16.23 4.5, 10 17 4, 10 20 -5, 5 20 -1, 5 15 0))" );

  // Compound curve
  g = QgsGeometry::fromWkt( u"CompoundCurve((0 0, 10 0), CircularString(10 0, 11.414213562373096 0.5857864376269049, 12 2), (12 2, 12 4, 10 4))"_s );
  QCOMPARE( g.lastError(), "" );
  g2 = g.chamfer( 0, 1.0 );
  QCOMPARE( g.lastError(), "Vertex index out of range. 0 must be in (0, 5). Requested vertex: 0 was resolved as: [part: -1, ring: -1, vertex: 0]" );

  // Compound curve chamfer CircurlarString
  g = QgsGeometry::fromWkt( u"CompoundCurve((0 0, 10 0), CircularString(10 0, 11.414213562373096 0.5857864376269049, 12 2), (12 2, 12 4, 10 4))"_s );
  QCOMPARE( g.lastError(), "" );
  g2 = g.chamfer( 3, 1.0 );
  QCOMPARE( g.lastError(), "" );
  QCOMPARE( g2.asWkt( 2 ), "CompoundCurve ((0 0, 10 0),(10 0, 11.41 0.59, 11.62 1.08),(11.62 1.08, 12 3),(12 2, 12 4, 10 4))" );

  // Compound curve chamfer last vertex
  g = QgsGeometry::fromWkt( u"CompoundCurve((0 0, 10 0), CircularString(10 0, 11.414213562373096 0.5857864376269049, 12 2), (12 2, 12 4, 0 0))"_s );
  QCOMPARE( g.lastError(), "" );
  g2 = g.chamfer( 5, 1.0 );
  QCOMPARE( g.lastError(), "" );
  QCOMPARE( g2.asWkt( 2 ), "CompoundCurve ((1 0, 10 0),CircularString (6.27 -0.74, 11.41 0.59, 12 2),(12 2, 12 4, 0.95 0.32),(0.95 0.32, 1 0))" );

  // check for multistring
  g = QgsGeometry::fromWkt( u"MultiLineString((0 0, 10 0), (10 0.5, 11.41 0.59, 12 2), (12 2.5, 12 4, 0 0))"_s );
  QCOMPARE( g.lastError(), "" );
  g2 = g.chamfer( 5, 1.0 );
  QCOMPARE( g.lastError(), "Vertex index out of range. 0 must be in (0, 2). Requested vertex: 5 was resolved as: [part: 2, ring: -1, vertex: 0]" );

  g = QgsGeometry::fromWkt( u"MultiLineString((0 0, 10 0), (10 0.5, 11.41 0.59, 12 2), (12 2.5, 12 4, 0 0))"_s );
  QCOMPARE( g.lastError(), "" );
  g2 = g.chamfer( 6, 1.0 );
  QCOMPARE( g.lastError(), "" );
  QCOMPARE( g2.asWkt( 2 ), "MultiLineString ((0 0, 10 0),(10 0.5, 11.41 0.59, 12 2),(12 2.5, 12 3, 11.05 3.68, 0 0))" );

  // check for multipolygon
  g = QgsGeometry::fromWkt( u"MultiPolygon((( 5 15, 10 15, 10 20, 5 20, 5 15 )),(( 105 15, 110 15, 110 20, 105 20, 105 15 )))"_s );
  QCOMPARE( g.lastError(), "" );
  g2 = g.fillet( 6, 2.0, 4 );
  QCOMPARE( g.lastError(), "" );
  QCOMPARE( g2.asWkt( 2 ), "MultiPolygon (((5 15, 10 15, 10 20, 5 20, 5 15)),((105 15, 108 15, 108.77 15.15, 109.41 15.59, 109.85 16.23, 110 17, 110 20, 105 20, 105 15)))" );
}

void TestQgsGeometry::collectTinPatches()
{
  QgsTriangle triangle1( QgsPoint( 0, 0, 0 ), QgsPoint( 1, 0, 0 ), QgsPoint( 0.5, 1, 0 ) );
  QgsTriangle triangle2( QgsPoint( 1, 0, 0 ), QgsPoint( 2, 0, 0 ), QgsPoint( 1.5, 1, 0 ) );

  QgsGeometry geom1( triangle1.clone() );
  QgsGeometry geom2( triangle2.clone() );

  QVector<QgsGeometry> geometries;
  geometries << geom1 << geom2;

  QgsGeometry result = QgsGeometry::collectTinPatches( geometries );

  QVERIFY( !result.isNull() );

  QVERIFY( result.wkbType() == Qgis::WkbType::TINZ );

  const QgsTriangulatedSurface *tin = qgsgeometry_cast<const QgsTriangulatedSurface *>( result.constGet() );
  QVERIFY( tin != nullptr );
  QCOMPARE( tin->numPatches(), 2 );

  // Test with mixed TIN and Triangle inputs
  QgsTriangulatedSurface tinSurface;
  QgsTriangle triangle3( QgsPoint( 2, 0, 0 ), QgsPoint( 3, 0, 0 ), QgsPoint( 2.5, 1, 0 ) );
  tinSurface.addPatch( triangle3.clone() );

  QgsGeometry geom3( tinSurface.clone() );
  QgsGeometry geom4( triangle1.clone() );

  QVector<QgsGeometry> mixedGeometries;
  mixedGeometries << geom3 << geom4;

  QgsGeometry mixedResult = QgsGeometry::collectTinPatches( mixedGeometries );
  QVERIFY( !mixedResult.isNull() );
  QVERIFY( mixedResult.wkbType() == Qgis::WkbType::TINZ );

  const QgsTriangulatedSurface *mixedTin = qgsgeometry_cast<const QgsTriangulatedSurface *>( mixedResult.constGet() );
  QVERIFY( mixedTin != nullptr );
  QCOMPARE( mixedTin->numPatches(), 2 ); // 1 from the TIN + 1 from the triangle

  // Test with null geometries
  QgsGeometry nullGeom;
  QVector<QgsGeometry> geometriesWithNull;
  geometriesWithNull << geom1 << nullGeom << geom2;

  QgsGeometry resultWithNull = QgsGeometry::collectTinPatches( geometriesWithNull );
  QVERIFY( !resultWithNull.isNull() );
  QVERIFY( resultWithNull.wkbType() == Qgis::WkbType::TINZ );

  const QgsTriangulatedSurface *tinWithNull = qgsgeometry_cast<const QgsTriangulatedSurface *>( resultWithNull.constGet() );
  QVERIFY( tinWithNull != nullptr );
  QCOMPARE( tinWithNull->numPatches(), 2 ); // Should still have 2 patches

  // Test with empty input
  QVector<QgsGeometry> emptyGeometries;
  QgsGeometry emptyResult = QgsGeometry::collectTinPatches( emptyGeometries );
  QVERIFY( emptyResult.isNull() );

  // Test with only null geometries
  QVector<QgsGeometry> onlyNulls;
  onlyNulls << nullGeom << nullGeom;
  QgsGeometry onlyNullResult = QgsGeometry::collectTinPatches( onlyNulls );
  QVERIFY( onlyNullResult.isNull() );

  // Test with non-TIN/non-triangle geometries
  QgsGeometry pointGeom = QgsGeometry::fromPointXY( QgsPointXY( 0, 0 ) );
  QgsGeometry lineGeom = QgsGeometry::fromPolylineXY( QgsPolylineXY() << QgsPointXY( 0, 0 ) << QgsPointXY( 1, 1 ) );

  QVector<QgsGeometry> nonTinGeometries;
  nonTinGeometries << pointGeom << lineGeom;

  QgsGeometry nonTinResult = QgsGeometry::collectTinPatches( nonTinGeometries );
  QVERIFY( nonTinResult.isNull() );

  // Test preserving Z and M values from first valid geometry
  QgsTriangle triangleZM( QgsPoint( 0, 0, 10, 20 ), QgsPoint( 1, 0, 11, 21 ), QgsPoint( 0.5, 1, 12, 22 ) );
  QgsGeometry geomZM( triangleZM.clone() );

  QVector<QgsGeometry> zmGeometries;
  zmGeometries << geomZM << geom1; // geom1 has no Z/M

  QgsGeometry zmResult = QgsGeometry::collectTinPatches( zmGeometries );
  QVERIFY( !zmResult.isNull() );
  QCOMPARE( zmResult.wkbType(), Qgis::WkbType::TINZM );

  const QgsTriangulatedSurface *zmTin = qgsgeometry_cast<const QgsTriangulatedSurface *>( zmResult.constGet() );
  QVERIFY( zmTin != nullptr );
  QCOMPARE( zmTin->numPatches(), 2 );
  QVERIFY( zmTin->is3D() );
  QVERIFY( zmTin->isMeasure() );
}

void TestQgsGeometry::prepareCurve()
{
  // compound curve with only straight segments
  QgsGeometry geom = QgsGeometry::fromWkt( u"COMPOUNDCURVE((1 1, 2 3, 3 4),(3 4, 5 6, 7 8))"_s );
  QgsGeos geos( geom.constGet() );
  geos.prepareGeometry();

  std::unique_ptr< QgsAbstractGeometry > point = geos.closestPoint( QgsGeometry::fromPointXY( QgsPointXY( 5, 10 ) ) );
  QCOMPARE( point->asWkt(), u"Point (7 8)"_s );

  // actual curved geometry
  geom = QgsGeometry::fromWkt( u"CIRCULARSTRING( 1 2, 2 3, 3 2)"_s );
  QgsGeos geosCircularString( geom.constGet() );
  geos.prepareGeometry();
  point = geos.closestPoint( QgsGeometry::fromPointXY( QgsPointXY( 1.5, 2.5 ) ) );
  QCOMPARE( point->asWkt( 3 ), u"Point (1.7 2.4)"_s );
}

QGSTEST_MAIN( TestQgsGeometry )
#include "testqgsgeometry.moc"
