/***************************************************************************
                         testqgsmeshlayer.cpp
                         --------------------
    begin                : April 2018
    copyright            : (C) 2018 by Peter Petrik
    email                : zilolv at gmail dot com
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include <memory>

#include "qgstest.h"

#include <QObject>
#include <QString>

using namespace Qt::StringLiterals;

//qgis includes...
#include "qgsmaplayer.h"
#include "qgsmeshlayer.h"
#include "qgsapplication.h"
#include "qgsproviderregistry.h"
#include "qgsproject.h"
#include "qgstriangularmesh.h"
#include "qgsexpression.h"
#include "qgsmeshlayertemporalproperties.h"
#include "qgsmeshlayerutils.h"

#include "qgsmeshdataprovidertemporalcapabilities.h"
#include "qgsprovidermetadata.h"
#include "qgsprovidersublayerdetails.h"

/**
 * \ingroup UnitTests
 * This is a unit test for a mesh layer
 */
class TestQgsMeshLayer : public QgsTest
{
    Q_OBJECT

  public:
    TestQgsMeshLayer()
      : QgsTest( u"Mesh layer tests"_s )
    {}

  private:
    QString mDataDir;
    QgsMeshLayer *mMemoryLayer = nullptr;
    QgsMeshLayer *mMdalLayer = nullptr;
    QgsMeshLayer *mMemory1DLayer = nullptr;
    QgsMeshLayer *mMdal1DLayer = nullptr;
    QgsMeshLayer *mMdal3DLayer = nullptr;
    QString readFile( const QString &fname ) const;

  private slots:
    void initTestCase();    // will be called before the first testfunction is executed.
    void cleanupTestCase(); // will be called after the last testfunction was executed.
    void init() {}          // will be called before each testfunction is executed.
    void cleanup() {}       // will be called after every testfunction.

    void test_write_read_project();
    void test_path();

    void test_read_1d_edge_vector_dataset();
    void test_read_1d_edge_scalar_dataset();
    void test_read_1d_vertex_vector_dataset();
    void test_read_1d_vertex_scalar_dataset();
    void test_read_1d_bed_elevation_dataset();
    void test_read_1d_mesh();

    void test_read_mesh();
    void test_read_flower_mesh();
    void test_read_bed_elevation_dataset();
    void test_read_vertex_scalar_dataset();
    void test_read_vertex_vector_dataset();
    void test_read_face_scalar_dataset();
    void test_read_face_vector_dataset();
    void test_read_vertex_scalar_dataset_with_inactive_face();
    void test_extent();

    void test_temporal();

    void test_reload();
    void test_reload_extra_dataset();

    void test_mesh_simplification();

    void test_snap_on_mesh();
    void test_closest_element_mesh();
    void test_dataset_value_from_layer();

    void test_dataset_group_item_tree_item();

    void test_memory_dataset_group();
    void test_memory_dataset_group_1d();

    void test_memoryproviderdataset_invalid_values();

    void test_setDataSource();

    void testMdalProviderQuerySublayers();
    void testMdalProviderQuerySublayersFastScan();

    void testSelectByExpression();

    void testSetDataSourceRetainStyle();
    void testRemoveDatasets();
    void testDatasetsUniquePath();

    void keepDatasetIndexConsistency();
    void symbologyConsistencyWithName();
    void updateTimePropertiesWhenReloading();

    void testHaveSameParentQuantity();

    void testMinimumMaximumActiveScalarDataset();

    void testClone();
};

QString TestQgsMeshLayer::readFile( const QString &fname ) const
{
  QString uri;
  QFile f( mDataDir + fname );
  if ( f.open( QIODevice::ReadOnly | QIODevice::Text ) )
    uri = f.readAll();
  return uri;
}


void TestQgsMeshLayer::initTestCase()
{
  // init QGIS's paths - true means that all path will be inited from prefix
  QgsApplication::init();
  QgsApplication::initQgis();
  QgsApplication::showSettings();
  mDataDir = QString( TEST_DATA_DIR ); //defined in CmakeLists.txt
  mDataDir += "/mesh";

  // Memory layer
  mMemoryLayer = new QgsMeshLayer( readFile( "/quad_and_triangle.txt" ), "Triangle and Quad Memory", "mesh_memory" );
  QVERIFY( mMemoryLayer->isValid() );
  QCOMPARE( mMemoryLayer->dataProvider()->extraDatasets().count(), 0 );
  QVERIFY( !mMemoryLayer->dataProvider()->temporalCapabilities()->hasTemporalCapabilities() );
  QVERIFY( !mMemoryLayer->temporalProperties()->isActive() );
  QCOMPARE( mMemoryLayer->datasetGroupTreeRootItem()->childCount(), 0 );
  mMemoryLayer->addDatasets( readFile( "/quad_and_triangle_bed_elevation.txt" ) );
  mMemoryLayer->addDatasets( readFile( "/quad_and_triangle_vertex_scalar.txt" ) );
  mMemoryLayer->addDatasets( readFile( "/quad_and_triangle_vertex_vector.txt" ) );
  mMemoryLayer->addDatasets( readFile( "/quad_and_triangle_face_scalar.txt" ) );
  mMemoryLayer->addDatasets( readFile( "/quad_and_triangle_face_vector.txt" ) );
  QCOMPARE( mMemoryLayer->dataProvider()->extraDatasets().count(), 5 );
  QCOMPARE( mMemoryLayer->datasetGroupTreeRootItem()->childCount(), 5 );
  QVERIFY( mMemoryLayer->dataProvider()->temporalCapabilities()->hasTemporalCapabilities() );
  QVERIFY( mMemoryLayer->temporalProperties()->isActive() );
  QDateTime referenceTime = mMemoryLayer->dataProvider()->temporalCapabilities()->referenceTime();
  QCOMPARE( referenceTime, QDateTime( QDate( 2017, 2, 27 ), QTime( 1, 2, 3 ), QTimeZone::UTC ) );
  QVERIFY( !mMemoryLayer->supportsEditing() );
  QgsProject::instance()->addMapLayers( QList<QgsMapLayer *>() << mMemoryLayer );

  // MDAL Layer
  QString uri( mDataDir + "/quad_and_triangle.2dm" );
  mMdalLayer = new QgsMeshLayer( uri, "Triangle and Quad MDAL", "mdal" );
  QCOMPARE( mMdalLayer->dataProvider()->datasetGroupCount(), 1 ); //bed elevation is already in the 2dm
  QCOMPARE( mMdalLayer->datasetGroupTreeRootItem()->childCount(), 1 );
  QVERIFY( !mMdalLayer->dataProvider()->temporalCapabilities()->hasTemporalCapabilities() );
  mMdalLayer->dataProvider()->addDataset( mDataDir + "/quad_and_triangle_vertex_scalar.dat" );
  mMdalLayer->dataProvider()->addDataset( mDataDir + "/quad_and_triangle_vertex_vector.dat" );
  QCOMPARE( mMdalLayer->dataProvider()->extraDatasets().count(), 2 );
  QCOMPARE( mMdalLayer->datasetGroupTreeRootItem()->childCount(), 3 );
  QVERIFY( mMdalLayer->dataProvider()->temporalCapabilities()->hasTemporalCapabilities() );

  //The face dataset is recognized by "_els_" in the filename for this format
  mMdalLayer->dataProvider()->addDataset( mDataDir + "/quad_and_triangle_els_face_scalar.dat" );
  mMdalLayer->dataProvider()->addDataset( mDataDir + "/quad_and_triangle_els_face_vector.dat" );
  QCOMPARE( mMdalLayer->datasetGroupTreeRootItem()->childCount(), 5 );
  QVERIFY( mMdalLayer->supportsEditing() );

  QVERIFY( mMdalLayer->isValid() );
  QVERIFY( mMemoryLayer->temporalProperties()->isActive() );

  QgsProject::instance()->addMapLayers( QList<QgsMapLayer *>() << mMdalLayer );

  // Memory 1D layer
  mMemory1DLayer = new QgsMeshLayer( readFile( "/lines.txt" ), "Lines Memory", "mesh_memory" );
  QVERIFY( mMemory1DLayer->isValid() );
  QCOMPARE( mMemory1DLayer->dataProvider()->extraDatasets().count(), 0 );
  QVERIFY( !mMemory1DLayer->dataProvider()->temporalCapabilities()->hasTemporalCapabilities() );
  QVERIFY( !mMemory1DLayer->temporalProperties()->isActive() );
  QCOMPARE( mMemory1DLayer->datasetGroupTreeRootItem()->childCount(), 0 );
  mMemory1DLayer->dataProvider()->addDataset( readFile( "/lines_bed_elevation.txt" ) );
  mMemory1DLayer->dataProvider()->addDataset( readFile( "/lines_vertex_scalar.txt" ) );
  mMemory1DLayer->dataProvider()->addDataset( readFile( "/lines_vertex_vector.txt" ) );
  mMemory1DLayer->dataProvider()->addDataset( readFile( "/lines_els_scalar.txt" ) );
  mMemory1DLayer->dataProvider()->addDataset( readFile( "/lines_els_vector.txt" ) );
  QCOMPARE( mMemory1DLayer->dataProvider()->extraDatasets().count(), 5 );
  QCOMPARE( mMemory1DLayer->datasetGroupTreeRootItem()->childCount(), 5 );
  QVERIFY( mMemory1DLayer->dataProvider()->temporalCapabilities()->hasTemporalCapabilities() );
  QVERIFY( mMemory1DLayer->temporalProperties()->isActive() );

  QgsProject::instance()->addMapLayers( QList<QgsMapLayer *>() << mMemory1DLayer );

  // MDAL 1D Layer
  uri = QString( mDataDir + "/lines.2dm" );
  mMdal1DLayer = new QgsMeshLayer( uri, "Lines MDAL", "mdal" );
  QCOMPARE( mMdal1DLayer->dataProvider()->datasetGroupCount(), 1 ); //bed elevation is already in the 2dm
  QCOMPARE( mMdal1DLayer->datasetGroupTreeRootItem()->childCount(), 1 );
  QVERIFY( !mMdal1DLayer->dataProvider()->temporalCapabilities()->hasTemporalCapabilities() );
  QVERIFY( !mMdal1DLayer->temporalProperties()->isActive() );
  mMdal1DLayer->dataProvider()->addDataset( mDataDir + "/lines_vertex_scalar.dat" );
  mMdal1DLayer->dataProvider()->addDataset( mDataDir + "/lines_vertex_vector.dat" );
  QCOMPARE( mMdal1DLayer->dataProvider()->extraDatasets().count(), 2 );
  QCOMPARE( mMdal1DLayer->datasetGroupTreeRootItem()->childCount(), 3 );
  QVERIFY( mMdal1DLayer->dataProvider()->temporalCapabilities()->hasTemporalCapabilities() );
  QVERIFY( mMdal1DLayer->temporalProperties()->isActive() );


  //The face dataset is recognized by "_els_" in the filename for this format
  mMdal1DLayer->dataProvider()->addDataset( mDataDir + "/lines_els_scalar.dat" );
  mMdal1DLayer->dataProvider()->addDataset( mDataDir + "/lines_els_vector.dat" );
  QCOMPARE( mMdal1DLayer->datasetGroupTreeRootItem()->childCount(), 5 );

  QVERIFY( mMdal1DLayer->isValid() );
  QgsProject::instance()->addMapLayers( QList<QgsMapLayer *>() << mMdal1DLayer );


  // MDAL 3D Layer
  uri = QString( mDataDir + "/trap_steady_05_3D.nc" );
  mMdal3DLayer = new QgsMeshLayer( uri, "Lines MDAL", "mdal" );

  QVERIFY( mMdal3DLayer->isValid() );
  QgsProject::instance()->addMapLayers( QList<QgsMapLayer *>() << mMdal3DLayer );
}

void TestQgsMeshLayer::cleanupTestCase()
{
  QgsApplication::exitQgis();
}

void TestQgsMeshLayer::test_read_flower_mesh()
{
  const QString uri( mDataDir + "/quad_flower.2dm" );
  QgsMeshLayer layer( uri, "Quad Flower MDAL", "mdal" );
  QCOMPARE( layer.dataProvider()->datasetGroupCount(), 1 ); //bed elevation is already in the 2dm
  QVERIFY( layer.dataProvider() != nullptr );
  QVERIFY( layer.dataProvider()->isValid() );
  QCOMPARE( 8, layer.dataProvider()->vertexCount() );
  QCOMPARE( 5, layer.dataProvider()->faceCount() );
  QVERIFY( layer.supportsEditing() );
}

void TestQgsMeshLayer::test_read_1d_mesh()
{
  QList<const QgsMeshDataProvider *> dataProviders;
  dataProviders.append( mMemory1DLayer->dataProvider() );
  dataProviders.append( mMdal1DLayer->dataProvider() );

  for ( const QgsMeshDataProvider *dp : std::as_const( dataProviders ) )
  {
    QVERIFY( dp != nullptr );
    QVERIFY( dp->isValid() );

    QgsMesh mesh;
    dp->populateMesh( &mesh );

    QCOMPARE( 4, dp->vertexCount() );
    const QVector<QgsMeshVertex> vertices = mesh.vertices;
    QCOMPARE( 1000.0, vertices.at( 0 ).x() );
    QCOMPARE( 2000.0, vertices.at( 1 ).x() );
    QCOMPARE( 3000.0, vertices.at( 2 ).x() );
    QCOMPARE( 2000.0, vertices.at( 3 ).x() );
    QCOMPARE( 2000.0, vertices.at( 0 ).y() );
    QCOMPARE( 2000.0, vertices.at( 1 ).y() );
    QCOMPARE( 2000.0, vertices.at( 2 ).y() );
    QCOMPARE( 3000.0, vertices.at( 3 ).y() );

    QCOMPARE( 3, dp->edgeCount() );
    const QVector<QgsMeshEdge> edges = mesh.edges;
    const QgsMeshEdge f1( 0, 1 );
    QCOMPARE( f1, edges.at( 0 ) );

    const QgsMeshEdge f2( 1, 2 );
    QCOMPARE( f2, edges.at( 1 ) );
  }
}

void TestQgsMeshLayer::test_read_1d_bed_elevation_dataset()
{
  QList<const QgsMeshLayer *> layers;
  layers.append( mMemory1DLayer );
  layers.append( mMdal1DLayer );

  for ( const QgsMeshLayer *ly : std::as_const( layers ) )
  {
    const QgsMeshDataProvider *dp = ly->dataProvider();
    QVERIFY( dp != nullptr );
    QVERIFY( dp->isValid() );

    QCOMPARE( 5, dp->datasetGroupCount() );
    QCOMPARE( 5, ly->datasetGroupCount() );


    const QgsMeshDatasetIndex ds( 0, 0 );

    QgsMeshDatasetGroupMetadata meta = dp->datasetGroupMetadata( ds );
    QVERIFY( meta.name().contains( "Elevation" ) );
    QVERIFY( meta.isScalar() );
    QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnVertices );

    meta = ly->datasetGroupMetadata( ds );
    QVERIFY( meta.name().contains( "Elevation" ) );
    QVERIFY( meta.isScalar() );
    QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnVertices );


    QgsMeshDatasetMetadata dmeta = dp->datasetMetadata( ds );
    QVERIFY( qgsDoubleNear( dmeta.time(), 0 ) );
    QVERIFY( dmeta.isValid() );

    dmeta = ly->datasetMetadata( ds );
    QVERIFY( qgsDoubleNear( dmeta.time(), 0 ) );
    QVERIFY( dmeta.isValid() );

    // We have 4 values, since dp->vertexCount() = 4
    QCOMPARE( QgsMeshDatasetValue( 20 ), dp->datasetValue( ds, 0 ) );
    QCOMPARE( QgsMeshDatasetValue( 30 ), dp->datasetValue( ds, 1 ) );
    QCOMPARE( QgsMeshDatasetValue( 40 ), dp->datasetValue( ds, 2 ) );
    QCOMPARE( QgsMeshDatasetValue( 50 ), dp->datasetValue( ds, 3 ) );

    QCOMPARE( QgsMeshDatasetValue( 20 ), ly->datasetValue( ds, 0 ) );
    QCOMPARE( QgsMeshDatasetValue( 30 ), ly->datasetValue( ds, 1 ) );
    QCOMPARE( QgsMeshDatasetValue( 40 ), ly->datasetValue( ds, 2 ) );
    QCOMPARE( QgsMeshDatasetValue( 50 ), ly->datasetValue( ds, 3 ) );
  }
}

void TestQgsMeshLayer::test_read_1d_vertex_scalar_dataset()
{
  QList<const QgsMeshLayer *> layers;
  layers.append( mMemory1DLayer );
  layers.append( mMdal1DLayer );

  for ( const QgsMeshLayer *ly : std::as_const( layers ) )
  {
    const QgsMeshDataProvider *dp = ly->dataProvider();
    QVERIFY( dp != nullptr );
    QVERIFY( dp->isValid() );

    QCOMPARE( 5, dp->datasetGroupCount() );
    QCOMPARE( 5, ly->datasetGroupCount() );

    for ( int i = 0; i < 2; ++i )
    {
      const QgsMeshDatasetIndex ds( 1, i );

      QgsMeshDatasetGroupMetadata meta = dp->datasetGroupMetadata( ds );
      QCOMPARE( meta.name(), QString( "VertexScalarDataset" ) );
      QVERIFY( meta.isScalar() );
      QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnVertices );

      QgsMeshDatasetMetadata dmeta = dp->datasetMetadata( ds );
      QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
      QVERIFY( dmeta.isValid() );

      meta = ly->datasetGroupMetadata( ds );
      QCOMPARE( meta.name(), QString( "VertexScalarDataset" ) );
      QVERIFY( meta.isScalar() );
      QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnVertices );

      dmeta = ly->datasetMetadata( ds );
      QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
      QVERIFY( dmeta.isValid() );

      // We have 4 values, since dp->vertexCount() = 4
      QCOMPARE( QgsMeshDatasetValue( 1.0 + i ), dp->datasetValue( ds, 0 ) );
      QCOMPARE( QgsMeshDatasetValue( 2.0 + i ), dp->datasetValue( ds, 1 ) );
      QCOMPARE( QgsMeshDatasetValue( 3.0 + i ), dp->datasetValue( ds, 2 ) );
      QCOMPARE( QgsMeshDatasetValue( 4.0 + i ), dp->datasetValue( ds, 3 ) );

      QCOMPARE( QgsMeshDatasetValue( 1.0 + i ), ly->datasetValue( ds, 0 ) );
      QCOMPARE( QgsMeshDatasetValue( 2.0 + i ), ly->datasetValue( ds, 1 ) );
      QCOMPARE( QgsMeshDatasetValue( 3.0 + i ), ly->datasetValue( ds, 2 ) );
      QCOMPARE( QgsMeshDatasetValue( 4.0 + i ), ly->datasetValue( ds, 3 ) );
    }
  }
}

