############################################################
# sources

BISON_TARGET(QgsExpressionParser   qgsexpressionparser.yy   ${CMAKE_CURRENT_BINARY_DIR}/qgsexpressionparser.cpp COMPILE_FLAGS "-p exp_")
FLEX_TARGET(QgsExpressionLexer qgsexpressionlexer.ll ${CMAKE_CURRENT_BINARY_DIR}/qgsexpressionlexer.cpp)
ADD_FLEX_BISON_DEPENDENCY(QgsExpressionLexer QgsExpressionParser)
BISON_TARGET(QgsSqlStatementParser qgssqlstatementparser.yy ${CMAKE_CURRENT_BINARY_DIR}/qgssqlstatementparser.cpp  COMPILE_FLAGS "-p sqlstatement_")
FLEX_TARGET(QgsSqlStatementLexer qgssqlstatementlexer.ll ${CMAKE_CURRENT_BINARY_DIR}/qgssqlstatementlexer.cpp)
ADD_FLEX_BISON_DEPENDENCY(QgsSqlStatementLexer QgsSqlStatementParser)
BISON_TARGET(QgsMeshCalcParser mesh/qgsmeshcalcparser.yy ${CMAKE_CURRENT_BINARY_DIR}/qgsmeshcalcparser.cpp COMPILE_FLAGS "-p mesh_")
FLEX_TARGET(QgsMeshCalcLexer mesh/qgsmeshcalclexer.ll ${CMAKE_CURRENT_BINARY_DIR}/qgsmeshcalclexer.cpp)
ADD_FLEX_BISON_DEPENDENCY(QgsMeshCalcLexer QgsMeshCalcParser)
BISON_TARGET(QgsEsriArcadeParser providers/arcgis/qgsesriarcadescriptparser.yy ${CMAKE_CURRENT_BINARY_DIR}/qgsesriarcadeparser.cpp COMPILE_FLAGS "-p arcade_")
FLEX_TARGET(QgsEsriArcadeLexer providers/arcgis/qgsesriarcadescriptlexer.ll ${CMAKE_CURRENT_BINARY_DIR}/qgsesriarcadelexer.cpp)
ADD_FLEX_BISON_DEPENDENCY(QgsEsriArcadeLexer QgsEsriArcadeParser)

BISON_TARGET(QgsVbScriptParser providers/arcgis/qgsvbscriptparser.yy ${CMAKE_CURRENT_BINARY_DIR}/qgsvbscriptparser.cpp COMPILE_FLAGS "-p vbscript_")
FLEX_TARGET(QgsVbScriptLexer providers/arcgis/qgsvbscriptlexer.ll ${CMAKE_CURRENT_BINARY_DIR}/qgsvbscriptlexer.cpp)
ADD_FLEX_BISON_DEPENDENCY(QgsVbScriptLexer QgsVbScriptParser)

# LAZPerf-priority
if(WITH_INTERNAL_LAZPERF)
  include_directories(BEFORE SYSTEM ${CMAKE_SOURCE_DIR}/external/lazperf)
endif()

if (WITH_PDF4QT)
  SET(PDF4QT_BUILD_ONLY_CORE_LIBRARY TRUE)
  SET(PDF4QT_ENABLE_OPENGL FALSE)
  SUBDIRS(${CMAKE_SOURCE_DIR}/external/PDF4QT)
endif()

