/***************************************************************************
                         qgsalgorithmsetlayersymbol.cpp
                         ---------------------
    begin                : November 2026
    copyright            : (C) 2026 by Nyall Dawson
    email                : nyall.dawson@gmail.com
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qgsalgorithmsetlayersymbol.h"

#include "qgsmaplayerutils.h"
#include "qgssinglesymbolrenderer.h"
#include "qgsvectorlayer.h"

#include <QString>

using namespace Qt::StringLiterals;

///@cond PRIVATE

QString QgsSetLayerSymbolAlgorithm::name() const
{
  return u"setlayersymbol"_s;
}

QString QgsSetLayerSymbolAlgorithm::displayName() const
{
  return QObject::tr( "Set layer symbol" );
}

QStringList QgsSetLayerSymbolAlgorithm::tags() const
{
  return QObject::tr( "change,layer,style,symbol,marker,fill,line,single,renderer" ).split( ',' );
}

QString QgsSetLayerSymbolAlgorithm::group() const
{
  return QObject::tr( "Cartography" );
}

QString QgsSetLayerSymbolAlgorithm::groupId() const
{
  return u"cartography"_s;
}

QString QgsSetLayerSymbolAlgorithm::shortHelpString() const
{
  return QObject::tr( "This algorithm sets the symbol for a layer. The layer will be set to a 'Single Symbol' renderer with the matching symbol." )
         + "\n\n"
         + QObject::tr( "A marker, fill and line symbol must be specified. The symbol matching the layer's geometry type will be used as the new symbol for the layer." );
}

QString QgsSetLayerSymbolAlgorithm::shortDescription() const
{
  return QObject::tr( "Sets the symbol for a layer." );
}

QgsSetLayerSymbolAlgorithm *QgsSetLayerSymbolAlgorithm::createInstance() const
{
  return new QgsSetLayerSymbolAlgorithm();
}

void QgsSetLayerSymbolAlgorithm::initAlgorithm( const QVariantMap & )
{
  addParameter( new QgsProcessingParameterVectorLayer( u"INPUT"_s, QObject::tr( "Layer" ), QList<int> { static_cast<int>( Qgis::ProcessingSourceType::VectorAnyGeometry ) } ) );

  auto markerSymbolParam = std::make_unique<QgsProcessingParameterSymbol>( u"MARKER_SYMBOL"_s, QObject::tr( "Marker symbol" ), Qgis::SymbolType::Marker );
  markerSymbolParam->setHelp( QObject::tr( "Symbol to be used with Point layers." ) );
  addParameter( markerSymbolParam.release() );

  auto lineSymbolParam = std::make_unique<QgsProcessingParameterSymbol>( u"LINE_SYMBOL"_s, QObject::tr( "Line symbol" ), Qgis::SymbolType::Line );
  lineSymbolParam->setHelp( QObject::tr( "Symbol to be used with Line layers." ) );
  addParameter( lineSymbolParam.release() );

  auto fillSymbolParam = std::make_unique<QgsProcessingParameterSymbol>( u"FILL_SYMBOL"_s, QObject::tr( "Fill symbol" ), Qgis::SymbolType::Fill );
  fillSymbolParam->setHelp( QObject::tr( "Symbol to be used with Polygon layers." ) );
  addParameter( fillSymbolParam.release() );

  auto saveDefaultParam = new QgsProcessingParameterBoolean( u"SAVE_AS_DEFAULT"_s, QObject::tr( "Save as default style for layer" ), false );
  saveDefaultParam->setHelp(
    QObject::tr( "If checked, the single symbol renderer will also be saved as the default style for the layer's data source." )
    + "\n\n"
    + QObject::tr( "By default, the single symbol renderer will be saved to the layer's database whenever supported." )
  );
  addParameter( saveDefaultParam );

  auto saveDatabaseStyleNameParam = new QgsProcessingParameterString( u"DB_STYLE_NAME"_s, QObject::tr( "Save style to database as" ), QVariant(), false, true );
  saveDatabaseStyleNameParam->setFlags( saveDatabaseStyleNameParam->flags() | Qgis::ProcessingParameterFlag::Advanced );
  saveDatabaseStyleNameParam->setHelp(
    QObject::tr( "Optionally allows the single symbol renderer to be saved to the layer's database source as a named style. This is only available for supported database providers." )
  );
  addParameter( saveDatabaseStyleNameParam );

  addOutput( new QgsProcessingOutputMapLayer( u"OUTPUT"_s, QObject::tr( "Styled" ) ) );
}

bool QgsSetLayerSymbolAlgorithm::prepareAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  QgsVectorLayer *layer = parameterAsVectorLayer( parameters, u"INPUT"_s, context );

  std::unique_ptr< QgsSymbol > fillSymbol = parameterAsSymbol( parameters, u"FILL_SYMBOL"_s, context );
  std::unique_ptr< QgsSymbol > lineSymbol = parameterAsSymbol( parameters, u"LINE_SYMBOL"_s, context );
  std::unique_ptr< QgsSymbol > markerSymbol = parameterAsSymbol( parameters, u"MARKER_SYMBOL"_s, context );

  const bool saveAsDefault = parameterAsBoolean( parameters, u"SAVE_AS_DEFAULT"_s, context );
  const QString databaseStyleName = parameterAsString( parameters, u"DB_STYLE_NAME"_s, context );

  if ( !layer )
    throw QgsProcessingException( QObject::tr( "Invalid input layer" ) );

  mLayerId = layer->id();

  if ( context.sourceIsIntermediateModelOutput( parameters.value( u"INPUT"_s ) ) )
  {
    feedback->reportError(
      QObject::tr( "This layer is an intermediate output in the model only, which will be discarded when the model finishes. The symbol should be applied to a final output from the model instead." )
    );
  }

  std::unique_ptr< QgsSingleSymbolRenderer > renderer;
  switch ( layer->geometryType() )
  {
    case Qgis::GeometryType::Point:
      if ( !markerSymbol )
      {
        throw QgsProcessingException( QObject::tr( "No marker symbol was specified" ) );
      }
      renderer = std::make_unique< QgsSingleSymbolRenderer >( markerSymbol.release() );
      break;
    case Qgis::GeometryType::Line:
      if ( !lineSymbol )
      {
        throw QgsProcessingException( QObject::tr( "No line symbol was specified" ) );
      }
      renderer = std::make_unique< QgsSingleSymbolRenderer >( lineSymbol.release() );
      break;
    case Qgis::GeometryType::Polygon:
      if ( !fillSymbol )
      {
        throw QgsProcessingException( QObject::tr( "No fill symbol was specified" ) );
      }
      renderer = std::make_unique< QgsSingleSymbolRenderer >( fillSymbol.release() );
      break;
    case Qgis::GeometryType::Unknown:
    case Qgis::GeometryType::Null:
      throw QgsProcessingException( QObject::tr( "The layer must have a geometry" ) );
  }

  layer->setRenderer( renderer.release() );
  if ( !databaseStyleName.isEmpty() )
  {
    const QgsDataProvider *provider = layer->dataProvider();
    if ( !provider )
    {
      throw QgsProcessingException( QObject::tr( "Failed to save as database style. The layer does not have a valid data provider." ) );
    }
    if ( !provider->styleStorageCapabilities().testFlag( Qgis::ProviderStyleStorageCapability::SaveToDatabase ) )
    {
      throw QgsProcessingException( QObject::tr( "Failed to save as database style. The layer's database does not support saved styles." ) );
    }
    const QgsSaveStyleResult result = layer->saveStyleToDatabaseV3( databaseStyleName, databaseStyleName, saveAsDefault, QString(), Qgis::SaveStyleFormat::QML );
    if ( result.saveResult != QgsMapLayer::SaveStyleResult::Success )
    {
      throw QgsProcessingException( QObject::tr( "Failed to save style to database: %1" ).arg( result.providerSaveStyleError ) );
    }
  }
  else if ( saveAsDefault )
  {
    const QgsDataProvider *provider = layer->dataProvider();
    if ( !provider )
    {
      throw QgsProcessingException( QObject::tr( "Failed to save as default style. The layer does not have a valid data provider." ) );
    }

    // by default we save to the database, if supported
    if ( provider->styleStorageCapabilities().testFlag( Qgis::ProviderStyleStorageCapability::SaveToDatabase ) )
    {
      const QgsSaveStyleResult result = layer->saveStyleToDatabaseV3( QString(), QString(), true, QString(), Qgis::SaveStyleFormat::QML );
      if ( result.saveResult != QgsMapLayer::SaveStyleResult::Success )
      {
        throw QgsProcessingException( QObject::tr( "Failed to save as default style: %1" ).arg( result.providerSaveStyleError ) );
      }
    }
    else
    {
      bool defaultSavedFlag = false;
      const QString message = layer->saveDefaultStyle( defaultSavedFlag, QgsMapLayer::StyleCategory::AllStyleCategories );
      if ( !defaultSavedFlag )
      {
        throw QgsProcessingException( QObject::tr( "Failed to save as default style: %1" ).arg( message ) );
      }
    }
  }

  layer->triggerRepaint();

  return true;
}

QVariantMap QgsSetLayerSymbolAlgorithm::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback * )
{
  Q_UNUSED( parameters );
  Q_UNUSED( context );

  QVariantMap results;
  results.insert( u"OUTPUT"_s, mLayerId );
  return results;
}

///@endcond
