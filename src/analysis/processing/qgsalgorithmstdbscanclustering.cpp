/***************************************************************************
                         qgsalgorithmstdbscanclustering.cpp
                         ---------------------
    begin                : July 2018
    copyright            : (C) 2018 by Nyall Dawson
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

#include "qgsalgorithmstdbscanclustering.h"

#include "qgsacademicreference.h"

#include <QString>

using namespace Qt::StringLiterals;

///@cond PRIVATE

QString QgsStDbscanClusteringAlgorithm::name() const
{
  return u"stdbscanclustering"_s;
}

QString QgsStDbscanClusteringAlgorithm::displayName() const
{
  return QObject::tr( "ST-DBSCAN clustering" );
}

QString QgsStDbscanClusteringAlgorithm::shortDescription() const
{
  return QObject::tr( "Clusters spatiotemporal point features using a time and density based scan algorithm." );
}

QStringList QgsStDbscanClusteringAlgorithm::tags() const
{
  return QObject::tr( "clustering,clusters,density,based,points,temporal,time,interval,duration,distance" ).split( ',' );
}

QString QgsStDbscanClusteringAlgorithm::group() const
{
  return QObject::tr( "Vector analysis" );
}

QString QgsStDbscanClusteringAlgorithm::groupId() const
{
  return u"vectoranalysis"_s;
}

void QgsStDbscanClusteringAlgorithm::initAlgorithm( const QVariantMap & )
{
  QGS_MARK_ALGORITHM_SOURCE

  addParameter( new QgsProcessingParameterFeatureSource( u"INPUT"_s, QObject::tr( "Input layer" ), QList<int>() << static_cast<int>( Qgis::ProcessingSourceType::VectorPoint ) ) );

  auto datetimeFieldParam
    = std::make_unique<QgsProcessingParameterField>( u"DATETIME_FIELD"_s, QObject::tr( "Date/time field" ), QVariant(), u"INPUT"_s, Qgis::ProcessingFieldParameterDataType::DateTime, false, false );
  datetimeFieldParam->setHelp( QObject::tr( "Field containing the temporal information" ) );
  addParameter( datetimeFieldParam.release() );

  auto minSizeParam = std::make_unique<QgsProcessingParameterNumber>( u"MIN_SIZE"_s, QObject::tr( "Minimum cluster size" ), Qgis::ProcessingNumberParameterType::Integer, 5, false, 1 );
  minSizeParam->setHelp( QObject::tr( "Minimum number of features to generate a cluster" ) );
  addParameter( minSizeParam.release() );

  auto epsParam = std::make_unique<QgsProcessingParameterDistance>( u"EPS"_s, QObject::tr( "Maximum distance between clustered points" ), 1, u"INPUT"_s, false, 0 );
  epsParam->setHelp( QObject::tr( "Distance beyond which two features can not belong to the same cluster (eps)" ) );
  addParameter( epsParam.release() );

  auto durationParameter = std::make_unique<QgsProcessingParameterDuration>( u"EPS2"_s, QObject::tr( "Maximum time duration between clustered points" ), 0, false, 0 );
  durationParameter->setHelp(
    QObject::tr( "Time duration beyond which two features can not belong to the same cluster (eps2). Available time units are milliseconds, seconds, minutes, hours, days and weeks." )
  );
  durationParameter->setDefaultUnit( Qgis::TemporalUnit::Hours );
  addParameter( durationParameter.release() );

  auto dbscanStarParam = std::make_unique<QgsProcessingParameterBoolean>( u"DBSCAN*"_s, QObject::tr( "Treat border points as noise (DBSCAN*)" ), false, true );
  dbscanStarParam->setHelp(
    QObject::tr( "If checked, points on the border of a cluster are themselves treated as unclustered points, and only points in the interior of a cluster are tagged as clustered." )
  );
  dbscanStarParam->setFlags( dbscanStarParam->flags() | Qgis::ProcessingParameterFlag::Advanced );
  addParameter( dbscanStarParam.release() );

  auto fieldNameParam = std::make_unique<QgsProcessingParameterString>( u"FIELD_NAME"_s, QObject::tr( "Cluster field name" ), u"CLUSTER_ID"_s );
  fieldNameParam->setHelp( QObject::tr( "Name of the field where the associated cluster number shall be stored" ) );
  fieldNameParam->setFlags( fieldNameParam->flags() | Qgis::ProcessingParameterFlag::Advanced );
  addParameter( fieldNameParam.release() );
  auto sizeFieldNameParam = std::make_unique<QgsProcessingParameterString>( u"SIZE_FIELD_NAME"_s, QObject::tr( "Cluster size field name" ), u"CLUSTER_SIZE"_s );
  sizeFieldNameParam->setHelp( QObject::tr( "Name of the field with the count of features in the same cluster" ) );
  sizeFieldNameParam->setFlags( sizeFieldNameParam->flags() | Qgis::ProcessingParameterFlag::Advanced );
  addParameter( sizeFieldNameParam.release() );

  addParameter( new QgsProcessingParameterFeatureSink( u"OUTPUT"_s, QObject::tr( "Clusters" ), Qgis::ProcessingSourceType::VectorPoint ) );

  addOutput( new QgsProcessingOutputNumber( u"NUM_CLUSTERS"_s, QObject::tr( "Number of clusters" ) ) );
}

QString QgsStDbscanClusteringAlgorithm::shortHelpString() const
{
  return QObject::tr( "Clusters point features based on a 2D implementation of spatiotemporal density-based clustering of applications with noise (ST-DBSCAN) algorithm." );
}

QList<QgsAcademicReference> QgsStDbscanClusteringAlgorithm::academicReferences() const
{
  const QgsAcademicReference esterReference = QgsAcademicReference::createPresentation(
    { u"Ester, M."_s, u"Kriegel, H. P."_s, u"Sander, J."_s, u"Xu, X."_s },
    1996,
    u"A Density-Based Algorithm for Discovering Clusters in Large Spatial Databases with Noise"_s,
    u"Proceedings of the 2nd International Conference on Knowledge Discovery and Data Mining, Portland, OR"_s,
    u"AAAI Press"_s,
    u"226-231"_s
  );

  const QgsAcademicReference birantReference = QgsAcademicReference::
    createJournalArticle( { u"Birant, D."_s, u"Kut, A."_s }, 2007, u"ST-DBSCAN: An algorithm for clustering spatial–temporal data"_s, u"Data & Knowledge Engineering"_s, u"60"_s, u"1"_s, u"208-221"_s );

  const QgsAcademicReference pecaReference = QgsAcademicReference::
    createPresentation( { u"Peca, I."_s, u"Fuchs, G."_s, u"Vrotsou, K."_s, u"Andrienko, N. V."_s, u"Andrienko, G. L."_s }, 2012, u"Scalable Cluster Analysis of Spatial Events"_s, u"EuroVA@ EuroVis"_s );

  return { esterReference, birantReference, pecaReference };
}

QgsStDbscanClusteringAlgorithm *QgsStDbscanClusteringAlgorithm::createInstance() const
{
  return new QgsStDbscanClusteringAlgorithm();
}

///@endcond