void TestQgsMeshLayer::test_read_1d_vertex_vector_dataset()
{
  QList<const QgsMeshLayer *> layers;
  layers.append( mMemory1DLayer );
  layers.append( mMdal1DLayer );

  for ( const QgsMeshLayer *ly : std::as_const( layers ) )
  {
    const QgsMeshDataProvider *dp = ly->dataProvider();
    QVERIFY( dp != nullptr );
    QVERIFY( dp->isValid() );

    QCOMPARE( 5, dp->datasetGroupCount() );
    QCOMPARE( 5, ly->datasetGroupCount() );

    for ( int i = 0; i < 2; ++i )
    {
      const QgsMeshDatasetIndex ds( 2, i );

      QgsMeshDatasetGroupMetadata meta = dp->datasetGroupMetadata( ds );
      QCOMPARE( meta.name(), QString( "VertexVectorDataset" ) );
      QVERIFY( !meta.isScalar() );
      QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnVertices );

      QgsMeshDatasetMetadata dmeta = dp->datasetMetadata( ds );
      QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
      QVERIFY( dmeta.isValid() );

      meta = ly->datasetGroupMetadata( ds );
      QCOMPARE( meta.name(), QString( "VertexVectorDataset" ) );
      QVERIFY( !meta.isScalar() );
      QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnVertices );

      dmeta = ly->datasetMetadata( ds );
      QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
      QVERIFY( dmeta.isValid() );

      // We have 4 values, since dp->vertexCount() = 4
      QCOMPARE( QgsMeshDatasetValue( 1 + i, 1 + i ), dp->datasetValue( ds, 0 ) );
      QCOMPARE( QgsMeshDatasetValue( 2 + i, 1 + i ), dp->datasetValue( ds, 1 ) );
      QCOMPARE( QgsMeshDatasetValue( 3 + i, 2 + i ), dp->datasetValue( ds, 2 ) );
      QCOMPARE( QgsMeshDatasetValue( 2 + i, 2 + i ), dp->datasetValue( ds, 3 ) );

      QCOMPARE( QgsMeshDatasetValue( 1 + i, 1 + i ), ly->datasetValue( ds, 0 ) );
      QCOMPARE( QgsMeshDatasetValue( 2 + i, 1 + i ), ly->datasetValue( ds, 1 ) );
      QCOMPARE( QgsMeshDatasetValue( 3 + i, 2 + i ), ly->datasetValue( ds, 2 ) );
      QCOMPARE( QgsMeshDatasetValue( 2 + i, 2 + i ), ly->datasetValue( ds, 3 ) );
    }
  }
}

void TestQgsMeshLayer::test_read_1d_edge_scalar_dataset()
{
  QList<const QgsMeshLayer *> layers;
  layers.append( mMemory1DLayer );
  layers.append( mMdal1DLayer );

  for ( const QgsMeshLayer *ly : std::as_const( layers ) )
  {
    const QgsMeshDataProvider *dp = ly->dataProvider();
    QVERIFY( dp != nullptr );
    QVERIFY( dp->isValid() );

    QCOMPARE( 5, dp->datasetGroupCount() );
    QCOMPARE( 5, ly->datasetGroupCount() );

    for ( int i = 0; i < 2; ++i )
    {
      const QgsMeshDatasetIndex ds( 3, i );

      QgsMeshDatasetGroupMetadata meta = dp->datasetGroupMetadata( ds );
      if ( dp->name() == "mesh_memory"_L1 )
        QCOMPARE( meta.extraOptions()["description"], QString( "Edge Scalar Dataset" ) );
      QCOMPARE( meta.name(), QString( "EdgeScalarDataset" ) );
      QVERIFY( meta.isScalar() );
      QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnEdges );

      QgsMeshDatasetMetadata dmeta = dp->datasetMetadata( ds );
      QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
      QVERIFY( dmeta.isValid() );

      meta = ly->datasetGroupMetadata( ds );
      if ( dp->name() == "mesh_memory"_L1 )
        QCOMPARE( meta.extraOptions()["description"], QString( "Edge Scalar Dataset" ) );
      QCOMPARE( meta.name(), QString( "EdgeScalarDataset" ) );
      QVERIFY( meta.isScalar() );
      QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnEdges );

      dmeta = ly->datasetMetadata( ds );
      QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
      QVERIFY( dmeta.isValid() );

      // We have 3 values, since dp->edgeCount() = 3
      QCOMPARE( QgsMeshDatasetValue( 1 + i ), dp->datasetValue( ds, 0 ) );
      QCOMPARE( QgsMeshDatasetValue( 2 + i ), dp->datasetValue( ds, 1 ) );
      QCOMPARE( QgsMeshDatasetValue( 3 + i ), dp->datasetValue( ds, 2 ) );

      QCOMPARE( QgsMeshDatasetValue( 1 + i ), ly->datasetValue( ds, 0 ) );
      QCOMPARE( QgsMeshDatasetValue( 2 + i ), ly->datasetValue( ds, 1 ) );
      QCOMPARE( QgsMeshDatasetValue( 3 + i ), ly->datasetValue( ds, 2 ) );
    }
  }
}


void TestQgsMeshLayer::test_read_1d_edge_vector_dataset()
{
  QList<const QgsMeshLayer *> layers;
  layers.append( mMemory1DLayer );
  layers.append( mMdal1DLayer );

  for ( const QgsMeshLayer *ly : std::as_const( layers ) )
  {
    const QgsMeshDataProvider *dp = ly->dataProvider();
    QVERIFY( dp != nullptr );
    QVERIFY( dp->isValid() );

    QCOMPARE( 5, dp->datasetGroupCount() );
    QCOMPARE( 5, ly->datasetGroupCount() );

    for ( int i = 0; i < 2; ++i )
    {
      const QgsMeshDatasetIndex ds( 4, i );

      QgsMeshDatasetGroupMetadata meta = dp->datasetGroupMetadata( ds );
      if ( dp->name() == "mesh_memory"_L1 )
        QCOMPARE( meta.extraOptions()["description"], QString( "Edge Vector Dataset" ) );
      QCOMPARE( meta.name(), QString( "EdgeVectorDataset" ) );
      QVERIFY( !meta.isScalar() );
      QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnEdges );

      QgsMeshDatasetMetadata dmeta = dp->datasetMetadata( ds );
      QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
      QVERIFY( dmeta.isValid() );

      // We have 3 values, since dp->edgeCount() = 3
      QCOMPARE( QgsMeshDatasetValue( 1 + i, 1 + i ), dp->datasetValue( ds, 0 ) );
      QCOMPARE( QgsMeshDatasetValue( 2 + i, 2 + i ), dp->datasetValue( ds, 1 ) );
      QCOMPARE( QgsMeshDatasetValue( 3 + i, 3 + i ), dp->datasetValue( ds, 2 ) );

      meta = ly->datasetGroupMetadata( ds );
      if ( dp->name() == "mesh_memory"_L1 )
        QCOMPARE( meta.extraOptions()["description"], QString( "Edge Vector Dataset" ) );
      QCOMPARE( meta.name(), QString( "EdgeVectorDataset" ) );
      QVERIFY( !meta.isScalar() );
      QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnEdges );

      dmeta = ly->datasetMetadata( ds );
      QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
      QVERIFY( dmeta.isValid() );

      // We have 3 values, since dp->edgeCount() = 3
      QCOMPARE( QgsMeshDatasetValue( 1 + i, 1 + i ), ly->datasetValue( ds, 0 ) );
      QCOMPARE( QgsMeshDatasetValue( 2 + i, 2 + i ), ly->datasetValue( ds, 1 ) );
      QCOMPARE( QgsMeshDatasetValue( 3 + i, 3 + i ), ly->datasetValue( ds, 2 ) );
    }
  }
}

void TestQgsMeshLayer::test_read_mesh()
{
  QList<const QgsMeshDataProvider *> dataProviders;
  dataProviders.append( mMemoryLayer->dataProvider() );
  dataProviders.append( mMdalLayer->dataProvider() );

  for ( const QgsMeshDataProvider *dp : std::as_const( dataProviders ) )
  {
    QVERIFY( dp != nullptr );
    QVERIFY( dp->isValid() );

    QgsMesh mesh;
    dp->populateMesh( &mesh );

    QCOMPARE( 5, dp->vertexCount() );
    const QVector<QgsMeshVertex> vertices = mesh.vertices;
    QCOMPARE( 1000.0, vertices.at( 0 ).x() );
    QCOMPARE( 2000.0, vertices.at( 1 ).x() );
    QCOMPARE( 3000.0, vertices.at( 2 ).x() );
    QCOMPARE( 2000.0, vertices.at( 3 ).x() );
    QCOMPARE( 1000.0, vertices.at( 4 ).x() );
    QCOMPARE( 2000.0, vertices.at( 0 ).y() );
    QCOMPARE( 2000.0, vertices.at( 1 ).y() );
    QCOMPARE( 2000.0, vertices.at( 2 ).y() );
    QCOMPARE( 3000.0, vertices.at( 3 ).y() );
    QCOMPARE( 3000.0, vertices.at( 4 ).y() );

    QCOMPARE( 2, dp->faceCount() );
    const QVector<QgsMeshFace> faces = mesh.faces;
    QgsMeshFace f1;
    f1 << 0 << 1 << 3 << 4;
    QCOMPARE( f1, faces.at( 0 ) );

    QgsMeshFace f2;
    f2 << 1 << 2 << 3;
    QCOMPARE( f2, faces.at( 1 ) );
  }
}

void TestQgsMeshLayer::test_read_bed_elevation_dataset()
{
  QList<const QgsMeshLayer *> layers;
  layers.append( mMemoryLayer );
  layers.append( mMdalLayer );

  for ( const QgsMeshLayer *ly : std::as_const( layers ) )
  {
    const QgsMeshDataProvider *dp = ly->dataProvider();
    QVERIFY( dp != nullptr );
    QVERIFY( dp->isValid() );

    QCOMPARE( 5, dp->datasetGroupCount() );
    QCOMPARE( 5, ly->datasetGroupCount() );

    const QgsMeshDatasetIndex ds( 0, 0 );

    QgsMeshDatasetGroupMetadata meta = dp->datasetGroupMetadata( ds );
    QVERIFY( meta.name().contains( "Elevation" ) );
    QVERIFY( meta.isScalar() );
    QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnVertices );

    QgsMeshDatasetMetadata dmeta = dp->datasetMetadata( ds );
    QVERIFY( qgsDoubleNear( dmeta.time(), 0 ) );
    QVERIFY( dmeta.isValid() );

    // We have 5 values, since dp->vertexCount() = 5
    QCOMPARE( QgsMeshDatasetValue( 20 ), dp->datasetValue( ds, 0 ) );
    QCOMPARE( QgsMeshDatasetValue( 30 ), dp->datasetValue( ds, 1 ) );
    QCOMPARE( QgsMeshDatasetValue( 40 ), dp->datasetValue( ds, 2 ) );
    QCOMPARE( QgsMeshDatasetValue( 50 ), dp->datasetValue( ds, 3 ) );
    QCOMPARE( QgsMeshDatasetValue( 10 ), dp->datasetValue( ds, 4 ) );

    QVERIFY( dp->isFaceActive( ds, 0 ) );

    meta = ly->datasetGroupMetadata( ds );
    QVERIFY( meta.name().contains( "Elevation" ) );
    QVERIFY( meta.isScalar() );
    QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnVertices );

    dmeta = ly->datasetMetadata( ds );
    QVERIFY( qgsDoubleNear( dmeta.time(), 0 ) );
    QVERIFY( dmeta.isValid() );

    // We have 5 values, since dp->vertexCount() = 5
    QCOMPARE( QgsMeshDatasetValue( 20 ), ly->datasetValue( ds, 0 ) );
    QCOMPARE( QgsMeshDatasetValue( 30 ), ly->datasetValue( ds, 1 ) );
    QCOMPARE( QgsMeshDatasetValue( 40 ), ly->datasetValue( ds, 2 ) );
    QCOMPARE( QgsMeshDatasetValue( 50 ), ly->datasetValue( ds, 3 ) );
    QCOMPARE( QgsMeshDatasetValue( 10 ), ly->datasetValue( ds, 4 ) );

    QVERIFY( ly->isFaceActive( ds, 0 ) );
  }
}

void TestQgsMeshLayer::test_read_vertex_scalar_dataset()
{
  QList<const QgsMeshLayer *> layers;
  layers.append( mMemoryLayer );
  layers.append( mMdalLayer );

  for ( const QgsMeshLayer *ly : std::as_const( layers ) )
  {
    const QgsMeshDataProvider *dp = ly->dataProvider();
    QVERIFY( dp != nullptr );
    QVERIFY( dp->isValid() );

    QCOMPARE( 5, dp->datasetGroupCount() );
    QCOMPARE( 5, ly->datasetGroupCount() );

    for ( int i = 0; i < 2; ++i )
    {
      const QgsMeshDatasetIndex ds( 1, i );

      QgsMeshDatasetGroupMetadata meta = dp->datasetGroupMetadata( ds );
      if ( dp->name() == "mesh_memory"_L1 )
      {
        QCOMPARE( meta.extraOptions()["description"], QString( "Vertex Scalar Dataset" ) );
        QCOMPARE( meta.extraOptions()["meta2"], QString( "best dataset" ) );
      }
      QCOMPARE( meta.name(), QString( "VertexScalarDataset" ) );
      QVERIFY( meta.isScalar() );
      QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnVertices );

      QgsMeshDatasetMetadata dmeta = dp->datasetMetadata( ds );
      QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
      QVERIFY( dmeta.isValid() );

      // We have 5 values, since dp->vertexCount() = 5
      QCOMPARE( QgsMeshDatasetValue( 1.0 + i ), dp->datasetValue( ds, 0 ) );
      QCOMPARE( QgsMeshDatasetValue( 2.0 + i ), dp->datasetValue( ds, 1 ) );
      QCOMPARE( QgsMeshDatasetValue( 3.0 + i ), dp->datasetValue( ds, 2 ) );
      QCOMPARE( QgsMeshDatasetValue( 2.0 + i ), dp->datasetValue( ds, 3 ) );
      QCOMPARE( QgsMeshDatasetValue( 1.0 + i ), dp->datasetValue( ds, 4 ) );

      QVERIFY( dp->isFaceActive( ds, 0 ) );

      meta = ly->datasetGroupMetadata( ds );
      if ( dp->name() == "mesh_memory"_L1 )
      {
        QCOMPARE( meta.extraOptions()["description"], QString( "Vertex Scalar Dataset" ) );
        QCOMPARE( meta.extraOptions()["meta2"], QString( "best dataset" ) );
      }
      QCOMPARE( meta.name(), QString( "VertexScalarDataset" ) );
      QVERIFY( meta.isScalar() );
      QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnVertices );

      dmeta = ly->datasetMetadata( ds );
      QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
      QVERIFY( dmeta.isValid() );

      // We have 5 values, since dp->vertexCount() = 5
      QCOMPARE( QgsMeshDatasetValue( 1.0 + i ), ly->datasetValue( ds, 0 ) );
      QCOMPARE( QgsMeshDatasetValue( 2.0 + i ), ly->datasetValue( ds, 1 ) );
      QCOMPARE( QgsMeshDatasetValue( 3.0 + i ), ly->datasetValue( ds, 2 ) );
      QCOMPARE( QgsMeshDatasetValue( 2.0 + i ), ly->datasetValue( ds, 3 ) );
      QCOMPARE( QgsMeshDatasetValue( 1.0 + i ), ly->datasetValue( ds, 4 ) );

      QVERIFY( ly->isFaceActive( ds, 0 ) );
    }
  }
}

void TestQgsMeshLayer::test_read_vertex_vector_dataset()
{
  QList<const QgsMeshLayer *> layers;
  layers.append( mMemoryLayer );
  layers.append( mMdalLayer );

  for ( const QgsMeshLayer *ly : std::as_const( layers ) )
  {
    const QgsMeshDataProvider *dp = ly->dataProvider();
    QVERIFY( dp != nullptr );
    QVERIFY( dp->isValid() );

    QCOMPARE( 5, dp->datasetGroupCount() );
    QCOMPARE( 5, ly->datasetGroupCount() );

    for ( int i = 0; i < 2; ++i )
    {
      const QgsMeshDatasetIndex ds( 2, i );

      QgsMeshDatasetGroupMetadata meta = dp->datasetGroupMetadata( ds );
      if ( dp->name() == "mesh_memory"_L1 )
        QCOMPARE( meta.extraOptions()["description"], QString( "Vertex Vector Dataset" ) );
      QCOMPARE( meta.name(), QString( "VertexVectorDataset" ) );
      QVERIFY( !meta.isScalar() );
      QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnVertices );

      QgsMeshDatasetMetadata dmeta = dp->datasetMetadata( ds );
      QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
      QVERIFY( dmeta.isValid() );

      // We have 5 values, since dp->vertexCount() = 5
      QCOMPARE( QgsMeshDatasetValue( 1 + i, 1 + i ), dp->datasetValue( ds, 0 ) );
      QCOMPARE( QgsMeshDatasetValue( 2 + i, 1 + i ), dp->datasetValue( ds, 1 ) );
      QCOMPARE( QgsMeshDatasetValue( 3 + i, 2 + i ), dp->datasetValue( ds, 2 ) );
      QCOMPARE( QgsMeshDatasetValue( 2 + i, 2 + i ), dp->datasetValue( ds, 3 ) );
      QCOMPARE( QgsMeshDatasetValue( 1 + i, -2 + i ), dp->datasetValue( ds, 4 ) );

      QVERIFY( dp->isFaceActive( ds, 0 ) );

      meta = ly->datasetGroupMetadata( ds );
      if ( dp->name() == "mesh_memory"_L1 )
        QCOMPARE( meta.extraOptions()["description"], QString( "Vertex Vector Dataset" ) );
      QCOMPARE( meta.name(), QString( "VertexVectorDataset" ) );
      QVERIFY( !meta.isScalar() );
      QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnVertices );

      dmeta = ly->datasetMetadata( ds );
      QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
      QVERIFY( dmeta.isValid() );

      // We have 5 values, since dp->vertexCount() = 5
      QCOMPARE( QgsMeshDatasetValue( 1 + i, 1 + i ), ly->datasetValue( ds, 0 ) );
      QCOMPARE( QgsMeshDatasetValue( 2 + i, 1 + i ), ly->datasetValue( ds, 1 ) );
      QCOMPARE( QgsMeshDatasetValue( 3 + i, 2 + i ), ly->datasetValue( ds, 2 ) );
      QCOMPARE( QgsMeshDatasetValue( 2 + i, 2 + i ), ly->datasetValue( ds, 3 ) );
      QCOMPARE( QgsMeshDatasetValue( 1 + i, -2 + i ), ly->datasetValue( ds, 4 ) );

      QVERIFY( ly->isFaceActive( ds, 0 ) );
    }
  }
}

void TestQgsMeshLayer::test_read_face_scalar_dataset()
{
  QList<const QgsMeshLayer *> layers;
  layers.append( mMemoryLayer );
  layers.append( mMdalLayer );

  for ( const QgsMeshLayer *ly : std::as_const( layers ) )
  {
    const QgsMeshDataProvider *dp = ly->dataProvider();
    QVERIFY( dp != nullptr );
    QVERIFY( dp->isValid() );

    QCOMPARE( 5, dp->datasetGroupCount() );
    QCOMPARE( 5, ly->datasetGroupCount() );

    for ( int i = 0; i < 2; ++i )
    {
      const QgsMeshDatasetIndex ds( 3, i );

      QgsMeshDatasetGroupMetadata meta = dp->datasetGroupMetadata( ds );
      if ( dp->name() == "mesh_memory"_L1 )
        QCOMPARE( meta.extraOptions()["description"], QString( "Face Scalar Dataset" ) );
      QCOMPARE( meta.name(), QString( "FaceScalarDataset" ) );
      QVERIFY( meta.isScalar() );
      QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnFaces );

      QgsMeshDatasetMetadata dmeta = dp->datasetMetadata( ds );
      QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
      QVERIFY( dmeta.isValid() );

      // We have 2 values, since dp->faceCount() = 2
      QCOMPARE( QgsMeshDatasetValue( 1 + i ), dp->datasetValue( ds, 0 ) );
      QCOMPARE( QgsMeshDatasetValue( 2 + i ), dp->datasetValue( ds, 1 ) );

      QVERIFY( dp->isFaceActive( ds, 0 ) );

      meta = ly->datasetGroupMetadata( ds );
      if ( dp->name() == "mesh_memory"_L1 )
        QCOMPARE( meta.extraOptions()["description"], QString( "Face Scalar Dataset" ) );
      QCOMPARE( meta.name(), QString( "FaceScalarDataset" ) );
      QVERIFY( meta.isScalar() );
      QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnFaces );

      dmeta = ly->datasetMetadata( ds );
      QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
      QVERIFY( dmeta.isValid() );

      // We have 2 values, since dp->faceCount() = 2
      QCOMPARE( QgsMeshDatasetValue( 1 + i ), ly->datasetValue( ds, 0 ) );
      QCOMPARE( QgsMeshDatasetValue( 2 + i ), ly->datasetValue( ds, 1 ) );

      QVERIFY( ly->isFaceActive( ds, 0 ) );
    }
  }
}


