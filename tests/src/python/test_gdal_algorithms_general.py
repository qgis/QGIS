"""
***************************************************************************
    GdalAlgorithmTests.py
    ---------------------
    Date                 : January 2016
    Copyright            : (C) 2016 by Matthias Kuhn
    Email                : matthias@opengis.ch
***************************************************************************
*                                                                         *
*   This program is free software; you can redistribute it and/or modify  *
*   it under the terms of the GNU General Public License as published by  *
*   the Free Software Foundation; either version 2 of the License, or     *
*   (at your option) any later version.                                   *
*                                                                         *
***************************************************************************
"""

__author__ = "Matthias Kuhn"
__date__ = "January 2016"
__copyright__ = "(C) 2016, Matthias Kuhn"

import os
import shutil
import tempfile

import nose2
from gdalprovider.gdal_algorithm import GdalAlgorithm
from gdalprovider.gdal_utils import GdalUtils
from gdalprovider.ogr2ogr import ogr2ogr
from gdalprovider.OgrToPostGis import OgrToPostGis
from qgis.core import (
    QgsApplication,
    QgsCoordinateReferenceSystem,
    QgsCoordinateTransformContext,
    QgsDistanceArea,
    QgsFeature,
    QgsGeometry,
    QgsPointXY,
    QgsProcessingContext,
    QgsProcessingException,
    QgsProcessingFeatureSourceDefinition,
    QgsProcessingFeedback,
    QgsProject,
    QgsProviderRegistry,
    QgsRasterLayer,
    QgsRectangle,
    QgsVectorLayer,
)
from qgis.PyQt.QtCore import QFile, QIODevice
from qgis.PyQt.QtXml import QDomDocument
from qgis.testing import QgisTestCase, start_app
from test_gdal_algorithm_utils import (
    wms_layer_1_1_1,
    wms_layer_1_3_0,
    wms_layer_1_3_0_frankfurt,
)
from utilities import unitTestDataPath

TEST_DATA_DIR = unitTestDataPath()
testDataPath = os.path.join(TEST_DATA_DIR, "processing")


