/***************************************************************************
  testqgs3dcameracontroller.cpp
  --------------------------------------
  Date                 : November 2023
  Copyright            : (C) 2023 by Jean Felder
  Email                : jean dot felder at oslandia dot com
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include <memory>

#include "qgs3d.h"
#include "qgs3dmapcanvas.h"
#include "qgs3dmapscene.h"
#include "qgs3dmapsettings.h"
#include "qgs3dutils.h"
#include "qgscameracontroller.h"
#include "qgsflatterraingenerator.h"
#include "qgsoffscreen3dengine.h"
#include "qgsphongmaterialsettings.h"
#include "qgspointcloudlayer.h"
#include "qgspointcloudlayer3drenderer.h"
#include "qgspolygon3dsymbol.h"
#include "qgsrasterlayer.h"
#include "qgstest.h"
#include "qgsvectorlayer.h"
#include "qgsvectorlayer3drenderer.h"

#include <QString>

using namespace Qt::StringLiterals;

class TestQgs3DCameraController : public QgsTest
{
    Q_OBJECT

  public:
    TestQgs3DCameraController()
      : QgsTest( u"3D Camera Controller Tests"_s, u"3d"_s )
    {}

  private slots:
    void initTestCase();    // will be called before the first testfunction is executed.
    void cleanupTestCase(); // will be called after the last testfunction was executed.
    void testTranslate();
    void testZoom();
    void testZoomWheel();
    void testRotationCenter();
    void testRotationCamera();
    void testRotationCenterZoomWheelRotationCenter();
    void testTranslateRotationCenterTranslate();
    void testTranslateZoomWheelTranslate();
    void testTranslateRotationCameraTranslate();
    void testRotationCenterRotationCameraRotationCenter();
    void testResetViewRaster();
    void testResetViewPointCloud();
    void testChangeNavigationMode();
    void testOrthographic();

  private:
    void waitForNearPlane( QgsOffscreen3DEngine &engine, Qgs3DMapScene *scene, float atLeast ); //#spellok

    std::unique_ptr<QgsRasterLayer> mLayerRgb;
    std::unique_ptr<QgsVectorLayer> mLayerBuildings;
};

// runs before all tests
void TestQgs3DCameraController::initTestCase()
{
  // init QGIS's paths - true means that all path will be inited from prefix
  QgsApplication::init();
  QgsApplication::initQgis();
  Qgs3D::initialize();

  mLayerRgb = std::make_unique<QgsRasterLayer>( testDataPath( "/3d/rgb.tif" ), "rgb", "gdal" );
  QVERIFY( mLayerRgb->isValid() );

  mLayerBuildings = std::make_unique<QgsVectorLayer>( testDataPath( "/3d/buildings.shp" ), "buildings", "ogr" );
  QVERIFY( mLayerBuildings->isValid() );

  // best to keep buildings without 2D renderer so it is not painted on the terrain
  // so we do not get some possible artifacts
  mLayerBuildings->setRenderer( nullptr );

  QgsPhongMaterialSettings materialSettings;
  materialSettings.setAmbient( Qt::lightGray );
  QgsPolygon3DSymbol *symbol3d = new QgsPolygon3DSymbol;
  symbol3d->setMaterialSettings( materialSettings.clone() );
  symbol3d->setExtrusionHeight( 10.f );
  QgsVectorLayer3DRenderer *renderer3d = new QgsVectorLayer3DRenderer( symbol3d );
  mLayerBuildings->setRenderer3D( renderer3d );
}

//runs after all tests
void TestQgs3DCameraController::cleanupTestCase()
{
  mLayerRgb.reset();
  mLayerBuildings.reset();
  QgsApplication::exitQgis();
}

void TestQgs3DCameraController::testTranslate()
{
  const QgsRectangle fullExtent = mLayerRgb->extent();

  Qgs3DMapSettings *mapSettings = new Qgs3DMapSettings;
  mapSettings->setCrs( mLayerRgb->crs() );
  mapSettings->setExtent( fullExtent );
  mapSettings->setLayers( QList<QgsMapLayer *>() << mLayerRgb.get() << mLayerBuildings.get() );

  QgsFlatTerrainGenerator *flatTerrain = new QgsFlatTerrainGenerator;
  flatTerrain->setCrs( mapSettings->crs(), QgsCoordinateTransformContext() );
  mapSettings->setTerrainGenerator( flatTerrain );

  QPoint winSize = QPoint( 640, 480 ); // default window size
  QPoint midPos = winSize / 2;
  QgsOffscreen3DEngine engine;
  engine.setSize( QSize( winSize.x(), winSize.y() ) );
  Qgs3DMapScene *scene = new Qgs3DMapScene( *mapSettings, &engine );
  engine.setRootEntity( scene );

  // look from the top
  scene->cameraController()->setLookingAtPoint( QgsVector3D( 0, 0, 0 ), 2500, 0, 0 );
  QVector3D initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  QVector3D initialCamPosition = scene->cameraController()->camera()->position();
  float initialPitch = scene->cameraController()->pitch();
  float initialYaw = scene->cameraController()->yaw();

  // this call is not used but ensures to synchronize the scene
  Qgs3DUtils::captureSceneImage( engine, scene );

  QMouseEvent mousePressEvent( QEvent::MouseButtonPress, midPos, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dPress( mousePressEvent );
  scene->cameraController()->onMousePressed( &qt3dPress );

  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Translation );

  QImage depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  QPoint movement1( 220, 42 );
  QMouseEvent mouseMoveEvent1( QEvent::MouseMove, midPos + movement1, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMove( mouseMoveEvent1 );
  scene->cameraController()->onPositionChanged( &qt3dMove );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Translation );

  QVector3D diffViewCenter = scene->cameraController()->camera()->viewCenter() - initialCamViewCenter;
  QGSCOMPARENEARVECTOR3D( diffViewCenter, QVector3D( -944.6, 180.3, 0.0 ), 4.0 );
  QVector3D diffPosition = scene->cameraController()->camera()->position() - initialCamPosition;
  QGSCOMPARENEARVECTOR3D( diffPosition, QVector3D( -944.6, 180.3, 0.0 ), 4.0 );
  QCOMPARE( scene->cameraController()->pitch(), initialPitch );
  QCOMPARE( scene->cameraController()->yaw(), initialYaw );

  QMouseEvent mouseReleaseEvent( QEvent::MouseButtonRelease, midPos, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dRelease( mouseReleaseEvent );
  scene->cameraController()->onMouseReleased( &qt3dRelease );

  QCOMPARE( scene->cameraController()->mClickPoint, QPoint() );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::None );

  delete scene;
  delete mapSettings;
}

void TestQgs3DCameraController::testZoom()
{
  const QgsRectangle fullExtent = mLayerRgb->extent();

  Qgs3DMapSettings *mapSettings = new Qgs3DMapSettings;
  mapSettings->setCrs( mLayerRgb->crs() );
  mapSettings->setExtent( fullExtent );
  mapSettings->setLayers( QList<QgsMapLayer *>() << mLayerRgb.get() << mLayerBuildings.get() );

  QgsFlatTerrainGenerator *flatTerrain = new QgsFlatTerrainGenerator;
  flatTerrain->setCrs( mapSettings->crs(), QgsCoordinateTransformContext() );
  mapSettings->setTerrainGenerator( flatTerrain );

  QPoint winSize = QPoint( 640, 480 ); // default window size
  QPoint midPos = winSize / 2;
  QgsOffscreen3DEngine engine;
  engine.setSize( QSize( winSize.x(), winSize.y() ) );
  Qgs3DMapScene *scene = new Qgs3DMapScene( *mapSettings, &engine );
  engine.setRootEntity( scene );

  // look from the top
  scene->cameraController()->setLookingAtPoint( QgsVector3D( 0, 0, 0 ), 2500, 0, 0 );
  QVector3D initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  QVector3D initialCamPosition = scene->cameraController()->camera()->position();
  float initialPitch = scene->cameraController()->pitch();
  float initialYaw = scene->cameraController()->yaw();

  // this call is not used but ensures to synchronize the scene
  Qgs3DUtils::captureSceneImage( engine, scene );

  QMouseEvent mousePressEvent( QEvent::MouseButtonPress, midPos, Qt::RightButton, Qt::RightButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMousePressEvent( mousePressEvent );
  scene->cameraController()->onMousePressed( &qt3dMousePressEvent );

  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Zoom );

  QImage depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  // the first mouse event only updates the mouse position
  // the second one will update the camera
  QPoint movement1( 220, 42 );
  QMouseEvent mouseMoveEvent1( QEvent::MouseMove, midPos + movement1, Qt::RightButton, Qt::RightButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent1( mouseMoveEvent1 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent1 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Zoom );

  QPoint movement2( 1, 1 );
  QMouseEvent mouseMoveEvent2( QEvent::MouseMove, midPos + movement1 + movement2, Qt::RightButton, Qt::RightButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent2( mouseMoveEvent2 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent2 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Zoom );

  QVector3D diffViewCenter = scene->cameraController()->camera()->viewCenter() - initialCamViewCenter;
  QGSCOMPARENEARVECTOR3D( diffViewCenter, QVector3D( 0.0, 0.0, 3.4 ), 1.5 );
  QVector3D diffPosition = scene->cameraController()->camera()->position() - initialCamPosition;
  QGSCOMPARENEARVECTOR3D( diffPosition, QVector3D( 0.0, 1.5, -850.4 ), 1.5 );
  QCOMPARE( scene->cameraController()->pitch(), initialPitch );
  QCOMPARE( scene->cameraController()->yaw(), initialYaw );

  QMouseEvent mouseReleaseEvent( QEvent::MouseButtonRelease, midPos, Qt::RightButton, Qt::RightButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseReleaseEvent( mouseReleaseEvent );
  scene->cameraController()->onMouseReleased( &qt3dMouseReleaseEvent );

  QCOMPARE( scene->cameraController()->mClickPoint, QPoint() );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::None );

  delete scene;
  delete mapSettings;
}

void TestQgs3DCameraController::testZoomWheel()
{
  const QgsRectangle fullExtent = mLayerRgb->extent();

  Qgs3DMapSettings *mapSettings = new Qgs3DMapSettings;
  mapSettings->setCrs( mLayerRgb->crs() );
  mapSettings->setExtent( fullExtent );
  mapSettings->setLayers( QList<QgsMapLayer *>() << mLayerRgb.get() << mLayerBuildings.get() );

  QgsFlatTerrainGenerator *flatTerrain = new QgsFlatTerrainGenerator;
  flatTerrain->setCrs( mapSettings->crs(), QgsCoordinateTransformContext() );
  mapSettings->setTerrainGenerator( flatTerrain );

  QPoint winSize = QPoint( 640, 480 ); // default window size
  QPoint midPos = winSize / 2;
  QgsOffscreen3DEngine engine;
  engine.setSize( QSize( winSize.x(), winSize.y() ) );
  Qgs3DMapScene *scene = new Qgs3DMapScene( *mapSettings, &engine );
  engine.setRootEntity( scene );

  // look from the top
  scene->cameraController()->setLookingAtPoint( QgsVector3D( 0, 0, 0 ), 2500, 0, 0 );

  // this call is not used but ensures to synchronize the scene
  Qgs3DUtils::captureSceneImage( engine, scene );

  QWheelEvent wheelEvent( midPos, midPos, QPoint(), QPoint( 0, 200 ), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false, Qt::MouseEventSynthesizedByApplication );
  Qt3DInput::QWheelEvent qt3dWheelEvent( wheelEvent );
  scene->cameraController()->onWheel( &qt3dWheelEvent );
  QCOMPARE( scene->cameraController()->mClickPoint, QPoint() );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::ZoomWheel );
  QCOMPARE( scene->cameraController()->mCumulatedWheelY, wheelEvent.angleDelta().y() / 120.0 );
  QCOMPARE( scene->cameraController()->mCameraBefore->viewCenter(), scene->cameraController()->cameraPose().centerPoint().toVector3D() );

  QImage depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  QGSCOMPARENEARVECTOR3D( scene->cameraController()->mZoomPoint, QVector3D( -1381.3, 1036.7, 1.0 ), 5.0 );
  QGSCOMPARENEARVECTOR3D( scene->cameraController()->cameraPose().centerPoint(), QVector3D( -428.79, 321.59, 0.049 ), 5.0 );
  QGSCOMPARENEAR( scene->cameraController()->cameraPose().distanceFromCenterPoint(), 1723.55, 5.0 );
  QCOMPARE( scene->cameraController()->mCumulatedWheelY, 0 );
  QCOMPARE( scene->cameraController()->mClickPoint, QPoint() );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::None );

  delete scene;
  delete mapSettings;
}

void TestQgs3DCameraController::testRotationCenter()
{
  const QgsRectangle fullExtent = mLayerRgb->extent();

  Qgs3DMapSettings *mapSettings = new Qgs3DMapSettings;
  mapSettings->setCrs( mLayerRgb->crs() );
  mapSettings->setExtent( fullExtent );
  mapSettings->setLayers( QList<QgsMapLayer *>() << mLayerRgb.get() << mLayerBuildings.get() );

  QgsFlatTerrainGenerator *flatTerrain = new QgsFlatTerrainGenerator;
  flatTerrain->setCrs( mapSettings->crs(), QgsCoordinateTransformContext() );
  mapSettings->setTerrainGenerator( flatTerrain );

  QPoint winSize = QPoint( 640, 480 ); // default window size
  QPoint midPos = winSize / 2;
  QgsOffscreen3DEngine engine;
  engine.setSize( QSize( winSize.x(), winSize.y() ) );
  Qgs3DMapScene *scene = new Qgs3DMapScene( *mapSettings, &engine );
  engine.setRootEntity( scene );

  // look from the top
  scene->cameraController()->setLookingAtPoint( QgsVector3D( 0, 0, 0 ), 2500, 0, 0 );
  scene->cameraController()->setVerticalAxisInversion( Qgis::VerticalAxisInversion::Never );
  QVector3D initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  QVector3D initialCamPosition = scene->cameraController()->camera()->position();
  float initialPitch = scene->cameraController()->pitch();
  float initialYaw = scene->cameraController()->yaw();

  // this call is not used but ensures to synchronize the scene
  Qgs3DUtils::captureSceneImage( engine, scene );

  QMouseEvent mousePressEvent( QEvent::MouseButtonPress, midPos, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier );
  Qt3DInput::QMouseEvent qt3dMousePressEvent( mousePressEvent );
  scene->cameraController()->onMousePressed( &qt3dMousePressEvent );

  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCenter );

  QImage depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  // the first mouse event only updates the mouse position
  // the second one will update the camera
  QPoint movement1( 220, 42 );
  QMouseEvent mouseMoveEvent1( QEvent::MouseMove, midPos + movement1, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent1( mouseMoveEvent1 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent1 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCenter );

  QPoint movement2( 1, 1 );
  QMouseEvent mouseMoveEvent2( QEvent::MouseMove, midPos + movement1 + movement2, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent2( mouseMoveEvent2 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent2 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCenter );

  QVector3D diffViewCenter = scene->cameraController()->camera()->viewCenter() - initialCamViewCenter;
  QGSCOMPARENEARVECTOR3D( diffViewCenter, QVector3D( 2.1, 1.1, 0.3 ), 1.0 );
  QVector3D diffPosition = scene->cameraController()->camera()->position() - initialCamPosition;
  QGSCOMPARENEARVECTOR3D( diffPosition, QVector3D( -465.0, -241.2, -56.1 ), 4.0 );
  float diffPitch = scene->cameraController()->pitch() - initialPitch;
  float diffYaw = scene->cameraController()->yaw() - initialYaw;
  QGSCOMPARENEAR( diffPitch, 12.1, 0.1 );
  QGSCOMPARENEAR( diffYaw, -62.2, 0.1 );

  QMouseEvent mouseReleaseEvent( QEvent::MouseButtonRelease, midPos, Qt::RightButton, Qt::RightButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseReleaseEvent( mouseReleaseEvent );
  scene->cameraController()->onMouseReleased( &qt3dMouseReleaseEvent );

  QCOMPARE( scene->cameraController()->mClickPoint, QPoint() );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::None );

  delete scene;
  delete mapSettings;
}

void TestQgs3DCameraController::testRotationCamera()
{
  const QgsRectangle fullExtent = mLayerRgb->extent();

  Qgs3DMapSettings *mapSettings = new Qgs3DMapSettings;
  mapSettings->setCrs( mLayerRgb->crs() );
  mapSettings->setExtent( fullExtent );
  mapSettings->setLayers( QList<QgsMapLayer *>() << mLayerRgb.get() << mLayerBuildings.get() );

  QgsFlatTerrainGenerator *flatTerrain = new QgsFlatTerrainGenerator;
  flatTerrain->setCrs( mapSettings->crs(), QgsCoordinateTransformContext() );
  mapSettings->setTerrainGenerator( flatTerrain );

  QPoint winSize = QPoint( 640, 480 ); // default window size
  QPoint midPos = winSize / 2;
  QgsOffscreen3DEngine engine;
  engine.setSize( QSize( winSize.x(), winSize.y() ) );
  Qgs3DMapScene *scene = new Qgs3DMapScene( *mapSettings, &engine );
  engine.setRootEntity( scene );

  // look from the top
  scene->cameraController()->setLookingAtPoint( QgsVector3D( 0, 0, 0 ), 2500, 0, 0 );
  scene->cameraController()->setVerticalAxisInversion( Qgis::VerticalAxisInversion::Never );
  QVector3D initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  QVector3D initialCamPosition = scene->cameraController()->camera()->position();
  float initialPitch = scene->cameraController()->pitch();
  float initialYaw = scene->cameraController()->yaw();

  // this call is not used but ensures to synchronize the scene
  Qgs3DUtils::captureSceneImage( engine, scene );

  QMouseEvent mousePressEvent( QEvent::MouseButtonPress, midPos, Qt::LeftButton, Qt::LeftButton, Qt::ControlModifier );
  Qt3DInput::QMouseEvent qt3dMousePressEvent( mousePressEvent );
  scene->cameraController()->onMousePressed( &qt3dMousePressEvent );

  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCamera );

  QImage depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  // the first mouse event only updates the mouse position
  // the second one will update the camera
  QPoint movement1( 220, 42 );
  QMouseEvent mouseMoveEvent1( QEvent::MouseMove, midPos + movement1, Qt::LeftButton, Qt::LeftButton, Qt::ControlModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent1( mouseMoveEvent1 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent1 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCamera );

  QPoint movement2( 1, 1 );
  QMouseEvent mouseMoveEvent2( QEvent::MouseMove, midPos + movement1 + movement2, Qt::LeftButton, Qt::LeftButton, Qt::ControlModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent2( mouseMoveEvent2 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent2 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCamera );

  // TODO: ???
  QVector3D diffViewCenter = scene->cameraController()->camera()->viewCenter() - initialCamViewCenter;
  QGSCOMPARENEARVECTOR3D( diffViewCenter, QVector3D( 263.6, 266.5, 28.7 ), 4.0 );
  QVector3D diffPosition = scene->cameraController()->camera()->position() - initialCamPosition;
  QGSCOMPARENEARVECTOR3D( diffPosition, QVector3D( 0.0, 0.0, 0.0 ), 1.0 );
  float diffPitch = scene->cameraController()->pitch() - initialPitch;
  float diffYaw = scene->cameraController()->yaw() - initialYaw;
  QGSCOMPARENEAR( diffPitch, 8.6, 0.1 );
  QGSCOMPARENEAR( diffYaw, -44.2, 0.1 );

  QMouseEvent mouseReleaseEvent( QEvent::MouseButtonRelease, midPos, Qt::LeftButton, Qt::LeftButton, Qt::ControlModifier );
  Qt3DInput::QMouseEvent qt3dMouseReleaseEvent( mouseReleaseEvent );
  scene->cameraController()->onMouseReleased( &qt3dMouseReleaseEvent );

  QCOMPARE( scene->cameraController()->mClickPoint, QPoint() );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::None );

  delete scene;
  delete mapSettings;
}

void TestQgs3DCameraController::testRotationCenterZoomWheelRotationCenter()
{
  const QgsRectangle fullExtent = mLayerRgb->extent();

  Qgs3DMapSettings *mapSettings = new Qgs3DMapSettings;
  mapSettings->setCrs( mLayerRgb->crs() );
  mapSettings->setExtent( fullExtent );
  mapSettings->setLayers( QList<QgsMapLayer *>() << mLayerRgb.get() << mLayerBuildings.get() );

  QgsFlatTerrainGenerator *flatTerrain = new QgsFlatTerrainGenerator;
  flatTerrain->setCrs( mapSettings->crs(), QgsCoordinateTransformContext() );
  mapSettings->setTerrainGenerator( flatTerrain );

  QPoint winSize = QPoint( 640, 480 ); // default window size
  QPoint midPos = winSize / 2;
  QgsOffscreen3DEngine engine;
  engine.setSize( QSize( winSize.x(), winSize.y() ) );
  Qgs3DMapScene *scene = new Qgs3DMapScene( *mapSettings, &engine );
  engine.setRootEntity( scene );

  // look from the top
  scene->cameraController()->setLookingAtPoint( QgsVector3D( 0, 0, 0 ), 2500, 0, 0 );
  scene->cameraController()->setVerticalAxisInversion( Qgis::VerticalAxisInversion::Never );
  waitForNearPlane( engine, scene, 1000 );

  QVector3D initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  QVector3D initialCamPosition = scene->cameraController()->camera()->position();
  float initialPitch = scene->cameraController()->pitch();
  float initialYaw = scene->cameraController()->yaw();

  QMouseEvent mousePressEvent( QEvent::MouseButtonPress, midPos, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier );
  Qt3DInput::QMouseEvent qt3dMousePressEvent( mousePressEvent );
  scene->cameraController()->onMousePressed( &qt3dMousePressEvent );

  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCenter );

  QImage depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  //
  // 1. Rotation around the clicked point
  //

  // the first mouse event only updates the mouse position
  // the second one will update the camera
  QPoint movement1( 220, 42 );
  QMouseEvent mouseMoveEvent1( QEvent::MouseMove, midPos + movement1, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent1( mouseMoveEvent1 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent1 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCenter );

  QPoint movement2( 1, 1 );
  QMouseEvent mouseMoveEvent2( QEvent::MouseMove, midPos + movement1 + movement2, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent2( mouseMoveEvent2 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent2 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCenter );

  QVector3D diffViewCenter = scene->cameraController()->camera()->viewCenter() - initialCamViewCenter;
  QGSCOMPARENEARVECTOR3D( diffViewCenter, QVector3D( 2.1, 1.1, 0.3 ), 1.0 );
  QVector3D diffPosition = scene->cameraController()->camera()->position() - initialCamPosition;
  QGSCOMPARENEARVECTOR3D( diffPosition, QVector3D( -465.0, -241.2, -56.1 ), 4.0 );
  float diffPitch = scene->cameraController()->pitch() - initialPitch;
  float diffYaw = scene->cameraController()->yaw() - initialYaw;
  QGSCOMPARENEAR( diffPitch, 12.1, 0.1 );
  QGSCOMPARENEAR( diffYaw, -62.2, 0.1 );

  //
  // 2. Zoom Wheel
  //

  initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  initialCamPosition = scene->cameraController()->camera()->position();
  initialPitch = scene->cameraController()->pitch();
  initialYaw = scene->cameraController()->yaw();

  QWheelEvent wheelEvent( midPos, midPos, QPoint(), QPoint( 0, 200 ), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false, Qt::MouseEventSynthesizedByApplication );
  Qt3DInput::QWheelEvent qt3dWheelEvent( wheelEvent );
  scene->cameraController()->onWheel( &qt3dWheelEvent );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::ZoomWheel );
  QCOMPARE( scene->cameraController()->mCumulatedWheelY, wheelEvent.angleDelta().y() / 120.0 );
  QCOMPARE( scene->cameraController()->mCameraBefore->viewCenter(), scene->cameraController()->cameraPose().centerPoint().toVector3D() );


  depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  QGSCOMPARENEARVECTOR3D( scene->cameraController()->mZoomPoint, QVector3D( 282.946, -923.381, -25.824 ), 3.0 );
  QGSCOMPARENEARVECTOR3D( scene->cameraController()->cameraPose().centerPoint(), QVector3D( 89.1, -286.1, -7.8 ), 3.0 );
  QGSCOMPARENEAR( scene->cameraController()->cameraPose().distanceFromCenterPoint(), 1723.55, 3.0 );
  QCOMPARE( scene->cameraController()->pitch(), initialPitch );
  QCOMPARE( scene->cameraController()->yaw(), initialYaw );
  QCOMPARE( scene->cameraController()->mCumulatedWheelY, 0 );
  QCOMPARE( scene->cameraController()->mClickPoint, QPoint() );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::None );

  //
  // 3. Rotate around the clicked point
  //

  initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  initialCamPosition = scene->cameraController()->camera()->position();
  initialPitch = scene->cameraController()->pitch();
  initialYaw = scene->cameraController()->yaw();

  Qgs3DUtils::waitForFrame( engine, scene );
  // the first mouse event only updates the mouse position
  // the second one will update the camera
  QMouseEvent mouseMoveEvent3( QEvent::MouseMove, midPos + movement1 + movement2, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent3( mouseMoveEvent3 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent3 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos + movement1 + movement2 );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCenter );

  depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  QMouseEvent mouseMoveEvent4( QEvent::MouseMove, midPos + movement1 + 10 * movement2, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent4( mouseMoveEvent4 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent4 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos + movement1 + movement2 );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + 10 * movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCenter );

  diffViewCenter = scene->cameraController()->camera()->viewCenter() - initialCamViewCenter;
  QGSCOMPARENEARVECTOR3D( diffViewCenter, QVector3D( 28.25, 7.70, 5.75 ), 2.0 );
  diffPosition = scene->cameraController()->camera()->position() - initialCamPosition;
  QGSCOMPARENEARVECTOR3D( diffPosition, QVector3D( -45.84, -9.70, -11.83 ), 1.0 );
  diffPitch = scene->cameraController()->pitch() - initialPitch;
  diffYaw = scene->cameraController()->yaw() - initialYaw;
  QGSCOMPARENEAR( diffPitch, 2.5, 0.1 );
  QGSCOMPARENEAR( diffYaw, -2.5, 0.1 );

  QMouseEvent mouseReleaseEvent( QEvent::MouseButtonRelease, midPos, Qt::RightButton, Qt::RightButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseReleaseEvent( mouseReleaseEvent );
  scene->cameraController()->onMouseReleased( &qt3dMouseReleaseEvent );

  QCOMPARE( scene->cameraController()->mClickPoint, QPoint() );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::None );

  delete scene;
  delete mapSettings;
}

void TestQgs3DCameraController::testTranslateRotationCenterTranslate()
{
  const QgsRectangle fullExtent = mLayerRgb->extent();

  Qgs3DMapSettings *mapSettings = new Qgs3DMapSettings;
  mapSettings->setCrs( mLayerRgb->crs() );
  mapSettings->setExtent( fullExtent );
  mapSettings->setLayers( QList<QgsMapLayer *>() << mLayerRgb.get() << mLayerBuildings.get() );

  QgsFlatTerrainGenerator *flatTerrain = new QgsFlatTerrainGenerator;
  flatTerrain->setCrs( mapSettings->crs(), QgsCoordinateTransformContext() );
  mapSettings->setTerrainGenerator( flatTerrain );

  QPoint winSize = QPoint( 640, 480 ); // default window size
  QPoint midPos = winSize / 2;
  QgsOffscreen3DEngine engine;
  engine.setSize( QSize( winSize.x(), winSize.y() ) );
  Qgs3DMapScene *scene = new Qgs3DMapScene( *mapSettings, &engine );
  engine.setRootEntity( scene );

  // look from the top
  scene->cameraController()->setLookingAtPoint( QgsVector3D( 0, 0, 0 ), 2500, 0, 0 );
  scene->cameraController()->setVerticalAxisInversion( Qgis::VerticalAxisInversion::Never );
  waitForNearPlane( engine, scene, 1000 );

  QVector3D initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  QVector3D initialCamPosition = scene->cameraController()->camera()->position();
  float initialPitch = scene->cameraController()->pitch();
  float initialYaw = scene->cameraController()->yaw();

  //
  // 1. Translate
  //

  QMouseEvent mousePressEvent( QEvent::MouseButtonPress, midPos, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMousePressEvent( mousePressEvent );
  scene->cameraController()->onMousePressed( &qt3dMousePressEvent );

  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Translation );

  QImage depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  // the first mouse event only updates the mouse position
  // the second one will update the camera
  QPoint movement1( 220, 42 );
  QMouseEvent mouseMoveEvent1( QEvent::MouseMove, midPos + movement1, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent1( mouseMoveEvent1 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent1 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Translation );

  QVector3D diffViewCenter = scene->cameraController()->camera()->viewCenter() - initialCamViewCenter;
  QGSCOMPARENEARVECTOR3D( diffViewCenter, QVector3D( -944.6, 180.3, 0.0 ), 4.0 );
  QVector3D diffPosition = scene->cameraController()->camera()->position() - initialCamPosition;
  QGSCOMPARENEARVECTOR3D( diffPosition, QVector3D( -944.6, 180.3, 0.0 ), 4.0 );
  QCOMPARE( scene->cameraController()->pitch(), initialPitch );
  QCOMPARE( scene->cameraController()->yaw(), initialYaw );

  //
  // 2. Rotate around the clicked point
  //

  initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  initialCamPosition = scene->cameraController()->camera()->position();
  initialPitch = scene->cameraController()->pitch();
  initialYaw = scene->cameraController()->yaw();

  QPoint movement2( 1, 1 );
  QMouseEvent mouseMoveEvent3( QEvent::MouseMove, midPos + movement1 + movement2, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent3( mouseMoveEvent3 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent3 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos + movement1 );
  // mMousePos is not updated, because processing the event is cut short by not having the depth buffer
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCenter );

  depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  QMouseEvent mouseMoveEvent4( QEvent::MouseMove, midPos + movement1 + 10 * movement2, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent4( mouseMoveEvent4 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent4 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos + movement1 );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + 10 * movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCenter );

  diffViewCenter = scene->cameraController()->camera()->viewCenter() - initialCamViewCenter;
  QGSCOMPARENEARVECTOR3D( diffViewCenter, QVector3D( 9.1, 46.0, 8.2 ), 4.0 );
  diffPosition = scene->cameraController()->camera()->position() - initialCamPosition;
  QGSCOMPARENEARVECTOR3D( diffPosition, QVector3D( 3.8, -76.3, 5.3 ), 4.0 );
  float diffPitch = scene->cameraController()->pitch() - initialPitch;
  float diffYaw = scene->cameraController()->yaw() - initialYaw;
  QGSCOMPARENEAR( diffPitch, 2.8, 0.1 );
  QGSCOMPARENEAR( diffYaw, -2.8, 0.1 );

  //
  // 3. Translate
  //

  initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  initialCamPosition = scene->cameraController()->camera()->position();
  initialPitch = scene->cameraController()->pitch();
  initialYaw = scene->cameraController()->yaw();

  // switch to translation
  QMouseEvent mouseMoveEvent5( QEvent::MouseMove, midPos + movement1 + 10 * movement2, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent5( mouseMoveEvent5 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent5 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos + movement1 + 10 * movement2 );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + 10 * movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Translation );

  depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  // this updates the mouse position
  QMouseEvent mouseMoveEvent6( QEvent::MouseMove, midPos + movement1 + 15 * movement2, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent6( mouseMoveEvent6 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent6 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos + movement1 + 10 * movement2 );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + 15 * movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Translation );


  // this updates the camera
  QMouseEvent mouseMoveEvent7( QEvent::MouseMove, midPos + movement1 + 15 * movement2, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent7( mouseMoveEvent7 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent7 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos + movement1 + 10 * movement2 );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + 15 * movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Translation );

  diffViewCenter = scene->cameraController()->camera()->viewCenter() - initialCamViewCenter;
  QGSCOMPARENEARVECTOR3D( diffViewCenter, QVector3D( -20.2, 22.4, 0.0 ), 4.0 );
  diffPosition = scene->cameraController()->camera()->position() - initialCamPosition;
  QGSCOMPARENEARVECTOR3D( diffPosition, QVector3D( -20.2, 22.4, 0.0 ), 4.0 );
  QCOMPARE( scene->cameraController()->pitch(), initialPitch );
  QCOMPARE( scene->cameraController()->yaw(), initialYaw );

  QMouseEvent mouseReleaseEvent( QEvent::MouseButtonRelease, midPos, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseReleaseEvent( mouseReleaseEvent );
  scene->cameraController()->onMouseReleased( &qt3dMouseReleaseEvent );

  QCOMPARE( scene->cameraController()->mClickPoint, QPoint() );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::None );

  delete scene;
  delete mapSettings;
}

void TestQgs3DCameraController::testTranslateZoomWheelTranslate()
{
  const QgsRectangle fullExtent = mLayerRgb->extent();

  Qgs3DMapSettings *mapSettings = new Qgs3DMapSettings;
  mapSettings->setCrs( mLayerRgb->crs() );
  mapSettings->setExtent( fullExtent );
  mapSettings->setLayers( QList<QgsMapLayer *>() << mLayerRgb.get() << mLayerBuildings.get() );

  QgsFlatTerrainGenerator *flatTerrain = new QgsFlatTerrainGenerator;
  flatTerrain->setCrs( mapSettings->crs(), QgsCoordinateTransformContext() );
  mapSettings->setTerrainGenerator( flatTerrain );

  QPoint winSize = QPoint( 640, 480 ); // default window size
  QPoint midPos = winSize / 2;
  QgsOffscreen3DEngine engine;
  engine.setSize( QSize( winSize.x(), winSize.y() ) );
  Qgs3DMapScene *scene = new Qgs3DMapScene( *mapSettings, &engine );
  engine.setRootEntity( scene );

  // look from the top
  scene->cameraController()->setLookingAtPoint( QgsVector3D( 0, 0, 0 ), 2500, 0, 0 );
  waitForNearPlane( engine, scene, 1000 );
  QVector3D initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  QVector3D initialCamPosition = scene->cameraController()->camera()->position();
  float initialPitch = scene->cameraController()->pitch();
  float initialYaw = scene->cameraController()->yaw();

  //
  // 1. Translate
  //

  QMouseEvent mousePressEvent( QEvent::MouseButtonPress, midPos, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMousePressEvent( mousePressEvent );
  scene->cameraController()->onMousePressed( &qt3dMousePressEvent );

  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Translation );

  QImage depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  QPoint movement1( 220, 42 );
  QMouseEvent mouseMoveEvent1( QEvent::MouseMove, midPos + movement1, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent1( mouseMoveEvent1 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent1 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Translation );

  QVector3D diffViewCenter = scene->cameraController()->camera()->viewCenter() - initialCamViewCenter;
  QGSCOMPARENEARVECTOR3D( diffViewCenter, QVector3D( -944.6, 180.3, 0.0 ), 4.0 );
  QVector3D diffPosition = scene->cameraController()->camera()->position() - initialCamPosition;
  QGSCOMPARENEARVECTOR3D( diffPosition, QVector3D( -944.6, 180.3, 0.0 ), 4.0 );
  QCOMPARE( scene->cameraController()->pitch(), initialPitch );
  QCOMPARE( scene->cameraController()->yaw(), initialYaw );


  //
  // 2. Zoom Wheel
  //

  initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  initialCamPosition = scene->cameraController()->camera()->position();

  QWheelEvent wheelEvent( midPos + movement1, midPos + movement1, QPoint(), QPoint( 0, 200 ), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false, Qt::MouseEventSynthesizedByApplication );
  Qt3DInput::QWheelEvent qt3dWheelEvent( wheelEvent );
  scene->cameraController()->onWheel( &qt3dWheelEvent );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::ZoomWheel );
  QCOMPARE( scene->cameraController()->mCumulatedWheelY, wheelEvent.angleDelta().y() / 120.0 );
  QCOMPARE( scene->cameraController()->mCameraBefore->viewCenter(), scene->cameraController()->cameraPose().centerPoint().toVector3D() );


  depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  QGSCOMPARENEARVECTOR3D( scene->cameraController()->mZoomPoint, QVector3D( 0, 0, 10 ), 1.0 );
  QGSCOMPARENEARVECTOR3D( scene->cameraController()->cameraPose().centerPoint(), QVector3D( -651, 124, 3 ), 4.0 );
  QGSCOMPARENEAR( scene->cameraController()->cameraPose().distanceFromCenterPoint(), 1723, 2.0 );
  QCOMPARE( scene->cameraController()->mCumulatedWheelY, 0 );
  QCOMPARE( scene->cameraController()->mClickPoint, QPoint() );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::None );
  QCOMPARE( scene->cameraController()->pitch(), initialPitch );
  QCOMPARE( scene->cameraController()->yaw(), initialYaw );

  //
  // 3. Translate
  //

  initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  initialCamPosition = scene->cameraController()->camera()->position();

  // switch to translation
  QMouseEvent mouseMoveEvent3( QEvent::MouseMove, midPos + movement1, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent3( mouseMoveEvent3 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent3 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos + movement1 );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Translation );

  depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  // this updates the mouse position
  QPoint movement2( 1, 1 );
  QMouseEvent mouseMoveEvent4( QEvent::MouseMove, midPos + movement1 + 5 * movement2, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent4( mouseMoveEvent4 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent4 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos + movement1 );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + 5 * movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Translation );


  // this updates the camera
  QMouseEvent mouseMoveEvent5( QEvent::MouseMove, midPos + movement1 + 5 * movement2, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent5( mouseMoveEvent5 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent5 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos + movement1 );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + 5 * movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Translation );

  diffViewCenter = scene->cameraController()->camera()->viewCenter() - initialCamViewCenter;
  QGSCOMPARENEARVECTOR3D( diffViewCenter, QVector3D( -14.8, 14.8, 0.0 ), 1.0 );
  diffPosition = scene->cameraController()->camera()->position() - initialCamPosition;
  QGSCOMPARENEARVECTOR3D( diffPosition, QVector3D( -14.8, 14.8, 0.0 ), 1.0 );
  QCOMPARE( scene->cameraController()->pitch(), initialPitch );
  QCOMPARE( scene->cameraController()->yaw(), initialYaw );

  QMouseEvent mouseReleaseEvent( QEvent::MouseButtonRelease, midPos, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseReleaseEvent( mouseReleaseEvent );
  scene->cameraController()->onMouseReleased( &qt3dMouseReleaseEvent );

  QCOMPARE( scene->cameraController()->mClickPoint, QPoint() );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::None );

  delete scene;
  delete mapSettings;
}

void TestQgs3DCameraController::testTranslateRotationCameraTranslate()
{
  const QgsRectangle fullExtent = mLayerRgb->extent();

  Qgs3DMapSettings *mapSettings = new Qgs3DMapSettings;
  mapSettings->setCrs( mLayerRgb->crs() );
  mapSettings->setExtent( fullExtent );
  mapSettings->setLayers( QList<QgsMapLayer *>() << mLayerRgb.get() << mLayerBuildings.get() );

  QgsFlatTerrainGenerator *flatTerrain = new QgsFlatTerrainGenerator;
  flatTerrain->setCrs( mapSettings->crs(), QgsCoordinateTransformContext() );
  mapSettings->setTerrainGenerator( flatTerrain );

  QPoint winSize = QPoint( 640, 480 ); // default window size
  QPoint midPos = winSize / 2;
  QgsOffscreen3DEngine engine;
  engine.setSize( QSize( winSize.x(), winSize.y() ) );
  Qgs3DMapScene *scene = new Qgs3DMapScene( *mapSettings, &engine );
  engine.setRootEntity( scene );

  // look from the top
  scene->cameraController()->setLookingAtPoint( QgsVector3D( 0, 0, 0 ), 2500, 0, 0 );
  scene->cameraController()->setVerticalAxisInversion( Qgis::VerticalAxisInversion::Never );
  QVector3D initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  QVector3D initialCamPosition = scene->cameraController()->camera()->position();
  float initialPitch = scene->cameraController()->pitch();
  float initialYaw = scene->cameraController()->yaw();

  // this call is not used but ensures to synchronize the scene
  Qgs3DUtils::captureSceneImage( engine, scene );

  //
  // 1. Translate
  //

  QMouseEvent mousePressEvent( QEvent::MouseButtonPress, midPos, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMousePressEvent( mousePressEvent );
  scene->cameraController()->onMousePressed( &qt3dMousePressEvent );

  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Translation );

  QImage depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  QPoint movement1( 220, 42 );
  QMouseEvent mouseMoveEvent1( QEvent::MouseMove, midPos + movement1, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent1( mouseMoveEvent1 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent1 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Translation );

  QVector3D diffViewCenter = scene->cameraController()->camera()->viewCenter() - initialCamViewCenter;
  QGSCOMPARENEARVECTOR3D( diffViewCenter, QVector3D( -944.6, 180.3, 0.0 ), 4.0 );
  QVector3D diffPosition = scene->cameraController()->camera()->position() - initialCamPosition;
  QGSCOMPARENEARVECTOR3D( diffPosition, QVector3D( -944.6, 180.3, 0.0 ), 4.0 );
  QCOMPARE( scene->cameraController()->pitch(), initialPitch );
  QCOMPARE( scene->cameraController()->yaw(), initialYaw );

  //
  // 2. Rotate around the camera
  //

  initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  initialCamPosition = scene->cameraController()->camera()->position();

  QPoint movement2( 1, 1 );
  QMouseEvent mouseMoveEvent3( QEvent::MouseMove, midPos + movement1, Qt::LeftButton, Qt::LeftButton, Qt::ControlModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent3( mouseMoveEvent3 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent3 );
  QCOMPARE( scene->cameraController()->mClickPoint, QPoint() );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCamera );

  depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  QMouseEvent mouseMoveEvent4( QEvent::MouseMove, midPos + movement1 + 10 * movement2, Qt::LeftButton, Qt::LeftButton, Qt::ControlModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent4( mouseMoveEvent4 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent4 );
  QCOMPARE( scene->cameraController()->mClickPoint, QPoint() );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + 10 * movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCamera );

  diffViewCenter = scene->cameraController()->camera()->viewCenter() - initialCamViewCenter;
  QGSCOMPARENEARVECTOR3D( diffViewCenter, QVector3D( 2.7, 87.0, 1.5 ), 2.0 );
  diffPosition = scene->cameraController()->camera()->position() - initialCamPosition;
  QGSCOMPARENEARVECTOR3D( diffPosition, QVector3D( 0.0, 0.0, 0.0 ), 2.0 );
  float diffPitch = scene->cameraController()->pitch() - initialPitch;
  float diffYaw = scene->cameraController()->yaw() - initialYaw;
  QGSCOMPARENEAR( diffPitch, 2.0, 0.1 );
  QGSCOMPARENEAR( diffYaw, -2.0, 0.1 );

  //
  // 3. Translate
  //

  initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  initialCamPosition = scene->cameraController()->camera()->position();
  initialPitch = scene->cameraController()->pitch();
  initialYaw = scene->cameraController()->yaw();

  // switch to translation
  QMouseEvent mouseMoveEvent5( QEvent::MouseMove, midPos + movement1 + 10 * movement2, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent5( mouseMoveEvent5 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent5 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos + movement1 + 10 * movement2 );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + 10 * movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Translation );

  depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  // this updates the mouse position
  QMouseEvent mouseMoveEvent6( QEvent::MouseMove, midPos + movement1 + 15 * movement2, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent6( mouseMoveEvent6 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent6 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos + movement1 + 10 * movement2 );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + 15 * movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Translation );


  // this updates the camera
  QMouseEvent mouseMoveEvent7( QEvent::MouseMove, midPos + movement1 + 15 * movement2, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent7( mouseMoveEvent7 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent7 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos + movement1 + 10 * movement2 );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + 15 * movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::Translation );

  diffViewCenter = scene->cameraController()->camera()->viewCenter() - initialCamViewCenter;
  QGSCOMPARENEARVECTOR3D( diffViewCenter, QVector3D( -20.2, 22.4, 0.0 ), 2.0 );
  diffPosition = scene->cameraController()->camera()->position() - initialCamPosition;
  QGSCOMPARENEARVECTOR3D( diffPosition, QVector3D( -20.2, 22.4, 0.0 ), 2.0 );
  QCOMPARE( scene->cameraController()->pitch(), initialPitch );
  QCOMPARE( scene->cameraController()->yaw(), initialYaw );

  QMouseEvent mouseReleaseEvent( QEvent::MouseButtonRelease, midPos, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseReleaseEvent( mouseReleaseEvent );
  scene->cameraController()->onMouseReleased( &qt3dMouseReleaseEvent );

  QCOMPARE( scene->cameraController()->mClickPoint, QPoint() );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::None );

  delete scene;
  delete mapSettings;
}

void TestQgs3DCameraController::testRotationCenterRotationCameraRotationCenter()
{
  const QgsRectangle fullExtent = mLayerRgb->extent();

  Qgs3DMapSettings *mapSettings = new Qgs3DMapSettings;
  mapSettings->setCrs( mLayerRgb->crs() );
  mapSettings->setExtent( fullExtent );
  mapSettings->setLayers( QList<QgsMapLayer *>() << mLayerRgb.get() << mLayerBuildings.get() );

  QgsFlatTerrainGenerator *flatTerrain = new QgsFlatTerrainGenerator;
  flatTerrain->setCrs( mapSettings->crs(), QgsCoordinateTransformContext() );
  mapSettings->setTerrainGenerator( flatTerrain );

  QPoint winSize = QPoint( 640, 480 ); // default window size
  QPoint midPos = winSize / 2;
  QgsOffscreen3DEngine engine;
  engine.setSize( QSize( winSize.x(), winSize.y() ) );
  Qgs3DMapScene *scene = new Qgs3DMapScene( *mapSettings, &engine );
  engine.setRootEntity( scene );

  // look from the top
  scene->cameraController()->setLookingAtPoint( QgsVector3D( 0, 0, 0 ), 2500, 0, 0 );
  scene->cameraController()->setVerticalAxisInversion( Qgis::VerticalAxisInversion::Never );
  QVector3D initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  QVector3D initialCamPosition = scene->cameraController()->camera()->position();
  float initialPitch = scene->cameraController()->pitch();
  float initialYaw = scene->cameraController()->yaw();

  // this call is not used but ensures to synchronize the scene
  Qgs3DUtils::captureSceneImage( engine, scene );

  QMouseEvent mousePressEvent( QEvent::MouseButtonPress, midPos, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier );
  Qt3DInput::QMouseEvent qt3dMousePressEvent( mousePressEvent );
  scene->cameraController()->onMousePressed( &qt3dMousePressEvent );

  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCenter );

  QImage depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  //
  // 1. Rotation around the clicked point
  //

  // the first mouse event only updates the mouse position
  // the second one will update the camera
  QPoint movement1( 220, 42 );
  QMouseEvent mouseMoveEvent1( QEvent::MouseMove, midPos + movement1, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent1( mouseMoveEvent1 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent1 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCenter );

  QPoint movement2( 1, 1 );
  QMouseEvent mouseMoveEvent2( QEvent::MouseMove, midPos + movement1 + movement2, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent2( mouseMoveEvent2 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent2 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCenter );

  QVector3D diffViewCenter = scene->cameraController()->camera()->viewCenter() - initialCamViewCenter;
  QGSCOMPARENEARVECTOR3D( diffViewCenter, QVector3D( 2.1, 1.1, 0.3 ), 1.0 );
  QVector3D diffPosition = scene->cameraController()->camera()->position() - initialCamPosition;
  QGSCOMPARENEARVECTOR3D( diffPosition, QVector3D( -465.0, -241.2, -56.1 ), 4.0 );
  float diffPitch = scene->cameraController()->pitch() - initialPitch;
  float diffYaw = scene->cameraController()->yaw() - initialYaw;
  QGSCOMPARENEAR( diffPitch, 12.1, 0.1 );
  QGSCOMPARENEAR( diffYaw, -62.2, 0.1 );

  //
  // 2. Rotate around the camera
  //

  initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  initialCamPosition = scene->cameraController()->camera()->position();
  initialPitch = scene->cameraController()->pitch();
  initialYaw = scene->cameraController()->yaw();

  // the first mouse event only updates the mouse position
  // the second one will update the camera
  QMouseEvent mouseMoveEvent3( QEvent::MouseMove, midPos + movement1 + movement2, Qt::LeftButton, Qt::LeftButton, Qt::ControlModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent3( mouseMoveEvent3 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent3 );
  QCOMPARE( scene->cameraController()->mClickPoint, QPoint() );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCamera );

  depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  QMouseEvent mouseMoveEvent4( QEvent::MouseMove, midPos + movement1 + 10 * movement2, Qt::LeftButton, Qt::LeftButton, Qt::ControlModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent4( mouseMoveEvent4 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent4 );
  QCOMPARE( scene->cameraController()->mClickPoint, QPoint() );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + 10 * movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCamera );

  diffViewCenter = scene->cameraController()->camera()->viewCenter() - initialCamViewCenter;
  QGSCOMPARENEARVECTOR3D( diffViewCenter, QVector3D( 76.3, 18.7, 17.9 ), 1.0 );
  diffPosition = scene->cameraController()->camera()->position() - initialCamPosition;
  QGSCOMPARENEARVECTOR3D( diffPosition, QVector3D( 0.0, 0.0, 0.0 ), 1.0 );
  diffPitch = scene->cameraController()->pitch() - initialPitch;
  diffYaw = scene->cameraController()->yaw() - initialYaw;
  QGSCOMPARENEAR( diffPitch, 1.8, 0.1 );
  QGSCOMPARENEAR( diffYaw, -1.8, 0.1 );

  //
  // 3. Rotate around the clicked point
  //

  initialCamViewCenter = scene->cameraController()->camera()->viewCenter();
  initialCamPosition = scene->cameraController()->camera()->position();
  initialPitch = scene->cameraController()->pitch();
  initialYaw = scene->cameraController()->yaw();

  // the first mouse event only updates the mouse position
  // the second one will update the camera
  QMouseEvent mouseMoveEvent5( QEvent::MouseMove, midPos + movement1 + 10 * movement2, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent5( mouseMoveEvent5 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent5 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos + movement1 + 10 * movement2 );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + 10 * movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCenter );

  depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  QMouseEvent mouseMoveEvent6( QEvent::MouseMove, midPos + movement1 + 12 * movement2, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent6( mouseMoveEvent6 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent6 );
  QCOMPARE( scene->cameraController()->mClickPoint, midPos + movement1 + 10 * movement2 );
  QCOMPARE( scene->cameraController()->mMousePos, midPos + movement1 + 12 * movement2 );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::RotationCenter );

  diffViewCenter = scene->cameraController()->camera()->viewCenter() - initialCamViewCenter;
  QGSCOMPARENEARVECTOR3D( diffViewCenter, QVector3D( 9.3, 2.1, 2.2 ), 1.0 );
  diffPosition = scene->cameraController()->camera()->position() - initialCamPosition;
  QGSCOMPARENEARVECTOR3D( diffPosition, QVector3D( -14.8, -2.8, -3.9 ), 1.0 );
  diffPitch = scene->cameraController()->pitch() - initialPitch;
  diffYaw = scene->cameraController()->yaw() - initialYaw;
  QGSCOMPARENEAR( diffPitch, 0.6, 0.1 );
  QGSCOMPARENEAR( diffYaw, -0.6, 0.1 );

  QMouseEvent mouseReleaseEvent( QEvent::MouseButtonRelease, midPos, Qt::RightButton, Qt::RightButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseReleaseEvent( mouseReleaseEvent );
  scene->cameraController()->onMouseReleased( &qt3dMouseReleaseEvent );

  QCOMPARE( scene->cameraController()->mClickPoint, QPoint() );
  QCOMPARE( scene->cameraController()->mCurrentOperation, QgsCameraController::MouseOperation::None );

  delete scene;
  delete mapSettings;
}

void TestQgs3DCameraController::waitForNearPlane( QgsOffscreen3DEngine &engine, Qgs3DMapScene *scene, float atLeast ) //#spellok
{
  // XXX: Sometimes the near/far planes aren't calculated correctly, so they're
  // left at the too-deep default. This causes the rest of the test to fail in
  // weird ways every once in a while, so loop until we get good values.
  size_t i = 0;
  do
  {
    QVERIFY2( i++ < 10, "Near plane not set properly even after multiple tries" );

    // Force recalcualtion of near/far planes.
    scene->cameraController()->mCameraChanged = true;

    // this call is not used but ensures to synchronize the scene
    Qgs3DUtils::captureSceneImage( engine, scene );
  } while ( scene->cameraController()->camera()->nearPlane() < atLeast ); //#spellok
}

void TestQgs3DCameraController::testResetViewRaster()
{
  const QgsRectangle fullExtent = mLayerRgb->extent();

  Qgs3DMapSettings *mapSettings = new Qgs3DMapSettings;
  mapSettings->setCrs( mLayerRgb->crs() );
  mapSettings->setExtent( fullExtent );
  mapSettings->setLayers( QList<QgsMapLayer *>() << mLayerRgb.get() << mLayerBuildings.get() );

  QgsFlatTerrainGenerator *flatTerrain = new QgsFlatTerrainGenerator;
  flatTerrain->setCrs( mapSettings->crs(), QgsCoordinateTransformContext() );
  mapSettings->setTerrainGenerator( flatTerrain );

  constexpr QPoint winSize = QPoint( 640, 480 ); // default window size
  QgsOffscreen3DEngine engine;
  engine.setSize( QSize( winSize.x(), winSize.y() ) );
  Qgs3DMapScene *scene = new Qgs3DMapScene( *mapSettings, &engine );
  engine.setRootEntity( scene );

  // This ensures that the OpenGL context is properly created
  Qgs3DUtils::captureSceneImage( engine, scene );

  // compare raster layer + vector layer
  scene->viewZoomFull();
  QGSCOMPARENEAR( scene->cameraController()->distance(), 2172, 1 );

  delete scene;
  delete mapSettings;
}

void TestQgs3DCameraController::testResetViewPointCloud()
{
  auto vpcLayer = std::make_unique<QgsPointCloudLayer>( testDataPath( "/point_clouds/virtual/sunshine-coast/combined-with-overview.vpc" ), "vpc", "vpc" );
  QgsPointCloudLayer3DRenderer *renderer = new QgsPointCloudLayer3DRenderer;
  QgsSingleColorPointCloud3DSymbol *symbol = new QgsSingleColorPointCloud3DSymbol;
  symbol->setSingleColor( QColor( 255, 0, 0 ) );
  renderer->setSymbol( symbol );
  vpcLayer->setRenderer3D( renderer );
  const QgsRectangle fullExtent = vpcLayer->extent();

  Qgs3DMapSettings *mapSettings = new Qgs3DMapSettings;
  mapSettings->setCrs( vpcLayer->crs() );
  mapSettings->setExtent( fullExtent );
  mapSettings->setLayers( QList<QgsMapLayer *>() << vpcLayer.get() );

  QgsFlatTerrainGenerator *flatTerrain = new QgsFlatTerrainGenerator;
  flatTerrain->setCrs( mapSettings->crs(), QgsCoordinateTransformContext() );
  mapSettings->setTerrainGenerator( flatTerrain );

  constexpr QPoint winSize = QPoint( 640, 480 ); // default window size
  QgsOffscreen3DEngine engine;
  engine.setSize( QSize( winSize.x(), winSize.y() ) );
  Qgs3DMapScene *scene = new Qgs3DMapScene( *mapSettings, &engine );
  engine.setRootEntity( scene );

  // This ensures that the OpenGL context is properly created
  Qgs3DUtils::captureSceneImage( engine, scene );

  // compare virtual point cloud layer
  scene->viewZoomFull();
  QGSCOMPARENEAR( scene->cameraController()->distance(), 86, 1 );

  auto pcLayer = std::make_unique<QgsPointCloudLayer>( testDataPath( "/point_clouds/copc/sunshine-coast.copc.laz" ), "test", "copc" );
  QgsPointCloudLayer3DRenderer *renderer2 = new QgsPointCloudLayer3DRenderer;
  QgsSingleColorPointCloud3DSymbol *symbol2 = new QgsSingleColorPointCloud3DSymbol;
  symbol2->setSingleColor( QColor( 255, 0, 0 ) );
  renderer2->setSymbol( symbol2 );
  pcLayer->setRenderer3D( renderer2 );
  mapSettings->setLayers( QList<QgsMapLayer *>() << pcLayer.get() );
  scene->cameraController()->setViewFromTop( 0, 0, 10 );

  // compare point cloud layer
  scene->viewZoomFull();
  QGSCOMPARENEAR( scene->cameraController()->distance(), 86, 1 );

  delete scene;
  delete mapSettings;
}

void TestQgs3DCameraController::testChangeNavigationMode()
{
  auto canvas3D = make_qobject_unique<Qgs3DMapCanvas>();
  std::unique_ptr<QWidget> container( QWidget::createWindowContainer( canvas3D.get() ) );
  container->installEventFilter( canvas3D.get() );
  container->show();

  QVERIFY( QTest::qWaitForWindowExposed( container.get() ) );

  Qgs3DMapSettings *mapSettings = new Qgs3DMapSettings;
  canvas3D->setMapSettings( mapSettings );

  QCOMPARE( mapSettings->cameraNavigationMode(), Qgis::NavigationMode::TerrainBased );
  QCOMPARE( canvas3D->cameraController()->cameraNavigationMode(), Qgis::NavigationMode::TerrainBased );

  QKeyEvent changeNavigationModeEvent( QEvent::ShortcutOverride, Qt::Key_QuoteLeft, Qt::ControlModifier );
  QApplication::sendEvent( container.get(), &changeNavigationModeEvent );

  QCOMPARE( canvas3D->cameraController()->cameraNavigationMode(), Qgis::NavigationMode::Walk );
  QCOMPARE( mapSettings->cameraNavigationMode(), Qgis::NavigationMode::Walk );

  QApplication::sendEvent( container.get(), &changeNavigationModeEvent );
  QCOMPARE( canvas3D->cameraController()->cameraNavigationMode(), Qgis::NavigationMode::TerrainBased );
  QCOMPARE( mapSettings->cameraNavigationMode(), Qgis::NavigationMode::TerrainBased );
}

void TestQgs3DCameraController::testOrthographic()
{
  const QgsRectangle fullExtent = mLayerRgb->extent();

  Qgs3DMapSettings *mapSettings = new Qgs3DMapSettings;
  mapSettings->setCrs( mLayerRgb->crs() );
  mapSettings->setExtent( fullExtent );
  mapSettings->setLayers( QList<QgsMapLayer *>() << mLayerRgb.get() << mLayerBuildings.get() );

  QgsFlatTerrainGenerator *flatTerrain = new QgsFlatTerrainGenerator;
  flatTerrain->setCrs( mapSettings->crs(), QgsCoordinateTransformContext() );
  mapSettings->setTerrainGenerator( flatTerrain );

  QPoint winSize = QPoint( 640, 480 );
  QPoint midPos = winSize / 2;
  QgsOffscreen3DEngine engine;
  engine.setSize( QSize( winSize.x(), winSize.y() ) );
  Qgs3DMapScene *scene = new Qgs3DMapScene( *mapSettings, &engine );
  engine.setRootEntity( scene );

  mapSettings->setProjectionType( Qgis::Map3DProjectionType::Orthographic );

  // look from the top
  scene->cameraController()->setLookingAtMapPoint( QgsVector3D( 0, 0, 0 ), 2500, 0, 0 );
  scene->cameraController()->setVerticalAxisInversion( Qgis::VerticalAxisInversion::Never );

  Qgs3DUtils::waitForEntitiesLoaded( scene );
  Qgs3DUtils::waitForFrame( engine, scene );

  // Zoom in
  QWheelEvent wheelEvent( midPos, midPos, QPoint(), QPoint( 0, 200 ), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false, Qt::MouseEventSynthesizedByApplication );
  Qt3DInput::QWheelEvent qt3dWheelEvent( wheelEvent );
  scene->cameraController()->onWheel( &qt3dWheelEvent );

  QImage depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  QGSCOMPARENEARVECTOR3D( mapSettings->origin(), QVector3D( 0, 0, 200 ), 5.0 );
  QGSCOMPARENEARVECTOR3D( scene->cameraController()->mZoomPoint, QVector3D( -500, 375, -400 ), 15.0 );
  QGSCOMPARENEARVECTOR3D( scene->cameraController()->cameraPose().centerPoint(), QVector3D( -155.29, 116.47, -200 ), 5.0 );
  QGSCOMPARENEAR( scene->cameraController()->cameraPose().distanceFromCenterPoint(), 200, 5.0 );
  QGSCOMPARENEAR( scene->cameraController()->cameraPose().orthographicWidth(), 690, 5.0 );
  QGSCOMPARENEARVECTOR3D( scene->cameraController()->camera()->position(), QVector3D( -155.29, 116.468, 0 ), 5 );

  // Pan right
  QMouseEvent mousePressEvent1( QEvent::MouseButtonPress, midPos, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMousePressEvent1( mousePressEvent1 );
  scene->cameraController()->onMousePressed( &qt3dMousePressEvent1 );

  depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  QPoint movement1( 200, 0 );
  QMouseEvent mouseMoveEvent1( QEvent::MouseMove, midPos + movement1, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent1( mouseMoveEvent1 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent1 );

  QMouseEvent mouseReleaseEvent1( QEvent::MouseButtonRelease, midPos + movement1, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseReleaseEvent1( mouseReleaseEvent1 );
  scene->cameraController()->onMouseReleased( &qt3dMouseReleaseEvent1 );

  QGSCOMPARENEARVECTOR3D( scene->cameraController()->cameraPose().centerPoint(), QgsVector3D( -371, 116, -200 ), 5 );

  // Rotate to look sideways
  QMouseEvent mousePressEvent2( QEvent::MouseButtonPress, midPos, Qt::LeftButton, Qt::LeftButton, Qt::ControlModifier );
  Qt3DInput::QMouseEvent qt3dMousePressEvent2( mousePressEvent2 );
  scene->cameraController()->onMousePressed( &qt3dMousePressEvent2 );

  depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  QPoint movement2( 0, 200 );
  QMouseEvent mouseMoveEvent2( QEvent::MouseMove, midPos + movement2, Qt::LeftButton, Qt::LeftButton, Qt::ControlModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent2( mouseMoveEvent2 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent2 );

  QMouseEvent mouseReleaseEvent2( QEvent::MouseButtonRelease, midPos + movement2, Qt::LeftButton, Qt::LeftButton, Qt::ControlModifier );
  Qt3DInput::QMouseEvent qt3dMouseReleaseEvent2( mouseReleaseEvent2 );
  scene->cameraController()->onMouseReleased( &qt3dMouseReleaseEvent2 );

  QGSCOMPARENEARVECTOR3D( scene->cameraController()->cameraPose().centerPoint(), QgsVector3D( -371, 245, -153 ), 5 );
  QGSCOMPARENEAR( scene->cameraController()->pitch(), 40, 1 );
  QGSCOMPARENEAR( scene->cameraController()->yaw(), 0, 1 );

  // Pan up
  QMouseEvent mousePressEvent3( QEvent::MouseButtonPress, midPos, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMousePressEvent3( mousePressEvent3 );
  scene->cameraController()->onMousePressed( &qt3dMousePressEvent3 );

  depthImage = Qgs3DUtils::captureSceneDepthBuffer( engine, scene );
  scene->cameraController()->depthBufferCaptured( depthImage );

  QPoint movement3( 0, -200 );
  QMouseEvent mouseMoveEvent3( QEvent::MouseMove, midPos + movement3, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseMoveEvent3( mouseMoveEvent3 );
  scene->cameraController()->onPositionChanged( &qt3dMouseMoveEvent3 );

  QMouseEvent mouseReleaseEvent3( QEvent::MouseButtonRelease, midPos + movement3, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier );
  Qt3DInput::QMouseEvent qt3dMouseReleaseEvent3( mouseReleaseEvent3 );
  scene->cameraController()->onMouseReleased( &qt3dMouseReleaseEvent3 );

  QGSCOMPARENEARVECTOR3D( scene->cameraController()->cameraPose().centerPoint(), QgsVector3D( -371, 108012, -128920 ), 5 );

  delete scene;
  delete mapSettings;
}

QGSTEST_MAIN( TestQgs3DCameraController )
#include "testqgs3dcameracontroller.moc"