void TestQgsMeshLayer::test_read_face_vector_dataset()
{
  QList<const QgsMeshLayer *> layers;
  layers.append( mMemoryLayer );
  layers.append( mMdalLayer );

  for ( const QgsMeshLayer *ly : std::as_const( layers ) )
  {
    const QgsMeshDataProvider *dp = ly->dataProvider();
    QVERIFY( dp != nullptr );
    QVERIFY( dp->isValid() );

    QCOMPARE( 5, dp->datasetGroupCount() );
    QCOMPARE( 5, ly->datasetGroupCount() );

    for ( int i = 0; i < 2; ++i )
    {
      const QgsMeshDatasetIndex ds( 4, i );

      QgsMeshDatasetGroupMetadata meta = dp->datasetGroupMetadata( ds );
      if ( dp->name() == "mesh_memory"_L1 )
        QCOMPARE( meta.extraOptions()["description"], QString( "Face Vector Dataset" ) );
      QCOMPARE( meta.name(), QString( "FaceVectorDataset" ) );
      QVERIFY( !meta.isScalar() );
      QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnFaces );

      QgsMeshDatasetMetadata dmeta = dp->datasetMetadata( ds );
      QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
      QVERIFY( dmeta.isValid() );

      // We have 2 values, since dp->faceCount() = 2
      QCOMPARE( QgsMeshDatasetValue( 1 + i, 1 + i ), dp->datasetValue( ds, 0 ) );
      QCOMPARE( QgsMeshDatasetValue( 2 + i, 2 + i ), dp->datasetValue( ds, 1 ) );

      QVERIFY( dp->isFaceActive( ds, 0 ) );

      meta = ly->datasetGroupMetadata( ds );
      if ( dp->name() == "mesh_memory"_L1 )
        QCOMPARE( meta.extraOptions()["description"], QString( "Face Vector Dataset" ) );
      QCOMPARE( meta.name(), QString( "FaceVectorDataset" ) );
      QVERIFY( !meta.isScalar() );
      QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnFaces );

      dmeta = ly->datasetMetadata( ds );
      QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
      QVERIFY( dmeta.isValid() );

      // We have 2 values, since dp->faceCount() = 2
      QCOMPARE( QgsMeshDatasetValue( 1 + i, 1 + i ), ly->datasetValue( ds, 0 ) );
      QCOMPARE( QgsMeshDatasetValue( 2 + i, 2 + i ), ly->datasetValue( ds, 1 ) );

      QVERIFY( ly->isFaceActive( ds, 0 ) );
    }
  }
}

void TestQgsMeshLayer::test_read_vertex_scalar_dataset_with_inactive_face()
{
  const QString uri( mDataDir + "/quad_and_triangle.2dm" );
  QgsMeshLayer layer( uri, "Triangle and Quad MDAL", "mdal" );
  layer.dataProvider()->addDataset( mDataDir + "/quad_and_triangle_vertex_scalar_with_inactive_face.dat" );
  QgsMeshDataProvider *dp = layer.dataProvider();
  QVERIFY( dp != nullptr );
  QVERIFY( dp->isValid() );
  QCOMPARE( 2, dp->datasetGroupCount() );
  QCOMPARE( 2, layer.datasetGroupCount() );

  for ( int i = 0; i < 2; ++i )
  {
    const QgsMeshDatasetIndex ds( 1, i );

    QgsMeshDatasetGroupMetadata meta = dp->datasetGroupMetadata( ds );
    QCOMPARE( meta.name(), QString( "VertexScalarDatasetWithInactiveFace1" ) );
    QVERIFY( meta.isScalar() );
    QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnVertices );

    QgsMeshDatasetMetadata dmeta = dp->datasetMetadata( ds );
    QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
    QVERIFY( dmeta.isValid() );

    // We have 5 values, since dp->vertexCount() = 5
    QCOMPARE( QgsMeshDatasetValue( 1.0 + i ), dp->datasetValue( ds, 0 ) );
    QCOMPARE( QgsMeshDatasetValue( 2.0 + i ), dp->datasetValue( ds, 1 ) );
    QCOMPARE( QgsMeshDatasetValue( 3.0 + i ), dp->datasetValue( ds, 2 ) );
    QCOMPARE( QgsMeshDatasetValue( 2.0 + i ), dp->datasetValue( ds, 3 ) );
    QCOMPARE( QgsMeshDatasetValue( 1.0 + i ), dp->datasetValue( ds, 4 ) );

    // We have 2 faces
    QVERIFY( !dp->isFaceActive( ds, 0 ) );
    QVERIFY( dp->isFaceActive( ds, 1 ) );

    meta = layer.datasetGroupMetadata( ds );
    QCOMPARE( meta.name(), QString( "VertexScalarDatasetWithInactiveFace1" ) );
    QVERIFY( meta.isScalar() );
    QVERIFY( meta.dataType() == QgsMeshDatasetGroupMetadata::DataOnVertices );

    dmeta = layer.datasetMetadata( ds );
    QVERIFY( qgsDoubleNear( dmeta.time(), i ) );
    QVERIFY( dmeta.isValid() );

    // We have 5 values, since dp->vertexCount() = 5
    QCOMPARE( QgsMeshDatasetValue( 1.0 + i ), layer.datasetValue( ds, 0 ) );
    QCOMPARE( QgsMeshDatasetValue( 2.0 + i ), layer.datasetValue( ds, 1 ) );
    QCOMPARE( QgsMeshDatasetValue( 3.0 + i ), layer.datasetValue( ds, 2 ) );
    QCOMPARE( QgsMeshDatasetValue( 2.0 + i ), layer.datasetValue( ds, 3 ) );
    QCOMPARE( QgsMeshDatasetValue( 1.0 + i ), layer.datasetValue( ds, 4 ) );

    // We have 2 faces
    QVERIFY( !layer.isFaceActive( ds, 0 ) );
    QVERIFY( layer.isFaceActive( ds, 1 ) );
  }
}

void TestQgsMeshLayer::test_extent()
{
  const QgsRectangle expectedExtent( 1000.0, 2000.0, 3000.0, 3000.0 );

  QCOMPARE( mMemoryLayer->extent(), expectedExtent );
  QCOMPARE( mMemoryLayer->dataProvider()->extent(), expectedExtent );

  QCOMPARE( mMdalLayer->extent(), expectedExtent );
  QCOMPARE( mMdalLayer->dataProvider()->extent(), expectedExtent );
}

void TestQgsMeshLayer::test_write_read_project()
{
  QgsProject prj;
  prj.addMapLayer( mMemoryLayer->clone() );
  prj.addMapLayer( mMdalLayer->clone() );

  QTemporaryFile f;
  QVERIFY( f.open() );
  f.close();
  prj.setFileName( f.fileName() );
  prj.write();

  QgsProject prj2;
  prj2.setFileName( f.fileName() );
  QVERIFY( prj2.read() );
  const QVector<QgsMapLayer *> layers = prj2.layers<QgsMapLayer *>();
  QVERIFY( layers.size() == 2 );
}

void TestQgsMeshLayer::test_path()
{
  QDir dir1( QDir::tempPath() + u"/mesh_layer_test/dir1"_s );
  dir1.mkpath( dir1.path() );
  Q_ASSERT( dir1.exists() );
  QFile meshLayerFile( mDataDir + u"/quad_and_triangle.2dm"_s );
  QFile datasetFile( mDataDir + u"/quad_and_triangle_vertex_scalar_with_inactive_face.dat"_s );
  meshLayerFile.copy( dir1.filePath( u"quad_and_triangle.2dm"_s ) );
  datasetFile.copy( dir1.filePath( u"dataseGroup.dat"_s ) );

  QString meshLayerUri = u"2DM:\""_s + dir1.filePath( u"quad_and_triangle.2dm"_s ) + u"\""_s;
  auto meshLayer = std::make_unique<QgsMeshLayer>( meshLayerUri, u"mesh layer"_s, u"mdal"_s );
  Q_ASSERT( meshLayer->isValid() );
  meshLayer->addDatasets( dir1.filePath( u"dataseGroup.dat"_s ) );

  QCOMPARE( meshLayer->datasetGroupCount(), 2 );
  QgsProject project1;
  project1.addMapLayer( meshLayer.release() );
  // write project with absolute path
  project1.setFilePathStorage( Qgis::FilePathType::Absolute );
  project1.write( dir1.filePath( u"project.qgz"_s ) );
  project1.clear();

  // Open another project with the project file, set to relative and save the project under another name
  QgsProject project2;
  project2.read( dir1.filePath( u"project.qgz"_s ) );
  project2.setFilePathStorage( Qgis::FilePathType::Relative );
  project2.write( dir1.filePath( u"project_2.qgz"_s ) );

  // Move relative project and mesh layer files to another folder
  QDir dir2( QDir::tempPath() + u"/mesh_layer_test/dir2"_s );
  dir2.mkpath( dir2.path() );
  Q_ASSERT( dir2.exists() );
  QFileInfoList dir1Files = dir1.entryInfoList();
  for ( const QFileInfo &fileInfo : std::as_const( dir1Files ) )
  {
    if ( fileInfo.fileName() != "project.qgz"_L1 )
    {
      QFile::copy( fileInfo.filePath(), dir2.filePath( fileInfo.fileName() ) );
      QFile::remove( fileInfo.filePath() );
    }
  }

  // Reopen the absolute project
  project1.read( dir1.filePath( u"project.qgz"_s ) );
  QMap<QString, QgsMapLayer *> layers1 = project1.mapLayers();
  QCOMPARE( layers1.count(), 1 );

  // Check if the mesh is still here but invalid
  QgsMeshLayer *meshLayer1 = qobject_cast<QgsMeshLayer *>( layers1.first() );
  QVERIFY( meshLayer1 );
  QVERIFY( !meshLayer1->isValid() );
  QCOMPARE( meshLayer1->name(), u"mesh layer"_s );
  QCOMPARE( meshLayer1->datasetGroupCount(), 0 );
  dir1.removeRecursively();

  // Read the relative project
  project2.read( dir2.filePath( u"project_2.qgz"_s ) );
  QMap<QString, QgsMapLayer *> layers2 = project2.mapLayers();
  QCOMPARE( layers2.count(), 1 );

  QgsMeshLayer *meshLayer2 = qobject_cast<QgsMeshLayer *>( layers2.first() );
  QVERIFY( meshLayer2 );
  QVERIFY( meshLayer2->isValid() );
  QCOMPARE( meshLayer2->name(), u"mesh layer"_s );
  QCOMPARE( meshLayer2->datasetGroupCount(), 2 );
  dir2.removeRecursively();
}

void TestQgsMeshLayer::test_reload()
{
  //init file for the test
  const QString uri1( mDataDir + "/quad_and_triangle.2dm" );
  QFile fileSource1( uri1 );

  const QString uri2( mDataDir + "/quad_flower.2dm" );
  QFile fileSource2( uri2 );

  QTemporaryFile testFile;

  auto copyToTemporaryFile = []( QFile &fileTocopy, QTemporaryFile &tempFile ) {
    QDataStream streamToCopy( &fileTocopy );
    QDataStream streamTemporaryFile( &tempFile );
    QVERIFY( tempFile.open() );
    QVERIFY( fileTocopy.open( QIODevice::ReadOnly ) );

    while ( !streamToCopy.atEnd() )
    {
      char *rd = new char[1];
      const int len = streamToCopy.readRawData( rd, 1 );
      streamTemporaryFile.writeRawData( rd, len );
    }
    fileTocopy.close();
    tempFile.close();
  };

  //copy the quad_and_triangle.2dm to the temporary testFile
  copyToTemporaryFile( fileSource1, testFile );

  //create layer with temporary file
  QgsMeshLayer layer( testFile.fileName(), "Test", "mdal" );
  layer.updateTriangularMesh(); //to active the lazy loading of mesh data

  //Test if the layer matches with quad and triangle
  QCOMPARE( layer.datasetGroupCount(), 1 );
  QCOMPARE( layer.datasetGroupTreeRootItem()->childCount(), 1 );
  QCOMPARE( 5, layer.nativeMesh()->vertexCount() );
  QCOMPARE( 2, layer.nativeMesh()->faceCount() );

  //Test dataSet in quad and triangle
  const QgsMeshDatasetIndex ds( 0, 0 );
  QCOMPARE( QgsMeshDatasetValue( 20 ), layer.datasetValue( ds, 0 ) );
  QCOMPARE( QgsMeshDatasetValue( 30 ), layer.datasetValue( ds, 1 ) );
  QCOMPARE( QgsMeshDatasetValue( 40 ), layer.datasetValue( ds, 2 ) );
  QCOMPARE( QgsMeshDatasetValue( 50 ), layer.datasetValue( ds, 3 ) );
  QCOMPARE( QgsMeshDatasetValue( 10 ), layer.datasetValue( ds, 4 ) );

  //copy the quad_flower.2dm to the temporary testFile
  copyToTemporaryFile( fileSource2, testFile );

  //reload the layer
  layer.reload();

  //Test if the layer matches with quad flower
  QCOMPARE( layer.dataProvider()->datasetGroupCount(), 1 );
  QCOMPARE( layer.datasetGroupTreeRootItem()->childCount(), 1 );
  QCOMPARE( 8, layer.nativeMesh()->vertexCount() );
  QCOMPARE( 5, layer.nativeMesh()->faceCount() );

  //Test dataSet in quad flower
  QCOMPARE( QgsMeshDatasetValue( 200 ), layer.dataProvider()->datasetValue( ds, 0 ) );
  QCOMPARE( QgsMeshDatasetValue( 200 ), layer.dataProvider()->datasetValue( ds, 1 ) );
  QCOMPARE( QgsMeshDatasetValue( 800 ), layer.dataProvider()->datasetValue( ds, 2 ) );
  QCOMPARE( QgsMeshDatasetValue( 200 ), layer.dataProvider()->datasetValue( ds, 3 ) );
  QCOMPARE( QgsMeshDatasetValue( 200 ), layer.dataProvider()->datasetValue( ds, 4 ) );
  QCOMPARE( QgsMeshDatasetValue( 800 ), layer.dataProvider()->datasetValue( ds, 5 ) );
  QCOMPARE( QgsMeshDatasetValue( 800 ), layer.dataProvider()->datasetValue( ds, 6 ) );
  QCOMPARE( QgsMeshDatasetValue( 800 ), layer.dataProvider()->datasetValue( ds, 7 ) );
}

void TestQgsMeshLayer::test_reload_extra_dataset()
{
  //init files for the test
  QgsMeshLayer layer( mDataDir + "/quad_and_triangle.2dm", "MDAL layer", "mdal" );

  QCOMPARE( layer.dataProvider()->extraDatasets().count(), 0 );
  QCOMPARE( layer.dataProvider()->datasetGroupCount(), 1 );
  QCOMPARE( layer.datasetGroupTreeRootItem()->childCount(), 1 );

  const QString datasetUri_1( mDataDir + "/quad_and_triangle_vertex_scalar.dat" );
  QFile dataSetFile_1( datasetUri_1 );


  const QString datasetUri_2( mDataDir + "/quad_and_triangle_vertex_scalar_incompatible_mesh.dat" );
  QFile dataSetFile_2( datasetUri_2 );

  const QString datasetUri_3( mDataDir + "/quad_and_triangle_vertex_vector.dat" );
  QFile dataSetFile_3( datasetUri_3 );

  QTemporaryFile testFileDataSet;

  auto copyToTemporaryFile = []( QFile &fileTocopy, QTemporaryFile &tempFile ) {
    QDataStream streamToCopy( &fileTocopy );
    QDataStream streamTemporaryFile( &tempFile );
    QVERIFY( tempFile.open() );
    QVERIFY( fileTocopy.open( QIODevice::ReadOnly ) );

    while ( !streamToCopy.atEnd() )
    {
      char *rd = new char[1];
      const int len = streamToCopy.readRawData( rd, 1 );
      streamTemporaryFile.writeRawData( rd, len );
    }
    fileTocopy.close();
    tempFile.close();
  };

  //copy the qad_and_triangle_vertex_scalar.dat to the temporary testFile
  copyToTemporaryFile( dataSetFile_1, testFileDataSet );

  //add the dataset from temporary file and test
  QVERIFY( layer.addDatasets( testFileDataSet.fileName() ) );
  QCOMPARE( layer.dataProvider()->extraDatasets().count(), 1 );
  QCOMPARE( layer.dataProvider()->datasetGroupCount(), 2 );
  QCOMPARE( layer.datasetGroupCount(), 2 );
  QCOMPARE( layer.datasetGroupTreeRootItem()->childCount(), 2 );

  QMap<int, QString> indexToName;
  QList<int> indexes = layer.datasetGroupsIndexes();
  for ( int index : std::as_const( indexes ) )
    indexToName.insert( index, layer.datasetGroupMetadata( QgsMeshDatasetIndex( index, 0 ) ).name() );

  //copy the qad_and_triangle_vertex_scalar_incompatible_mesh.dat to the temporary testFile
  copyToTemporaryFile( dataSetFile_2, testFileDataSet );

  layer.reload();

  //test if dataset presence
  QCOMPARE( layer.dataProvider()->extraDatasets().count(), 1 );  //uri still present
  QCOMPARE( layer.dataProvider()->datasetGroupCount(), 1 );      //dataset not loaded in the provider
  QCOMPARE( layer.datasetGroupCount(), 1 );                      //dataset not registered anymore in the mesh layer
  QCOMPARE( layer.datasetGroupTreeRootItem()->childCount(), 1 ); //dataset group tree item hasn't anymore the item

  indexes = layer.datasetGroupsIndexes();
  for ( int index : std::as_const( indexes ) )
    QCOMPARE( indexToName.value( index ), layer.datasetGroupMetadata( QgsMeshDatasetIndex( index, 0 ) ).name() );

  //copy again the qad_and_triangle_vertex_scalar.dat to the temporary testFile
  copyToTemporaryFile( dataSetFile_1, testFileDataSet );

  layer.reload();

  //add the data set from temporary test File and test
  QCOMPARE( layer.dataProvider()->extraDatasets().count(), 1 );
  QCOMPARE( layer.dataProvider()->datasetGroupCount(), 2 );
  QCOMPARE( layer.datasetGroupCount(), 2 );
  QCOMPARE( layer.datasetGroupTreeRootItem()->childCount(), 2 );

  indexes = layer.datasetGroupsIndexes();
  for ( int index : std::as_const( indexes ) )
    QCOMPARE( indexToName.value( index ), layer.datasetGroupMetadata( QgsMeshDatasetIndex( index, 0 ) ).name() );

  //copy a invalid file to the temporary testFile
  QVERIFY( testFileDataSet.open() );
  QDataStream streamTestFile( &testFileDataSet );
  streamTestFile.writeBytes( "x", 1 );
  testFileDataSet.close();

  layer.reload();

  //test dataset presence
  QCOMPARE( layer.dataProvider()->extraDatasets().count(), 1 );
  QCOMPARE( layer.dataProvider()->datasetGroupCount(), 1 );
  QCOMPARE( layer.datasetGroupCount(), 1 );                      //dataset not registered anymore in the mesh layer
  QCOMPARE( layer.datasetGroupTreeRootItem()->childCount(), 1 ); //dataset group tree item hasn't anymore the item

  indexes = layer.datasetGroupsIndexes();
  for ( int index : std::as_const( indexes ) )
    QCOMPARE( indexToName.value( index ), layer.datasetGroupMetadata( QgsMeshDatasetIndex( index, 0 ) ).name() );

  //copy again the qad_and_triangle_vertex_scalar.dat to the temporary testFile
  copyToTemporaryFile( dataSetFile_1, testFileDataSet );

  layer.reload();

  QCOMPARE( layer.dataProvider()->extraDatasets().count(), 1 );
  QCOMPARE( layer.dataProvider()->datasetGroupCount(), 2 );
  QCOMPARE( layer.datasetGroupCount(), 2 );
  QCOMPARE( layer.datasetGroupTreeRootItem()->childCount(), 2 );

  // Add twice the same file - not allow since 3.42
  QCOMPARE( layer.addDatasets( testFileDataSet.fileName() ), false ); //dataset added

  indexes = layer.datasetGroupsIndexes();
  for ( int index : std::as_const( indexes ) )
    QCOMPARE( indexToName.value( index ), layer.datasetGroupMetadata( QgsMeshDatasetIndex( index, 0 ) ).name() );

  //add another dataset
  QTemporaryFile testFileDataSet_3;
  copyToTemporaryFile( dataSetFile_3, testFileDataSet_3 );

  QVERIFY( layer.addDatasets( testFileDataSet_3.fileName() ) );
  QCOMPARE( layer.dataProvider()->extraDatasets().count(), 2 );
  QCOMPARE( layer.dataProvider()->datasetGroupCount(), 3 );
  QCOMPARE( layer.datasetGroupCount(), 3 );
  QCOMPARE( layer.datasetGroupTreeRootItem()->childCount(), 3 );

  //Test dataSet
  const QgsMeshDatasetIndex ds( 2, 0 );
  QCOMPARE( QgsMeshDatasetValue( 1, 1 ), layer.datasetValue( ds, 0 ) );
  QCOMPARE( QgsMeshDatasetValue( 2, 1 ), layer.datasetValue( ds, 1 ) );
  QCOMPARE( QgsMeshDatasetValue( 3, 2 ), layer.datasetValue( ds, 2 ) );
  QCOMPARE( QgsMeshDatasetValue( 2, 2 ), layer.datasetValue( ds, 3 ) );
  QCOMPARE( QgsMeshDatasetValue( 1, -2 ), layer.datasetValue( ds, 4 ) );
}

