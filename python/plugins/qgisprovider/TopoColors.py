"""
***************************************************************************
    TopoColors.py
    --------------
    Date                 : February 2017
    Copyright            : (C) 2017 by Nyall Dawson
    Email                : nyall dot dawson at gmail dot com
***************************************************************************
*                                                                         *
*   This program is free software; you can redistribute it and/or modify  *
*   it under the terms of the GNU General Public License as published by  *
*   the Free Software Foundation; either version 2 of the License, or     *
*   (at your option) any later version.                                   *
*                                                                         *
***************************************************************************
"""

__author__ = "Nyall Dawson"
__date__ = "February 2017"
__copyright__ = "(C) 2017, Nyall Dawson"

import operator
import sys
from collections import defaultdict

from qgis.core import (
    NULL,
    Qgis,
    QgsFeatureSink,
    QgsField,
    QgsFields,
    QgsGeometry,
    QgsGraph,
    QgsProcessingException,
    QgsProcessingFeedback,
    QgsProcessingParameterDistance,
    QgsProcessingParameterEnum,
    QgsProcessingParameterFeatureSink,
    QgsProcessingParameterFeatureSource,
    QgsProcessingParameterNumber,
    QgsProcessingUtils,
    QgsSpatialIndex,
)
from qgis.PyQt.QtCore import QMetaType

from .qgis_algorithm import QgisAlgorithm


