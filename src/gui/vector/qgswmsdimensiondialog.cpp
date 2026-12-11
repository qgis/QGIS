/***************************************************************************
                              qgswmsdimensiondialog.cpp
                              ------------------
  begin                : August 20, 2019
  copyright            : (C) 2019 by René-Luc D'Hont
  email                : rldhont at 3liz dot com
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qgswmsdimensiondialog.h"

#include "qgsfieldcombobox.h"
#include "qgshelp.h"
#include "qgsvectorlayer.h"

#include <QPushButton>
#include <QStandardItemModel>
#include <QString>

#include "moc_qgswmsdimensiondialog.cpp"

using namespace Qt::StringLiterals;

QgsWmsDimensionDialog::QgsWmsDimensionDialog( QgsVectorLayer *layer, QStringList alreadyDefinedDimensions, QWidget *parent, Qt::WindowFlags f )
  : QDialog( parent, f )
  , mLayer( layer )
{
  setupUi( this );

  if ( !mLayer )
  {
    return;
  }

  const QString nameToolTip = tr( "OAPIF supports \"Name\" and \"Date\" only. For \"WMS\", \"Time\" and \"Elevation\" are predefined values according to OGC specifications but it can be user-defined." );
  mNameLabel->setToolTip( nameToolTip );
  mNameComboBox->setToolTip( nameToolTip );

  // Set field combobox
  mFieldComboBox->setLayer( mLayer );
  mEndFieldComboBox->setLayer( mLayer );
  mEndFieldComboBox->setAllowEmptyFieldName( true );

  connect( buttonBox, &QDialogButtonBox::accepted, this, &QgsWmsDimensionDialog::accept );
  connect( buttonBox, &QDialogButtonBox::rejected, this, &QgsWmsDimensionDialog::reject );
  connect( buttonBox, &QDialogButtonBox::helpRequested, this, [] { QgsHelp::openHelp( u"working_with_vector/vector_properties.html#vectorservermenu"_s ); } );
  connect( mFieldComboBox, &QgsFieldComboBox::fieldChanged, this, &QgsWmsDimensionDialog::fieldChanged );
  connect( mEndFieldComboBox, &QgsFieldComboBox::fieldChanged, this, &QgsWmsDimensionDialog::fieldChanged );
  connect( mNameComboBox, &QComboBox::editTextChanged, this, &QgsWmsDimensionDialog::nameChanged );
  connect( mDefaultDisplayComboBox, qOverload<int>( &QComboBox::currentIndexChanged ), this, &QgsWmsDimensionDialog::defaultDisplayChanged );
  connect( mUseIntervalGroupBox, &QGroupBox::toggled, this, &QgsWmsDimensionDialog::updateIntervalResolutionPreview );
  connect( mResolutionComboBox, qOverload<int>( &QComboBox::currentIndexChanged ), this, &QgsWmsDimensionDialog::resolutionTypeChanged );
  connect( mCustomResolutionLineEdit, &QLineEdit::textChanged, this, &QgsWmsDimensionDialog::updateIntervalResolutionPreview );

  // Set available names
  const QMetaEnum pnMetaEnum( QMetaEnum::fromType<QgsMapLayerServerProperties::PredefinedWmsDimensionName>() );
  for ( int i = 0; i < pnMetaEnum.keyCount(); i++ )
  {
    const QString name( pnMetaEnum.key( i ) );
    if ( !alreadyDefinedDimensions.contains( name.toLower() ) )
    {
      mNameComboBox->addItem( u"%1%2"_s.arg( !name.isEmpty() ? name.at( 0 ) : QString(), name.mid( 1 ).toLower() ), QVariant( pnMetaEnum.value( i ) ) );
    }
  }

  // Set default display combobox
  mDefaultDisplayComboBox->clear();
  QMap<Qgis::WmsDimensionDefaultDisplay, QString> defaultDisplayDescriptions = QgsMapLayerServerProperties::wmsDimensionDefaultDisplayDescriptions();
  for ( auto it = defaultDisplayDescriptions.constBegin(); it != defaultDisplayDescriptions.constEnd(); it++ )
  {
    mDefaultDisplayComboBox->addItem( it.value(), QVariant( static_cast<int>( it.key() ) ) );
  }
  // Set default display to All values
  mDefaultDisplayComboBox->setCurrentIndex( mDefaultDisplayComboBox->findData( QVariant( static_cast<int>( Qgis::WmsDimensionDefaultDisplay::AllValues ) ) ) );

  mReferenceValueLabel->setEnabled( false );
  mReferenceValueComboBox->setEnabled( false );

  // Resolution options
  for ( Qgis::WmsDimensionResolutionType resolutionType : qgsEnumList<Qgis::WmsDimensionResolutionType>() )
  {
    mResolutionComboBox->addItem( QgsMapLayerServerProperties::WmsDimensionInfo::resolutionTypeToString( resolutionType ), QVariant::fromValue( resolutionType ) );
  }
  // Set default resolution to Disabled
  mResolutionComboBox->setCurrentIndex( mResolutionComboBox->findData( QVariant::fromValue( Qgis::WmsDimensionResolutionType::Disabled ) ) );

  fieldChanged();
}

void QgsWmsDimensionDialog::setInfo( const QgsMapLayerServerProperties::WmsDimensionInfo &info )
{
  const QMetaEnum pnMetaEnum( QMetaEnum::fromType<QgsMapLayerServerProperties::PredefinedWmsDimensionName>() );
  const int predefinedNameValue = pnMetaEnum.keyToValue( info.name.toUpper().toStdString().c_str() );
  if ( predefinedNameValue == -1 )
  {
    mNameComboBox->setEditText( info.name );
  }
  else
  {
    mNameComboBox->setCurrentIndex( mNameComboBox->findData( QVariant( predefinedNameValue ) ) );
  }
  mNameComboBox->setEnabled( false );

  mFieldComboBox->setField( info.fieldName );
  mEndFieldComboBox->setField( info.endFieldName );

  mUnitsLineEdit->setText( info.units );
  mUnitSymbolLineEdit->setText( info.unitSymbol );

  mDefaultDisplayComboBox->setCurrentIndex( mDefaultDisplayComboBox->findData( QVariant( static_cast<int>( info.defaultDisplayType ) ) ) );
  if ( info.defaultDisplayType == Qgis::WmsDimensionDefaultDisplay::ReferenceValue )
  {
    const int referenceValueIndex = mReferenceValueComboBox->findData( info.referenceValue() );
    if ( referenceValueIndex == -1 )
    {
      mReferenceValueComboBox->setEditText( info.referenceValue().toString() );
    }
    else
    {
      mReferenceValueComboBox->setCurrentIndex( referenceValueIndex );
    }
  }
  else
  {
    mReferenceValueComboBox->setCurrentIndex( 0 );
  }

  mUseIntervalGroupBox->setChecked( info.useInterval );
  mResolutionComboBox->setCurrentIndex( mResolutionComboBox->findData( QVariant::fromValue( info.resolutionType ) ) );
  mCustomResolutionLineEdit->setText( info.customResolution );
}

QgsMapLayerServerProperties::WmsDimensionInfo QgsWmsDimensionDialog::info() const
{
  // Is the name a predefined value?
  QString name = mNameComboBox->currentText();
  if ( mNameComboBox->findText( name ) != -1 )
  {
    name = name.toLower();
  }

  // Gets the reference value
  const QString refText = mReferenceValueComboBox->currentText();
  QVariant refValue;
  if ( mReferenceValueComboBox->findText( refText ) != -1 )
  {
    refValue = mReferenceValueComboBox->currentData();
  }
  return QgsMapLayerServerProperties::WmsDimensionInfo(
    name,
    mFieldComboBox->currentField(),
    mEndFieldComboBox->currentField(),
    mUnitsLineEdit->text(),
    mUnitSymbolLineEdit->text(),
    static_cast<Qgis::WmsDimensionDefaultDisplay>( mDefaultDisplayComboBox->currentData().toInt() ),
    refValue,
    mUseIntervalGroupBox->isChecked(),
    static_cast<Qgis::WmsDimensionResolutionType>( mResolutionComboBox->currentData().toInt() ),
    mCustomResolutionLineEdit->text()
  );
}

void QgsWmsDimensionDialog::nameChanged( const QString &name )
{
  // reset input
  mUnitsLabel->setEnabled( true );
  mUnitsLineEdit->setEnabled( true );
  mUnitsLineEdit->clear();
  mUnitSymbolLabel->setEnabled( true );
  mUnitSymbolLineEdit->setEnabled( true );
  mUnitSymbolLineEdit->clear();
  mFieldLabel->setToolTip( QString() );
  mEndFieldLabel->setToolTip( QString() );
  mFieldComboBox->setToolTip( QString() );
  mEndFieldComboBox->setToolTip( QString() );

  // Is the name a predefined value?
  if ( mNameComboBox->findText( name ) != -1 )
  {
    const int data = mNameComboBox->currentData().toInt();
    if ( data == QgsMapLayerServerProperties::TIME )
    {
      const QgsFieldProxyModel::Filters filters = QgsFieldProxyModel::String | QgsFieldProxyModel::Int | QgsFieldProxyModel::LongLong | QgsFieldProxyModel::Date | QgsFieldProxyModel::DateTime;
      mFieldComboBox->setFilters( filters );
      mEndFieldComboBox->setFilters( filters );
      mUnitsLineEdit->setText( u"ISO8601"_s );
      mUnitsLabel->setEnabled( false );
      mUnitsLineEdit->setEnabled( false );
      mUnitSymbolLabel->setEnabled( false );
      mUnitSymbolLineEdit->setEnabled( false );

      const QString fieldToolTip = tr( "If a string is used, it must be formatted according to <a href=\"https://www.iso.org/iso-8601-date-and-time-format.html\">ISO8601</a>." );
      mFieldLabel->setToolTip( fieldToolTip );
      mEndFieldLabel->setToolTip( fieldToolTip );
      mFieldComboBox->setToolTip( fieldToolTip );
      mEndFieldComboBox->setToolTip( fieldToolTip );
    }
    if ( data == QgsMapLayerServerProperties::DATE )
    {
      mFieldComboBox->setFilters( QgsFieldProxyModel::String | QgsFieldProxyModel::Date );
      mEndFieldComboBox->setFilters( QgsFieldProxyModel::String | QgsFieldProxyModel::Date );
      mUnitsLineEdit->setText( u"ISO8601"_s );
      mUnitsLabel->setEnabled( false );
      mUnitsLineEdit->setEnabled( false );
      mUnitSymbolLabel->setEnabled( false );
      mUnitSymbolLineEdit->setEnabled( false );
    }
    else if ( data == QgsMapLayerServerProperties::ELEVATION )
    {
      mFieldComboBox->setFilters( QgsFieldProxyModel::Numeric );
      mEndFieldComboBox->setFilters( QgsFieldProxyModel::Numeric );
    }
  }
  else
  {
    mFieldComboBox->setFilters( QgsFieldProxyModel::AllTypes );
    mEndFieldComboBox->setFilters( QgsFieldProxyModel::AllTypes );
  }

  resetIntervalControls();
  fieldChanged();
}

void QgsWmsDimensionDialog::fieldChanged()
{
  const QString currentFieldName = mFieldComboBox->currentField();
  const int currentFieldIndexOf = mLayer->fields().indexOf( currentFieldName );
  QSet<QVariant> uniqueValues = mLayer->uniqueValues( currentFieldIndexOf );

  const QString currentEndFieldName = mEndFieldComboBox->currentField();
  if ( !currentEndFieldName.isEmpty() )
  {
    const int currentEndFieldIndexOf = mLayer->fields().indexOf( currentEndFieldName );
    uniqueValues.unite( mLayer->uniqueValues( currentEndFieldIndexOf ) );
  }
  QList<QVariant> values = qgis::setToList( uniqueValues );
  std::sort( values.begin(), values.end() );

  mReferenceValueComboBox->clear();
  mReferenceValueComboBox->addItem( QString(), QVariant() ); // Empty value
  const auto constValues = values;
  for ( const QVariant &v : constValues )
  {
    mReferenceValueComboBox->addItem( v.toString(), v );
  }

  mCurrentMinimumValue = values.first();
  mCurrentMaximumValue = values.last();
  updateIntervalResolutionPreview();
}

void QgsWmsDimensionDialog::defaultDisplayChanged( int index )
{
  if ( index == 3 )
  {
    mReferenceValueLabel->setEnabled( true );
    mReferenceValueComboBox->setEnabled( true );
  }
  else
  {
    mReferenceValueLabel->setEnabled( false );
    mReferenceValueComboBox->setEnabled( false );
  }
}

void QgsWmsDimensionDialog::resolutionTypeChanged( int )
{
  bool enabled = mResolutionComboBox->currentData() == QVariant::fromValue( Qgis::WmsDimensionResolutionType::Custom );
  mCustomResolutionLabel->setEnabled( enabled );
  mCustomResolutionLineEdit->setEnabled( enabled );
  updateIntervalResolutionPreview();
}

void QgsWmsDimensionDialog::resetIntervalControls()
{
  mUseIntervalGroupBox->setChecked( false );
  mResolutionComboBox->setCurrentIndex( mResolutionComboBox->findData( QVariant::fromValue( Qgis::WmsDimensionResolutionType::Disabled ) ) );
  mCustomResolutionLineEdit->setText( u""_s );
}

void QgsWmsDimensionDialog::updateIntervalResolutionPreview()
{
  bool resolutionOk = true; // Only obtaining false we will change the text color

  if ( mUseIntervalGroupBox->isChecked() )
  {
    mResolutionPreviewLabel->setText( u"%1: '%2'"_s.arg(
      QObject::tr( "Preview" ),
      QgsMapLayerServerProperties::WmsDimensionInfo::
        intervalResolutionString( mCurrentMinimumValue, mCurrentMaximumValue, static_cast<Qgis::WmsDimensionResolutionType>( mResolutionComboBox->currentData().toInt() ), mCustomResolutionLineEdit->text() )
    ) );

    if ( mResolutionComboBox->currentData() == QVariant::fromValue( Qgis::WmsDimensionResolutionType::Disabled ) )
    {
      // Just the interval will be shown as human readable, and resolution won't be validated
      mResolutionPreviewLabel->setToolTip( QgsMapLayerServerProperties::WmsDimensionInfo::intervalDisplayString( mCurrentMinimumValue, mCurrentMaximumValue ) );
    }
    else
    {
      // Validate resolution and show human readable version of the interval/resolution
      mResolutionPreviewLabel->setToolTip(
        QgsMapLayerServerProperties::WmsDimensionInfo::intervalResolutionDisplayString(
          mCurrentMinimumValue, mCurrentMaximumValue, static_cast<Qgis::WmsDimensionResolutionType>( mResolutionComboBox->currentData().toInt() ), mCustomResolutionLineEdit->text(), resolutionOk
        )
      );
    }

    mResolutionPreviewLabel->setEnabled( true );
  }
  else
  {
    mResolutionPreviewLabel->setText( QObject::tr( "No preview" ) );
    mResolutionPreviewLabel->setToolTip( QString() );
    mResolutionPreviewLabel->setEnabled( false );
  }

  if ( resolutionOk )
  {
    mResolutionPreviewLabel->setStyleSheet( QString() );
  }
  else
  {
    mResolutionPreviewLabel->setStyleSheet( u"color: rgba(255, 6, 10, 255);"_s );
  }
}