set(QGIS_CORE_SRCS
  ${CMAKE_SOURCE_DIR}/external/kdbush/include/kdbush.hpp

  ${CMAKE_SOURCE_DIR}/external/freespa/freespa.c

  ${CMAKE_SOURCE_DIR}/external/nanoarrow/src/nanoarrow.c
  ${CMAKE_SOURCE_DIR}/external/nmea/context.c
  ${CMAKE_SOURCE_DIR}/external/nmea/gmath.c
  ${CMAKE_SOURCE_DIR}/external/nmea/info.c
  ${CMAKE_SOURCE_DIR}/external/nmea/parse.c
  ${CMAKE_SOURCE_DIR}/external/nmea/sentence.c
  ${CMAKE_SOURCE_DIR}/external/nmea/time.c
  ${CMAKE_SOURCE_DIR}/external/nmea/tok.c

  ${FLEX_QgsExpressionLexer_OUTPUTS}
  ${BISON_QgsExpressionParser_OUTPUTS}
  ${FLEX_QgsSqlStatementLexer_OUTPUTS}
  ${BISON_QgsSqlStatementParser_OUTPUTS}
  ${FLEX_QgsMeshCalcLexer_OUTPUTS}
  ${BISON_QgsMeshCalcParser_OUTPUTS}
  ${FLEX_QgsEsriArcadeLexer_OUTPUTS}
  ${BISON_QgsEsriArcadeParser_OUTPUTS}
  ${FLEX_QgsVbScriptLexer_OUTPUTS}
  ${BISON_QgsVbScriptParser_OUTPUTS}

  actions/qgsaction.cpp
  actions/qgsactionscope.cpp
  actions/qgsactionscoperegistry.cpp
  actions/qgsactionmanager.cpp

  callouts/qgscallout.cpp
  callouts/qgscalloutsregistry.cpp

  classification/qgsclassificationmethodregistry.cpp
  classification/qgsclassificationmethod.cpp
  classification/qgsclassificationcustom.cpp
  classification/qgsclassificationequalinterval.cpp
  classification/qgsclassificationfixedinterval.cpp
  classification/qgsclassificationprettybreaks.cpp
  classification/qgsclassificationquantile.cpp
  classification/qgsclassificationjenks.cpp
  classification/qgsclassificationstandarddeviation.cpp
  classification/qgsclassificationlogarithmic.cpp

  elevation/qgsabstractprofilegenerator.cpp
  elevation/qgsabstractprofilesurfacegenerator.cpp
  elevation/qgsabstractprofilesource.cpp
  elevation/qgselevationprofile.cpp
  elevation/qgselevationprofilemanager.cpp
  elevation/qgselevationprofilemanagermodel.cpp
  elevation/qgsprofileexporter.cpp
  elevation/qgsprofilerenderer.cpp
  elevation/qgsprofilerequest.cpp
  elevation/qgsprofilesnapping.cpp
  elevation/qgsprofilesourceregistry.cpp
  elevation/qgsterrainprovider.cpp

  geocoding/qgsabstractgeocoderlocatorfilter.cpp
  geocoding/qgsgeocoder.cpp
  geocoding/qgsgeocodercontext.cpp
  geocoding/qgsgeocoderresult.cpp
  geocoding/qgsnominatimgeocoder.cpp
  geocoding/qgsgooglemapsgeocoder.cpp

  gps/qgsbabelformat.cpp
  gps/qgsbabelformatregistry.cpp
  gps/qgsbabelgpsdevice.cpp
  gps/qgsgpsconnection.cpp
  gps/qgsgpsconnectionregistry.cpp
  gps/qgsgpsdconnection.cpp
  gps/qgsgpsdetector.cpp
  gps/qgsgpsinformation.cpp
  gps/qgsgpslogger.cpp
  gps/qgsnmeaconnection.cpp
  gps/qgssatelliteinformation.cpp
  gps/qgsvectorlayergpslogger.cpp

  multimedia/qgsvideoexporter.cpp

  plot/qgsbarchartplot.cpp
  plot/qgslinechartplot.cpp
  plot/qgspiechartplot.cpp
  plot/qgsplotregistry.cpp
  plot/qgsplot.cpp
  plot/qgsvectorlayerplotdatagatherer.cpp

  symbology/qgs25drenderer.cpp
  symbology/qgsarrowsymbollayer.cpp
  symbology/qgscategorizedsymbolrenderer.cpp
  symbology/qgscolorbrewerpalette.cpp
  symbology/qgscombinedstylemodel.cpp
  symbology/qgscptcityarchive.cpp
  symbology/qgsellipsesymbollayer.cpp
  symbology/qgsembeddedsymbolrenderer.cpp
  symbology/qgsfeaturerenderergenerator.cpp
  symbology/qgsfillsymbol.cpp
  symbology/qgsfillsymbollayer.cpp
  symbology/qgsgeometrygeneratorsymbollayer.cpp
  symbology/qgsgraduatedsymbolrenderer.cpp
  symbology/qgsheatmaprenderer.cpp
  symbology/qgsinterpolatedlinerenderer.cpp
  symbology/qgsinvertedpolygonrenderer.cpp
  symbology/qgslegendsymbolitem.cpp
  symbology/qgslinearreferencingsymbollayer.cpp
  symbology/qgslinesymbol.cpp
  symbology/qgslinesymbollayer.cpp
  symbology/qgsmapinfosymbolconverter.cpp
  symbology/qgsmarkersymbol.cpp
  symbology/qgsmarkersymbollayer.cpp
  symbology/qgsmasksymbollayer.cpp
  symbology/qgsmergedfeaturerenderer.cpp
  symbology/qgsnullsymbolrenderer.cpp
  symbology/qgspainterswapper.cpp
  symbology/qgspointclusterrenderer.cpp
  symbology/qgspointdisplacementrenderer.cpp
  symbology/qgspointdistancerenderer.cpp
  symbology/qgsrenderer.cpp
  symbology/qgsrendererrange.cpp
  symbology/qgsrendererregistry.cpp
  symbology/qgsrulebasedrenderer.cpp
  symbology/qgsselectivemaskingsource.cpp
  symbology/qgsselectivemaskingsourceset.cpp
  symbology/qgssinglesymbolrenderer.cpp
  symbology/qgsstyle.cpp
  symbology/qgsstylemodel.cpp
  symbology/qgssvgcache.cpp
  symbology/qgssymbollayer.cpp
  symbology/qgssymbollayerreference.cpp
  symbology/qgssymbollayerregistry.cpp
  symbology/qgssymbollayerutils.cpp
  symbology/qgssymbol.cpp
  symbology/qgssymbolrendercontext.cpp
  symbology/qgsvectorfieldsymbollayer.cpp
  symbology/converters/qgssymbolconverter.cpp
  symbology/converters/qgssymbolconverteresrirest.cpp
  symbology/converters/qgssymbolconvertermapboxgl.cpp
  symbology/converters/qgssymbolconverterogrstyle.cpp
  symbology/converters/qgssymbolconverterqml.cpp
  symbology/converters/qgssymbolconverterregistry.cpp
  symbology/converters/qgssymbolconvertersld.cpp

  simplify/effectivearea.cpp

  diagram/qgsdiagram.cpp
  diagram/qgshistogramdiagram.cpp
  diagram/qgspiediagram.cpp
  diagram/qgsstackedbardiagram.cpp
  diagram/qgsstackeddiagram.cpp
  diagram/qgstextdiagram.cpp

  editform/qgseditformconfig.cpp
  editform/qgsattributeeditoraction.cpp
  editform/qgsattributeeditorelement.cpp
  editform/qgsattributeeditorcontainer.cpp
  editform/qgsattributeeditorfield.cpp
  editform/qgsattributeeditorrelation.cpp
  editform/qgsattributeeditorhtmlelement.cpp
  editform/qgsattributeeditortextelement.cpp
  editform/qgsattributeeditorqmlelement.cpp
  editform/qgsattributeeditorspacerelement.cpp

  effects/qgsblureffect.cpp
  effects/qgscoloreffect.cpp
  effects/qgseffectstack.cpp
  effects/qgsgloweffect.cpp
  effects/qgsimageoperation.cpp
  effects/qgspainteffect.cpp
  effects/qgspainteffectregistry.cpp
  effects/qgsshadoweffect.cpp
  effects/qgstransformeffect.cpp

  externalstorage/qgsexternalstorage.cpp
  externalstorage/qgsexternalstorageregistry.cpp
  externalstorage/qgssimplecopyexternalstorage.cpp
  externalstorage/qgshttpexternalstorage.cpp

  graph/qgsgraph.cpp
  graph/qgsgraphanalyzer.cpp
  graph/qgsgraphedge.cpp
  graph/qgsgraphvertex.cpp

  layertree/qgscolorramplegendnode.cpp
  layertree/qgscolorramplegendnodesettings.cpp
  layertree/qgslayertreefiltersettings.cpp
  layertree/qgslayertreecustomnode.cpp
  layertree/qgslayertreegroup.cpp
  layertree/qgslayertreelayer.cpp
  layertree/qgslayertreemodel.cpp
  layertree/qgslayertreemodellegendnode.cpp
  layertree/qgslayertreenode.cpp
  layertree/qgslayertreeregistrybridge.cpp
  layertree/qgslayertreefilterproxymodel.cpp
  layertree/qgslayertreeutils.cpp
  layertree/qgslayertree.cpp
  layertree/qgslegendpatchshape.cpp

  metadata/qgsabstractmetadatabase.cpp
  metadata/qgslayermetadata.cpp
  metadata/qgslayermetadatavalidator.cpp
  metadata/qgslayermetadataformatter.cpp
  metadata/qgsmetadatautils.cpp
  metadata/qgsprojectmetadata.cpp
  metadata/qgsabstractlayermetadataprovider.cpp
  metadata/qgslayermetadataproviderregistry.cpp

  numericformats/qgsbasicnumericformat.cpp
  numericformats/qgsbearingnumericformat.cpp
  numericformats/qgscoordinatenumericformat.cpp
  numericformats/qgscurrencynumericformat.cpp
  numericformats/qgsexpressionbasednumericformat.cpp
  numericformats/qgsfallbacknumericformat.cpp
  numericformats/qgsfractionnumericformat.cpp
  numericformats/qgsnumericformat.cpp
  numericformats/qgsnumericformatregistry.cpp
  numericformats/qgspercentagenumericformat.cpp
  numericformats/qgsscientificnumericformat.cpp

  annotations/qgsannotation.cpp
  annotations/qgsannotationitem.cpp
  annotations/qgsannotationitemeditoperation.cpp
  annotations/qgsannotationitemregistry.cpp
  annotations/qgsannotationlayer.cpp
  annotations/qgsannotationlayerrenderer.cpp
  annotations/qgsannotationlineitem.cpp
  annotations/qgsannotationlinetextitem.cpp
  annotations/qgsannotationmarkeritem.cpp
  annotations/qgsannotationmanager.cpp
  annotations/qgsannotationpictureitem.cpp
  annotations/qgsannotationpointtextitem.cpp
  annotations/qgsannotationpolygonitem.cpp
  annotations/qgsannotationrectangletextitem.cpp
  annotations/qgsannotationrectitem.cpp
  annotations/qgshtmlannotation.cpp
  annotations/qgsrenderedannotationitemdetails.cpp
  annotations/qgssvgannotation.cpp
  annotations/qgstextannotation.cpp

  expression/qgsexpression.cpp
  expression/qgsexpressioncontextutils.cpp
  expression/qgsexpressionnode.cpp
  expression/qgsexpressionnodeimpl.cpp
  expression/qgsexpressionfunction.cpp
  expression/qgsexpressionutils.cpp

  locator/qgslocator.cpp
  locator/qgslocatorfilter.cpp
  locator/qgslocatormodel.cpp
  locator/qgslocatormodelbridge.cpp

  network/qgsblockingnetworkrequest.cpp
  network/qgsfiledownloader.cpp
  network/qgsfileuploader.cpp
  network/qgsnetworkaccessmanager.cpp
  network/qgsnetworkdiskcache.cpp
  network/qgsnetworkcontentfetcher.cpp
  network/qgsnetworkcontentfetcherregistry.cpp
  network/qgsnetworkcontentfetchertask.cpp
  network/qgsnetworkreply.cpp
  network/qgsnetworkreplyparser.cpp
  network/qgsnewsfeedmodel.cpp
  network/qgsnewsfeedparser.cpp
  network/qgshttpheaders.cpp
  network/qgsrangerequestcache.cpp

  painting/qgsgeometrypaintdevice.cpp
  painting/qgsmaskpaintdevice.cpp
  painting/qgsnullpainterdevice.cpp
  painting/qgspaintenginehack.cpp
  painting/qgspainting.cpp
  painting/qgspicture.cpp

  pdf/qgspdfrenderer.cpp

  processing/qgsprocessing.cpp
  processing/qgsprocessingalgorithm.cpp
  processing/qgsprocessingalgrunnertask.cpp
  processing/qgsprocessingbatch.cpp
  processing/qgsprocessingcontext.cpp
  processing/qgsprocessingdefaultstyleregistry.cpp
  processing/qgsprocessingfeedback.cpp
  processing/qgsprocessingoutputs.cpp
  processing/qgsprocessingmodelprovider.cpp
  processing/qgsprocessingparameteraggregate.cpp
  processing/qgsprocessingparameterdxflayers.cpp
  processing/qgsprocessingparameterfieldmap.cpp
  processing/qgsprocessingparameterheatmappixelsize.cpp
  processing/qgsprocessingparameterinterpolationpixelsize.cpp
  processing/qgsprocessingparameterinterpolationsource.cpp
  processing/qgsprocessingparametermeshdataset.cpp
  processing/qgsprocessingparameters.cpp
  processing/qgsprocessingparameterreliefcolors.cpp
  processing/qgsprocessingparametertininputlayers.cpp
  processing/qgsprocessingparametertype.cpp
  processing/qgsprocessingparametertileextentmaxzoomlist.cpp
  processing/qgsprocessingparametervectortilewriterlayers.cpp
  processing/qgsprocessingparameteralignrasterlayers.cpp
  processing/qgsprocessingpostprocessor.cpp
  processing/qgsprocessingprojectmodelprovider.cpp
  processing/qgsprocessingprovider.cpp
  processing/qgsprocessingregistry.cpp
  processing/qgsprocessingutils.cpp
  processing/models/qgsprocessingmodelalgorithm.cpp
  processing/models/qgsprocessingmodelchildalgorithm.cpp
  processing/models/qgsprocessingmodelchildparametersource.cpp
  processing/models/qgsprocessingmodelcomment.cpp
  processing/models/qgsprocessingmodelcomponent.cpp
  processing/models/qgsprocessingmodelfeedback.cpp
  processing/models/qgsprocessingmodelgroupbox.cpp
  processing/models/qgsprocessingmodelconfig.cpp
  processing/models/qgsprocessingmodelparameter.cpp
  processing/models/qgsprocessingmodeloutput.cpp
  processing/models/qgsprocessingmodelresult.cpp

  providers/qgsabstractproviderconnection.cpp
  providers/qgsabstractdatabaseproviderconnection.cpp
  providers/qgsdataprovider.cpp
  providers/qgsprovidermetadata.cpp
  providers/qgsproviderregistry.cpp
  providers/qgsprovidersqlquerybuilder.cpp
  providers/qgsprovidersublayerdetails.cpp
  providers/qgsprovidersublayermodel.cpp
  providers/qgsprovidersublayertask.cpp
  providers/qgsproviderutils.cpp
  providers/qgsrunnableprovidercreator.cpp

  providers/arcgis/qgsarcgisportalutils.cpp
  providers/arcgis/qgsarcgisrestquery.cpp
  providers/arcgis/qgsarcgisrestutils.cpp
  providers/arcgis/qgsesriarcadeconverter.cpp
  providers/arcgis/qgsesriarcadescript.cpp
  providers/arcgis/qgsvbscript.cpp

  providers/gdal/qgsgdalcloudconnection.cpp
  providers/gdal/qgsgdalclouddataitems.cpp
  providers/gdal/qgsgdalproviderbase.cpp
  providers/gdal/qgsgdalprovider.cpp

  providers/memory/qgsmemoryfeatureiterator.cpp
  providers/memory/qgsmemoryprovider.cpp
  providers/memory/qgsmemoryproviderutils.cpp

  providers/meshmemory/qgsmeshmemorydataprovider.cpp

  providers/ogr/qgsogrlayermetadataprovider.cpp
  providers/ogr/qgsogrprovider.cpp
  providers/ogr/qgsogrprovidermetadata.cpp
  providers/ogr/qgsogrproviderutils.cpp
  providers/ogr/qgsogrfeatureiterator.cpp
  providers/ogr/qgsogrconnpool.cpp
  providers/ogr/qgsogrexpressioncompiler.cpp
  providers/ogr/qgsgeopackagedataitems.cpp
  providers/ogr/qgsgeopackageproviderconnection.cpp
  providers/ogr/qgsgeopackagerasterwriter.cpp
  providers/ogr/qgsgeopackagerasterwritertask.cpp
  providers/ogr/qgsgeopackageprojectstorage.cpp
  providers/ogr/qgsogrdbconnection.cpp
  providers/ogr/qgsogrproviderconnection.cpp
  providers/ogr/qgsogrtransaction.cpp

  providers/sensorthings/qgssensorthingsconnection.cpp
  providers/sensorthings/qgssensorthingsdataitems.cpp
  providers/sensorthings/qgssensorthingsfeatureiterator.cpp
  providers/sensorthings/qgssensorthingsprovider.cpp
  providers/sensorthings/qgssensorthingsshareddata.cpp
  providers/sensorthings/qgssensorthingsutils.cpp

  scalebar/qgsdoubleboxscalebarrenderer.cpp
  scalebar/qgshollowscalebarrenderer.cpp
  scalebar/qgsnumericscalebarrenderer.cpp
  scalebar/qgsscalebarrenderer.cpp
  scalebar/qgsscalebarrendererregistry.cpp
  scalebar/qgsscalebarsettings.cpp
  scalebar/qgssingleboxscalebarrenderer.cpp
  scalebar/qgssteppedlinescalebarrenderer.cpp
  scalebar/qgsticksscalebarrenderer.cpp

  stac/qgsstacasset.cpp
  stac/qgsstaccatalog.cpp
  stac/qgsstaccollection.cpp
  stac/qgsstaccollectionlist.cpp
  stac/qgsstacconnection.cpp
  stac/qgsstaccontroller.cpp
  stac/qgsstacdataitems.cpp
  stac/qgsstacextent.cpp
  stac/qgsstacitemcollection.cpp
  stac/qgsstacitem.cpp
  stac/qgsstaclink.cpp
  stac/qgsstacobject.cpp
  stac/qgsstacparser.cpp
  stac/qgsstacprovider.cpp

  textrenderer/qgsfontmanager.cpp
  textrenderer/qgstextbackgroundsettings.cpp
  textrenderer/qgstextblock.cpp
  textrenderer/qgstextblockformat.cpp
  textrenderer/qgstextbuffersettings.cpp
  textrenderer/qgstextcharacterformat.cpp
  textrenderer/qgstextdocument.cpp
  textrenderer/qgstextdocumentmetrics.cpp
  textrenderer/qgstextformat.cpp
  textrenderer/qgstextfragment.cpp
  textrenderer/qgstextmasksettings.cpp
  textrenderer/qgstextrenderer.cpp
  textrenderer/qgstextrendererutils.cpp
  textrenderer/qgstextshadowsettings.cpp

  tiledscene/qgscesiumimplicittiling.cpp
  tiledscene/qgscesiumtilesdataprovider.cpp
  tiledscene/qgscesiumutils.cpp
  tiledscene/qgsesrii3sdataprovider.cpp
  tiledscene/qgsgltfutils.cpp
  tiledscene/qgsquantizedmeshdataprovider.cpp
  tiledscene/qgsquantizedmeshtiles.cpp
  tiledscene/qgstiledsceneboundingvolume.cpp
  tiledscene/qgstiledsceneconnection.cpp
  tiledscene/qgstiledscenedataitems.cpp
  tiledscene/qgstiledscenedataprovider.cpp
  tiledscene/qgstiledsceneindex.cpp
  tiledscene/qgstiledscenelayer.cpp
  tiledscene/qgstiledscenelayerelevationproperties.cpp
  tiledscene/qgstiledscenelayerrenderer.cpp
  tiledscene/qgstiledscenenode.cpp
  tiledscene/qgstiledsceneprovidermetadata.cpp
  tiledscene/qgstiledscenerenderer.cpp
  tiledscene/qgstiledscenerendererregistry.cpp
  tiledscene/qgstiledscenerequest.cpp
  tiledscene/qgstiledscenetexturerenderer.cpp
  tiledscene/qgstiledscenetile.cpp
  tiledscene/qgstiledscenewireframerenderer.cpp

  sensor/qgssensormodel.cpp
  sensor/qgssensormanager.cpp
  sensor/qgssensorregistry.cpp
  sensor/qgsabstractsensor.cpp
  sensor/qgsiodevicesensor.cpp

  fromencodedcomponenthelper.cpp
  qgis.cpp
  qgsabstractcontentcache.cpp
  qgsabstractgeopdfexporter.cpp
  qgsacademicreference.cpp
  qgsapplication.cpp
  qgsapplicationthemeregistry.cpp
  qgsaggregatecalculator.cpp
  qgsanimatedicon.cpp
  qgsarrowiterator.cpp
  qgspostgresstringutils.cpp
  qgsattributes.cpp
  qgsattributetableconfig.cpp
  qgsauxiliarystorage.cpp
  qgsbearingutils.cpp
  qgsbookmarkmanager.cpp
  qgsbookmarkmodel.cpp
  qgscachedfeatureiterator.cpp
  qgscacheindex.cpp
  qgscacheindexfeatureid.cpp
  qgscadutils.cpp
  qgsclipper.cpp
  qgscolorramp.cpp
  qgscolorrampimpl.cpp
  qgscolorscheme.cpp
  qgscolorschemeregistry.cpp
  qgscolorutils.cpp
  qgscommandlineutils.cpp
  qgsconditionalstyle.cpp
  qgsconnectionregistry.cpp
  qgscoordinateformatter.cpp
  qgscoordinateutils.cpp
  qgscopyfiletask.cpp
  qgscplhttpfetchoverrider.cpp
  qgscredentials.cpp
  qgsdartmeasurement.cpp
  qgsdatabaseschemamodel.cpp
  qgsdatabasetablemodel.cpp
  qgsdatadefinedsizelegend.cpp
  qgsdatasourceuri.cpp
  qgsdataproviderelevationproperties.cpp
  qgsdataprovidertemporalcapabilities.cpp
  qgsdatetimestatisticalsummary.cpp
  qgsdbfilterproxymodel.cpp
  qgsdbquerylog.cpp
  qgsdefaultvalue.cpp
  qgsdiagramrenderer.cpp
  qgsdistancearea.cpp
  qgselevationmap.cpp
  qgselevationshadingrenderer.cpp
  qgselevationutils.cpp
  qgserror.cpp
  qgseventtracing.cpp
  qgsexpressioncontext.cpp
  qgsexpressionfieldbuffer.cpp
  qgsfeature.cpp
  qgsfeaturepickermodel.cpp
  qgsfeaturepickermodelbase.cpp
  qgsfeatureexpressionfilterprovider.cpp
  qgsfeatureiterator.cpp
  qgsfeaturerequest.cpp
  qgsfeaturesink.cpp
  qgsfeaturesource.cpp
  qgsfeaturestore.cpp
  qgsfeaturefiltermodel.cpp
  qgsfeedback.cpp
  qgsfield.cpp
  qgsfieldconstraints.cpp
  qgsfieldformatter.cpp
  qgsfieldformatterregistry.cpp
  qgsfieldmodel.cpp
  qgsfieldproxymodel.cpp
  qgsfields.cpp
  qgsfilefiltergenerator.cpp
  qgsfileutils.cpp
  qgsfontutils.cpp
  qgsfutureutils.cpp
  qgsgdalutils.cpp
  qgsgeometrysimplifier.cpp
  qgsgeometryvalidator.cpp
  qgsgeometryoptions.cpp
  qgsgml.cpp
  qgsgmlschema.cpp
  qgsgpkgtiles.cpp
  qgsgroupedfeaturefilterprovider.cpp
  qgsgrouplayer.cpp
  qgsgrouplayerrenderer.cpp
  qgshistogram.cpp
  qgshstoreutils.cpp
  qgshtmlutils.cpp
  qgsiconutils.cpp
  qgsidentifycontext.cpp
  qgsimagecache.cpp
  qgsinterval.cpp
  qgsjsonutils.cpp
  qgslayerdefinition.cpp
  qgslayernotesutils.cpp
  qgslegendrenderer.cpp
  qgslegendsettings.cpp
  qgslegendstyle.cpp
  qgslocaldefaultsettings.cpp
  qgslocalec.cpp
  qgslocalizeddatapathregistry.cpp
  qgslogger.cpp
  qgsmagneticmodel.cpp
  qgsmapclippingregion.cpp
  qgsmapclippingutils.cpp
  qgsmapdecoration.cpp
  qgsmaphittest.cpp
  qgsmaplayer.cpp
  qgsmaplayerelevationproperties.cpp
  qgsmaplayerfactory.cpp
  qgsmaplayerlegend.cpp
  qgsmaplayermodel.cpp
  qgsmaplayerproxymodel.cpp
  qgsmaplayerrenderer.cpp
  qgsmaplayerselectionproperties.cpp
  qgsmaplayerserverproperties.cpp
  qgsmaplayerstore.cpp
  qgsmaplayerstyle.cpp
  qgsmaplayerstylemanager.cpp
  qgsmaplayertemporalproperties.cpp
  qgsmaplayerutils.cpp
  qgsmapsettings.cpp
  qgsmapsettingsutils.cpp
  qgsmaptopixel.cpp
  qgsmaptopixelgeometrysimplifier.cpp
  qgsmapunitscale.cpp
  qgsmargins.cpp
  qgsmaskidprovider.cpp
  qgsmaskrendersettings.cpp
  qgsmathutils.cpp
  qgsmatrix4x4.cpp
  qgsmatrixsolver.cpp
  qgsmbtiles.cpp
  qgsmeasureutils.cpp
  qgsmessagelog.cpp
  qgsmessageoutput.cpp
  qgsmimedatautils.cpp
  qgsmultirenderchecker.cpp
  qgsobjectcustomproperties.cpp
  qgsofflineediting.cpp
  qgsogcutils.cpp
  qgsogrproxytextcodec.cpp
  qgsogrutils.cpp
  qgsoptionalexpression.cpp
  qgsowsconnection.cpp
  qgspathresolver.cpp
  qgspicturerasterizer.cpp
  qgspluginlayer.cpp
  qgspluginlayerregistry.cpp
  qgspointxy.cpp
  qgspointlocator.cpp
  qgspointlocatorinittask.cpp
  qgspointlocatorsource.cpp
  qgsqueryresultmodel.cpp
  qgssnappingconfig.cpp
  qgsproperty.cpp
  qgspropertycollection.cpp
  qgspropertytransformer.cpp
  qgsproviderconnectionmodel.cpp
  qgsproxyfeaturesink.cpp
  qgsproxyprogresstask.cpp
  qgspythonrunner.cpp
  qgsreadwritecontext.cpp
  qgsreadwritelocker.cpp
  qgsrelation.cpp
  qgspolymorphicrelation.cpp
  qgsrecentstylehandler.cpp
  qgsrelationcontext.cpp
  qgsweakrelation.cpp
  qgsrelationmanager.cpp
  qgsremappingproxyfeaturesink.cpp
  qgsrenderchecker.cpp
  qgsrendercontext.cpp
  qgsrenderedlayerstatistics.cpp
  qgsrendereditemdetails.cpp
  qgsrunprocess.cpp
  qgsruntimeprofiler.cpp
  qgsscalecalculator.cpp
  qgsscaleutils.cpp
  qgsscreenproperties.cpp
  qgsselectioncontext.cpp
  qgsshapegenerator.cpp
  qgssimplifymethod.cpp
  qgssingleitemmodel.cpp
  qgssldexportcontext.cpp
  qgssnappingutils.cpp
  qgsspatialindex.cpp
  qgsspatialindexkdbush.cpp
  qgsspatialindexutils.cpp
  qgssqlexpressioncompiler.cpp
  qgssqliteexpressioncompiler.cpp
  qgssqlstatement.cpp
  qgssqliteutils.cpp
  qgssourcecache.cpp
  qgsspatialiteutils.cpp
  qgsstatisticalsummary.cpp
  qgsstoredexpressionmanager.cpp
  qgsstringstatisticalsummary.cpp
  qgsstringutils.cpp
  qgssunpositioncalculator.cpp
  qgstablecell.cpp
  qgstaskmanager.cpp
  qgstemporalcontroller.cpp
  qgstemporalnavigationobject.cpp
  qgstemporalproperty.cpp
  qgstemporalrangeobject.cpp
  qgstemporalutils.cpp
  qgstessellator.cpp
  qgsthreadingutils.cpp
  qgstilecache.cpp
  qgstiledownloadmanager.cpp
  qgstiles.cpp
  qgstolerance.cpp
  qgstracer.cpp
  qgstranslationcontext.cpp
  qgstrackedvectorlayertools.cpp
  qgstransaction.cpp
  qgstransactiongroup.cpp
  qgsunaccentrules.cpp
  qgsunittypes.cpp
  qgsvariantutils.cpp
  qgsvector.cpp
  qgsvector3d.cpp
  qgsvectorfilewriter.cpp
  qgsvectorfilewritertask.cpp
  qgsvirtuallayertask.cpp
  qgsvectorsimplifymethod.cpp
  qgsvirtuallayerdefinition.cpp
  qgsvirtuallayerdefinitionutils.cpp
  qgsunsetattributevalue.cpp
  qgsmapthemecollection.cpp
  qgsxmlutils.cpp
  qgsarchive.cpp
  qgstestutils.cpp
  qgsziputils.cpp
  qgswmsutils.cpp

  auth/qgsauthmanager.cpp
  auth/qgsauthorizationsettings.cpp


  browser/qgsbrowsermodel.cpp
  browser/qgsbrowserproxymodel.cpp
  browser/qgsconnectionsitem.cpp
  browser/qgsdatabaseschemaitem.cpp
  browser/qgsdatacollectionitem.cpp
  browser/qgsdataitem.cpp
  browser/qgsdataitemprovider.cpp
  browser/qgsdataitemproviderregistry.cpp
  browser/qgsdirectoryitem.cpp
  browser/qgsfavoritesitem.cpp
  browser/qgsfielddomainsitem.cpp
  browser/qgsfieldsitem.cpp
  browser/qgsfilebaseddataitemprovider.cpp
  browser/qgslayeritem.cpp
  browser/qgsprojectitem.cpp
  browser/qgsrelationshipsitem.cpp
  browser/qgszipitem.cpp

  dxf/qgsdxfexport.cpp
  dxf/qgsdxfpaintdevice.cpp
  dxf/qgsdxfpaintengine.cpp

  layout/qgsabstractreportsection.cpp
  layout/qgslayout.cpp
  layout/qgslayoutaligner.cpp
  layout/qgslayoutatlas.cpp
  layout/qgslayouteffect.cpp
  layout/qgslayoutexporter.cpp
  layout/qgslayoutgridsettings.cpp
  layout/qgslayoutguidecollection.cpp
  layout/qgslayoutframe.cpp
  layout/qgslayoutgeopdfexporter.cpp
  layout/qgslayoutitem.cpp
  layout/qgslayoutitemattributetable.cpp
  layout/qgslayoutitemchart.cpp
  layout/qgslayoutitemelevationprofile.cpp
  layout/qgslayoutitemgroup.cpp
  layout/qgslayoutitemgroupundocommand.cpp
  layout/qgslayoutitemhtml.cpp
  layout/qgslayoutitemlabel.cpp
  layout/qgslayoutitemlegend.cpp
  layout/qgslayoutitemmanualtable.cpp
  layout/qgslayoutitemmap.cpp
  layout/qgslayoutitemmapgrid.cpp
  layout/qgslayoutitemmapitem.cpp
  layout/qgslayoutitemmapoverview.cpp
  layout/qgslayoutitemmarker.cpp
  layout/qgslayoutitemnodeitem.cpp
  layout/qgslayoutitempage.cpp
  layout/qgslayoutitempicture.cpp
  layout/qgslayoutitempolygon.cpp
  layout/qgslayoutitempolyline.cpp
  layout/qgslayoutitemregistry.cpp
  layout/qgslayoutitemscalebar.cpp
  layout/qgslayoutitemshape.cpp
  layout/qgslayoutitemtexttable.cpp
  layout/qgslayoutitemundocommand.cpp
  layout/qgslayoutmanager.cpp
  layout/qgslayoutmanagermodel.cpp
  layout/qgslayoutmeasurement.cpp
  layout/qgslayoutmeasurementconverter.cpp
  layout/qgslayoutmodel.cpp
  layout/qgslayoutmultiframe.cpp
  layout/qgslayoutmultiframeundocommand.cpp
  layout/qgslayoutnortharrowhandler.cpp
  layout/qgslayoutobject.cpp
  layout/qgslayoutpagecollection.cpp
  layout/qgslayoutrendercontext.cpp
  layout/qgslayoutreportcontext.cpp
  layout/qgslayoutserializableobject.cpp
  layout/qgslayoutsnapper.cpp
  layout/qgslayouttable.cpp
  layout/qgslayouttablecolumn.cpp
  layout/qgslayoutundocommand.cpp
  layout/qgslayoutundostack.cpp
  layout/qgslayoututils.cpp
  layout/qgspagesizeregistry.cpp
  layout/qgslayoutpoint.cpp
  layout/qgslayoutserializableobject.cpp
  layout/qgslayoutsize.cpp
  layout/qgsprintlayout.cpp
  layout/qgsreport.cpp
  layout/qgsreportsectionfieldgroup.cpp
  layout/qgsreportsectionlayout.cpp
  layout/qgscompositionconverter.cpp

  maprenderer/qgsmaprenderercache.cpp
  maprenderer/qgsmaprenderercustompainterjob.cpp
  maprenderer/qgsmaprendererjob.cpp
  maprenderer/qgsmaprendererparalleljob.cpp
  maprenderer/qgsmaprenderersequentialjob.cpp
  maprenderer/qgsmaprendererstagedrenderjob.cpp
  maprenderer/qgsmaprenderertask.cpp
  maprenderer/qgsrendereditemresults.cpp

  pal/costcalculator.cpp
  pal/feature.cpp
  pal/geomfunction.cpp
  pal/labelposition.cpp
  pal/layer.cpp
  pal/pal.cpp
  pal/pointset.cpp
  pal/priorityqueue.cpp
  pal/problem.cpp
  pal/util.cpp

  proj/qgscoordinatereferencesystem.cpp
  proj/qgscoordinatereferencesystemregistry.cpp
  proj/qgscoordinatereferencesystemutils.cpp
  proj/qgscoordinatetransform.cpp
  proj/qgscoordinatetransform_p.cpp
  proj/qgscoordinatetransformcontext.cpp
  proj/qgsdatumtransform.cpp
  proj/qgsellipsoidutils.cpp
  proj/qgsprojutils.cpp

  project/qgsproject.cpp
  project/qgsprojectbadlayerhandler.cpp
  project/qgsprojectelevationproperties.cpp
  project/qgsprojectfiletransform.cpp
  project/qgsprojectdisplaysettings.cpp
  project/qgsprojectgpssettings.cpp
  project/qgsprojectproperty.cpp
  project/qgsselectivemaskingsourcesetmanager.cpp
  project/qgsselectivemaskingsourcesetmanagermodel.cpp
  project/qgsprojectservervalidator.cpp
  project/qgsprojectstorage.cpp
  project/qgsprojectstorageregistry.cpp
  project/qgsprojectstoredobjectmanager.cpp
  project/qgsprojectstoredobjectmanagermodel.cpp
  project/qgsprojectstylesettings.cpp
  project/qgsprojecttimesettings.cpp
  project/qgsprojectutils.cpp
  project/qgsprojectversion.cpp
  project/qgsprojectviewsettings.cpp
  project/qgsmapviewsmanager.cpp

  raster/qgsrasterattributetable.cpp
  raster/qgscliptominmaxenhancement.cpp
  raster/qgscolorrampshader.cpp
  raster/qgscontrastenhancement.cpp
  raster/qgscontrastenhancementfunction.cpp
  raster/qgsexiftools.cpp
  raster/qgslinearminmaxenhancement.cpp
  raster/qgslinearminmaxenhancementwithclip.cpp
  raster/qgsraster.cpp
  raster/qgsrasterblock.cpp
  raster/qgsrasterchecker.cpp
  raster/qgsrastercontourrenderer.cpp
  raster/qgsrasterdataprovider.cpp
  raster/qgsrasterdataproviderelevationproperties.cpp
  raster/qgsrasterdataprovidertemporalcapabilities.cpp
  raster/qgsrasterfilewritertask.cpp
  raster/qgsrasteridentifyresult.cpp
  raster/qgsrasterinterface.cpp
  raster/qgsrasteriterator.cpp
  raster/qgsrasterlabeling.cpp
  raster/qgsrasterlayer.cpp
  raster/qgsrasterlayerelevationproperties.cpp
  raster/qgsrasterlayerprofilegenerator.cpp
  raster/qgsrasterlayerrenderer.cpp
  raster/qgsrasterlayertemporalproperties.cpp
  raster/qgsrasterlayerutils.cpp
  raster/qgsrasterminmaxorigin.cpp
  raster/qgsrasternuller.cpp
  raster/qgsrasterpipe.cpp
  raster/qgsrasterprojector.cpp
  raster/qgsrasterrange.cpp
  raster/qgsrastershader.cpp
  raster/qgsrastershaderfunction.cpp
  raster/qgsrastertransparency.cpp
  raster/qgsrastervectorfieldrenderer.cpp
  raster/qgsrastervectorfieldvaluesource.cpp
  raster/qgssortedrasterblockindex.cpp

  raster/qgsbilinearrasterresampler.cpp
  raster/qgsbrightnesscontrastfilter.cpp
  raster/qgscubicrasterresampler.cpp
  raster/qgshuesaturationfilter.cpp
  raster/qgsmultibandcolorrenderer.cpp
  raster/qgspalettedrasterrenderer.cpp
  raster/qgsrasterdrawer.cpp
  raster/qgsrasterfilewriter.cpp
  raster/qgsrasterrenderer.cpp
  raster/qgsrasterrendererregistry.cpp
  raster/qgsrasterrendererutils.cpp
  raster/qgsrasterresamplefilter.cpp
  raster/qgssinglebandcolordatarenderer.cpp
  raster/qgssinglebandgrayrenderer.cpp
  raster/qgssinglebandpseudocolorrenderer.cpp
  raster/qgsrastersinglecolorrenderer.cpp
  raster/qgshillshaderenderer.cpp

  mesh/qgsmesh3daveraging.cpp
  mesh/qgsmesheditor.cpp
  mesh/qgsmeshdataprovider.cpp
  mesh/qgsmeshdataprovidertemporalcapabilities.cpp
  mesh/qgsmeshdataset.cpp
  mesh/qgsmeshdatasetgroupstore.cpp
  mesh/qgsmeshlayer.cpp
  mesh/qgsmeshlayerelevationproperties.cpp
  mesh/qgsmeshlayerinterpolator.cpp
  mesh/qgsmeshlayerprofilegenerator.cpp
  mesh/qgsmeshlayerrenderer.cpp
  mesh/qgsmeshlayertemporalproperties.cpp
  mesh/qgsmeshlayerutils.cpp
  mesh/qgsmeshrenderersettings.cpp
  mesh/qgsmeshsimplificationsettings.cpp
  mesh/qgsmeshspatialindex.cpp
  mesh/qgsmeshtimesettings.cpp
  mesh/qgsmeshtracerenderer.cpp
  mesh/qgsmeshvectorfieldvaluesource.cpp
  mesh/qgsmeshvectorrenderer.cpp
  mesh/qgstriangularmesh.cpp
  mesh/qgsmeshcalcnode.cpp
  mesh/qgsmeshcalculator.cpp
  mesh/qgsmeshcalcutils.cpp
  mesh/qgsmeshvirtualdatasetgroup.cpp
  mesh/qgstopologicalmesh.cpp
  mesh/qgsmeshadvancedediting.cpp
  mesh/qgsmeshforcebypolylines.cpp
  mesh/qgsmeshlayerlabeling.cpp
  mesh/qgsmeshlayerlabelprovider.cpp
  mesh/qgsmeshutils.cpp

  pointcloud/qgspointcloudattribute.cpp
  pointcloud/qgspointcloudattributebyramprenderer.cpp
  pointcloud/qgspointcloudattributemodel.cpp
  pointcloud/qgspointcloudclassifiedrenderer.cpp
  pointcloud/qgspointcloudeditingindex.cpp
  pointcloud/qgspointcloudextentrenderer.cpp
  pointcloud/qgspointcloudrequest.cpp
  pointcloud/qgspointcloudblock.cpp
  pointcloud/qgspointcloudblockrequest.cpp
  pointcloud/qgspointcloudlayer.cpp
  pointcloud/qgspointcloudlayereditutils.cpp
  pointcloud/qgspointcloudlayerelevationproperties.cpp
  pointcloud/qgspointcloudlayerprofilegenerator.cpp
  pointcloud/qgspointcloudlayerrenderer.cpp
  pointcloud/qgspointcloudindex.cpp
  pointcloud/qgspointclouddataprovider.cpp
  pointcloud/qgspointcloudrenderer.cpp
  pointcloud/qgspointcloudrendererregistry.cpp
  pointcloud/qgspointcloudrgbrenderer.cpp
  pointcloud/qgspointcloudlayerexporter.cpp
  pointcloud/qgspointcloudlayerundocommand.cpp

  pointcloud/expression/qgspointcloudexpression.cpp
  pointcloud/expression/qgspointcloudexpressionnode.cpp
  pointcloud/expression/qgspointcloudexpressionnodeimpl.cpp

  pointcloud/qgspointcloudstatscalculator.cpp
  pointcloud/qgspointcloudstatscalculationtask.cpp
  pointcloud/qgspointcloudstatistics.cpp

  labeling/qgslabelfeature.cpp
  labeling/qgslabelingengine.cpp
  labeling/qgslabelingenginesettings.cpp
  labeling/qgslabelingresults.cpp
  labeling/qgslabellinesettings.cpp
  labeling/qgslabelplacementsettings.cpp
  labeling/qgslabelpointsettings.cpp
  labeling/qgslabelobstaclesettings.cpp
  labeling/qgslabelsearchtree.cpp
  labeling/qgslabelsink.cpp
  labeling/qgslabelthinningsettings.cpp
  labeling/qgspallabeling.cpp
  labeling/qgsrulebasedlabeling.cpp
  labeling/qgstextlabelfeature.cpp
  labeling/qgsvectorlayerlabeling.cpp
  labeling/qgsvectorlayerlabelprovider.cpp
  labeling/rules/qgslabelingenginerule.cpp
  labeling/rules/qgslabelingenginerule_impl.cpp
  labeling/rules/qgslabelingengineruleregistry.cpp

  geometry/qgsabstractgeometry.cpp
  geometry/qgsbox3d.cpp
  geometry/qgscircle.cpp
  geometry/qgscircularstring.cpp
  geometry/qgscompoundcurve.cpp
  geometry/qgscurvepolygon.cpp
  geometry/qgscurve.cpp
  geometry/qgsellipse.cpp
  geometry/qgsgeometry.cpp
  geometry/qgsgeometrycollection.cpp
  geometry/qgsgeometryeditutils.cpp
  geometry/qgsgeometryfactory.cpp
  geometry/qgsgeometryutils.cpp
  geometry/qgsgeometryutils_base.cpp
  geometry/qgsgeos.cpp
  geometry/qgsinternalgeometryengine.cpp
  geometry/qgslinesegment.cpp
  geometry/qgslinestring.cpp
  geometry/qgsmulticurve.cpp
  geometry/qgsmultilinestring.cpp
  geometry/qgsmultipoint.cpp
  geometry/qgsmultipolygon.cpp
  geometry/qgsmultisurface.cpp
  geometry/qgsnurbscurve.cpp
  geometry/qgsnurbsutils.cpp
  geometry/qgsorientedbox3d.cpp
  geometry/qgspoint.cpp
  geometry/qgspolygon.cpp
  geometry/qgspolyhedralsurface.cpp
  geometry/qgsquadrilateral.cpp
  geometry/qgsrectangle.cpp
  geometry/qgsreferencedgeometry.cpp
  geometry/qgsregularpolygon.cpp
  geometry/qgssimplecurve.cpp
  geometry/qgssphere.cpp
  geometry/qgssurface.cpp
  geometry/qgstriangle.cpp
  geometry/qgstriangulatedsurface.cpp
  geometry/qgsvertexid.cpp
  geometry/qgswkbptr.cpp
  geometry/qgswkbtypes.cpp
  geometry/qgsray3d.cpp

  3d/qgs3drendererregistry.cpp
  3d/qgs3dsymbolregistry.cpp
  3d/qgsabstract3dsymbol.cpp
  3d/qgsabstract3drenderer.cpp
  3d/materials/qgsabstractmaterialsettings.cpp
  3d/materials/qgsgoochmaterialsettings.cpp
  3d/materials/qgsmaterialregistry.cpp
  3d/materials/qgsmetalroughmaterialsettings.cpp
  3d/materials/qgsmetalroughtexturedmaterialsettings.cpp
  3d/materials/qgsnullmaterialsettings.cpp
  3d/materials/qgsphongmaterialsettings.cpp
  3d/materials/qgsphongtexturedmaterialsettings.cpp
  3d/materials/qgssimplelinematerialsettings.cpp
  3d/materials/qgsunlitmaterialsettings.cpp

  fieldformatter/qgscheckboxfieldformatter.cpp
  fieldformatter/qgsrangefieldformatter.cpp
  fieldformatter/qgsdatetimefieldformatter.cpp
  fieldformatter/qgsenumerationfieldformatter.cpp
  fieldformatter/qgsfallbackfieldformatter.cpp
  fieldformatter/qgskeyvaluefieldformatter.cpp
  fieldformatter/qgslistfieldformatter.cpp
  fieldformatter/qgsrelationreferencefieldformatter.cpp
  fieldformatter/qgsvaluemapfieldformatter.cpp
  fieldformatter/qgsvaluerelationfieldformatter.cpp

  settings/qgssettings.cpp
  settings/qgssettingsentry.cpp
  settings/qgssettingsentrygroup.cpp
  settings/qgssettingsentryimpl.cpp
  settings/qgssettingsproxy.cpp
  settings/qgssettingsregistry.cpp
  settings/qgssettingsregistrycore.cpp
  settings/qgssettingstree.cpp
  settings/qgssettingstreenode.cpp

  validity/qgsabstractvaliditycheck.cpp
  validity/qgsvaliditycheckcontext.cpp
  validity/qgsvaliditycheckregistry.cpp

  vector/qgsfielddomain.cpp
  vector/qgsfieldpropertycollectortask.cpp
  vector/qgsvectordataprovider.cpp
  vector/qgsvectordataprovidertemporalcapabilities.cpp
  vector/qgsvectorlayer.cpp
  vector/qgsvectorlayerfeaturecounter.cpp
  vector/qgsvectorlayercache.cpp
  vector/qgsvectorlayerdiagramprovider.cpp
  vector/qgsvectorlayereditbuffer.cpp
  vector/qgsvectorlayereditbuffergroup.cpp
  vector/qgsvectorlayereditpassthrough.cpp
  vector/qgsvectorlayereditutils.cpp
  vector/qgsvectorlayerelevationproperties.cpp
  vector/qgsvectorlayerfeatureiterator.cpp
  vector/qgsvectorlayerexporter.cpp
  vector/qgsvectorlayerjoinbuffer.cpp
  vector/qgsvectorlayerjoininfo.cpp
  vector/qgsvectorlayerprofilegenerator.cpp
  vector/qgsvectorlayerrenderer.cpp
  vector/qgsvectorlayerselectionproperties.cpp
  vector/qgsvectorlayertemporalproperties.cpp
  vector/qgsvectorlayertools.cpp
  vector/qgsvectorlayertoolscontext.cpp
  vector/qgsvectorlayerundocommand.cpp
  vector/qgsvectorlayerundopassthroughcommand.cpp
  vector/qgsvectorlayerutils.cpp

  vectorfield/qgsvectorfieldarrowsettings.cpp
  vectorfield/qgsvectorfieldengine.cpp
  vectorfield/qgsvectorfieldsettings.cpp
  vectorfield/qgsvectorfieldstreamfield.cpp
  vectorfield/qgsvectorfieldstreamlinesettings.cpp
  vectorfield/qgsvectorfieldtraceanimationgenerator.cpp
  vectorfield/qgsvectorfieldtracessettings.cpp
  vectorfield/qgsvectorfieldvaluesource.cpp
  vectorfield/qgsvectorfieldwindbarbsettings.cpp

  vectortile/qgsarcgisvectortileservicedataprovider.cpp
  vectortile/qgsmapboxglstyleconverter.cpp
  vectortile/qgsmbtilesvectortiledataprovider.cpp
  vectortile/qgsvectortilebasiclabeling.cpp
  vectortile/qgsvectortilebasicrenderer.cpp
  vectortile/qgsvectortileconnection.cpp
  vectortile/qgsvectortiledataitems.cpp
  vectortile/qgsvectortiledataprovider.cpp
  vectortile/qgsvectortilelabeling.cpp
  vectortile/qgsvectortilelayer.cpp
  vectortile/qgsvectortilelayerrenderer.cpp
  vectortile/qgsvectortileloader.cpp
  vectortile/qgsvectortilematrixset.cpp
  vectortile/qgsvectortilemvtdecoder.cpp
  vectortile/qgsvectortilemvtencoder.cpp
  vectortile/qgsvectortilemvtutils.cpp
  vectortile/qgsvectortileprovidermetadata.cpp
  vectortile/qgsvectortileutils.cpp
  vectortile/qgsvectortilewriter.cpp
  vectortile/qgsvtpktiles.cpp
  vectortile/qgsvtpkvectortiledataprovider.cpp
  vectortile/qgsxyzvectortiledataprovider.cpp

  web/qgshtmlrendersettings.cpp

  ${CMAKE_CURRENT_BINARY_DIR}/qgsexpression_texts.cpp

  qgsuserprofile.cpp
  qgsuserprofilemanager.cpp
)

