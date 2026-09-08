/***************************************************************************
    testqgssnapindicator.cpp
     --------------------------------------
    Date                 : October 2026
    Copyright            : (C) 2026 by Aloha Churchill
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qgsannotationlayer.h"
#include "qgsannotationmarkeritem.h"
#include "qgsapplication.h"
#include "qgsmapcanvas.h"
#include "qgspointlocator.h"
#include "qgssnapindicator.h"
#include "qgstest.h"
#include "qgsvectorlayer.h"
#include "qgsvertexmarker.h"

#include <QGraphicsScene>
#include <QObject>
#include <QString>

using namespace Qt::StringLiterals;

class TestQgsSnapIndicator : public QObject
{
    Q_OBJECT

  private slots:
    void initTestCase();
    void cleanupTestCase();
    void testVertexIcon();

  private:
    // returns the vertex marker the indicator placed in the canvas scene, or nullptr
    QgsVertexMarker *marker( QgsMapCanvas &canvas ) const;
};

void TestQgsSnapIndicator::initTestCase()
{
  QgsApplication::init();
  QgsApplication::initQgis();
}

void TestQgsSnapIndicator::cleanupTestCase()
{
  QgsApplication::exitQgis();
}

QgsVertexMarker *TestQgsSnapIndicator::marker( QgsMapCanvas &canvas ) const
{
  const QList<QGraphicsItem *> items = canvas.scene()->items();
  for ( QGraphicsItem *item : items )
  {
    if ( QgsVertexMarker *m = dynamic_cast<QgsVertexMarker *>( item ) )
      return m;
  }
  return nullptr;
}

void TestQgsSnapIndicator::testVertexIcon()
{
  QgsMapCanvas canvas;
  QgsSnapIndicator indicator( &canvas );

  // vertex match on a vector layer: box
  QgsVectorLayer vl( u"Point"_s, u"points"_s, u"memory"_s );
  indicator.setMatch( QgsPointLocator::Match( QgsPointLocator::Vertex, &vl, 1, 0, QgsPointXY( 1, 1 ) ) );
  QVERIFY( marker( canvas ) );
  QCOMPARE( marker( canvas )->iconType(), static_cast<int>( QgsVertexMarker::ICON_BOX ) );

  // vertex match without a layer is an intersection: cross
  indicator.setMatch( QgsPointLocator::Match( QgsPointLocator::Vertex, nullptr, 0, 0, QgsPointXY( 1, 1 ) ) );
  QCOMPARE( marker( canvas )->iconType(), static_cast<int>( QgsVertexMarker::ICON_X ) );

  // vertex match on an annotation layer is a vertex snap, not an intersection: box
  QgsAnnotationLayer al( u"annotations"_s, QgsAnnotationLayer::LayerOptions( QgsCoordinateTransformContext() ) );
  al.addItem( new QgsAnnotationMarkerItem( QgsPoint( 5, 5 ) ) );
  QgsPointLocator loc( &al );
  const QgsPointLocator::Match annotationMatch = loc.nearestVertex( QgsPointXY( 5.1, 5 ), 1 );
  QVERIFY( annotationMatch.isValid() );
  QCOMPARE( annotationMatch.layer(), &al );

  indicator.setMatch( annotationMatch );
  QCOMPARE( marker( canvas )->iconType(), static_cast<int>( QgsVertexMarker::ICON_BOX ) );

  // invalid match removes the marker
  indicator.setMatch( QgsPointLocator::Match() );
  QVERIFY( !marker( canvas ) );
}

QGSTEST_MAIN( TestQgsSnapIndicator )
#include "testqgssnapindicator.moc"