void TestQgsMeshLayer::test_mesh_simplification()
{
  const QgsCoordinateTransform invalidTransform;
  mMdal3DLayer->updateTriangularMesh( invalidTransform );
  QgsTriangularMesh *baseMesh = mMdal3DLayer->triangularMesh();

  QCOMPARE( baseMesh->triangles().count(), 640 );

  // Simplify with reduction factor lesser than 1
  QVector<QgsTriangularMesh *> simplifiedMeshes = baseMesh->simplifyMesh( 0.5, 1 );
  QCOMPARE( simplifiedMeshes.count(), 0 );

  // Simplify with reduction factor equal to 2
  simplifiedMeshes = baseMesh->simplifyMesh( 2, 1 );
  QCOMPARE( simplifiedMeshes.count(), 5 );
  QCOMPARE( simplifiedMeshes.at( 0 )->triangles().count(), 320 );
  QCOMPARE( simplifiedMeshes.at( 1 )->triangles().count(), 112 );
  QCOMPARE( simplifiedMeshes.at( 2 )->triangles().count(), 80 );
  QCOMPARE( simplifiedMeshes.at( 3 )->triangles().count(), 32 );
  QCOMPARE( simplifiedMeshes.at( 4 )->triangles().count(), 5 );

  // Delete simplified meshes
  for ( QgsTriangularMesh *m : std::as_const( simplifiedMeshes ) )
    delete m;
}

void TestQgsMeshLayer::test_snap_on_mesh()
{
  //1D mesh
  mMdal1DLayer->updateTriangularMesh();
  double searchRadius = 10;

  QgsPointXY snappedPoint;

  //1D mesh
  snappedPoint = mMdal1DLayer->snapOnElement( QgsMesh::Vertex, QgsPointXY(), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY() );
  snappedPoint = mMdal1DLayer->snapOnElement( QgsMesh::Vertex, QgsPointXY( 1002, 2005 ), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY( 1000, 2000 ) );
  snappedPoint = mMdal1DLayer->snapOnElement( QgsMesh::Edge, QgsPointXY( 1002, 2005 ), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY( 1002, 2000 ) );
  snappedPoint = mMdal1DLayer->snapOnElement( QgsMesh::Edge, QgsPointXY( 998, 2005 ), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY( 1000, 2000 ) );
  snappedPoint = mMdal1DLayer->snapOnElement( QgsMesh::Edge, QgsPointXY( 990, 2010 ), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY() );
  snappedPoint = mMdal1DLayer->snapOnElement( QgsMesh::Vertex, QgsPointXY( 2002, 2998 ), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY( 2000, 3000 ) );


  //2D mesh
  mMdalLayer->updateTriangularMesh();
  snappedPoint = mMdalLayer->snapOnElement( QgsMesh::Vertex, QgsPointXY(), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY() );
  snappedPoint = mMdalLayer->snapOnElement( QgsMesh::Vertex, QgsPointXY(), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY() );
  snappedPoint = mMdalLayer->snapOnElement( QgsMesh::Vertex, QgsPointXY( 1002, 2005 ), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY( 1000, 2000 ) );
  snappedPoint = mMdalLayer->snapOnElement( QgsMesh::Vertex, QgsPointXY( 2002, 2998 ), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY( 2000, 3000 ) );
  snappedPoint = mMdalLayer->snapOnElement( QgsMesh::Face, QgsPointXY( 998, 1998 ), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY( 1500, 2500 ) );
  snappedPoint = mMdalLayer->snapOnElement( QgsMesh::Face, QgsPointXY( 1002, 2001 ), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY( 1500, 2500 ) );
  snappedPoint = mMdalLayer->snapOnElement( QgsMesh::Face, QgsPointXY( 1998, 2998 ), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY( 1500, 2500 ) );
  snappedPoint = mMdalLayer->snapOnElement( QgsMesh::Face, QgsPointXY( 2002, 1998 ), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY( 2333.33333333, 2333.333333333 ) );
  snappedPoint = mMdalLayer->snapOnElement( QgsMesh::Face, QgsPointXY( 500, 500 ), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY() );

  // same test but with coordinates in geographic system with transform coordinates
  QgsCoordinateReferenceSystem wgs84Crs;
  wgs84Crs.createFromProj( "+proj=longlat +datum=WGS84 +no_defs" );
  QVERIFY( wgs84Crs.isValid() );
  QgsCoordinateReferenceSystem EPSG32620crs;
  EPSG32620crs.createFromProj( "+proj=utm +zone=20 +datum=WGS84 +units=m +no_defs" );

  //1D mesh
  mMdal1DLayer->setCrs( EPSG32620crs );
  QgsCoordinateTransform transform( EPSG32620crs, wgs84Crs, QgsProject::instance() );
  mMdal1DLayer->updateTriangularMesh( transform );
  searchRadius = 1;
  snappedPoint = mMdal1DLayer->snapOnElement( QgsMesh::Vertex, QgsPointXY(), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY() );
  snappedPoint = mMdal1DLayer->snapOnElement( QgsMesh::Vertex, transform.transform( QgsPointXY( 1002, 2005 ) ), searchRadius );
  QCOMPARE( snappedPoint, transform.transform( QgsPointXY( 1000, 2000 ) ) );
  snappedPoint = mMdal1DLayer->snapOnElement( QgsMesh::Edge, transform.transform( QgsPointXY( 1002, 2005 ) ), searchRadius );
  QCOMPARE( snappedPoint, transform.transform( QgsPointXY( 1002, 2000 ) ) );
  snappedPoint = mMdal1DLayer->snapOnElement( QgsMesh::Edge, transform.transform( QgsPointXY( 998, 2005 ) ), searchRadius );
  QCOMPARE( snappedPoint, transform.transform( QgsPointXY( 1000, 2000 ) ) );
  snappedPoint = mMdal1DLayer->snapOnElement( QgsMesh::Vertex, transform.transform( QgsPointXY( 2002, 2998 ) ), searchRadius );
  QCOMPARE( snappedPoint, transform.transform( QgsPointXY( 2000, 3000 ) ) );

  //2D mesh
  mMdalLayer->setCrs( EPSG32620crs );
  mMdalLayer->updateTriangularMesh( transform );
  snappedPoint = mMdalLayer->snapOnElement( QgsMesh::Vertex, QgsPointXY(), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY() );
  snappedPoint = mMdalLayer->snapOnElement( QgsMesh::Vertex, QgsPointXY(), searchRadius );
  QCOMPARE( snappedPoint, QgsPointXY() );
  snappedPoint = mMdalLayer->snapOnElement( QgsMesh::Vertex, transform.transform( QgsPointXY( 1002, 2005 ) ), searchRadius );
  QCOMPARE( snappedPoint, transform.transform( QgsPointXY( 1000, 2000 ) ) );
  snappedPoint = mMdalLayer->snapOnElement( QgsMesh::Vertex, transform.transform( QgsPointXY( 2002, 2998 ) ), searchRadius );
  QCOMPARE( snappedPoint, transform.transform( QgsPointXY( 2000, 3000 ) ) );
  snappedPoint = mMdalLayer->snapOnElement( QgsMesh::Face, transform.transform( QgsPointXY( 998, 1998 ) ), searchRadius );
  QCOMPARE( snappedPoint, transform.transform( QgsPointXY( 1500, 2500 ) ) );
  snappedPoint = mMdalLayer->snapOnElement( QgsMesh::Face, transform.transform( QgsPointXY( 1002, 2001 ) ), searchRadius );
  QCOMPARE( snappedPoint, transform.transform( QgsPointXY( 1500, 2500 ) ) );
  snappedPoint = mMdalLayer->snapOnElement( QgsMesh::Face, transform.transform( QgsPointXY( 1998, 2998 ) ), searchRadius );
  QCOMPARE( snappedPoint, transform.transform( QgsPointXY( 1500, 2500 ) ) );
}