set_source_files_properties(
  project/qgsprojectstoredobjectmanagermodel.cpp
  PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON
)

if(WITH_QTPOSITIONING)
  set(QGIS_CORE_SRCS ${QGIS_CORE_SRCS}
    gps/qgsqtlocationconnection.cpp)
  set(QGIS_CORE_HDRS ${QGIS_CORE_HDRS}
    gps/qgsqtlocationconnection.h)
endif()

if (WITH_INTERNAL_POLY2TRI)
  set(QGIS_CORE_SRCS ${QGIS_CORE_SRCS}
    ${CMAKE_SOURCE_DIR}/external/poly2tri/common/shapes.cc
    ${CMAKE_SOURCE_DIR}/external/poly2tri/sweep/advancing_front.cc
    ${CMAKE_SOURCE_DIR}/external/poly2tri/sweep/cdt.cc
    ${CMAKE_SOURCE_DIR}/external/poly2tri/sweep/sweep_context.cc
    ${CMAKE_SOURCE_DIR}/external/poly2tri/sweep/sweep.cc
  )
  include_directories(${CMAKE_SOURCE_DIR}/external/poly2tri)
endif ()

if(NOT LIBRARY_TYPE EQUAL STATIC)
  win32_version_info("QGIS Core Library" "qgis_core" QGIS_CORE_SRCS)
