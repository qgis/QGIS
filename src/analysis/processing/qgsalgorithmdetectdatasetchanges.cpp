/***************************************************************************
                         qgsalgorithmdetectdatasetchanges.cpp
                         -----------------------------------------
    begin                : December 2019
    copyright            : (C) 2019 by Nyall Dawson
    email                : nyall dot dawson at gmail dot com
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qgsalgorithmdetectdatasetchanges.h"

#include "qgsgeometryfactory.h"
#include "qgsspatialindex.h"
#include "qgsvariantutils.h"
#include "qgsvectorlayer.h"

#include <QString>

using namespace Qt::StringLiterals;

///@cond PRIVATE

QString QgsDetectVectorChangesAlgorithm::name() const
{
  return u"detectvectorchanges"_s;
}

QString QgsDetectVectorChangesAlgorithm::displayName() const
{
  return QObject::tr( "Detect dataset changes" );
}

QStringList QgsDetectVectorChangesAlgorithm::tags() const
{
  return QObject::tr( "added,dropped,new,deleted,changed,modified,updated,features,geometries,difference,delta,revised,original,version" ).split( ',' );
}

QString QgsDetectVectorChangesAlgorithm::group() const
{
  return QObject::tr( "Vector general" );
}

QString QgsDetectVectorChangesAlgorithm::groupId() const
{
  return u"vectorgeneral"_s;
}

void QgsDetectVectorChangesAlgorithm::initAlgorithm( const QVariantMap & )
{
  auto originalParam = std::make_unique<QgsProcessingParameterFeatureSource>( u"ORIGINAL"_s, QObject::tr( "Original layer" ) );
  originalParam->setHelp( QObject::tr( "The vector layer considered as the original version" ) );
  addParameter( originalParam.release() );

  auto revisedParam = std::make_unique<QgsProcessingParameterFeatureSource>( u"REVISED"_s, QObject::tr( "Revised layer" ) );
  revisedParam->setHelp( QObject::tr( "The revised or modified vector layer." ) );
  addParameter( revisedParam.release() );

  auto uniqueIdParam = std::make_unique<QgsProcessingParameterField>( u"UNIQUE_ID"_s, QObject::tr( "Unique ID field" ), QVariant(), u"ORIGINAL"_s, Qgis::ProcessingFieldParameterDataType::Any, false, true );
  uniqueIdParam->setHelp( QObject::tr( "Field storing unique values for feature identification." ) );
  addParameter( uniqueIdParam.release() );

  auto compareAttributesParam = std::make_unique<
    QgsProcessingParameterField>( u"COMPARE_ATTRIBUTES"_s, QObject::tr( "Attributes to compare (or none to compare geometry only)" ), QVariant(), u"ORIGINAL"_s, Qgis::ProcessingFieldParameterDataType::Any, true, true );
  compareAttributesParam->setDefaultToAllFields( true );
  compareAttributesParam->setHelp( QObject::tr( "Attributes to consider for match. By default, all attributes are compared." ) );
  addParameter( compareAttributesParam.release() );

  auto useGeometryParam = std::make_unique<QgsProcessingParameterBoolean>( u"USE_GEOMETRY"_s, QObject::tr( "Use geometry for comparison" ), true );
  useGeometryParam->setHelp( QObject::tr( "If unchecked, only attributes are compared." ) );
  addParameter( useGeometryParam.release() );

  std::unique_ptr<QgsProcessingParameterDefinition> matchTypeParam = std::make_unique<
    QgsProcessingParameterEnum>( u"MATCH_TYPE"_s, QObject::tr( "Geometry comparison behavior" ), QStringList() << QObject::tr( "Exact Match" ) << QObject::tr( "Tolerant Match (Topological Equality)" ), false, 1 );
  matchTypeParam->setFlags( matchTypeParam->flags() | Qgis::ProcessingParameterFlag::Advanced );
  matchTypeParam->setHelp(
    QObject::tr( "Defines the criteria for comparison of geometries. Exact match includes the order and vertices count of geometries, tolerant match only requires the geometries to be topologically equal." )
  );
  addParameter( matchTypeParam.release() );

  auto unchangedParam = std::make_unique<QgsProcessingParameterFeatureSink>( u"UNCHANGED"_s, QObject::tr( "Unchanged features" ), Qgis::ProcessingSourceType::VectorAnyGeometry, QVariant(), true, true );
  unchangedParam->setHelp( QObject::tr( "Specify the output vector layer containing the unchanged features." ) );
  addParameter( unchangedParam.release() );

  auto addedParam = std::make_unique<QgsProcessingParameterFeatureSink>( u"ADDED"_s, QObject::tr( "Added features" ), Qgis::ProcessingSourceType::VectorAnyGeometry, QVariant(), true, true );
  addedParam->setHelp( QObject::tr( "Specify the output vector layer containing the added features." ) );
  addParameter( addedParam.release() );

  auto deletedParam = std::make_unique<QgsProcessingParameterFeatureSink>( u"DELETED"_s, QObject::tr( "Deleted features" ), Qgis::ProcessingSourceType::VectorAnyGeometry, QVariant(), true, true );
  deletedParam->setHelp( QObject::tr( "Specify the output vector layer containing the deleted features." ) );
  addParameter( deletedParam.release() );

  auto changedParam = std::make_unique<QgsProcessingParameterFeatureSink>( u"CHANGED"_s, QObject::tr( "Changed features" ), Qgis::ProcessingSourceType::VectorAnyGeometry, QVariant(), true, true );
  changedParam->setHelp( QObject::tr( "Specify the output vector layer containing the revised version of each changed feature." ) );
  addParameter( changedParam.release() );

  addOutput( new QgsProcessingOutputNumber( u"UNCHANGED_COUNT"_s, QObject::tr( "Count of unchanged features" ) ) );
  addOutput( new QgsProcessingOutputNumber( u"ADDED_COUNT"_s, QObject::tr( "Count of features added in revised layer" ) ) );
  addOutput( new QgsProcessingOutputNumber( u"DELETED_COUNT"_s, QObject::tr( "Count of features deleted from original layer" ) ) );
  addOutput( new QgsProcessingOutputNumber( u"CHANGED_COUNT"_s, QObject::tr( "Count of features changed in revised layer" ) ) );
}

QString QgsDetectVectorChangesAlgorithm::shortHelpString() const
{
  return QObject::tr(
    "This algorithm compares two vector layers, and determines which features are unchanged, added, deleted or changed between "
    "the two. It is designed for comparing two different versions of the same dataset.\n\n"
    "If a Unique ID field is set, features from the original and revised layers are matched using the value of this field. "
    "Matched features are then compared and considered either unchanged or changed. Added and Deleted Features are reported "
    "from features missing in one layer or the other.\n\n"
    "If no Unique ID field is set, features are matched by comparing their geometries and attributes. A feature "
    "which has been modified will be reported as deleted from the original layer and added to the revised layer.\n\n"
    "When comparing features, geometry can also be used for the comparison if the Use Geometry for Comparison option is enabled. "
    "Depending on the Geometry Comparison Behavior setting, the comparison will either be made using an exact comparison (where "
    "geometries must be an exact match for each other, including the order and count of vertices) or a topological "
    "comparison only (where geometries are considered equal if all of their component edges overlap. E.g. "
    "lines with the same vertex locations but opposite direction will be considered equal by this method). If the topological "
    "comparison is selected then any z or m values present in the geometries will not be compared.\n\n"
    "By default, the algorithm compares all attributes from the original and revised features. If the Attributes to Consider for Match "
    "parameter is changed, then only the selected attributes will be compared (e.g. allowing users to ignore a timestamp or ID field "
    "which is expected to change between the revisions).\n\n"
    "If no Unique ID field is set and any features in the original or revised layers do not have an associated geometry, then care must be taken to ensure "
    "that these features have a unique set of attributes selected for comparison. If this condition is not met, warnings will be "
    "raised and the resultant outputs may be misleading.\n\n"
    "The algorithm outputs four layers, one containing all features which are considered to be unchanged between the revisions, "
    "one containing features deleted from the original layer which are not present in the revised layer, one containing features "
    "added to the revised layer which are not present in the original layer, and one containing the revised version of features "
    "which have changed. Changed features are only detected when a Unique ID field is set."
  );
}

QString QgsDetectVectorChangesAlgorithm::shortDescription() const
{
  return QObject::tr( "Calculates features which are unchanged, added, deleted or changed between two dataset versions." );
}

QgsDetectVectorChangesAlgorithm *QgsDetectVectorChangesAlgorithm::createInstance() const
{
  return new QgsDetectVectorChangesAlgorithm();
}

bool QgsDetectVectorChangesAlgorithm::prepareAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  mOriginal = parameterAsSource( parameters, u"ORIGINAL"_s, context );
  if ( !mOriginal )
    throw QgsProcessingException( invalidSourceError( parameters, u"ORIGINAL"_s ) );

  mRevised = parameterAsSource( parameters, u"REVISED"_s, context );
  if ( !mRevised )
    throw QgsProcessingException( invalidSourceError( parameters, u"REVISED"_s ) );

  mUseGeometry = parameterAsBool( parameters, u"USE_GEOMETRY"_s, context );
  mMatchType = static_cast<GeometryMatchType>( parameterAsEnum( parameters, u"MATCH_TYPE"_s, context ) );

  if ( mUseGeometry )
  {
    switch ( mMatchType )
    {
      case Exact:
        if ( mOriginal->wkbType() != mRevised->wkbType() )
          throw QgsProcessingException(
            QObject::tr( "Geometry type of revised layer (%1) does not match the original layer (%2). Consider using the \"Tolerant Match\" option instead." )
              .arg( QgsWkbTypes::displayString( mRevised->wkbType() ), QgsWkbTypes::displayString( mOriginal->wkbType() ) )
          );
        break;

      case Topological:
        if ( QgsWkbTypes::geometryType( mOriginal->wkbType() ) != QgsWkbTypes::geometryType( mRevised->wkbType() ) )
          throw QgsProcessingException(
            QObject::tr( "Geometry type of revised layer (%1) does not match the original layer (%2)" )
              .arg( QgsWkbTypes::geometryDisplayString( QgsWkbTypes::geometryType( mRevised->wkbType() ) ), QgsWkbTypes::geometryDisplayString( QgsWkbTypes::geometryType( mOriginal->wkbType() ) ) )
          );
        break;
    }

    if ( mOriginal->sourceCrs() != mRevised->sourceCrs() )
      feedback->reportError(
        QObject::tr( "CRS for revised layer (%1) does not match the original layer (%2) - reprojection accuracy may affect geometry matching" )
          .arg( mOriginal->sourceCrs().userFriendlyIdentifier(), mRevised->sourceCrs().userFriendlyIdentifier() ),
        false
      );
  }

  mUniqueIdField = parameterAsString( parameters, u"UNIQUE_ID"_s, context );
  if ( !mUniqueIdField.isEmpty() )
  {
    mOriginalUniqueIdIndex = mOriginal->fields().lookupField( mUniqueIdField );
    if ( mOriginalUniqueIdIndex < 0 )
      throw QgsProcessingException( QObject::tr( "Original layer missing selected unique ID field: %1" ).arg( mUniqueIdField ) );

    mRevisedUniqueIdIndex = mRevised->fields().lookupField( mUniqueIdField );
    if ( mRevisedUniqueIdIndex < 0 )
      throw QgsProcessingException( QObject::tr( "Revised layer missing selected unique ID field: %1" ).arg( mUniqueIdField ) );
  }

  mFieldsToCompare = parameterAsStrings( parameters, u"COMPARE_ATTRIBUTES"_s, context );
  if ( !mUniqueIdField.isEmpty() )
    mFieldsToCompare.removeAll( mUniqueIdField );

  mOriginalFieldsToCompareIndices.reserve( mFieldsToCompare.size() );
  mRevisedFieldsToCompareIndices.reserve( mFieldsToCompare.size() );
  QStringList missingOriginalFields;
  QStringList missingRevisedFields;
  for ( const QString &field : mFieldsToCompare )
  {
    const int originalIndex = mOriginal->fields().lookupField( field );
    mOriginalFieldsToCompareIndices.append( originalIndex );
    if ( originalIndex < 0 )
      missingOriginalFields << field;

    const int revisedIndex = mRevised->fields().lookupField( field );
    if ( revisedIndex < 0 )
      missingRevisedFields << field;
    mRevisedFieldsToCompareIndices.append( revisedIndex );
  }

  if ( !missingOriginalFields.empty() )
    throw QgsProcessingException( QObject::tr( "Original layer missing selected comparison attributes: %1" ).arg( missingOriginalFields.join( ',' ) ) );
  if ( !missingRevisedFields.empty() )
    throw QgsProcessingException( QObject::tr( "Revised layer missing selected comparison attributes: %1" ).arg( missingRevisedFields.join( ',' ) ) );

  if ( !mUseGeometry && mFieldsToCompare.empty() )
    throw QgsProcessingException( QObject::tr( "At least one attribute must be selected for comparison when geometries are not compared" ) );

  return true;
}

QVariantMap QgsDetectVectorChangesAlgorithm::processAlgorithm( const QVariantMap &parameters, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  QString unchangedDestId;
  std::unique_ptr<QgsFeatureSink> unchangedSink( parameterAsSink( parameters, u"UNCHANGED"_s, context, unchangedDestId, mOriginal->fields(), mOriginal->wkbType(), mOriginal->sourceCrs() ) );
  if ( !unchangedSink && parameters.value( u"UNCHANGED"_s ).isValid() )
    throw QgsProcessingException( invalidSinkError( parameters, u"UNCHANGED"_s ) );

  QString addedDestId;
  std::unique_ptr<QgsFeatureSink> addedSink( parameterAsSink( parameters, u"ADDED"_s, context, addedDestId, mRevised->fields(), mRevised->wkbType(), mRevised->sourceCrs() ) );
  if ( !addedSink && parameters.value( u"ADDED"_s ).isValid() )
    throw QgsProcessingException( invalidSinkError( parameters, u"ADDED"_s ) );

  QString deletedDestId;
  std::unique_ptr<QgsFeatureSink> deletedSink( parameterAsSink( parameters, u"DELETED"_s, context, deletedDestId, mOriginal->fields(), mOriginal->wkbType(), mOriginal->sourceCrs() ) );
  if ( !deletedSink && parameters.value( u"DELETED"_s ).isValid() )
    throw QgsProcessingException( invalidSinkError( parameters, u"DELETED"_s ) );

  QString changedDestId;
  std::unique_ptr<QgsFeatureSink> changedSink( parameterAsSink( parameters, u"CHANGED"_s, context, changedDestId, mRevised->fields(), mRevised->wkbType(), mRevised->sourceCrs() ) );
  if ( !changedSink && parameters.value( u"CHANGED"_s ).isValid() )
    throw QgsProcessingException( invalidSinkError( parameters, u"CHANGED"_s ) );

  QgsFeatureIterator it;
  double step = 0;
  long current = 0;

  QgsAttributes attrs;
  attrs.resize( mFieldsToCompare.size() );

  QHash<QgsFeatureId, QgsGeometry> originalGeometries;
  QList<QgsFeatureId> emptyGeometryIds;
  QSet<QgsFeatureId> unchangedOriginalIds;
  QSet<QgsFeatureId> changedOriginalIds;
  QSet<QgsFeatureId> addedRevisedIds;
  QSet<QgsFeatureId> changedRevisedIds;

  if ( mUniqueIdField.isEmpty() && mUseGeometry )
  {
    // first iteration: we loop through the entire original layer, building up a spatial index of ALL original geometries
    // and collecting the original geometries themselves along with the attributes to compare
    QgsFeatureRequest request;
    request.setSubsetOfAttributes( mOriginalFieldsToCompareIndices );

    it = mOriginal->getFeatures( request );

    step = mOriginal->featureCount() > 0 ? 100.0 / mOriginal->featureCount() : 0;
    QHash<QgsFeatureId, QgsAttributes> originalAttributes;
    QHash<QgsAttributes, QgsFeatureId> originalNullGeometryAttributes;
    QHash<QgsAttributes, QgsFeatureId> originalEmptyGeometryAttributes;

    const QgsSpatialIndex index( it, [&]( const QgsFeature &f ) -> bool {
      if ( feedback->isCanceled() )
        return false;

      if ( !mFieldsToCompare.empty() )
      {
        int idx = 0;
        for ( const int field : mOriginalFieldsToCompareIndices )
        {
          attrs[idx++] = f.attributes().at( field );
        }
        originalAttributes.insert( f.id(), attrs );
      }

      if ( f.hasGeometry() && !f.geometry().isEmpty() )
      {
        originalGeometries.insert( f.id(), f.geometry() );
      }
      else if ( f.hasGeometry() && f.geometry().isEmpty() )
      {
        auto emptyGeomIt = originalEmptyGeometryAttributes.constFind( attrs );
        if ( emptyGeomIt != originalEmptyGeometryAttributes.constEnd() )
        {
          feedback->reportError(
            QObject::tr(
              "A non-unique set of comparison attributes was found for "
              "one or more features with EMPTY geometries - results may be misleading (features %1 and %2)"
            )
              .arg( f.id() )
              .arg( emptyGeomIt.value() )
          );
        }
        else
        {
          originalEmptyGeometryAttributes.insert( attrs, f.id() );
        }
      }
      else // no geometry
      {
        if ( originalNullGeometryAttributes.contains( attrs ) )
        {
          feedback->reportError(
            QObject::tr(
              "A non-unique set of comparison attributes was found for "
              "one or more features without geometries - results may be misleading (features %1 and %2)"
            )
              .arg( f.id() )
              .arg( originalNullGeometryAttributes.value( attrs ) )
          );
        }
        else
        {
          originalNullGeometryAttributes.insert( attrs, f.id() );
        }
      }

      // overall this loop takes about 10% of time
      current++;
      feedback->setProgress( 0.10 * current * step );
      return true;
    } );

    current = 0;

    // second iteration: we loop through ALL revised features, checking whether each is a match for a geometry from the
    // original set. If so, check if the feature is unchanged. If there's no match with the original features, we mark it as an "added" feature
    step = mRevised->featureCount() > 0 ? 100.0 / mRevised->featureCount() : 0;
    QgsFeatureRequest revisedRequest = QgsFeatureRequest().setDestinationCrs( mOriginal->sourceCrs(), context.transformContext() );
    revisedRequest.setSubsetOfAttributes( mRevisedFieldsToCompareIndices );
    it = mRevised->getFeatures( revisedRequest );
    QgsFeature revisedFeature;
    while ( it.nextFeature( revisedFeature ) )
    {
      if ( feedback->isCanceled() )
        break;

      int idx = 0;
      for ( const int field : mRevisedFieldsToCompareIndices )
      {
        attrs[idx++] = revisedFeature.attributes().at( field );
      }

      bool matched = false;

      if ( !revisedFeature.hasGeometry() )
      {
        if ( originalNullGeometryAttributes.contains( attrs ) )
        {
          // found a match for feature
          unchangedOriginalIds.insert( originalNullGeometryAttributes.value( attrs ) );
          matched = true;
        }
      }
      else if ( revisedFeature.hasGeometry() && revisedFeature.geometry().isEmpty() )
      {
        auto emptyIt = originalEmptyGeometryAttributes.constFind( attrs );
        if ( emptyIt != originalEmptyGeometryAttributes.constEnd() )
        {
          // found a match for feature
          unchangedOriginalIds.insert( emptyIt.value() );
          matched = true;
        }
      }
      else // revised feature has non-empty geometry
      {
        // can we match this feature?
        const QList<QgsFeatureId> candidates = index.intersects( revisedFeature.geometry().boundingBox() );

        // lazy evaluate -- there may be NO candidates!
        QgsGeometry revised;

        for ( const QgsFeatureId candidateId : candidates )
        {
          if ( unchangedOriginalIds.contains( candidateId ) )
          {
            // already matched this original feature
            continue;
          }

          // attribute comparison is faster to do first, if desired
          if ( !mFieldsToCompare.empty() )
          {
            if ( attrs != originalAttributes[candidateId] )
            {
              // attributes don't match, so candidates is not a match
              continue;
            }
          }

          QgsGeometry original = originalGeometries.value( candidateId );
          // lazy evaluation
          if ( revised.isNull() )
          {
            revised = revisedFeature.geometry();
            // drop z/m if not wanted for match
            switch ( mMatchType )
            {
              case Topological:
              {
                revised.get()->dropMValue();
                revised.get()->dropZValue();
                original.get()->dropMValue();
                original.get()->dropZValue();
                break;
              }

              case Exact:
                break;
            }
          }

          bool geometryMatch = false;
          switch ( mMatchType )
          {
            case Topological:
            {
              geometryMatch = revised.isTopologicallyEqual( original );
              break;
            }

            case Exact:
              geometryMatch = revised.isExactlyEqual( original );
              break;
          }

          if ( geometryMatch )
          {
            // candidate is a match for feature
            unchangedOriginalIds.insert( candidateId );
            matched = true;
            break;
          }
        }
      }

      if ( !matched )
      {
        // new feature
        addedRevisedIds.insert( revisedFeature.id() );
      }

      current++;
      feedback->setProgress( 0.70 * current * step + 10 ); // takes about 70% of time
    }

    emptyGeometryIds = originalEmptyGeometryAttributes.values();
  }
  else
  {
    // features are matched using a key,
    // which is either the unique ID
    // or (when geometries are not compared) the set of attributes to compare
    QHash<QgsAttributes, QList<QgsFeatureId>> originalIdsByKey;
    QHash<QgsFeatureId, QgsAttributes> originalAttributes;
    long originalNullIdCount = 0;
    long originalDuplicateIdCount = 0;

    // iterator over original layer, collect feature ids for each feature along with the
    // geometries and attributes to compare
    QList<int> originalAttributeIndices = mOriginalFieldsToCompareIndices;
    if ( mOriginalUniqueIdIndex >= 0 )
      originalAttributeIndices << mOriginalUniqueIdIndex;
    QgsFeatureRequest request;
    request.setSubsetOfAttributes( originalAttributeIndices );
    if ( !mUseGeometry )
      request.setFlags( Qgis::FeatureRequestFlag::NoGeometry );

    it = mOriginal->getFeatures( request );

    step = mOriginal->featureCount() > 0 ? 100.0 / mOriginal->featureCount() : 0;
    QgsFeature originalFeature;
    while ( it.nextFeature( originalFeature ) )
    {
      if ( feedback->isCanceled() )
        break;

      int idx = 0;
      for ( const int field : mOriginalFieldsToCompareIndices )
      {
        attrs[idx++] = originalFeature.attributes().at( field );
      }

      if ( mUseGeometry && originalFeature.hasGeometry() )
        originalGeometries.insert( originalFeature.id(), originalFeature.geometry() );

      if ( mUniqueIdField.isEmpty() )
      {
        originalIdsByKey[attrs].append( originalFeature.id() );
      }
      else
      {
        // unique IDs are compared as strings to avoid comparison issues
        const QVariant id = originalFeature.attribute( mOriginalUniqueIdIndex );
        if ( QgsVariantUtils::isNull( id ) )
        {
          originalNullIdCount++;
        }
        else
        {
          QList<QgsFeatureId> &ids = originalIdsByKey[QgsAttributes() << id.toString()];
          if ( !ids.isEmpty() )
            originalDuplicateIdCount++;
          ids.append( originalFeature.id() );
          originalAttributes.insert( originalFeature.id(), attrs );
        }
      }

      current++;
      feedback->setProgress( 0.10 * current * step );
    }

    if ( originalNullIdCount > 0 )
      feedback->reportError( QObject::tr( "%n feature(s) in the original layer have a NULL unique ID and were considered as deleted", nullptr, originalNullIdCount ) );
    if ( originalDuplicateIdCount > 0 )
      feedback->reportError( QObject::tr( "%n feature(s) in the original layer have a non-unique ID - results may be misleading", nullptr, originalDuplicateIdCount ) );

    current = 0;
    long revisedNullIdCount = 0;
    long revisedDuplicateIdCount = 0;

    // second iteration: we loop through ALL revised features, looking for an original feature with the same key. Without
    // a unique ID the key contains all compared attributes, so a match means the feature is unchanged. With a unique ID
    // we then compare the attributes and geometries to determine whether the feature is unchanged or changed.
    // If there's no match with the original features, we mark it as an "added" feature
    step = mRevised->featureCount() > 0 ? 100.0 / mRevised->featureCount() : 0;
    QList<int> revisedAttributeIndices = mRevisedFieldsToCompareIndices;
    if ( mRevisedUniqueIdIndex >= 0 )
      revisedAttributeIndices << mRevisedUniqueIdIndex;
    QgsFeatureRequest revisedRequest;
    revisedRequest.setSubsetOfAttributes( revisedAttributeIndices );
    if ( mUseGeometry )
      revisedRequest.setDestinationCrs( mOriginal->sourceCrs(), context.transformContext() );
    else
      revisedRequest.setFlags( Qgis::FeatureRequestFlag::NoGeometry );

    it = mRevised->getFeatures( revisedRequest );
    QgsFeature revisedFeature;
    while ( it.nextFeature( revisedFeature ) )
    {
      if ( feedback->isCanceled() )
        break;

      int idx = 0;
      for ( const int field : mRevisedFieldsToCompareIndices )
      {
        attrs[idx++] = revisedFeature.attributes().at( field );
      }

      auto keyIt = originalIdsByKey.end();
      if ( mUniqueIdField.isEmpty() )
      {
        keyIt = originalIdsByKey.find( attrs );
      }
      else
      {
        const QVariant id = revisedFeature.attribute( mRevisedUniqueIdIndex );
        if ( QgsVariantUtils::isNull( id ) )
          revisedNullIdCount++;
        else
          keyIt = originalIdsByKey.find( QgsAttributes() << id.toString() );
      }

      if ( keyIt == originalIdsByKey.end() || keyIt.value().isEmpty() )
      {
        if ( keyIt != originalIdsByKey.end() && !mUniqueIdField.isEmpty() )
          revisedDuplicateIdCount++;

        // new feature
        addedRevisedIds.insert( revisedFeature.id() );
      }
      else
      {
        const QgsFeatureId originalId = keyIt.value().takeFirst();

        bool unchanged = true;
        if ( !mUniqueIdField.isEmpty() )
        {
          const QgsAttributes original = originalAttributes.value( originalId );
          unchanged = std::equal( original.constBegin(), original.constEnd(), attrs.constBegin(), attrs.constEnd(), qgsVariantEqual );

          if ( unchanged && mUseGeometry )
            unchanged = geometriesAreEqual( originalGeometries.value( originalId ), revisedFeature.geometry() );
        }

        if ( unchanged )
        {
          unchangedOriginalIds.insert( originalId );
        }
        else
        {
          changedOriginalIds.insert( originalId );
          changedRevisedIds.insert( revisedFeature.id() );
        }
      }

      current++;
      feedback->setProgress( 0.70 * current * step + 10 ); // takes about 70% of time
    }

    if ( revisedNullIdCount > 0 )
      feedback->reportError( QObject::tr( "%n feature(s) in the revised layer have a NULL unique ID", nullptr, revisedNullIdCount ) );
    if ( revisedDuplicateIdCount > 0 )
      feedback->reportError( QObject::tr( "%n feature(s) in the revised layer have a non-unique ID", nullptr, revisedDuplicateIdCount ) );
  }

  // third iteration: iterate back over the original features, and direct them to the appropriate sink.
  // If they were marked as unchanged during the second iteration, we put them in the unchanged sink. Changed features
  // are written from the revised layer during the fourth iteration, and all remaining features are placed into the deleted sink.
  step = mOriginal->featureCount() > 0 ? 100.0 / mOriginal->featureCount() : 0;

  QgsFeatureRequest request;
  // geometries have already been fetched during the first iteration
  if ( mUseGeometry )
    request.setFlags( Qgis::FeatureRequestFlag::NoGeometry );
  it = mOriginal->getFeatures( request );
  current = 0;
  long deleted = 0;
  QgsFeature f;
  QgsGeometry g;

  while ( it.nextFeature( f ) )
  {
    if ( feedback->isCanceled() )
      break;

    if ( mUseGeometry )
    {
      // attempt to use already fetched geometry or use Null/Empty geometry
      g = originalGeometries.value( f.id(), QgsGeometry() );
      if ( g.isNull() && emptyGeometryIds.contains( f.id() ) )
      {
        g = QgsGeometry( QgsGeometryFactory::geomFromWkbType( mOriginal->wkbType() ) );
      }
      f.setGeometry( g );
    }

    if ( unchangedOriginalIds.contains( f.id() ) )
    {
      // unchanged
      if ( unchangedSink )
      {
        if ( !unchangedSink->addFeature( f, QgsFeatureSink::FastInsert ) )
          throw QgsProcessingException( writeFeatureError( unchangedSink.get(), parameters, u"UNCHANGED"_s ) );
        else
          feedback->featureAddedToSink( u"UNCHANGED"_s );
      }
    }
    else if ( !changedOriginalIds.contains( f.id() ) )
    {
      // deleted feature
      if ( deletedSink )
      {
        if ( !deletedSink->addFeature( f, QgsFeatureSink::FastInsert ) )
          throw QgsProcessingException( writeFeatureError( deletedSink.get(), parameters, u"DELETED"_s ) );
        else
          feedback->featureAddedToSink( u"DELETED"_s );
      }
      deleted++;
    }

    current++;
    feedback->setProgress( 0.10 * current * step + 80 ); // takes about 10% of time
  }

  // forth iteration: collect all added and changed features and add them to the added and changed sinks
  // NOTE: while we could potentially do this as part of the second iteration and save some time, we instead
  // do this here using a brand new request because the second iteration
  // is fetching reprojected features and we ideally want geometries from the revised layer's actual CRS only here!
  // also, the second iteration is only fetching the actual attributes used in the comparison, whereas we want
  // to include all attributes in the "added" and "changed" outputs
  QgsFeatureIds revisedIdsToFetch;
  if ( addedSink )
    revisedIdsToFetch.unite( addedRevisedIds );
  if ( changedSink )
    revisedIdsToFetch.unite( changedRevisedIds );
  if ( !revisedIdsToFetch.isEmpty() )
  {
    step = 100.0 / revisedIdsToFetch.size();
    it = mRevised->getFeatures( QgsFeatureRequest().setFilterFids( revisedIdsToFetch ) );
    current = 0;
    while ( it.nextFeature( f ) )
    {
      if ( feedback->isCanceled() )
        break;

      if ( addedRevisedIds.contains( f.id() ) )
      {
        // added feature
        if ( !addedSink->addFeature( f, QgsFeatureSink::FastInsert ) )
          throw QgsProcessingException( writeFeatureError( addedSink.get(), parameters, u"ADDED"_s ) );
        else
          feedback->featureAddedToSink( u"ADDED"_s );
      }
      else
      {
        // changed feature
        if ( !changedSink->addFeature( f, QgsFeatureSink::FastInsert ) )
          throw QgsProcessingException( writeFeatureError( changedSink.get(), parameters, u"CHANGED"_s ) );
        else
          feedback->featureAddedToSink( u"CHANGED"_s );
      }

      current++;
      feedback->setProgress( 0.10 * current * step + 90 ); // takes about 10% of time
    }
  }
  feedback->setProgress( 100 );

  feedback->pushInfo( QObject::tr( "%n feature(s) unchanged", nullptr, unchangedOriginalIds.size() ) );
  feedback->pushInfo( QObject::tr( "%n feature(s) added", nullptr, addedRevisedIds.size() ) );
  feedback->pushInfo( QObject::tr( "%n feature(s) deleted", nullptr, deleted ) );
  if ( !mUniqueIdField.isEmpty() )
    feedback->pushInfo( QObject::tr( "%n feature(s) changed", nullptr, changedRevisedIds.size() ) );

  if ( unchangedSink )
  {
    unchangedSink->finalize();
    feedback->featureSinkFinalized( u"UNCHANGED"_s );
  }
  if ( addedSink )
  {
    addedSink->finalize();
    feedback->featureSinkFinalized( u"ADDED"_s );
  }
  if ( deletedSink )
  {
    deletedSink->finalize();
    feedback->featureSinkFinalized( u"DELETED"_s );
  }
  if ( changedSink )
  {
    changedSink->finalize();
    feedback->featureSinkFinalized( u"CHANGED"_s );
  }

  QVariantMap outputs;
  outputs.insert( u"UNCHANGED"_s, unchangedDestId );
  outputs.insert( u"ADDED"_s, addedDestId );
  outputs.insert( u"DELETED"_s, deletedDestId );
  outputs.insert( u"CHANGED"_s, changedDestId );
  outputs.insert( u"UNCHANGED_COUNT"_s, static_cast<long long>( unchangedOriginalIds.size() ) );
  outputs.insert( u"ADDED_COUNT"_s, static_cast<long long>( addedRevisedIds.size() ) );
  outputs.insert( u"DELETED_COUNT"_s, static_cast<long long>( deleted ) );
  outputs.insert( u"CHANGED_COUNT"_s, static_cast<long long>( changedRevisedIds.size() ) );

  return outputs;
}

bool QgsDetectVectorChangesAlgorithm::geometriesAreEqual( QgsGeometry original, QgsGeometry revised ) const
{
  if ( original.isNull() || revised.isNull() )
    return original.isNull() && revised.isNull();

  switch ( mMatchType )
  {
    case Topological:
      return revised.isTopologicallyEqual( original );
    case Exact:
      return revised.isExactlyEqual( original );
  }
}

///@endcond
