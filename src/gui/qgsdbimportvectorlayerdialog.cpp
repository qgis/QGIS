/***************************************************************************
  qgsdbimportvectorlayerdialog.cpp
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

#include "qgsdbimportvectorlayerdialog.h"

#include "qgsabstractdatabaseproviderconnection.h"
#include "qgsdatabaseschemacombobox.h"
#include "qgsexpressioncontextutils.h"
#include "qgsgui.h"
#include "qgsmapcanvas.h"
#include "qgsproject.h"
#include "qgsproviderregistry.h"
#include "qgsvectorlayer.h"
#include "qgsvectorlayerexporter.h"

#include <QDialogButtonBox>
#include <QItemSelectionModel>
#include <QMenu>
#include <QPushButton>
#include <QString>

#include "moc_qgsdbimportvectorlayerdialog.cpp"

using namespace Qt::StringLiterals;

QgsDbImportVectorLayerPanelWidget::QgsDbImportVectorLayerPanelWidget( std::unique_ptr< QgsAbstractDatabaseProviderConnection > connection, Flags flags, QWidget *parent )
  : QgsPanelWidget( parent )
  , mFlags( flags )
  , mConnection( std::move( connection ) )
{
  setupUi( this );

  mSourceLayerComboBox->setFilters( Qgis::LayerFilter::VectorLayer );
  connect( mSourceLayerComboBox, &QgsMapLayerComboBox::layerChanged, this, &QgsDbImportVectorLayerPanelWidget::sourceLayerComboChanged );
  connect( mCrsSelector, &QgsProjectionSelectionWidget::crsChanged, this, [this]( const QgsCoordinateReferenceSystem &crs ) { mExtentGroupBox->setOutputCrs( crs ); } );

  Q_ASSERT( mConnection );

  if ( flags.testFlag( Flag::HideInputLayerWidget ) )
  {
    mGroupBoxInputLayer->hide();
  }
  if ( flags.testFlag( Flag::HideAttributesWidget ) )
  {
    mAttributesGroupBox->hide();
  }
  if ( flags.testFlag( Flag::HideFeatureFilters ) )
  {
    mExtentGroupBox->hide();
    mFilteringGroupBox->hide();
  }
  if ( flags.testFlag( Flag::HideOutputCrs ) )
  {
    delete mCrsSelector;
    mCrsSelector = nullptr;
    delete mLabelDestinationCrs;
  }

  mFieldsView->setDestinationEditable( true );
  try
  {
    mFieldsView->setNativeTypes( mConnection->nativeTypes() );
  }
  catch ( QgsProviderConnectionException &e )
  {
    QgsDebugError( u"Could not retrieve connection native types: %1"_s.arg( e.what() ) );
  }
  connect( mResetButton, &QPushButton::clicked, this, &QgsDbImportVectorLayerPanelWidget::loadFieldsFromLayer );
  connect( mAddButton, &QPushButton::clicked, this, &QgsDbImportVectorLayerPanelWidget::addField );
  connect( mDeleteButton, &QPushButton::clicked, mFieldsView, &QgsFieldMappingWidget::removeSelectedFields );
  connect( mUpButton, &QPushButton::clicked, mFieldsView, &QgsFieldMappingWidget::moveSelectedFieldsUp );
  connect( mDownButton, &QPushButton::clicked, mFieldsView, &QgsFieldMappingWidget::moveSelectedFieldsDown );

  mEditButton->setPopupMode( QToolButton::InstantPopup ); // Show menu on button click

  // Create a menu for the dropdown
  QMenu *menu = new QMenu( mEditButton );

  // Add menu items
  menu->addAction( tr( "Convert All Field Names to Lowercase" ), this, [this]() {
    QgsFieldMappingModel *model = mFieldsView->model();
    for ( int i = 0; i < model->rowCount(); i++ )
    {
      const QModelIndex index = model->index( i, static_cast<int>( QgsFieldMappingModel::ColumnDataIndex::DestinationName ) );
      const QString name = model->data( index, Qt::EditRole ).toString();
      model->setData( index, name.toLower(), Qt::EditRole );
    }
  } );

  menu->addAction( tr( "Convert All Field Names to Uppercase" ), this, [this]() {
    QgsFieldMappingModel *model = mFieldsView->model();
    for ( int i = 0; i < model->rowCount(); i++ )
    {
      const QModelIndex index = model->index( i, static_cast<int>( QgsFieldMappingModel::ColumnDataIndex::DestinationName ) );
      const QString name = model->data( index, Qt::EditRole ).toString();
      model->setData( index, name.toUpper(), Qt::EditRole );
    }
  } );

  mEditButton->setMenu( menu );

  const bool supportsSchemas = mConnection->capabilities().testFlag( QgsAbstractDatabaseProviderConnection::Schemas );
  if ( supportsSchemas )
  {
    std::unique_ptr<QgsAbstractDatabaseProviderConnection> schemeComboConn;
    QgsProviderMetadata *md = QgsProviderRegistry::instance()->providerMetadata( mConnection->providerKey() );
    mSchemaCombo = new QgsDatabaseSchemaComboBox( static_cast<QgsAbstractDatabaseProviderConnection *>( md->createConnection( mConnection->uri(), QVariantMap() ) ) );
    mLayoutSchemeCombo->addWidget( mSchemaCombo );
  }
  else
  {
    delete mLabelSchemas;
    mLabelSchemas = nullptr;
    delete mLayoutSchemeCombo;
    mLayoutSchemeCombo = nullptr;
  }

  const bool supportsPrimaryKeyName = mConnection->tableImportCapabilities().testFlag( Qgis::DatabaseProviderTableImportCapability::SetPrimaryKeyName );
  if ( !supportsPrimaryKeyName )
  {
    delete mLabelPrimaryKey;
    mLabelPrimaryKey = nullptr;
    delete mEditPrimaryKey;
    mEditPrimaryKey = nullptr;
  }

  const bool supportsGeomColumnName = mConnection->tableImportCapabilities().testFlag( Qgis::DatabaseProviderTableImportCapability::SetGeometryColumnName );
  if ( !supportsGeomColumnName )
  {
    delete mLabelGeometryColumn;
    mLabelGeometryColumn = nullptr;
    delete mEditGeometryColumnName;
    mEditGeometryColumnName = nullptr;
  }

  const bool supportsTableComments = mConnection->capabilities2().testFlag( Qgis::DatabaseProviderConnectionCapability2::SetTableComment );
  if ( !supportsTableComments || mFlags.testFlag( Flag::HideComment ) )
  {
    delete mLabelComment;
    mLabelComment = nullptr;
    delete mEditComment;
    mEditComment = nullptr;
  }

  const bool supportsStyles = mConnection->capabilities2().testFlag( Qgis::DatabaseProviderConnectionCapability2::StyleStorage );
  if ( !supportsStyles || mFlags.testFlag( Flag::HideSaveSourceStyle ) )
  {
    delete mChkSaveStyleToDatabase;
    mChkSaveStyleToDatabase = nullptr;
  }

  if ( mGroupBoxSettings->layout()->isEmpty() )
  {
    mGroupBoxSettings->hide();
  }
  mExtentGroupBox->setTitleBase( tr( "Filter by Extent" ) );
  mExtentGroupBox->setCheckable( true );
  mExtentGroupBox->setChecked( false );
  mExtentGroupBox->setCollapsed( true );

  mFilterExpressionWidget->registerExpressionContextGenerator( this );

  // populate initial layer
  sourceLayerComboChanged();

  connect( mSourceLayerOnlySelected, &QCheckBox::toggled, this, &QgsDbImportVectorLayerPanelWidget::changed );
  if ( mSchemaCombo )
  {
    connect( mSchemaCombo, &QgsDatabaseSchemaComboBox::schemaChanged, this, &QgsDbImportVectorLayerPanelWidget::changed );
  }
  connect( mEditTable, &QLineEdit::textChanged, this, &QgsDbImportVectorLayerPanelWidget::changed );
  connect( mChkDropTable, &QCheckBox::toggled, this, &QgsDbImportVectorLayerPanelWidget::changed );
  connect( mChkDropTable, &QCheckBox::toggled, this, &QgsDbImportVectorLayerPanelWidget::changed );
  if ( mChkSaveStyleToDatabase )
  {
    connect( mChkSaveStyleToDatabase, &QCheckBox::toggled, this, &QgsDbImportVectorLayerPanelWidget::changed );
  }
  if ( mEditPrimaryKey )
  {
    connect( mEditPrimaryKey, &QLineEdit::textChanged, this, &QgsDbImportVectorLayerPanelWidget::changed );
  }
  if ( mEditGeometryColumnName )
  {
    connect( mEditGeometryColumnName, &QLineEdit::textChanged, this, &QgsDbImportVectorLayerPanelWidget::changed );
  }
  if ( mCrsSelector )
  {
    connect( mCrsSelector, &QgsProjectionSelectionWidget::crsChanged, this, &QgsDbImportVectorLayerPanelWidget::changed );
  }
  if ( mEditComment )
  {
    connect( mEditComment, &QPlainTextEdit::textChanged, this, &QgsDbImportVectorLayerPanelWidget::changed );
  }
  if ( mFieldsView )
  {
    connect( mFieldsView, &QgsFieldMappingWidget::changed, this, &QgsDbImportVectorLayerPanelWidget::changed );
  }
  connect( mExtentGroupBox, &QGroupBox::toggled, this, &QgsDbImportVectorLayerPanelWidget::changed );
  connect( mExtentGroupBox, &QgsExtentGroupBox::extentChanged, this, &QgsDbImportVectorLayerPanelWidget::changed );

  connect( mFilterExpressionWidget, &QgsExpressionLineEdit::expressionChanged, this, &QgsDbImportVectorLayerPanelWidget::changed );

  connect( this, &QgsPanelWidget::changed, this, &QgsDbImportVectorLayerPanelWidget::validate );
}

QgsDbImportVectorLayerPanelWidget::~QgsDbImportVectorLayerPanelWidget()
{
  // these widgets all potentially access mOwnedSource, so we need to force
  // them to be deleted BEFORE the layer
  delete mSourceLayerComboBox;
  mSourceLayerComboBox = nullptr;
  delete mFilterExpressionWidget;
  mFilterExpressionWidget = nullptr;
  delete mFieldsView;
  mFieldsView = nullptr;
}

void QgsDbImportVectorLayerPanelWidget::setDestinationSchema( const QString &schema )
{
  if ( mSchemaCombo )
    mSchemaCombo->setSchema( schema );
}

void QgsDbImportVectorLayerPanelWidget::setSourceUri( const QgsMimeDataUtils::Uri &uri )
{
  mOwnedSource.reset();
  mSourceLayer = nullptr;

  bool owner = false;
  QString error;
  QgsVectorLayer *vl = uri.vectorLayer( owner, error, QgsProject::instance() );
  if ( owner )
  {
    mOwnedSource.reset( vl );
    mBlockSourceLayerChanges++;
    mSourceLayerComboBox->setAdditionalLayers( { vl } );
    mSourceLayerComboBox->setLayer( vl );
    mBlockSourceLayerChanges--;
    setSourceLayer( mOwnedSource.get() );
  }
  else if ( vl )
  {
    mBlockSourceLayerChanges++;
    mSourceLayerComboBox->setLayer( vl );
    mBlockSourceLayerChanges--;
    setSourceLayer( vl );
  }
}

void QgsDbImportVectorLayerPanelWidget::setSourceLayer( QgsVectorLayer *layer )
{
  mSourceLayer = layer;
  if ( !mSourceLayer || !mSourceLayer->dataProvider() )
    return;

  mEditTable->setText( layer->name() );

  const bool isSpatial = mSourceLayer->isSpatial();
  if ( mEditGeometryColumnName )
    mEditGeometryColumnName->setEnabled( isSpatial );
  if ( mCrsSelector )
    mCrsSelector->setEnabled( isSpatial );

  mExtentGroupBox->setEnabled( isSpatial );
  if ( !isSpatial )
    mExtentGroupBox->setChecked( false );

  const bool extentFilterEnabled = mExtentGroupBox->isChecked();
  mExtentGroupBox->setOriginalExtent( mSourceLayer->extent(), mSourceLayer->crs() );
  mExtentGroupBox->setOutputExtentFromOriginal();
  mExtentGroupBox->setChecked( extentFilterEnabled );
  mExtentGroupBox->setCollapsed( !extentFilterEnabled );

  mFilterExpressionWidget->setLayer( mSourceLayer );

  if ( mEditPrimaryKey )
  {
    // set initial geometry column name. We use the source layer's primary key column name if available,
    // else fallback to a default value given by the connection
    const QgsAttributeList pkAttributes = mSourceLayer->dataProvider()->pkAttributeIndexes();
    QString primaryKey = !pkAttributes.isEmpty() ? mSourceLayer->dataProvider()->fields().at( pkAttributes.at( 0 ) ).name() : QString();
    if ( primaryKey.isEmpty() )
    {
      QgsDataSourceUri dsUri( mSourceLayer->source() );
      primaryKey = dsUri.keyColumn();
    }
    if ( primaryKey.isEmpty() )
    {
      primaryKey = mConnection->defaultPrimaryKeyColumnName();
    }

    mEditPrimaryKey->setText( primaryKey );
  }

  if ( mEditGeometryColumnName )
  {
    // set initial geometry column name. We use the source layer's geometry name if available,
    // else fallback to a default value given by the connection
    QString geomColumn = mSourceLayer->dataProvider()->geometryColumnName();
    if ( geomColumn.isEmpty() )
    {
      QgsDataSourceUri dsUri( mSourceLayer->source() );
      geomColumn = dsUri.geometryColumn();
    }
    if ( geomColumn.isEmpty() )
    {
      geomColumn = mConnection->defaultGeometryColumnName();
    }

    mEditGeometryColumnName->setText( geomColumn );
  }

  if ( mCrsSelector )
  {
    mCrsSelector->setCrs( mSourceLayer->crs() );
  }

  if ( mEditComment )
  {
    mEditComment->setPlainText( mSourceLayer->metadata().abstract() );
  }

  mFieldsView->setSourceLayer( mSourceLayer );
  mFieldsView->setSourceFields( mSourceLayer->fields() );
  mFieldsView->setDestinationFields( mSourceLayer->fields() );

  const bool selectedFeatures = mSourceLayer->selectedFeatureCount() > 0;
  mSourceLayerOnlySelected->setEnabled( selectedFeatures );
}

void QgsDbImportVectorLayerPanelWidget::loadFieldsFromLayer()
{
  if ( mSourceLayer )
  {
    mFieldsView->setSourceFields( mSourceLayer->fields() );
    mFieldsView->setDestinationFields( mSourceLayer->fields() );
  }
}

void QgsDbImportVectorLayerPanelWidget::addField()
{
  const int rowCount = mFieldsView->model()->rowCount();
  mFieldsView->appendField( QgsField( u"new_field"_s ), u"NULL"_s );
  const QModelIndex index = mFieldsView->model()->index( rowCount, 0 );
  mFieldsView->selectionModel()->select( index, QItemSelectionModel::SelectionFlags( QItemSelectionModel::Clear | QItemSelectionModel::Select | QItemSelectionModel::Current | QItemSelectionModel::Rows ) );
  mFieldsView->scrollTo( index );
}

bool QgsDbImportVectorLayerPanelWidget::validate()
{
  mMessageBar->clearWidgets();
  if ( tableName().isEmpty() )
  {
    mMessageBar->pushMessage( QString(), tr( "A destination table name must be entered" ), Qgis::MessageLevel::Warning );
    return false;
  }

  try
  {
    if ( mConnection->tableExists( schema(), tableName() ) && !mChkDropTable->isChecked() )
    {
      mMessageBar->pushMessage( QString(), tr( "A table with the same name already exists. The import will fail unless \"Replace destination table\" is checked." ), Qgis::MessageLevel::Warning );
      return false;
    }
  }
  catch ( QgsProviderConnectionException &e )
  {
    QgsDebugError( u"Could not check if table exists: %1"_s.arg( e.what() ) );
  }

  return true;
}


QString QgsDbImportVectorLayerPanelWidget::schema() const
{
  return mSchemaCombo ? mSchemaCombo->currentSchema() : QString();
}

void QgsDbImportVectorLayerPanelWidget::setTableName( const QString &name )
{
  mEditTable->setText( name );
}

QString QgsDbImportVectorLayerPanelWidget::tableName() const
{
  return mEditTable->text();
}

QString QgsDbImportVectorLayerPanelWidget::tableComment() const
{
  return mEditComment ? mEditComment->toPlainText() : QString();
}

bool QgsDbImportVectorLayerPanelWidget::saveStyleToDatabase() const
{
  return mChkSaveStyleToDatabase && mChkSaveStyleToDatabase->isChecked();
}

QgsVectorLayer *QgsDbImportVectorLayerPanelWidget::sourceLayer() const
{
  return mSourceLayer;
}

QString QgsDbImportVectorLayerPanelWidget::geometryColumn() const
{
  return mEditGeometryColumnName ? mEditGeometryColumnName->text() : QString();
}

void QgsDbImportVectorLayerPanelWidget::setMapCanvas( QgsMapCanvas *canvas )
{
  if ( canvas )
  {
    mExtentGroupBox->setCurrentExtent( canvas->mapSettings().visibleExtent(), canvas->mapSettings().destinationCrs() );
    mExtentGroupBox->setMapCanvas( canvas, false );
  }
}

QString QgsDbImportVectorLayerPanelWidget::uri( QVariantMap &providerOptions ) const
{
  QString destinationUri;

  QgsAbstractDatabaseProviderConnection::VectorLayerExporterOptions exporterOptions;
  exporterOptions.layerName = mEditTable->text();
  if ( mSchemaCombo )
    exporterOptions.schema = mSchemaCombo->currentSchema();
  if ( mSourceLayer )
  {
    exporterOptions.wkbType = mSourceLayer->wkbType();
  }
  if ( mEditPrimaryKey && !mEditPrimaryKey->text().trimmed().isEmpty() )
    exporterOptions.primaryKeyColumns << mEditPrimaryKey->text();
  if ( mEditGeometryColumnName )
    exporterOptions.geometryColumn = mEditGeometryColumnName->text();

  try
  {
    destinationUri = mConnection->createVectorLayerExporterDestinationUri( exporterOptions, providerOptions );
  }
  catch ( QgsProviderConnectionException &e )
  {
    return QString();
  }
  return destinationUri;
}

std::unique_ptr<QgsVectorLayerExporterTask> QgsDbImportVectorLayerPanelWidget::createExporterTask( const QVariantMap &extraProviderOptions )
{
  if ( !mSourceLayer || !mSourceLayer->dataProvider() )
    return nullptr;

  QVariantMap providerOptions;
  const QString destinationUri = uri( providerOptions );

  // options given to us by createVectorLayerExporterDestinationUri above should overwrite generic ones passed to this method
  QVariantMap allProviderOptions = extraProviderOptions;
  for ( auto it = providerOptions.constBegin(); it != providerOptions.constEnd(); ++it )
  {
    allProviderOptions.insert( it.key(), it.value() );
  }

  // overwrite?
  if ( mChkDropTable->isChecked() )
  {
    allProviderOptions.insert( u"overwrite"_s, true );
  }

  // This flag tells to the provider that field types do not need conversion -- we have already
  // explicitly set all fields to provider-specific field types and we do not need to treat
  // them as generic/different provider fields
  allProviderOptions.insert( u"skipConvertFields"_s, true );

  QgsVectorLayerExporter::ExportOptions exportOptions;
  if ( mCrsSelector )
  {
    exportOptions.setDestinationCrs( mCrsSelector->crs() );
  }
  exportOptions.setTransformContext( mSourceLayer->transformContext() );
  if ( !mFilterExpressionWidget->expression().isEmpty() )
  {
    exportOptions.setFilterExpression( mFilterExpressionWidget->expression() );
    exportOptions.setExpressionContext( createExpressionContext() );
  }

  if ( mExtentGroupBox->isEnabled() && mExtentGroupBox->isChecked() )
  {
    exportOptions.setExtent( QgsReferencedRectangle( mExtentGroupBox->outputExtent(), mExtentGroupBox->outputCrs() ) );
  }

  if ( mSourceLayerOnlySelected->isEnabled() && mSourceLayerOnlySelected->isChecked() )
  {
    exportOptions.setSelectedOnly( true );
  }

  const QList<QgsFieldMappingModel::Field> fieldMapping = mFieldsView->mapping();
  QList<QgsVectorLayerExporter::OutputField> outputFields;
  outputFields.reserve( fieldMapping.size() );
  for ( const QgsFieldMappingModel::Field &field : fieldMapping )
  {
    outputFields.append( QgsVectorLayerExporter::OutputField( field.field, field.expression ) );
  }
  exportOptions.setOutputFields( outputFields );

  return std::make_unique<QgsVectorLayerExporterTask>( mSourceLayer->clone(), destinationUri, mConnection->providerKey(), exportOptions, allProviderOptions, true );
}

QgsExpressionContext QgsDbImportVectorLayerPanelWidget::createExpressionContext() const
{
  QgsExpressionContext expContext;
  expContext.appendScopes( QgsExpressionContextUtils::globalProjectLayerScopes( mSourceLayer ) );
  return expContext;
}

void QgsDbImportVectorLayerPanelWidget::setOutputGroupTitle( const QString &title )
{
  mGroupBoxOutput->setTitle( title );
}

QVBoxLayout *QgsDbImportVectorLayerPanelWidget::verticalLayout()
{
  return mVerticalLayout;
}

void QgsDbImportVectorLayerPanelWidget::setForceOverwrite( bool force )
{
  if ( force )
  {
    mChkDropTable->setChecked( true );
    mChkDropTable->setEnabled( false );
  }
  else
  {
    mChkDropTable->setEnabled( true );
  }
}

void QgsDbImportVectorLayerPanelWidget::sourceLayerComboChanged()
{
  if ( mBlockSourceLayerChanges )
    return;

  if ( mSourceLayerComboBox->currentLayer() == mSourceLayer )
    return;

  setSourceLayer( qobject_cast< QgsVectorLayer * >( mSourceLayerComboBox->currentLayer() ) );
  emit changed();
}

//
// QgsDbImportVectorLayerDialog
//

QgsDbImportVectorLayerDialog::QgsDbImportVectorLayerDialog( std::unique_ptr<QgsAbstractDatabaseProviderConnection> connection, QWidget *parent )
  : QDialog( parent )
{
  setObjectName( "QgsDbImportVectorLayerDialog" );
  QgsGui::enableAutoGeometryRestore( this );

  mWidget = new QgsDbImportVectorLayerPanelWidget( std::move( connection ) );
  auto vl = new QVBoxLayout();
  vl->addWidget( mWidget, 1 );

  mButtonBox = new QDialogButtonBox( QDialogButtonBox::StandardButton::Cancel | QDialogButtonBox::StandardButton::Ok );
  vl->addWidget( mButtonBox );

  connect( mButtonBox, &QDialogButtonBox::rejected, this, &QDialog::reject );
  connect( mButtonBox, &QDialogButtonBox::accepted, this, &QgsDbImportVectorLayerDialog::doImport );

  setLayout( vl );
}

QgsDbImportVectorLayerDialog::~QgsDbImportVectorLayerDialog() = default;

void QgsDbImportVectorLayerDialog::setDestinationSchema( const QString &schema )
{
  mWidget->setDestinationSchema( schema );
}

void QgsDbImportVectorLayerDialog::setSourceUri( const QgsMimeDataUtils::Uri &uri )
{
  mWidget->setSourceUri( uri );
}

QString QgsDbImportVectorLayerDialog::schema() const
{
  return mWidget->schema();
}

QString QgsDbImportVectorLayerDialog::tableName() const
{
  return mWidget->tableName();
}

QString QgsDbImportVectorLayerDialog::tableComment() const
{
  return mWidget->tableComment();
}

bool QgsDbImportVectorLayerDialog::saveStyleToDatabase() const
{
  return mWidget->saveStyleToDatabase();
}

QgsVectorLayer *QgsDbImportVectorLayerDialog::sourceLayer() const
{
  return mWidget->sourceLayer();
}

QString QgsDbImportVectorLayerDialog::geometryColumn() const
{
  return mWidget->geometryColumn();
}

void QgsDbImportVectorLayerDialog::setMapCanvas( QgsMapCanvas *canvas )
{
  mWidget->setMapCanvas( canvas );
}

std::unique_ptr<QgsVectorLayerExporterTask> QgsDbImportVectorLayerDialog::createExporterTask( const QVariantMap &extraProviderOptions )
{
  return mWidget->createExporterTask( extraProviderOptions );
}

QgsExpressionContext QgsDbImportVectorLayerDialog::createExpressionContext() const
{
  return mWidget->createExpressionContext();
}

void QgsDbImportVectorLayerDialog::doImport()
{
  // TODO -- validate

  accept();
}