endif()

file(GLOB JSON_HELP_FILES "${CMAKE_SOURCE_DIR}/resources/function_help/json/*")
string(REPLACE "\(" "\\(" JSON_HELP_FILES "${JSON_HELP_FILES}")
string(REPLACE "\)" "\\)" JSON_HELP_FILES "${JSON_HELP_FILES}")
add_custom_command(OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/qgsexpression_texts.cpp
  COMMAND ${Python_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/process_function_template.py ${CMAKE_CURRENT_BINARY_DIR}/qgsexpression_texts.cpp.temp
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_BINARY_DIR}/qgsexpression_texts.cpp.temp ${CMAKE_CURRENT_BINARY_DIR}/qgsexpression_texts.cpp
  DEPENDS ${JSON_HELP_FILES}
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)

if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  # spatialindex headers produce warnings
  set_source_files_properties(qgsspatialindex.cpp PROPERTIES COMPILE_FLAGS -Wno-overloaded-virtual)
endif()

if(NOT MSVC)
  set_source_files_properties(${CMAKE_SOURCE_DIR}/external/freespa/freespa.c PROPERTIES COMPILE_FLAGS "-Wno-unused-parameter -Wno-unused-variable")
endif()

if(NOT MSVC)
  set_source_files_properties(
    ${FLEX_QgsExpressionLexer_OUTPUTS}
    ${BISON_QgsExpressionParser_OUTPUTS}
    ${FLEX_QgsSqlStatementLexer_OUTPUTS}
    ${BISON_QgsSqlStatementParser_OUTPUTS}
    ${FLEX_QgsMeshCalcLexer_OUTPUTS}
    ${BISON_QgsMeshCalcParser_OUTPUTS}
    ${FLEX_QgsEsriArcadeLexer_OUTPUTS}
    ${BISON_QgsEsriArcadeParser_OUTPUTS}
    ${FLEX_QgsVbScriptLexer_OUTPUTS}
    ${BISON_QgsVbScriptParser_OUTPUTS}
    PROPERTIES COMPILE_FLAGS -w)
else()
  # -wd4702 unreachable code
  set_source_files_properties(
    geometry/qgsgeos.cpp
    pal/feature.cpp
    pal/pointset.cpp
    ${BISON_QgsMeshCalcParser_OUTPUTS}
    PROPERTIES COMPILE_FLAGS -wd4702)
  set_source_files_properties(
    ${FLEX_QgsExpressionLexer_OUTPUTS}
    ${BISON_QgsExpressionParser_OUTPUTS}
    ${FLEX_QgsSqlStatementLexer_OUTPUTS}
    ${BISON_QgsSqlStatementParser_OUTPUTS}
    ${FLEX_QgsMeshCalcLexer_OUTPUTS}
    ${BISON_QgsMeshCalcParser_OUTPUTS}
    ${FLEX_QgsEsriArcadeLexer_OUTPUTS}
    ${BISON_QgsEsriArcadeParser_OUTPUTS}
    ${FLEX_QgsVbScriptLexer_OUTPUTS}
    ${BISON_QgsVbScriptParser_OUTPUTS}
    PROPERTIES COMPILE_FLAGS /W0)
endif()

