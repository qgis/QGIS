/***************************************************************************
                         qgsalgorithmrandomextract.cpp
                         ---------------------
    begin                : December 2019
    copyright            : (C) 2019 by Alexander Bruy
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

#include "qgsalgorithmrandomextract.h"

#include <random>

#include "qgsvectorlayer.h"

#include <QString>

using namespace Qt::StringLiterals;

///@cond PRIVATE

void QgsRandomExtractSelectAlgorithmBase::sampleFeatureIds( QgsFeatureSource *source, const long long count, QgsProcessingFeedback *feedback )
{
  // Build a list of all feature ids
  QgsFeatureIterator fit = source->getFeatures( QgsFeatureRequest().setFlags( Qgis::FeatureRequestFlag::NoGeometry ).setNoAttributes() );
  std::vector<QgsFeatureId> allFeats;
  allFeats.reserve( count );
  QgsFeature f;
  feedback->pushInfo( QObject::tr( "Building list of all features..." ) );
  while ( fit.nextFeature( f ) )
  {
    if ( feedback->isCanceled() )
      return;
    allFeats.push_back( f.id() );
  }

  // initialize random engine
  std::random_device randomDevice;
  std::mt19937 mersenneTwister( randomDevice() );
  std::uniform_int_distribution<size_t> fidsDistribution;

  // If the number of features to select is greater than half the total number of features
  // we will instead randomly select features to *exclude* from the output layer
  const std::size_t actualFeatureCount = allFeats.size();
  std::size_t shuffledFeatureCount = count;
  bool invertSelection = static_cast<std::size_t>( count ) > actualFeatureCount / 2;
  if ( invertSelection )
    shuffledFeatureCount = actualFeatureCount - count;

  std::size_t nb = actualFeatureCount;

  // Shuffle <number> features at the start of the iterator
  feedback->pushInfo( QObject::tr( "Randomly selecting %1 features" ).arg( count ) );
  auto cursor = allFeats.begin();
  using difference_type = std::vector<QgsFeatureId>::difference_type;
  while ( shuffledFeatureCount-- )
  {
    if ( feedback->isCanceled() )
      return;

    // Update the distribution to match the number of unshuffled features
    fidsDistribution.param( std::uniform_int_distribution<size_t>::param_type( 0, nb - 1 ) );
    // Swap the current feature with a random one
    std::swap( *cursor, *( cursor + static_cast<difference_type>( fidsDistribution( mersenneTwister ) ) ) );
    // Move the cursor to the next feature
    ++cursor;

    // Decrement the number of unshuffled features
    --nb;
  }

  // Insert the selected features into a QgsFeatureIds set
  if ( invertSelection )
    for ( auto it = cursor; it != allFeats.end(); ++it )
      mSelectedFeatureIds.insert( *it );
  else
    for ( auto it = allFeats.begin(); it != cursor; ++it )
      mSelectedFeatureIds.insert( *it );
}

QString QgsRandomExtractSelectAlgorithmBase::group() const
{
  return QObject::tr( "Vector selection" );
}

QString QgsRandomExtractSelectAlgorithmBase::groupId() const
{
  return u"vectorselection"_s;
}

// Random extract algorithm

QString QgsRandomExtractAlgorithm::name() const
{
  return u"randomextract"_s;
}

QString QgsRandomExtractAlgorithm::displayName() const
{
  return QObject::tr( "Random extract" );
}

QStringList QgsRandomExtractAlgorithm::tags() const
{
  return QObject::tr( "extract,filter,random,number,percentage" ).split( ',' );
}

QString QgsRandomExtractAlgorithm::shortDescription() const
{
  return QObject::tr( "Generates a vector layer that contains only a random subset of the features in an input layer." );
}

QString QgsRandomExtractAlgorithm::shortHelpString() const
{
  return QObject::tr(
    "This algorithm takes a vector layer and generates a new one that contains only a subset "
    "of the features in the input layer.\n\n"
    "The subset is defined randomly, using a percentage or count value to define the total number "
    "of features in the subset."
  );
}

Qgis::ProcessingAlgorithmDocumentationFlags QgsRandomExtractAlgorithm::documentationFlags() const
{
  return Qgis::ProcessingAlgorithmDocumentationFlag::RegeneratesPrimaryKey;
}

QgsRandomExtractAlgorithm *QgsRandomExtractAlgorithm::createInstance() const
{
  return new QgsRandomExtractAlgorithm();
}

void QgsRandomExtractAlgorithm::initAlgorithm( const QVariantMap & )
{
  addParameter( new QgsProcessingParameterFeatureSource( u"INPUT"_s, QObject::tr( "Input layer" ), QList<int>() << static_cast<int>( Qgis::ProcessingSourceType::Vector ) ) );

  auto methodParam
    = std::make_unique<QgsProcessingParameterEnum>( u"METHOD"_s, QObject::tr( "Method" ), QStringList() << QObject::tr( "Number of features" ) << QObject::tr( "Percentage of features" ), false, 0 );
  methodParam->setHelp( QObject::tr( "Random selection methods." ) );
  addParameter( methodParam.release() );

  auto numberParam = std::make_unique<QgsProcessingParameterNumber>( u"NUMBER"_s, QObject::tr( "Number/percentage of features" ), Qgis::ProcessingNumberParameterType::Double, 10, false, 0 );
  numberParam->setHelp( QObject::tr( "Number or percentage of features to select" ) );
  addParameter( numberParam.release() );

  addParameter( new QgsProcessingParameterFeatureSink( u"OUTPUT"_s, QObject::tr( "Extracted (random)" ) ) );
}

QVariantMap QgsRandomExtractAlgorithm::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  std::unique_ptr<QgsProcessingFeatureSource> source( parameterAsSource( parameters, u"INPUT"_s, context ) );
  if ( !source )
    throw QgsProcessingException( invalidSourceError( parameters, u"INPUT"_s ) );

  QString dest;
  std::unique_ptr<QgsFeatureSink> sink( parameterAsSink( parameters, u"OUTPUT"_s, context, dest, source->fields(), source->wkbType(), source->sourceCrs(), QgsFeatureSink::RegeneratePrimaryKey ) );
  if ( !sink )
    throw QgsProcessingException( invalidSinkError( parameters, u"OUTPUT"_s ) );

  const int method = parameterAsEnum( parameters, u"METHOD"_s, context );
  double number = parameterAsDouble( parameters, u"NUMBER"_s, context );
  const long long count = source->featureCount();

  if ( method == 0 )
  {
    // number of features
    if ( number > static_cast<double>( count ) )
      throw QgsProcessingException( QObject::tr( "Selected number is greater than feature count. Choose a lower value and try again." ) );
  }
  else
  {
    // percentage of features
    if ( number > 100 )
      throw QgsProcessingException( QObject::tr( "Percentage can't be greater than 100. Choose a lower value and try again." ) );

    number = std::ceil( number * static_cast<double>( count ) / 100 );
  }

  sampleFeatureIds( source.get(), static_cast<long long>( number ), feedback );

  feedback->pushInfo( QObject::tr( "Adding selected features" ) );
  QgsFeature f;
  QgsFeatureIterator fit = source->getFeatures( QgsFeatureRequest().setFilterFids( mSelectedFeatureIds ), Qgis::ProcessingFeatureSourceFlag::SkipGeometryValidityChecks );
  while ( fit.nextFeature( f ) )
  {
    if ( feedback->isCanceled() )
      return QVariantMap();

    if ( !sink->addFeature( f, QgsFeatureSink::FastInsert ) )
      throw QgsProcessingException( writeFeatureError( sink.get(), parameters, u"OUTPUT"_s ) );
    else
      feedback->featureAddedToSink( u"OUTPUT"_s );
  }

  sink->finalize();
  feedback->featureSinkFinalized( u"OUTPUT"_s );

  QVariantMap outputs;
  outputs.insert( u"OUTPUT"_s, dest );
  return outputs;
}

// Random selection algorithm

QString QgsRandomSelectionAlgorithm::name() const
{
  return u"randomselection"_s;
}

QString QgsRandomSelectionAlgorithm::displayName() const
{
  return QObject::tr( "Random selection" );
}

QStringList QgsRandomSelectionAlgorithm::tags() const
{
  return QObject::tr( "select,random,number,percentage" ).split( ',' );
}

QString QgsRandomSelectionAlgorithm::shortDescription() const
{
  return QObject::tr( "Randomly selects features from a vector layer." );
}

QString QgsRandomSelectionAlgorithm::shortHelpString() const
{
  return QObject::tr(
    "This algorithm takes a vector layer and selects a subset of its features. "
    "No new layer is generated by this algorithm.\n\n"
    "The subset is defined randomly, using a percentage or count value to define "
    "the total number of features in the subset."
  );
}

QgsRandomSelectionAlgorithm *QgsRandomSelectionAlgorithm::createInstance() const
{
  return new QgsRandomSelectionAlgorithm();
}

void QgsRandomSelectionAlgorithm::initAlgorithm( const QVariantMap & )
{
  addParameter( new QgsProcessingParameterVectorLayer( u"INPUT"_s, QObject::tr( "Input layer" ), QList<int>() << static_cast<int>( Qgis::ProcessingSourceType::Vector ) ) );

  auto methodParam
    = std::make_unique<QgsProcessingParameterEnum>( u"METHOD"_s, QObject::tr( "Method" ), QStringList() << QObject::tr( "Number of features" ) << QObject::tr( "Percentage of features" ), false, 0 );
  methodParam->setHelp( QObject::tr( "Random selection method." ) );
  addParameter( methodParam.release() );

  auto numberParam = std::make_unique<QgsProcessingParameterNumber>( u"NUMBER"_s, QObject::tr( "Number/percentage of features" ), Qgis::ProcessingNumberParameterType::Double, 10, false, 0 );
  numberParam->setHelp( QObject::tr( "Number or percentage of features to select" ) );
  addParameter( numberParam.release() );

  addOutput( new QgsProcessingOutputVectorLayer( u"OUTPUT"_s, QObject::tr( "Selected (random)" ) ) );
}

QVariantMap QgsRandomSelectionAlgorithm::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  mInput = parameters.value( u"INPUT"_s );
  mTargetLayer = parameterAsVectorLayer( parameters, u"INPUT"_s, context );

  if ( !mTargetLayer )
    throw QgsProcessingException( QObject::tr( "Could not load source layer for INPUT." ) );

  const int method = parameterAsEnum( parameters, u"METHOD"_s, context );
  double number = parameterAsDouble( parameters, u"NUMBER"_s, context );
  const long long count = mTargetLayer->featureCount();

  if ( method == 0 )
  {
    // number of features
    if ( number > static_cast<double>( count ) )
      throw QgsProcessingException( QObject::tr( "Selected number is greater than feature count. Choose a lower value and try again." ) );
  }
  else
  {
    // percentage of features
    if ( number > 100 )
      throw QgsProcessingException( QObject::tr( "Percentage can't be greater than 100. Choose a lower value and try again." ) );

    number = std::ceil( number * static_cast<double>( count ) / 100 );
  }

  // Insert the selected features into a QgsFeatureIds set
  sampleFeatureIds( mTargetLayer, static_cast<long long>( number ), feedback );

  return QVariantMap();
}

QVariantMap QgsRandomSelectionAlgorithm::postProcessAlgorithm( QgsProcessingContext &, QgsProcessingFeedback * )
{
  mTargetLayer->selectByIds( mSelectedFeatureIds );

  QVariantMap outputs;
  outputs.insert( u"OUTPUT"_s, mInput );
  return outputs;
}

///@endcond
