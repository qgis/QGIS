/***************************************************************************
  qgsdbimportvectorlayerdialog.h
  --------------------------------------
  Date                 : March 2025
  Copyright            : (C) 2025 by Nyall Dawson
  Email                : nyall dot dawson at gmail dot com
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef QGSDBIMPORTVECTORLAYERDIALOG_H
#define QGSDBIMPORTVECTORLAYERDIALOG_H

#include "ui_qgsdbimportvectorlayerpanelwidgetbase.h"

#include "qgis.h"
#include "qgis_gui.h"
#include "qgsexpressioncontextgenerator.h"
#include "qgsmimedatautils.h"
#include "qgspanelwidget.h"

#include <QDialog>

#define SIP_NO_FILE

class QgsAbstractDatabaseProviderConnection;
class QgsVectorLayerExporterTask;
class QgsDatabaseSchemaComboBox;
class QgsVectorLayer;
class QDialogButtonBox;


/**
 * \class QgsDbImportVectorLayerPanelWidget
 * \ingroup gui
 *
 * \brief A generic panel widget for customising vector layer import options for database connections.
 *
 * \note Not available in Python bindings
 *
 * \since QGIS 4.6
 */
class GUI_EXPORT QgsDbImportVectorLayerPanelWidget : public QgsPanelWidget, private Ui::QgsDbImportVectorLayerPanelWidgetBase, public QgsExpressionContextGenerator
{
    Q_OBJECT

  public:
    /**
     * Flags controlling behavior of the widget.
     */
    enum class Flag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      HideInputLayerWidget = 1 << 0, //!< Hide the input layer widget and related settings
      HideAttributesWidget = 1 << 1, //!< Hide the output attributes widget
      HideFeatureFilters = 1 << 2,   //!< Hide the feature filters widgets
      HideOutputCrs = 1 << 3,        //!< Hide the output CRS option
      HideSaveSourceStyle = 1 << 4,  //!< Hide the save source style option
      HideComment = 1 << 5,          //!< Hide the comment option
    };
    Q_ENUM( Flag )

    /**
     * Flags controlling behavior of the widget.
     */
    Q_DECLARE_FLAGS( Flags, Flag )
    Q_FLAG( Flags )

    /**
   * Constructor for QgsDbImportVectorLayerPanelWidget.
   *
   * Ownership of \a connection is transferred to the widget.
   */
    QgsDbImportVectorLayerPanelWidget( std::unique_ptr< QgsAbstractDatabaseProviderConnection > connection, Flags flags = Flags(), QWidget *parent = nullptr );
    ~QgsDbImportVectorLayerPanelWidget() override;

    /**
   * Sets the destination \a schema for the new table.
   */
    void setDestinationSchema( const QString &schema );

    /**
   * Sets the source table \a uri.
   */
    void setSourceUri( const QgsMimeDataUtils::Uri &uri );

    /**
   * Returns the destination schema.
   */
    QString schema() const;

    /**
     * Sets the destination table \a name.
     *
     * \see tableName()
     */
    void setTableName( const QString &name );

    /**
   * Returns the destination table name.
   *
   * \see setTableName()
   */
    QString tableName() const;

    /**
   * Returns the optional comment to use for the new table.
   */
    QString tableComment() const;

    /**
   * Returns TRUE if the style should be saved to the database after import.
   */
    bool saveStyleToDatabase() const;

    /**
   * Returns the source layer, or NULLPTR if no source layer is set.
   */
    QgsVectorLayer *sourceLayer() const;

    /**
   * Returns the geometry column name for the destination table.
   */
    QString geometryColumn() const;

    /**
   * Sets a map \a canvas to associate with the widget.
   */
    void setMapCanvas( QgsMapCanvas *canvas );

    /**
     * Returns the encoded URI represented by the widget.
     *
     * \param providerOptions will be set to a map of options to pass to QgsAbstractDatabaseProviderConnection::createVectorTable() or the provider's createEmptyTable method.
     *
     * \returns destination URI for use with QgsVectorLayerExporter
     */
    QString uri( QVariantMap &providerOptions SIP_OUT ) const;

    /**
   * Creates a new exporter task to match the settings defined in the widget.
   */
    std::unique_ptr<QgsVectorLayerExporterTask> createExporterTask( const QVariantMap &extraProviderOptions = QVariantMap() );

    QgsExpressionContext createExpressionContext() const override;

    /**
     * Sets the \a title for the output group box.
     */
    void setOutputGroupTitle( const QString &title );

    /**
     * Returns the widget's vertical layout, allowing additional controls to be added to the widget.
     */
    QVBoxLayout *verticalLayout();

    /**
     * Sets whether table overwriting is always enabled.
     */
    void setForceOverwrite( bool force );

  private slots:
    void sourceLayerComboChanged();
    void setSourceLayer( QgsVectorLayer *layer );
    void loadFieldsFromLayer();
    void addField();

  private:
    bool validate();

    Flags mFlags;
    QgsDatabaseSchemaComboBox *mSchemaCombo = nullptr;

    std::unique_ptr< QgsVectorLayer > mOwnedSource;
    QPointer< QgsVectorLayer > mSourceLayer;

    int mBlockSourceLayerChanges = 0;

    std::unique_ptr< QgsAbstractDatabaseProviderConnection > mConnection;
};


/**
 * \class QgsDbImportVectorLayerDialog
 * \ingroup gui
 *
 * \brief A generic dialog for customising vector layer import options for database connections.
 *
 * \note Not available in Python bindings
 *
 * \since QGIS 3.44
 */
class GUI_EXPORT QgsDbImportVectorLayerDialog : public QDialog, public QgsExpressionContextGenerator
{
    Q_OBJECT

  public:
    /**
     * Constructor for QgsDbImportVectorLayerDialog.
     *
     * Ownership of \a connection is transferred to the dialog.
     */
    QgsDbImportVectorLayerDialog( std::unique_ptr< QgsAbstractDatabaseProviderConnection > connection, QWidget *parent = nullptr );
    ~QgsDbImportVectorLayerDialog() override;

    /**
     * Sets the destination \a schema for the new table.
     */
    void setDestinationSchema( const QString &schema );

    /**
     * Sets the source table \a uri.
     */
    void setSourceUri( const QgsMimeDataUtils::Uri &uri );

    /**
     * Returns the destination schema.
     */
    QString schema() const;

    /**
     * Returns the destination table name.
     */
    QString tableName() const;

    /**
     * Returns the optional comment to use for the new table.
     */
    QString tableComment() const;

    /**
     * Returns TRUE if the style should be saved to the database after import.
     */
    bool saveStyleToDatabase() const;

    /**
     * Returns the source layer, or NULLPTR if no source layer is set.
     */
    QgsVectorLayer *sourceLayer() const;

    /**
     * Returns the geometry column name for the destination table.
     */
    QString geometryColumn() const;

    /**
     * Sets a map \a canvas to associate with the dialog.
     */
    void setMapCanvas( QgsMapCanvas *canvas );

    /**
     * Creates a new exporter task to match the settings defined in the dialog.
     */
    std::unique_ptr<QgsVectorLayerExporterTask> createExporterTask( const QVariantMap &extraProviderOptions = QVariantMap() );

    QgsExpressionContext createExpressionContext() const override;

  private:
    QgsDbImportVectorLayerPanelWidget *mWidget = nullptr;
    QDialogButtonBox *mButtonBox = nullptr;

    void doImport();
};

Q_DECLARE_OPERATORS_FOR_FLAGS( QgsDbImportVectorLayerPanelWidget::Flags )

#endif // QGSDBIMPORTVECTORLAYERDIALOG_H