set(QGIS_CORE_HDRS
  ${CMAKE_BINARY_DIR}/qgsconfig.h

  ../plugins/qgisplugin.h

  fromencodedcomponenthelper.h
  qgis.h
  qgis_sip.h
  qgsabstractcontentcache.h
  qgsabstractgeopdfexporter.h
  qgsacademicreference.h
  qgsaggregatecalculator.h
  qgsalignrasterdata.h
  qgsanimatedicon.h
  qgsapplication.h
  qgsapplicationthemeregistry.h
  qgsarchive.h
  qgsarrowiterator.h
  qgsattributes.h
  qgsattributetableconfig.h
  qgsauxiliarystorage.h
  qgsbearingutils.h
  qgsbookmarkmanager.h
  qgsbookmarkmodel.h
  qgscachedfeatureiterator.h
  qgscacheindex.h
  qgscacheindexfeatureid.h
  qgscadutils.h
  qgsclipper.h
  qgscommandlineutils.h
  qgscolorramp.h
  qgscolorrampimpl.h
  qgscolorscheme.h
  qgscolorschemeregistry.h
  qgscolorutils.h
  qgsconditionalstyle.h
  qgsconnectionpool.h
  qgsconnectionregistry.h
  qgscoordinateformatter.h
  qgscoordinateutils.h
  qgscopyfiletask.h
  qgscredentials.h
  qgsdartmeasurement.h
  qgsdatabaseschemamodel.h
  qgsdatabasetablemodel.h
  qgsdatadefinedsizelegend.h
  qgsdatadefinedutils.h
  qgsdataproviderelevationproperties.h
  qgsdataprovidertemporalcapabilities.h
  qgsdatasourceuri.h
  qgsdatetimestatisticalsummary.h
  qgsdbfilterproxymodel.h
  qgsdbquerylog.h
  qgsdefaultvalue.h
  qgsdiagramrenderer.h
  qgsdistancearea.h
  qgseditorwidgetsetup.h
  qgselevationmap.h
  qgselevationshadingrenderer.h
  qgselevationutils.h
  qgserror.h
  qgseventtracing.h
  qgsexception.h
  qgsexpressioncontext.h
  qgsexpressioncontextgenerator.h
  qgsexpressioncontextscopegenerator.h
  qgsexpressionfieldbuffer.h
  qgsfeature.h
  qgsfeatureexpressionfilterprovider.h
  qgsfeaturepickermodel.h
  qgsfeaturepickermodelbase.h
  qgsfeatureexpressionvaluesgatherer.h
  qgsfeaturefiltermodel.h
  qgsfeaturefilterprovider.h
  qgsfeatureid.h
  qgsfeatureiterator.h
  qgsfeaturerequest.h
  qgsfeaturesink.h
  qgsfeaturesource.h
  qgsfeaturestore.h
  qgsfeedback.h
  qgsfield.h
  qgsfieldconstraints.h
  qgsfieldformatter.h
  qgsfieldformatterregistry.h
  qgsfieldmodel.h
  qgsfieldproxymodel.h
  qgsfields.h
  qgsfilefiltergenerator.h
  qgsfileutils.h
  qgsfontutils.h
  qgsfutureutils.h
  qgsgdalutils.h
  qgsgenericspatialindex.h
  qgsgeometryoptions.h
  qgsgeometrysimplifier.h
  qgsgeometryvalidator.h
  qgsgpkgtiles.h
  qgsgml.h
  qgsgmlschema.h
  qgsgroupedfeaturefilterprovider.h
  qgsgrouplayer.h
  qgsgrouplayerrenderer.h
  qgshistogram.h
  qgshstoreutils.h
  qgshtmlutils.h
  qgsiconutils.h
  qgsidentifycontext.h
  qgsimagecache.h
  qgsindexedfeature.h
  qgsinterval.h
  qgsjsonutils.h
  qgslayerdefinition.h
  qgslayerrenderingsettings.h
  qgslayernotesutils.h
  qgslegendrenderer.h
  qgslegendsettings.h
  qgslegendstyle.h
  qgslocaldefaultsettings.h
  qgslocalec.h
  qgslocalizeddatapathregistry.h
  qgslogger.h
  qgsmagneticmodel.h
  qgsmapclippingregion.h
  qgsmapclippingutils.h
  qgsmapdecoration.h
  qgsmaphittest.h
  qgsmaplayer.h
  qgsmaplayerdependency.h
  qgsmaplayerfactory.h
  qgsmaplayerlegend.h
  qgsmaplayermodel.h
  qgsmaplayerproxymodel.h
  qgsmaplayerref.h
  qgsmaplayerrenderer.h
  qgsmaplayerserverproperties.h
  qgsmaplayerstore.h
  qgsmaplayerstyle.h
  qgsmaplayerstylemanager.h
  qgsmaplayerelevationproperties.h
  qgsmaplayerselectionproperties.h
  qgsmaplayertemporalproperties.h
  qgsmaplayerutils.h
  qgsmapsettings.h
  qgsmapsettingsutils.h
  qgsmapthemecollection.h
  qgsmaptopixel.h
  qgsmaptopixelgeometrysimplifier.h
  qgsmapunitscale.h
  qgsmargins.h
  qgsmaskidprovider.h
  qgsmaskrendersettings.h
  qgsmathutils.h
  qgsmatrix4x4.h
  qgsmatrixsolver.h
  qgsmbtiles.h
  qgsmeasureutils.h
  qgsmessagelog.h
  qgsmessageoutput.h
  qgsmimedatautils.h
  qgsmultirenderchecker.h
  qgsobjectcustomproperties.h
  qgsobjectvisitor.h
  qgsofflineediting.h
  qgsogcutils.h
  qgsogrproxytextcodec.h
  qgsogrutils.h
  qgsoptional.h
  qgsoptionalexpression.h
  qgsowsconnection.h
  qgspathresolver.h
  qgspluginlayer.h
  qgspluginlayerregistry.h
  qgspointlocator.h
  qgspointlocatorinittask.h
  qgspointlocatorsource.h
  qgspointxy.h
  qgspostgresstringutils.h
  qgsproperty.h
  qgspropertycollection.h
  qgspropertytransformer.h
  qgsproviderconnectionmodel.h
  qgsproxyfeaturesink.h
  qgsproxyprogresstask.h
  qgspythonrunner.h
  qgsqueryresultmodel.h
  qgsrange.h
  qgsreadwritecontext.h
  qgsreadwritelocker.h
  qgsrecentstylehandler.h
  qgsrelation.h
  qgspicturerasterizer.h
  qgspolymorphicrelation.h
  qgsrelationcontext.h
  qgsremappingproxyfeaturesink.h
  qgsweakrelation.h
  qgsrelationmanager.h
  qgsrenderchecker.h
  qgsrendercontext.h
  qgsrenderedfeaturehandlerinterface.h
  qgsrenderedlayerstatistics.h
  qgsrendereditemdetails.h
  qgsrunprocess.h
  qgsruntimeprofiler.h
  qgsscalecalculator.h
  qgsscaleutils.h
  qgsscopedconnection.h
  qgsscreenproperties.h
  qgsselectioncontext.h
  qgsshapegenerator.h
  qgssimplifymethod.h
  qgssingleitemmodel.h
  qgssiputils.h
  qgssldexportcontext.h
  qgssnappingconfig.h
  qgssnappingutils.h
  qgsspatialindex.h
  qgsspatialindexkdbush.h
  qgsspatialindexkdbushdata.h
  qgsspatialindexutils.h
  qgssourcecache.h
  qgsspatialiteutils.h
  qgssqlexpressioncompiler.h
  qgssqliteexpressioncompiler.h
  qgssqliteutils.h
  qgssqlstatement.h
  qgsstatisticalsummary.h
  qgsstoredexpressionmanager.h
  qgsstringstatisticalsummary.h
  qgsstringutils.h
  qgssunpositioncalculator.h
  qgstablecell.h
  qgstaskmanager.h
  qgstemporalcontroller.h
  qgstemporalnavigationobject.h
  qgstemporalproperty.h
  qgstemporalrangeobject.h
  qgstemporalutils.h
  qgstessellator.h
  qgstestutils.h
  qgsthreadingutils.h
  qgstilecache.h
  qgstiledownloadmanager.h
  qgstiles.h
  qgstolerance.h
  qgstracer.h
  qgstrackedvectorlayertools.h
  qgstransaction.h
  qgstransactiongroup.h
  qgstranslationcontext.h
  qgsunittypes.h
  qgsunsetattributevalue.h
  qgsuserprofile.h
  qgsuserprofilemanager.h
  qgsvariantutils.h
  qgsvector.h
  qgsvector3d.h
  qgsvectorfilewriter.h
  qgsvectorfilewritertask.h
  qgsvectorsimplifymethod.h
  qgsvirtuallayerdefinition.h
  qgsvirtuallayerdefinitionutils.h
  qgsvirtuallayertask.h
  qgswebpage.h
  qgswebview.h
  qgswebframe.h
  qgswmsutils.h
  qgsxmlutils.h
  qgsziputils.h
  qobjectuniqueptr.h

  3d/qgs3drendererregistry.h
  3d/qgs3dsymbolregistry.h
  3d/qgsabstract3dsymbol.h
  3d/qgsabstract3drenderer.h
  3d/qgsabstractpointcloud3drenderer.h
  3d/materials/qgsabstractmaterialsettings.h
  3d/materials/qgsgoochmaterialsettings.h
  3d/materials/qgsmaterialregistry.h
  3d/materials/qgsmetalroughmaterialsettings.h
  3d/materials/qgsmetalroughtexturedmaterialsettings.h
  3d/materials/qgsnullmaterialsettings.h
  3d/materials/qgsphongmaterialsettings.h
  3d/materials/qgsphongtexturedmaterialsettings.h
  3d/materials/qgssimplelinematerialsettings.h
  3d/materials/qgsunlitmaterialsettings.h

  actions/qgsaction.h
  actions/qgsactionmanager.h
  actions/qgsactionscope.h
  actions/qgsactionscoperegistry.h

  annotations/qgsannotation.h
  annotations/qgsannotationitem.h
  annotations/qgsannotationitemeditoperation.h
  annotations/qgsannotationitemnode.h
  annotations/qgsannotationitemregistry.h
  annotations/qgsannotationlayer.h
  annotations/qgsannotationlayerrenderer.h
  annotations/qgsannotationlineitem.h
  annotations/qgsannotationlinetextitem.h
  annotations/qgsannotationmarkeritem.h
  annotations/qgsannotationmanager.h
  annotations/qgsannotationpictureitem.h
  annotations/qgsannotationpointtextitem.h
  annotations/qgsannotationpolygonitem.h
  annotations/qgsannotationrectangletextitem.h
  annotations/qgsannotationrectitem.h
  annotations/qgsannotationregistry.h
  annotations/qgshtmlannotation.h
  annotations/qgsrenderedannotationitemdetails.h
  annotations/qgssvgannotation.h
  annotations/qgstextannotation.h

  auth/qgsauthmanager.h
  auth/qgsauthorizationsettings.h

  browser/qgsbrowsermodel.h
  browser/qgsbrowserproxymodel.h
  browser/qgsconnectionsitem.h
  browser/qgsdatabaseschemaitem.h
  browser/qgsdatacollectionitem.h
  browser/qgsdataitem.h
  browser/qgsdataitemprovider.h
  browser/qgsdataitemproviderregistry.h
  browser/qgsdirectoryitem.h
  browser/qgsfavoritesitem.h
  browser/qgsfielddomainsitem.h
  browser/qgsfieldsitem.h
  browser/qgsfilebaseddataitemprovider.h
  browser/qgslayeritem.h
  browser/qgsprojectitem.h
  browser/qgsrelationshipsitem.h
  browser/qgszipitem.h

  callouts/qgscallout.h
  callouts/qgscalloutsregistry.h

  classification/qgsclassificationcustom.h
  classification/qgsclassificationequalinterval.h
  classification/qgsclassificationfixedinterval.h
  classification/qgsclassificationjenks.h
  classification/qgsclassificationlogarithmic.h
  classification/qgsclassificationmethod.h
  classification/qgsclassificationmethodregistry.h
  classification/qgsclassificationprettybreaks.h
  classification/qgsclassificationquantile.h
  classification/qgsclassificationstandarddeviation.h

  diagram/qgsdiagram.h
  diagram/qgshistogramdiagram.h
  diagram/qgspiediagram.h
  diagram/qgsstackedbardiagram.h
  diagram/qgsstackeddiagram.h
  diagram/qgstextdiagram.h

  dxf/qgsdxfexport.h
  dxf/qgsdxfpaintdevice.h
  dxf/qgsdxfpaintengine.h

  editform/qgseditformconfig.h
  editform/qgsattributeeditoraction.h
  editform/qgsattributeeditorelement.h
  editform/qgsattributeeditorcontainer.h
  editform/qgsattributeeditorfield.h
  editform/qgsattributeeditorrelation.h
  editform/qgsattributeeditorhtmlelement.h
  editform/qgsattributeeditortextelement.h
  editform/qgsattributeeditorqmlelement.h
  editform/qgsattributeeditorspacerelement.h

  elevation/qgsabstractprofilegenerator.h
  elevation/qgsabstractprofilesurfacegenerator.h
  elevation/qgsabstractprofilesource.h
  elevation/qgselevationprofile.h
  elevation/qgselevationprofilemanager.h
  elevation/qgselevationprofilemanagermodel.h
  elevation/qgsprofileexporter.h
  elevation/qgsprofilepoint.h
  elevation/qgsprofilerenderer.h
  elevation/qgsprofilerequest.h
  elevation/qgsprofilesnapping.h
  elevation/qgsprofilesourceregistry.h
  elevation/qgsterrainprovider.h

  externalstorage/qgsexternalstorage.h
  externalstorage/qgsexternalstorageregistry.h

  effects/qgsblureffect.h
  effects/qgscoloreffect.h
  effects/qgseffectstack.h
  effects/qgsgloweffect.h
  effects/qgsimageoperation.h
  effects/qgspainteffect.h
  effects/qgspainteffectregistry.h
  effects/qgsshadoweffect.h
  effects/qgstransformeffect.h

  expression/qgsexpression.h
  expression/qgsexpressioncontextutils.h
  expression/qgsexpressionfunction.h
  expression/qgsexpressionnode.h
  expression/qgsexpressionnodeimpl.h
  expression/qgsexpressionutils.h

  fieldformatter/qgscheckboxfieldformatter.h
  fieldformatter/qgsdatetimefieldformatter.h
  fieldformatter/qgsenumerationfieldformatter.h
  fieldformatter/qgsfallbackfieldformatter.h
  fieldformatter/qgskeyvaluefieldformatter.h
  fieldformatter/qgslistfieldformatter.h
  fieldformatter/qgsrangefieldformatter.h
  fieldformatter/qgsrelationreferencefieldformatter.h
  fieldformatter/qgsvaluemapfieldformatter.h
  fieldformatter/qgsvaluerelationfieldformatter.h

  geocoding/qgsabstractgeocoderlocatorfilter.h
  geocoding/qgsgeocoder.h
  geocoding/qgsgeocodercontext.h
  geocoding/qgsgeocoderresult.h
  geocoding/qgsnominatimgeocoder.h
  geocoding/qgsgooglemapsgeocoder.h

  geometry/qgsabstractgeometry.h
  geometry/qgsbox3d.h
  geometry/qgscircle.h
  geometry/qgscircularstring.h
  geometry/qgscompoundcurve.h
  geometry/qgscurve.h
  geometry/qgscurvepolygon.h
  geometry/qgsellipse.h
  geometry/qgsgeometry.h
  geometry/qgsgeometrycollection.h
  geometry/qgsgeometryeditutils.h
  geometry/qgsgeometryengine.h
  geometry/qgsgeometryfactory.h
  geometry/qgsgeometrytransformer.h
  geometry/qgsgeometryutils.h
  geometry/qgsgeometryutils_base.h
  geometry/qgsgeos.h
  geometry/qgsinternalgeometryengine.h
  geometry/qgslinesegment.h
  geometry/qgslinestring.h
  geometry/qgsmulticurve.h
  geometry/qgsmultilinestring.h
  geometry/qgsmultipoint.h
  geometry/qgsmultipolygon.h
  geometry/qgsmultisurface.h
  geometry/qgsnurbscurve.h
  geometry/qgsnurbsutils.h
  geometry/qgsorientedbox3d.h
  geometry/qgspoint.h
  geometry/qgspolygon.h
  geometry/qgspolyhedralsurface.h
  geometry/qgsquadrilateral.h
  geometry/qgsrectangle.h
  geometry/qgsreferencedgeometry.h
  geometry/qgsregularpolygon.h
  geometry/qgssimplecurve.h
  geometry/qgssphere.h
  geometry/qgssurface.h
  geometry/qgstriangle.h
  geometry/qgstriangulatedsurface.h
  geometry/qgsvertexid.h
  geometry/qgswkbptr.h
  geometry/qgswkbtypes.h
  geometry/qgsray3d.h

  gps/qgsbabelformat.h
  gps/qgsbabelformatregistry.h
  gps/qgsbabelgpsdevice.h
  gps/qgsgpsconnection.h
  gps/qgsgpsdconnection.h
  gps/qgsgpsdetector.h
  gps/qgsgpsinformation.h
  gps/qgsgpslogger.h
  gps/qgsnmeaconnection.h
  gps/qgsgpsconnectionregistry.h
  gps/qgssatelliteinformation.h
  gps/qgsvectorlayergpslogger.h

  graph/qgsgraph.h
  graph/qgsgraphanalyzer.h
  graph/qgsgraphedge.h
  graph/qgsgraphvertex.h

  labeling/qgscalloutposition.h
  labeling/qgslabelfeature.h
  labeling/qgslabeling.h
  labeling/qgslabelingengine.h
  labeling/qgslabelingenginesettings.h
  labeling/qgslabelingresults.h
  labeling/qgslabellinesettings.h
  labeling/qgslabelobstaclesettings.h
  labeling/qgslabelplacementsettings.h
  labeling/qgslabelpointsettings.h
  labeling/qgslabelposition.h
  labeling/qgslabelsearchtree.h
  labeling/qgslabelsink.h
  labeling/qgslabelthinningsettings.h
  labeling/qgspallabeling.h
  labeling/qgsrulebasedlabeling.h
  labeling/qgstextlabelfeature.h
  labeling/qgsvectorlayerlabeling.h
  labeling/qgsvectorlayerlabelprovider.h
  labeling/rules/qgslabelingenginerule.h
  labeling/rules/qgslabelingenginerule_impl.h
  labeling/rules/qgslabelingengineruleregistry.h

  layertree/qgscolorramplegendnode.h
  layertree/qgscolorramplegendnodesettings.h
  layertree/qgslayertree.h
  layertree/qgslayertreefiltersettings.h
  layertree/qgslayertreecustomnode.h
  layertree/qgslayertreegroup.h
  layertree/qgslayertreelayer.h
  layertree/qgslayertreemodel.h
  layertree/qgslayertreemodellegendnode.h
  layertree/qgslayertreenode.h
  layertree/qgslayertreeregistrybridge.h
  layertree/qgslayertreefilterproxymodel.h
  layertree/qgslayertreeutils.h
  layertree/qgslegendpatchshape.h

  layout/qgsabstractlayoutiterator.h
  layout/qgsabstractreportsection.h
  layout/qgscompositionconverter.h
  layout/qgslayout.h
  layout/qgslayoutaligner.h
  layout/qgslayoutatlas.h
  layout/qgslayouteffect.h
  layout/qgslayoutexporter.h
  layout/qgslayoutframe.h
  layout/qgslayoutgeopdfexporter.h
  layout/qgslayoutgridsettings.h
  layout/qgslayoutguidecollection.h
  layout/qgslayoutitem.h
  layout/qgslayoutitemattributetable.h
  layout/qgslayoutitemchart.h
  layout/qgslayoutitemelevationprofile.h
  layout/qgslayoutitemgroup.h
  layout/qgslayoutitemgroupundocommand.h
  layout/qgslayoutitemhtml.h
  layout/qgslayoutitemlabel.h
  layout/qgslayoutitemlegend.h
  layout/qgslayoutitemmanualtable.h
  layout/qgslayoutitemmap.h
  layout/qgslayoutitemmapgrid.h
  layout/qgslayoutitemmapitem.h
  layout/qgslayoutitemmapoverview.h
  layout/qgslayoutitemmarker.h
  layout/qgslayoutitemnodeitem.h
  layout/qgslayoutitempage.h
  layout/qgslayoutitempicture.h
  layout/qgslayoutitempolygon.h
  layout/qgslayoutitempolyline.h
  layout/qgslayoutitemregistry.h
  layout/qgslayoutitemscalebar.h
  layout/qgslayoutitemshape.h
  layout/qgslayoutitemtexttable.h
  layout/qgslayoutitemundocommand.h
  layout/qgslayoutmanager.h
  layout/qgslayoutmanagermodel.h
  layout/qgslayoutmeasurement.h
  layout/qgslayoutmeasurementconverter.h
  layout/qgslayoutmodel.h
  layout/qgslayoutmultiframe.h
  layout/qgslayoutmultiframeundocommand.h
  layout/qgslayoutnortharrowhandler.h
  layout/qgslayoutobject.h
  layout/qgslayoutpagecollection.h
  layout/qgslayoutpoint.h
  layout/qgslayoutrendercontext.h
  layout/qgslayoutreportcontext.h
  layout/qgslayoutserializableobject.h
  layout/qgslayoutsize.h
  layout/qgslayoutsnapper.h
  layout/qgslayouttable.h
  layout/qgslayouttablecolumn.h
  layout/qgslayoutundocommand.h
  layout/qgslayoutundostack.h
  layout/qgslayoututils.h
  layout/qgsmasterlayoutinterface.h
  layout/qgspagesizeregistry.h
  layout/qgsprintlayout.h
  layout/qgsreport.h
  layout/qgsreportsectionfieldgroup.h
  layout/qgsreportsectionlayout.h

  locator/qgslocator.h
  locator/qgslocatorcontext.h
  locator/qgslocatorfilter.h
  locator/qgslocatormodel.h
  locator/qgslocatormodelbridge.h

  maprenderer/qgsmaprenderercache.h
  maprenderer/qgsmaprenderercustompainterjob.h
  maprenderer/qgsmaprendererjob.h
  maprenderer/qgsmaprendererparalleljob.h
  maprenderer/qgsmaprenderersequentialjob.h
  maprenderer/qgsmaprendererstagedrenderjob.h
  maprenderer/qgsmaprenderertask.h
  maprenderer/qgsrendereditemresults.h

  mesh/qgsmesh3daveraging.h
  mesh/qgsmesheditor.h
  mesh/qgsmeshdataprovider.h
  mesh/qgsmeshdataprovidertemporalcapabilities.h
  mesh/qgsmeshdataset.h
  mesh/qgsmeshdatasetgroupstore.h
  mesh/qgsmeshlayer.h
  mesh/qgsmeshlayerelevationproperties.h
  mesh/qgsmeshlayerinterpolator.h
  mesh/qgsmeshlayerprofilegenerator.h
  mesh/qgsmeshlayerrenderer.h
  mesh/qgsmeshlayertemporalproperties.h
  mesh/qgsmeshlayerutils.h
  mesh/qgsmeshrenderersettings.h
  mesh/qgsmeshsimplificationsettings.h
  mesh/qgsmeshspatialindex.h
  mesh/qgsmeshtimesettings.h
  mesh/qgsmeshtracerenderer.h
  mesh/qgsmeshvectorfieldvaluesource.h
  mesh/qgsmeshvectorrenderer.h
  mesh/qgstriangularmesh.h
  mesh/qgsmeshcalcnode.h
  mesh/qgsmeshcalculator.h
  mesh/qgsmeshcalcutils.h
  mesh/qgsmeshvirtualdatasetgroup.h
  mesh/qgstopologicalmesh.h
  mesh/qgsmeshadvancedediting.h
  mesh/qgsmeshforcebypolylines.h
  mesh/qgsmeshlayerlabeling.h
  mesh/qgsmeshlayerlabelprovider.h
  mesh/qgsmeshutils.h

  multimedia/qgsvideoexporter.h

  painting/qgsgeometrypaintdevice.h
  painting/qgsmaskpaintdevice.h
  painting/qgsnullpainterdevice.h
  painting/qgspaintenginehack.h
  painting/qgspainting.h
  painting/qgspicture.h

  pal/costcalculator.h
  pal/feature.h
  pal/geomfunction.h
  pal/internalexception.h
  pal/labelposition.h
  pal/layer.h
  pal/pal.h
  pal/palrtree.h
  pal/pointset.h
  pal/priorityqueue.h
  pal/problem.h
  pal/util.h
  ${PROJECT_SOURCE_DIR}/external/rtree/include/RTree.h

  pdf/qgspdfrenderer.h

  plot/qgsbarchartplot.h
  plot/qgslinechartplot.h
  plot/qgspiechartplot.h
  plot/qgsplotregistry.h
  plot/qgsplot.h
  plot/qgsvectorlayerplotdatagatherer.h

  pointcloud/qgspointcloudattribute.h
  pointcloud/qgspointcloudattributebyramprenderer.h
  pointcloud/qgspointcloudattributemodel.h
  pointcloud/qgspointcloudclassifiedrenderer.h
  pointcloud/qgspointcloudeditingindex.h
  pointcloud/qgspointcloudextentrenderer.h
  pointcloud/qgspointcloudrequest.h
  pointcloud/qgspointcloudblock.h
  pointcloud/qgspointcloudblockrequest.h
  pointcloud/qgspointcloudlayer.h
  pointcloud/qgspointcloudlayereditutils.h
  pointcloud/qgspointcloudlayerelevationproperties.h
  pointcloud/qgspointcloudlayerprofilegenerator.h
  pointcloud/qgspointcloudlayerrenderer.h
  pointcloud/qgspointcloudindex.h
  pointcloud/qgspointcloudsubindex.h
  pointcloud/qgspointclouddataprovider.h
  pointcloud/qgspointcloudrenderer.h
  pointcloud/qgspointcloudrendererregistry.h
  pointcloud/qgspointcloudrgbrenderer.h
  pointcloud/qgspointcloudlayerexporter.h
  pointcloud/qgspointcloudlayerundocommand.h

  pointcloud/expression/qgspointcloudexpression.h
  pointcloud/expression/qgspointcloudexpressionnode.h
  pointcloud/expression/qgspointcloudexpressionnodeimpl.h

  pointcloud/qgspointcloudstatscalculator.h
  pointcloud/qgspointcloudstatscalculationtask.h
  pointcloud/qgspointcloudstatistics.h

  proj/qgscelestialbody.h
  proj/qgscoordinatereferencesystem.h
  proj/qgscoordinatereferencesystemregistry.h
  proj/qgscoordinatereferencesystemutils.h
  proj/qgscoordinatetransform.h
  proj/qgscoordinatetransformcontext.h
  proj/qgsdatums.h
  proj/qgsdatumtransform.h
  proj/qgsellipsoidutils.h
  proj/qgsprojoperation.h
  proj/qgsprojutils.h
  proj/qgsprojectionfactors.h

  metadata/qgsabstractmetadatabase.h
  metadata/qgslayermetadata.h
  metadata/qgslayermetadataformatter.h
  metadata/qgslayermetadatavalidator.h
  metadata/qgsmetadatautils.h
  metadata/qgsprojectmetadata.h
  metadata/qgsabstractlayermetadataprovider.h
  metadata/qgslayermetadataproviderregistry.h

  network/qgsblockingnetworkrequest.h
  network/qgsfiledownloader.h
  network/qgsfileuploader.h
  network/qgsnetworkaccessmanager.h
  network/qgsnetworkcontentfetcher.h
  network/qgsnetworkcontentfetcherregistry.h
  network/qgsnetworkcontentfetchertask.h
  network/qgsnetworkdiskcache.h
  network/qgsnetworkreply.h
  network/qgsnetworkreplyparser.h
  network/qgsnewsfeedmodel.h
  network/qgsnewsfeedparser.h
  network/qgshttpheaders.h
  network/qgsrangerequestcache.h

  numericformats/qgsbasicnumericformat.h
  numericformats/qgsbearingnumericformat.h
  numericformats/qgscoordinatenumericformat.h
  numericformats/qgscurrencynumericformat.h
  numericformats/qgsexpressionbasednumericformat.h
  numericformats/qgsfallbacknumericformat.h
  numericformats/qgsfractionnumericformat.h
  numericformats/qgsnumericformat.h
  numericformats/qgsnumericformatregistry.h
  numericformats/qgspercentagenumericformat.h
  numericformats/qgsscientificnumericformat.h

  processing/models/qgsprocessingmodelalgorithm.h
  processing/models/qgsprocessingmodelchildalgorithm.h
  processing/models/qgsprocessingmodelchilddependency.h
  processing/models/qgsprocessingmodelchildparametersource.h
  processing/models/qgsprocessingmodelcomment.h
  processing/models/qgsprocessingmodelcomponent.h
  processing/models/qgsprocessingmodelconfig.h
  processing/models/qgsprocessingmodelfeedback.h
  processing/models/qgsprocessingmodelgroupbox.h
  processing/models/qgsprocessingmodeloutput.h
  processing/models/qgsprocessingmodelparameter.h
  processing/models/qgsprocessingmodelresult.h
  processing/qgsprocessing.h
  processing/qgsprocessingalgorithm.h
  processing/qgsprocessingalgorithm_p.h
  processing/qgsprocessingalgrunnertask.h
  processing/qgsprocessingbatch.h
  processing/qgsprocessingcontext.h
  processing/qgsprocessingdefaultstyleregistry.h
  processing/qgsprocessingfeedback.h
  processing/qgsprocessingoutputs.h
  processing/qgsprocessingmodelprovider.h
  processing/qgsprocessingparameteraggregate.h
  processing/qgsprocessingparameterdxflayers.h
  processing/qgsprocessingparameterfieldmap.h
  processing/qgsprocessingparameterheatmappixelsize.h
  processing/qgsprocessingparameterinterpolationpixelsize.h
  processing/qgsprocessingparameterinterpolationsource.h
  processing/qgsprocessingparametermeshdataset.h
  processing/qgsprocessingparameterreliefcolors.h
  processing/qgsprocessingparameters.h
  processing/qgsprocessingparametertileextentmaxzoomlist.h
  processing/qgsprocessingparametertininputlayers.h
  processing/qgsprocessingparametertype.h
  processing/qgsprocessingparametertypeimpl.h
  processing/qgsprocessingparametervectortilewriterlayers.h
  processing/qgsprocessingparameteralignrasterlayers.h
  processing/qgsprocessingpostprocessor.h
  processing/qgsprocessingprojectmodelprovider.h
  processing/qgsprocessingprovider.h
  processing/qgsprocessingregistry.h
  processing/qgsprocessingutils.h

  project/qgsproject.h
  project/qgsprojectbadlayerhandler.h
  project/qgsprojectdisplaysettings.h
  project/qgsprojectelevationproperties.h
  project/qgsprojectfiletransform.h
  project/qgsprojectgpssettings.h
  project/qgsprojectproperty.h
  project/qgsselectivemaskingsourcesetmanager.h
  project/qgsselectivemaskingsourcesetmanagermodel.h
  project/qgsprojectservervalidator.h
  project/qgsprojectstorage.h
  project/qgsprojectstorageregistry.h
  project/qgsprojectstoredobjectmanager.h
  project/qgsprojectstoredobjectmanagermodel.h
  project/qgsprojectstylesettings.h
  project/qgsprojecttimesettings.h
  project/qgsprojecttranslator.h
  project/qgsprojectutils.h
  project/qgsprojectversion.h
  project/qgsprojectviewsettings.h
  project/qgsmapviewsmanager.h

  providers/qgsabstractdbtablemodel.h
  providers/qgsabstractdatabaseproviderconnection.h
  providers/qgsabstractproviderconnection.h
  providers/qgsdataprovider.h
  providers/qgsprovidermetadata.h
  providers/qgsproviderregistry.h
  providers/qgsprovidersqlquerybuilder.h
  providers/qgsprovidersublayerdetails.h
  providers/qgsprovidersublayermodel.h
  providers/qgsprovidersublayertask.h
  providers/qgsproviderutils.h
  providers/qgsrunnableprovidercreator.h

  providers/arcgis/qgsarcgisportalutils.h
  providers/arcgis/qgsarcgisrestquery.h
  providers/arcgis/qgsarcgisrestutils.h
  providers/arcgis/qgsesriarcadeconverter.h
  providers/arcgis/qgsesriarcadescript.h
  providers/arcgis/qgsvbscript.h

  providers/gdal/qgsgdalcloudconnection.h
  providers/gdal/qgsgdalclouddataitems.h
  providers/gdal/qgsgdalprovider.h

  providers/memory/qgsmemoryfeatureiterator.h
  providers/memory/qgsmemoryprovider.h
  providers/memory/qgsmemoryproviderutils.h

  providers/meshmemory/qgsmeshmemorydataprovider.h

  providers/ogr/qgsogrlayermetadataprovider.h
  providers/ogr/qgsgeopackagedataitems.h
  providers/ogr/qgsgeopackageprojectstorage.h
  providers/ogr/qgsgeopackageproviderconnection.h
  providers/ogr/qgsgeopackagerasterwritertask.h
  providers/ogr/qgsogrconnpool.h
  providers/ogr/qgsogrdbconnection.h
  providers/ogr/qgsogrprovider.h
  providers/ogr/qgsogrproviderconnection.h
  providers/ogr/qgsogrprovidermetadata.h
  providers/ogr/qgsogrproviderutils.h
  providers/ogr/qgsogrtransaction.h

  providers/sensorthings/qgssensorthingsconnection.h
  providers/sensorthings/qgssensorthingsdataitems.h
  providers/sensorthings/qgssensorthingsfeatureiterator.h
  providers/sensorthings/qgssensorthingsprovider.h
  providers/sensorthings/qgssensorthingsshareddata.h
  providers/sensorthings/qgssensorthingsutils.h

  raster/qgsrasterattributetable.h
  raster/qgsbilinearrasterresampler.h
  raster/qgsbrightnesscontrastfilter.h
  raster/qgscliptominmaxenhancement.h
  raster/qgscolorrampshader.h
  raster/qgscontrastenhancement.h
  raster/qgscontrastenhancementfunction.h
  raster/qgscubicrasterresampler.h
  raster/qgsexiftools.h
  raster/qgshillshaderenderer.h
  raster/qgshuesaturationfilter.h
  raster/qgslinearminmaxenhancement.h
  raster/qgslinearminmaxenhancementwithclip.h
  raster/qgsmultibandcolorrenderer.h
  raster/qgspalettedrasterrenderer.h
  raster/qgsraster.h
  raster/qgsrasterbandstats.h
  raster/qgsrasterblock.h
  raster/qgsrasterchecker.h
  raster/qgsrastercontourrenderer.h
  raster/qgsrasterdataprovider.h
  raster/qgsrasterdataproviderelevationproperties.h
  raster/qgsrasterdataprovidertemporalcapabilities.h
  raster/qgsrasterdrawer.h
  raster/qgsrasterfilewriter.h
  raster/qgsrasterfilewritertask.h
  raster/qgsrasterhistogram.h
  raster/qgsrasteridentifyresult.h
  raster/qgsrasterinterface.h
  raster/qgsrasteriterator.h
  raster/qgsrasterlabeling.h
  raster/qgsrasterlayer.h
  raster/qgsrasterlayerelevationproperties.h
  raster/qgsrasterlayerprofilegenerator.h
  raster/qgsrasterlayerrenderer.h
  raster/qgsrasterlayertemporalproperties.h
  raster/qgsrasterlayerutils.h
  raster/qgsrasterminmaxorigin.h
  raster/qgsrasternuller.h
  raster/qgsrasterpipe.h
  raster/qgsrasterprojector.h
  raster/qgsrasterpyramid.h
  raster/qgsrasterrange.h
  raster/qgsrasterrenderer.h
  raster/qgsrasterrendererregistry.h
  raster/qgsrasterrendererutils.h
  raster/qgsrasterresamplefilter.h
  raster/qgsrasterresampler.h
  raster/qgsrastershader.h
  raster/qgsrastershaderfunction.h
  raster/qgsrastertransparency.h
  raster/qgsrastervectorfieldrenderer.h
  raster/qgsrastervectorfieldvaluesource.h
  raster/qgsrasterviewport.h
  raster/qgssinglebandcolordatarenderer.h
  raster/qgssinglebandgrayrenderer.h
  raster/qgssinglebandpseudocolorrenderer.h
  raster/qgsrastersinglecolorrenderer.h
  raster/qgssortedrasterblockindex.h

  scalebar/qgsdoubleboxscalebarrenderer.h
  scalebar/qgshollowscalebarrenderer.h
  scalebar/qgsnumericscalebarrenderer.h
  scalebar/qgsscalebarrenderer.h
  scalebar/qgsscalebarrendererregistry.h
  scalebar/qgsscalebarsettings.h
  scalebar/qgssingleboxscalebarrenderer.h
  scalebar/qgssteppedlinescalebarrenderer.h
  scalebar/qgsticksscalebarrenderer.h

  stac/qgsstacasset.h
  stac/qgsstaccatalog.h
  stac/qgsstaccollection.h
  stac/qgsstaccollectionlist.h
  stac/qgsstacconnection.h
  stac/qgsstaccontroller.h
  stac/qgsstacdataitems.h
  stac/qgsstacextent.h
  stac/qgsstacitemcollection.h
  stac/qgsstacitem.h
  stac/qgsstaclink.h
  stac/qgsstacobject.h
  stac/qgsstacparser.h
  stac/qgsstacprovider.h

  symbology/line_p.h
  symbology/qgs25drenderer.h
  symbology/qgsarrowsymbollayer.h

  symbology/qgscategorizedsymbolrenderer.h
  symbology/qgscategorizedsymbolutils.h
  symbology/qgscolorbrewerpalette.h
  symbology/qgscombinedstylemodel.h
  symbology/qgscptcityarchive.h
  symbology/qgsellipsesymbollayer.h
  symbology/qgsembeddedsymbolrenderer.h
  symbology/qgsfeaturerenderergenerator.h
  symbology/qgsfillsymbol.h
  symbology/qgsfillsymbollayer.h
  symbology/qgsgeometrygeneratorsymbollayer.h
  symbology/qgsgraduatedsymbolrenderer.h
  symbology/qgsheatmaprenderer.h
  symbology/qgsinterpolatedlinerenderer.h
  symbology/qgsinvertedpolygonrenderer.h
  symbology/qgslegendsymbolitem.h
  symbology/qgslinearreferencingsymbollayer.h
  symbology/qgslinesymbol.h
  symbology/qgslinesymbollayer.h
  symbology/qgsmapinfosymbolconverter.h
  symbology/qgsmarkersymbol.h
  symbology/qgsmarkersymbollayer.h
  symbology/qgsmasksymbollayer.h
  symbology/qgsmergedfeaturerenderer.h
  symbology/qgsnullsymbolrenderer.h
  symbology/qgspointclusterrenderer.h
  symbology/qgspointdisplacementrenderer.h
  symbology/qgspointdistancerenderer.h
  symbology/qgsrenderer.h
  symbology/qgsrendererrange.h
  symbology/qgsrendererregistry.h
  symbology/qgsrulebasedrenderer.h
  symbology/qgsselectivemaskingsource.h
  symbology/qgsselectivemaskingsourceset.h
  symbology/qgssinglesymbolrenderer.h
  symbology/qgsstyle.h
  symbology/qgsstyleentityvisitor.h
  symbology/qgsstylemodel.h
  symbology/qgssvgcache.h
  symbology/qgssymbol.h
  symbology/qgssymbollayer.h
  symbology/qgssymbollayerreference.h
  symbology/qgssymbollayerregistry.h
  symbology/qgssymbollayerutils.h
  symbology/qgssymbolrendercontext.h
  symbology/qgsvectorfieldsymbollayer.h
  symbology/converters/qgssymbolconverter.h
  symbology/converters/qgssymbolconverteresrirest.h
  symbology/converters/qgssymbolconvertermapboxgl.h
  symbology/converters/qgssymbolconverterogrstyle.h
  symbology/converters/qgssymbolconverterqml.h
  symbology/converters/qgssymbolconverterregistry.h
  symbology/converters/qgssymbolconvertersld.h

  textrenderer/qgsfontmanager.h
  textrenderer/qgstextbackgroundsettings.h
  textrenderer/qgstextblock.h
  textrenderer/qgstextblockformat.h
  textrenderer/qgstextbuffersettings.h
  textrenderer/qgstextcharacterformat.h
  textrenderer/qgstextdocument.h
  textrenderer/qgstextdocumentmetrics.h
  textrenderer/qgstextformat.h
  textrenderer/qgstextfragment.h
  textrenderer/qgstextmasksettings.h
  textrenderer/qgstextmetrics.h
  textrenderer/qgstextrenderer.h
  textrenderer/qgstextrendererutils.h
  textrenderer/qgstextshadowsettings.h

  tiledscene/qgscesiumimplicittiling.h
  tiledscene/qgscesiumtilesdataprovider.h
  tiledscene/qgscesiumutils.h
  tiledscene/qgsesrii3sdataprovider.h
  tiledscene/qgsgltfutils.h
  tiledscene/qgsquantizedmeshdataprovider.h
  tiledscene/qgsquantizedmeshtiles.h
  tiledscene/qgstiledsceneboundingvolume.h
  tiledscene/qgstiledsceneconnection.h
  tiledscene/qgstiledscenedataprovider.h
  tiledscene/qgstiledscenedataitems.h
  tiledscene/qgstiledsceneindex.h
  tiledscene/qgstiledscenelayer.h
  tiledscene/qgstiledscenelayerelevationproperties.h
  tiledscene/qgstiledscenelayerrenderer.h
  tiledscene/qgstiledscenenode.h
  tiledscene/qgstiledsceneprovidermetadata.h
  tiledscene/qgstiledscenerenderer.h
  tiledscene/qgstiledscenerendererregistry.h
  tiledscene/qgstiledscenerequest.h
  tiledscene/qgstiledscenetexturerenderer.h
  tiledscene/qgstiledscenetile.h
  tiledscene/qgstiledscenewireframerenderer.h

  sensor/qgssensormodel.h
  sensor/qgssensormanager.h
  sensor/qgssensorregistry.h
  sensor/qgsabstractsensor.h
  sensor/qgsiodevicesensor.h

  settings/qgssettings.h
  settings/qgssettingsentry.h
  settings/qgssettingsentrygroup.h
  settings/qgssettingsentryenumflag.h
  settings/qgssettingsentryimpl.h
  settings/qgssettingsproxy.h
  settings/qgssettingsregistry.h
  settings/qgssettingsregistrycore.h
  settings/qgssettingstree.h
  settings/qgssettingstreenode.h

  validity/qgsabstractvaliditycheck.h
  validity/qgsvaliditycheckcontext.h
  validity/qgsvaliditycheckregistry.h

  vector/qgsfielddomain.h
  vector/qgsfieldpropertycollectortask.h
  vector/qgsvectordataprovider.h
  vector/qgsvectordataprovidertemporalcapabilities.h
  vector/qgsvectorlayer.h
  vector/qgsvectorlayerref.h
  vector/qgsvectorlayercache.h
  vector/qgsvectorlayerdiagramprovider.h
  vector/qgsvectorlayereditbuffer.h
  vector/qgsvectorlayereditbuffergroup.h
  vector/qgsvectorlayereditpassthrough.h
  vector/qgsvectorlayereditutils.h
  vector/qgsvectorlayerelevationproperties.h
  vector/qgsvectorlayerexporter.h
  vector/qgsvectorlayerfeaturecounter.h
  vector/qgsvectorlayerfeatureiterator.h
  vector/qgsvectorlayerjoinbuffer.h
  vector/qgsvectorlayerjoininfo.h
  vector/qgsvectorlayerprofilegenerator.h
  vector/qgsvectorlayerrenderer.h
  vector/qgsvectorlayerselectionproperties.h
  vector/qgsvectorlayertemporalproperties.h
  vector/qgsvectorlayertools.h
  vector/qgsvectorlayertoolscontext.h
  vector/qgsvectorlayerundocommand.h
  vector/qgsvectorlayerundopassthroughcommand.h
  vector/qgsvectorlayerutils.h

  vectorfield/qgsvectorfieldarrowsettings.h
  vectorfield/qgsvectorfieldengine.h
  vectorfield/qgsvectorfieldsettings.h
  vectorfield/qgsvectorfieldstreamfield.h
  vectorfield/qgsvectorfieldstreamlinesettings.h
  vectorfield/qgsvectorfieldtraceanimationgenerator.h
  vectorfield/qgsvectorfieldtracessettings.h
  vectorfield/qgsvectorfieldvaluesource.h
  vectorfield/qgsvectorfieldwindbarbsettings.h

  vectortile/qgsarcgisvectortileservicedataprovider.h
  vectortile/qgsmapboxglstyleconverter.h
  vectortile/qgsmbtilesvectortiledataprovider.h
  vectortile/qgsvectortilebasiclabeling.h
  vectortile/qgsvectortilebasicrenderer.h
  vectortile/qgsvectortileconnection.h
  vectortile/qgsvectortiledataitems.h
  vectortile/qgsvectortiledataprovider.h
  vectortile/qgsvectortilelabeling.h
  vectortile/qgsvectortilelayer.h
  vectortile/qgsvectortilelayerrenderer.h
  vectortile/qgsvectortileloader.h
  vectortile/qgsvectortilematrixset.h
  vectortile/qgsvectortilemvtdecoder.h
  vectortile/qgsvectortilemvtencoder.h
  vectortile/qgsvectortilemvtutils.h
  vectortile/qgsvectortileprovidermetadata.h
  vectortile/qgsvectortilerenderer.h
  vectortile/qgsvectortileutils.h
  vectortile/qgsvectortilewriter.h
  vectortile/qgsvtpktiles.h
  vectortile/qgsvtpkvectortiledataprovider.h
  vectortile/qgsxyzvectortiledataprovider.h

  web/qgshtmlrendersettings.h
)

