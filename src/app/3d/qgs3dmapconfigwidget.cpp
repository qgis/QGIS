/***************************************************************************
  qgs3dmapconfigwidget.cpp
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

#include "qgs3dmapconfigwidget.h"

#include "qgs3dmapcanvas.h"
#include "qgs3dmapcanvaswidget.h"
#include "qgs3dmapsettings.h"
#include "qgs3dutils.h"
#include "qgsabstractterrainsettings.h"
#include "qgsambientocclusionsettingswidget.h"
#include "qgsbloomsettings.h"
#include "qgscolorbutton.h"
#include "qgsdemterrainsettings.h"
#include "qgsfixedgradientbackgroundsettings.h"
#include "qgsflatterrainsettings.h"
#include "qgsguiutils.h"
#include "qgsmapcanvas.h"
#include "qgsmesh3dsymbolwidget.h"
#include "qgsmeshlayer.h"
#include "qgsmeshterrainsettings.h"
#include "qgsonlinedemterrainsettings.h"
#include "qgsproject.h"
#include "qgsquantizedmeshterrainsettings.h"
#include "qgsrasterlayer.h"
#include "qgssettings.h"
#include "qgsshadowrenderingsettingswidget.h"
#include "qgsskyboxrenderingsettingswidget.h"
#include "qgsskyboxsettings.h"
#include "qgsstackedwidget.h"
#include "qgsterraingenerator.h"
#include "qgstiledscenelayer.h"

#include <QString>

#include "moc_qgs3dmapconfigwidget.cpp"

using namespace Qt::StringLiterals;

Qgs3DMapConfigWidget::Qgs3DMapConfigWidget( Qgs3DMapSettings *map, QgsMapCanvas *mainCanvas, Qgs3DMapCanvas *mapCanvas3D, QWidget *parent )
  : QWidget( parent )
  , mMap( map )
  , mMainCanvas( mainCanvas )
{
  Q_UNUSED( mapCanvas3D )
  setupUi( this );

  Q_ASSERT( map );

  const QgsSettings settings;

  const int iconSize = QgsGuiUtils::scaleIconSize( 20 );
  m3DOptionsListWidget->setIconSize( QSize( iconSize, iconSize ) );

  mCameraNavigationModeCombo->addItem( tr( "Terrain Based" ), QVariant::fromValue( mMap->sceneMode() == Qgis::SceneMode::Globe ? Qgis::NavigationMode::GlobeTerrainBased : Qgis::NavigationMode::TerrainBased ) );
  mCameraNavigationModeCombo->addItem( tr( "Walk Mode (First Person)" ), QVariant::fromValue( Qgis::NavigationMode::Walk ) );
  if ( mMap->sceneMode() == Qgis::SceneMode::Local )
    mCameraNavigationModeCombo->addItem( tr( "Orbit" ), QVariant::fromValue( Qgis::NavigationMode::Orbit ) );

  mComboToneMapping->addItem( tr( "Clamp HDR to SDR" ), QVariant::fromValue( Qgis::ToneMappingMethod::Clamp ) );
  mComboToneMapping->addItem( tr( "ACES (Film Look)" ), QVariant::fromValue( Qgis::ToneMappingMethod::Aces ) );
  mSpinExposure->setClearValue( 0 );

  // get rid of annoying outer focus rect on Mac
  m3DOptionsListWidget->setAttribute( Qt::WA_MacShowFocusRect, false );
  int tabIndex = settings.value( u"Windows/3DMapConfig/Tab"_s, 0 ).toInt();

  m3DOptionsListWidget->setCurrentRow( tabIndex );
  connect( m3DOptionsListWidget, &QListWidget::currentRowChanged, this, [this]( int index ) { m3DOptionsStackedWidget->setCurrentIndex( index ); } );
  m3DOptionsStackedWidget->setCurrentIndex( m3DOptionsListWidget->currentRow() );

  if ( !settings.contains( u"Windows/3DMapConfig/OptionsSplitState"_s ) )
  {
    // set left list widget width on initial showing
    QList<int> splitsizes;
    splitsizes << 115;
    m3DOptionsSplitter->setSizes( splitsizes );
  }
  m3DOptionsSplitter->restoreState( settings.value( u"Windows/3DMapConfig/OptionsSplitState"_s ).toByteArray() );

  mMeshSymbolWidget = new QgsMesh3DSymbolWidget( nullptr, groupMeshTerrainShading );
  mMeshSymbolWidget->configureForTerrain();

  cboCameraProjectionType->addItem( tr( "Perspective Projection" ), QVariant::fromValue( Qgis::Map3DProjectionType::Perspective ) );
  cboCameraProjectionType->addItem( tr( "Orthogonal Projection" ), QVariant::fromValue( Qgis::Map3DProjectionType::Orthographic ) );
  connect( cboCameraProjectionType, static_cast<void ( QComboBox::* )( int )>( &QComboBox::currentIndexChanged ), this, [this]() {
    spinCameraFieldOfView->setEnabled( cboCameraProjectionType->currentIndex() == cboCameraProjectionType->findData( QVariant::fromValue( Qgis::Map3DProjectionType::Perspective ) ) );
  } );

  mCameraMovementSpeed->setClearValue( 4 );
  spinCameraFieldOfView->setClearValue( 45.0 );
  spinTerrainScale->setClearValue( 1.0 );
  spinTerrainResolution->setClearValue( 16 );
  spinTerrainSkirtHeight->setClearValue( 10 );
  spinMapResolution->setClearValue( 512 );
  spinScreenError->setClearValue( 3 );
  spinGroundError->setClearValue( 1 );
  terrainElevationOffsetSpinBox->setClearValue( 0.0 );
  terrainElevationOffsetSpinBox->setEnabled( map->sceneMode() == Qgis::SceneMode::Local );
  edlStrengthSpinBox->setClearValue( 1000 );
  edlDistanceSpinBox->setClearValue( 1 );
  mSpinBloomIntensity->setClearValue( 0.05 );
  mSpinBloomRadius->setClearValue( 5 );

  cboTerrainLayer->setAllowEmptyLayer( true );
  cboTerrainLayer->setFilters( Qgis::LayerFilter::RasterLayer );

  cboTerrainType->addItem( tr( "Flat Terrain" ), QgsTerrainGenerator::Flat );
  if ( map->sceneMode() == Qgis::SceneMode::Local )
  {
    cboTerrainType->addItem( tr( "DEM (Raster Layer)" ), QgsTerrainGenerator::Dem );
    cboTerrainType->addItem( tr( "Online" ), QgsTerrainGenerator::Online );
    cboTerrainType->addItem( tr( "Mesh" ), QgsTerrainGenerator::Mesh );
    cboTerrainType->addItem( tr( "Quantized Mesh" ), QgsTerrainGenerator::QuantizedMesh );
  }

  groupTerrain->setChecked( mMap->terrainRenderingEnabled() );

  const QgsAbstractTerrainSettings *terrainSettings = mMap->terrainSettings();
  if ( terrainSettings )
  {
    // common properties
    terrainElevationOffsetSpinBox->setValue( terrainSettings->elevationOffset() );
    spinTerrainScale->setValue( terrainSettings->verticalScale() );
    spinMapResolution->setValue( terrainSettings->mapTileResolution() );
    spinScreenError->setValue( terrainSettings->maximumScreenError() );
    spinGroundError->setValue( terrainSettings->maximumGroundError() );
  }

  if ( terrainSettings && terrainSettings->type() == "dem"_L1 )
  {
    cboTerrainType->setCurrentIndex( cboTerrainType->findData( QgsTerrainGenerator::Dem ) );
    const QgsDemTerrainSettings *demTerrainSettings = qgis::down_cast<const QgsDemTerrainSettings *>( terrainSettings );
    spinTerrainResolution->setValue( demTerrainSettings->resolution() );
    spinTerrainSkirtHeight->setValue( demTerrainSettings->skirtHeight() );
    cboTerrainLayer->setFilters( Qgis::LayerFilter::RasterLayer );
    cboTerrainLayer->setLayer( demTerrainSettings->layer() );
  }
  else if ( terrainSettings && terrainSettings->type() == "online"_L1 )
  {
    cboTerrainType->setCurrentIndex( cboTerrainType->findData( QgsTerrainGenerator::Online ) );
    const QgsOnlineDemTerrainSettings *demTerrainSettings = qgis::down_cast<const QgsOnlineDemTerrainSettings *>( terrainSettings );
    spinTerrainResolution->setValue( demTerrainSettings->resolution() );
    spinTerrainSkirtHeight->setValue( demTerrainSettings->skirtHeight() );
  }
  else if ( terrainSettings && terrainSettings->type() == "mesh"_L1 )
  {
    cboTerrainType->setCurrentIndex( cboTerrainType->findData( QgsTerrainGenerator::Mesh ) );
    const QgsMeshTerrainSettings *meshTerrainSettings = qgis::down_cast<const QgsMeshTerrainSettings *>( terrainSettings );
    cboTerrainLayer->setFilters( Qgis::LayerFilter::MeshLayer );
    cboTerrainLayer->setLayer( meshTerrainSettings->layer() );
    mMeshSymbolWidget->setLayer( meshTerrainSettings->layer(), false );
    mMeshSymbolWidget->setSymbol( meshTerrainSettings->symbol() );
    spinTerrainScale->setValue( meshTerrainSettings->symbol()->verticalScale() );
  }
  else if ( terrainSettings && terrainSettings->type() == "quantizedmesh"_L1 )
  {
    cboTerrainType->setCurrentIndex( cboTerrainType->findData( QgsTerrainGenerator::QuantizedMesh ) );
    const QgsQuantizedMeshTerrainSettings *quantizedMeshTerrainSettings = qgis::down_cast<const QgsQuantizedMeshTerrainSettings *>( terrainSettings );
    cboTerrainLayer->setFilters( Qgis::LayerFilter::TiledSceneLayer );
    cboTerrainLayer->setLayer( quantizedMeshTerrainSettings->layer() );
  }
  else if ( terrainSettings && terrainSettings->type() == "flat"_L1 )
  {
    cboTerrainType->setCurrentIndex( cboTerrainType->findData( QgsTerrainGenerator::Flat ) );
    cboTerrainLayer->setLayer( nullptr );
    spinTerrainResolution->setValue( 16 );
    spinTerrainSkirtHeight->setValue( 10 );
  }

  spinCameraFieldOfView->setValue( mMap->fieldOfView() );
  cboCameraProjectionType->setCurrentIndex( cboCameraProjectionType->findData( QVariant::fromValue( mMap->projectionType() ) ) );
  mCameraNavigationModeCombo->setCurrentIndex( mCameraNavigationModeCombo->findData( QVariant::fromValue( mMap->cameraNavigationMode() ) ) );
  mCameraMovementSpeed->setValue( mMap->cameraMovementSpeed() );

  chkShowLabels->setChecked( mMap->showLabels() );
  mFpsCounterCheckBox->setChecked( mMap->debugFlags().testFlag( Qgis::Map3DDebugFlag::ShowFPS ) );
  chkShowDebugPanel->setChecked( mMap->debugFlags().testFlag( Qgis::Map3DDebugFlag::ShowDebugPanel ) );

  groupTerrainShading->setChecked( mMap->isTerrainShadingEnabled() );
  widgetTerrainMaterial->setTechnique( Qgis::MaterialRenderingTechnique::TrianglesWithFixedTexture );
  QgsPhongMaterialSettings terrainShadingMaterial = mMap->terrainShadingMaterial();
  widgetTerrainMaterial->setSettings( &terrainShadingMaterial, nullptr );

  widgetLights->setLights( mMap->lightSources() );
  widgetLights->setPointLightCrs( mMap->crs() );
  widgetLights->setMapExtent( mMap->extent() );

  connect( cboTerrainType, static_cast<void ( QComboBox::* )( int )>( &QComboBox::currentIndexChanged ), this, &Qgs3DMapConfigWidget::onTerrainTypeChanged );
  connect( cboTerrainLayer, static_cast<void ( QComboBox::* )( int )>( &QgsMapLayerComboBox::currentIndexChanged ), this, &Qgs3DMapConfigWidget::onTerrainLayerChanged );
  connect( spinMapResolution, static_cast<void ( QSpinBox::* )( int )>( &QSpinBox::valueChanged ), this, &Qgs3DMapConfigWidget::updateMaxZoomLevel );
  connect( spinGroundError, static_cast<void ( QDoubleSpinBox::* )( double )>( &QDoubleSpinBox::valueChanged ), this, &Qgs3DMapConfigWidget::updateMaxZoomLevel );

  groupMeshTerrainShading->layout()->addWidget( mMeshSymbolWidget );

  // ==================
  // Background (gradient / skybox)
  comboBox->addItem( tr( "Gradient" ) );
  comboBox->addItem( tr( "Skybox" ) );
  connect( comboBox, static_cast<void ( QComboBox::* )( int )>( &QComboBox::currentIndexChanged ), stackedWidget, &QStackedWidget::setCurrentIndex );
  stackedWidget->setSizeMode( QgsStackedWidget::SizeMode::CurrentPageOnly );

  const QgsAbstract3DMapBackgroundSettings *bgSettings = mMap->backgroundSettings();
  const QgsFixedGradientBackgroundSettings *gradientSettings = dynamic_cast<const QgsFixedGradientBackgroundSettings *>( bgSettings );
  const QgsSkyboxSettings *skyboxSettings = dynamic_cast<const QgsSkyboxSettings *>( bgSettings );

  mBtnGradientTopColor->setColor( gradientSettings ? gradientSettings->topColor() : QColor( 0, 128, 255 ) );
  mBtnGradientBottomColor->setColor( gradientSettings ? gradientSettings->bottomColor() : Qt::black );

  mSkyboxSettingsWidget = new QgsSkyboxRenderingSettingsWidget( this );
  mSkyboxSettingsWidget->setSkyboxSettings( skyboxSettings ? *skyboxSettings : QgsSkyboxSettings() );
  pageSkybox->layout()->addWidget( mSkyboxSettingsWidget );

  groupBoxBackground->setChecked( bgSettings ? true : false );
  comboBox->setCurrentIndex( skyboxSettings ? 1 : 0 );

  // ==================
  // Page: Shadows
  mShadowSettingsWidget = new QgsShadowRenderingSettingsWidget( this );
  mShadowSettingsWidget->setLightSourceModel( widgetLights->lightSourceModel() );
  mShadowSettingsWidget->setShadowSettings( map->shadowSettings() );
  groupShadowRendering->layout()->addWidget( mShadowSettingsWidget );

  connect( widgetLights, &QgsLightsWidget::lightsAdded, this, &Qgs3DMapConfigWidget::validate );
  connect( widgetLights, &QgsLightsWidget::lightsRemoved, this, &Qgs3DMapConfigWidget::validate );
  widgetLights->setSceneMode( mMap->sceneMode() );

  groupShadowRendering->setChecked( map->shadowSettings().renderShadows() );

  // ==================
  // Page: 3D axis
  mCbo3dAxisType->addItem( tr( "Coordinate Reference System" ), static_cast<int>( Qgs3DAxisSettings::Mode::Crs ) );
  mCbo3dAxisType->addItem( tr( "Cube" ), static_cast<int>( Qgs3DAxisSettings::Mode::Cube ) );

  mCbo3dAxisHorizPos->addItem( tr( "Left" ), static_cast<int>( Qt::AnchorPoint::AnchorLeft ) );
  mCbo3dAxisHorizPos->addItem( tr( "Center" ), static_cast<int>( Qt::AnchorPoint::AnchorHorizontalCenter ) );
  mCbo3dAxisHorizPos->addItem( tr( "Right" ), static_cast<int>( Qt::AnchorPoint::AnchorRight ) );

  mCbo3dAxisVertPos->addItem( tr( "Top" ), static_cast<int>( Qt::AnchorPoint::AnchorTop ) );
  mCbo3dAxisVertPos->addItem( tr( "Middle" ), static_cast<int>( Qt::AnchorPoint::AnchorVerticalCenter ) );
  mCbo3dAxisVertPos->addItem( tr( "Bottom" ), static_cast<int>( Qt::AnchorPoint::AnchorBottom ) );

  init3DAxisPage();

  // ==================
  // Page: 2D/3D canvas sync
  mSync2DTo3DCheckbox->setChecked( map->viewSyncMode().testFlag( Qgis::ViewSyncModeFlag::Sync2DTo3D ) );
  mSync3DTo2DCheckbox->setChecked( map->viewSyncMode().testFlag( Qgis::ViewSyncModeFlag::Sync3DTo2D ) );
  mVisualizeExtentCheckBox->setChecked( map->viewFrustumVisualizationEnabled() );

  // none of the 2d/3d canvas sync options supported by globe yet
  groupBox->setVisible( map->sceneMode() == Qgis::SceneMode::Local );

  mShowMapOverlayCheckBox->setChecked( map->is2DMapOverlayEnabled() );

  // ==================
  // Page: Advanced

  // EyeDomeLight
  edlGroupBox->setChecked( map->eyeDomeLightingEnabled() );
  edlStrengthSpinBox->setValue( map->eyeDomeLightingStrength() );
  edlDistanceSpinBox->setValue( map->eyeDomeLightingDistance() );

  // Ambient occlusion
  mAmbientOcclusionSettingsWidget->setAmbientOcclusionSettings( map->ambientOcclusionSettings() );

  mBloomGroupBox->setChecked( map->bloomSettings().isEnabled() );
  mSpinBloomIntensity->setValue( map->bloomSettings().intensity() );
  // we arbitrarily scale the radius by 1000 to make the sizes look more reasonable in the UI
  mSpinBloomRadius->setValue( map->bloomSettings().radius() * 1000 );

  mComboToneMapping->setCurrentIndex( mComboToneMapping->findData( QVariant::fromValue( map->colorGradingSettings().toneMapping() ) ) );
  mSpinExposure->setValue( map->colorGradingSettings().exposureAdjustment() );

  // ==================
  // Page: General

  groupExtent->setOutputCrs( mMap->crs() );
  groupExtent->setCurrentExtent( mMap->extent(), mMap->crs() );
  groupExtent->setOutputExtentFromCurrent();
  if ( mMainCanvas )
  {
    groupExtent->setMapCanvas( mMainCanvas );
  }
  groupExtent->setVisible( map->sceneMode() == Qgis::SceneMode::Local );

  // checkbox to display the extent in the 2D Map View
  mShowExtentIn2DViewCheckbox = new QCheckBox( tr( "Show in 2D map view" ) );
  mShowExtentIn2DViewCheckbox->setChecked( map->showExtentIn2DView() );
  groupExtent->layout()->addWidget( mShowExtentIn2DViewCheckbox );

  onTerrainTypeChanged();
}

Qgs3DMapConfigWidget::~Qgs3DMapConfigWidget()
{
  QgsSettings settings;
  settings.setValue( u"Windows/3DMapConfig/OptionsSplitState"_s, m3DOptionsSplitter->saveState() );
  settings.setValue( u"Windows/3DMapConfig/Tab"_s, m3DOptionsListWidget->currentRow() );
}

void Qgs3DMapConfigWidget::apply()
{
  if ( mMap->sceneMode() == Qgis::SceneMode::Local )
  {
    mMap->setExtent( groupExtent->outputExtent() );
    mMap->setShowExtentIn2DView( mShowExtentIn2DViewCheckbox->isChecked() );
    mMap->setIs2DMapOverlayEnabled( mShowMapOverlayCheckBox->isChecked() );
  }

  const QgsTerrainGenerator::Type terrainType = static_cast<QgsTerrainGenerator::Type>( cboTerrainType->currentData().toInt() );

  mMap->setTerrainRenderingEnabled( groupTerrain->isChecked() );
  std::unique_ptr<QgsAbstractTerrainSettings> terrainSettings;
  switch ( terrainType )
  {
    case QgsTerrainGenerator::Flat:
    {
      terrainSettings = std::make_unique<QgsFlatTerrainSettings>();
      break;
    }

    case QgsTerrainGenerator::Dem:
    {
      auto demTerrainSettings = std::make_unique<QgsDemTerrainSettings>();
      demTerrainSettings->setLayer( qobject_cast<QgsRasterLayer *>( cboTerrainLayer->currentLayer() ) );
      demTerrainSettings->setResolution( spinTerrainResolution->value() );
      demTerrainSettings->setSkirtHeight( spinTerrainSkirtHeight->value() );
      terrainSettings = std::move( demTerrainSettings );
      break;
    }

    case QgsTerrainGenerator::Online:
    {
      auto onlineTerrainSettings = std::make_unique<QgsOnlineDemTerrainSettings>();
      onlineTerrainSettings->setResolution( spinTerrainResolution->value() );
      onlineTerrainSettings->setSkirtHeight( spinTerrainSkirtHeight->value() );
      terrainSettings = std::move( onlineTerrainSettings );
      break;
    }

    case QgsTerrainGenerator::Mesh:
    {
      auto meshTerrainSettings = std::make_unique<QgsMeshTerrainSettings>();
      meshTerrainSettings->setLayer( qobject_cast<QgsMeshLayer *>( cboTerrainLayer->currentLayer() ) );

      std::unique_ptr<QgsMesh3DSymbol> symbol = mMeshSymbolWidget->symbol();
      symbol->setVerticalScale( spinTerrainScale->value() );
      meshTerrainSettings->setSymbol( symbol.release() );

      terrainSettings = std::move( meshTerrainSettings );
      break;
    }

    case QgsTerrainGenerator::QuantizedMesh:
    {
      auto meshTerrainSettings = std::make_unique<QgsQuantizedMeshTerrainSettings>();
      meshTerrainSettings->setLayer( qobject_cast<QgsTiledSceneLayer *>( cboTerrainLayer->currentLayer() ) );

      terrainSettings = std::move( meshTerrainSettings );
      break;
    }
  }

  if ( terrainSettings )
  {
    // set common terrain settings
    terrainSettings->setVerticalScale( spinTerrainScale->value() );
    terrainSettings->setMapTileResolution( spinMapResolution->value() );
    terrainSettings->setMaximumScreenError( spinScreenError->value() );
    terrainSettings->setMaximumGroundError( spinGroundError->value() );
    terrainSettings->setElevationOffset( terrainElevationOffsetSpinBox->value() );
    mMap->setTerrainSettings( terrainSettings.release() );
  }

  mMap->setFieldOfView( spinCameraFieldOfView->value() );
  mMap->setProjectionType( cboCameraProjectionType->currentData().value<Qgis::Map3DProjectionType>() );
  mMap->setCameraNavigationMode( mCameraNavigationModeCombo->currentData().value<Qgis::NavigationMode>() );
  mMap->setCameraMovementSpeed( mCameraMovementSpeed->value() );
  mMap->setShowLabels( chkShowLabels->isChecked() );
  Qgis::Map3DDebugFlags debugFlags = mMap->debugFlags();
  debugFlags.setFlag( Qgis::Map3DDebugFlag::ShowFPS, mFpsCounterCheckBox->isChecked() );
  debugFlags.setFlag( Qgis::Map3DDebugFlag::ShowDebugPanel, chkShowDebugPanel->isChecked() );
  mMap->setDebugFlags( debugFlags );
  mMap->setTerrainShadingEnabled( groupTerrainShading->isChecked() );

  const std::unique_ptr<QgsAbstractMaterialSettings> terrainMaterial( widgetTerrainMaterial->settings() );
  if ( QgsPhongMaterialSettings *phongMaterial = dynamic_cast<QgsPhongMaterialSettings *>( terrainMaterial.get() ) )
    mMap->setTerrainShadingMaterial( *phongMaterial );

  mMap->setLightSources( widgetLights->lightSources() );

  if ( !groupBoxBackground->isChecked() )
  {
    mMap->setBackgroundSettings( nullptr ); // null disables background
  }
  else if ( comboBox->currentIndex() == 1 )
  {
    mMap->setBackgroundSettings( mSkyboxSettingsWidget->toSkyboxSettings().clone() );
  }
  else
  {
    auto gradient = std::make_unique<QgsFixedGradientBackgroundSettings>();
    gradient->setTopColor( mBtnGradientTopColor->color() );
    gradient->setBottomColor( mBtnGradientBottomColor->color() );
    mMap->setBackgroundSettings( gradient.release() );
  }

  QgsShadowSettings shadowSettings = mShadowSettingsWidget->toShadowSettings();
  shadowSettings.setRenderShadows( groupShadowRendering->isChecked() );
  mMap->setShadowSettings( shadowSettings );

  mMap->setEyeDomeLightingEnabled( edlGroupBox->isChecked() );
  mMap->setEyeDomeLightingStrength( edlStrengthSpinBox->value() );
  mMap->setEyeDomeLightingDistance( edlDistanceSpinBox->value() );

  mMap->setAmbientOcclusionSettings( mAmbientOcclusionSettingsWidget->toAmbientOcclusionSettings() );

  QgsColorGradingSettings colorSettings = mMap->colorGradingSettings();
  colorSettings.setExposureAdjustment( mSpinExposure->value() );
  colorSettings.setToneMapping( mComboToneMapping->currentData().value< Qgis::ToneMappingMethod >() );
  mMap->setColorGradingSettings( colorSettings );

  QgsBloomSettings bloomSettings = mMap->bloomSettings();
  bloomSettings.setEnabled( mBloomGroupBox->isChecked() );
  bloomSettings.setIntensity( mSpinBloomIntensity->value() );
  // we arbitrarily scale the radius by 1000 to make the sizes look more reasonable in the UI
  bloomSettings.setRadius( mSpinBloomRadius->value() / 1000.0 );
  mMap->setBloomSettings( bloomSettings );

  Qgis::ViewSyncModeFlags viewSyncMode;
  viewSyncMode.setFlag( Qgis::ViewSyncModeFlag::Sync2DTo3D, mSync2DTo3DCheckbox->isChecked() );
  viewSyncMode.setFlag( Qgis::ViewSyncModeFlag::Sync3DTo2D, mSync3DTo2DCheckbox->isChecked() );
  mMap->setViewSyncMode( viewSyncMode );
  mMap->setViewFrustumVisualizationEnabled( mVisualizeExtentCheckBox->isChecked() );

  mMap->setIs2DMapOverlayEnabled( mShowMapOverlayCheckBox->isChecked() );
}

void Qgs3DMapConfigWidget::onTerrainTypeChanged()
{
  const QgsTerrainGenerator::Type genType = static_cast<QgsTerrainGenerator::Type>( cboTerrainType->currentData().toInt() );

  labelTerrainResolution->setVisible( !( genType == QgsTerrainGenerator::Flat || genType == QgsTerrainGenerator::Mesh || genType == QgsTerrainGenerator::QuantizedMesh ) );
  spinTerrainResolution->setVisible( !( genType == QgsTerrainGenerator::Flat || genType == QgsTerrainGenerator::Mesh || genType == QgsTerrainGenerator::QuantizedMesh ) );
  labelTerrainScale->setVisible( !( genType == QgsTerrainGenerator::Flat || genType == QgsTerrainGenerator::QuantizedMesh ) );
  spinTerrainScale->setVisible( !( genType == QgsTerrainGenerator::Flat || genType == QgsTerrainGenerator::QuantizedMesh ) );
  terrainElevationOffsetSpinBox->setVisible( genType != QgsTerrainGenerator::QuantizedMesh );
  labelterrainElevationOffset->setVisible( genType != QgsTerrainGenerator::QuantizedMesh );
  labelTerrainSkirtHeight->setVisible( !( genType == QgsTerrainGenerator::Flat || genType == QgsTerrainGenerator::Mesh || genType == QgsTerrainGenerator::QuantizedMesh ) );
  spinTerrainSkirtHeight->setVisible( !( genType == QgsTerrainGenerator::Flat || genType == QgsTerrainGenerator::Mesh || genType == QgsTerrainGenerator::QuantizedMesh ) );
  labelTerrainLayer->setVisible( genType == QgsTerrainGenerator::Dem || genType == QgsTerrainGenerator::Mesh || genType == QgsTerrainGenerator::QuantizedMesh );
  cboTerrainLayer->setVisible( genType == QgsTerrainGenerator::Dem || genType == QgsTerrainGenerator::Mesh || genType == QgsTerrainGenerator::QuantizedMesh );
  groupMeshTerrainShading->setVisible( genType == QgsTerrainGenerator::Mesh );
  groupTerrainShading->setVisible( mMap->sceneMode() == Qgis::SceneMode::Local && genType != QgsTerrainGenerator::Mesh );

  QgsMapLayer *oldTerrainLayer = cboTerrainLayer->currentLayer();
  if ( cboTerrainType->currentData() == QgsTerrainGenerator::Dem )
  {
    cboTerrainLayer->setFilters( Qgis::LayerFilter::RasterLayer );
  }
  else if ( cboTerrainType->currentData() == QgsTerrainGenerator::Mesh )
  {
    cboTerrainLayer->setFilters( Qgis::LayerFilter::MeshLayer );
  }
  else if ( cboTerrainType->currentData() == QgsTerrainGenerator::QuantizedMesh )
  {
    cboTerrainLayer->setFilters( Qgis::LayerFilter::TiledSceneLayer );
  }

  if ( cboTerrainLayer->currentLayer() != oldTerrainLayer )
    onTerrainLayerChanged();

  updateMaxZoomLevel();
  validate();
}

void Qgs3DMapConfigWidget::onTerrainLayerChanged()
{
  updateMaxZoomLevel();

  if ( cboTerrainType->currentData() == QgsTerrainGenerator::Mesh )
  {
    QgsMeshLayer *meshLayer = qobject_cast<QgsMeshLayer *>( cboTerrainLayer->currentLayer() );
    if ( meshLayer )
    {
      QgsMeshLayer *oldLayer = mMeshSymbolWidget->meshLayer();

      mMeshSymbolWidget->setLayer( meshLayer, false );
      if ( oldLayer != meshLayer )
        mMeshSymbolWidget->reloadColorRampShaderMinMax();
    }
  }
  validate();
}

void Qgs3DMapConfigWidget::updateMaxZoomLevel()
{
  const QgsRectangle te = groupExtent->outputExtent();

  const double tile0width = std::max( te.width(), te.height() );
  const int zoomLevel = Qgs3DUtils::maxZoomLevel( tile0width, spinMapResolution->value(), spinGroundError->value() );
  labelZoomLevels->setText( u"0 - %1"_s.arg( zoomLevel ) );
}

void Qgs3DMapConfigWidget::validate()
{
  mMessageBar->clearWidgets();

  bool valid = true;
  switch ( static_cast<QgsTerrainGenerator::Type>( cboTerrainType->currentData().toInt() ) )
  {
    case QgsTerrainGenerator::Dem:
      if ( !cboTerrainLayer->currentLayer() )
      {
        valid = false;
        mMessageBar->pushMessage( tr( "An elevation layer must be selected for a DEM terrain" ), Qgis::MessageLevel::Critical );
      }
      break;

    case QgsTerrainGenerator::Mesh:
      if ( !cboTerrainLayer->currentLayer() )
      {
        valid = false;
        mMessageBar->pushMessage( tr( "An elevation layer must be selected for a mesh terrain" ), Qgis::MessageLevel::Critical );
      }
      break;

    case QgsTerrainGenerator::QuantizedMesh:
      if ( !cboTerrainLayer->currentLayer() )
      {
        valid = false;
        mMessageBar->pushMessage( tr( "An elevation layer must be selected for a quantized mesh terrain" ), Qgis::MessageLevel::Critical );
      }
      break;

    case QgsTerrainGenerator::Online:
    case QgsTerrainGenerator::Flat:
      break;
  }

  if ( valid && widgetLights->lightSourceCount() == 0 )
  {
    mMessageBar->pushMessage( tr( "No lights exist in the scene" ), Qgis::MessageLevel::Warning );
  }

  emit isValidChanged( valid );
}

void Qgs3DMapConfigWidget::init3DAxisPage()
{
  connect( mGroupBox3dAxis, &QGroupBox::toggled, this, &Qgs3DMapConfigWidget::on3DAxisChanged );
  connect( mCbo3dAxisType, qOverload<int>( &QComboBox::currentIndexChanged ), this, &Qgs3DMapConfigWidget::on3DAxisChanged );
  connect( mCbo3dAxisHorizPos, qOverload<int>( &QComboBox::currentIndexChanged ), this, &Qgs3DMapConfigWidget::on3DAxisChanged );
  connect( mCbo3dAxisVertPos, qOverload<int>( &QComboBox::currentIndexChanged ), this, &Qgs3DMapConfigWidget::on3DAxisChanged );

  Qgs3DAxisSettings s = mMap->get3DAxisSettings();

  if ( s.mode() == Qgs3DAxisSettings::Mode::Off )
    mGroupBox3dAxis->setChecked( false );
  else
  {
    mGroupBox3dAxis->setChecked( true );
    mCbo3dAxisType->setCurrentIndex( mCbo3dAxisType->findData( static_cast<int>( s.mode() ) ) );
  }

  mCbo3dAxisHorizPos->setCurrentIndex( mCbo3dAxisHorizPos->findData( static_cast<int>( s.horizontalPosition() ) ) );
  mCbo3dAxisVertPos->setCurrentIndex( mCbo3dAxisVertPos->findData( static_cast<int>( s.verticalPosition() ) ) );
}

void Qgs3DMapConfigWidget::on3DAxisChanged()
{
  Qgs3DAxisSettings s = mMap->get3DAxisSettings();
  Qgs3DAxisSettings::Mode m;

  if ( mGroupBox3dAxis->isChecked() )
    m = static_cast<Qgs3DAxisSettings::Mode>( mCbo3dAxisType->currentData().toInt() );
  else
    m = Qgs3DAxisSettings::Mode::Off;

  if ( s.mode() != m )
  {
    s.setMode( m );
  }
  else
  {
    const Qt::AnchorPoint hPos = static_cast<Qt::AnchorPoint>( mCbo3dAxisHorizPos->currentData().toInt() );
    const Qt::AnchorPoint vPos = static_cast<Qt::AnchorPoint>( mCbo3dAxisVertPos->currentData().toInt() );

    if ( s.horizontalPosition() != hPos || s.verticalPosition() != vPos )
    {
      s.setHorizontalPosition( hPos );
      s.setVerticalPosition( vPos );
    }
  }

  mMap->set3DAxisSettings( s );
}
