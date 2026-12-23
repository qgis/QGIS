"""QGIS Unit tests for QgsGraph.

.. note:: This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.
"""

__author__ = "Nyall Dawson"
__date__ = "08/11/2021"
__copyright__ = "Copyright 2021, The QGIS Project"


import unittest

from qgis.core import QgsGeometry, QgsGraph, QgsGraphEdge, QgsGraphVertex, QgsPointXY
from qgis.testing import QgisTestCase, start_app

start_app()


class TestQgsGraph(QgisTestCase):
    def test_empty_graph(self):
        graph = QgsGraph()
        self.assertEqual(graph.vertexCount(), 0)
        self.assertEqual(graph.edgeCount(), 0)

    def test_graph_vertex(self):
        vertex = QgsGraphVertex()
        self.assertEqual(repr(vertex), "<QgsGraphVertex: 0>")
        vertex = QgsGraphVertex(123)
        self.assertEqual(vertex.id(), 123)
        self.assertEqual(repr(vertex), "<QgsGraphVertex: 123>")
        vertex = QgsGraphVertex(
            QgsPointXY(345.5, 678.5),
            123,
            [100, 200],
            {"name": "abc", "feature_id": 111},
        )
        self.assertEqual(repr(vertex), "<QgsGraphVertex: 123 (345.5, 678.5)>")
        self.assertEqual(vertex.costs(), [100.0, 200.0])
        self.assertEqual(vertex.metadata(), {"feature_id": 111, "name": "abc"})

    def test_graph_edge(self):
        edge = QgsGraphEdge()
        self.assertEqual(repr(edge), "<QgsGraphEdge: 0 (0 -> 0)>")
        edge = QgsGraphEdge(1, 2, 3)
        self.assertEqual(repr(edge), "<QgsGraphEdge: 1 (2 -> 3)>")
        self.assertEqual(edge.id(), 1)
        self.assertEqual(edge.fromVertex(), 2)
        self.assertEqual(edge.toVertex(), 3)

        self.assertTrue(edge.geometry().isNull())

        # with geometry
        edge = QgsGraphEdge(
            1, 2, 3, geometry=QgsGeometry.fromWkt("LineString( 0 0, 10 0)")
        )
        self.assertEqual(edge.geometry().asWkt(), "LineString (0 0, 10 0)")

    def test_add_edge_invalid_vertex(self):
        graph = QgsGraph()

        v0 = graph.addVertex(QgsPointXY(1, 2))
        with self.assertRaises(IndexError) as e:
            graph.addEdge(1, 2, [30])
        self.assertEqual(str(e.exception), "Invalid index for from vertex: 1")

        with self.assertRaises(IndexError) as e:
            graph.addEdge(v0, 2, [30])
        self.assertEqual(str(e.exception), "Invalid index for to vertex: 2")

    def test_graph_vertices(self):
        graph = QgsGraph()

        self.assertEqual(graph.findVertex(QgsPointXY(10, 11)), -1)

        with self.assertRaises(IndexError):
            graph.vertex(-1)
        with self.assertRaises(IndexError):
            graph.vertex(0)

        vertex_1 = graph.addVertex(QgsPointXY(1, 2))
        self.assertEqual(graph.vertexCount(), 1)
        self.assertEqual(graph.vertex(vertex_1).id(), vertex_1)
        self.assertEqual(graph.vertex(vertex_1).point(), QgsPointXY(1, 2))
        self.assertFalse(graph.vertex(vertex_1).incomingEdges())
        self.assertFalse(graph.vertex(vertex_1).outgoingEdges())

        self.assertEqual(graph.findVertex(QgsPointXY(10, 11)), -1)
        self.assertEqual(graph.findVertex(QgsPointXY(1, 2)), vertex_1)

        with self.assertRaises(IndexError):
            graph.vertex(-1)
        with self.assertRaises(IndexError):
            graph.vertex(2)

        vertex_2 = graph.addVertex(QgsPointXY(3, 4))
        self.assertEqual(graph.vertexCount(), 2)
        self.assertEqual(graph.vertex(vertex_1).id(), vertex_1)
        self.assertEqual(graph.vertex(vertex_1).point(), QgsPointXY(1, 2))
        self.assertFalse(graph.vertex(vertex_1).incomingEdges())
        self.assertFalse(graph.vertex(vertex_1).outgoingEdges())
        self.assertEqual(graph.vertex(vertex_2).id(), vertex_2)
        self.assertEqual(graph.vertex(vertex_2).point(), QgsPointXY(3, 4))
        self.assertFalse(graph.vertex(vertex_2).incomingEdges())
        self.assertFalse(graph.vertex(vertex_2).outgoingEdges())

        with self.assertRaises(IndexError):
            graph.vertex(-1)
        with self.assertRaises(IndexError):
            graph.vertex(3)

        self.assertEqual(graph.findVertex(QgsPointXY(10, 11)), -1)
        self.assertEqual(graph.findVertex(QgsPointXY(1, 2)), vertex_1)
        self.assertEqual(graph.findVertex(QgsPointXY(3, 4)), vertex_2)

    def test_graph_vertex_costs(self):
        graph = QgsGraph()

        vertex_1 = graph.addVertex(QgsPointXY(1, 2), costs=[10, 20])
        self.assertEqual(graph.vertexCount(), 1)
        self.assertEqual(graph.vertex(vertex_1).id(), vertex_1)
        self.assertEqual(graph.vertex(vertex_1).costs(), [10, 20])

        vertex_2 = graph.addVertex(QgsPointXY(1, 2), costs=[30])
        self.assertEqual(graph.vertexCount(), 2)
        self.assertEqual(graph.vertex(vertex_2).id(), vertex_2)
        self.assertEqual(graph.vertex(vertex_1).costs(), [10, 20])
        self.assertEqual(graph.vertex(vertex_2).costs(), [30, 0])

        vertex_3 = graph.addVertex(QgsPointXY(1, 2), costs=[40, 50, 65])
        self.assertEqual(graph.vertexCount(), 3)
        self.assertEqual(graph.vertex(vertex_3).id(), vertex_3)
        self.assertEqual(graph.vertex(vertex_1).costs(), [10, 20, 0])
        self.assertEqual(graph.vertex(vertex_2).costs(), [30, 0, 0])
        self.assertEqual(graph.vertex(vertex_3).costs(), [40.0, 50.0, 65.0])

    def test_graph_vertex_metadata(self):
        graph = QgsGraph()

        vertex_1 = graph.addVertex(QgsPointXY(1, 2), metadata={"feature_id": 111})
        self.assertEqual(graph.vertexCount(), 1)
        self.assertEqual(graph.vertex(vertex_1).id(), vertex_1)
        self.assertEqual(graph.vertex(vertex_1).metadata(), {"feature_id": 111})

        graph = QgsGraph()
        vertex_2 = graph.addVertex(QgsPointXY(1, 2))
        vertex_3 = graph.addVertex(QgsPointXY(1, 2), metadata={"feature_id": 111})
        self.assertEqual(graph.vertex(vertex_2).metadata(), {})
        self.assertEqual(graph.vertex(vertex_3).metadata(), {"feature_id": 111})

    def test_graph_edges(self):
        graph = QgsGraph()

        self.assertEqual(len(graph), 0)
        self.assertTrue(bool(graph))
        with self.assertRaises(IndexError):
            graph.edge(0)

        vertex_1 = graph.addVertex(QgsPointXY(1, 2))
        vertex_2 = graph.addVertex(QgsPointXY(3, 4))
        vertex_3 = graph.addVertex(QgsPointXY(5, 6))

        edge_1 = graph.addEdge(vertex_1, vertex_2, [1, 2])
        self.assertEqual(graph.edgeCount(), 1)
        self.assertEqual(len(graph), 1)
        self.assertTrue(bool(graph))
        self.assertEqual(graph.edge(edge_1).id(), edge_1)
        self.assertEqual(graph.edge(edge_1).cost(0), 1)
        self.assertEqual(graph.edge(edge_1).cost(1), 2)
        self.assertEqual(graph.edge(edge_1).strategies(), [1, 2])
        self.assertEqual(graph.edge(edge_1).fromVertex(), vertex_1)
        self.assertEqual(graph.edge(edge_1).toVertex(), vertex_2)
        self.assertTrue(graph.edge(edge_1).geometry().isNull())

        with self.assertRaises(IndexError):
            graph.edge(-1)
        with self.assertRaises(IndexError):
            graph.edge(1)

        edge_2 = graph.addEdge(
            vertex_2, vertex_1, [1, 2], QgsGeometry.fromWkt("LineString(4 0, 10 4)")
        )
        self.assertEqual(graph.edgeCount(), 2)
        self.assertEqual(graph.edge(edge_1).id(), edge_1)
        self.assertEqual(graph.edge(edge_1).fromVertex(), vertex_1)
        self.assertEqual(graph.edge(edge_1).toVertex(), vertex_2)
        self.assertEqual(graph.edge(edge_2).id(), edge_2)
        self.assertEqual(graph.edge(edge_2).cost(0), 1)
        self.assertEqual(graph.edge(edge_2).cost(1), 2)
        self.assertEqual(graph.edge(edge_2).strategies(), [1, 2])
        self.assertEqual(graph.edge(edge_2).fromVertex(), vertex_2)
        self.assertEqual(graph.edge(edge_2).toVertex(), vertex_1)
        self.assertEqual(
            graph.edge(edge_2).geometry().asWkt(), "LineString (4 0, 10 4)"
        )

        with self.assertRaises(IndexError):
            graph.edge(2)

        # with geometry
        edge_3 = graph.addEdge(
            vertex_3, vertex_1, [11, 12], QgsGeometry.fromWkt("LineString(0 0, 10 0)")
        )
        self.assertEqual(graph.edgeCount(), 3)
        self.assertEqual(graph.edge(edge_1).id(), edge_1)
        self.assertEqual(graph.edge(edge_1).fromVertex(), vertex_1)
        self.assertEqual(graph.edge(edge_1).toVertex(), vertex_2)
        self.assertEqual(graph.edge(edge_2).id(), edge_2)
        self.assertEqual(graph.edge(edge_2).fromVertex(), vertex_2)
        self.assertEqual(graph.edge(edge_2).toVertex(), vertex_1)
        self.assertEqual(
            graph.edge(edge_2).geometry().asWkt(), "LineString (4 0, 10 4)"
        )
        self.assertEqual(graph.edge(edge_3).id(), edge_3)
        self.assertEqual(graph.edge(edge_3).cost(0), 11)
        self.assertEqual(graph.edge(edge_3).cost(1), 12)
        self.assertEqual(graph.edge(edge_3).strategies(), [11, 12])
        self.assertEqual(graph.edge(edge_3).fromVertex(), vertex_3)
        self.assertEqual(graph.edge(edge_3).toVertex(), vertex_1)
        self.assertEqual(
            graph.edge(edge_3).geometry().asWkt(), "LineString (0 0, 10 0)"
        )

        with self.assertRaises(IndexError):
            graph.edge(3)

    def test_remove_vertex(self):
        graph = QgsGraph()

        with self.assertRaises(IndexError):
            graph.removeVertex(0)
        with self.assertRaises(IndexError):
            graph.removeVertex(-1)

        v1 = graph.addVertex(QgsPointXY(1, 1))
        v2 = graph.addVertex(QgsPointXY(2, 2))
        v3 = graph.addVertex(QgsPointXY(3, 3))
        v4 = graph.addVertex(QgsPointXY(4, 4))
        edge_1 = graph.addEdge(v1, v2, [1])
        edge_2 = graph.addEdge(v2, v1, [1])
        edge_3 = graph.addEdge(v2, v3, [1])
        edge_4 = graph.addEdge(v2, v4, [1])
        edge_5 = graph.addEdge(v3, v4, [1])

        self.assertEqual(graph.vertexCount(), 4)
        self.assertEqual(graph.edgeCount(), 5)

        with self.assertRaises(IndexError):
            graph.removeVertex(5)

        # remove a vertex
        graph.removeVertex(v3)
        self.assertEqual(graph.vertexCount(), 3)
        with self.assertRaises(IndexError):
            graph.vertex(v3)
        self.assertEqual(graph.edgeCount(), 3)
        self.assertEqual(graph.edge(edge_1).fromVertex(), v1)
        self.assertEqual(graph.edge(edge_2).fromVertex(), v2)
        self.assertEqual(graph.edge(edge_4).fromVertex(), v2)

        # edges 3 and 5 must be removed
        with self.assertRaises(IndexError):
            graph.edge(edge_3)
        with self.assertRaises(IndexError):
            graph.edge(edge_5)

        with self.assertRaises(IndexError):
            graph.removeVertex(v3)

        # remove another vertex
        graph.removeVertex(v1)
        self.assertEqual(graph.vertexCount(), 2)
        with self.assertRaises(IndexError):
            graph.vertex(v1)
        self.assertEqual(graph.edgeCount(), 1)
        self.assertEqual(graph.edge(edge_4).fromVertex(), v2)
        with self.assertRaises(IndexError):
            graph.edge(edge_1)
        with self.assertRaises(IndexError):
            graph.edge(edge_2)
        with self.assertRaises(IndexError):
            graph.edge(edge_3)
        with self.assertRaises(IndexError):
            graph.edge(edge_5)

        with self.assertRaises(IndexError):
            graph.removeVertex(v1)

        # remove another vertex
        graph.removeVertex(v4)
        self.assertEqual(graph.vertexCount(), 1)
        with self.assertRaises(IndexError):
            graph.vertex(v4)
        self.assertEqual(graph.edgeCount(), 0)
        with self.assertRaises(IndexError):
            graph.edge(edge_1)
        with self.assertRaises(IndexError):
            graph.edge(edge_2)
        with self.assertRaises(IndexError):
            graph.edge(edge_3)
        with self.assertRaises(IndexError):
            graph.edge(edge_4)
        with self.assertRaises(IndexError):
            graph.edge(edge_5)

        with self.assertRaises(IndexError):
            graph.removeVertex(v4)

        # remove last vertex
        graph.removeVertex(v2)
        self.assertEqual(graph.vertexCount(), 0)
        self.assertEqual(graph.edgeCount(), 0)
        with self.assertRaises(IndexError):
            graph.vertex(v2)

        with self.assertRaises(IndexError):
            graph.removeVertex(v2)

    def test_remove_edge(self):
        graph = QgsGraph()

        with self.assertRaises(IndexError):
            graph.removeEdge(0)
        with self.assertRaises(IndexError):
            graph.removeEdge(-1)

        v1 = graph.addVertex(QgsPointXY(1, 1))
        v2 = graph.addVertex(QgsPointXY(2, 2))
        v3 = graph.addVertex(QgsPointXY(3, 3))
        v4 = graph.addVertex(QgsPointXY(4, 4))
        edge_1 = graph.addEdge(v1, v2, [1])
        edge_2 = graph.addEdge(v2, v1, [1])
        edge_3 = graph.addEdge(
            v2, v3, [1], QgsGeometry.fromWkt("LineString(0 0, 10 0)")
        )
        edge_4 = graph.addEdge(v2, v4, [1])
        edge_5 = graph.addEdge(v3, v4, [1])

        self.assertEqual(graph.vertexCount(), 4)
        self.assertEqual(graph.edgeCount(), 5)

        graph.removeEdge(edge_1)
        self.assertEqual(graph.vertexCount(), 4)
        self.assertEqual(graph.edgeCount(), 4)
        with self.assertRaises(IndexError):
            graph.edge(edge_1)

        # make sure vertices are updated accordingly
        self.assertEqual(graph.vertex(v1).incomingEdges(), [edge_2])
        self.assertFalse(graph.vertex(v1).outgoingEdges())
        self.assertFalse(graph.vertex(v2).incomingEdges())
        self.assertCountEqual(
            graph.vertex(v2).outgoingEdges(), [edge_2, edge_3, edge_4]
        )

        with self.assertRaises(IndexError):
            graph.removeEdge(edge_1)

        # remove another edge
        graph.removeEdge(edge_2)
        self.assertEqual(graph.vertexCount(), 3)
        self.assertEqual(graph.edgeCount(), 3)
        with self.assertRaises(IndexError):
            graph.edge(edge_2)

        # make sure vertices are updated accordingly
        # vertex 1 should be removed -- no incoming or outgoing edges remain
        with self.assertRaises(IndexError):
            graph.vertex(v1)
        self.assertFalse(graph.vertex(v2).incomingEdges())
        self.assertCountEqual(graph.vertex(v2).outgoingEdges(), [edge_3, edge_4])

        with self.assertRaises(IndexError):
            graph.removeEdge(edge_2)

        graph.removeEdge(edge_4)
        self.assertEqual(graph.vertexCount(), 3)
        self.assertEqual(graph.edgeCount(), 2)
        with self.assertRaises(IndexError):
            graph.edge(edge_4)
        self.assertFalse(graph.vertex(v2).incomingEdges())
        self.assertEqual(graph.vertex(v2).outgoingEdges(), [edge_3])
        self.assertEqual(graph.vertex(v4).incomingEdges(), [edge_5])
        self.assertFalse(graph.vertex(v4).outgoingEdges())

        with self.assertRaises(IndexError):
            graph.removeEdge(edge_4)

        graph.removeEdge(edge_3)
        self.assertEqual(graph.vertexCount(), 2)
        self.assertEqual(graph.edgeCount(), 1)
        with self.assertRaises(IndexError):
            graph.edge(edge_3)
        # v2 should be removed
        with self.assertRaises(IndexError):
            graph.vertex(v2)
        self.assertFalse(graph.vertex(v3).incomingEdges())
        self.assertEqual(graph.vertex(v3).outgoingEdges(), [edge_5])

        with self.assertRaises(IndexError):
            graph.removeEdge(edge_3)

        graph.removeEdge(edge_5)
        self.assertEqual(graph.vertexCount(), 0)
        self.assertEqual(graph.edgeCount(), 0)
        with self.assertRaises(IndexError):
            graph.edge(edge_5)
        with self.assertRaises(IndexError):
            graph.vertex(v3)
        with self.assertRaises(IndexError):
            graph.vertex(v4)

        with self.assertRaises(IndexError):
            graph.removeEdge(edge_5)

    def test_find_opposite_edge(self):
        graph = QgsGraph()

        with self.assertRaises(IndexError):
            graph.findOppositeEdge(0)
        with self.assertRaises(IndexError):
            graph.findOppositeEdge(-1)

        v1 = graph.addVertex(QgsPointXY(1, 1))
        v2 = graph.addVertex(QgsPointXY(2, 2))
        v3 = graph.addVertex(QgsPointXY(3, 3))
        v4 = graph.addVertex(QgsPointXY(4, 4))
        edge_1 = graph.addEdge(v1, v2, [1])
        edge_2 = graph.addEdge(v2, v1, [1])
        edge_3 = graph.addEdge(v2, v3, [1])
        edge_4 = graph.addEdge(v2, v4, [1])
        edge_5 = graph.addEdge(v3, v4, [1])

        self.assertEqual(graph.findOppositeEdge(edge_1), edge_2)
        self.assertEqual(graph.findOppositeEdge(edge_2), edge_1)
        self.assertEqual(graph.findOppositeEdge(edge_3), -1)
        self.assertEqual(graph.findOppositeEdge(edge_4), -1)
        self.assertEqual(graph.findOppositeEdge(edge_5), -1)

    def test_add_edge_after_removing(self):
        graph = QgsGraph()
        v1 = graph.addVertex(QgsPointXY(1, 1))
        v2 = graph.addVertex(QgsPointXY(2, 2))
        v3 = graph.addVertex(QgsPointXY(3, 3))

        self.assertEqual(graph.vertexCount(), 3)
        self.assertEqual(graph.edgeCount(), 0)

        edge_1 = graph.addEdge(v1, v2, [10])
        self.assertEqual(edge_1, 0)
        edge_2 = graph.addEdge(
            v2, v3, [20], QgsGeometry.fromWkt("LineString(0 0, 10 0)")
        )
        self.assertEqual(edge_2, 1)

        self.assertEqual(graph.vertexCount(), 3)
        self.assertEqual(graph.edgeCount(), 2)

        self.assertEqual(graph.vertex(v1).outgoingEdges(), [edge_1])
        self.assertEqual(graph.vertex(v2).outgoingEdges(), [edge_2])
        self.assertEqual(graph.vertex(v2).incomingEdges(), [edge_1])
        self.assertEqual(graph.vertex(v3).incomingEdges(), [edge_2])

        graph.removeEdge(edge_1)

        self.assertEqual(graph.vertexCount(), 2)
        self.assertEqual(graph.edgeCount(), 1)
        self.assertFalse(graph.hasVertex(v1))
        self.assertTrue(graph.hasVertex(v2))
        self.assertTrue(graph.hasVertex(v3))

        self.assertFalse(graph.hasEdge(edge_1))
        self.assertTrue(graph.hasEdge(edge_2))

        self.assertEqual(graph.vertex(v2).outgoingEdges(), [edge_2])
        self.assertEqual(graph.vertex(v3).outgoingEdges(), [])
        self.assertEqual(graph.vertex(v2).incomingEdges(), [])
        self.assertEqual(graph.vertex(v3).incomingEdges(), [edge_2])

        self.assertEqual(
            graph.edge(edge_2).geometry().asWkt(), "LineString (0 0, 10 0)"
        )

        v4 = graph.addVertex(QgsPointXY(1, 1))
        self.assertEqual(v4, 0)

        edge_3 = graph.addEdge(
            v4, v3, [30], QgsGeometry.fromWkt("LineString(0 0, 30 0)")
        )
        self.assertEqual(edge_3, 0)

        self.assertEqual(graph.vertexCount(), 3)
        self.assertEqual(graph.edgeCount(), 2)
        self.assertTrue(graph.hasVertex(v2))
        self.assertTrue(graph.hasVertex(v3))
        self.assertTrue(graph.hasVertex(v4))

        self.assertTrue(graph.hasEdge(edge_2))
        self.assertTrue(graph.hasEdge(edge_3))

        self.assertEqual(
            graph.edge(edge_2).geometry().asWkt(), "LineString (0 0, 10 0)"
        )
        self.assertEqual(
            graph.edge(edge_3).geometry().asWkt(), "LineString (0 0, 30 0)"
        )

        self.assertEqual(graph.vertex(v2).outgoingEdges(), [edge_2])
        self.assertEqual(graph.vertex(v3).outgoingEdges(), [])
        self.assertEqual(graph.vertex(v4).outgoingEdges(), [edge_3])

        self.assertEqual(graph.vertex(v2).incomingEdges(), [])
        self.assertEqual(graph.vertex(v3).incomingEdges(), [edge_2, edge_3])
        self.assertEqual(graph.vertex(v4).incomingEdges(), [])

    def test_remove_vertex_edges(self):
        graph = QgsGraph()
        v1 = graph.addVertex(QgsPointXY(1, 1))
        v2 = graph.addVertex(QgsPointXY(2, 2))
        v3 = graph.addVertex(QgsPointXY(3, 3))

        edge_1 = graph.addEdge(v1, v2, [1])
        edge_2 = graph.addEdge(v2, v1, [1])
        edge_3 = graph.addEdge(v2, v3, [1])

        self.assertEqual(graph.vertexCount(), 3)
        self.assertEqual(graph.edgeCount(), 3)

        self.assertEqual(graph.vertex(v1).outgoingEdges(), [edge_1])
        self.assertEqual(graph.vertex(v2).outgoingEdges(), [edge_2, edge_3])
        self.assertEqual(graph.vertex(v3).outgoingEdges(), [])
        self.assertEqual(graph.vertex(v1).incomingEdges(), [edge_2])
        self.assertEqual(graph.vertex(v2).incomingEdges(), [edge_1])
        self.assertEqual(graph.vertex(v3).incomingEdges(), [edge_3])

        graph.removeVertex(v2)

        self.assertEqual(graph.vertexCount(), 2)
        self.assertEqual(graph.edgeCount(), 0)
        self.assertTrue(graph.hasVertex(v1))
        self.assertFalse(graph.hasVertex(v2))
        self.assertTrue(graph.hasVertex(v3))

        self.assertEqual(graph.vertex(v1).outgoingEdges(), [])
        self.assertEqual(graph.vertex(v3).outgoingEdges(), [])
        self.assertEqual(graph.vertex(v1).incomingEdges(), [])
        self.assertEqual(graph.vertex(v3).incomingEdges(), [])

    def test_find_vertex_after_remove(self):
        graph = QgsGraph()
        v1 = graph.addVertex(QgsPointXY(1, 1))
        v2 = graph.addVertex(QgsPointXY(2, 2))
        v3 = graph.addVertex(QgsPointXY(3, 3))

        self.assertEqual(graph.findVertex(QgsPointXY(1, 1)), v1)
        self.assertEqual(graph.findVertex(QgsPointXY(2, 2)), v2)
        self.assertEqual(graph.findVertex(QgsPointXY(3, 3)), v3)

        graph.removeVertex(v1)

        self.assertEqual(graph.findVertex(QgsPointXY(1, 1)), -1)
        self.assertEqual(graph.findVertex(QgsPointXY(2, 2)), v2)
        self.assertEqual(graph.findVertex(QgsPointXY(3, 3)), v3)

    def test_split_edge_one_way(self):
        graph = QgsGraph()
        v1 = graph.addVertex(QgsPointXY(0, 0))
        v2 = graph.addVertex(QgsPointXY(10, 0))

        e1 = graph.addEdge(v1, v2, [100.0, 20.0])

        # invalid edge
        self.assertFalse(graph.splitEdge(999, 0.5)[0])

        res, v3, e2, e3 = graph.splitEdge(e1, 0.25)
        self.assertTrue(res)
        self.assertEqual(v3, 2)
        self.assertEqual(e2, 0)
        self.assertEqual(e3, 1)
        self.assertEqual(graph.vertex(v3).point(), QgsPointXY(2.5, 0))
        self.assertEqual(graph.findVertex(QgsPointXY(2.5, 0)), v3)

        # original edge should be removed
        self.assertEqual(graph.vertexCount(), 3)
        self.assertEqual(graph.edgeCount(), 2)
        self.assertTrue(graph.hasEdge(e2))
        self.assertTrue(graph.hasEdge(e3))

        self.assertTrue(graph.hasVertex(v1))
        self.assertTrue(graph.hasVertex(v2))
        self.assertTrue(graph.hasVertex(v3))

        self.assertEqual(graph.edge(e2).fromVertex(), v1)
        self.assertEqual(graph.edge(e2).toVertex(), v3)
        self.assertEqual(graph.edge(e2).strategies(), [25.0, 5.0])

        self.assertEqual(graph.edge(e3).fromVertex(), v3)
        self.assertEqual(graph.edge(e3).toVertex(), v2)
        self.assertEqual(graph.edge(e3).strategies(), [75.0, 15.0])

        self.assertEqual(graph.vertex(v1).outgoingEdges(), [e2])
        self.assertEqual(graph.vertex(v3).incomingEdges(), [e2])
        self.assertEqual(graph.vertex(v3).outgoingEdges(), [e3])
        self.assertEqual(graph.vertex(v2).incomingEdges(), [e3])

        # test geometry splitting logic
        v4 = graph.addVertex(QgsPointXY(20, 0))
        v5 = graph.addVertex(QgsPointXY(30, 10))
        e4 = graph.addEdge(
            v4, v5, [200.0, 40.0], QgsGeometry.fromWkt("LineString(20 0, 30 0, 30 10)")
        )

        res, v6, e5, e6 = graph.splitEdge(e4, 0.75)
        self.assertTrue(res)
        self.assertEqual(graph.vertex(v6).point(), QgsPointXY(30, 5))
        self.assertEqual(graph.edge(e5).fromVertex(), v4)
        self.assertEqual(graph.edge(e5).toVertex(), v6)
        self.assertEqual(graph.edge(e5).strategies(), [150.0, 30.0])
        self.assertEqual(
            graph.edge(e5).geometry().asWkt(), "LineString (20 0, 30 0, 30 5)"
        )

        self.assertEqual(graph.edge(e6).fromVertex(), v6)
        self.assertEqual(graph.edge(e6).toVertex(), v5)
        self.assertEqual(graph.edge(e6).strategies(), [50.0, 10.0])
        self.assertEqual(graph.edge(e6).geometry().asWkt(), "LineString (30 5, 30 10)")

        # with curved geometry edges
        v7 = graph.addVertex(QgsPointXY(0, 10))
        v8 = graph.addVertex(QgsPointXY(10, 10))
        e7 = graph.addEdge(
            v7,
            v8,
            [100.0],
            QgsGeometry.fromWkt("CircularString(0 10, 5 15, 10 10)"),
        )
        res, v9, e8, e9 = graph.splitEdge(e7, 0.5)
        self.assertTrue(res)
        self.assertAlmostEqual(graph.vertex(v9).point().x(), 5.0, places=5)
        self.assertAlmostEqual(graph.vertex(v9).point().y(), 15.0, places=5)
        self.assertEqual(
            graph.edge(e8).geometry().asWkt(2),
            "CircularString (0 10, 1.46 13.54, 5 15)",
        )
        self.assertEqual(
            graph.edge(e9).geometry().asWkt(2),
            "CircularString (5 15, 8.54 13.54, 10 10)",
        )

    def test_split_edge_with_opposite(self):
        graph = QgsGraph()
        v1 = graph.addVertex(QgsPointXY(0, 0))
        v2 = graph.addVertex(QgsPointXY(10, 0))

        forward_edge = graph.addEdge(v1, v2, [100.0, 20.0])
        opposite_edge = graph.addEdge(v2, v1, [200.0, 40.0])
        self.assertEqual(graph.edgeCount(), 2)
        self.assertEqual(forward_edge, 0)
        self.assertEqual(opposite_edge, 1)

        self.assertTrue(graph.hasEdge(forward_edge))
        self.assertTrue(graph.hasEdge(opposite_edge))

        res, v3, e1, e2 = graph.splitEdge(forward_edge, 0.25, splitOpposite=True)
        self.assertTrue(res)
        self.assertEqual(v3, 2)
        self.assertEqual(e1, 0)
        self.assertEqual(e2, 2)
        opposite_to_e2 = graph.findOppositeEdge(e2)
        opposite_to_e1 = graph.findOppositeEdge(e1)
        self.assertEqual(opposite_to_e2, 1)
        self.assertEqual(opposite_to_e1, 3)

        self.assertEqual(graph.vertexCount(), 3)
        self.assertEqual(graph.edgeCount(), 4)
        self.assertEqual(graph.vertex(v3).point(), QgsPointXY(2.5, 0))
        self.assertTrue(graph.hasEdge(e1))
        self.assertTrue(graph.hasEdge(e2))
        self.assertTrue(graph.hasEdge(opposite_to_e2))
        self.assertTrue(graph.hasEdge(opposite_to_e1))

        self.assertEqual(graph.edge(opposite_to_e2).fromVertex(), v2)
        self.assertEqual(graph.edge(opposite_to_e2).toVertex(), v3)
        self.assertEqual(graph.edge(opposite_to_e2).strategies(), [150.0, 30.0])

        self.assertEqual(graph.edge(opposite_to_e1).fromVertex(), v3)
        self.assertEqual(graph.edge(opposite_to_e1).toVertex(), v1)
        self.assertEqual(graph.edge(opposite_to_e1).strategies(), [50.0, 10.0])

        # with geometries
        v4 = graph.addVertex(QgsPointXY(20, 0))
        v5 = graph.addVertex(QgsPointXY(30, 10))
        e3 = graph.addEdge(
            v4, v5, [100.0, 20.0], QgsGeometry.fromWkt("LineString(20 0, 30 0, 30 10)")
        )
        graph.addEdge(
            v5, v4, [200.0, 40.0], QgsGeometry.fromWkt("LineString(30 10, 30 0, 20 0)")
        )

        res, v6, e_fwd_1, e_fwd_2 = graph.splitEdge(e3, 0.25, splitOpposite=True)
        self.assertTrue(res)
        self.assertEqual(graph.vertex(v6).point(), QgsPointXY(25, 0))

        e_opp_1 = graph.findOppositeEdge(e_fwd_2)
        e_opp_2 = graph.findOppositeEdge(e_fwd_1)

        self.assertEqual(
            graph.edge(e_fwd_1).geometry().asWkt(), "LineString (20 0, 25 0)"
        )
        self.assertEqual(
            graph.edge(e_fwd_2).geometry().asWkt(), "LineString (25 0, 30 0, 30 10)"
        )
        self.assertEqual(
            graph.edge(e_opp_1).geometry().asWkt(), "LineString (30 10, 30 0, 25 0)"
        )
        self.assertEqual(
            graph.edge(e_opp_2).geometry().asWkt(), "LineString (25 0, 20 0)"
        )


if __name__ == "__main__":
    unittest.main()