set(QPDF_COMPILE_OPTIONS)
if(HAVE_WFLAG_SUGGEST_OVERRIDE)
  list(APPEND QPDF_COMPILE_OPTIONS "-Wno-suggest-override")
endif()
if(HAVE_WFLAG_SUGGEST_DESTRUCTOR_OVERRIDE)
  list(APPEND QPDF_COMPILE_OPTIONS "-Wno-suggest-destructor-override")
endif()
if (QPDF_COMPILE_OPTIONS)
  set_source_files_properties(pdf/qgspdfrenderer.cpp PROPERTIES COMPILE_OPTIONS "${QPDF_COMPILE_OPTIONS}")
endif()

if(WITH_AUTH)
  set(QGIS_CORE_SRCS ${QGIS_CORE_SRCS}
    auth/qgsauthcertutils.cpp
    auth/qgsauthconfig.cpp
    auth/qgsauthcrypto.cpp
    auth/qgsauthconfigurationstorage.cpp
    auth/qgsauthconfigurationstorageregistry.cpp
    auth/qgsauthmethod.cpp
    auth/qgsauthmethodmetadata.cpp
    auth/qgsauthmethodregistry.cpp

    auth/qgsauthconfigurationstoragesqlite.cpp
    auth/qgsauthconfigurationstoragedb.cpp
  )

  set(QGIS_CORE_HDRS ${QGIS_CORE_HDRS}
    auth/qgsauthcertutils.h
    auth/qgsauthconfig.h
    auth/qgsauthcrypto.h
    auth/qgsauthconfigurationstorage.h
    auth/qgsauthconfigurationstorageregistry.h
    auth/qgsauthmethod.h
    auth/qgsauthmethodmetadata.h
    auth/qgsauthmethodregistry.h

    auth/qgsauthconfigurationstoragesqlite.h
    auth/qgsauthconfigurationstoragedb.h
  )
