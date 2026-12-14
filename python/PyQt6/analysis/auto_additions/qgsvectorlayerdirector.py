# The following has been generated automatically from src/analysis/network/qgsvectorlayerdirector.h
try:
    QgsVectorLayerDirector.DirectorParameters.__attribute_docs__ = {'directionFieldId': 'Index for the field containing direction values', 'forwardDirectionValue': 'String representing a line which can be traversed in the forward direction only.\n\n.. seealso:: :py:func:`directionFieldId`\n\n.. seealso:: :py:func:`defaultDirection`', 'reverseDirectionValue': 'String representing a line which can be traversed in the reverse direction only.\n\n.. seealso:: :py:func:`directionFieldId`\n\n.. seealso:: :py:func:`defaultDirection`', 'bothDirectionsValue': 'String representing a line which can be traversed in both directions.\n\n.. seealso:: :py:func:`directionFieldId`\n\n.. seealso:: :py:func:`defaultDirection`', 'defaultDirection': 'Default direction which lines can be traversed in.', 'flags': 'Graph director flags.'}
    QgsVectorLayerDirector.DirectorParameters.__annotations__ = {'directionFieldId': int, 'forwardDirectionValue': str, 'reverseDirectionValue': str, 'bothDirectionsValue': str, 'defaultDirection': 'Qgis.NetworkEdgeDirection', 'flags': 'Qgis.GraphDirectorFlags'}
    QgsVectorLayerDirector.DirectorParameters.__group__ = ['network']
except (NameError, AttributeError):
    pass
try:
    QgsVectorLayerDirector.__overridden_methods__ = ['makeGraph', 'name']
    QgsVectorLayerDirector.__group__ = ['network']
except (NameError, AttributeError):
    pass
