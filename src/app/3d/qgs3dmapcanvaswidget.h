/***************************************************************************
  qgs3dmapcanvaswidget.h
  --------------------------------------
  Date                 : January 2022
  Copyright            : (C) 2022 by Belgacem Nedjima
  Email                : belgacem dot nedjima at gmail dot com
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef QGS3DMAPCANVASWIDGET_H
#define QGS3DMAPCANVASWIDGET_H

#include "qgis_app.h"
#include "qgsgeometry.h"
#include "qgsrectangle.h"
#include "qobjectuniqueptr.h"

#include <QComboBox>
#include <QMenu>
#include <QPointer>
#include <QToolBar>
#include <QToolButton>
#include <QWidgetAction>

#define SIP_NO_FILE

class QgsMapToolClippingPlanes;
class Qgs3DMapToolPointCloudChangeAttributePaintbrush;
class QLabel;
class QProgressBar;
class QVBoxLayout;

class Qgs3DAnimationWidget;
class Qgs3DMapCanvas;
class Qgs3DMapCanvasToolBarFactory;
class Qgs3DMapSettings;
class Qgs3DMapToolIdentify;
class Qgs3DMapToolMeasureLine;
class Qgs3DMapToolPointCloudChangeAttribute;
class Qgs3DNavigationWidget;
class Qgs3DDebugWidget;
class QgsMapLayer;
class QgsMapTool;
class QgsMapToolExtent;
class QgsMapCanvas;
class QgsDockableWidgetHelper;
class QgsMessageBar;
class QgsRubberBand;
class QgsRubberBand3D;
class QgsDoubleSpinBox;
class Qgs3DMapClippingToleranceWidgetSettingsAction;
class Qgs3DMapPointCloudPointFilterWidgetSettingsAction;
class QCheckBox;
class QListView;
class QStandardItemModel;
class QgsSettingsEntryDouble;
class QgsSettingsEntryBool;
class QgsGeometry;
class QgsElevationProfile;
class QgsProfilePoint;

//! Helper validator for classification classes
class ClassValidator : public QValidator
{
    Q_OBJECT
  public:
    ClassValidator( QWidget *parent );
    QValidator::State validate( QString &input, int &pos ) const override;
    void fixup( QString &input ) const override;
    void setClasses( const QMap<int, QString> &classes ) { mClasses = classes; }

  private:
    QMap<int, QString> mClasses;
    QRegularExpression mRx;
};

class APP_EXPORT Qgs3DMapCanvasWidget : public QWidget
{
    Q_OBJECT

  public:
    static const QgsSettingsEntryDouble *settingClippingTolerance;
    static const QgsSettingsEntryBool *settingCrossSectionToleranceLocked;

    Qgs3DMapCanvasWidget( const QString &name, bool isDocked );
    ~Qgs3DMapCanvasWidget() override;

    //! takes ownership
    void setMapSettings( Qgs3DMapSettings *map );

    void setMainCanvas( QgsMapCanvas *canvas );

    Qgs3DMapCanvas *mapCanvas3D() { return mCanvas; }

    Qgs3DAnimationWidget *animationWidget() { return mAnimationWidget; }

    Qgs3DMapToolMeasureLine *measurementLineTool() { return mMapToolMeasureLine; }

    QgsDockableWidgetHelper *dockableWidgetHelper() { return mDockableWidgetHelper; }

    void setCanvasName( const QString &name );
    QString canvasName() const { return mCanvasName; }

    void updateUndoRedoActions( bool canUndo, bool canRedo );

    void showAnimationWidget() { mActionAnim->trigger(); }

    void updateLayerRelatedActions( QgsMapLayer *layer );

    bool eventFilter( QObject *watched, QEvent *event ) override;
    void showEvent( QShowEvent *event ) override;

    void nudgeLeft();

    void nudgeRight();

    void nudgeCurve( Qgis::BufferSide side );

    void setProfileData( QgsElevationProfile *profile, double zMin, double zMax );

    void removeProfileData( QgsElevationProfile *profile );

    void updateProfileCursorPosition( QgsElevationProfile *profile, const QgsPointXY &mapPoint, const QgsProfilePoint &profilePoint );

    /**
     * Creates a toolbar from \a factory and adds it to the 3D map view.
     * If the toolbar has already been created, nothing happens.
     *
     * \since QGIS 4.4.1
     */
    void addToolBarFromFactory( Qgs3DMapCanvasToolBarFactory *factory );

    /**
     * Removes the toolbar created from \a factory.
     * If the toolbar does not exist, nothing happens.
     *
     * \since QGIS 4.4.1
     */
    void removeToolBarFromFactory( Qgs3DMapCanvasToolBarFactory *factory );

  private slots:
    void resetView();
    void configure();
    void configureCamera();
    void saveAsImage();
    void toggleAnimations();
    void cameraControl();
    void identify();
    void measureLine();
    void changePointCloudAttributeByPaintbrush();
    void changePointCloudAttributeByPolygon();
    void changePointCloudAttributeByAboveLine();
    void changePointCloudAttributeByBelowLine();
    void exportScene();
    void toggleNavigationWidget( bool visibility );
    void toggleEditingToolbar( bool visibility );
    void toggleFpsCounter( bool visibility );
    void toggleDebugWidget( bool visibility ) const;
    void toggleDebugWidget() const;
    void setSceneExtentOn2DCanvas();
    void setSceneExtent( const QgsRectangle &extent );
    void setClippingPlanesOn2DCanvas();
    void disableCrossSection();

    void onMainCanvasLayersChanged();
    void onMainCanvasColorChanged();
    void onTotalPendingJobsCountChanged();
    void updateFpsCount( float fpsCount );
    void cameraNavigationSpeedChanged( double speed );
    void mapThemeMenuAboutToShow();
    //! Renames the active map theme called \a theme to \a newTheme
    void currentMapThemeRenamed( const QString &theme, const QString &newTheme );

    void onMainMapCanvasExtentChanged();
    void onViewed2DExtentFrom3DChanged( QVector<QgsPointXY> extent );
    void onViewFrustumVisualizationEnabledChanged();
    void onExtentChanged();
    void onGpuMemoryLimitReached();

    void onPointCloudChangeAttributeSettingsChanged();

    void onCrossSectionToolFinished();

  private:
    void updateCheckedActionsFromMapSettings( const Qgs3DMapSettings *mapSettings ) const;
    void setClippingTolerance( double tolerance );
    void lockCrossSectionTolerance( bool enabled );
    void updateClippingRubberBand();
    void updateProfileRubberBands( QgsElevationProfile *profile );
    void hideProfileRubberBands( QgsElevationProfile *profile );
    void changePointCloudAttributePointFilter();
    void updatePointCloudChangeAttributePointFilter();

    QString mCanvasName;
    Qgs3DMapCanvas *mCanvas = nullptr;
    Qgs3DAnimationWidget *mAnimationWidget = nullptr;
    QgsMapCanvas *mMainCanvas = nullptr;
    QProgressBar *mProgressPendingJobs = nullptr;
    QLabel *mLabelPendingJobs = nullptr;
    QLabel *mLabelFpsCounter = nullptr;
    QLabel *mLabelNavigationSpeed = nullptr;
    QTimer *mLabelNavSpeedHideTimeout = nullptr;
    Qgs3DMapToolIdentify *mMapToolIdentify = nullptr;
    Qgs3DMapToolMeasureLine *mMapToolMeasureLine = nullptr;
    Qgs3DMapToolPointCloudChangeAttribute *mMapToolChangeAttribute = nullptr;
    QgsGeometry mCrossSectionLine;
    QObjectUniquePtr<QgsRubberBand> mCrossSectionRubberBand;
    std::unique_ptr<QgsMapToolExtent> mMapToolExtent;
    std::unique_ptr<QgsMapToolClippingPlanes> mMapToolClippingPlanes;
    QgsMapTool *mMapToolPrevious = nullptr;
    QMenu *mExportMenu = nullptr;
    QMenu *mMapThemeMenu = nullptr;
    QMenu *mCameraMenu = nullptr;
    QMenu *mCrossSectionMenu = nullptr;
    QMenu *mEffectsMenu = nullptr;
    QMenu *mEditingToolsMenu = nullptr;
    QList<QAction *> mMapThemeMenuPresetActions;
    QAction *mActionEnableShadows = nullptr;
    QAction *mActionEnableEyeDome = nullptr;
    QAction *mActionEnableAmbientOcclusion = nullptr;
    QAction *mActionEnableBloom = nullptr;
    QAction *mActionSync2DNavTo3D = nullptr;
    QAction *mActionSync3DNavTo2D = nullptr;
    QAction *mShowFrustumPolygon = nullptr;
    QAction *mActionShow2DMapOverlay = nullptr;
    QAction *mActionOpenCameraControlsWidget = nullptr;
    QAction *mActionAnim = nullptr;
    QAction *mActionExport = nullptr;
    QAction *mActionMapThemes = nullptr;
    QAction *mActionCamera = nullptr;
    QAction *mActionCrossSection = nullptr;
    QAction *mActionEffects = nullptr;
    QAction *mActionSetSceneExtent = nullptr;
    QAction *mActionSetClippingPlanes = nullptr;
    QAction *mActionDisableClippingPlanes = nullptr;
    QAction *mActionToggleEditing = nullptr;
    QAction *mActionUndo = nullptr;
    QAction *mActionRedo = nullptr;
    QAction *mEditingToolsAction = nullptr;
    QAction *mActionNudgeLeft = nullptr;
    QAction *mActionNudgeRight = nullptr;
    QAction *mActionDynamicClipping = nullptr;
    QToolBar *mPointCloudEditingToolbar = nullptr;
    QgsDockableWidgetHelper *mDockableWidgetHelper = nullptr;
    QObjectUniquePtr<QgsRubberBand> mViewFrustumHighlight;
    QObjectUniquePtr<QgsRubberBand> mViewExtentHighlight;
    QPointer<QDialog> mConfigureDialog;
    QPointer<QDialog> mCameraControlsDialog;
    QgsMessageBar *mMessageBar = nullptr;
    bool mGpuMemoryLimitReachedReported = false;

    //! Whether OpenGL is available for rendering the 3D view
    bool mOpenGLSupported = true;
    //! Container QWidget that encapsulates 3D QWindow (or label when OpenGL is not supported)
    QWidget *mContainer = nullptr;
    //! On-Screen Navigation widget.
    Qgs3DNavigationWidget *mNavigationWidget = nullptr;
    //! On-screen Debug widget
    Qgs3DDebugWidget *mDebugWidget = nullptr;

    QToolBar *mEditingToolBar = nullptr;
    QComboBox *mCboChangeAttribute = nullptr;
    QComboBox *mCboChangeAttributeValue = nullptr;
    ClassValidator *mClassValidator = nullptr;
    QgsDoubleSpinBox *mSpinChangeAttributeValue = nullptr;
    QAction *mCboChangeAttributeValueAction = nullptr;
    QAction *mSpinChangeAttributeValueAction = nullptr;
    QMenu *mPointFilterMenu = nullptr;
    QToolButton *mPointFilterButton = nullptr;
    Qgs3DMapPointCloudPointFilterWidgetSettingsAction *mPointFilterAction = nullptr;

    Qgs3DMapClippingToleranceWidgetSettingsAction *mClippingToleranceAction = nullptr;

    QMenu *mToolbarMenu = nullptr;

    QVBoxLayout *mFactoryToolBarsLayout = nullptr;
    QHash<Qgs3DMapCanvasToolBarFactory *, QToolBar *> mFactoryToolBars;

    struct ElevationProfileData
    {
        std::unique_ptr<QgsRubberBand3D> rubberBandZMin;
        std::unique_ptr<QgsRubberBand3D> rubberBandZMax;
        std::vector<std::unique_ptr<QgsRubberBand3D>> rubberBandSideLines;
        std::unique_ptr<QgsRubberBand3D> cursorLineRubberBand;
        std::unique_ptr<QgsRubberBand3D> cursorPolygonRubberBand;
        Qgis::GeometryType geomType = Qgis::GeometryType::Line; // used for rubberBandZMin and ZMax
        double zMin = 0;
        double zMax = 0;
    };

    std::unordered_map<QgsElevationProfile *, ElevationProfileData> mElevationProfileData;
};