endif()

set(QGIS_CORE_PRIVATE_HDRS
  qgsexpressionsorter_p.h
  qgsfeature_p.h
  qgsfield_p.h
  qgsfields_p.h
  qgsmaplayerlistutils_p.h
  qgspolymorphicrelation_p.h
  qgsproperty_p.h
  qgsrelation_p.h
  qgsspatialindexkdbush_p.h

  dxf/qgsdxfexport_p.h

  editform/qgseditformconfig_p.h

  expression/qgsexpression_p.h

  externalstorage/qgssimplecopyexternalstorage_p.h
  externalstorage/qgshttpexternalstorage_p.h

  proj/qgscoordinatereferencesystem_p.h
  proj/qgscoordinatetransformcontext_p.h
  proj/qgscoordinatetransform_p.h

  providers/ogr/qgscplerrorhandler_p.h

  textrenderer/qgstextrenderer_p.h
)

if (HAVE_WEBENGINE)
    set(QGIS_CORE_SRCS ${QGIS_CORE_SRCS}
        web/qgswebenginepage.cpp
    )
    set(QGIS_CORE_HDRS ${QGIS_CORE_HDRS}
        web/qgswebenginepage.h
    )
endif()

if (WITH_SFCGAL)
  set(QGIS_CORE_SRCS ${QGIS_CORE_SRCS}
    geometry/qgssfcgalengine.cpp
    geometry/qgssfcgalgeometry.cpp
  )

  set(QGIS_CORE_HDRS ${QGIS_CORE_HDRS}
    geometry/qgssfcgalengine.h
    geometry/qgssfcgalgeometry.h
  )
endif()

if(MSVC)
  set_source_files_properties(
      ${CMAKE_CURRENT_BINARY_DIR}/qgsexpression_texts.cpp
      ${CMAKE_CURRENT_BINARY_DIR}/qgis_core_autogen/mocs_compilation.cpp
      expression/qgsexpressionfunction.cpp
      proj/qgscoordinatereferencesystem.cpp
      textrenderer/qgsfontmanager.cpp
      vector/qgsvectorlayer.cpp
      qgsapplication.cpp
      qgis.cpp
      PROPERTIES COMPILE_FLAGS "/bigobj"
  )
elseif(EMSCRIPTEN)
  # Use -O0 to avoid OOM and long compile times with Emscripten
  set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/qgsexpression_texts.cpp PROPERTIES
    COMPILE_FLAGS "-O0 -g0"
    SKIP_PRECOMPILE_HEADERS ON
  )
  set_source_files_properties(textrenderer/qgsfontmanager.cpp PROPERTIES
    COMPILE_FLAGS "-O0"
    SKIP_PRECOMPILE_HEADERS ON
  )
  set_source_files_properties(proj/qgscoordinatereferencesystem.cpp PROPERTIES
    COMPILE_FLAGS "-O0"
    SKIP_PRECOMPILE_HEADERS ON
  )
elseif ("${CMAKE_CXX_COMPILER_ID}" MATCHES "Clang" AND (CMAKE_BUILD_TYPE MATCHES Release OR CMAKE_BUILD_TYPE MATCHES RelWithDebInfo))
  set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/qgsexpression_texts.cpp PROPERTIES
    COMPILE_FLAGS "-O1"
    SKIP_PRECOMPILE_HEADERS ON
  )
  set_source_files_properties(proj/qgscoordinatereferencesystem.cpp PROPERTIES COMPILE_FLAGS "-mllvm -inline-threshold=128")
  set_source_files_properties(textrenderer/qgsfontmanager.cpp PROPERTIES
    COMPILE_FLAGS "-O0"
    SKIP_PRECOMPILE_HEADERS ON
  )
endif()

# Generate cpp+header file from .proto file using "protoc" tool (to support MVT encoding of vector tiles)
protobuf_generate_cpp(VECTOR_TILE_PROTO_SRCS VECTOR_TILE_PROTO_HDRS vectortile/vector_tile.proto)
set(QGIS_CORE_SRCS ${QGIS_CORE_SRCS} ${VECTOR_TILE_PROTO_SRCS})
set(QGIS_CORE_HDRS ${QGIS_CORE_HDRS} ${VECTOR_TILE_PROTO_HDRS})
if (NOT MSVC)
  # automatically generated file produces warnings (unused-parameter, unused-variable, misleading-indentation)
  set_source_files_properties(${VECTOR_TILE_PROTO_SRCS} PROPERTIES COMPILE_FLAGS -w)
endif()

# install headers

if (HAVE_OPENCL)
    set(QGIS_CORE_SRCS ${QGIS_CORE_SRCS}
        qgsopenclutils.cpp
    )
    set(QGIS_CORE_HDRS ${QGIS_CORE_HDRS}
        qgsopenclutils.h
    )
endif()

if (WITH_EPT)
  include_directories(providers/ept)

  include_directories(SYSTEM
    ${ZSTD_INCLUDE_DIR}
  )

  set(QGIS_CORE_SRCS ${QGIS_CORE_SRCS}
      providers/ept/qgseptprovider.cpp
      pointcloud/qgseptpointcloudindex.cpp
      pointcloud/qgseptpointcloudblockrequest.cpp
  )
  set(QGIS_CORE_HDRS ${QGIS_CORE_HDRS}
      providers/ept/qgseptprovider.h
      pointcloud/qgseptpointcloudindex.h
      pointcloud/qgseptpointcloudblockrequest.h
  )

  add_definitions( -DWITH_EPT )
endif()

if (WITH_COPC)
  include_directories(providers/copc)
  include_directories(providers/vpc)


  set(QGIS_CORE_SRCS ${QGIS_CORE_SRCS}
      providers/copc/qgscopcprovider.cpp
      providers/vpc/qgspointcloudsubindexloader.cpp
      providers/vpc/qgsvirtualpointcloudprovider.cpp
      pointcloud/qgscopcpointcloudindex.cpp
      pointcloud/qgscopcpointcloudblockrequest.cpp
      pointcloud/qgscachedpointcloudblockrequest.cpp
  )
  set(QGIS_CORE_HDRS ${QGIS_CORE_HDRS}
      providers/copc/qgscopcprovider.h
      providers/vpc/qgspointcloudsubindexloader.h
      providers/vpc/qgsvirtualpointcloudprovider.h
      pointcloud/qgscopcpointcloudindex.h
      pointcloud/qgscopcpointcloudblockrequest.h
      pointcloud/qgscachedpointcloudblockrequest.h
  )

  add_definitions( -DWITH_COPC )
endif()

if (WITH_EPT OR WITH_COPC)
  if (LazPerf_FOUND)
    # Use system laz-perf
    include_directories(SYSTEM
      ${LazPerf_INCLUDE_DIR}
    )
  else()
    include_directories(SYSTEM
      ${CMAKE_SOURCE_DIR}/external/lazperf/
    )

    set(LAZPERF_SRCS
      ${CMAKE_SOURCE_DIR}/external/lazperf/lazperf/charbuf.cpp
      ${CMAKE_SOURCE_DIR}/external/lazperf/lazperf/filestream.cpp
      ${CMAKE_SOURCE_DIR}/external/lazperf/lazperf/header.cpp
      ${CMAKE_SOURCE_DIR}/external/lazperf/lazperf/lazperf.cpp
      ${CMAKE_SOURCE_DIR}/external/lazperf/lazperf/readers.cpp
      ${CMAKE_SOURCE_DIR}/external/lazperf/lazperf/writers.cpp
      ${CMAKE_SOURCE_DIR}/external/lazperf/lazperf/vlr.cpp
      ${CMAKE_SOURCE_DIR}/external/lazperf/lazperf/detail/field_byte10.cpp
      ${CMAKE_SOURCE_DIR}/external/lazperf/lazperf/detail/field_byte14.cpp
      ${CMAKE_SOURCE_DIR}/external/lazperf/lazperf/detail/field_gpstime10.cpp
      ${CMAKE_SOURCE_DIR}/external/lazperf/lazperf/detail/field_nir14.cpp
      ${CMAKE_SOURCE_DIR}/external/lazperf/lazperf/detail/field_point10.cpp
      ${CMAKE_SOURCE_DIR}/external/lazperf/lazperf/detail/field_point14.cpp
      ${CMAKE_SOURCE_DIR}/external/lazperf/lazperf/detail/field_rgb10.cpp
      ${CMAKE_SOURCE_DIR}/external/lazperf/lazperf/detail/field_rgb14.cpp
    )

    set(QGIS_CORE_SRCS ${QGIS_CORE_SRCS} ${LAZPERF_SRCS})

    set(LAZPERF_COMPILE_OPTIONS)
    if(HAVE_WFLAG_SUGGEST_OVERRIDE)
      list(APPEND LAZPERF_COMPILE_OPTIONS "-Wno-suggest-override")
    endif()
    if(HAVE_WFLAG_SUGGEST_DESTRUCTOR_OVERRIDE)
      list(APPEND LAZPERF_COMPILE_OPTIONS "-Wno-suggest-destructor-override")
    endif()
    if (LAZPERF_COMPILE_OPTIONS)
      set_source_files_properties(${LAZPERF_SRCS} PROPERTIES COMPILE_OPTIONS "${LAZPERF_COMPILE_OPTIONS}")
    endif()

  endif()

  set(QGIS_CORE_SRCS ${QGIS_CORE_SRCS}
      pointcloud/qgseptdecoder.cpp
      pointcloud/qgslazdecoder.cpp
      pointcloud/qgslazinfo.cpp
      pointcloud/qgscopcupdate.cpp
  )
  set(QGIS_CORE_HDRS ${QGIS_CORE_HDRS}
      pointcloud/qgseptdecoder.h
      pointcloud/qgslazdecoder.h
      pointcloud/qgslazinfo.h
      pointcloud/qgscopcupdate.h
  )
endif()

