"""
***************************************************************************
    RegularPoints.py
    ---------------------
    Date                 : September 2014
    Copyright            : (C) 2014 by Alexander Bruy
    Email                : alexander dot bruy at gmail dot com
***************************************************************************
*                                                                         *
*   This program is free software; you can redistribute it and/or modify  *
*   it under the terms of the GNU General Public License as published by  *
*   the Free Software Foundation; either version 2 of the License, or     *
*   (at your option) any later version.                                   *
*                                                                         *
***************************************************************************
"""

__author__ = "Alexander Bruy"
__date__ = "September 2014"
__copyright__ = "(C) 2014, Alexander Bruy"

from math import sqrt
from random import seed, uniform

from qgis.core import (
    QgsApplication,
    QgsFeature,
    QgsFeatureSink,
    QgsField,
    QgsFields,
    QgsGeometry,
    QgsPoint,
    QgsProcessing,
    QgsProcessingException,
    QgsProcessingParameterBoolean,
    QgsProcessingParameterCrs,
    QgsProcessingParameterDistance,
    QgsProcessingParameterExtent,
    QgsProcessingParameterFeatureSink,
    QgsWkbTypes,
)
from qgis.PyQt.QtCore import QMetaType

from .qgis_algorithm import QgisAlgorithm


class RegularPoints(QgisAlgorithm):
    EXTENT = "EXTENT"
    SPACING = "SPACING"
    INSET = "INSET"
    RANDOMIZE = "RANDOMIZE"
    IS_SPACING = "IS_SPACING"
    OUTPUT = "OUTPUT"
    CRS = "CRS"

    def icon(self):
        return QgsApplication.getThemeIcon("/algorithms/mAlgorithmRegularPoints.svg")

    def svgIconPath(self):
        return QgsApplication.iconPath("/algorithms/mAlgorithmRegularPoints.svg")

    def group(self):
        return self.tr("Vector creation")

    def groupId(self):
        return "vectorcreation"

    def __init__(self):
        super().__init__()

    def initAlgorithm(self, config=None):
        param = QgsProcessingParameterExtent(
            self.EXTENT, self.tr("Input extent"), optional=False
        )
        param.setHelp(self.tr("Map extent for the regular points."))
        self.addParameter(param)

        param = QgsProcessingParameterDistance(
            self.SPACING,
            self.tr("Point spacing/count"),
            100,
            self.CRS,
            False,
            0.000001,
        )
        param.setHelp(
            self.tr(
                "Spacing between the points, or the number of points, depending on whether “Use point spacing” is checked or not."
            )
        )
        self.addParameter(param)

        param = QgsProcessingParameterDistance(
            self.INSET,
            self.tr("Initial inset from corner (LH side)"),
            0.0,
            self.CRS,
            False,
            0.0,
        )
        param.setHelp(
            self.tr(
                "Offsets the points relative to the upper left corner. The value is used for both the X and Y axis."
            )
        )
        self.addParameter(param)

        param = QgsProcessingParameterBoolean(
            self.RANDOMIZE, self.tr("Apply random offset to point spacing"), False
        )
        param.setHelp(self.tr("If checked, the points will have a random spacing."))
        self.addParameter(param)

        param = QgsProcessingParameterBoolean(
            self.IS_SPACING, self.tr("Use point spacing"), True
        )
        param.setHelp(
            self.tr(
                "If checked, “Point spacing/count” is used as the spacing between the points, otherwise as the number of points."
            )
        )
        self.addParameter(param)

        param = QgsProcessingParameterCrs(
            self.CRS, self.tr("Output layer CRS"), "ProjectCrs"
        )
        param.setHelp(self.tr("Coordinate reference system of the random points layer"))
        self.addParameter(param)

        self.addParameter(
            QgsProcessingParameterFeatureSink(
                self.OUTPUT,
                self.tr("Regular points"),
                QgsProcessing.SourceType.TypeVectorPoint,
            )
        )

    def name(self):
        return "regularpoints"

    def displayName(self):
        return self.tr("Regular points")

    def shortDescription(self):
        return self.tr(
            "Creates a point layer with a given number of regular points, all of them within a given extent."
        )

    def shortHelpString(self):
        return self.tr(
            "This algorithm creates a point layer with a given number of regular points, all of them within a given extent."
        )

    def processAlgorithm(self, parameters, context, feedback):
        spacing = self.parameterAsDouble(parameters, self.SPACING, context)
        inset = self.parameterAsDouble(parameters, self.INSET, context)
        randomize = self.parameterAsBoolean(parameters, self.RANDOMIZE, context)
        isSpacing = self.parameterAsBoolean(parameters, self.IS_SPACING, context)
        crs = self.parameterAsCrs(parameters, self.CRS, context)
        extent = self.parameterAsExtent(parameters, self.EXTENT, context, crs)

        fields = QgsFields()
        fields.append(QgsField("id", QMetaType.Type.Int, "", 10, 0))

        (sink, dest_id) = self.parameterAsSink(
            parameters, self.OUTPUT, context, fields, QgsWkbTypes.Type.Point, crs
        )
        if sink is None:
            raise QgsProcessingException(self.invalidSinkError(parameters, self.OUTPUT))

        if randomize:
            seed()

        area = extent.width() * extent.height()
        if isSpacing:
            pSpacing = spacing
        else:
            pSpacing = sqrt(area / spacing)

        f = QgsFeature()
        f.initAttributes(1)
        f.setFields(fields)

        count = 0
        id = 0
        total = 100.0 / (area / pSpacing)
        y = extent.yMaximum() - inset

        extent_geom = QgsGeometry.fromRect(extent)
        extent_engine = QgsGeometry.createGeometryEngine(extent_geom.constGet())
        extent_engine.prepareGeometry()

        while y >= extent.yMinimum():
            x = extent.xMinimum() + inset
            while x <= extent.xMaximum():
                if feedback.isCanceled():
                    break

                if randomize:
                    geom = QgsGeometry(
                        QgsPoint(
                            uniform(x - (pSpacing / 2.0), x + (pSpacing / 2.0)),
                            uniform(y - (pSpacing / 2.0), y + (pSpacing / 2.0)),
                        )
                    )
                else:
                    geom = QgsGeometry(QgsPoint(x, y))

                if extent_engine.intersects(geom.constGet()):
                    f.setAttributes([id])
                    f.setGeometry(geom)
                    sink.addFeature(f, QgsFeatureSink.Flag.FastInsert)
                    feedback.featureAddedToSink(self.OUTPUT)
                    x += pSpacing
                    id += 1

                count += 1
                feedback.setProgress(int(count * total))

            y = y - pSpacing

        sink.finalize()
        feedback.featureSinkFinalized(self.OUTPUT)
        return {self.OUTPUT: dest_id}
