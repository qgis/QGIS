# The following has been generated automatically from src/core/graph/qgsgraphanalyzer.h
# monkey patching scoped based enum
QgsGraphAnalyzer.BalanceMode.Count.__doc__ = "Balance the number of vertices assigned to each color"
QgsGraphAnalyzer.BalanceMode.Cost.__doc__ = "Balance the sum of vertex costs assigned to each color"
QgsGraphAnalyzer.BalanceMode.Distance.__doc__ = "Maximize distance between vertex points with the same color"
QgsGraphAnalyzer.BalanceMode.__doc__ = """Methods for balancing vertex color assignment.

.. versionadded:: 4.6

* ``Count``: Balance the number of vertices assigned to each color
* ``Cost``: Balance the sum of vertex costs assigned to each color
* ``Distance``: Maximize distance between vertex points with the same color

"""
# --
try:
    QgsGraphAnalyzer.dijkstra = staticmethod(QgsGraphAnalyzer.dijkstra)
    QgsGraphAnalyzer.constructPathGeometry = staticmethod(QgsGraphAnalyzer.constructPathGeometry)
    QgsGraphAnalyzer.shortestTree = staticmethod(QgsGraphAnalyzer.shortestTree)
    QgsGraphAnalyzer.assignVertexColors = staticmethod(QgsGraphAnalyzer.assignVertexColors)
    QgsGraphAnalyzer.__group__ = ['graph']
except (NameError, AttributeError):
    pass
