/***************************************************************************
                         qgsalgorithmapplylayerstyle.cpp
                         ---------------------
    begin                : December 2019
    copyright            : (C) 2017 by Alexander Bruy
    email                : alexander dot bruy at gmail dot com
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qgsalgorithmapplylayerstyle.h"

#include "qgsmaplayerutils.h"

#include <QString>

using namespace Qt::StringLiterals;

///@cond PRIVATE

QString QgsApplyLayerStyleAlgorithm::name() const
{
  return u"setlayerstyle"_s;
}

QString QgsApplyLayerStyleAlgorithm::displayName() const
{
  return QObject::tr( "Set layer style" );
}

QStringList QgsApplyLayerStyleAlgorithm::tags() const
{
  return QObject::tr( "change,layer,style,qml" ).split( ',' );
}

QString QgsApplyLayerStyleAlgorithm::group() const
{
  return QObject::tr( "Cartography" );
}

QString QgsApplyLayerStyleAlgorithm::groupId() const
{
  return u"cartography"_s;
}

QString QgsApplyLayerStyleAlgorithm::shortHelpString() const
{
  return QObject::tr( "This algorithm applies the style to a layer. The style must be defined as QML file." );
}

QString QgsApplyLayerStyleAlgorithm::shortDescription() const
{
  return QObject::tr( "Applies the style from a QML file to a layer." );
}

QgsApplyLayerStyleAlgorithm *QgsApplyLayerStyleAlgorithm::createInstance() const
{
  return new QgsApplyLayerStyleAlgorithm();
}

void QgsApplyLayerStyleAlgorithm::initAlgorithm( const QVariantMap & )
{
  addParameter( new QgsProcessingParameterMapLayer( u"INPUT"_s, QObject::tr( "Layer" ) ) );

  auto styleParam = std::make_unique<QgsProcessingParameterFile>( u"STYLE"_s, QObject::tr( "Style file" ), Qgis::ProcessingFileParameterBehavior::File, u"qml"_s );
  styleParam->setHelp( QObject::tr( "Path to the .qml file of the style" ) );
  addParameter( styleParam.release() );

  auto saveDefaultParam = new QgsProcessingParameterBoolean( u"SAVE_AS_DEFAULT"_s, QObject::tr( "Save as default style for layer" ), false );
  saveDefaultParam->setHelp(
    QObject::tr( "If checked, the style will also be saved as the default style for the layer's data source." )
    + "\n\n"
    + QObject::tr( "By default, the style will be saved to the layer's database whenever supported." )
  );
  addParameter( saveDefaultParam );

  auto saveDatabaseStyleNameParam = new QgsProcessingParameterString( u"DB_STYLE_NAME"_s, QObject::tr( "Save style to database as" ), QVariant(), false, true );
  saveDatabaseStyleNameParam->setFlags( saveDatabaseStyleNameParam->flags() | Qgis::ProcessingParameterFlag::Advanced );
  saveDatabaseStyleNameParam->setHelp( QObject::tr( "Optionally allows the style to be saved to the layer's database source as a named style. This is only available for supported database providers." ) );
  addParameter( saveDatabaseStyleNameParam );

  addOutput( new QgsProcessingOutputMapLayer( u"OUTPUT"_s, QObject::tr( "Styled" ) ) );
}

bool QgsApplyLayerStyleAlgorithm::prepareAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  QgsMapLayer *layer = parameterAsLayer( parameters, u"INPUT"_s, context );
  const QString style = parameterAsFile( parameters, u"STYLE"_s, context );
  const bool saveAsDefault = parameterAsBoolean( parameters, u"SAVE_AS_DEFAULT"_s, context );
  const QString databaseStyleName = parameterAsString( parameters, u"DB_STYLE_NAME"_s, context );

  if ( !layer )
    throw QgsProcessingException( QObject::tr( "Invalid input layer" ) );

  mLayerId = layer->id();

  if ( context.sourceIsIntermediateModelOutput( parameters.value( u"INPUT"_s ) ) )
  {
    feedback->reportError(
      QObject::tr( "This layer is an intermediate output in the model only, which will be discarded when the model finishes. The style should be applied to a final output from the model instead." )
    );
  }

  bool ok = false;
  const QString msg = layer->loadNamedStyle( style, ok, true );
  if ( !ok )
  {
    throw QgsProcessingException( QObject::tr( "Failed to apply style. Error: %1" ).arg( msg ) );
  }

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

QVariantMap QgsApplyLayerStyleAlgorithm::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback * )
{
  Q_UNUSED( parameters );
  Q_UNUSED( context );

  QVariantMap results;
  results.insert( u"OUTPUT"_s, mLayerId );
  return results;
}

///@endcond
