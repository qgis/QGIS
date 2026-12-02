/***************************************************************************
                         qgsalgorithmlinestopolygons.cpp
                         ------------------------------
    begin                : November 2026
    copyright            : (C) 2026 by Alexander Bruy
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

#include "qgsalgorithmlinestopolygons.h"

#include "qgsmultipolygon.h"
#include "qgsmultisurface.h"
#include "qgspolygon.h"

#include <QString>

using namespace Qt::StringLiterals;

///@cond PRIVATE


QString QgsLinesToPolygonsAlgorithm::name() const
{
  return u"linestopolygons"_s;
}

QString QgsLinesToPolygonsAlgorithm::displayName() const
{
  return QObject::tr( "Lines to polygons" );
}

QStringList QgsLinesToPolygonsAlgorithm::tags() const
{
  return QObject::tr( "line,polygon,convert" ).split( ',' );
}

QString QgsLinesToPolygonsAlgorithm::group() const
{
  return QObject::tr( "Vector geometry" );
}

QString QgsLinesToPolygonsAlgorithm::groupId() const
{
  return u"vectorgeometry"_s;
}

QString QgsLinesToPolygonsAlgorithm::outputName() const
{
  return QObject::tr( "Polygons" );
}

Qgis::ProcessingSourceType QgsLinesToPolygonsAlgorithm::outputLayerType() const
{
  return Qgis::ProcessingSourceType::VectorPolygon;
}

Qgis::WkbType QgsLinesToPolygonsAlgorithm::outputWkbType( Qgis::WkbType inputWkbType ) const
{
  Qgis::WkbType wkbType = Qgis::WkbType::NoGeometry;

  if ( QgsWkbTypes::singleType( QgsWkbTypes::flatType( inputWkbType ) ) == Qgis::WkbType::LineString )
    wkbType = Qgis::WkbType::MultiPolygon;
  else if ( QgsWkbTypes::singleType( QgsWkbTypes::flatType( inputWkbType ) ) == Qgis::WkbType::CompoundCurve )
    wkbType = Qgis::WkbType::MultiSurface;

  if ( QgsWkbTypes::hasM( inputWkbType ) )
    wkbType = QgsWkbTypes::addM( wkbType );
  if ( QgsWkbTypes::hasZ( inputWkbType ) )
    wkbType = QgsWkbTypes::addZ( wkbType );

  return wkbType;
}

QString QgsLinesToPolygonsAlgorithm::shortHelpString() const
{
  return QObject::tr(
    "This algorithm generates a polygon layer using as polygon rings the lines from an input line layer.\n"
    "All attributes from the input line layer will be copied to the output layer."
  );
}

QString QgsLinesToPolygonsAlgorithm::shortDescription() const
{
  return QObject::tr( "Generates polygons using the lines from an input line layer." );
}

QgsLinesToPolygonsAlgorithm *QgsLinesToPolygonsAlgorithm::createInstance() const
{
  return new QgsLinesToPolygonsAlgorithm();
}

QList<int> QgsLinesToPolygonsAlgorithm::inputLayerTypes() const
{
  return QList<int>() << static_cast<int>( Qgis::ProcessingSourceType::VectorLine );
}

bool QgsLinesToPolygonsAlgorithm::supportInPlaceEdit( const QgsMapLayer *layer ) const
{
  Q_UNUSED( layer )
  return false;
}

QgsFeatureList QgsLinesToPolygonsAlgorithm::processFeature( const QgsFeature &feature, QgsProcessingContext &context, QgsProcessingFeedback *feedback )
{
  QGS_MARK_ALGORITHM_SOURCE

  Q_UNUSED( context )

  QgsFeatureList result;
  QgsFeature feat = feature;
  if ( feat.hasGeometry() )
  {
    feat.setGeometry( convertToPolygons( feat.geometry() ) );
    if ( feat.geometry().isEmpty() )
    {
      feedback->reportError( QObject::tr( "One or more line ignored due to geometry not having a minimum of three vertices." ) );
    }
  }

  feedback->pushInfo( "Converted features" );
  result << feat;
  return result;
}

QgsGeometry QgsLinesToPolygonsAlgorithm::convertToPolygons( const QgsGeometry &geometry ) const
{
  auto surfaces = getSurfaces( geometry.constGet() );

  Qgis::WkbType resultType = outputWkbType( geometry.wkbType() );

  std::unique_ptr<QgsMultiSurface> polygonGeom;

  if ( QgsWkbTypes::flatType( resultType ) == Qgis::WkbType::MultiPolygon )
    polygonGeom = std::make_unique<QgsMultiPolygon>();
  else
    polygonGeom = std::make_unique<QgsMultiSurface>();

  polygonGeom->reserve( static_cast<int>( surfaces.size() ) );
  for ( auto surface : std::as_const( surfaces ) )
    polygonGeom->addGeometry( surface );

  return QgsGeometry( polygonGeom.release() );
}

QList<QgsCurvePolygon *> QgsLinesToPolygonsAlgorithm::getSurfaces( const QgsAbstractGeometry *geom ) const
{
  QList<QgsCurvePolygon *> surfaces;

  if ( const auto *collection = qgsgeometry_cast<const QgsGeometryCollection *>( geom ) )
  {
    QgsGeometryConstPartIterator parts = collection->parts();
    while ( parts.hasNext() )
      surfaces.append( getSurfaces( parts.next() ) );
  }
  else if ( geom->vertexCount() > 2 )
  {
    if ( const auto *curve = qgsgeometry_cast<const QgsCurve *>( geom ) )
    {
      std::unique_ptr<QgsCurvePolygon> polygon;
      if ( curve->hasCurvedSegments() )
      {
        polygon = std::make_unique<QgsCurvePolygon>();
      }
      else
      {
        polygon = std::make_unique<QgsPolygon>();
      }
      polygon->setExteriorRing( curve->clone() );
      surfaces.append( polygon.release() );
    }
  }

  return surfaces;
}

///@endcond