void TestQgsMeshLayer::test_closest_element_mesh()
{
  //1D mesh
  mMdal1DLayer->updateTriangularMesh();
  double searchRadius = 10;

  QgsPointXY closestPoint;
  int closestId;

  //1D mesh
  closestId = mMdal1DLayer->closestElement( QgsMesh::Vertex, QgsPointXY(), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY() );
  QCOMPARE( closestId, -1 );
  closestId = mMdal1DLayer->closestElement( QgsMesh::Vertex, QgsPointXY( 1002, 2005 ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY( 1000, 2000 ) );
  QCOMPARE( closestId, 0 );
  closestId = mMdal1DLayer->closestElement( QgsMesh::Edge, QgsPointXY( 1002, 2005 ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY( 1002, 2000 ) );
  QCOMPARE( closestId, 0 );
  closestId = mMdal1DLayer->closestElement( QgsMesh::Edge, QgsPointXY( 998, 2005 ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY( 1000, 2000 ) );
  QCOMPARE( closestId, 0 );
  closestId = mMdal1DLayer->closestElement( QgsMesh::Edge, QgsPointXY( 990, 2010 ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY() );
  QCOMPARE( closestId, -1 );
  closestId = mMdal1DLayer->closestElement( QgsMesh::Vertex, QgsPointXY( 2002, 2998 ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY( 2000, 3000 ) );
  QCOMPARE( closestId, 3 );

  //2D mesh
  mMdalLayer->updateTriangularMesh();
  closestId = mMdalLayer->closestElement( QgsMesh::Vertex, QgsPointXY(), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY() );
  QCOMPARE( closestId, -1 );
  closestId = mMdalLayer->closestElement( QgsMesh::Vertex, QgsPointXY(), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY() );
  QCOMPARE( closestId, -1 );
  closestId = mMdalLayer->closestElement( QgsMesh::Vertex, QgsPointXY( 1002, 2005 ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY( 1000, 2000 ) );
  QCOMPARE( closestId, 0 );
  closestId = mMdalLayer->closestElement( QgsMesh::Vertex, QgsPointXY( 2002, 2998 ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY( 2000, 3000 ) );
  QCOMPARE( closestId, 3 );
  closestId = mMdalLayer->closestElement( QgsMesh::Face, QgsPointXY( 998, 1998 ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY( 1500, 2500 ) );
  QCOMPARE( closestId, 0 );
  closestId = mMdalLayer->closestElement( QgsMesh::Face, QgsPointXY( 1002, 2001 ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY( 1500, 2500 ) );
  QCOMPARE( closestId, 0 );
  closestId = mMdalLayer->closestElement( QgsMesh::Face, QgsPointXY( 1998, 2998 ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY( 1500, 2500 ) );
  QCOMPARE( closestId, 0 );
  closestId = mMdalLayer->closestElement( QgsMesh::Face, QgsPointXY( 2002, 1998 ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY( 2333.33333333, 2333.333333333 ) );
  QCOMPARE( closestId, 1 );
  closestId = mMdalLayer->closestElement( QgsMesh::Face, QgsPointXY( 500, 500 ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY() );
  QCOMPARE( closestId, -1 );

  // same test but with coordinates in geographic system with transform coordinates
  QgsCoordinateReferenceSystem wgs84Crs;
  wgs84Crs.createFromProj( "+proj=longlat +datum=WGS84 +no_defs" );
  QVERIFY( wgs84Crs.isValid() );
  QgsCoordinateReferenceSystem EPSG32620crs;
  EPSG32620crs.createFromProj( "+proj=utm +zone=20 +datum=WGS84 +units=m +no_defs" );

  //1D mesh
  mMdal1DLayer->setCrs( EPSG32620crs );
  QgsCoordinateTransform transform( EPSG32620crs, wgs84Crs, QgsProject::instance() );
  mMdal1DLayer->updateTriangularMesh( transform );
  searchRadius = 1;
  closestId = mMdal1DLayer->closestElement( QgsMesh::Vertex, QgsPointXY(), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY() );
  QCOMPARE( closestId, -1 );
  closestId = mMdal1DLayer->closestElement( QgsMesh::Vertex, transform.transform( QgsPointXY( 1002, 2005 ) ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, transform.transform( QgsPointXY( 1000, 2000 ) ) );
  QCOMPARE( closestId, 0 );
  closestId = mMdal1DLayer->closestElement( QgsMesh::Edge, transform.transform( QgsPointXY( 1002, 2005 ) ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, transform.transform( QgsPointXY( 1002, 2000 ) ) );
  QCOMPARE( closestId, 0 );
  closestId = mMdal1DLayer->closestElement( QgsMesh::Edge, transform.transform( QgsPointXY( 998, 2005 ) ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, transform.transform( QgsPointXY( 1000, 2000 ) ) );
  QCOMPARE( closestId, 0 );
  closestId = mMdal1DLayer->closestElement( QgsMesh::Vertex, transform.transform( QgsPointXY( 2002, 2998 ) ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, transform.transform( QgsPointXY( 2000, 3000 ) ) );
  QCOMPARE( closestId, 3 );

  //2D mesh
  mMdalLayer->setCrs( EPSG32620crs );
  mMdalLayer->updateTriangularMesh( transform );
  closestId = mMdalLayer->closestElement( QgsMesh::Vertex, QgsPointXY(), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY() );
  QCOMPARE( closestId, -1 );
  closestId = mMdalLayer->closestElement( QgsMesh::Vertex, QgsPointXY(), searchRadius, closestPoint );
  QCOMPARE( closestPoint, QgsPointXY() );
  QCOMPARE( closestId, -1 );
  closestId = mMdalLayer->closestElement( QgsMesh::Vertex, transform.transform( QgsPointXY( 1002, 2005 ) ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, transform.transform( QgsPointXY( 1000, 2000 ) ) );
  QCOMPARE( closestId, 0 );
  closestId = mMdalLayer->closestElement( QgsMesh::Vertex, transform.transform( QgsPointXY( 2002, 2998 ) ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, transform.transform( QgsPointXY( 2000, 3000 ) ) );
  QCOMPARE( closestId, 3 );
  closestId = mMdalLayer->closestElement( QgsMesh::Face, transform.transform( QgsPointXY( 998, 1998 ) ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, transform.transform( QgsPointXY( 1500, 2500 ) ) );
  QCOMPARE( closestId, 0 );
  closestId = mMdalLayer->closestElement( QgsMesh::Face, transform.transform( QgsPointXY( 1002, 2001 ) ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, transform.transform( QgsPointXY( 1500, 2500 ) ) );
  QCOMPARE( closestId, 0 );
  closestId = mMdalLayer->closestElement( QgsMesh::Face, transform.transform( QgsPointXY( 1998, 2998 ) ), searchRadius, closestPoint );
  QCOMPARE( closestPoint, transform.transform( QgsPointXY( 1500, 2500 ) ) );
  QCOMPARE( closestId, 0 );
}

void TestQgsMeshLayer::test_dataset_value_from_layer()
{
  QgsMeshDatasetValue value;

  //1D mesh
  mMdal1DLayer->updateTriangularMesh();
  value = mMdal1DLayer->datasetValue( QgsMeshDatasetIndex( 0, 0 ), QgsPointXY( 1500, 2009 ), 10 );
  QCOMPARE( QgsMeshDatasetValue( 25 ), value );
  value = mMdal1DLayer->datasetValue( QgsMeshDatasetIndex( 1, 0 ), QgsPointXY( 2500, 1991 ), 10 );
  QCOMPARE( QgsMeshDatasetValue( 2.5 ), value );
  value = mMdal1DLayer->datasetValue( QgsMeshDatasetIndex( 2, 0 ), QgsPointXY( 2500, 2500 ), 10 );
  QCOMPARE( QgsMeshDatasetValue( 2.5, 2 ), value );
  value = mMdal1DLayer->datasetValue( QgsMeshDatasetIndex( 3, 1 ), QgsPointXY( 2495, 2000 ), 10 );
  QCOMPARE( QgsMeshDatasetValue( 3 ), value );
  value = mMdal1DLayer->datasetValue( QgsMeshDatasetIndex( 4, 1 ), QgsPointXY( 2500, 2495 ), 10 );
  QCOMPARE( QgsMeshDatasetValue( 4, 4 ), value );

  //2D mesh
  mMdalLayer->updateTriangularMesh();
  value = mMdalLayer->datasetValue( QgsMeshDatasetIndex( 0, 0 ), QgsPointXY( 1750, 2250 ) );
  QCOMPARE( QgsMeshDatasetValue( 32.5 ), value );
  value = mMdalLayer->datasetValue( QgsMeshDatasetIndex( 1, 0 ), QgsPointXY( 1750, 2250 ) );
  QCOMPARE( QgsMeshDatasetValue( 1.75 ), value );
  value = mMdalLayer->datasetValue( QgsMeshDatasetIndex( 2, 0 ), QgsPointXY( 1750, 2250 ) );
  QCOMPARE( QgsMeshDatasetValue( 1.75, 1.25 ), value );
  value = mMdalLayer->datasetValue( QgsMeshDatasetIndex( 3, 1 ), QgsPointXY( 1750, 2250 ) );
  QCOMPARE( QgsMeshDatasetValue( 2 ), value );
  value = mMdalLayer->datasetValue( QgsMeshDatasetIndex( 4, 1 ), QgsPointXY( 1750, 2250 ) );
  QCOMPARE( QgsMeshDatasetValue( 2, 2 ), value );
}

void TestQgsMeshLayer::test_dataset_group_item_tree_item()
{
  QgsMeshDatasetGroupTreeItem *rootItem = mMdal3DLayer->datasetGroupTreeRootItem();

  QCOMPARE( rootItem->childCount(), 5 );
  QCOMPARE( rootItem->totalChildCount(), 21 );
  for ( int i = 0; i < rootItem->totalChildCount(); ++i )
    QVERIFY( rootItem->childFromDatasetGroupIndex( i )->isEnabled() );

  QStringList names;
  names
    << "Bed Elevation"
    << "temperature"
    << "Maximums"
    << "Minimums"
    << "Time at Maximums"
    << "Time at Minimums"
    << "velocity"
    << "Maximums"
    << "Minimums"
    << "Time at Maximums"
    << "Time at Minimums"
    << "water depth"
    << "Maximums"
    << "Minimums"
    << "Time at Maximums"
    << "Time at Minimums"
    << "water surface elevation"
    << "Maximums"
    << "Minimums"
    << "Time at Maximums"
    << "Time at Minimums";

  for ( int i = 0; i < rootItem->totalChildCount(); ++i )
    QCOMPARE( rootItem->childFromDatasetGroupIndex( i )->name(), names.at( i ) );

  QCOMPARE( rootItem->child( 0 )->child( 0 ), nullptr );

  rootItem->child( 0 )->appendChild( new QgsMeshDatasetGroupTreeItem( "added item", QString(), true, 21 ) );
  names << "added item";
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 21 ), rootItem->child( 0 )->child( 0 ) );


  QCOMPARE( rootItem->childFromDatasetGroupIndex( 1 ), rootItem->child( 1 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 2 ), rootItem->child( 1 )->child( 0 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 3 ), rootItem->child( 1 )->child( 1 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 4 ), rootItem->child( 1 )->child( 2 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 5 ), rootItem->child( 1 )->child( 3 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 6 ), rootItem->child( 2 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 7 ), rootItem->child( 2 )->child( 0 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 8 ), rootItem->child( 2 )->child( 1 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 9 ), rootItem->child( 2 )->child( 2 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 10 ), rootItem->child( 2 )->child( 3 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 11 ), rootItem->child( 3 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 12 ), rootItem->child( 3 )->child( 0 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 13 ), rootItem->child( 3 )->child( 1 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 14 ), rootItem->child( 3 )->child( 2 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 15 ), rootItem->child( 3 )->child( 3 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 16 ), rootItem->child( 4 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 17 ), rootItem->child( 4 )->child( 0 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 18 ), rootItem->child( 4 )->child( 1 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 19 ), rootItem->child( 4 )->child( 2 ) );
  QCOMPARE( rootItem->childFromDatasetGroupIndex( 20 ), rootItem->child( 4 )->child( 3 ) );

  //Rename some items
  names.replace( 7, "Other name 1" );
  names.replace( 12, "Other name 2" );
  names.replace( 18, "Other name 3" );
  rootItem->childFromDatasetGroupIndex( 7 )->setName( "Other name 1" );
  rootItem->childFromDatasetGroupIndex( 12 )->setName( "Other name 2" );
  rootItem->childFromDatasetGroupIndex( 18 )->setName( "Other name 3" );
  for ( int i = 0; i < rootItem->totalChildCount(); ++i )
    QCOMPARE( rootItem->childFromDatasetGroupIndex( i )->name(), names.at( i ) );

  // Disable some items
  const QList<int> enabledList = rootItem->enabledDatasetGroupIndexes();
  QCOMPARE( enabledList.count(), 22 );
  QList<int> newList = enabledList;
  newList.removeOne( 7 );
  rootItem->childFromDatasetGroupIndex( 7 )->setIsEnabled( false );
  QCOMPARE( newList, rootItem->enabledDatasetGroupIndexes() );
  newList.removeOne( 10 );
  rootItem->childFromDatasetGroupIndex( 10 )->setIsEnabled( false );
  QCOMPARE( newList, rootItem->enabledDatasetGroupIndexes() );
  newList.removeOne( 15 );
  rootItem->childFromDatasetGroupIndex( 15 )->setIsEnabled( false );
  QCOMPARE( newList, rootItem->enabledDatasetGroupIndexes() );

  QDomDocument doc;
  const QgsReadWriteContext context;
  const QDomElement rootElement = rootItem->writeXml( doc, context );

  auto otherRoot = std::make_unique<QgsMeshDatasetGroupTreeItem>( rootElement, context );

  for ( int i = 0; i < rootItem->totalChildCount(); ++i )
    QCOMPARE( otherRoot->childFromDatasetGroupIndex( i )->name(), names.at( i ) );

  for ( int i = 0; i < 21; ++i )
  {
    QVERIFY( otherRoot->childFromDatasetGroupIndex( i ) );
    QCOMPARE( rootItem->childFromDatasetGroupIndex( i )->row(), otherRoot->childFromDatasetGroupIndex( i )->row() );
    QCOMPARE( rootItem->childFromDatasetGroupIndex( i )->name(), otherRoot->childFromDatasetGroupIndex( i )->name() );
    QCOMPARE( rootItem->childFromDatasetGroupIndex( i )->isVector(), otherRoot->childFromDatasetGroupIndex( i )->isVector() );
    QCOMPARE( rootItem->childFromDatasetGroupIndex( i )->isEnabled(), otherRoot->childFromDatasetGroupIndex( i )->isEnabled() );
    QCOMPARE( rootItem->childFromDatasetGroupIndex( i )->childCount(), otherRoot->childFromDatasetGroupIndex( i )->childCount() );
    QCOMPARE( rootItem->childFromDatasetGroupIndex( i )->totalChildCount(), otherRoot->childFromDatasetGroupIndex( i )->totalChildCount() );
  }

  QVERIFY( !otherRoot->childFromDatasetGroupIndex( 7 )->isEnabled() );
  QVERIFY( !otherRoot->childFromDatasetGroupIndex( 10 )->isEnabled() );
  QVERIFY( !otherRoot->childFromDatasetGroupIndex( 15 )->isEnabled() );

  QCOMPARE( otherRoot->child( 0 )->child( 0 ), otherRoot->child( 0 )->child( 0 ) );

  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 1 ), otherRoot->child( 1 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 2 ), otherRoot->child( 1 )->child( 0 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 3 ), otherRoot->child( 1 )->child( 1 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 4 ), otherRoot->child( 1 )->child( 2 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 5 ), otherRoot->child( 1 )->child( 3 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 6 ), otherRoot->child( 2 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 7 ), otherRoot->child( 2 )->child( 0 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 8 ), otherRoot->child( 2 )->child( 1 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 9 ), otherRoot->child( 2 )->child( 2 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 10 ), otherRoot->child( 2 )->child( 3 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 11 ), otherRoot->child( 3 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 12 ), otherRoot->child( 3 )->child( 0 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 13 ), otherRoot->child( 3 )->child( 1 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 14 ), otherRoot->child( 3 )->child( 2 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 15 ), otherRoot->child( 3 )->child( 3 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 16 ), otherRoot->child( 4 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 17 ), otherRoot->child( 4 )->child( 0 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 18 ), otherRoot->child( 4 )->child( 1 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 19 ), otherRoot->child( 4 )->child( 2 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 20 ), otherRoot->child( 4 )->child( 3 ) );
  QCOMPARE( otherRoot->childFromDatasetGroupIndex( 21 ), otherRoot->child( 0 )->child( 0 ) );
}

void TestQgsMeshLayer::test_memory_dataset_group()
{
  const int vertexCount = mMdalLayer->dataProvider()->vertexCount();
  const int faceCount = mMdalLayer->dataProvider()->faceCount();

  QCOMPARE( mMdalLayer->datasetGroupCount(), 5 );

  std::unique_ptr<QgsMeshMemoryDatasetGroup> goodDatasetGroupVertices( new QgsMeshMemoryDatasetGroup );
  std::unique_ptr<QgsMeshMemoryDatasetGroup> badDatasetGroupVertices( new QgsMeshMemoryDatasetGroup );
  goodDatasetGroupVertices->setName( u"good vertices datasets"_s );
  goodDatasetGroupVertices->setDataType( QgsMeshDatasetGroupMetadata::DataOnVertices );
  badDatasetGroupVertices->setDataType( QgsMeshDatasetGroupMetadata::DataOnVertices );
  for ( int i = 1; i < 10; i++ )
  {
    const std::shared_ptr<QgsMeshMemoryDataset> gds = std::make_shared<QgsMeshMemoryDataset>();
    const std::shared_ptr<QgsMeshMemoryDataset> bds = std::make_shared<QgsMeshMemoryDataset>();
    for ( int v = 0; v < vertexCount; ++v )
      gds->values.append( QgsMeshDatasetValue( v / 2.0 ) );
    bds->values.append( QgsMeshDatasetValue( 2.0 ) );
    gds->valid = true;
    bds->valid = true;
    goodDatasetGroupVertices->addDataset( gds );
    badDatasetGroupVertices->addDataset( bds );
  }

  QVERIFY( mMdalLayer->addDatasets( goodDatasetGroupVertices.release() ) );
  QVERIFY( !mMdalLayer->addDatasets( badDatasetGroupVertices.release() ) );

  QCOMPARE( mMdalLayer->datasetGroupCount(), 6 );
  QCOMPARE( mMdalLayer->extraDatasetGroupCount(), 1 );

  auto goodDatasetGroupFaces = std::make_unique<QgsMeshMemoryDatasetGroup>( u"good faces datasets"_s, QgsMeshDatasetGroupMetadata::DataOnFaces );
  std::unique_ptr<QgsMeshMemoryDatasetGroup> badDatasetGroupFaces( new QgsMeshMemoryDatasetGroup );
  badDatasetGroupFaces->setDataType( QgsMeshDatasetGroupMetadata::DataOnFaces );
  for ( int i = 1; i < 10; i++ )
  {
    const std::shared_ptr<QgsMeshMemoryDataset> gds = std::make_shared<QgsMeshMemoryDataset>();
    const std::shared_ptr<QgsMeshMemoryDataset> bds = std::make_shared<QgsMeshMemoryDataset>();
    for ( int v = 0; v < faceCount; ++v )
      gds->values.append( QgsMeshDatasetValue( v / 2.0 ) );
    bds->values.append( QgsMeshDatasetValue( 2.0 ) );
    gds->valid = true;
    bds->valid = true;
    goodDatasetGroupFaces->addDataset( gds );
    badDatasetGroupFaces->addDataset( bds );
  }

  QVERIFY( mMdalLayer->addDatasets( goodDatasetGroupFaces.release() ) );
  QVERIFY( !mMdalLayer->addDatasets( badDatasetGroupFaces.release() ) );

  QCOMPARE( mMdalLayer->datasetGroupCount(), 7 );
  QCOMPARE( mMdalLayer->extraDatasetGroupCount(), 2 );

  QCOMPARE( mMdalLayer->datasetGroupMetadata( 5 ).name(), u"good vertices datasets"_s );
  QCOMPARE( mMdalLayer->datasetGroupMetadata( 6 ).name(), u"good faces datasets"_s );

  QTemporaryFile file;
  QVERIFY( file.open() );
  file.close();

  QVERIFY( !mMdalLayer->saveDataset( file.fileName(), 6, "ASCII_DAT" ) );
  QCOMPARE( mMdalLayer->datasetGroupCount(), 7 );
  QCOMPARE( mMdalLayer->extraDatasetGroupCount(), 1 );

  QCOMPARE( mMdalLayer->datasetGroupMetadata( 5 ).name(), u"good vertices datasets"_s );
  QCOMPARE( mMdalLayer->datasetGroupMetadata( 6 ).name(), u"good faces datasets"_s );
}

void TestQgsMeshLayer::test_memory_dataset_group_1d()
{
  const int vertexCount = mMdal1DLayer->dataProvider()->vertexCount();
  const int edgeCount = mMdal1DLayer->dataProvider()->edgeCount();

  QCOMPARE( mMdal1DLayer->datasetGroupCount(), 5 );

  std::unique_ptr<QgsMeshMemoryDatasetGroup> goodDatasetGroupVertices( new QgsMeshMemoryDatasetGroup );
  std::unique_ptr<QgsMeshMemoryDatasetGroup> badDatasetGroupVertices( new QgsMeshMemoryDatasetGroup );
  goodDatasetGroupVertices->setDataType( QgsMeshDatasetGroupMetadata::DataOnVertices );
  badDatasetGroupVertices->setDataType( QgsMeshDatasetGroupMetadata::DataOnVertices );
  for ( int i = 1; i < 10; i++ )
  {
    const std::shared_ptr<QgsMeshMemoryDataset> gds = std::make_shared<QgsMeshMemoryDataset>();
    const std::shared_ptr<QgsMeshMemoryDataset> bds = std::make_shared<QgsMeshMemoryDataset>();
    for ( int v = 0; v < vertexCount; ++v )
      gds->values.append( QgsMeshDatasetValue( v / 2.0 ) );
    bds->values.append( QgsMeshDatasetValue( 2.0 ) );
    goodDatasetGroupVertices->addDataset( gds );
    badDatasetGroupVertices->addDataset( bds );
  }

  QVERIFY( mMdal1DLayer->addDatasets( goodDatasetGroupVertices.release() ) );
  QVERIFY( !mMdal1DLayer->addDatasets( badDatasetGroupVertices.release() ) );

  QCOMPARE( mMdal1DLayer->datasetGroupCount(), 6 );

  std::unique_ptr<QgsMeshMemoryDatasetGroup> goodDatasetGroupEdges( new QgsMeshMemoryDatasetGroup );
  std::unique_ptr<QgsMeshMemoryDatasetGroup> badDatasetGroupEdges( new QgsMeshMemoryDatasetGroup );
  goodDatasetGroupEdges->setName( u"dataset on edges"_s );
  goodDatasetGroupEdges->setDataType( QgsMeshDatasetGroupMetadata::DataOnEdges );
  badDatasetGroupEdges->setDataType( QgsMeshDatasetGroupMetadata::DataOnEdges );
  for ( int i = 1; i < 10; i++ )
  {
    const std::shared_ptr<QgsMeshMemoryDataset> gds = std::make_shared<QgsMeshMemoryDataset>();
    const std::shared_ptr<QgsMeshMemoryDataset> bds = std::make_shared<QgsMeshMemoryDataset>();
    for ( int v = 0; v < edgeCount; ++v )
      gds->values.append( QgsMeshDatasetValue( v / 2.0 ) );
    bds->values.append( QgsMeshDatasetValue( 2.0 ) );
    goodDatasetGroupEdges->addDataset( gds );
    badDatasetGroupEdges->addDataset( bds );
  }

  QVERIFY( mMdal1DLayer->addDatasets( goodDatasetGroupEdges.release() ) );
  QVERIFY( !mMdal1DLayer->addDatasets( badDatasetGroupEdges.release() ) );

  QCOMPARE( mMdal1DLayer->datasetGroupCount(), 7 );
  QCOMPARE( mMdal1DLayer->extraDatasetGroupCount(), 2 );
}

void TestQgsMeshLayer::test_memoryproviderdataset_invalid_values()
{
  auto memoryLayer = std::make_unique<QgsMeshLayer>( readFile( "/quad_and_triangle.txt" ), "Triangle and Quad Memory", "mesh_memory" );
  memoryLayer->addDatasets( readFile( "/quad_and_triangle_face_scalar_invalid_values.txt" ) );
  memoryLayer->addDatasets( readFile( "/quad_and_triangle_face_vector_invalid_values.txt" ) );

  QCOMPARE( 2, memoryLayer->datasetGroupCount() );

  QgsMeshDatasetIndex dsi( 0, 0 );
  QCOMPARE( memoryLayer->datasetValue( dsi, 0 ).scalar(), 0 );
  QVERIFY( std::isnan( memoryLayer->datasetValue( dsi, 1 ).scalar() ) );
  dsi = QgsMeshDatasetIndex( 0, 1 );
  QCOMPARE( memoryLayer->datasetValue( dsi, 1 ).scalar(), 2 );
  QVERIFY( std::isnan( memoryLayer->datasetValue( dsi, 0 ).scalar() ) );

  dsi = QgsMeshDatasetIndex( 1, 0 );
  QCOMPARE( memoryLayer->datasetValue( dsi, 1 ).x(), 2 );
  QCOMPARE( memoryLayer->datasetValue( dsi, 1 ).y(), 2 );
  QVERIFY( std::isnan( memoryLayer->datasetValue( dsi, 0 ).x() ) );
  QCOMPARE( memoryLayer->datasetValue( dsi, 0 ).y(), 1 );

  dsi = QgsMeshDatasetIndex( 1, 1 );
  QCOMPARE( memoryLayer->datasetValue( dsi, 0 ).x(), 2 );
  QCOMPARE( memoryLayer->datasetValue( dsi, 0 ).y(), 2 );
  QVERIFY( std::isnan( memoryLayer->datasetValue( dsi, 1 ).y() ) );
  QCOMPARE( memoryLayer->datasetValue( dsi, 1 ).x(), 3 );
}

void TestQgsMeshLayer::test_setDataSource()
{
  // MDAL Layer
  const QString uri( mDataDir + "/quad_and_triangle.2dm" );
  QgsMeshLayer *firstLayer = new QgsMeshLayer( uri, "Triangle and Quad MDAL", "mdal" );
  QCOMPARE( firstLayer->dataProvider()->datasetGroupCount(), 1 ); //bed elevation is already in the 2dm
  QCOMPARE( firstLayer->datasetGroupTreeRootItem()->childCount(), 1 );

  //! Add extra dataset from file
  firstLayer->dataProvider()->addDataset( mDataDir + "/quad_and_triangle_vertex_scalar.dat" );
  firstLayer->dataProvider()->addDataset( mDataDir + "/quad_and_triangle_vertex_vector.dat" );
  QCOMPARE( firstLayer->dataProvider()->extraDatasets().count(), 2 );
  QCOMPARE( firstLayer->datasetGroupTreeRootItem()->childCount(), 3 );
  QVERIFY( firstLayer->dataProvider()->temporalCapabilities()->hasTemporalCapabilities() );

  //! Add memory dataset
  std::unique_ptr<QgsMeshMemoryDatasetGroup> memoryDataset( new QgsMeshMemoryDatasetGroup );
  memoryDataset->setName( u"memory dataset"_s );
  memoryDataset->setDataType( QgsMeshDatasetGroupMetadata::DataOnVertices );
  const int vertexCount = firstLayer->dataProvider()->vertexCount();
  for ( int i = 1; i < 10; i++ )
  {
    const std::shared_ptr<QgsMeshMemoryDataset> ds = std::make_shared<QgsMeshMemoryDataset>();
    for ( int v = 0; v < vertexCount; ++v )
      ds->values.append( QgsMeshDatasetValue( v / 2.0 ) );
    ds->valid = true;
    memoryDataset->addDataset( ds );
  }
  firstLayer->addDatasets( memoryDataset.release() );

  QCOMPARE( firstLayer->dataProvider()->extraDatasets().count(), 2 );
  QCOMPARE( firstLayer->datasetGroupTreeRootItem()->childCount(), 4 );

  //! add another dataset from file
  firstLayer->dataProvider()->addDataset( mDataDir + "/quad_and_triangle_els_face_scalar.dat" );

  QCOMPARE( firstLayer->dataProvider()->extraDatasets().count(), 3 );
  QCOMPARE( firstLayer->datasetGroupTreeRootItem()->childCount(), 5 );

  firstLayer->dataProvider()->temporalCapabilities()->setTemporalUnit( Qgis::TemporalUnit::Minutes );

  QgsReadWriteContext readWriteContext;
  QDomDocument doc( "savedLayer" );
  QDomElement layerElement = doc.createElement( "maplayer" );
  firstLayer->writeLayerXml( layerElement, doc, readWriteContext );

  QgsMeshLayer layerWithGoodDataSource;
  layerWithGoodDataSource.readLayerXml( layerElement, readWriteContext );
  QCOMPARE( layerWithGoodDataSource.dataProvider()->extraDatasets().count(), 3 );
  QCOMPARE( layerWithGoodDataSource.datasetGroupTreeRootItem()->childCount(), 4 );
  QVERIFY( layerWithGoodDataSource.dataProvider()->temporalCapabilities()->hasTemporalCapabilities() );
  QCOMPARE( layerWithGoodDataSource.datasetGroupTreeRootItem()->child( 0 )->description(), uri );
  QCOMPARE( layerWithGoodDataSource.datasetGroupTreeRootItem()->child( 1 )->description(), mDataDir + "/quad_and_triangle_vertex_scalar.dat" );
  QCOMPARE( layerWithGoodDataSource.datasetGroupTreeRootItem()->child( 2 )->description(), mDataDir + "/quad_and_triangle_vertex_vector.dat" );
  QCOMPARE( layerWithGoodDataSource.datasetGroupTreeRootItem()->child( 3 )->description(), mDataDir + "/quad_and_triangle_els_face_scalar.dat" );
  QCOMPARE( layerWithGoodDataSource.dataProvider()->temporalCapabilities()->temporalUnit(), Qgis::TemporalUnit::Minutes );

  QCOMPARE( QgsMeshDatasetValue( 30.0 ), layerWithGoodDataSource.datasetValue( QgsMeshDatasetIndex( 0, 0 ), 1 ) );
  QCOMPARE( QgsMeshDatasetValue( 2.0 ), layerWithGoodDataSource.datasetValue( QgsMeshDatasetIndex( 1, 0 ), 1 ) );
  QCOMPARE( QgsMeshDatasetValue( 2.0, 1.0 ), layerWithGoodDataSource.datasetValue( QgsMeshDatasetIndex( 2, 0 ), 1 ) );
  QCOMPARE( QgsMeshDatasetValue( 2.0 ), layerWithGoodDataSource.datasetValue( QgsMeshDatasetIndex( 4, 0 ), 1 ) );

  layerElement.removeChild( layerElement.firstChildElement( u"datasource"_s ) );
  QDomElement dataSourceElement = doc.createElement( u"datasource"_s );
  const QString src = firstLayer->encodedSource( "bad", readWriteContext );
  const QDomText dataSourceText = doc.createTextNode( src );
  dataSourceElement.appendChild( dataSourceText );
  layerElement.appendChild( dataSourceElement );

  QgsMeshLayer layerWithBadDataSource;
  QVERIFY( !layerWithBadDataSource.readLayerXml( layerElement, readWriteContext ) );
  QVERIFY( !layerWithBadDataSource.isValid() );

  QCOMPARE( layerWithBadDataSource.dataProvider()->extraDatasets().count(), 0 );
  QCOMPARE( layerWithBadDataSource.datasetGroupTreeRootItem()->childCount(), 5 ); //keep trace of all invalid dataset group, even the memory one that do no exist anymore
  QCOMPARE( layerWithBadDataSource.datasetGroupTreeRootItem()->child( 0 )->description(), uri );
  QCOMPARE( layerWithBadDataSource.datasetGroupTreeRootItem()->child( 1 )->description(), mDataDir + "/quad_and_triangle_vertex_scalar.dat" );
  QCOMPARE( layerWithBadDataSource.datasetGroupTreeRootItem()->child( 2 )->description(), mDataDir + "/quad_and_triangle_vertex_vector.dat" );
  QCOMPARE( layerWithBadDataSource.datasetGroupTreeRootItem()->child( 3 )->name(), u"memory dataset"_s );
  QCOMPARE( layerWithBadDataSource.datasetGroupTreeRootItem()->child( 4 )->description(), mDataDir + "/quad_and_triangle_els_face_scalar.dat" );

  layerWithBadDataSource.setDataSource( uri, "Triangle and Quad MDAL", "mdal" );

  QVERIFY( layerWithBadDataSource.dataProvider()->isValid() );
  QCOMPARE( layerWithBadDataSource.dataProvider()->extraDatasets().count(), 3 );
  QCOMPARE( layerWithBadDataSource.datasetGroupTreeRootItem()->childCount(), 4 ); // memory dataset group is not here anymore
  QCOMPARE( layerWithBadDataSource.datasetGroupTreeRootItem()->child( 0 )->description(), uri );
  QCOMPARE( layerWithBadDataSource.datasetGroupTreeRootItem()->child( 1 )->description(), mDataDir + "/quad_and_triangle_vertex_scalar.dat" );
  QCOMPARE( layerWithBadDataSource.datasetGroupTreeRootItem()->child( 2 )->description(), mDataDir + "/quad_and_triangle_vertex_vector.dat" );
  QCOMPARE( layerWithBadDataSource.datasetGroupTreeRootItem()->child( 3 )->description(), mDataDir + "/quad_and_triangle_els_face_scalar.dat" );
  QCOMPARE( layerWithGoodDataSource.dataProvider()->temporalCapabilities()->temporalUnit(), Qgis::TemporalUnit::Minutes );

  QCOMPARE( QgsMeshDatasetValue( 30.0 ), layerWithBadDataSource.datasetValue( QgsMeshDatasetIndex( 0, 0 ), 1 ) );
  QCOMPARE( QgsMeshDatasetValue( 2.0 ), layerWithBadDataSource.datasetValue( QgsMeshDatasetIndex( 1, 0 ), 1 ) );
  QCOMPARE( QgsMeshDatasetValue( 2.0, 1.0 ), layerWithBadDataSource.datasetValue( QgsMeshDatasetIndex( 2, 0 ), 1 ) );
  QCOMPARE( QgsMeshDatasetValue( 2.0 ), layerWithBadDataSource.datasetValue( QgsMeshDatasetIndex( 4, 0 ), 1 ) );
}

void TestQgsMeshLayer::testMdalProviderQuerySublayers()
{
  // test querying sub layers for a mesh layer
  QgsProviderMetadata *mdalMetadata = QgsProviderRegistry::instance()->providerMetadata( u"mdal"_s );

  // invalid uri
  QList<QgsProviderSublayerDetails> res = mdalMetadata->querySublayers( QString() );
  QVERIFY( res.empty() );

  // not a mesh
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/lines.shp" );
  QVERIFY( res.empty() );

  // even though mdal reports support for .adf files, these are not a mesh:
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/aigrid/dblbnd.adf" );
  QVERIFY( res.empty() );
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/aigrid/hdr.adf" );
  QVERIFY( res.empty() );
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/aigrid/prj.adf" );
  QVERIFY( res.empty() );
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/aigrid/sta.adf" );
  QVERIFY( res.empty() );
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/aigrid/vat.adf" );
  QVERIFY( res.empty() );
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/aigrid/w001001.adf" );
  QVERIFY( res.empty() );
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/aigrid/w001001x.adf" );
  QVERIFY( res.empty() );

  // adf which IS a mesh
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/esri_tin/tdenv9.adf" );
  QCOMPARE( res.count(), 1 );
  QCOMPARE( res.at( 0 ).layerNumber(), 0 );
  QCOMPARE( res.at( 0 ).name(), u"esri_tin"_s );
  QCOMPARE( res.at( 0 ).uri(), u"ESRI_TIN:\"%1/esri_tin/tdenv9.adf\""_s.arg( TEST_DATA_DIR ) );
  QCOMPARE( res.at( 0 ).providerKey(), u"mdal"_s );
  QCOMPARE( res.at( 0 ).driverName(), u"ESRI_TIN"_s );
  QCOMPARE( res.at( 0 ).type(), Qgis::LayerType::Mesh );

  // single layer mesh
  res = mdalMetadata->querySublayers( mDataDir + "/quad_and_triangle.2dm" );
  QCOMPARE( res.count(), 1 );
  QCOMPARE( res.at( 0 ).layerNumber(), 0 );
  QCOMPARE( res.at( 0 ).name(), u"quad_and_triangle"_s );
  QCOMPARE( res.at( 0 ).uri(), u"2DM:\"%1/quad_and_triangle.2dm\""_s.arg( mDataDir ) );
  QCOMPARE( res.at( 0 ).providerKey(), u"mdal"_s );
  QCOMPARE( res.at( 0 ).driverName(), u"2DM"_s );
  QCOMPARE( res.at( 0 ).type(), Qgis::LayerType::Mesh );

  // make sure result is valid to load layer from
  const QgsProviderSublayerDetails::LayerOptions options { QgsCoordinateTransformContext() };
  std::unique_ptr<QgsMeshLayer> ml = qgis::unique_ptr_static_cast<QgsMeshLayer>( res.at( 0 ).toLayer( options ) );
  QVERIFY( ml->isValid() );

  // directly query MDAL uri
  res = mdalMetadata->querySublayers( u"2DM:\"%1/quad_and_triangle.2dm\""_s.arg( mDataDir ) );
  QCOMPARE( res.count(), 1 );
  QCOMPARE( res.at( 0 ).layerNumber(), 0 );
  QCOMPARE( res.at( 0 ).name(), u"quad_and_triangle"_s );
  QCOMPARE( res.at( 0 ).uri(), u"2DM:\"%1/quad_and_triangle.2dm\""_s.arg( mDataDir ) );
  QCOMPARE( res.at( 0 ).providerKey(), u"mdal"_s );
  QCOMPARE( res.at( 0 ).type(), Qgis::LayerType::Mesh );
  QCOMPARE( res.at( 0 ).driverName(), "2DM" );
  ml = qgis::unique_ptr_static_cast<QgsMeshLayer>( res.at( 0 ).toLayer( options ) );
  QVERIFY( ml->isValid() );

  // mesh with two layers
  res = mdalMetadata->querySublayers( mDataDir + "/manzese_1d2d_small_map.nc" );
  QCOMPARE( res.count(), 2 );
  QCOMPARE( res.at( 0 ).layerNumber(), 0 );
  QCOMPARE( res.at( 0 ).name(), u"mesh1d"_s );
  QCOMPARE( res.at( 0 ).uri(), u"Ugrid:\"%1/manzese_1d2d_small_map.nc\":mesh1d"_s.arg( mDataDir ) );
  QCOMPARE( res.at( 0 ).providerKey(), u"mdal"_s );
  QCOMPARE( res.at( 0 ).type(), Qgis::LayerType::Mesh );
  QCOMPARE( res.at( 0 ).driverName(), u"Ugrid"_s );
  ml = qgis::unique_ptr_static_cast<QgsMeshLayer>( res.at( 0 ).toLayer( options ) );
  QVERIFY( ml->isValid() );
  QCOMPARE( res.at( 1 ).layerNumber(), 1 );
  QCOMPARE( res.at( 1 ).name(), u"mesh2d"_s );
  QCOMPARE( res.at( 1 ).uri(), u"Ugrid:\"%1/manzese_1d2d_small_map.nc\":mesh2d"_s.arg( mDataDir ) );
  QCOMPARE( res.at( 1 ).providerKey(), u"mdal"_s );
  QCOMPARE( res.at( 1 ).type(), Qgis::LayerType::Mesh );
  QCOMPARE( res.at( 1 ).driverName(), u"Ugrid"_s );
  ml = qgis::unique_ptr_static_cast<QgsMeshLayer>( res.at( 1 ).toLayer( options ) );
  QVERIFY( ml->isValid() );

  // mesh with two layers, but uri is for one of these layers only
  res = mdalMetadata->querySublayers( u"Ugrid:\"%1/manzese_1d2d_small_map.nc\":mesh1d"_s.arg( mDataDir ) );
  QCOMPARE( res.count(), 1 );
  QCOMPARE( res.at( 0 ).layerNumber(), 0 );
  QCOMPARE( res.at( 0 ).name(), u"mesh1d"_s );
  QCOMPARE( res.at( 0 ).uri(), u"Ugrid:\"%1/manzese_1d2d_small_map.nc\":mesh1d"_s.arg( mDataDir ) );
  QCOMPARE( res.at( 0 ).providerKey(), u"mdal"_s );
  QCOMPARE( res.at( 0 ).type(), Qgis::LayerType::Mesh );
  QCOMPARE( res.at( 0 ).driverName(), u"Ugrid"_s );
  ml = qgis::unique_ptr_static_cast<QgsMeshLayer>( res.at( 0 ).toLayer( options ) );
  QVERIFY( ml->isValid() );
  res = mdalMetadata->querySublayers( u"Ugrid:\"%1/manzese_1d2d_small_map.nc\":mesh2d"_s.arg( mDataDir ) );
  QCOMPARE( res.count(), 1 );
  QCOMPARE( res.at( 0 ).layerNumber(), 0 );
  QCOMPARE( res.at( 0 ).name(), u"mesh2d"_s );
  QCOMPARE( res.at( 0 ).uri(), u"Ugrid:\"%1/manzese_1d2d_small_map.nc\":mesh2d"_s.arg( mDataDir ) );
  QCOMPARE( res.at( 0 ).providerKey(), u"mdal"_s );
  QCOMPARE( res.at( 0 ).type(), Qgis::LayerType::Mesh );
  QCOMPARE( res.at( 0 ).driverName(), u"Ugrid"_s );
  ml = qgis::unique_ptr_static_cast<QgsMeshLayer>( res.at( 0 ).toLayer( options ) );
  QVERIFY( ml->isValid() );
}

void TestQgsMeshLayer::testMdalProviderQuerySublayersFastScan()
{
  // test querying sub layers for a mesh layer, using the fast scan flag
  QgsProviderMetadata *mdalMetadata = QgsProviderRegistry::instance()->providerMetadata( u"mdal"_s );

  // invalid uri
  QList<QgsProviderSublayerDetails> res = mdalMetadata->querySublayers( QString(), Qgis::SublayerQueryFlag::FastScan );
  QVERIFY( res.empty() );

  // not a mesh
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/lines.shp", Qgis::SublayerQueryFlag::FastScan );
  QVERIFY( res.empty() );

  // single layer mesh
  res = mdalMetadata->querySublayers( mDataDir + "/quad_and_triangle.2dm", Qgis::SublayerQueryFlag::FastScan );
  QCOMPARE( res.count(), 1 );
  QCOMPARE( res.at( 0 ).layerNumber(), 0 );
  QCOMPARE( res.at( 0 ).name(), u"quad_and_triangle"_s );
  QCOMPARE( res.at( 0 ).uri(), mDataDir + "/quad_and_triangle.2dm" );
  QCOMPARE( res.at( 0 ).providerKey(), u"mdal"_s );
  QCOMPARE( res.at( 0 ).type(), Qgis::LayerType::Mesh );
  QVERIFY( res.at( 0 ).skippedContainerScan() );

  // mesh with two layers
  res = mdalMetadata->querySublayers( mDataDir + "/manzese_1d2d_small_map.nc", Qgis::SublayerQueryFlag::FastScan );
  QCOMPARE( res.count(), 1 );
  QCOMPARE( res.at( 0 ).layerNumber(), 0 );
  QCOMPARE( res.at( 0 ).name(), u"manzese_1d2d_small_map"_s );
  QCOMPARE( res.at( 0 ).uri(), mDataDir + "/manzese_1d2d_small_map.nc" );
  QCOMPARE( res.at( 0 ).providerKey(), u"mdal"_s );
  QCOMPARE( res.at( 0 ).type(), Qgis::LayerType::Mesh );
  QVERIFY( res.at( 0 ).skippedContainerScan() );

  // even though mdal reports support for .adf files, these are not a mesh:
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/aigrid/dblbnd.adf", Qgis::SublayerQueryFlag::FastScan );
  QVERIFY( res.empty() );
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/aigrid/hdr.adf", Qgis::SublayerQueryFlag::FastScan );
  QVERIFY( res.empty() );
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/aigrid/prj.adf", Qgis::SublayerQueryFlag::FastScan );
  QVERIFY( res.empty() );
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/aigrid/sta.adf", Qgis::SublayerQueryFlag::FastScan );
  QVERIFY( res.empty() );
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/aigrid/vat.adf", Qgis::SublayerQueryFlag::FastScan );
  QVERIFY( res.empty() );
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/aigrid/w001001.adf", Qgis::SublayerQueryFlag::FastScan );
  QVERIFY( res.empty() );
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/aigrid/w001001x.adf", Qgis::SublayerQueryFlag::FastScan );
  QVERIFY( res.empty() );

  // adf which IS a mesh
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/esri_tin/tdenv9.adf", Qgis::SublayerQueryFlag::FastScan );
  QCOMPARE( res.count(), 1 );
  QCOMPARE( res.at( 0 ).layerNumber(), 0 );
  QCOMPARE( res.at( 0 ).name(), u"esri_tin"_s );
  QCOMPARE( res.at( 0 ).uri(), QString( TEST_DATA_DIR ) + "/esri_tin/tdenv9.adf" );
  QCOMPARE( res.at( 0 ).providerKey(), u"mdal"_s );
  QCOMPARE( res.at( 0 ).type(), Qgis::LayerType::Mesh );
  // only tdenv?.adf file should report capabilities
  res = mdalMetadata->querySublayers( QString( TEST_DATA_DIR ) + "/esri_tin/thul.adf", Qgis::SublayerQueryFlag::FastScan );
  QVERIFY( res.empty() );
}

void TestQgsMeshLayer::testSelectByExpression()
{
  mMdalLayer->updateTriangularMesh();
  QgsExpression expression( u" $vertex_z > 30"_s );

  QList<int> selectedVerticesIndexes = mMdalLayer->selectVerticesByExpression( expression );
  QCOMPARE( selectedVerticesIndexes, QList( { 2, 3 } ) );

  expression = QgsExpression( u" x($vertex_as_point) > 1500"_s );
  selectedVerticesIndexes = mMdalLayer->selectVerticesByExpression( expression );
  QCOMPARE( selectedVerticesIndexes.count(), 3 );
  QCOMPARE( selectedVerticesIndexes, QList( { 1, 2, 3 } ) );


  expression = QgsExpression( u" $face_area > 900000"_s );
  QList<int> selectedFacesIndexes = mMdalLayer->selectFacesByExpression( expression );
  QCOMPARE( selectedFacesIndexes.count(), 1 );
  QCOMPARE( selectedFacesIndexes, QList( { 0 } ) );

  expression = QgsExpression( u" $face_area > 1100000"_s );
  selectedFacesIndexes = mMdalLayer->selectFacesByExpression( expression );
  QCOMPARE( selectedFacesIndexes.count(), 0 );
}

void TestQgsMeshLayer::testSetDataSourceRetainStyle()
{
  // test that changing the data source of a mesh layer retains the existing style
  const QString uri( mDataDir + "/quad_and_triangle.2dm" );

  // start with a layer with valid path
  auto layer = std::make_unique<QgsMeshLayer>( uri, "Triangle and Quad MDAL", "mdal" );
  QVERIFY( layer->isValid() );

  // ensure a default renderer is set automatically
  QCOMPARE( layer->rendererSettings().scalarSettings( 0 ).classificationMinimum(), 10.0 );
  QCOMPARE( layer->rendererSettings().scalarSettings( 0 ).classificationMaximum(), 50.0 );
  QVERIFY( !layer->rendererSettings().nativeMeshSettings().isEnabled() );
  QCOMPARE( layer->rendererSettings().nativeMeshSettings().color().name(), u"#000000"_s );

  QgsMeshRendererSettings settings = layer->rendererSettings();

  // change some renderer settings from their defaults
  QgsMeshRendererScalarSettings scalarSettings = settings.scalarSettings( 0 );
  scalarSettings.setClassificationMinimumMaximum( 1, 2 );
  settings.setScalarSettings( 0, scalarSettings );
  QgsMeshRendererMeshSettings meshSettings = settings.nativeMeshSettings();
  meshSettings.setEnabled( true );
  meshSettings.setColor( QColor( 255, 0, 0 ) );
  settings.setNativeMeshSettings( meshSettings );

  // craft a layer with a broken path
  layer = std::make_unique<QgsMeshLayer>( u"yyy"_s, "Triangle and Quad MDAL", "mdal" );
  QVERIFY( !layer->isValid() );
  // set some renderer settings
  layer->setRendererSettings( settings );
  QCOMPARE( layer->rendererSettings().scalarSettings( 0 ).classificationMinimum(), 1.0 );
  QCOMPARE( layer->rendererSettings().scalarSettings( 0 ).classificationMaximum(), 2.0 );
  QVERIFY( layer->rendererSettings().nativeMeshSettings().isEnabled() );
  QCOMPARE( layer->rendererSettings().nativeMeshSettings().color().name(), u"#ff0000"_s );

  // repair the layer source, renderer should not be changed
  layer->setDataSource( uri, layer->name(), u"mdal"_s );
  QVERIFY( layer->isValid() );
  QCOMPARE( layer->rendererSettings().scalarSettings( 0 ).classificationMinimum(), 1.0 );
  QCOMPARE( layer->rendererSettings().scalarSettings( 0 ).classificationMaximum(), 2.0 );
  QVERIFY( layer->rendererSettings().nativeMeshSettings().isEnabled() );
  QCOMPARE( layer->rendererSettings().nativeMeshSettings().color().name(), u"#ff0000"_s );

  // set the layer source to another broken path, renderer should not be changed
  layer->setDataSource( u"yyyy"_s, layer->name(), u"mdal"_s );
  QVERIFY( !layer->isValid() );
  QCOMPARE( layer->rendererSettings().scalarSettings( 0 ).classificationMinimum(), 1.0 );
  QCOMPARE( layer->rendererSettings().scalarSettings( 0 ).classificationMaximum(), 2.0 );
  QVERIFY( layer->rendererSettings().nativeMeshSettings().isEnabled() );
  QCOMPARE( layer->rendererSettings().nativeMeshSettings().color().name(), u"#ff0000"_s );
}

void TestQgsMeshLayer::keepDatasetIndexConsistency()
{
  const QString uri_1( mDataDir + u"/mesh_z_ws_d_vel.nc"_s ); //mesh with dataset group "Bed Elevation", "Water Level", "Depth" and "Velocity"
  const QString uri_2( mDataDir + u"/mesh_z_ws_d.nc"_s );     //exactly the same mesh except without "Velocity"

  QTemporaryDir tempDir;
  const QString uri( tempDir.filePath( u"mesh.nc"_s ) );

  QFile::copy( uri_1, uri );
  // start with a layer with valid path
  auto layer = std::make_unique<QgsMeshLayer>( uri, u"mesh"_s, u"mdal"_s );
  QVERIFY( layer->isValid() );
  QCOMPARE( layer->datasetGroupCount(), 4 );

  QList<int> indexes = layer->datasetGroupsIndexes();
  QMap<int, QString> indexToName;

  int vectorIndex = -1;
  for ( int index : std::as_const( indexes ) )
  {
    QgsMeshDatasetGroupMetadata meta = layer->datasetGroupMetadata( QgsMeshDatasetIndex( index, 0 ) );
    indexToName.insert( index, layer->datasetGroupMetadata( QgsMeshDatasetIndex( index, 0 ) ).name() );
    if ( meta.isVector() )
      vectorIndex = index;
  }
  QgsMeshRendererSettings settings = layer->rendererSettings();
  settings.setActiveVectorDatasetGroup( vectorIndex );
  settings.setActiveScalarDatasetGroup( vectorIndex );
  layer->setRendererSettings( settings );
  QCOMPARE( layer->rendererSettings().activeScalarDatasetGroup(), vectorIndex );
  QCOMPARE( layer->rendererSettings().activeVectorDatasetGroup(), vectorIndex );

  QgsReadWriteContext readWriteContext;
  QDomDocument doc( u"doc"_s );
  QDomElement meshLayerElement = doc.createElement( u"maplayer"_s );
  layer->writeLayerXml( meshLayerElement, doc, readWriteContext );
  layer.reset();

  QFile::remove( uri );
  QVERIFY( QFile::copy( uri_2, uri ) );

  // create a new mesh layer from XML
  layer = std::make_unique<QgsMeshLayer>();
  layer->readLayerXml( meshLayerElement, readWriteContext );
  QVERIFY( layer->isValid() );

  // test if "Velocity" dataset group is gone and indexes are consistent with dataset group name
  QCOMPARE( layer->datasetGroupCount(), 3 );
  indexes = layer->datasetGroupsIndexes();
  for ( int index : std::as_const( indexes ) )
    QCOMPARE( indexToName.value( index ), layer->datasetGroupMetadata( QgsMeshDatasetIndex( index, 0 ) ).name() );
  QVERIFY( !indexes.contains( vectorIndex ) );
  QVERIFY( layer->rendererSettings().activeScalarDatasetGroup() != vectorIndex );
  QVERIFY( layer->rendererSettings().activeVectorDatasetGroup() != vectorIndex );

  layer.reset();

  QFile::remove( uri );
  QVERIFY( QFile::copy( uri_1, uri ) );
  layer = std::make_unique<QgsMeshLayer>();
  layer->readLayerXml( meshLayerElement, readWriteContext );
  QVERIFY( layer->isValid() );

  // test if "Velocity" dataset group is come back indexes are consistent with dataset group name
  QCOMPARE( layer->datasetGroupCount(), 4 );
  indexes = layer->datasetGroupsIndexes();
  for ( int index : std::as_const( indexes ) )
    QCOMPARE( indexToName.value( index ), layer->datasetGroupMetadata( QgsMeshDatasetIndex( index, 0 ) ).name() );
  QVERIFY( indexes.contains( vectorIndex ) );
  QCOMPARE( layer->rendererSettings().activeScalarDatasetGroup(), vectorIndex );
  QCOMPARE( layer->rendererSettings().activeVectorDatasetGroup(), vectorIndex );

  // Same test but with layer reloading from QgsMeshLayer::reload();
  QFile::remove( uri );
  QVERIFY( QFile::copy( uri_2, uri ) );
  layer->reload();
  QCOMPARE( layer->datasetGroupCount(), 3 );
  indexes = layer->datasetGroupsIndexes();
  for ( int index : std::as_const( indexes ) )
    QCOMPARE( indexToName.value( index ), layer->datasetGroupMetadata( QgsMeshDatasetIndex( index, 0 ) ).name() );
  QVERIFY( !indexes.contains( vectorIndex ) );
  QVERIFY( layer->rendererSettings().activeScalarDatasetGroup() != vectorIndex );
  QVERIFY( layer->rendererSettings().activeVectorDatasetGroup() != vectorIndex );

  QFile::remove( uri );
  QVERIFY( QFile::copy( uri_1, uri ) );
  layer->reload();
  QCOMPARE( layer->datasetGroupCount(), 4 );
  indexes = layer->datasetGroupsIndexes();
  for ( int index : std::as_const( indexes ) )
    QCOMPARE( indexToName.value( index ), layer->datasetGroupMetadata( QgsMeshDatasetIndex( index, 0 ) ).name() );
  QVERIFY( indexes.contains( vectorIndex ) );
  QVERIFY( layer->rendererSettings().activeScalarDatasetGroup() != vectorIndex );
  QVERIFY( layer->rendererSettings().activeVectorDatasetGroup() != vectorIndex );
}

void TestQgsMeshLayer::symbologyConsistencyWithName()
{
  const QString uri_1( mDataDir + u"/mesh_z_ws_d_vel.nc"_s ); //mesh with dataset group "Bed Elevation", "Water level", "Depth" and "Velocity"
  const QString uri_2( mDataDir + u"/mesh_z_ws_d.nc"_s );     //exactly the same mesh except without "Velocity"

  auto layer_1 = std::make_unique<QgsMeshLayer>( uri_1, u"mesh"_s, u"mdal"_s );
  auto layer_2 = std::make_unique<QgsMeshLayer>( uri_2, u"mesh"_s, u"mdal"_s );

  QMap<QString, int> nameToindex_1;
  QList<int> indexes = layer_1->datasetGroupsIndexes();
  for ( int index : indexes )
    nameToindex_1.insert( layer_1->datasetGroupMetadata( index ).name(), index );

  QMap<QString, int> nameToindex_2;
  indexes = layer_2->datasetGroupsIndexes();
  for ( int index : std::as_const( indexes ) )
    nameToindex_2.insert( layer_2->datasetGroupMetadata( index ).name(), index );

  QStringList names_1 = nameToindex_1.keys();
  QgsMeshRendererSettings settings_1 = layer_1->rendererSettings();
  for ( int i = 0; i < names_1.count(); ++i )
  {
    const QString name = names_1.at( i );
    int index = nameToindex_1.value( name );
    QgsMeshRendererScalarSettings scalSettings = settings_1.scalarSettings( index );
    QgsColorRampShader cl = scalSettings.colorRampShader();
    cl.setClassificationMode( Qgis::ShaderClassificationMethod::EqualInterval );
    cl.classifyColorRamp( 10 + i, -1 );
    QCOMPARE( cl.colorRampItemList().count(), 10 + i );
    scalSettings.setColorRampShader( cl );
    settings_1.setScalarSettings( index, scalSettings );
  }
  layer_1->setRendererSettings( settings_1 );

  QStringList names_2 = nameToindex_2.keys();
  QgsMeshRendererSettings settings_2 = layer_2->rendererSettings();
  for ( int i = 0; i < names_2.count(); ++i )
  {
    const QString name = names_2.at( i );
    int index = nameToindex_2.value( name );
    QgsMeshRendererScalarSettings scalSettings = settings_2.scalarSettings( index );
    QgsColorRampShader cl = scalSettings.colorRampShader();
    cl.setClassificationMode( Qgis::ShaderClassificationMethod::EqualInterval );
    cl.classifyColorRamp( 30 + i, -1 );
    QCOMPARE( cl.colorRampItemList().count(), 30 + i );
    scalSettings.setColorRampShader( cl );
    settings_2.setScalarSettings( index, scalSettings );
  }
  layer_2->setRendererSettings( settings_2 );

  QDomDocument doc( u"dataset-symbology"_s );
  QDomElement elem_1 = doc.createElement( "dataset-symbology" );
  QString err;
  QgsReadWriteContext rwContext;
  QVERIFY( layer_1->writeStyle( elem_1, doc, err, rwContext ) );

  QDomElement elem_2 = doc.createElement( "dataset-symbology" );
  QVERIFY( layer_2->writeStyle( elem_2, doc, err, rwContext ) );

  QVERIFY( layer_2->readStyle( elem_1, err, rwContext ) );
  QVERIFY( layer_1->readStyle( elem_2, err, rwContext ) );

  settings_1 = layer_1->rendererSettings();
  QCOMPARE( 30, settings_1.scalarSettings( nameToindex_1.value( names_1.at( 0 ) ) ).colorRampShader().colorRampItemList().count() );
  // following group is not present in layer_2, so symbology is unchanged
  QCOMPARE( 11, settings_1.scalarSettings( nameToindex_1.value( names_1.at( 1 ) ) ).colorRampShader().colorRampItemList().count() );
  QCOMPARE( 31, settings_1.scalarSettings( nameToindex_1.value( names_1.at( 2 ) ) ).colorRampShader().colorRampItemList().count() );
  QCOMPARE( 32, settings_1.scalarSettings( nameToindex_1.value( names_1.at( 3 ) ) ).colorRampShader().colorRampItemList().count() );

  settings_2 = layer_2->rendererSettings();
  QCOMPARE( 10, settings_2.scalarSettings( nameToindex_2.value( names_2.at( 0 ) ) ).colorRampShader().colorRampItemList().count() );
  QCOMPARE( 12, settings_2.scalarSettings( nameToindex_2.value( names_2.at( 1 ) ) ).colorRampShader().colorRampItemList().count() );
  QCOMPARE( 13, settings_2.scalarSettings( nameToindex_2.value( names_2.at( 2 ) ) ).colorRampShader().colorRampItemList().count() );
}

void TestQgsMeshLayer::test_temporal()
{
  const qint64 relativeTime_0 = -1000;
  const qint64 relativeTime_1 = 0;
  const qint64 relativeTime_2 = 1000 * 60 * 60 * 0.6;
  const qint64 relativeTime_3 = 1000 * 60 * 60 * 1;
  const qint64 relativeTime_4 = 1000 * 60 * 60 * 2;
  // Mesh memory provider
  QgsMeshDataProviderTemporalCapabilities *tempCap = mMemoryLayer->dataProvider()->temporalCapabilities();
  // Static dataset
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 0, relativeTime_0 ).dataset(), 0 );
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 0, relativeTime_1 ).dataset(), 0 );
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 0, relativeTime_2 ).dataset(), 0 );
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 0, relativeTime_3 ).dataset(), 0 );
  // Temporal dataset
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 1, relativeTime_0 ).dataset(), -1 );
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 1, relativeTime_1 ).dataset(), 0 );
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 1, relativeTime_2 ).dataset(), 0 );
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 1, relativeTime_3 ).dataset(), 1 );
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 1, relativeTime_4 ).dataset(), -1 );
  QCOMPARE( tempCap->datasetIndexClosestFromRelativeTime( 1, relativeTime_0 ).dataset(), -1 );
  QCOMPARE( tempCap->datasetIndexClosestFromRelativeTime( 1, relativeTime_1 ).dataset(), 0 );
  QCOMPARE( tempCap->datasetIndexClosestFromRelativeTime( 1, relativeTime_2 ).dataset(), 1 );
  QCOMPARE( tempCap->datasetIndexClosestFromRelativeTime( 1, relativeTime_3 ).dataset(), 1 );
  QCOMPARE( tempCap->datasetIndexClosestFromRelativeTime( 1, relativeTime_4 ).dataset(), -1 );


  // Mesh MDAL provider with internal dataset
  tempCap = mMdalLayer->dataProvider()->temporalCapabilities();
  // Static dataset
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 0, relativeTime_0 ).dataset(), 0 );
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 0, relativeTime_1 ).dataset(), 0 );
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 0, relativeTime_2 ).dataset(), 0 );
  // Temporal dataset
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 1, relativeTime_0 ).dataset(), -1 );
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 1, relativeTime_1 ).dataset(), 0 );
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 1, relativeTime_2 ).dataset(), 0 );
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 1, relativeTime_3 ).dataset(), 1 );
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 1, relativeTime_4 ).dataset(), -1 );
  QCOMPARE( tempCap->datasetIndexClosestFromRelativeTime( 1, relativeTime_0 ).dataset(), -1 );
  QCOMPARE( tempCap->datasetIndexClosestFromRelativeTime( 1, relativeTime_1 ).dataset(), 0 );
  QCOMPARE( tempCap->datasetIndexClosestFromRelativeTime( 1, relativeTime_2 ).dataset(), 1 );
  QCOMPARE( tempCap->datasetIndexClosestFromRelativeTime( 1, relativeTime_3 ).dataset(), 1 );
  QCOMPARE( tempCap->datasetIndexClosestFromRelativeTime( 1, relativeTime_4 ).dataset(), -1 );

  //Mesh MDAL provider with reference time
  tempCap = mMdal3DLayer->dataProvider()->temporalCapabilities();
  QCOMPARE( tempCap->datasetIndexClosestBeforeRelativeTime( 0, relativeTime_0 ).dataset(), 0 );
  QDateTime begin = QDateTime( QDate( 1990, 1, 1 ), QTime( 0, 0, 0 ), QTimeZone::UTC );
  QDateTime end = QDateTime( QDate( 1990, 1, 1 ), QTime( 6, 0, 1, 938 ), QTimeZone::UTC );
  QgsDateTimeRange timeExtent = tempCap->timeExtent();
  QCOMPARE( tempCap->timeExtent(), QgsDateTimeRange( begin, end ) );
  QCOMPARE( timeExtent.begin().timeZone(), QTimeZone( "UTC" ) );
  QCOMPARE( timeExtent.end().timeZone(), QTimeZone( "UTC" ) );

  QString timestepString = mMdal3DLayer->formatTime( 1.0 );
  QCOMPARE( u"1990-01-01 01:00:00 +00:00", timestepString );

  QDateTime newReference = QDateTime( QDate( 2010, 2, 1 ), QTime( 10, 0, 0 ), QTimeZone( "UTC+02:00" ) );
  begin = QDateTime( QDate( 2010, 2, 1 ), QTime( 8, 0, 0 ), QTimeZone::UTC );
  end = QDateTime( QDate( 2010, 2, 1 ), QTime( 14, 0, 1, 938 ), QTimeZone::UTC );
  timeExtent = tempCap->timeExtent( newReference );
  QCOMPARE( timeExtent, QgsDateTimeRange( begin, end ) );
  QCOMPARE( timeExtent.begin().timeZone(), QTimeZone( "UTC+02:00" ) );
  QCOMPARE( timeExtent.end().timeZone(), QTimeZone( "UTC+02:00" ) );

  // below providing a date/time with invalid time zone leads to consider the native time zone
  newReference = QDateTime( QDate( 2010, 2, 1 ), QTime( 10, 0, 0 ), QTimeZone() );
  begin = QDateTime( QDate( 1990, 1, 1 ), QTime( 0, 0, 0 ), QTimeZone::UTC );
  end = QDateTime( QDate( 1990, 1, 1 ), QTime( 6, 0, 1, 938 ), QTimeZone::UTC );
  timeExtent = tempCap->timeExtent( newReference );
  QCOMPARE( timeExtent, QgsDateTimeRange( begin, end ) );
  QCOMPARE( timeExtent.begin().timeZone(), QTimeZone( "UTC" ) );
  QCOMPARE( timeExtent.end().timeZone(), QTimeZone( "UTC" ) );

  QDateTime time_1 = QDateTime( QDate( 1990, 1, 1 ), QTime( 3, 0, 0 ), QTimeZone::UTC );
  QDateTime time_2 = time_1.addSecs( 300 );
  QgsMeshRendererSettings settings = mMdal3DLayer->rendererSettings();
  // Static dataset (bed elevation)
  settings.setActiveScalarDatasetGroup( 0 ); //static dataset (bed elevation)
  mMdal3DLayer->setRendererSettings( settings );
  QCOMPARE( mMdal3DLayer->activeScalarDatasetAtTime( QgsDateTimeRange( time_1, time_2 ) ).dataset(), 0 );
  // Attempt to next dataset
  QCOMPARE( mMdal3DLayer->activeScalarDatasetAtTime( QgsDateTimeRange( time_1.addSecs( 400 ), time_2.addSecs( 400 ) ) ).dataset(), 0 );

  // Temporal dataset
  settings.setActiveScalarDatasetGroup( 1 );
  mMdal3DLayer->setRendererSettings( settings );
  mMdal3DLayer->setTemporalMatchingMethod( QgsMeshDataProviderTemporalCapabilities::FindClosestDatasetBeforeStartRangeTime );
  QCOMPARE( mMdal3DLayer->activeScalarDatasetAtTime( QgsDateTimeRange( time_1, time_2 ) ).dataset(), 17 );
  mMdal3DLayer->setTemporalMatchingMethod( QgsMeshDataProviderTemporalCapabilities::FindClosestDatasetFromStartRangeTime );
  QCOMPARE( mMdal3DLayer->activeScalarDatasetAtTime( QgsDateTimeRange( time_1, time_2 ) ).dataset(), 18 );
  QCOMPARE( mMdal3DLayer->datasetIndexAtRelativeTime( QgsInterval( 3, Qgis::TemporalUnit::Hours ), 1 ), QgsMeshDatasetIndex( 1, 18 ) );
  // Next dataset
  mMdal3DLayer->setTemporalMatchingMethod( QgsMeshDataProviderTemporalCapabilities::FindClosestDatasetBeforeStartRangeTime );
  QCOMPARE( mMdal3DLayer->activeScalarDatasetAtTime( QgsDateTimeRange( time_1.addSecs( 400 ), time_2.addSecs( 400 ) ) ).dataset(), 18 );
  mMdal3DLayer->setTemporalMatchingMethod( QgsMeshDataProviderTemporalCapabilities::FindClosestDatasetFromStartRangeTime );
  QCOMPARE( mMdal3DLayer->activeScalarDatasetAtTime( QgsDateTimeRange( time_1.addSecs( 400 ), time_2.addSecs( 400 ) ) ).dataset(), 19 );

  // change reference time
  QgsMeshLayerTemporalProperties *tempProp = static_cast<QgsMeshLayerTemporalProperties *>( mMdal3DLayer->temporalProperties() );
  tempProp->setReferenceTime( QDateTime( QDate( 1980, 1, 1 ), QTime( 0, 0, 0 ), QTimeZone::UTC ), mMdal3DLayer->dataProvider()->temporalCapabilities() );
  QCOMPARE( mMdal3DLayer->activeScalarDatasetAtTime( QgsDateTimeRange( time_1, time_2 ) ).dataset(), -1 );
  QCOMPARE( mMdal3DLayer->datasetIndexAtRelativeTime( QgsInterval( 3, Qgis::TemporalUnit::Hours ), 1 ), QgsMeshDatasetIndex( 1, 18 ) );
  time_1 = QDateTime( QDate( 1980, 1, 1 ), QTime( 3, 0, 0 ), QTimeZone::UTC );
  time_2 = time_1.addSecs( 300 );
  QCOMPARE( mMdal3DLayer->activeScalarDatasetAtTime( QgsDateTimeRange( time_1, time_2 ) ).dataset(), 18 );
  QCOMPARE( mMdal3DLayer->datasetIndexAtRelativeTime( QgsInterval( 3, Qgis::TemporalUnit::Hours ), 1 ), QgsMeshDatasetIndex( 1, 18 ) );

  tempProp->setReferenceTime( QDateTime( QDate( 1995, 1, 1 ), QTime( 0, 0, 0 ), QTimeZone::UTC ), mMdal3DLayer->dataProvider()->temporalCapabilities() );
  QCOMPARE( mMdal3DLayer->activeScalarDatasetAtTime( QgsDateTimeRange( time_1, time_2 ) ).dataset(), -1 );
  time_1 = QDateTime( QDate( 1995, 1, 1 ), QTime( 3, 0, 0 ), QTimeZone::UTC );
  time_2 = time_1.addSecs( 300 );
  QCOMPARE( mMdal3DLayer->activeScalarDatasetAtTime( QgsDateTimeRange( time_1, time_2 ) ).dataset(), 18 );
  QCOMPARE( mMdal3DLayer->datasetIndexAtRelativeTime( QgsInterval( 3, Qgis::TemporalUnit::Hours ), 1 ), QgsMeshDatasetIndex( 1, 18 ) );

  // change time zone of the reference time, request dataset from different time zone
  mMdal3DLayer->setReferenceTime( QDateTime( QDate( 2010, 2, 1 ), QTime( 10, 0, 0 ), QTimeZone( "UTC+05:00" ) ) );
  time_1 = QDateTime( QDate( 1995, 1, 1 ), QTime( 11, 0, 0 ), QTimeZone( "UTC+01:00" ) );
  time_2 = time_1.addSecs( 300 );
  QCOMPARE( mMdal3DLayer->activeScalarDatasetAtTime( QgsDateTimeRange( time_1, time_2 ) ).dataset(), -1 );
  time_1 = QDateTime( QDate( 2010, 2, 1 ), QTime( 11, 0, 0 ), QTimeZone( "UTC+03:00" ) );
  time_2 = time_1.addSecs( 300 );
  QCOMPARE( mMdal3DLayer->activeScalarDatasetAtTime( QgsDateTimeRange( time_1, time_2 ) ).dataset(), 18 );
  QCOMPARE( mMdal3DLayer->datasetIndexAtRelativeTime( QgsInterval( 3, Qgis::TemporalUnit::Hours ), 1 ), QgsMeshDatasetIndex( 1, 18 ) );
  timestepString = mMdal3DLayer->formatTime( 1.0 );
  QCOMPARE( u"2010-02-01 11:00:00 +05:00", timestepString );

  // test if the reference time and its time zone is saved in xml
  QgsReadWriteContext readWriteContext;
  QDomDocument doc( u"doc"_s );
  QDomElement meshLayerElement = doc.createElement( u"maplayer"_s );
  mMdal3DLayer->writeLayerXml( meshLayerElement, doc, readWriteContext );
  auto savedLayer = std::make_unique<QgsMeshLayer>();
  savedLayer->readLayerXml( meshLayerElement, readWriteContext );
  QgsMeshLayerTemporalProperties *tempPropSaved = static_cast<QgsMeshLayerTemporalProperties *>( savedLayer->temporalProperties() );
  QDateTime savedReferenceTime = tempPropSaved->referenceTime();
  QCOMPARE( savedReferenceTime, QDateTime( QDate( 2010, 2, 1 ), QTime( 10, 0, 0 ), QTimeZone( "UTC+05:00" ) ) );
  QCOMPARE( savedReferenceTime.timeZone(), QTimeZone( "UTC+05:00" ) );
  time_1 = QDateTime( QDate( 1995, 1, 1 ), QTime( 11, 0, 0 ), QTimeZone( "UTC+01:00" ) );
  time_2 = time_1.addSecs( 300 );
  QCOMPARE( savedLayer->activeScalarDatasetAtTime( QgsDateTimeRange( time_1, time_2 ) ).dataset(), -1 );
  time_1 = QDateTime( QDate( 2010, 2, 1 ), QTime( 11, 0, 0 ), QTimeZone( "UTC+03:00" ) );
  time_2 = time_1.addSecs( 300 );
  QCOMPARE( savedLayer->activeScalarDatasetAtTime( QgsDateTimeRange( time_1, time_2 ) ).dataset(), 18 );
  QCOMPARE( savedLayer->datasetIndexAtRelativeTime( QgsInterval( 3, Qgis::TemporalUnit::Hours ), 1 ), QgsMeshDatasetIndex( 1, 18 ) );
  timestepString = savedLayer->formatTime( 1.0 );
  QCOMPARE( u"2010-02-01 11:00:00 +05:00", timestepString );

  tempProp->setReferenceTime( QDateTime( QDate( 1980, 1, 1 ), QTime( 0, 0, 0 ), QTimeZone() ), mMdal3DLayer->dataProvider()->temporalCapabilities() );
  time_1 = QDateTime( QDate( 1990, 1, 1 ), QTime( 3, 0, 0 ), QTimeZone::UTC );
  time_2 = time_1.addSecs( 300 );
  QCOMPARE( mMdal3DLayer->activeScalarDatasetAtTime( QgsDateTimeRange( time_1, time_2 ) ).dataset(), -1 );
  QCOMPARE( mMdal3DLayer->datasetIndexAtRelativeTime( QgsInterval( 3, Qgis::TemporalUnit::Hours ), 1 ), QgsMeshDatasetIndex( 1, 18 ) );
  time_1 = QDateTime( QDate( 1980, 1, 1 ), QTime( 3, 0, 0 ), QTimeZone::UTC );
  time_2 = time_1.addSecs( 300 );
  QCOMPARE( mMdal3DLayer->activeScalarDatasetAtTime( QgsDateTimeRange( time_1, time_2 ) ).dataset(), 18 );
  QCOMPARE( mMdal3DLayer->datasetIndexAtRelativeTime( QgsInterval( 3, Qgis::TemporalUnit::Hours ), 1 ), QgsMeshDatasetIndex( 1, 18 ) );
}