if(WITH_INTERNAL_SPATIALINDEX)
  set(SIDX_SRCS
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/capi/BoundsQuery.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/capi/CountVisitor.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/capi/CustomStorage.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/capi/DataStream.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/capi/Error.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/capi/IdVisitor.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/capi/Index.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/capi/LeafQuery.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/capi/ObjVisitor.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/capi/Utility.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/capi/sidx_api.cc

    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/mvrtree/Index.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/mvrtree/Leaf.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/mvrtree/MVRTree.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/mvrtree/Node.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/mvrtree/Statistics.cc

    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/tprtree/Index.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/tprtree/Leaf.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/tprtree/Node.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/tprtree/Statistics.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/tprtree/TPRTree.cc

    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/rtree/BulkLoader.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/rtree/Index.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/rtree/Leaf.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/rtree/Node.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/rtree/RTree.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/rtree/Statistics.cc

    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/spatialindex/Ball.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/spatialindex/LineSegment.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/spatialindex/MovingPoint.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/spatialindex/MovingRegion.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/spatialindex/Point.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/spatialindex/Region.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/spatialindex/SpatialIndexImpl.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/spatialindex/TimePoint.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/spatialindex/TimeRegion.cc

    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/storagemanager/Buffer.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/storagemanager/DiskStorageManager.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/storagemanager/MemoryStorageManager.cc
    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/storagemanager/RandomEvictionsBuffer.cc

    ${CMAKE_SOURCE_DIR}/external/spatialindex/src/tools/Tools.cc
  )

  check_function_exists(srand48 HAVE_SRAND48)
  check_function_exists(gettimeofday HAVE_GETTIMEOFDAY)
  check_function_exists(memset HAVE_MEMSET)
  check_function_exists(memcpy HAVE_MEMCPY)
  check_function_exists(bcopy HAVE_BCOPY)

  set(SIDX_COMPILE_OPTIONS)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    list(APPEND SIDX_COMPILE_OPTIONS "-Wno-type-limits" "-Wno-extra" "-Wno-overloaded-virtual")
  endif()

  if(HAVE_WFLAG_SUGGEST_OVERRIDE)
    list(APPEND SIDX_COMPILE_OPTIONS "-Wno-suggest-override")
  endif()
  if(HAVE_WFLAG_SUGGEST_DESTRUCTOR_OVERRIDE)
    list(APPEND SIDX_COMPILE_OPTIONS "-Wno-suggest-destructor-override")
  endif()
  if (SIDX_COMPILE_OPTIONS)
    set_source_files_properties(${SIDX_SRCS} PROPERTIES COMPILE_OPTIONS "${SIDX_COMPILE_OPTIONS}")
  endif()

  if(HAVE_SRAND48)
    set_source_files_properties(${SIDX_SRCS} PROPERTIES COMPILE_FLAGS -DHAVE_SRAND48=1)
  else()
    set(SIDX_SRCS ${SIDX_SRCS}
      ${CMAKE_SOURCE_DIR}/external/spatialindex/src/tools/rand48.cc
    )
  endif()

  if(HAVE_GETTIMEOFDAY)
    set_source_files_properties(${SIDX_SRCS} PROPERTIES COMPILE_FLAGS -DHAVE_GETTIMEOFDAY=1)
  endif()

  if(HAVE_BZERO)
    set_source_files_properties(${SIDX_SRCS} PROPERTIES COMPILE_FLAGS -DDHAVE_BZERO=1)
  endif()

  if(HAVE_MEMSET)
    set_source_files_properties(${SIDX_SRCS} PROPERTIES COMPILE_FLAGS -DHAVE_MEMSET=1)
  endif()

  if(HAVE_MEMCPY)
    set_source_files_properties(${SIDX_SRCS} PROPERTIES COMPILE_FLAGS -DHAVE_MEMCPY=1)
  endif()

  if(HAVE_BCOPY)
    set_source_files_properties(${SIDX_SRCS} PROPERTIES COMPILE_FLAGS -DHAVE_BCOPY=1)
  endif()

  set(QGIS_CORE_SRCS ${QGIS_CORE_SRCS} ${SIDX_SRCS})
endif()

if (APPLE)
  # Libtasn1 is for DER-encoded PKI ASN.1 parsing/extracting workarounds
  include_directories(SYSTEM
    ${LIBTASN1_INCLUDE_DIR}
  )
endif()

#for PAL classes
if (WIN32)
    add_definitions(-D_HAVE_WINDOWS_H_)
else()
    add_definitions(-D_HAVE_PTHREAD_)
endif()

# Test data dir for QgsRenderChecker
add_definitions(-DTEST_DATA_DIR="${TEST_DATA_DIR}")

set(IMAGE_RCCS ../../images/images.qrc)

#############################################################
# qgis_core library
include_directories(${CMAKE_CURRENT_BINARY_DIR})

add_library(qgis_core ${LIBRARY_TYPE} ${QGIS_CORE_SRCS} ${QGIS_CORE_HDRS} ${QGIS_CORE_PRIVATE_HDRS} ${IMAGE_RCCS})
if(QGISPOSTFIX)
  set_target_properties(qgis_core PROPERTIES
    RUNTIME_OUTPUT_NAME qgis_core${QGISPOSTFIX}
    LIBRARY_OUTPUT_NAME qgis_core${QGISPOSTFIX}
  )
endif()

if(USE_PRECOMPILED_HEADERS)
  target_precompile_headers(qgis_core PRIVATE $<$<COMPILE_LANGUAGE:CXX>:qgis.h>)
endif()

set_target_properties(qgis_core PROPERTIES UNITY_BUILD ${ENABLE_UNITY_BUILDS})

# Exclude below files because they include tiny_gltf.h with different #define settings
set_source_files_properties(tiledscene/qgsgltfutils.cpp
                            tiledscene/qgsquantizedmeshtiles.cpp
                            tiledscene/qgstiledscenelayerrenderer.cpp
                            PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON)

# Add meshoptimizer
if(WITH_INTERNAL_MESHOPTIMIZER)
  target_sources(qgis_core PRIVATE
    ${CMAKE_SOURCE_DIR}/external/meshOptimizer/simplifier.cpp
  )

  target_include_directories(qgis_core PRIVATE
    ${CMAKE_SOURCE_DIR}/external/meshOptimizer
  )
else()
  find_package(meshoptimizer CONFIG REQUIRED)
  target_link_libraries(qgis_core meshoptimizer::meshoptimizer)
endif()

# require c++20
target_compile_features(qgis_core PUBLIC cxx_std_20)

# Exiv still uses std::auto_ptr
if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  target_compile_definitions(qgis_core PUBLIC _LIBCPP_ENABLE_CXX17_REMOVED_AUTO_PTR)
endif()
if (MSVC)
  target_compile_definitions(qgis_core PUBLIC _HAS_AUTO_PTR_ETC=1)
endif()

target_include_directories(qgis_core SYSTEM PUBLIC
  ${LIBZIP_INCLUDE_DIRS}
  ${SPATIALINDEX_INCLUDE_DIR} # before GEOS for case-insensitive filesystems
  ${Protobuf_INCLUDE_DIRS}
  ${ZLIB_INCLUDE_DIRS}
)
if(WITH_AUTH)
  target_include_directories(qgis_core SYSTEM PUBLIC
    ${QCA_INCLUDE_DIR}
  )
endif()

target_include_directories(qgis_core PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_BINARY_DIR}
  3d
  3d/materials
  actions
  annotations
  auth
  browser
  callouts
  classification
  diagram
  dxf
  editform
  effects
  elevation
  expression
  externalstorage
  fieldformatter
  geometry
  geocoding
  gps
  graph
  labeling
  labeling/rules
  layertree
  layout
  locator
  maprenderer
  mesh
  metadata
  multimedia
  network
  numericformats
  painting
  pal
  pdf
  plot
  pointcloud
  pointcloud/expression
  processing
  processing/models
  proj
  project
  providers
  providers/arcgis
  providers/memory
  providers/gdal
  providers/ogr
  providers/meshmemory
  providers/sensorthings
  raster
  renderer
  scalebar
  settings
  sensor
  stac
  symbology
  symbology/converters
  textrenderer
  tiledscene
  validity
  vector
  vectorfield
  vectortile
  web
  ${CMAKE_SOURCE_DIR}/external/delaunator-cpp
  ${CMAKE_SOURCE_DIR}/external/kdbush/include
  ${CMAKE_SOURCE_DIR}/external/nanoarrow/include
  ${CMAKE_SOURCE_DIR}/external/nmea
  ${CMAKE_SOURCE_DIR}/external/rtree/include
  ${CMAKE_SOURCE_DIR}/external/tinygltf
  ${CMAKE_SOURCE_DIR}/external/freespa
  ${CMAKE_SOURCE_DIR}/external/earcut
)

if (WITH_PDF4QT)
  target_include_directories(qgis_core PRIVATE
    ${CMAKE_SOURCE_DIR}/external/PDF4QT/Pdf4QtLibCore/sources)
    target_link_libraries(qgis_core Pdf4QtLibCore)
endif()

if (WITH_EPT)
  target_include_directories(qgis_core PUBLIC
    ${CMAKE_SOURCE_DIR}/src/core/providers/ept)
endif()

if(HAVE_GSL)
  target_link_libraries(qgis_core GSL::gsl)
endif()

if (WITH_COPC)
  target_include_directories(qgis_core PUBLIC
    ${CMAKE_SOURCE_DIR}/src/core/providers/copc
    ${CMAKE_SOURCE_DIR}/src/core/providers/vpc)
endif()

if (WITH_GEOGRAPHICLIB)
  target_include_directories(qgis_core PRIVATE
     ${GeographicLib_INCLUDE_DIR})
endif()

find_package(${QT_VERSION_BASE} COMPONENTS Multimedia REQUIRED)

GENERATE_EXPORT_HEADER(
  qgis_core
  BASE_NAME CORE
  EXPORT_FILE_NAME qgis_core.h
)

set(QGIS_CORE_HDRS ${QGIS_CORE_HDRS} ${CMAKE_CURRENT_BINARY_DIR}/qgis_core.h)

if(ENABLE_MODELTEST)
  target_link_libraries(qgis_core ${QT_VERSION_BASE}::Test)
endif()

if (NOT WITH_INTERNAL_POLY2TRI)
   target_link_libraries(qgis_core poly2tri::poly2tri)
endif()

if(HAVE_OPENCL)
  target_link_libraries(qgis_core OpenCL::OpenCL)
endif()

if(WITH_INTERNAL_NLOHMANN_JSON)
  install(FILES ${CMAKE_SOURCE_DIR}/external/nlohmann/nlohmann/json_fwd.hpp DESTINATION ${QGIS_INCLUDE_DIR}/nlohmann)
  install(FILES ${CMAKE_SOURCE_DIR}/external/nlohmann/nlohmann/detail/abi_macros.hpp DESTINATION ${QGIS_INCLUDE_DIR}/nlohmann/detail)
endif()

#generate unversioned libs for android
if (NOT ANDROID)
  set_target_properties(qgis_core PROPERTIES
    VERSION ${COMPLETE_VERSION}
    SOVERSION ${COMPLETE_VERSION}
    )
endif()

# make sure to create qgsversion.h before compiling
add_dependencies(qgis_core version)

# because of htonl
if (WIN32)
  find_library(SETUPAPI_LIBRARY NAMES setupapi PATHS $ENV{LIB})
  find_library(VERSION_LIBRARY NAMES version PATHS $ENV{LIB})
  target_link_libraries(qgis_core wsock32 ${SETUPAPI_LIBRARY} dbghelp ${VERSION_LIBRARY})
endif()

if (APPLE)
  target_link_libraries(qgis_core ${LIBTASN1_LIBRARY})
endif()

# SQLite::SQLite3 has been deprecated since CMake 4.3
if(NOT TARGET SQLite3::SQLite3)
  add_library(SQLite3::SQLite3 ALIAS SQLite::SQLite3)
endif()

target_link_libraries(qgis_core
  ${QT_VERSION_BASE}::Core
  ${QT_VERSION_BASE}::Gui
  ${QT_VERSION_BASE}::Xml
  ${QT_VERSION_BASE}::Widgets
  ${QT_VERSION_BASE}::Svg
  ${QT_VERSION_BASE}::Network
  ${QT_VERSION_BASE}::Sql
  ${QT_VERSION_BASE}::Concurrent
  ${QT_VERSION_BASE}::Multimedia
  GEOS::geos_c
  GDAL::GDAL
  EXPAT::EXPAT
  SQLite3::SQLite3
  ${LIBZIP_LIBRARY}
  $<TARGET_NAME_IF_EXISTS:protobuf::libprotobuf-lite>
  ${ZLIB_LIBRARIES}
  PROJ::proj
  nlohmann_json::nlohmann_json
)

if(WITH_TBB)
   target_link_libraries(qgis_core TBB::tbb)
endif()

if(WITH_QTPOSITIONING)
  target_link_libraries(qgis_core
    ${QT_VERSION_BASE}::Positioning
  )
endif()

if(WITH_EXIV2)
  target_link_libraries(qgis_core
    exiv2lib
  )
endif()

if(WITH_AUTH)
  target_link_libraries(qgis_core
    ${QCA_LIBRARY}
  )
endif()

if(NOT WITH_INTERNAL_SPATIALINDEX)
  target_link_libraries(qgis_core ${SPATIALINDEX_LIBRARY})
endif()

target_link_libraries(qgis_core
  Qt6Keychain::Qt6Keychain
)

if (WITH_QTPRINTER)
  target_link_libraries(qgis_core ${QT_VERSION_BASE}::PrintSupport)
endif()

if (WITH_DRACO)
  target_link_libraries(qgis_core ${DRACO_LIBRARY})
endif()

if (WITH_TRACY)
  target_link_libraries(qgis_core Tracy::TracyClient)
endif()

if (WITH_SPATIALITE)
  target_link_libraries(qgis_core spatialite::spatialite)
endif()

target_link_libraries(qgis_core Qt6::Core5Compat)

if (WITH_EPT)
  target_link_libraries(qgis_core
    ${ZSTD_LIBRARY}
  )
endif()

if (WITH_EPT OR WITH_COPC)
  if (LazPerf_FOUND)
    target_link_libraries(qgis_core ${LazPerf_LIBRARY})
  endif()
endif()

if (WITH_PDAL)
  target_link_libraries(qgis_core
    ${PDAL_LIBRARIES}
  )
endif()

if (WITH_SFCGAL)
  target_link_libraries(qgis_core
    SFCGAL::SFCGAL
  )
endif()

if (WITH_GEOGRAPHICLIB)
  target_link_libraries(qgis_core
    ${GeographicLib_LIBRARIES}
  )
endif()

if (WITH_QTWEBENGINE)
    target_link_libraries(qgis_core
      ${QT_VERSION_BASE}::WebEngineCore
    )
endif()

if (FORCE_STATIC_LIBS)
  target_link_libraries(qgis_core
    provider_wms_a
    provider_wcs_a
    provider_delimitedtext_a
    provider_arcgisfeatureserver_a
    provider_arcgismapserver_a
  )
  if (HAVE_SPATIALITE)
    target_link_libraries(qgis_core
      provider_spatialite_a
      provider_wfs_a
      provider_virtuallayer_a
    )
  endif()
  if (HAVE_POSTGRESQL)
    target_link_libraries(qgis_core
      provider_postgres_a
    )
  endif()

  if (WITH_AUTH)
    target_link_libraries(qgis_core
      authmethod_apiheader_a
      authmethod_awss3_a
      authmethod_basic_a
      authmethod_esritoken_a
      authmethod_identcert_a
      authmethod_maptilerhmacsha256_a
      authmethod_pkipaths_a
      authmethod_pkcs12_a
      authmethod_planetary_computer_a
    )
    if(WITH_OAUTH2_PLUGIN)
      target_link_libraries(qgis_core authmethod_oauth2_a)
    endif()
  endif()
endif()

if (WITH_QTSERIALPORT)
  target_link_libraries(qgis_core
    ${QT_VERSION_BASE}::SerialPort
  )
endif()

target_compile_definitions(qgis_core PRIVATE "QT_NO_FOREACH")
target_compile_definitions(qgis_core PRIVATE "CMAKE_SOURCE_DIR=\"${CMAKE_SOURCE_DIR}\"")

# clang-tidy
if(CLANG_TIDY_EXE)
  set_target_properties(
    qgis_core PROPERTIES
    CXX_CLANG_TIDY "${DO_CLANG_TIDY}"
  )
endif()

# install
if(NOT QGIS_MAC_BUNDLE)
  install(FILES ${QGIS_CORE_HDRS} DESTINATION ${QGIS_INCLUDE_DIR})
endif()

install(TARGETS qgis_core
  RUNTIME DESTINATION ${QGIS_BIN_DIR}
  LIBRARY DESTINATION ${QGIS_LIB_DIR}
  ARCHIVE DESTINATION ${QGIS_LIB_DIR})