class TopoColor(QgisAlgorithm):
    INPUT = "INPUT"
    MIN_COLORS = "MIN_COLORS"
    MIN_DISTANCE = "MIN_DISTANCE"
    BALANCE = "BALANCE"
    OUTPUT = "OUTPUT"

    def tags(self):
        return self.tr("topocolor,colors,graph,adjacent,assign").split(",")

    def group(self):
        return self.tr("Cartography")

    def groupId(self):
        return "cartography"

    def __init__(self):
        super().__init__()

    def initAlgorithm(self, config=None):

        self.addParameter(
            QgsProcessingParameterFeatureSource(
                self.INPUT,
                self.tr("Input layer"),
                [Qgis.ProcessingSourceType.VectorPolygon],
            )
        )
        self.addParameter(
            QgsProcessingParameterNumber(
                self.MIN_COLORS,
                self.tr("Minimum number of colors"),
                minValue=1,
                maxValue=1000,
                defaultValue=4,
            )
        )
        self.addParameter(
            QgsProcessingParameterDistance(
                self.MIN_DISTANCE,
                self.tr("Minimum distance between features"),
                parentParameterName=self.INPUT,
                minValue=0.0,
                defaultValue=0.0,
            )
        )
        balance_by = [
            self.tr("By feature count"),
            self.tr("By assigned area"),
            self.tr("By distance between colors"),
        ]
        self.addParameter(
            QgsProcessingParameterEnum(
                self.BALANCE,
                self.tr("Balance color assignment"),
                options=balance_by,
                defaultValue=0,
            )
        )

        self.addParameter(
            QgsProcessingParameterFeatureSink(
                self.OUTPUT,
                self.tr("Colored"),
                Qgis.ProcessingSourceType.VectorPolygon,
            )
        )

    def name(self):
        return "topologicalcoloring"

    def displayName(self):
        return self.tr("Topological coloring")

    def shortDescription(self):
        return self.tr(
            "Assigns a color index to polygon features, so no adjacent polygons share the same color index."
        )

    def shortHelpString(self):
        return self.tr(
            "This algorithm assigns a color index to polygon features in such a way that "
            "no adjacent polygons share the same color index, whilst minimizing the number of colors required.\n"
            "An optional minimum distance between features assigned the same color can be set to prevent nearby "
            "(but non-touching) features from being assigned equal colors.\n"
            "The algorithm allows choice of method to use when assigning colors. "
            "The default method attempts to assign colors so that the count of features assigned "
            "to each individual color index is balanced.\n"
            "The 'by assigned area' mode instead assigns colors so that the total area of features "
            "assigned to each color is balanced. This mode can be useful to help avoid large features "
            "resulting in one of the colors appearing more dominant on a colored map.\n"
            "The 'by distance between colors' mode will assign colors in order to maximize the distance "
            "between features of the same color. This mode helps to create a more uniform distribution of colors across a map.\n"
            "A minimum number of colors can be specified if desired. The color index is saved to a new attribute named color_id."
        )

    def processAlgorithm(self, parameters, context, feedback: QgsProcessingFeedback):
        source = self.parameterAsSource(parameters, self.INPUT, context)
        if source is None:
            raise QgsProcessingException(
                self.invalidSourceError(parameters, self.INPUT)
            )

        min_colors = self.parameterAsInt(parameters, self.MIN_COLORS, context)
        balance_by = self.parameterAsEnum(parameters, self.BALANCE, context)
        min_distance = self.parameterAsDouble(parameters, self.MIN_DISTANCE, context)

        new_fields = QgsFields()
        new_fields.append(QgsField("color_id", QMetaType.Type.Int))
        fields = QgsProcessingUtils.combineFields(source.fields(), new_fields)

        (sink, dest_id) = self.parameterAsSink(
            parameters,
            self.OUTPUT,
            context,
            fields,
            source.wkbType(),
            source.sourceCrs(),
        )
        if sink is None:
            raise QgsProcessingException(self.invalidSinkError(parameters, self.OUTPUT))

        features = {f.id(): f for f in source.getFeatures()}

        graph, feature_to_vertex_id = self.compute_graph(
            features, feedback, min_distance=min_distance
        )
        vertex_colors = ColoringAlgorithm.balanced(
            balance=balance_by,
            graph=graph,
            feedback=feedback,
            min_colors=min_colors,
        )

        if len(vertex_colors) == 0:
            return {self.OUTPUT: dest_id}

        max_colors = max(vertex_colors.values())
        feedback.pushInfo(self.tr("{} colors required").format(max_colors))

        total = 20.0 / len(features)
        current = 0
        for feature_id, input_feature in features.items():
            if feedback.isCanceled():
                break

            vertex_id = feature_to_vertex_id[feature_id]

            output_feature = input_feature
            attributes = input_feature.attributes()
            if vertex_id in vertex_colors:
                attributes.append(vertex_colors[vertex_id])
            else:
                attributes.append(NULL)
            output_feature.setAttributes(attributes)

            sink.addFeature(output_feature, QgsFeatureSink.Flag.FastInsert)
            feedback.featureAddedToSink(self.OUTPUT)
            current += 1
            feedback.setProgress(80 + int(current * total))

        sink.finalize()
        feedback.featureSinkFinalized(self.OUTPUT)
        return {self.OUTPUT: dest_id}

    @staticmethod
    def compute_graph(
        features, feedback: QgsProcessingFeedback, min_distance: float = 0.0
    ) -> tuple[QgsGraph, dict]:
        """compute topology from a layer/field"""
        graph = QgsGraph()

        # skip features without geometry
        features_with_geometry = {
            f_id: f for (f_id, f) in features.items() if f.hasGeometry()
        }

        total = 70.0 / len(features_with_geometry) if features_with_geometry else 1
        index = QgsSpatialIndex()

        # add graph vertices, build spatial index
        feature_to_vertex_id = {}
        for feature_id, f in features_with_geometry.items():
            if feedback.isCanceled():
                break

            centroid = f.geometry().centroid().asPoint()
            vertex_id = graph.addVertex(centroid, costs=[f.geometry().area()])
            feature_to_vertex_id[feature_id] = vertex_id

        # add graph edges
        i = 0
        for feature_id, f in features_with_geometry.items():
            if feedback.isCanceled():
                break

            g = f.geometry()
            if min_distance > 0:
                g = g.buffer(min_distance, 5)

            engine = QgsGeometry.createGeometryEngine(g.constGet())
            engine.prepareGeometry()

            vertex_id = feature_to_vertex_id[feature_id]

            feature_bounds = g.boundingBox()
            # grow bounds a little so we get touching features
            feature_bounds.grow(feature_bounds.width() * 0.01)
            intersections = index.intersects(feature_bounds)
            for other_fid in intersections:
                other_feature = features_with_geometry[other_fid]
                other_geometry = other_feature.geometry()
                if engine.intersects(other_geometry.constGet()):
                    other_vertex_id = feature_to_vertex_id[other_fid]
                    graph.addEdge(vertex_id, other_vertex_id, [])
                    graph.addEdge(other_vertex_id, vertex_id, [])

            index.addFeature(f)

            i += 1
            feedback.setProgress(int(i * total))

        return graph, feature_to_vertex_id