class TestGdalAlgorithms(QgisTestCase):
    @classmethod
    def setUpClass(cls):
        start_app()
        from processing.core.Processing import Processing

        Processing.initialize()
        cls.cleanup_paths = []

    @classmethod
    def tearDownClass(cls):
        for path in cls.cleanup_paths:
            shutil.rmtree(path)

    def testCommandName(self):
        # Test that algorithms report a valid commandName
        p = QgsApplication.processingRegistry().providerById("gdal")
        for a in p.algorithms():
            if a.id() in ("gdal:buildvirtualvector"):
                # build virtual vector is an exception
                continue
            self.assertTrue(a.commandName(), f"Algorithm {a.id()} has no commandName!")

    def testCommandNameInTags(self):
        # Test that algorithms commandName is present in provided tags
        p = QgsApplication.processingRegistry().providerById("gdal")
        for a in p.algorithms():
            if not a.commandName():
                continue
            self.assertTrue(
                a.commandName() in a.tags(),
                f"Algorithm {a.id()} commandName not found in tags!",
            )

    def testNoParameters(self):
        # Test that algorithms throw QgsProcessingException and not base Python
        # exceptions when no parameters specified
        p = QgsApplication.processingRegistry().providerById("gdal")
        context = QgsProcessingContext()
        feedback = QgsProcessingFeedback()
        for a in p.algorithms():
            # there are some algorithms that are in the gdal provider but do not subclass GdalAlgorithm, like CreateCloudOptimizedGeoTIFF
            if not isinstance(a, GdalAlgorithm):
                continue

            try:
                a.getConsoleCommands({}, context, feedback)
            except QgsProcessingException:
                pass

    def testGetOgrCompatibleSourceFromMemoryLayer(self):
        # create a memory layer and add to project and context
        layer = QgsVectorLayer(
            "Point?field=fldtxt:string&field=fldint:integer", "testmem", "memory"
        )
        self.assertTrue(layer.isValid())
        pr = layer.dataProvider()
        f = QgsFeature()
        f.setAttributes(["test", 123])
        f.setGeometry(QgsGeometry.fromPointXY(QgsPointXY(100, 200)))
        f2 = QgsFeature()
        f2.setAttributes(["test2", 457])
        f2.setGeometry(QgsGeometry.fromPointXY(QgsPointXY(100, 200)))
        self.assertTrue(pr.addFeatures([f, f2]))
        self.assertEqual(layer.featureCount(), 2)
        QgsProject.instance().addMapLayer(layer)
        context = QgsProcessingContext()
        context.setProject(QgsProject.instance())

        alg = QgsApplication.processingRegistry().createAlgorithmById(
            "gdal:buffervectors"
        )
        self.assertIsNotNone(alg)
        parameters = {"INPUT": "testmem"}
        feedback = QgsProcessingFeedback()
        # check that memory layer is automatically saved out to geopackage when required by GDAL algorithms
        input_details = alg.getOgrCompatibleSource(
            "INPUT", parameters, context, feedback, executing=True
        )
        self.assertTrue(input_details.connection_string)
        self.assertTrue(input_details.connection_string.endswith(".gpkg"))
        self.assertTrue(os.path.exists(input_details.connection_string))
        self.assertTrue(input_details.connection_string)

        # make sure that layer has correct features
        res = QgsVectorLayer(input_details.connection_string, "res")
        self.assertTrue(res.isValid())
        self.assertEqual(res.featureCount(), 2)

        # with memory layers - if not executing layer source should be ignored and replaced
        # with a dummy path, because:
        # - it has no meaning for the gdal command outside of QGIS, memory layers don't exist!
        # - we don't want to force an export of the whole memory layer to a temp file just to show the command preview
        # this might be very slow!
        input_details = alg.getOgrCompatibleSource(
            "INPUT", parameters, context, feedback, executing=False
        )
        self.assertEqual(input_details.connection_string, "path_to_data_file")
        self.assertEqual(input_details.layer_name, "layer_name")

        QgsProject.instance().removeMapLayer(layer)

    def testGetOgrCompatibleSourceFromOgrLayer(self):
        p = QgsProject()
        source = os.path.join(testDataPath, "points.gml")
        vl = QgsVectorLayer(source)
        self.assertTrue(vl.isValid())
        p.addMapLayer(vl)

        context = QgsProcessingContext()
        context.setProject(p)
        feedback = QgsProcessingFeedback()

        alg = ogr2ogr()
        alg.initAlgorithm()
        input_details = alg.getOgrCompatibleSource(
            "INPUT", {"INPUT": vl.id()}, context, feedback, True
        )
        self.assertEqual(input_details.connection_string, source)
        input_details = alg.getOgrCompatibleSource(
            "INPUT", {"INPUT": vl.id()}, context, feedback, False
        )
        self.assertEqual(input_details.connection_string, source)

        # with selected features only - if not executing, the 'selected features only' setting
        # should be ignored (because it has no meaning for the gdal command outside of QGIS!)
        parameters = {"INPUT": QgsProcessingFeatureSourceDefinition(vl.id(), True)}
        input_details = alg.getOgrCompatibleSource(
            "INPUT", parameters, context, feedback, False
        )
        self.assertEqual(input_details.connection_string, source)

        # with subset string
        vl.setSubsetString("x")
        input_details = alg.getOgrCompatibleSource(
            "INPUT", parameters, context, feedback, False
        )
        self.assertEqual(input_details.connection_string, source)
        # subset of layer must be exported
        input_details = alg.getOgrCompatibleSource(
            "INPUT", parameters, context, feedback, True
        )
        self.assertNotEqual(input_details.connection_string, source)
        self.assertTrue(input_details.connection_string)
        self.assertTrue(input_details.connection_string.endswith(".gpkg"))
        self.assertTrue(os.path.exists(input_details.connection_string))
        self.assertTrue(input_details.layer_name)

        # geopackage with layer
        source = os.path.join(testDataPath, "custom", "circular_strings.gpkg")
        vl2 = QgsVectorLayer(source + "|layername=circular_strings")
        self.assertTrue(vl2.isValid())
        p.addMapLayer(vl2)
        input_details = alg.getOgrCompatibleSource(
            "INPUT", {"INPUT": vl2.id()}, context, feedback, True
        )
        self.assertEqual(input_details.connection_string, source)
        self.assertEqual(input_details.layer_name, "circular_strings")
        vl3 = QgsVectorLayer(source + "|layername=circular_strings_with_line")
        self.assertTrue(vl3.isValid())
        p.addMapLayer(vl3)
        input_details = alg.getOgrCompatibleSource(
            "INPUT", {"INPUT": vl3.id()}, context, feedback, True
        )
        self.assertEqual(input_details.connection_string, source)
        self.assertEqual(input_details.layer_name, "circular_strings_with_line")

    def testGetOgrCompatibleSourceFromFeatureSource(self):
        # create a memory layer and add to project and context
        layer = QgsVectorLayer(
            "Point?field=fldtxt:string&field=fldint:integer", "testmem", "memory"
        )
        self.assertTrue(layer.isValid())
        pr = layer.dataProvider()
        f = QgsFeature()
        f.setAttributes(["test", 123])
        f.setGeometry(QgsGeometry.fromPointXY(QgsPointXY(100, 200)))
        f2 = QgsFeature()
        f2.setAttributes(["test2", 457])
        f2.setGeometry(QgsGeometry.fromPointXY(QgsPointXY(100, 200)))
        self.assertTrue(pr.addFeatures([f, f2]))
        self.assertEqual(layer.featureCount(), 2)
        # select first feature
        layer.selectByIds([next(layer.getFeatures()).id()])
        self.assertEqual(len(layer.selectedFeatureIds()), 1)
        QgsProject.instance().addMapLayer(layer)
        context = QgsProcessingContext()
        context.setProject(QgsProject.instance())

        alg = QgsApplication.processingRegistry().createAlgorithmById(
            "gdal:buffervectors"
        )
        self.assertIsNotNone(alg)
        parameters = {"INPUT": QgsProcessingFeatureSourceDefinition("testmem", True)}
        feedback = QgsProcessingFeedback()
        # check that memory layer is automatically saved out to geopackage when required by GDAL algorithms
        input_details = alg.getOgrCompatibleSource(
            "INPUT", parameters, context, feedback, executing=True
        )
        self.assertTrue(input_details.connection_string)
        self.assertTrue(input_details.connection_string.endswith(".gpkg"))
        self.assertTrue(os.path.exists(input_details.connection_string))
        self.assertTrue(input_details.layer_name)

        # make sure that layer has only selected feature
        res = QgsVectorLayer(input_details.connection_string, "res")
        self.assertTrue(res.isValid())
        self.assertEqual(res.featureCount(), 1)

        QgsProject.instance().removeMapLayer(layer)

    def testOgrLayerNameExtraction(self):
        with tempfile.TemporaryDirectory() as outdir:

            def _copyFile(dst):
                shutil.copyfile(
                    os.path.join(testDataPath, "custom", "weighted.csv"), dst
                )

            # OGR provider - single layer
            _copyFile(os.path.join(outdir, "a.csv"))
            name = GdalUtils.ogrLayerName(outdir)
            self.assertEqual(name, "a")

            # OGR provider - multiple layers
            _copyFile(os.path.join(outdir, "b.csv"))
            name1 = GdalUtils.ogrLayerName(outdir + "|layerid=0")
            name2 = GdalUtils.ogrLayerName(outdir + "|layerid=1")
            self.assertEqual(sorted([name1, name2]), ["a", "b"])

            name = GdalUtils.ogrLayerName(outdir + "|layerid=2")
            self.assertIsNone(name)

            # OGR provider - layername takes precedence
            name = GdalUtils.ogrLayerName(outdir + "|layername=f")
            self.assertEqual(name, "f")

            name = GdalUtils.ogrLayerName(outdir + "|layerid=0|layername=f")
            self.assertEqual(name, "f")

            name = GdalUtils.ogrLayerName(outdir + "|layername=f|layerid=0")
            self.assertEqual(name, "f")

            # SQLite provider
            name = GdalUtils.ogrLayerName(
                "dbname='/tmp/x.sqlite' table=\"t\" (geometry) sql="
            )
            self.assertEqual(name, "t")

            # PostgreSQL provider
            name = GdalUtils.ogrLayerName(
                'port=5493 sslmode=disable key=\'edge_id\' srid=0 type=LineString table="city_data"."edge" (geom) sql='
            )
            self.assertEqual(name, "city_data.edge")

    def test_gdal_connection_details_from_uri(self):
        context = QgsProcessingContext()
        output_details = GdalUtils.gdal_connection_details_from_uri(
            "d:/test/test.shp", context
        )
        self.assertEqual(output_details.connection_string, "d:/test/test.shp")
        self.assertEqual(output_details.format, '"ESRI Shapefile"')
        output_details = GdalUtils.gdal_connection_details_from_uri(
            "d:/test/test.mif", context
        )
        self.assertEqual(output_details.connection_string, "d:/test/test.mif")
        self.assertEqual(output_details.format, '"MapInfo File"')

        rl = QgsRasterLayer(
            "GPKG:" + testDataPath + "/two_raster_layers.gpkg:layer01", "test", "gdal"
        )
        output_details = GdalUtils.gdal_connection_details_from_layer(rl, context)
        self.assertEqual(
            output_details.connection_string,
            f"GPKG:{testDataPath}/two_raster_layers.gpkg:layer01",
        )

        rl = QgsRasterLayer(
            "GPKG:" + testDataPath + "/two_raster_layers.gpkg:layer02", "test", "gdal"
        )
        output_details = GdalUtils.gdal_connection_details_from_layer(rl, context)
        self.assertEqual(
            output_details.connection_string,
            f"GPKG:{testDataPath}/two_raster_layers.gpkg:layer02",
        )

    def testConnectionString(self):
        alg = OgrToPostGis()
        alg.initAlgorithm()
        parameters = {}
        feedback = QgsProcessingFeedback()
        context = QgsProcessingContext()

        # NOTE: defaults are debatable, see
        # https://github.com/qgis/QGIS/pull/3607#issuecomment-253971020
        self.assertEqual(
            alg.getConnectionString(parameters, context),
            "host=localhost port=5432 active_schema=public",
        )

        parameters["HOST"] = "remote"
        self.assertEqual(
            alg.getConnectionString(parameters, context),
            "host=remote port=5432 active_schema=public",
        )

        parameters["HOST"] = ""
        self.assertEqual(
            alg.getConnectionString(parameters, context),
            "port=5432 active_schema=public",
        )

        parameters["PORT"] = "5555"
        self.assertEqual(
            alg.getConnectionString(parameters, context),
            "port=5555 active_schema=public",
        )

        parameters["PORT"] = ""
        self.assertEqual(
            alg.getConnectionString(parameters, context), "active_schema=public"
        )

        parameters["USER"] = "usr"
        self.assertEqual(
            alg.getConnectionString(parameters, context),
            "active_schema=public user=usr",
        )

        parameters["PASSWORD"] = "pwd"
        self.assertEqual(
            alg.getConnectionString(parameters, context),
            "password=pwd active_schema=public user=usr",
        )

    def testCrsConversion(self):
        self.assertFalse(GdalUtils.gdal_crs_string(QgsCoordinateReferenceSystem()))
        self.assertEqual(
            GdalUtils.gdal_crs_string(QgsCoordinateReferenceSystem("EPSG:3111")),
            "EPSG:3111",
        )
        self.assertEqual(
            GdalUtils.gdal_crs_string(QgsCoordinateReferenceSystem("POSTGIS:3111")),
            "EPSG:3111",
        )
        self.assertEqual(
            GdalUtils.gdal_crs_string(
                QgsCoordinateReferenceSystem(
                    "proj4: +proj=utm +zone=36 +south +a=6378249.145 +b=6356514.966398753 +towgs84=-143,-90,-294,0,0,0,0 +units=m +no_defs"
                )
            ),
            "EPSG:20936",
        )
        crs = QgsCoordinateReferenceSystem()
        crs.createFromProj(
            "+proj=utm +zone=36 +south +a=600000 +b=70000 +towgs84=-143,-90,-294,0,0,0,0 +units=m +no_defs"
        )
        self.assertTrue(crs.isValid())

        # proj 6, WKT should be used
        self.assertEqual(
            GdalUtils.gdal_crs_string(crs)[:40],
            'BOUNDCRS[SOURCECRS[PROJCRS["unknown",BAS',
        )

        self.assertEqual(
            GdalUtils.gdal_crs_string(QgsCoordinateReferenceSystem("ESRI:102003")),
            "ESRI:102003",
        )

    def testEscapeAndJoin(self):
        self.assertEqual(
            GdalUtils.escapeAndJoin([1, "a", "a b", "a&b", "a(b)", ";"]),
            '1 a "a b" "a&b" "a(b)" ";"',
        )
        self.assertEqual(
            GdalUtils.escapeAndJoin([1, "-srcnodata", "--srcnodata", "-9999 9999"]),
            '1 -srcnodata --srcnodata "-9999 9999"',
        )

    def testGdalWmsXmlDescriptionFile(self):
        # Version 1.1.1
        wms_layer = wms_layer_1_1_1("xml_desc", "EPSG:3857")
        self.assertTrue(wms_layer.isValid())
        with tempfile.TemporaryDirectory() as outdir:
            version = "1.1.1"
            extent = QgsRectangle(955435.75, 6465956.5, 960260.5625, 6469745.0)
            width = 489
            height = 384

            out_path = os.path.join(outdir, "osm_xml_01.xml")
            res, _ = GdalUtils.gdal_wms_xml_description_file(
                wms_layer, extent, width, height, out_path
            )
            self.assertTrue(res)

            # Compare obtained file with and expected data
            out_file = QFile(out_path)
            self.assertTrue(out_file.open(QIODevice.OpenModeFlag.ReadOnly))

            doc = QDomDocument()
            self.assertTrue(doc.setContent(out_file))
            out_file.close()

            root = doc.firstChildElement()
            self.assertEqual(root.tagName(), "GDAL_WMS")
            self.assertEqual(len(root.childNodes()), 2)

            service = root.firstChildElement()
            self.assertEqual(service.tagName(), "Service")
            self.assertEqual(service.attribute("name"), "WMS")

            version_element = service.firstChildElement("Version")
            self.assertEqual(version_element.text(), version)

            url_element = service.firstChildElement("ServerUrl")
            self.assertEqual(
                url_element.text(),
                QgsProviderRegistry.instance()
                .decodeUri("wms", wms_layer.publicSource())
                .get("url"),
            )

            layers_element = service.firstChildElement("Layers")
            self.assertEqual(layers_element.text(), "OSM-WMS")

            crs_element = service.firstChildElement("SRS")
            self.assertEqual(crs_element.text(), "EPSG:3857")

            self.assertEqual(
                service.elementsByTagName("BBoxOrder").length(), 0
            )  # No inverted axis

            data = root.lastChildElement()
            self.assertEqual(data.tagName(), "DataWindow")

            x_min_element = data.firstChildElement("UpperLeftX")
            self.assertEqual(x_min_element.text(), str(extent.xMinimum()))
            y_max_element = data.firstChildElement("UpperLeftY")
            self.assertEqual(y_max_element.text(), str(extent.yMaximum()))
            x_max_element = data.firstChildElement("LowerRightX")
            self.assertEqual(x_max_element.text(), str(extent.xMaximum()))
            y_min_element = data.firstChildElement("LowerRightY")
            self.assertEqual(y_min_element.text(), str(extent.yMinimum()))

            width_element = data.firstChildElement("SizeX")
            self.assertEqual(width_element.text(), str(width))
            height_element = data.firstChildElement("SizeY")
            self.assertEqual(height_element.text(), str(height))

        # Version 1.3.0, PCS, no axis inverted
        wms_layer = wms_layer_1_3_0_frankfurt("xml_desc", "EPSG:25832")
        self.assertTrue(wms_layer.isValid())
        with tempfile.TemporaryDirectory() as outdir:
            version = "1.3.0"
            extent = QgsRectangle(
                472036.22487, 5552340.41684, 472376.9869, 5552638.65929
            )
            width = 215
            height = 188

            out_path = os.path.join(outdir, "osm_xml_02.xml")
            res, _ = GdalUtils.gdal_wms_xml_description_file(
                wms_layer, extent, width, height, out_path
            )
            self.assertTrue(res)

            # Compare obtained file with and expected data
            out_file = QFile(out_path)
            self.assertTrue(out_file.open(QIODevice.OpenModeFlag.ReadOnly))

            doc = QDomDocument()
            self.assertTrue(doc.setContent(out_file))
            out_file.close()

            root = doc.firstChildElement()
            self.assertEqual(root.tagName(), "GDAL_WMS")
            self.assertEqual(len(root.childNodes()), 2)

            service = root.firstChildElement()
            self.assertEqual(service.tagName(), "Service")
            self.assertEqual(service.attribute("name"), "WMS")

            version_element = service.firstChildElement("Version")
            self.assertEqual(version_element.text(), version)

            url_element = service.firstChildElement("ServerUrl")
            self.assertEqual(
                url_element.text(),
                QgsProviderRegistry.instance()
                .decodeUri("wms", wms_layer.publicSource())
                .get("url"),
            )

            layers_element = service.firstChildElement("Layers")
            self.assertEqual(layers_element.text(), "bplan_stadtkarte")

            crs_element = service.firstChildElement("CRS")
            self.assertEqual(crs_element.text(), "EPSG:25832")

            self.assertEqual(
                service.elementsByTagName("BBoxOrder").length(), 0
            )  # No inverted axis

            data = root.lastChildElement()
            self.assertEqual(data.tagName(), "DataWindow")

            x_min_element = data.firstChildElement("UpperLeftX")
            self.assertEqual(x_min_element.text(), str(extent.xMinimum()))
            y_max_element = data.firstChildElement("UpperLeftY")
            self.assertEqual(y_max_element.text(), str(extent.yMaximum()))
            x_max_element = data.firstChildElement("LowerRightX")
            self.assertEqual(x_max_element.text(), str(extent.xMaximum()))
            y_min_element = data.firstChildElement("LowerRightY")
            self.assertEqual(y_min_element.text(), str(extent.yMinimum()))

            width_element = data.firstChildElement("SizeX")
            self.assertEqual(width_element.text(), str(width))
            height_element = data.firstChildElement("SizeY")
            self.assertEqual(height_element.text(), str(height))

        # Version 1.3.0, GCS, axis inverted
        wms_layer = wms_layer_1_3_0("xml_desc", "EPSG:4326")
        self.assertTrue(wms_layer.isValid())
        with tempfile.TemporaryDirectory() as outdir:
            version = "1.3.0"
            extent = QgsRectangle(9.877185822, 51.524547577, 9.956344604, 51.553283691)
            width = 831
            height = 302

            out_path = os.path.join(outdir, "osm_xml_03.xml")
            res, _ = GdalUtils.gdal_wms_xml_description_file(
                wms_layer, extent, width, height, out_path
            )
            self.assertTrue(res)

            # Compare obtained file with and expected data
            out_file = QFile(out_path)
            self.assertTrue(out_file.open(QIODevice.OpenModeFlag.ReadOnly))

            doc = QDomDocument()
            self.assertTrue(doc.setContent(out_file))
            out_file.close()

            root = doc.firstChildElement()
            self.assertEqual(root.tagName(), "GDAL_WMS")
            self.assertEqual(len(root.childNodes()), 2)

            service = root.firstChildElement()
            self.assertEqual(service.tagName(), "Service")
            self.assertEqual(service.attribute("name"), "WMS")

            version_element = service.firstChildElement("Version")
            self.assertEqual(version_element.text(), version)

            url_element = service.firstChildElement("ServerUrl")
            self.assertEqual(
                url_element.text(),
                QgsProviderRegistry.instance()
                .decodeUri("wms", wms_layer.publicSource())
                .get("url"),
            )

            layers_element = service.firstChildElement("Layers")
            self.assertEqual(layers_element.text(), "de_basemapde_web_raster_farbe")

            crs_element = service.firstChildElement("CRS")
            self.assertEqual(crs_element.text(), "EPSG:4326")

            axis_element = service.firstChildElement("BBoxOrder")
            self.assertEqual(axis_element.text(), "yxYX")

            data = root.lastChildElement()
            self.assertEqual(data.tagName(), "DataWindow")

            x_min_element = data.firstChildElement("UpperLeftX")
            self.assertEqual(x_min_element.text(), str(extent.xMinimum()))
            y_max_element = data.firstChildElement("UpperLeftY")
            self.assertEqual(y_max_element.text(), str(extent.yMaximum()))
            x_max_element = data.firstChildElement("LowerRightX")
            self.assertEqual(x_max_element.text(), str(extent.xMaximum()))
            y_min_element = data.firstChildElement("LowerRightY")
            self.assertEqual(y_min_element.text(), str(extent.yMinimum()))

            width_element = data.firstChildElement("SizeX")
            self.assertEqual(width_element.text(), str(width))
            height_element = data.firstChildElement("SizeY")
            self.assertEqual(height_element.text(), str(height))

    def testWmsDimensionsForScale(self):
        # Projected Coordinate System
        bbox = QgsRectangle(472036.22487, 5552340.41684, 472376.9869, 5552638.65929)
        crs = QgsCoordinateReferenceSystem("EPSG:25832")
        scale = 5000
        dpi = 96.0
        distanceArea = None

        width, height = GdalUtils._wms_dimensions_for_scale(
            bbox, crs, scale, dpi, distanceArea
        )
        self.assertEqual(width, 258)
        self.assertEqual(height, 226)

        # Geographic Coordinate System
        bbox = QgsRectangle(8.608813286, 50.122661591, 8.613558769, 50.125328064)
        crs = QgsCoordinateReferenceSystem("EPSG:4326")
        scale = 3500
        dpi = 96.0
        distanceArea = QgsDistanceArea()
        distanceArea.setSourceCrs(crs, QgsCoordinateTransformContext())
        distanceArea.setEllipsoid(crs.ellipsoidAcronym())

        width, height = GdalUtils._wms_dimensions_for_scale(
            bbox, crs, scale, dpi, distanceArea
        )
        self.assertEqual(width, 367)
        self.assertEqual(height, 206)  # Height value preserving BBOX's aspect ratio

        # Projected Coordinate System 2
        bbox = QgsRectangle(3560914.20026, 5710368.96526, 3566446.25913, 5713634.88757)
        crs = QgsCoordinateReferenceSystem("EPSG:31467")
        scale = 25000
        dpi = 96.0
        distanceArea = None

        width, height = GdalUtils._wms_dimensions_for_scale(
            bbox, crs, scale, dpi, distanceArea
        )
        self.assertEqual(width, 837)
        self.assertEqual(height, 494)

        # Geographic Coordinate System 2
        bbox = QgsRectangle(8.608813286, 50.122661591, 8.613558769, 50.125328064)
        crs = QgsCoordinateReferenceSystem("EPSG:4326")
        scale = 2000
        dpi = 70.0
        distanceArea = QgsDistanceArea()
        distanceArea.setSourceCrs(crs, QgsCoordinateTransformContext())
        distanceArea.setEllipsoid(crs.ellipsoidAcronym())

        width, height = GdalUtils._wms_dimensions_for_scale(
            bbox, crs, scale, dpi, distanceArea
        )
        self.assertEqual(width, 468)
        self.assertEqual(height, 263)  # Height value preserving BBOX's aspect ratio


if __name__ == "__main__":
    nose2.main()