void TestQgsMeshLayer::updateTimePropertiesWhenReloading()
{
  const QString uri_1( mDataDir + u"/mesh_z_ws_d_vel.nc"_s ); //mesh with dataset group "Bed Elevation", "Water Level", "Depth" and "Velocity"
  const QString uri_2( mDataDir + u"/mesh_z_ws_d.nc"_s );     //exactly the same mesh except without "Velocity" and reference time / time extent are different

  QTemporaryDir tempDir;
  const QString uri( tempDir.filePath( u"mesh.nc"_s ) );

  QFile::copy( uri_1, uri );
  // start with a layer with valid path
  auto layer = std::make_unique<QgsMeshLayer>( uri, u"mesh"_s, u"mdal"_s );
  QVERIFY( layer->isValid() );

  QgsMeshLayerTemporalProperties *temporalProperties = static_cast<QgsMeshLayerTemporalProperties *>( layer->temporalProperties() );

  QDateTime referenceTime1 = temporalProperties->referenceTime();
  QgsDateTimeRange timeExtent1 = temporalProperties->timeExtent();
  temporalProperties->setAlwaysLoadReferenceTimeFromSource( true );

  QgsReadWriteContext readWriteContext;
  QDomDocument doc( u"doc"_s );
  QDomElement meshLayerElement = doc.createElement( u"maplayer"_s );
  layer->writeLayerXml( meshLayerElement, doc, readWriteContext );
  layer.reset();

  QFile::remove( uri );
  QVERIFY( QFile::copy( uri_2, uri ) );

  // create a new mesh layer from XML
  layer = std::make_unique<QgsMeshLayer>();
  layer->readLayerXml( meshLayerElement, readWriteContext );
  QVERIFY( layer->isValid() );
  QDateTime referenceTime2 = static_cast<QgsMeshLayerTemporalProperties *>( layer->temporalProperties() )->referenceTime();
  QgsDateTimeRange timeExtent2 = static_cast<QgsMeshLayerTemporalProperties *>( layer->temporalProperties() )->timeExtent();

  QVERIFY( referenceTime1 != referenceTime2 );
  QVERIFY( timeExtent1 != timeExtent2 );

  layer.reset();

  QFile::remove( uri );
  QVERIFY( QFile::copy( uri_1, uri ) );
  layer = std::make_unique<QgsMeshLayer>();
  layer->readLayerXml( meshLayerElement, readWriteContext );
  QVERIFY( layer->isValid() );

  QCOMPARE( referenceTime1, static_cast<QgsMeshLayerTemporalProperties *>( layer->temporalProperties() )->referenceTime() );
  QCOMPARE( timeExtent1, static_cast<QgsMeshLayerTemporalProperties *>( layer->temporalProperties() )->timeExtent() );

  // Same test but with layer reloading from QgsMeshLayer::reload();
  QFile::remove( uri );
  QVERIFY( QFile::copy( uri_2, uri ) );
  layer->reload();

  QCOMPARE( referenceTime2, static_cast<QgsMeshLayerTemporalProperties *>( layer->temporalProperties() )->referenceTime() );
  QCOMPARE( timeExtent2, static_cast<QgsMeshLayerTemporalProperties *>( layer->temporalProperties() )->timeExtent() );

  QFile::remove( uri );
  QVERIFY( QFile::copy( uri_1, uri ) );
  layer->reload();
  QCOMPARE( referenceTime1, static_cast<QgsMeshLayerTemporalProperties *>( layer->temporalProperties() )->referenceTime() );
  QCOMPARE( timeExtent1, static_cast<QgsMeshLayerTemporalProperties *>( layer->temporalProperties() )->timeExtent() );
}

