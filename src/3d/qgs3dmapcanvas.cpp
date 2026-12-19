/***************************************************************************
  qgs3dmapcanvas.cpp
  --------------------------------------
  Date                 : July 2017
  Copyright            : (C) 2017 by Martin Dobias
  Email                : wonder dot sk at gmail dot com
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qgs3dmapcanvas.h"

#include "qgs3daxis.h"
#include "qgs3dmapscene.h"
#include "qgs3dmapsettings.h"
#include "qgs3dmaptool.h"
#include "qgs3dutils.h"
#include "qgscameracontroller.h"
#include "qgsframegraph.h"
#include "qgsraycastcontext.h"
#include "qgstemporalcontroller.h"
#include "qgswindow3dengine.h"

#include <QString>
#include <QTimer>
#include <Qt3DCore/QAspectEngine>
#include <Qt3DCore/QCoreAspect>
#include <Qt3DInput/QInputAspect>
#include <Qt3DInput/QInputSettings>
#include <Qt3DLogic/QFrameAction>
#include <Qt3DLogic/QLogicAspect>
#include <Qt3DRender/QRenderAspect>
#include <Qt3DRender/QRenderSettings>

#include "moc_qgs3dmapcanvas.cpp"

using namespace Qt::StringLiterals;

Qgs3DMapCanvas::Qgs3DMapCanvas()
  : m_aspectEngine( std::make_unique<Qt3DCore::QAspectEngine>() )
  , m_renderAspect( new Qt3DRender::QRenderAspect )
  , m_inputAspect( new Qt3DInput::QInputAspect )
  , m_logicAspect( new Qt3DLogic::QLogicAspect )
  , m_renderSettings( new Qt3DRender::QRenderSettings )
  , m_defaultCamera( new Qt3DRender::QCamera )
  , m_inputSettings( new Qt3DInput::QInputSettings )
  , m_root( new Qt3DCore::QEntity )
{
  setSurfaceType( QSurface::OpenGLSurface );

  // register aspects
  m_aspectEngine->registerAspect( new Qt3DCore::QCoreAspect );
  m_aspectEngine->registerAspect( m_renderAspect );
  m_aspectEngine->registerAspect( m_inputAspect );
  m_aspectEngine->registerAspect( m_logicAspect );

  m_defaultCamera->setParent( m_root );
  m_inputSettings->setEventSource( this );

  const QgsSettings setting;
  mEngine = new QgsWindow3DEngine( this );

  connect( mEngine, &QgsAbstract3DEngine::imageCaptured, this, [this]( const QImage &image ) {
    if ( image.save( mCaptureFileName, mCaptureFileFormat.toLocal8Bit().data() ) )
    {
      emit savedAsImage( mCaptureFileName );
    }
  } );

  setCursor( Qt::OpenHandCursor );

  // This is needed to handle the mouse events
  installEventFilter( this );
}

Qgs3DMapCanvas::~Qgs3DMapCanvas()
{
  if ( mMapTool )
    delete mMapTool;
  // make sure the scene is deleted while map settings object is still alive
  mScene->deleteLater();
  mScene = nullptr;
  mMapSettings->deleteLater();
  mMapSettings = nullptr;
}

void Qgs3DMapCanvas::setRootEntity( Qt3DCore::QEntity *root )
{
  if ( m_userRoot != root )
  {
    if ( m_userRoot )
      m_userRoot->setParent( static_cast<Qt3DCore::QNode *>( nullptr ) );
    if ( root )
      root->setParent( m_root );
    m_userRoot = root;
  }
}

void Qgs3DMapCanvas::setActiveFrameGraph( Qt3DRender::QFrameGraphNode *activeFrameGraph )
{
  m_renderSettings->setActiveFrameGraph( activeFrameGraph );
}

Qt3DRender::QFrameGraphNode *Qgs3DMapCanvas::activeFrameGraph() const
{
  return m_renderSettings->activeFrameGraph();
}

Qt3DRender::QCamera *Qgs3DMapCanvas::camera() const
{
  return m_defaultCamera;
}

Qt3DRender::QRenderSettings *Qgs3DMapCanvas::renderSettings() const
{
  return m_renderSettings;
}

void Qgs3DMapCanvas::showEvent( QShowEvent *e )
{
  if ( !m_initialized )
  {
    m_root->addComponent( m_renderSettings );
    m_root->addComponent( m_inputSettings );
    m_aspectEngine->setRootEntity( Qt3DCore::QEntityPtr( m_root ) );

    m_initialized = true;
  }
  QWindow::showEvent( e );
}

void Qgs3DMapCanvas::resizeEvent( QResizeEvent * )
{
  m_defaultCamera->setAspectRatio( float( width() ) / std::max( 1.f, static_cast<float>( height() ) ) );

  mEngine->setSize( size() );
}

void Qgs3DMapCanvas::setMapSettings( Qgs3DMapSettings *mapSettings )
{
  // TODO: eventually we want to get rid of this
  Q_ASSERT( !mMapSettings );
  Q_ASSERT( !mScene );

  Qgs3DMapScene *newScene = new Qgs3DMapScene( *mapSettings, mEngine );

  mEngine->setSize( size() );
  mEngine->setRootEntity( newScene );

  if ( mScene )
  {
    mScene->deleteLater();
  }
  mScene = newScene;
  connect( mScene, &Qgs3DMapScene::fpsCountChanged, this, &Qgs3DMapCanvas::fpsCountChanged );
  connect( mScene, &Qgs3DMapScene::fpsCounterEnabledChanged, this, &Qgs3DMapCanvas::fpsCounterEnabledChanged );
  connect( mScene, &Qgs3DMapScene::viewed2DExtentFrom3DChanged, this, &Qgs3DMapCanvas::viewed2DExtentFrom3DChanged );

  mHighlightsHandler.reset( new Qgs3DHighlightFeatureHandler( mScene ) );

  delete mMapSettings;
  mMapSettings = mapSettings;

  resetView();

  connect( cameraController(), &QgsCameraController::setCursorPosition, this, [this]( QPoint point ) { QCursor::setPos( mapToGlobal( point ) ); } );
  connect( cameraController(), &QgsCameraController::cameraMovementSpeedChanged, mMapSettings, &Qgs3DMapSettings::setCameraMovementSpeed );
  connect( cameraController(), &QgsCameraController::cameraMovementSpeedChanged, this, &Qgs3DMapCanvas::cameraNavigationSpeedChanged );
  connect( cameraController(), &QgsCameraController::navigationModeChanged, this, &Qgs3DMapCanvas::onNavigationModeChanged );
  connect( cameraController(), &QgsCameraController::requestDepthBufferCapture, this, &Qgs3DMapCanvas::captureDepthBuffer );

  connect( mEngine, &QgsAbstract3DEngine::depthBufferCaptured, cameraController(), &QgsCameraController::depthBufferCaptured );

  emit mapSettingsChanged();
}

QgsCameraController *Qgs3DMapCanvas::cameraController()
{
  return mScene ? mScene->cameraController() : nullptr;
}

QgsRayCastResult Qgs3DMapCanvas::castRay( const QPoint &screenPoint, QgsRayCastContext context )
{
  const QgsRay3D ray = Qgs3DUtils::rayFromScreenPoint( screenPoint, size(), camera() );
  if ( context.maximumDistance() < 0 )
    context.setMaximumDistance( camera()->farPlane() );
  const QgsRayCastResult res = Qgs3DUtils::castRay( mScene, ray, context );
  return res;
}

void Qgs3DMapCanvas::setCrossSection( const QgsCrossSection &crossSection )
{
  mCrossSection = crossSection;

  if ( !mScene )
    return;

  if ( !mCrossSection.isValid() )
  {
    mScene->disableClipping();
    emit crossSectionEnabledChanged( false );
    return;
  }

  const QgsPoint startPoint = mCrossSection.startPoint();
  const QgsPoint endPoint = mCrossSection.endPoint();
  const double width = mCrossSection.halfWidth();

  const QgsVector3D startVec { startPoint.x(), startPoint.y(), 0 };
  const QgsVector3D endVec { endPoint.x(), endPoint.y(), 0 };
  const QList<QVector4D> clippingPlanes = Qgs3DUtils::lineSegmentToClippingPlanes( startVec, endVec, width, mMapSettings->origin() );

  mScene->enableClipping( clippingPlanes );
  emit crossSectionEnabledChanged( true );
}


bool Qgs3DMapCanvas::crossSectionEnabled() const
{
  return mScene ? !mScene->clipPlaneEquations().isEmpty() : false;
}

void Qgs3DMapCanvas::resetView()
{
  if ( !mScene )
    return;

  mScene->viewZoomFull();
}

void Qgs3DMapCanvas::setViewFromTop( const QgsPointXY &center, float distance, float rotation )
{
  if ( !mScene )
    return;

  const float worldX = center.x() - mMapSettings->origin().x();
  const float worldY = center.y() - mMapSettings->origin().y();
  mScene->cameraController()->setViewFromTop( worldX, worldY, distance, rotation );
}

void Qgs3DMapCanvas::saveAsImage( const QString &fileName, const QString &fileFormat )
{
  if ( !mScene || fileName.isEmpty() )
    return;

  mCaptureFileName = fileName;
  mCaptureFileFormat = fileFormat;
  // Setup a frame action that is used to wait until next frame
  Qt3DLogic::QFrameAction *screenCaptureFrameAction = new Qt3DLogic::QFrameAction;
  mScene->addComponent( screenCaptureFrameAction );
  // Wait to have the render capture enabled in the next frame
  connect( screenCaptureFrameAction, &Qt3DLogic::QFrameAction::triggered, this, [this, screenCaptureFrameAction]( float ) {
    mEngine->requestCaptureImage();
    mScene->removeComponent( screenCaptureFrameAction );
    screenCaptureFrameAction->deleteLater();
  } );
}

void Qgs3DMapCanvas::captureDepthBuffer()
{
  if ( !mScene )
    return;

  // Setup a frame action that is used to wait until next frame
  Qt3DLogic::QFrameAction *screenCaptureFrameAction = new Qt3DLogic::QFrameAction;
  mScene->addComponent( screenCaptureFrameAction );
  // Wait to have the render capture enabled in the next frame
  connect( screenCaptureFrameAction, &Qt3DLogic::QFrameAction::triggered, this, [this, screenCaptureFrameAction]( float ) {
    mEngine->requestDepthBufferCapture();
    mScene->removeComponent( screenCaptureFrameAction );
    screenCaptureFrameAction->deleteLater();
  } );
}

void Qgs3DMapCanvas::setMapTool( Qgs3DMapTool *tool )
{
  if ( tool == mMapTool )
    return;

  // map tools need the scene
  if ( tool && !mScene )
    return;

  // deactivate existing tool
  Qgs3DMapTool *oldTool = mMapTool;
  if ( oldTool )
    oldTool->deactivate();

  // set new map tool and activate it
  mMapTool = tool;
  emit mapToolSet( mMapTool, oldTool );
  if ( mMapTool )
  {
    mMapTool->activate();
    setCursor( mMapTool->cursor() );
  }
  else
  {
    // no map tool: switch back to camera control
    if ( mScene )
      mScene->cameraController()->setEnabled( true );
    setCursor( Qt::OpenHandCursor );
  }
}

void Qgs3DMapCanvas::unsetMapTool( Qgs3DMapTool *tool )
{
  if ( mMapTool && mMapTool == tool )
  {
    setMapTool( nullptr );
  }
}

bool Qgs3DMapCanvas::eventFilter( QObject *watched, QEvent *event )
{
  if ( watched == this )
  {
    return canvasEventFilter( event );
  }
  else
  {
    return containerEventFilter( event );
  }
}

bool Qgs3DMapCanvas::canvasEventFilter( QEvent *event )
{
  if ( mScene && mScene->get3DAxis() && mScene->get3DAxis()->handleEvent( event ) )
  {
    event->accept();
    return true;
  }

  if ( event->type() == QEvent::Wheel )
  {
    QWheelEvent *wheelEvent = static_cast<QWheelEvent *>( event );
    if ( ( wheelEvent->modifiers() & Qt::AltModifier ) && crossSectionEnabled() )
    {
      handleCrossSectionWheelNudge( wheelEvent );
      return true;
    }
  }

  if ( !mMapTool )
    return false;

  switch ( event->type() )
  {
    case QEvent::MouseButtonPress:
      mMapTool->mousePressEvent( static_cast<QMouseEvent *>( event ) );
      break;
    case QEvent::MouseButtonRelease:
      mMapTool->mouseReleaseEvent( static_cast<QMouseEvent *>( event ) );
      break;
    case QEvent::MouseMove:
      mMapTool->mouseMoveEvent( static_cast<QMouseEvent *>( event ) );
      break;
    case QEvent::Wheel:
      mMapTool->mouseWheelEvent( static_cast<QWheelEvent *>( event ) );
      break;
    default:
      break;
  }
  return false;
}

void Qgs3DMapCanvas::handleCrossSectionWheelNudge( QWheelEvent *event )
{
  event->accept();

  if ( !mCrossSection.isValid() )
    return;

  const QPoint angleDelta = event->angleDelta();
  // alt modifier turns this into a horizontal scroll, so we check if y is 0 and use x
  // it is possible this is different across OSes, so we check for both
  const int delta = angleDelta.y() ? angleDelta.y() : angleDelta.x();
  if ( delta == 0 )
    return;

  const double steps = static_cast<double>( delta ) / 120.0;
  const double smoothness = ( event->modifiers() & Qt::ControlModifier ) ? 0.01 : 0.1;
  const double distance = steps * smoothness * mCrossSection.halfWidth() * 2;

  const QgsVector leftVector = QgsVector( mCrossSection.endPoint() - mCrossSection.startPoint() ).normalized().perpVector();
  const QVector3D viewVector = camera()->viewVector();
  const double dot = leftVector.x() * viewVector.x() + leftVector.y() * viewVector.y();

  // positive distance moves to the left, flip it when the camera looks towards the right side
  emit crossSectionNudgeRequested( dot >= 0 ? distance : -distance );
}

bool Qgs3DMapCanvas::containerEventFilter( QEvent *event )
{
  // ShortcutOverride is sent if the pressed key is "claimed" by a shortcut,
  // but we are given a chance to handle it anyway. We need to basically treat
  // it as if it were a KeyPress.
  if ( event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease || event->type() == QEvent::ShortcutOverride )
  {
    QKeyEvent *keyEvent = static_cast<QKeyEvent *>( event );

    // if the camera controller or the map tool will handle a key event, don't allow it to propagate
    // outside of the 3d window or it may be grabbed by a parent window level shortcut
    // and accordingly never be received by them
    if ( ( event->type() == QEvent::ShortcutOverride && mMapTool && mMapTool->shortcutEvent( keyEvent ) ) || ( cameraController() && cameraController()->keyboardEventFilter( keyEvent ) ) )
    {
      event->accept();
      return true;
    }
  }

  if ( !mMapTool )
    return false;

  switch ( event->type() )
  {
    case QEvent::KeyPress:
      mMapTool->keyPressEvent( static_cast<QKeyEvent *>( event ) );
      break;
    case QEvent::KeyRelease:
      mMapTool->keyReleaseEvent( static_cast<QKeyEvent *>( event ) );
      break;
    default:
      break;
  }
  return false;
}

void Qgs3DMapCanvas::setTemporalController( QgsTemporalController *temporalController )
{
  if ( mTemporalController )
    disconnect( mTemporalController, &QgsTemporalController::updateTemporalRange, this, &Qgs3DMapCanvas::updateTemporalRange );

  mTemporalController = temporalController;
  connect( mTemporalController, &QgsTemporalController::updateTemporalRange, this, &Qgs3DMapCanvas::updateTemporalRange );
}

void Qgs3DMapCanvas::updateTemporalRange( const QgsDateTimeRange &temporalrange )
{
  if ( !mScene )
    return;

  mMapSettings->setTemporalRange( temporalrange );
  mScene->updateTemporal();
}

void Qgs3DMapCanvas::onNavigationModeChanged( Qgis::NavigationMode mode )
{
  mMapSettings->setCameraNavigationMode( mode );
}

void Qgs3DMapCanvas::setViewFrom2DExtent( const QgsRectangle &extent )
{
  if ( !mScene )
    return;

  mScene->setViewFrom2DExtent( extent );
}

QVector<QgsPointXY> Qgs3DMapCanvas::viewFrustum2DExtent()
{
  return mScene ? mScene->viewFrustum2DExtent() : QVector<QgsPointXY>();
}

void Qgs3DMapCanvas::highlightFeature( const QgsFeature &feature, QgsMapLayer *layer )
{
  mHighlightsHandler->highlightFeature( feature, layer );
}

void Qgs3DMapCanvas::clearHighlights()
{
  mHighlightsHandler->clearHighlights();
}