class Qgs3DMapClippingToleranceWidgetSettingsAction : public QWidgetAction
{
    Q_OBJECT

  public:
    Qgs3DMapClippingToleranceWidgetSettingsAction( QWidget *parent = nullptr );

    QgsDoubleSpinBox *toleranceSpinBox() { return mToleranceWidget; }
    bool isLocked() const { return mLockButton && mLockButton->isChecked(); }

  signals:
    void lockStateChanged( bool locked );

  private:
    QgsDoubleSpinBox *mToleranceWidget = nullptr;
    QToolButton *mLockButton = nullptr;
};

/**
 * Widget with list of all classification attributes of point clouds that allows checking attributes which would get filtered when editing.
 * It also contains the custom expression setter.
 * It is not possible to mix between attribute selection and custom expression: if custom expression is set, it is used and attribute selection is ignored.
 */
class Qgs3DMapPointCloudPointFilterWidgetSettingsAction : public QWidgetAction
{
    Q_OBJECT

  public:
    Qgs3DMapPointCloudPointFilterWidgetSettingsAction( QWidget *parent = nullptr );

    //! Sets the available classes, checked classes are kept if still available (used when switching datasets to keep the previous selection)
    void setClasses( const QMap<int, QString> &classes );
    QList<int> checkedClasses() const;

    //! Sets the custom filter. If valid, it is used and the attributes part is disabled.
    void setCustomExpression( const QString &expression );
    QString customExpression() const { return mCustomExpression; }

    void setFilterAvailable( bool available );
    bool isFilterAvailable() const { return mFilterAvailable; }

    QString filterExpression() const;

    //! Returns widget text. If a single attribute is selected, its full name is returned. If multiple are selected, then the string contains numbers corresponding to the attributes selected (example: "1, 2, 5")
    QString selectedItemsText() const;

    bool eventFilter( QObject *watched, QEvent *event ) override;

  signals:
    void filterChanged();
    void customExpressionEditRequested();

  private:
    void setAllChecked( bool checked );
    void invertSelection();
    void updateEnabled();

    QWidget *mClassesSection = nullptr;
    QListView *mClassesListView = nullptr;
    QStandardItemModel *mClassesModel = nullptr;
    QCheckBox *mCustomCheckBox = nullptr;
    QLineEdit *mCustomLineEdit = nullptr;
    QString mCustomExpression;
    bool mFilterAvailable = true;
};

#endif // QGS3DMAPCANVASWIDGET_H