class ColoringAlgorithm:
    @staticmethod
    def balanced(
        graph: QgsGraph,
        feedback: QgsProcessingFeedback,
        balance: int = 0,
        min_colors: int = 4,
    ):
        vertex_colors = {}
        # start with minimum number of colors in pool
        color_pool = set(range(1, min_colors + 1))

        # calculate count of neighbors
        vertex_neighbor_count = {}
        for vertex_id in range(graph.vertexIdUpperBound()):
            if not graph.hasVertex(vertex_id):
                continue

            vertex = graph.vertex(vertex_id)
            vertex_neighbor_count[vertex_id] = len(vertex.outgoingEdges())

        # sort vertices by neighbor count - we want to handle those with more neighbors first
        sorted_by_count = [
            vertex_id
            for vertex_id in sorted(
                vertex_neighbor_count.items(), key=operator.itemgetter(1), reverse=True
            )
        ]
        # counts for each color already assigned
        color_counts = defaultdict(int)
        color_costs = defaultdict(float)
        for c in color_pool:
            color_counts[c] = 0
            color_costs[c] = 0

        total = 10.0 / len(sorted_by_count) if sorted_by_count else 1
        i = 0

        for vertex_id, n in sorted_by_count:
            if feedback.isCanceled():
                break

            # first work out which already assigned colors are adjacent to this vertex
            adjacent_colors = {
                vertex_colors[graph.edge(outgoing_edge).toVertex()]
                for outgoing_edge in graph.vertex(vertex_id).outgoingEdges()
                if graph.edge(outgoing_edge).toVertex() in vertex_colors
            }

            # from the existing colors, work out which are available (ie non-adjacent)
            available_colors = color_pool.difference(adjacent_colors)

            vertex_color = -1
            if len(available_colors) == 0:
                # no existing colors available for this feature, so add new color to pool and repeat
                min_colors += 1
                return ColoringAlgorithm.balanced(graph, feedback, balance, min_colors)
            else:
                if balance == 0:
                    # choose least used available color
                    counts = [
                        (c, v) for c, v in color_counts.items() if c in available_colors
                    ]
                    vertex_color = sorted(counts, key=operator.itemgetter(1))[0][0]
                    color_counts[vertex_color] += 1
                elif balance == 1:
                    costs = [
                        (c, v) for c, v in color_costs.items() if c in available_colors
                    ]
                    vertex_color = sorted(costs, key=operator.itemgetter(1))[0][0]
                    color_costs[vertex_color] += graph.vertex(vertex_id).costs()[0]
                elif balance == 2:
                    min_distances = {c: sys.float_info.max for c in available_colors}
                    this_vertex_point = graph.vertex(vertex_id).point()

                    # find vertices for all available colors
                    other_vertices = {
                        v_id: c
                        for (v_id, c) in vertex_colors.items()
                        if c in available_colors
                    }

                    # loop through these, and calculate the minimum distance from this vertex to the nearest
                    # vertex with each assigned color
                    for other_vertex_id, c in other_vertices.items():
                        if feedback.isCanceled():
                            break

                        other_vertex_point = graph.vertex(other_vertex_id).point()

                        distance = this_vertex_point.sqrDist(other_vertex_point)
                        if distance < min_distances[c]:
                            min_distances[c] = distance

                    # choose color such that minimum distance is maximized! ie we want MAXIMAL separation between
                    # vertices with the same color
                    vertex_color = sorted(
                        min_distances, key=min_distances.__getitem__, reverse=True
                    )[0]

            vertex_colors[vertex_id] = vertex_color

            i += 1
            feedback.setProgress(70 + int(i * total))

        return vertex_colors