void TestQgsMeshLayer::testHaveSameParentQuantity()
{
  QgsMeshLayer layer1( testDataPath( "mesh/netcdf_parent_quantity.nc" ), u"mesh"_s, u"mdal"_s );
  QVERIFY( layer1.isValid() );

  QVERIFY( QgsMeshLayerUtils::haveSameParentQuantity( &layer1, QgsMeshDatasetIndex( 0 ), QgsMeshDatasetIndex( 1 ) ) );
  QVERIFY( QgsMeshLayerUtils::haveSameParentQuantity( &layer1, QgsMeshDatasetIndex( 0 ), QgsMeshDatasetIndex( 2 ) ) );
  QVERIFY( QgsMeshLayerUtils::haveSameParentQuantity( &layer1, QgsMeshDatasetIndex( 2 ), QgsMeshDatasetIndex( 3 ) ) );
  QVERIFY( !QgsMeshLayerUtils::haveSameParentQuantity( &layer1, QgsMeshDatasetIndex( 0 ), QgsMeshDatasetIndex( 4 ) ) );

  QgsMeshLayer layer2( testDataPath( "mesh/mesh_z_ws_d.nc" ), u"mesh"_s, u"mdal"_s );
  QVERIFY( layer2.isValid() );

  QVERIFY( !QgsMeshLayerUtils::haveSameParentQuantity( &layer2, QgsMeshDatasetIndex( 0 ), QgsMeshDatasetIndex( 1 ) ) );
}

void TestQgsMeshLayer::testMinimumMaximumActiveScalarDataset()
{
  double min, max;
  QgsRectangle extent;
  QgsMeshDatasetIndex datasetIndex = QgsMeshDatasetIndex( 0, 0 );
  bool found;

  // test vertex data - bed elevation values
  datasetIndex = QgsMeshDatasetIndex( 0, 0 );
  QgsMeshDatasetGroupMetadata meta = mMdalLayer->datasetGroupMetadata( datasetIndex );
  QCOMPARE( meta.name(), u"Bed Elevation"_s );

  extent = mMdalLayer->extent();
  found = mMdalLayer->minimumMaximumActiveScalarDataset( extent, datasetIndex, min, max );
  QVERIFY( found );
  QCOMPARE( min, 10 );
  QCOMPARE( max, 50 );

  extent = QgsRectangle( 2310, 2010, 2315, 2015 );
  found = mMdalLayer->minimumMaximumActiveScalarDataset( extent, datasetIndex, min, max );
  QVERIFY( found );
  QCOMPARE( min, 30 );
  QCOMPARE( max, 50 );

  // test face values
  datasetIndex = QgsMeshDatasetIndex( 3, 0 );
  meta = mMdalLayer->datasetGroupMetadata( datasetIndex );
  QCOMPARE( meta.name(), u"FaceScalarDataset"_s );

  extent = mMdalLayer->extent();
  found = mMdalLayer->minimumMaximumActiveScalarDataset( extent, datasetIndex, min, max );
  QVERIFY( found );
  QCOMPARE( min, 1 );
  QCOMPARE( max, 2 );

  extent = QgsRectangle( 900, 1900, 1100, 2100 );
  found = mMdalLayer->minimumMaximumActiveScalarDataset( extent, datasetIndex, min, max );
  QVERIFY( found );
  QCOMPARE( min, 1 );
  QCOMPARE( max, 1 );

  // cannot get data for vector dataset - index points to wrong dadataset index
  datasetIndex = QgsMeshDatasetIndex( 2, 0 );
  meta = mMdalLayer->datasetGroupMetadata( datasetIndex );
  QCOMPARE( meta.name(), u"VertexVectorDataset"_s );

  extent = QgsRectangle( 900, 1900, 1100, 2100 );
  found = mMdalLayer->minimumMaximumActiveScalarDataset( extent, datasetIndex, min, max );
  QCOMPARE( found, false );

  // layer with several separated parts
  QgsMeshLayer layer( testDataPath( "mesh/several_parts.2dm" ), u"mesh"_s, u"mdal"_s );
  QVERIFY( layer.isValid() );

  datasetIndex = QgsMeshDatasetIndex( 0, 0 );

  // if triangular mesh does not exist cannot extract values
  extent = layer.extent();
  found = layer.minimumMaximumActiveScalarDataset( extent, datasetIndex, min, max );
  QCOMPARE( found, false );

  // crete triangular mesh for layer
  layer.updateTriangularMesh();

  // tests for basic dataset
  extent = layer.extent();
  found = layer.minimumMaximumActiveScalarDataset( extent, datasetIndex, min, max );
  QVERIFY( found );
  QCOMPARE( min, 1 );
  QCOMPARE( max, 46 );

  extent = QgsRectangle( -0.5, -0.5, 1.5, 1.5 );
  found = layer.minimumMaximumActiveScalarDataset( extent, datasetIndex, min, max );
  QVERIFY( found );
  QCOMPARE( min, 1 );
  QCOMPARE( max, 4 );

  extent = QgsRectangle( 3.5, 3.5, 6.5, 6.5 );
  found = layer.minimumMaximumActiveScalarDataset( extent, datasetIndex, min, max );
  QVERIFY( found );
  QCOMPARE( min, 11 );
  QCOMPARE( max, 14 );

  // add additional dataset and test on it
  bool added = layer.addDatasets( testDataPath( "mesh/several_parts_data.dat" ) );
  QVERIFY( added );
  datasetIndex = QgsMeshDatasetIndex( 1, 0 );

  extent = layer.extent();
  found = layer.minimumMaximumActiveScalarDataset( extent, datasetIndex, min, max );
  QVERIFY( found );
  QCOMPARE( min, 10 );
  QCOMPARE( max, 460 );

  extent = QgsRectangle( -0.5, 7.5, 2.5, 10.5 );
  found = layer.minimumMaximumActiveScalarDataset( extent, datasetIndex, min, max );
  QVERIFY( found );
  QCOMPARE( min, 220 );
  QCOMPARE( max, 290 );

  extent = QgsRectangle( 7.5, 7.5, 10.5, 10.5 );
  found = layer.minimumMaximumActiveScalarDataset( extent, datasetIndex, min, max );
  QVERIFY( found );
  QCOMPARE( min, 400 );
  QCOMPARE( max, 460 );
}

void TestQgsMeshLayer::testDatasetsUniquePath()
{
  QgsMeshLayer layer( testDataPath( "mesh/quad_and_triangle.2dm" ), u"mesh"_s, u"mdal"_s );
  QVERIFY( layer.isValid() );

  QString path = testDataPath( "/mesh/quad_and_triangle_vertex_vector.dat" );

  // is unique
  QVERIFY( layer.datasetsPathUnique( path ) );

  // add dataset group
  QVERIFY( layer.addDatasets( path ) );

  // no longer unique - already exist
  QCOMPARE( layer.datasetsPathUnique( path ), false );
}

void TestQgsMeshLayer::testRemoveDatasets()
{
  QgsMeshLayer layer( testDataPath( "mesh/quad_and_triangle.2dm" ), u"mesh"_s, u"mdal"_s );
  QVERIFY( layer.isValid() );

  // add datasets with same name
  QVERIFY( layer.addDatasets( testDataPath( "/mesh/quad_and_triangle_vertex_vector.dat" ) ) );

  const QString fileDatasetGroup = QDir::tempPath() + u"/quad_and_triangle_vertex_vector.dat"_s;

  QFile::remove( fileDatasetGroup );
  QVERIFY( QFile::copy( testDataPath( "/mesh/quad_and_triangle_vertex_vector.dat" ), fileDatasetGroup ) );

  QVERIFY( layer.addDatasets( fileDatasetGroup ) );

  // can remove but the second has added "_1"
  QVERIFY( layer.removeDatasets( "VertexVectorDataset" ) );
  QVERIFY( layer.removeDatasets( "VertexVectorDataset_1" ) );

  // cannot remove by name - does not exist
  QCOMPARE( layer.removeDatasets( "Non Existing Dataset Group" ), false );
}

void TestQgsMeshLayer::testClone()
{
  // layer
  QgsMeshLayer layer( testDataPath( "mesh/several_parts.2dm" ), u"mesh"_s, u"mdal"_s );
  QVERIFY( layer.isValid() );

  // add additional dataset
  bool added = layer.addDatasets( testDataPath( "mesh/several_parts_data.dat" ) );
  QVERIFY( added );

  //set settings
  int groupIndex = 0;
  QgsMeshRendererSettings rendererSettings = layer.rendererSettings();
  QgsMeshRendererScalarSettings scalarRendererSettings = rendererSettings.scalarSettings( groupIndex );
  scalarRendererSettings.setLimits( Qgis::MeshRangeLimit::MinimumMaximum );
  scalarRendererSettings.setExtent( Qgis::MeshRangeExtent::WholeMesh );
  rendererSettings.setScalarSettings( groupIndex, scalarRendererSettings );
  layer.setRendererSettings( rendererSettings );

  // clone layer
  QgsMeshLayer *layerClone = layer.clone();

  // compare numver of dataset groups
  QCOMPARE( layer.datasetGroupCount(), layerClone->datasetGroupCount() );

  // compare renderer settings
  QCOMPARE( scalarRendererSettings.limits(), layerClone->rendererSettings().scalarSettings( groupIndex ).limits() );
  QCOMPARE( scalarRendererSettings.extent(), layerClone->rendererSettings().scalarSettings( groupIndex ).extent() );
}

QGSTEST_MAIN( TestQgsMeshLayer )
#include "testqgsmeshlayer.moc"
