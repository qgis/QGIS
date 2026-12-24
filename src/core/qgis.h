/***************************************************************************
                          qgis.h - QGIS namespace
                             -------------------
    begin                : Sat Jun 30 2002
    copyright            : (C) 2002 by Gary E.Sherman
    email                : sherman at mrcc.com
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef QGIS_H
#define QGIS_H


#include <cfloat>
#include <cmath>
#include <memory>

#include "qgis_core.h"
#include "qgis_sip.h"

#include <QMetaEnum>
#include <QString>
#include <QTimeZone>

using namespace Qt::StringLiterals;

#ifdef SIP_RUN
// clang-format off
% ModuleHeaderCode
#include <qgis.h>
% End

% ModuleCode
int QgisEvent = QEvent::User + 1;
% End
// clang-format on
#endif

#ifndef SIP_RUN
// qHash implementation for scoped enum type
// https://gitlab.com/frostasm/programming-knowledge-base/-/snippets/20120
#define QHASH_FOR_CLASS_ENUM( T )                                                     \
  inline size_t qHash( const T &t, size_t seed )                                      \
  {                                                                                   \
    return ::qHash( static_cast<typename std::underlying_type<T>::type>( t ), seed ); \
  }
#endif

  /**
 * \ingroup core
 * \brief Provides global constants and enumerations for use throughout the application.
 */
  class CORE_EXPORT Qgis
{
    Q_GADGET
    Q_CLASSINFO( "RegisterEnumClassesUnscoped", "false" )

  public:
    /**
     * Version string.
     *
     * \since QGIS 3.12
     */
    static QString version();

    /**
     * Version number used for comparing versions using the "Check QGIS Version" function
     *
     * \since QGIS 3.12
     */
    static int versionInt();

    /**
     * Release name
     *
     * \since QGIS 3.12
     */
    static QString releaseName();

    //! The development version
    static const char *QGIS_DEV_VERSION;

    /**
     * The development version
     *
     * \since QGIS 3.12
     */
    static QString devVersion();

    // Enumerations
    //

    /**
     * Authentication configuration storage capabilities.
     *
     * \since QGIS 3.40
     */
    enum class AuthConfigurationStorageCapability : int SIP_ENUM_BASETYPE( IntFlag )
    {
      ClearStorage = 1 << 0, //!< Can clear all configurations from storage

      ReadConfiguration = 1 << 1,   //!< Can read an authentication configuration
      UpdateConfiguration = 1 << 2, //!< Can update an authentication configuration
      DeleteConfiguration = 1 << 3, //!< Can delete an authentication configuration
      CreateConfiguration = 1 << 4, //!< Can create a new authentication configuration

      ReadCertificateIdentity = 1 << 5,   //!< Can read a certificate identity
      UpdateCertificateIdentity = 1 << 6, //!< Can update a certificate identity
      DeleteCertificateIdentity = 1 << 7, //!< Can delete a certificate identity
      CreateCertificateIdentity = 1 << 8, //!< Can create a new certificate identity

      ReadSslCertificateCustomConfig = 1 << 9,    //!< Can read a SSL certificate custom config
      UpdateSslCertificateCustomConfig = 1 << 10, //!< Can update a SSL certificate custom config
      DeleteSslCertificateCustomConfig = 1 << 11, //!< Can delete a SSL certificate custom config
      CreateSslCertificateCustomConfig = 1 << 12, //!< Can create a new SSL certificate custom config

      ReadCertificateAuthority = 1 << 13,   //!< Can read a certificate authority
      UpdateCertificateAuthority = 1 << 14, //!< Can update a certificate authority
      DeleteCertificateAuthority = 1 << 15, //!< Can delete a certificate authority
      CreateCertificateAuthority = 1 << 16, //!< Can create a new certificate authority

      ReadCertificateTrustPolicy = 1 << 17,   //!< Can read a certificate trust policy
      UpdateCertificateTrustPolicy = 1 << 18, //!< Can update a certificate trust policy
      DeleteCertificateTrustPolicy = 1 << 19, //!< Can delete a certificate trust policy
      CreateCertificateTrustPolicy = 1 << 20, //!< Can create a new certificate trust policy

      ReadMasterPassword = 1 << 21,   //!< Can read the master password
      UpdateMasterPassword = 1 << 22, //!< Can update the master password
      DeleteMasterPassword = 1 << 23, //!< Can delete the master password
      CreateMasterPassword = 1 << 24, //!< Can create a new master password

      ReadSetting = 1 << 25,   //!< Can read the authentication settings
      UpdateSetting = 1 << 26, //!< Can update the authentication setting
      DeleteSetting = 1 << 27, //!< Can delete the authentication setting
      CreateSetting = 1 << 28, //!< Can create a new authentication setting

    };
    Q_ENUM( AuthConfigurationStorageCapability )

    /**
     *  Authentication configuration storage capabilities
     *  \since QGIS 3.40
     */
    Q_DECLARE_FLAGS( AuthConfigurationStorageCapabilities, AuthConfigurationStorageCapability )
    Q_FLAG( AuthConfigurationStorageCapabilities )

    /**
     * \brief Level for messages
     * This will be used both for message log and message bar in application.
     */
    enum MessageLevel
    {
      Info = 0,     //!< Information message
      Warning = 1,  //!< Warning message
      Critical = 2, //!< Critical/error message
      Success = 3,  //!< Used for reporting a successful operation
      NoLevel = 4,  //!< No level
    };
    Q_ENUM( MessageLevel )

    /**
     * \brief Format of log message
     *
     * \since QGIS 4.0. Prior to QGIS 4.0 this was available as QgsMessageOutput.MessageType
     */
    enum class StringFormat SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsMessageOutput, MessageType ) : int
    {
      PlainText SIP_MONKEYPATCH_COMPAT_NAME( MessageText ), //!< Text message
      Html SIP_MONKEYPATCH_COMPAT_NAME( MessageHtml ),      //!< HTML message
    };
    Q_ENUM( StringFormat )

    /**
     * \brief Flags controlling behavior of network requests.
     *
     * \since QGIS 4.0
     */
    enum class NetworkRequestFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      DisableMessageLogging = 1 << 0, //!< If present, indicates that no message logging should be performed when network errors are encountered
    };
    Q_ENUM( NetworkRequestFlag )

    /**
     * \brief Flags controlling behavior of network requests.
     *
     * \since QGIS 3.40
     */
    Q_DECLARE_FLAGS( NetworkRequestFlags, NetworkRequestFlag )
    Q_FLAG( NetworkRequestFlags )

    /**
     * Types of layers that can be added to a map
     *
     * \since QGIS 3.30. Prior to 3.30 this was available as QgsMapLayerType.
     */
    enum class LayerType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsMapLayer, LayerType ) : int
    {
      Vector SIP_MONKEYPATCH_COMPAT_NAME( VectorLayer ),         //!< Vector layer
      Raster SIP_MONKEYPATCH_COMPAT_NAME( RasterLayer ),         //!< Raster layer
      Plugin SIP_MONKEYPATCH_COMPAT_NAME( PluginLayer ),         //!< Plugin based layer
      Mesh SIP_MONKEYPATCH_COMPAT_NAME( MeshLayer ),             //!< Mesh layer. Added in QGIS 3.2
      VectorTile SIP_MONKEYPATCH_COMPAT_NAME( VectorTileLayer ), //!< Vector tile layer. Added in QGIS 3.14
      Annotation SIP_MONKEYPATCH_COMPAT_NAME( AnnotationLayer ), //!< Contains freeform, georeferenced annotations. Added in QGIS 3.16
      PointCloud SIP_MONKEYPATCH_COMPAT_NAME( PointCloudLayer ), //!< Point cloud layer. Added in QGIS 3.18
      Group SIP_MONKEYPATCH_COMPAT_NAME( GroupLayer ),           //!< Composite group layer. Added in QGIS 3.24
      TiledScene,                                                //!< Tiled scene layer. Added in QGIS 3.34
    };
    Q_ENUM( LayerType )

    /**
     * Filter for layers
     *
     * \since QGIS 3.34. Prior to 3.34 this was available as QgsMapLayerProxyModel::Filter.
     */
    enum class LayerFilter SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsMapLayerProxyModel, Filter ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      RasterLayer = 1,
      NoGeometry = 2,
      PointLayer = 4,
      LineLayer = 8,
      PolygonLayer = 16,
      HasGeometry = PointLayer | LineLayer | PolygonLayer,
      VectorLayer = NoGeometry | HasGeometry,
      PluginLayer = 32,
      WritableLayer = 64,
      MeshLayer = 128,                                                                                                                           //!< QgsMeshLayer \since QGIS 3.6
      VectorTileLayer = 256,                                                                                                                     //!< QgsVectorTileLayer \since QGIS 3.14
      PointCloudLayer = 512,                                                                                                                     //!< QgsPointCloudLayer \since QGIS 3.18
      AnnotationLayer = 1024,                                                                                                                    //!< QgsAnnotationLayer \since QGIS 3.22
      TiledSceneLayer = 2048,                                                                                                                    //!< QgsTiledSceneLayer \since QGIS 3.34
      All = RasterLayer | VectorLayer | PluginLayer | MeshLayer | VectorTileLayer | PointCloudLayer | AnnotationLayer | TiledSceneLayer,         //!< All layers
      SpatialLayer = RasterLayer | HasGeometry | PluginLayer | MeshLayer | VectorTileLayer | PointCloudLayer | AnnotationLayer | TiledSceneLayer //!< All spatial layers. \since QGIS 3.24
    };
    Q_DECLARE_FLAGS( LayerFilters, LayerFilter )
    Q_FLAG( LayerFilters )


    /**
     * Flags for layer item capabilities
     *
     *  \since QGIS 4.40
     */
    enum class LayerItemCapability : int SIP_ENUM_BASETYPE( IntFlag )
    {
      AddComments = 1 << 0, //!< Comments can be added to the layer item
    };
    Q_ENUM( LayerItemCapability )

    /**
     * Flags for layer item capabilities
     *
     * \since QGIS 4.40
     */
    Q_DECLARE_FLAGS( LayerItemCapabilities, LayerItemCapability )
    Q_FLAG( LayerItemCapabilities )

    /**
     * Flags for loading layer styles.
     *
     * \since QGIS 3.38
     */
    enum class LoadStyleFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      IgnoreMissingStyleErrors
      = 1 << 0, //!< If the style is missing, then don't flag it as an error. This flag can be used when the caller is not certain that a style exists, and accordingly a failure to find the style does not indicate an issue with loading the style itself.
    };
    Q_ENUM( LoadStyleFlag )

    /**
     * Flags for loading layer styles.
     *
     * \since QGIS 3.38
     */
    Q_DECLARE_FLAGS( LoadStyleFlags, LoadStyleFlag )
    Q_FLAG( LoadStyleFlags )

    /**
     * Result of loading a layer style.
     *
     * \since QGIS 4.6
     */
    enum class StyleLoadResult : int
    {
      Failed,   //!< Failed to apply a style
      NotFound, //!< Style was not found
      Success   //!< Style applied successfully
    };
    Q_ENUM( StyleLoadResult )

    /**
     * The WKB type describes the number of dimensions a geometry has
     *
     * - Point
     * - LineString
     * - Polygon
     *
     * as well as the number of dimensions for each individual vertex
     *
     * - X (always)
     * - Y (always)
     * - Z (optional)
     * - M (measurement value, optional)
     *
     * it also has values for multi types, collections, unknown geometry,
     * null geometry, no geometry and curve support.
     *
     * These classes of geometry are often used for data sources to
     * communicate what kind of geometry should be expected for a given
     * geometry field. It is also used for tools or algorithms to decide
     * if they should be available for a given geometry type or act in
     * a different mode.
     *
     * \note Prior to 3.30 this was available as QgsWkbTypes.Type.
     *
     * \since QGIS 3.30
     */
    enum class WkbType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsWkbTypes, Type ) : quint32
    {
      Unknown = 0,                 //!< Unknown
      Point = 1,                   //!< Point
      LineString = 2,              //!< LineString
      Polygon = 3,                 //!< Polygon
      Triangle = 17,               //!< Triangle
      MultiPoint = 4,              //!< MultiPoint
      MultiLineString = 5,         //!< MultiLineString
      MultiPolygon = 6,            //!< MultiPolygon
      GeometryCollection = 7,      //!< GeometryCollection
      CircularString = 8,          //!< CircularString
      CompoundCurve = 9,           //!< CompoundCurve
      CurvePolygon = 10,           //!< CurvePolygon
      MultiCurve = 11,             //!< MultiCurve
      MultiSurface = 12,           //!< MultiSurface
      PolyhedralSurface = 15,      //!< PolyhedralSurface \since QGIS 3.40
      TIN = 16,                    //!< TIN \since QGIS 3.40
      NurbsCurve = 21,             //!< NurbsCurve \since QGIS 4.0
      NoGeometry = 100,            //!< No geometry
      PointZ = 1001,               //!< PointZ
      LineStringZ = 1002,          //!< LineStringZ
      PolygonZ = 1003,             //!< PolygonZ
      TriangleZ = 1017,            //!< TriangleZ
      MultiPointZ = 1004,          //!< MultiPointZ
      MultiLineStringZ = 1005,     //!< MultiLineStringZ
      MultiPolygonZ = 1006,        //!< MultiPolygonZ
      GeometryCollectionZ = 1007,  //!< GeometryCollectionZ
      CircularStringZ = 1008,      //!< CircularStringZ
      CompoundCurveZ = 1009,       //!< CompoundCurveZ
      CurvePolygonZ = 1010,        //!< CurvePolygonZ
      MultiCurveZ = 1011,          //!< MultiCurveZ
      MultiSurfaceZ = 1012,        //!< MultiSurfaceZ
      PolyhedralSurfaceZ = 1015,   //!< PolyhedralSurfaceZ
      TINZ = 1016,                 //!< TINZ
      NurbsCurveZ = 1021,          //!< NurbsCurveZ \since QGIS 4.0
      PointM = 2001,               //!< PointM
      LineStringM = 2002,          //!< LineStringM
      PolygonM = 2003,             //!< PolygonM
      TriangleM = 2017,            //!< TriangleM
      MultiPointM = 2004,          //!< MultiPointM
      MultiLineStringM = 2005,     //!< MultiLineStringM
      MultiPolygonM = 2006,        //!< MultiPolygonM
      GeometryCollectionM = 2007,  //!< GeometryCollectionM
      CircularStringM = 2008,      //!< CircularStringM
      CompoundCurveM = 2009,       //!< CompoundCurveM
      CurvePolygonM = 2010,        //!< CurvePolygonM
      MultiCurveM = 2011,          //!< MultiCurveM
      MultiSurfaceM = 2012,        //!< MultiSurfaceM
      PolyhedralSurfaceM = 2015,   //!< PolyhedralSurfaceM
      TINM = 2016,                 //!< TINM
      NurbsCurveM = 2021,          //!< NurbsCurveM \since QGIS 4.0
      PointZM = 3001,              //!< PointZM
      LineStringZM = 3002,         //!< LineStringZM
      PolygonZM = 3003,            //!< PolygonZM
      MultiPointZM = 3004,         //!< MultiPointZM
      MultiLineStringZM = 3005,    //!< MultiLineStringZM
      MultiPolygonZM = 3006,       //!< MultiPolygonZM
      GeometryCollectionZM = 3007, //!< GeometryCollectionZM
      CircularStringZM = 3008,     //!< CircularStringZM
      CompoundCurveZM = 3009,      //!< CompoundCurveZM
      CurvePolygonZM = 3010,       //!< CurvePolygonZM
      MultiCurveZM = 3011,         //!< MultiCurveZM
      MultiSurfaceZM = 3012,       //!< MultiSurfaceZM
      PolyhedralSurfaceZM = 3015,  //!< PolyhedralSurfaceM
      TINZM = 3016,                //!< TINZM
      TriangleZM = 3017,           //!< TriangleZM
      NurbsCurveZM = 3021,         //!< NurbsCurveZM \since QGIS 4.0
      Point25D = 0x80000001,       //!< Point25D
      LineString25D,               //!< LineString25D
      Polygon25D,                  //!< Polygon25D
      MultiPoint25D,               //!< MultiPoint25D
      MultiLineString25D,          //!< MultiLineString25D
      MultiPolygon25D              //!< MultiPolygon25D
    };
    Q_ENUM( WkbType )

    /**
     * The geometry types are used to group Qgis::WkbType in a
     * coarse way.
     *
     * \note Prior to 3.30 this was available as QgsWkbTypes.GeometryType.
     *
     * \since QGIS 3.30
     */
    enum class GeometryType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsWkbTypes, GeometryType ) : int
    {
      Point SIP_MONKEYPATCH_COMPAT_NAME( PointGeometry ),     //!< Points
      Line SIP_MONKEYPATCH_COMPAT_NAME( LineGeometry ),       //!< Lines
      Polygon SIP_MONKEYPATCH_COMPAT_NAME( PolygonGeometry ), //!< Polygons
      Unknown SIP_MONKEYPATCH_COMPAT_NAME( UnknownGeometry ), //!< Unknown types
      Null SIP_MONKEYPATCH_COMPAT_NAME( NullGeometry ),       //!< No geometry
    };
    Q_ENUM( GeometryType )

    /**
     * Raster data types.
     * This is modified and extended copy of GDALDataType.
     */
    enum class DataType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( Qgis, DataType ) : int
    {
      UnknownDataType = 0,      //!< Unknown or unspecified type
      Byte = 1,                 //!< Eight bit unsigned integer (quint8)
      Int8 = 14,                //!< Eight bit signed integer (qint8) (added in QGIS 3.30)
      UInt16 = 2,               //!< Sixteen bit unsigned integer (quint16)
      Int16 = 3,                //!< Sixteen bit signed integer (qint16)
      UInt32 = 4,               //!< Thirty two bit unsigned integer (quint32)
      Int32 = 5,                //!< Thirty two bit signed integer (qint32)
      Float32 = 6,              //!< Thirty two bit floating point (float)
      Float64 = 7,              //!< Sixty four bit floating point (double)
      CInt16 = 8,               //!< Complex Int16
      CInt32 = 9,               //!< Complex Int32
      CFloat32 = 10,            //!< Complex Float32
      CFloat64 = 11,            //!< Complex Float64
      ARGB32 = 12,              //!< Color, alpha, red, green, blue, 4 bytes the same as QImage::Format_ARGB32
      ARGB32_Premultiplied = 13 //!< Color, alpha, red, green, blue, 4 bytes  the same as QImage::Format_ARGB32_Premultiplied
    };
    Q_ENUM( DataType )

    /**
     * Capture technique.
     *
     * \since QGIS 3.26
     */
    enum class CaptureTechnique : int
    {
      StraightSegments, //!< Default capture mode - capture occurs with straight line segments
      CircularString,   //!< Capture in circular strings
      Streaming,        //!< Streaming points digitizing mode (points are automatically added as the mouse cursor moves).
      Shape,            //!< Digitize shapes.
      PolyBezier,       //!< Digitizes poly-Bézier curves with anchors and tangent handles (curve passes through anchor points). \since QGIS 4.0
      NurbsCurve,       //!< Digitizes NURBS curves with control points (curve is attracted to but does not pass through control points). \since QGIS 4.0
    };
    Q_ENUM( CaptureTechnique )


    /**
     * Vector layer type flags.
     *
     * \since QGIS 3.24
     */
    enum class VectorLayerTypeFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      SqlQuery = 1 << 0 //!< SQL query layer
    };
    Q_ENUM( VectorLayerTypeFlag )
    //! Vector layer type flags
    Q_DECLARE_FLAGS( VectorLayerTypeFlags, VectorLayerTypeFlag )
    Q_FLAG( VectorLayerTypeFlags )

    /**
     * Authorisation to run script embedded in projects
     * \since QGIS 3.40
     */
    enum class EmbeddedScriptMode SIP_MONKEYPATCH_SCOPEENUM_UNNEST( Qgis, PythonMacroMode ) : int
    {
      Never = 0,             //!< Embedded scripts never run
      Ask = 1,               //!< User is prompted before running scripts
      SessionOnly = 2,       //!< Only during this session (only used prior to QGIS 4.0)
      Always = 3,            //!< Embedded scripts are always run
      NotForThisSession = 4, //!< Embedded scripts will not be run for this session (only used prior to QGIS 4.0)
      NeverAsk = 5,          //!< The user is never prompted, embedded scripts are only run on trusted projects and folders \since QGIS 4.0
    };
    Q_ENUM( EmbeddedScriptMode )

    /**
     * Type of Python Embedded in projects
     * \since QGIS 3.40
     */
    enum class EmbeddedScriptType : int
    {
      Macro = 0,              //!< Project macros
      ExpressionFunction = 1, //!< Expression functions
      Action = 2,             //!< Map layers' action \since QGIS 4.0
      FormInitCode = 3,       //!< Attribute forms' initiation code \since QGIS 4.0
    };
    Q_ENUM( EmbeddedScriptType )

    /**
     * Project trust status
     * \since QGIS 4.0
     */
    enum class ProjectTrustStatus : int
    {
      Undetermined = 0, //!< The project trust has not yet been determined by the user
      Trusted = 1,      //!< The project has been determined by the user as trusted
      Untrusted = 2,    //!< The project has been determined by the user as untrusted
    };
    Q_ENUM( ProjectTrustStatus )

    /**
     * Flags which control data provider construction.
     *
     * \note Prior to QGIS 3.40 this was available as QgsDataProvider::ReadFlag
     *
     * \since QGIS 3.40
     */
    enum class DataProviderReadFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsDataProvider, ReadFlag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      TrustDataSource SIP_MONKEYPATCH_COMPAT_NAME( FlagTrustDataSource )
      = 1 << 0, //!< Trust datasource config (primary key unicity, geometry type and srid, etc). Improves provider load time by skipping expensive checks like primary key unicity, geometry type and srid and by using estimated metadata on data load \since QGIS 3.16
      SkipFeatureCount = 1 << 1, //!< Make featureCount() return -1 to indicate unknown, and subLayers() to return a unknown feature count as well. Since QGIS 3.18. Only implemented by OGR provider at time of writing.
      LoadDefaultStyle SIP_MONKEYPATCH_COMPAT_NAME( FlagLoadDefaultStyle ) = 1 << 2, //!< Reset the layer's style to the default for the datasource
      SkipGetExtent = 1 << 3,                                                        //!< Skip the extent from provider
      SkipFullScan = 1 << 4,                                                         //!< Skip expensive full scan on files (i.e. on delimited text) \since QGIS 3.24
      ForceReadOnly = 1 << 5,                                                        //!< Open layer in a read-only mode \since QGIS 3.28
      SkipCredentialsRequest
      = 1 << 6, //!< Skip credentials if the provided one are not valid, let the provider be invalid, avoiding to block the thread creating the provider if it is not the main thread \since QGIS 3.32
      ParallelThreadLoading = 1 << 7, //!< Provider is created in a parallel thread than the one where it will live \since QGIS 3.32.1
    };
    Q_ENUM( DataProviderReadFlag )

    /**
     * Flags which control data provider construction.
     *
     * \note Prior to QGIS 3.40 this was available as QgsDataProvider::ReadFlags
     *
     * \since QGIS 3.40
     */
    Q_DECLARE_FLAGS( DataProviderReadFlags, DataProviderReadFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsDataProvider, ReadFlags )
    Q_FLAG( DataProviderReadFlags )

    // TODO QGIS 5 -- remove NoCapabilities and rely on VectorProviderCapabilities() instead

    /**
     * Vector data provider capabilities.
     *
     * \note Prior to QGIS 3.40 this was available as QgsVectorDataProvider::Capability
     *
     * \since QGIS 3.40
     */
    enum class VectorProviderCapability SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsVectorDataProvider, Capability ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      NoCapabilities = 0, //!< Provider has no capabilities
      AddFeatures = 1, //!< Allows adding features
      DeleteFeatures = 1 <<  1, //!< Allows deletion of features
      ChangeAttributeValues = 1 <<  2, //!< Allows modification of attribute values
      AddAttributes = 1 <<  3, //!< Allows addition of new attributes (fields)
      DeleteAttributes = 1 <<  4, //!< Allows deletion of attributes (fields)
      CreateSpatialIndex = 1 <<  6, //!< Allows creation of spatial index
      SelectAtId = 1 <<  7, //!< Fast access to features using their ID
      ChangeGeometries = 1 <<  8, //!< Allows modifications of geometries
      SelectEncoding = 1 << 13, //!< Allows user to select encoding
      CreateAttributeIndex = 1 << 12, //!< Can create indexes on provider's fields
      SimplifyGeometries = 1 << 14, //!< Supports simplification of geometries on provider side according to a distance tolerance
      SimplifyGeometriesWithTopologicalValidation = 1 << 15, //!< Supports topological simplification of geometries on provider side according to a distance tolerance
      TransactionSupport = 1 << 16, //!< Supports transactions
      CircularGeometries = 1 << 17, //!< Supports circular geometry types (circularstring, compoundcurve, curvepolygon)
      ChangeFeatures = 1 << 18, //!< Supports joint updates for attributes and geometry. Providers supporting this should still define ChangeGeometries | ChangeAttributeValues.
      RenameAttributes = 1 << 19, //!< Supports renaming attributes (fields) \since QGIS 2.16
      FastTruncate = 1 << 20, //!< Supports fast truncation of the layer (removing all features) \since QGIS 3.0
      ReadLayerMetadata = 1 << 21, //!< Provider can read layer metadata from data store. Since QGIS 3.0. See QgsDataProvider::layerMetadata()
      WriteLayerMetadata = 1 << 22, //!< Provider can write layer metadata to the data store. Since QGIS 3.0. See QgsDataProvider::writeLayerMetadata()
      CancelSupport = 1 << 23, //!< Supports interruption of pending queries from a separated thread \since QGIS 3.2
      CreateRenderer = 1 << 24, //!< Provider can create feature renderers using backend-specific formatting information. Since QGIS 3.2. See QgsVectorDataProvider::createRenderer().
      CreateLabeling = 1 << 25, //!< Provider can set labeling settings using backend-specific formatting information. Since QGIS 3.6. See QgsVectorDataProvider::createLabeling().
      ReloadData = 1 << 26, //!< Provider is able to force reload data
      FeatureSymbology = 1 << 27, //!< Provider is able retrieve embedded symbology associated with individual features \since QGIS 3.20
      CacheData = 1 << 28, //!< Provider caches source data and should force provider data reloads when dependent layers are committed \since QGIS 4.2
      ReadFieldDomains = 1 << 29, //!< Provider can read field domains and their properties \since QGIS 4.2
      EditingCapabilities = AddFeatures | DeleteFeatures | ChangeAttributeValues | ChangeGeometries | AddAttributes | DeleteAttributes | RenameAttributes, //!< Bitmask of all editing capabilities
    };
    Q_ENUM( VectorProviderCapability )

    /**
     * Vector data provider capabilities.
     *
     * \note Prior to QGIS 3.40 this was available as QgsVectorDataProvider::Capabilities
     *
     * \since QGIS 3.40
     */
    Q_DECLARE_FLAGS( VectorProviderCapabilities, VectorProviderCapability ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsVectorDataProvider, Capabilities )
    Q_FLAG( VectorProviderCapabilities )

    /**
     * \ingroup core
     * \brief Actions to take when attempting to create a layer on an existing datasource
     * \since QGIS 4.2
     */
   enum class CreateLayerActionOnExisting : int
   {
     Abort, //!< Abort the creation on detecting an existing layer.
     CreateOrOverwriteFile, //!< Create or overwrite whole file. For existing file-based datasources the entire datasource will be deleted, including all other layers in it. For non file-based datasources this is treated the same as CreateOrOverwriteLayer.
     CreateOrOverwriteLayer, //!< Create or overwrite existing layer only. For existing file-based datasources other layers in the datasource will be untouched.
   };
    Q_ENUM( CreateLayerActionOnExisting )

    /**
     * \ingroup core
     * \brief Enumeration of feature count states
     * \since QGIS 3.20
     */
    enum class FeatureCountState SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsVectorDataProvider, FeatureCountState ) : int
    {
      Uncounted = -2,    //!< Feature count not yet computed
      UnknownCount = -1, //!< Provider returned an unknown feature count
    };
    Q_ENUM( FeatureCountState )

    /**
     * Enumeration of spatial index presence states.
     *
     * \note Prior to QGIS 3.36 this was available as QgsFeatureSource::SpatialIndexPresence
     * \since QGIS 3.36
     */
    enum class SpatialIndexPresence SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsFeatureSource, SpatialIndexPresence ) : int
    {
      Unknown SIP_MONKEYPATCH_COMPAT_NAME( SpatialIndexUnknown ) = 0,       //!< Spatial index presence cannot be determined, index may or may not exist
      NotPresent SIP_MONKEYPATCH_COMPAT_NAME( SpatialIndexNotPresent ) = 1, //!< No spatial index exists for the source
      Present SIP_MONKEYPATCH_COMPAT_NAME( SpatialIndexPresent ) = 2,       //!< A valid spatial index exists for the source
    };
    Q_ENUM( SpatialIndexPresence )

    /**
     * Possible return value for QgsFeatureSource::hasFeatures() to determine if a source is empty.
     *
     * It is implemented as a three-value logic, so it can return if
     * there are features available for sure, if there are no features
     * available for sure or if there might be features available but
     * there is no guarantee for this.
     *
     * \note Prior to QGIS 3.36 this was available as QgsFeatureSource::FeatureAvailability
     * \since QGIS 3.36
     */
    enum class FeatureAvailability SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsFeatureSource, FeatureAvailability ) : int
    {
      NoFeaturesAvailable = 0, //!< There are certainly no features available in this source
      FeaturesAvailable,       //!< There is at least one feature available in this source
      FeaturesMaybeAvailable   //!< There may be features available in this source
    };
    Q_ENUM( FeatureAvailability )

    /**
     * Attribute editing capabilities which may be supported by vector data providers.
     *
     * \since QGIS 3.32
     */
    enum class VectorDataProviderAttributeEditCapability : int SIP_ENUM_BASETYPE( IntFlag )
    {
      EditAlias = 1 << 0,   //!< Allows editing aliases
      EditComment = 1 << 1, //!< Allows editing comments
    };

    Q_ENUM( VectorDataProviderAttributeEditCapability )

    /**
     * Attribute editing capabilities which may be supported by vector data providers.
     *
     * \since QGIS 3.32
     */
    Q_DECLARE_FLAGS( VectorDataProviderAttributeEditCapabilities, VectorDataProviderAttributeEditCapability )
    Q_FLAG( VectorDataProviderAttributeEditCapabilities )

    /**
     * \brief Symbol types
     * \since QGIS 3.20
     */
    enum class SymbolType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsSymbol, SymbolType ) : int
    {
      Marker, //!< Marker symbol
      Line,   //!< Line symbol
      Fill,   //!< Fill symbol
      Hybrid  //!< Hybrid symbol
    };
    Q_ENUM( SymbolType )

    /**
     * \brief Scale methods
     *
     * \since QGIS 3.20
     */
    enum class ScaleMethod SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsSymbol, ScaleMethod ) : int
    {
      ScaleArea,    //!< Calculate scale by the area
      ScaleDiameter //!< Calculate scale by the diameter
    };
    Q_ENUM( ScaleMethod )

    /**
     * Types of settings entries
     * \since QGIS 3.26
     */
    enum class SettingsType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsSettingsEntryBase, SettingsType ) : int
    {
      Custom,     //!< Custom implementation
      Variant,    //!< Generic variant
      String,     //!< String
      StringList, //!< List of strings
      VariantMap, //!< Map of strings
      Bool,       //!< Boolean
      Integer,    //!< Integer
      Double,     //!< Double precision number
      EnumFlag,   //!< Enum or Flag
      Color       //!< Color
    };
    Q_ENUM( SettingsType )

    /**
     * Type of tree node
     * \since QGIS 3.30
     */
    enum class SettingsTreeNodeType
    {
      Root,      //!< Root Node
      Standard,  //!< Normal Node
      NamedList, //!< Named List Node
    };
    Q_ENUM( SettingsTreeNodeType )

    /**
     * Options for named list nodes
     * \since QGIS 3.30
     */
    enum class SettingsTreeNodeOption : int SIP_ENUM_BASETYPE( IntFlag )
    {
      NamedListSelectedItemSetting = 1 << 0, //!< Creates a setting to store which is the current item
    };

    Q_ENUM( SettingsTreeNodeOption )
    Q_DECLARE_FLAGS( SettingsTreeNodeOptions, SettingsTreeNodeOption )
    Q_FLAG( SettingsTreeNodeOptions )

    /**
     * Property types
     *
     * \note Prior to QGIS 3.36 this was available as QgsProperty::Type
     *
     * \since QGIS 3.36
     */
    enum class PropertyType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProperty, Type ) : int
    {
      Invalid SIP_MONKEYPATCH_COMPAT_NAME( InvalidProperty ),            //!< Invalid (not set) property
      Static SIP_MONKEYPATCH_COMPAT_NAME( StaticProperty ),              //!< Static property
      Field SIP_MONKEYPATCH_COMPAT_NAME( FieldBasedProperty ),           //!< Field based property
      Expression SIP_MONKEYPATCH_COMPAT_NAME( ExpressionBasedProperty ), //!< Expression based property
    };
    Q_ENUM( PropertyType )

    /**
     * \brief SLD export options
     *
     * \since QGIS 3.30
     */
    enum class SldExportOption : int SIP_ENUM_BASETYPE( IntFlag )
    {
      NoOptions = 0, //!< Default SLD export
      Svg = 1 << 0,  //!< Export complex styles to separate SVG files for better compatibility with OGC servers
      Png = 1 << 1,  //!< Export complex styles to separate PNG files for better compatibility with OGC servers
    };
    Q_ENUM( SldExportOption )
    Q_DECLARE_FLAGS( SldExportOptions, SldExportOption )
    Q_FLAG( SldExportOptions )

    /**
     * \brief SLD export vendor extensions, allow the use of vendor extensions when exporting to SLD.
     *
     * \since QGIS 3.30
     */
    enum class SldExportVendorExtension : int SIP_ENUM_BASETYPE( IntFlag )
    {
      NoVendorExtension = 0,             //!< No vendor extensions
      GeoServerVendorExtension = 1 << 1, //!< Use GeoServer vendor extensions when required
      DeegreeVendorExtension = 1 << 2,   //!< Use Deegree vendor extensions when required
    };
    Q_ENUM( SldExportVendorExtension )


    /**
     * Settings options
     * \since QGIS 3.26
     */
    enum class SettingsOption : int SIP_ENUM_BASETYPE( IntFlag )
    {
      SaveFormerValue = 1 << 1,   //!< Save the former value of the settings
      SaveEnumFlagAsInt = 1 << 2, //!< The enum/flag will be saved as an integer value instead of text
    };
    Q_ENUM( SettingsOption )
    Q_DECLARE_FLAGS( SettingsOptions, SettingsOption )
    Q_FLAG( SettingsOptions )

    /**
     * SnappingMode defines on which layer the snapping is performed
     * \since QGIS 3.26
     */
    enum class SnappingMode SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsSnappingConfig, SnappingMode ) : int
    {
      ActiveLayer = 1,           //!< On the active layer
      AllLayers = 2,             //!< On all vector layers
      AdvancedConfiguration = 3, //!< On a per layer configuration basis
    };
    Q_ENUM( SnappingMode )

    /**
     * SnappingTypeFlag defines on what object the snapping is performed
     * \since QGIS 3.26
     */
    enum class SnappingType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsSnappingConfig, SnappingTypes ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      NoSnap SIP_MONKEYPATCH_COMPAT_NAME( NoSnapFlag ) = 0,                        //!< No snapping
      Vertex SIP_MONKEYPATCH_COMPAT_NAME( VertexFlag ) = 1 << 0,                   //!< On vertices
      Segment SIP_MONKEYPATCH_COMPAT_NAME( SegmentFlag ) = 1 << 1,                 //!< On segments
      Area SIP_MONKEYPATCH_COMPAT_NAME( AreaFlag ) = 1 << 2,                       //!< On Area
      Centroid SIP_MONKEYPATCH_COMPAT_NAME( CentroidFlag ) = 1 << 3,               //!< On centroid
      MiddleOfSegment SIP_MONKEYPATCH_COMPAT_NAME( MiddleOfSegmentFlag ) = 1 << 4, //!< On Middle segment
      LineEndpoint SIP_MONKEYPATCH_COMPAT_NAME( LineEndpointFlag ) = 1 << 5,       //!< Start or end points of lines, or first vertex in polygon rings only \since QGIS 3.20
    };
    Q_ENUM( SnappingType )
    //! Snapping types
    Q_DECLARE_FLAGS( SnappingTypes, SnappingType ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsSnappingConfig, SnappingTypeFlag )
    Q_FLAG( SnappingTypes )

    /**
     * \brief Flags controlling behavior of symbols during rendering
     *
     * \since QGIS 3.20
     */
    enum class SymbolRenderHint SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsSymbol, RenderHint ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      DynamicRotation = 1 << 1, //!< Rotation of symbol may be changed during rendering and symbol should not be cached
      IsSymbolLayerSubSymbol = 1 << 2, //!< Symbol is being rendered as a sub-symbol of a QgsSymbolLayer \since QGIS 3.38
      ForceVectorRendering = 1 << 3, //!< Symbol must be rendered using vector methods, and optimisations like pre-rendered images must be disabled \since QGIS 3.40
      ExcludeSymbolBuffers = 1 << 4, //!< Do not render symbol buffers. \since QGIS 3.40
    };
    Q_ENUM( SymbolRenderHint )
    //! Symbol render hints
    Q_DECLARE_FLAGS( SymbolRenderHints, SymbolRenderHint ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsSymbol, RenderHints )
    Q_FLAG( SymbolRenderHints )

    /**
     * Symbol converter capabilities.
     *
     * \since QGIS 4.2
     */
    enum class SymbolConverterCapability : int SIP_ENUM_BASETYPE( IntFlag )
    {
      ReadSymbol = 1 << 0, //!< Allows reading symbols from variants
      WriteSymbol = 1 << 1, //!< Allows writing symbols to variants
    };

    Q_ENUM( SymbolConverterCapability )

    /**
     * Symbol converter capabilities.
     *
     * \since QGIS 4.2
     */
    Q_DECLARE_FLAGS( SymbolConverterCapabilities, SymbolConverterCapability )
    Q_FLAG( SymbolConverterCapabilities )

    /**
     * \brief Modes for handling how symbol and text entity rotation is handled when maps are rotated.
     *
     * \since QGIS 3.32
     */
    enum class SymbolRotationMode : int
    {
      RespectMapRotation, //!< Entity is rotated along with the map
      IgnoreMapRotation,  //!< Entity ignores map rotation
    };
    Q_ENUM( SymbolRotationMode )


    /**
     * Marker symbol horizontal anchor points.
     *
     * \note Prior to QGIS 3.44 this was available as QgsMarkerSymbolLayer::HorizontalAnchorPoint
     * \since QGIS 3.44
     */
    enum class HorizontalAnchorPoint SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsMarkerSymbolLayer, HorizontalAnchorPoint ) : int
    {
      Left,                                          //!< Align to left side of symbol
      Center SIP_MONKEYPATCH_COMPAT_NAME( HCenter ), //!< Align to horizontal center of symbol
      Right,                                         //!< Align to right side of symbol
    };
    Q_ENUM( HorizontalAnchorPoint )

    /**
     * Marker symbol vertical anchor points.
     *
     * \note Prior to QGIS 3.44 this was available as QgsMarkerSymbolLayer::VerticalAnchorPoint
     * \since QGIS 3.44
     */
    enum class VerticalAnchorPoint SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsMarkerSymbolLayer, VerticalAnchorPoint ) : int
    {
      Top,                                           //!< Align to top of symbol
      Center SIP_MONKEYPATCH_COMPAT_NAME( VCenter ), //!< Align to vertical center of symbol
      Bottom,                                        //!< Align to bottom of symbol
      Baseline, //!< Align to baseline of symbol, e.g. font baseline for font marker symbol layers. Treated as Bottom if no baseline is available for the symbol layer type. \since QGIS 3.44
    };
    Q_ENUM( VerticalAnchorPoint )

    /**
     * \brief Flags controlling behavior of vector feature renderers.
     *
     * \since QGIS 3.40
     */
    enum class FeatureRendererFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      AffectsLabeling = 1 << 0, //!< If present, indicates that the renderer will participate in the map labeling problem
    };
    Q_ENUM( FeatureRendererFlag )

    /**
     * \brief Flags controlling behavior of vector feature renderers.
     *
     * \since QGIS 3.40
     */
    Q_DECLARE_FLAGS( FeatureRendererFlags, FeatureRendererFlag )
    Q_FLAG( FeatureRendererFlags )

    /**
     * \brief Flags controlling behavior of symbols
     *
     * \since QGIS 3.20
     */
    enum class SymbolFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      RendererShouldUseSymbolLevels = 1 << 0, //!< If present, indicates that a QgsFeatureRenderer using the symbol should use symbol levels for best results
      AffectsLabeling = 1 << 1,               //!< If present, indicates that the symbol will participate in the map labeling problem \since QGIS 3.40
    };
    Q_ENUM( SymbolFlag )
    //! Symbol flags
    Q_DECLARE_FLAGS( SymbolFlags, SymbolFlag )
    Q_FLAG( SymbolFlags )

    /**
     * Flags for controlling how symbol preview images are generated.
     *
     * \since QGIS 3.20
     */
    enum class SymbolPreviewFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsSymbol, PreviewFlag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      FlagIncludeCrosshairsForMarkerSymbols = 1 << 0, //!< Include a crosshairs reference image in the background of marker symbol previews
    };
    Q_ENUM( SymbolPreviewFlag )
    //! Symbol preview flags
    Q_DECLARE_FLAGS( SymbolPreviewFlags, SymbolPreviewFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsSymbol, SymbolPreviewFlags )
    Q_FLAG( SymbolPreviewFlags )

    /**
     * \brief Flags controlling behavior of symbol layers
     *
     * \note These differ from Qgis::SymbolLayerUserFlag in that Qgis::SymbolLayerFlag flags are used to reflect the inbuilt properties
     * of a symbol layer type, whereas Qgis::SymbolLayerUserFlag are optional, user controlled flags which can be toggled
     * for a symbol layer.
     *
     * \since QGIS 3.22
     */
    enum class SymbolLayerFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      DisableFeatureClipping = 1 << 0, //!< If present, indicates that features should never be clipped to the map extent during rendering
      CanCalculateMaskGeometryPerFeature = 1 << 1, //!< If present, indicates that mask geometry can safely be calculated per feature for the symbol layer. This avoids using the entire symbol layer's mask geometry for every feature rendered, considerably simplifying vector exports and resulting in much smaller file sizes. \since QGIS 3.38
      AffectsLabeling = 1 << 2, //!< If present, indicates that the symbol layer will participate in the map labeling problem \since QGIS 3.40
    };
    Q_ENUM( SymbolLayerFlag )
    //! Symbol layer flags
    Q_DECLARE_FLAGS( SymbolLayerFlags, SymbolLayerFlag )
    Q_FLAG( SymbolLayerFlags )

    /**
     * \brief User-specified flags controlling behavior of symbol layers.
     *
     * \note These differ from Qgis::SymbolLayerFlag in that Qgis::SymbolLayerFlag flags are used to reflect the inbuilt properties
     * of a symbol layer type, whereas Qgis::SymbolLayerUserFlag are optional, user controlled flags which can be toggled
     * for a symbol layer.
     *
     * \since QGIS 3.34
     */
    enum class SymbolLayerUserFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      DisableSelectionRecoloring = 1 << 0, //!< If present, indicates that the symbol layer should not be recolored when rendering selected features
    };
    Q_ENUM( SymbolLayerUserFlag )

    /**
     * Symbol layer user flags.
     *
     * \since QGIS 3.34
     */
    Q_DECLARE_FLAGS( SymbolLayerUserFlags, SymbolLayerUserFlag )
    Q_FLAG( SymbolLayerUserFlags )

    /**
     * Browser item types.
     *
     * \since QGIS 3.20
     */
    enum class BrowserItemType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsDataItem, Type ) : int
    {
      Collection, //!< A collection of items
      Directory,  //!< Represents a file directory
      Layer,      //!< Represents a map layer
      Error,      //!< Contains an error message
      Favorites,  //!< Represents a favorite item
      Project,    //!< Represents a QGIS project
      Custom,     //!< Custom item type
      Fields,     //!< Collection of fields
      Field,      //!< Vector layer field
    };
    Q_ENUM( BrowserItemType )

    /**
     * Browser item states.
     *
     * \since QGIS 3.20
     */
    enum class BrowserItemState SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsDataItem, State ) : int
    {
      NotPopulated, //!< Children not yet created
      Populating,   //!< Creating children in separate thread (populating or refreshing)
      Populated,    //!< Children created
    };
    Q_ENUM( BrowserItemState )

    /**
     * Browser item capabilities.
     *
     * \since QGIS 3.20
     */
    enum class BrowserItemCapability SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsDataItem, Capability ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      NoCapabilities = 0, //!< Item has no capabilities
      SetCrs = 1 << 0,    //!< Can set CRS on layer or group of layers. deprecated since QGIS 3.6 -- no longer used by QGIS and will be removed in QGIS 5.0
      Fertile = 1 << 1,   //!< Can create children. Even items without this capability may have children, but cannot create them, it means that children are created by item ancestors.
      Fast = 1 << 2, //!< CreateChildren() is fast enough to be run in main thread when refreshing items, most root items (wms,wfs,wcs,postgres...) are considered fast because they are reading data only from QgsSettings
      Collapse = 1 << 3,                           //!< The collapse/expand status for this items children should be ignored in order to avoid undesired network connections (wms etc.)
      Rename = 1 << 4,                             //!< Item can be renamed
      Delete = 1 << 5,                             //!< Item can be deleted
      ItemRepresentsFile = 1 << 6,                 //!< Item's path() directly represents a file on disk \since QGIS 3.22
      RefreshChildrenWhenItemIsRefreshed = 1 << 7, //!< When the item is refreshed, all its populated children will also be refreshed in turn \since QGIS 3.26
      ReadOnly = 1 << 8,                           //!< Item is read only \since QGIS 3.40
    };
    Q_ENUM( BrowserItemCapability )
    //! Browser item capabilities
    Q_DECLARE_FLAGS( BrowserItemCapabilities, BrowserItemCapability ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsDataItem, Capabilities )
    Q_FLAG( BrowserItemCapabilities )

    /**
     * Browser item filter flags.
     *
     * \since QGIS 4.2
     */
    enum class BrowserItemFilterFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      HideWhenNotFilteringByLayerType = 1 << 0, //!< Item should be hidden from the view when no layer type filter is in place
    };
    Q_ENUM( BrowserItemFilterFlag )

    /**
     * Browser item filter flags.
     *
     * \since QGIS 4.2
     */
    Q_DECLARE_FLAGS( BrowserItemFilterFlags, BrowserItemFilterFlag )
    Q_FLAG( BrowserItemFilterFlags )

    /**
     * Capabilities for data item providers.
     *
     * \note Prior to QGIS 3.36 this was available as QgsDataProvider::DataCapability
     *
     * \since QGIS 3.36
     */
    enum class DataItemProviderCapability SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsDataProvider, DataCapability ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      NoCapabilities SIP_MONKEYPATCH_COMPAT_NAME( NoDataCapabilities ) = 0, //!< No capabilities
      Files SIP_MONKEYPATCH_COMPAT_NAME( File ) = 1,                        //!< Can provides items which corresponds to files
      Directories SIP_MONKEYPATCH_COMPAT_NAME( Dir ) = 1 << 1,              //!< Can provides items which corresponds to directories
      Databases SIP_MONKEYPATCH_COMPAT_NAME( Database ) = 1 << 2,           //!< Can provides items which corresponds to databases
      NetworkSources SIP_MONKEYPATCH_COMPAT_NAME( Net ) = 1 << 3,           //!< Network/internet source
    };
    Q_ENUM( DataItemProviderCapability )

    /**
     * Capabilities for data item providers.
     *
     * \note Prior to QGIS 3.36 this was available as QgsDataProvider::DataCapabilities
     *
     * \since QGIS 3.36
     */
    Q_DECLARE_FLAGS( DataItemProviderCapabilities, DataItemProviderCapability ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsDataProvider, DataCapabilities )
    Q_FLAG( DataItemProviderCapabilities )

    /**
     * Browser item layer types
     *
     * \since QGIS 3.20
     */
    enum class BrowserLayerType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLayerItem, LayerType ) : int
      {
      NoType, //!< No type
      Vector, //!< Generic vector layer
      Raster, //!< Raster layer
      Point, //!< Vector point layer
      Line, //!< Vector line layer
      Polygon, //!< Vector polygon layer
      TableLayer, //!< Vector non-spatial layer
      Database, //!< Database layer
      Table, //!< Database table
      Plugin, //!< Plugin based layer
      Mesh, //!< Mesh layer
      VectorTile, //!< Vector tile layer
      PointCloud, //!< Point cloud layer
      TiledScene, //!< Tiled scene layer \since QGIS 3.34
    };
    Q_ENUM( BrowserLayerType )

    /**
     * Browser directory item monitoring switches.
     *
     * \since QGIS 3.20
     */
    enum class BrowserDirectoryMonitoring : int
    {
      Default,       //!< Use default logic to determine whether directory should be monitored
      NeverMonitor,  //!< Never monitor the directory, regardless of the default logic
      AlwaysMonitor, //!< Always monitor the directory, regardless of the default logic
    };
    Q_ENUM( BrowserDirectoryMonitoring )

    /**
     * Different methods of HTTP requests
     * \since QGIS 3.22
     */
    enum class HttpMethod : int
    {
      Get = 0,  //!< GET method
      Post = 1, //!< POST method
      Head,     //!< HEAD method. \since QGIS 3.44
      Put,      //!< PUT method. \since QGIS 3.44
      Delete,   //!< DELETE method. \since QGIS 3.44
      Patch,    //!< PATCH method. \since QGIS 4.6
    };
    Q_ENUM( HttpMethod )

    /**
     * Vector layer export result codes.
     *
     * \since QGIS 3.20
     */
    enum class VectorExportResult SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsVectorLayerExporter, ExportError ) : int
    {
      Success SIP_MONKEYPATCH_COMPAT_NAME( NoError ) = 0,                                           //!< No errors were encountered
      ErrorCreatingDataSource SIP_MONKEYPATCH_COMPAT_NAME( ErrCreateDataSource ),                   //!< Could not create the destination data source
      ErrorCreatingLayer SIP_MONKEYPATCH_COMPAT_NAME( ErrCreateLayer ),                             //!< Could not create destination layer
      ErrorAttributeTypeUnsupported SIP_MONKEYPATCH_COMPAT_NAME( ErrAttributeTypeUnsupported ),     //!< Source layer has an attribute type which could not be handled by destination
      ErrorAttributeCreationFailed SIP_MONKEYPATCH_COMPAT_NAME( ErrAttributeCreationFailed ),       //!< Destination provider was unable to create an attribute
      ErrorProjectingFeatures SIP_MONKEYPATCH_COMPAT_NAME( ErrProjection ),                         //!< An error occurred while reprojecting features to destination CRS
      ErrorFeatureWriteFailed SIP_MONKEYPATCH_COMPAT_NAME( ErrFeatureWriteFailed ),                 //!< An error occurred while writing a feature to the destination
      ErrorInvalidLayer SIP_MONKEYPATCH_COMPAT_NAME( ErrInvalidLayer ),                             //!< Could not access newly created destination layer
      ErrorInvalidProvider SIP_MONKEYPATCH_COMPAT_NAME( ErrInvalidProvider ),                       //!< Could not find a matching provider key
      ErrorProviderUnsupportedFeature SIP_MONKEYPATCH_COMPAT_NAME( ErrProviderUnsupportedFeature ), //!< Provider does not support creation of empty layers
      ErrorConnectionFailed SIP_MONKEYPATCH_COMPAT_NAME( ErrConnectionFailed ),                     //!< Could not connect to destination
      UserCanceled SIP_MONKEYPATCH_COMPAT_NAME( ErrUserCanceled ),                                  //!< User canceled the export
    };
    Q_ENUM( VectorExportResult )

    /**
     * Capabilities supported by a QgsVectorFileWriter object.
     * \since QGIS 3.32
     */
    enum class VectorFileWriterCapability : int SIP_ENUM_BASETYPE( IntFlag )
    {
      FieldAliases = 1 << 0,  //!< Writer can support field aliases
      FieldComments = 1 << 2, //!< Writer can support field comments
    };
    Q_ENUM( VectorFileWriterCapability )

    /**
     * Capabilities supported by a QgsVectorFileWriter object.
     * \since QGIS 3.32
     */
    Q_DECLARE_FLAGS( VectorFileWriterCapabilities, VectorFileWriterCapability )
    Q_FLAG( VectorFileWriterCapabilities )

    /**
     * SqlLayerDefinitionCapability enum lists the arguments supported by the provider when creating SQL query layers.
     * \since QGIS 3.22
     */
    enum class SqlLayerDefinitionCapability : int SIP_ENUM_BASETYPE( IntFlag )
    {
      SubsetStringFilter = 1 << 1, //!< SQL layer definition supports subset string filter
      GeometryColumn = 1 << 2,     //!< SQL layer definition supports geometry column
      PrimaryKeys = 1 << 3,        //!< SQL layer definition supports primary keys
      UnstableFeatureIds = 1 << 4  //!< SQL layer definition supports disabling select at id
    };
    Q_ENUM( SqlLayerDefinitionCapability )
    //! SQL layer definition capabilities
    Q_DECLARE_FLAGS( SqlLayerDefinitionCapabilities, SqlLayerDefinitionCapability )
    Q_FLAG( SqlLayerDefinitionCapabilities )

    /**
     * SqlKeywordCategory enum represents the categories of the SQL keywords used by the SQL query editor.
     * \note The category has currently no usage, but it was planned for future uses.
     * \since QGIS 3.22
     */
    enum class SqlKeywordCategory : int
    {
      Keyword,    //!< SQL keyword
      Constant,   //!< SQL constant
      Function,   //!< SQL generic function
      Geospatial, //!< SQL spatial function
      Operator,   //!< SQL operator
      Math,       //!< SQL math function
      Aggregate,  //!< SQL aggregate function
      String,     //!< SQL string function
      Identifier  //!< SQL identifier
    };
    Q_ENUM( SqlKeywordCategory )

    /**
     * Drive types
     * \since QGIS 3.20
     */
    enum class DriveType : int
    {
      Unknown,   //!< Unknown type
      Invalid,   //!< Invalid path
      Removable, //!< Removable drive
      Fixed,     //!< Fixed drive
      Remote,    //!< Remote drive
      CdRom,     //!< CD-ROM
      RamDisk,   //!< RAM disk
      Cloud,     //!< Cloud storage -- files may be remote or locally stored, depending on user configuration
    };
    Q_ENUM( DriveType )

    /**
     * Enum to determine when an operation would begin
     * \since QGIS 3.22
     */
    enum class ActionStart SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsNetworkContentFetcherRegistry, FetchingMode ) : int
    {
      Deferred SIP_MONKEYPATCH_COMPAT_NAME( DownloadLater ),        //!< Do not start immediately the action
      Immediate SIP_MONKEYPATCH_COMPAT_NAME( DownloadImmediately ), //!< Action will start immediately
    };
    Q_ENUM( ActionStart )

    /**
     * Unplaced label visibility.
     *
     * \since QGIS 3.20
     */
    enum class UnplacedLabelVisibility : int
    {
      FollowEngineSetting, //!< Respect the label engine setting
      NeverShow,           //!< Never show unplaced labels, regardless of the engine setting
    };
    Q_ENUM( UnplacedLabelVisibility )

    /**
     * Label overlap handling.
     *
     * \since QGIS 3.26
     */
    enum class LabelOverlapHandling : int
    {
      PreventOverlap,         //!< Do not allow labels to overlap other labels
      AllowOverlapIfRequired, //!< Avoids overlapping labels when possible, but permit overlaps if labels for features cannot otherwise be placed
      AllowOverlapAtNoCost,   //!< Labels may freely overlap other labels, at no cost
    };
    Q_ENUM( LabelOverlapHandling )

    /**
     * Label whitespace collision handling.
     *
     * \since QGIS 4.0
     */
    enum class LabelWhitespaceCollisionHandling : int
    {
      TreatWhitespaceAsCollision, //!< Treat overlapping whitespace text in labels and whitespace overlapping obstacles as collisions
      IgnoreWhitespaceCollisions, //!< Ignore overlapping whitespace text in labels and whitespace overlapping obstacles
    };
    Q_ENUM( LabelWhitespaceCollisionHandling )

    /**
     * Label prioritization.
     *
     * \since QGIS 3.38
     */
    enum class LabelPrioritization : int
    {
      PreferCloser,           //!< Prefer closer labels, falling back to alternate positions before larger distances
      PreferPositionOrdering, //!< Prefer labels follow position ordering, falling back to more distance labels before alternate positions
    };
    Q_ENUM( LabelPrioritization )

    /**
     * Placement modes which determine how label candidates are generated for a feature.
     *
     * \note Prior to QGIS 3.26 this was available as QgsPalLayerSettings::Placement
     *
     * \since QGIS 3.26
     */
    enum class LabelPlacement SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsPalLayerSettings, Placement ) : int
    {
      AroundPoint, //!< Arranges candidates in a circle around a point (or centroid of a polygon). Applies to point or polygon layers only.
      OverPoint,   //!< Arranges candidates over a point (or centroid of a polygon), or at a preset offset from the point. Applies to point or polygon layers only.
      Line,        //!< Arranges candidates parallel to a generalised line representing the feature or parallel to a polygon's perimeter. Applies to line or polygon layers only.
      Curved,      //!< Arranges candidates following the curvature of a line feature. Applies to line layers only.
      Horizontal,  //!< Arranges horizontal candidates scattered throughout a polygon feature or along a line feature. Applies to polygon and line layers only.
      Free,        //!< Arranges candidates scattered throughout a polygon feature. Candidates are rotated to respect the polygon's orientation. Applies to polygon layers only.
      OrderedPositionsAroundPoint, //!< Candidates are placed in predefined positions around a point. Preference is given to positions with greatest cartographic appeal, e.g., top right, bottom right, etc. Applies to point layers only.
      PerimeterCurved, //!< Arranges candidates following the curvature of a polygon's boundary. Applies to polygon layers only.
      OutsidePolygons, //!< Candidates are placed outside of polygon boundaries. Applies to polygon layers only \since QGIS 3.14
    };
    Q_ENUM( LabelPlacement )

    /**
     * Modes which determine how curved labels are generated and placed.
     *
     * \since QGIS 4.0
     */
    enum class CurvedLabelMode : int
    {
      Default,                   //!< Default curved placement, characters are placed in an optimal position along the line. Glyphs are placed at regular character and word spacing.
      PlaceCharactersAtVertices, //!< Each individual character from the label text is placed such that their left-baseline position is located at a corresponding vertex from the line geometry. If the line geometry does not contain sufficient vertices for the characters present in the label text then the excess characters will be ignored.
      StretchCharacterSpacingToFitLine, //!< Increases (or decreases) the character spacing used for each label in order to fit the entire text over the actual length of the line geometry.
      StretchWordSpacingToFitLine,      //!< Increases (or decreases) the word spacing used for each label in order to fit the entire text over the actual length of the line geometry.
    };
    Q_ENUM( CurvedLabelMode )

    /**
     * Positions for labels when using the Qgis::LabelPlacement::OrderedPositionsAroundPoint placement mode.
     *
     * \note Prior to QGIS 3.26 this was available as QgsPalLayerSettings::PredefinedPointPosition
     *
     * \since QGIS 3.26
     */
    enum class LabelPredefinedPointPosition SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsPalLayerSettings, PredefinedPointPosition ) : int
    {
      TopLeft,             //!< Label on top-left of point
      TopSlightlyLeft,     //!< Label on top of point, slightly left of center
      TopMiddle,           //!< Label directly above point
      TopSlightlyRight,    //!< Label on top of point, slightly right of center
      TopRight,            //!< Label on top-right of point
      MiddleLeft,          //!< Label on left of point
      MiddleRight,         //!< Label on right of point
      BottomLeft,          //!< Label on bottom-left of point
      BottomSlightlyLeft,  //!< Label below point, slightly left of center
      BottomMiddle,        //!< Label directly below point
      BottomSlightlyRight, //!< Label below point, slightly right of center
      BottomRight,         //!< Label on bottom right of point
      OverPoint,           //!< Label directly centered over point \since QGIS 3.38
    };
    Q_ENUM( LabelPredefinedPointPosition )

    /**
     * Behavior modifier for labeling features with multi-part geometries.
     *
     * \since QGIS 4.0
     */
    enum class MultiPartLabelingBehavior : int
    {
      LabelLargestPartOnly,          //!< Place a label only on the largest part from the geometry
      LabelEveryPartWithEntireLabel, //!< Place the (same) entire label over every part from the geometry
      SplitLabelTextLinesOverParts,  //!< Splits the label text over the parts of the geometry, such that each consecutive part is labeled with the corresponding text line from the label text
    };
    Q_ENUM( MultiPartLabelingBehavior )

    /**
     * Behavior modifier for label offset and distance, only applies in some
     * label placement modes.
     *
     * \note Prior to QGIS 3.26 this was available as QgsPalLayerSettings::OffsetType
     *
     * \since QGIS 3.26
     */
    enum class LabelOffsetType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsPalLayerSettings, OffsetType ) : int
    {
      FromPoint,        //!< Offset distance applies from point geometry
      FromSymbolBounds, //!< Offset distance applies from rendered symbol bounds
    };
    Q_ENUM( LabelOffsetType )

    /**
     * Label quadrant positions
     *
     * \note Prior to QGIS 3.26 this was available as QgsPalLayerSettings::QuadrantPosition
     *
     * \since QGIS 3.26
     */
    enum class LabelQuadrantPosition SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsPalLayerSettings, QuadrantPosition ) : int
    {
      AboveLeft SIP_MONKEYPATCH_COMPAT_NAME( QuadrantAboveLeft ),   //!< Above left
      Above SIP_MONKEYPATCH_COMPAT_NAME( QuadrantAbove ),           //!< Above center
      AboveRight SIP_MONKEYPATCH_COMPAT_NAME( QuadrantAboveRight ), //!< Above right
      Left SIP_MONKEYPATCH_COMPAT_NAME( QuadrantLeft ),             //!< Left middle
      Over SIP_MONKEYPATCH_COMPAT_NAME( QuadrantOver ),             //!< Center middle
      Right SIP_MONKEYPATCH_COMPAT_NAME( QuadrantRight ),           //!< Right middle
      BelowLeft SIP_MONKEYPATCH_COMPAT_NAME( QuadrantBelowLeft ),   //!< Below left
      Below SIP_MONKEYPATCH_COMPAT_NAME( QuadrantBelow ),           //!< Below center
      BelowRight SIP_MONKEYPATCH_COMPAT_NAME( QuadrantBelowRight ), //!< Below right
    };
    Q_ENUM( LabelQuadrantPosition )

    /**
     * Line placement flags, which control how candidates are generated for a linear feature.
     *
     * \note Prior to QGIS 3.32 this was available as QgsLabeling::LinePlacementFlag
     * \since QGIS 3.32
     */
    enum class LabelLinePlacementFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLabeling, LinePlacementFlag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      OnLine = 1,    //!< Labels can be placed directly over a line feature.
      AboveLine = 2, //!< Labels can be placed above a line feature. Unless MapOrientation is also specified this mode respects the direction of the line feature, so a line from right to left labels will have labels placed placed below the line feature.
      BelowLine = 4, //!< Labels can be placed below a line feature. Unless MapOrientation is also specified this mode respects the direction of the line feature, so a line from right to left labels will have labels placed placed above the line feature.
      MapOrientation = 8, //!< Signifies that the AboveLine and BelowLine flags should respect the map's orientation rather than the feature's orientation. For example, AboveLine will always result in label's being placed above a line, regardless of the line's direction.
    };
    Q_ENUM( LabelLinePlacementFlag )

    /**
     * Line placement flags, which control how candidates are generated for a linear feature.
     *
     * \note Prior to QGIS 3.32 this was available as QgsLabeling::LinePlacementFlags
     *
     * \since QGIS 3.32
     */
    Q_DECLARE_FLAGS( LabelLinePlacementFlags, LabelLinePlacementFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsLabeling, LinePlacementFlags )
    Q_FLAG( LabelLinePlacementFlags )

    /**
     * Polygon placement flags, which control how candidates are generated for a polygon feature.
     *
     * \note Prior to QGIS 3.32 this was available as QgsLabeling::PolygonPlacementFlag
     * \since QGIS 3.32
     */
    enum class LabelPolygonPlacementFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLabeling, PolygonPlacementFlag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      AllowPlacementOutsideOfPolygon = 1 << 0, //!< Labels can be placed outside of a polygon feature
      AllowPlacementInsideOfPolygon = 1 << 1, //!< Labels can be placed inside a polygon feature
    };
    Q_ENUM( LabelPolygonPlacementFlag )

    /**
     * Polygon placement flags, which control how candidates are generated for a polygon feature.
     *
     * \note Prior to QGIS 3.32 this was available as QgsLabeling::PolygonPlacementFlags
     * \since QGIS 3.32
     */
    Q_DECLARE_FLAGS( LabelPolygonPlacementFlags, LabelPolygonPlacementFlag )
    Q_FLAG( LabelPolygonPlacementFlags )

    /**
     * Handling techniques for upside down labels.
     *
     * \note Prior to QGIS 3.26 this was available as QgsPalLayerSettings::UpsideDownLabels
     *
     * \since QGIS 3.26
     */
    enum class UpsideDownLabelHandling SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsPalLayerSettings, UpsideDownLabels ) : int
    {
      FlipUpsideDownLabels SIP_MONKEYPATCH_COMPAT_NAME( Upright ),                     //!< Upside-down labels (90 <= angle < 270) are shown upright
      AllowUpsideDownWhenRotationIsDefined SIP_MONKEYPATCH_COMPAT_NAME( ShowDefined ), //!< Show upside down when rotation is layer- or data-defined
      AlwaysAllowUpsideDown SIP_MONKEYPATCH_COMPAT_NAME( ShowAll )                     //!< Show upside down for all labels, including dynamic ones
    };
    Q_ENUM( UpsideDownLabelHandling )

    /**
     * Text alignment for multi-line labels.
     *
     * \note Prior to QGIS 3.26 this was available as QgsPalLayerSettings::MultiLineAlign
     *
     * \since QGIS 3.26
     */
    enum class LabelMultiLineAlignment SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsPalLayerSettings, MultiLineAlign ) : int
    {
      Left SIP_MONKEYPATCH_COMPAT_NAME( MultiLeft ) = 0,                   //!< Left align
      Center SIP_MONKEYPATCH_COMPAT_NAME( MultiCenter ),                   //!< Center align
      Right SIP_MONKEYPATCH_COMPAT_NAME( MultiRight ),                     //!< Right align
      FollowPlacement SIP_MONKEYPATCH_COMPAT_NAME( MultiFollowPlacement ), //!< Alignment follows placement of label, e.g., labels to the left of a feature will be drawn with right alignment
      Justify SIP_MONKEYPATCH_COMPAT_NAME( MultiJustify ),                 //!< Justified
    };
    Q_ENUM( LabelMultiLineAlignment )

    /**
     * Anchor point of label text.
     *
     * \note Prior to QGIS 4.4 this was available as QgsLabelLineSettings::AnchorTextPoint
     *
     * \since QGIS 4.4
     */
    enum class TextAnchorPoint SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLabelLineSettings, AnchorTextPoint ) : int
    {
      StartOfText,     //!< Anchor using start of text
      CenterOfText,    //!< Anchor using center of text
      EndOfText,       //!< Anchor using end of text
      FollowPlacement, //!< Automatically set the anchor point based on the line anchor point value. Values <25% of line length will use the start of text, values > 75% will use the end of text, and values in between will use the center of the text.
    };
    Q_ENUM( TextAnchorPoint )

    /**
     * Type of file filters
     *
     * Prior to QGIS 3.32 this was available as QgsProviderMetadata::FilterType
     * \since QGIS 3.32
     */
    enum class FileFilterType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProviderMetadata, FilterType ) : int
    {
      Vector SIP_MONKEYPATCH_COMPAT_NAME( FilterVector ) = 1,       //!< Vector layers
      Raster SIP_MONKEYPATCH_COMPAT_NAME( FilterRaster ),           //!< Raster layers
      Mesh SIP_MONKEYPATCH_COMPAT_NAME( FilterMesh ),               //!< Mesh layers
      MeshDataset SIP_MONKEYPATCH_COMPAT_NAME( FilterMeshDataset ), //!< Mesh datasets
      PointCloud SIP_MONKEYPATCH_COMPAT_NAME( FilterPointCloud ),   //!< Point clouds \since QGIS 3.18
      VectorTile,                                                   //!< Vector tile layers \since QGIS 3.32
      TiledScene,                                                   //!< Tiled scene layers \since QGIS 3.34
    };
    Q_ENUM( FileFilterType )

    /**
     * Flags for cleaning layer URIs.
     *
     * \since QGIS 3.42
     */
    enum class UriCleaningFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      RemoveCredentials = 1 << 0, //!< Completely remove credentials (eg passwords) from the URI. This flag is not compatible with the RedactCredentials flag.
      RedactCredentials = 1 << 1, //!< Replace the value of credentials (eg passwords) with 'xxxxxxxx'. This flag is not compatible with the RemoveCredentials flag.
    };
    Q_ENUM( UriCleaningFlag )

    /**
     * Flags for cleaning layer URIs.
     *
     * \since QGIS 3.42
     */
    Q_DECLARE_FLAGS( UriCleaningFlags, UriCleaningFlag )
    Q_FLAG( UriCleaningFlags )

    /**
     * Defines the structural levels within a data source hierarchy.
     *
     * \since QGIS 4.0
     */
    enum class SourceHierarchyLevel : int
    {
      Connection, //!< The top-level container, e.g. database connection, catalog (for remote services), or file (for file-based databases).
      Group,      //!< An intermediate logical grouping, e.g. a database schema or layer group.
      Object,     //!< Represents a specific data entity, e.g. a table, view, or layer.
    };
    Q_ENUM( SourceHierarchyLevel )

    /**
     * Flags which control how data providers will scan for sublayers in a dataset.
     *
     * \since QGIS 3.22
     */
    enum class SublayerQueryFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      FastScan = 1 << 0, //!< Indicates that the provider must scan for sublayers using the fastest possible approach -- e.g. by first checking that a uri has an extension which is known to be readable by the provider
      ResolveGeometryType = 1 << 1,             //!< Attempt to resolve the geometry type for vector sublayers
      CountFeatures = 1 << 2,                   //!< Count features in vector sublayers
      IncludeSystemTables = 1 << 3,             //!< Include system or internal tables (these are not included by default)
      OpenLayersToResolveDescriptions = 1 << 4, //!< Attempt to open layers in order to resolve layer descriptions. May be slow and should never be done in a UI blocking call. \since QGIS 4.0
    };
    //! Sublayer query flags
    Q_DECLARE_FLAGS( SublayerQueryFlags, SublayerQueryFlag )
    Q_ENUM( SublayerQueryFlag )
    Q_FLAG( SublayerQueryFlags )

    /**
     * Flags which reflect the properties of sublayers in a dataset.
     *
     * \since QGIS 3.22
     */
    enum class SublayerFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      SystemTable = 1 << 0, //!< Sublayer is a system or internal table, which should be hidden by default
    };
    //! Sublayer flags
    Q_DECLARE_FLAGS( SublayerFlags, SublayerFlag )
    Q_ENUM( SublayerFlag )
    Q_FLAG( SublayerFlags )

    /**
     * Color ramp shader interpolation methods.
     *
     * \note Prior to QGIS 3.38 this was available as QgsColorRampShader::Type
     *
     * \since QGIS 3.38
     */
    enum class ShaderInterpolationMethod SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsColorRampShader, Type ) : int
    {
      Linear SIP_MONKEYPATCH_COMPAT_NAME( Interpolated ) = 0, //!< Interpolates the color between two class breaks linearly
      Discrete = 1,                                           //!< Assigns the color of the higher class for every pixel between two class breaks
      Exact = 2,                                              //!< Assigns the color of the exact matching value in the color ramp item list
    };
    Q_ENUM( ShaderInterpolationMethod )

    /**
     * Color ramp shader classification methods.
     *
     * \note Prior to QGIS 3.38 this was available as QgsColorRampShader::ClassificationMode
     *
     * \since QGIS 3.38
     */
    enum class ShaderClassificationMethod SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsColorRampShader, ClassificationMode ) : int
    {
      Continuous = 1,    //!< Uses breaks from color palette
      EqualInterval = 2, //!< Uses equal interval
      Quantile = 3,      //!< Uses quantile (i.e. equal pixel) count
    };
    Q_ENUM( ShaderClassificationMethod )

    /**
     * Raster pipe interface roles.
     *
     * \since QGIS 3.22
     */
    enum class RasterPipeInterfaceRole SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRasterPipe, Role ) : int
    {
      Unknown SIP_MONKEYPATCH_COMPAT_NAME( UnknownRole ) = 0,             //!< Unknown role
      Provider SIP_MONKEYPATCH_COMPAT_NAME( ProviderRole ) = 1,           //!< Data provider role
      Renderer SIP_MONKEYPATCH_COMPAT_NAME( RendererRole ) = 2,           //!< Raster renderer role
      Brightness SIP_MONKEYPATCH_COMPAT_NAME( BrightnessRole ) = 3,       //!< Brightness filter role
      Resampler SIP_MONKEYPATCH_COMPAT_NAME( ResamplerRole ) = 4,         //!< Resampler role
      Projector SIP_MONKEYPATCH_COMPAT_NAME( ProjectorRole ) = 5,         //!< Projector role
      Nuller SIP_MONKEYPATCH_COMPAT_NAME( NullerRole ) = 6,               //!< Raster nuller role
      HueSaturation SIP_MONKEYPATCH_COMPAT_NAME( HueSaturationRole ) = 7, //!< Hue/saturation filter role (also applies grayscale/color inversion)
    };
    Q_ENUM( RasterPipeInterfaceRole )

    /**
     * Stage at which raster resampling occurs.
     * \since QGIS 3.22
     */
    enum class RasterResamplingStage SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRasterPipe, ResamplingStage ) : int
    {
      ResampleFilter, //!< Resampling occurs in ResamplingFilter
      Provider,       //!< Resampling occurs in Provider
    };
    Q_ENUM( RasterResamplingStage )

    /**
     * Resampling method for raster provider-level resampling.
     *
     * \note Prior to QGIS 3.42 this was available as QgsRasterDataProvider::ResamplingMethod
     *
     * \since QGIS 3.42
     */
    enum class RasterResamplingMethod SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRasterDataProvider, ResamplingMethod ) : int
    {
      Nearest,     //!< Nearest-neighbour resampling
      Bilinear,    //!< Bilinear (2x2 kernel) resampling
      Cubic,       //!< Cubic Convolution Approximation (4x4 kernel) resampling
      CubicSpline, //!< Cubic B-Spline Approximation (4x4 kernel)
      Lanczos,     //!< Lanczos windowed sinc interpolation (6x6 kernel)
      Average,     //!< Average resampling
      Mode,        //!< Mode (selects the value which appears most often of all the sampled points)
      Gauss        //!< Gauss blurring
    };
    Q_ENUM( RasterResamplingMethod )

    /**
     * Flags which control behavior of raster renderers.
     *
     * \since QGIS 3.28
     */
    enum class RasterRendererFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      InternalLayerOpacityHandling = 1 << 0, //!< The renderer internally handles the raster layer's opacity, so the default layer level opacity handling should not be applied.
      UseNoDataForOutOfRangePixels
      = 1 << 1, //!< Out of range pixels (eg those values outside of the rendered map's z range filter) should be set using additional nodata values instead of additional transparency values \since QGIS 3.38
    };

    /**
     * Flags which control behavior of raster renderers.
     *
     * \since QGIS 3.28
     */
    Q_DECLARE_FLAGS( RasterRendererFlags, RasterRendererFlag )

    Q_ENUM( RasterRendererFlag )
    Q_FLAG( RasterRendererFlags )

    /**
     * Raster renderer capabilities.
     *
     * \since QGIS 3.48
     */
    enum class RasterRendererCapability : int SIP_ENUM_BASETYPE( IntFlag )
    {
      UsesMultipleBands = 1 << 0, //!< The renderer utilizes multiple raster bands for color data (note that alpha bands are not considered for this capability)
    };
    Q_ENUM( RasterRendererCapability )

    /**
     * Raster renderer capabilities.
     *
     * \since QGIS 3.38
     */
    Q_DECLARE_FLAGS( RasterRendererCapabilities, RasterRendererCapability )
    Q_FLAG( RasterRendererCapabilities )

    /**
     * Describes the limits used to compute raster ranges (min/max values).
     *
     * \note Prior to QGIS 3.42 this was available as QgsRasterMinMaxOrigin::Limits
     *
     * \since QGIS 3.42
     */
    enum class RasterRangeLimit SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRasterMinMaxOrigin, Limits ) : int
    {
      NotSet SIP_MONKEYPATCH_COMPAT_NAME( None_ ),          //!< User defined
      MinimumMaximum SIP_MONKEYPATCH_COMPAT_NAME( MinMax ), //!< Real min-max values
      StdDev,                                               //!< Range is [ mean - stdDevFactor() * stddev, mean + stdDevFactor() * stddev ]
      CumulativeCut                                         //!< Range is [ min + cumulativeCutLower() * (max - min), min + cumulativeCutUpper() * (max - min) ]
    };
    Q_ENUM( RasterRangeLimit )

    /**
     * Describes the extent used to compute raster ranges (min/max values).
     *
     * \note Prior to QGIS 3.42 this was available as QgsRasterMinMaxOrigin::Extent
     *
     * \since QGIS 3.42
     */
    enum class RasterRangeExtent SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRasterMinMaxOrigin, Extent ) : int
    {
      WholeRaster SIP_MONKEYPATCH_COMPAT_NAME( None_ ),         //!< Whole raster is used to compute statistics
      FixedCanvas SIP_MONKEYPATCH_COMPAT_NAME( CurrentCanvas ), //!< Current extent of the canvas (at the time of computation) is used to compute statistics
      UpdatedCanvas,                                            //!< Constantly updated extent of the canvas is used to compute statistics
    };
    Q_ENUM( RasterRangeExtent )

    /**
     * Describes the accuracy used to compute raster ranges (min/max values).
     *
     * \note Prior to QGIS 3.42 this was available as QgsRasterMinMaxOrigin::StatAccuracy
     *
     * \since QGIS 3.42
     */
    enum class RasterRangeAccuracy SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRasterMinMaxOrigin, StatAccuracy ) : int
    {
      Exact,     //!< Exact statistics
      Estimated, //!< Approximated statistics
    };
    Q_ENUM( RasterRangeAccuracy )

    /**
     * \brief The RasterAttributeTableFieldUsage enum represents the usage of a Raster Attribute Table field.
     * \note Directly mapped from GDALRATFieldUsage enum values.
     * \since QGIS 3.30
     */
    enum class RasterAttributeTableFieldUsage : int
    {
      Generic = 0,    //!< Field usage Generic
      PixelCount = 1, //!< Field usage PixelCount
      Name = 2,       //!< Field usage Name
      Min = 3,        //!< Field usage Min
      Max = 4,        //!< Field usage Max
      MinMax = 5,     //!< Field usage MinMax
      Red = 6,        //!< Field usage Red
      Green = 7,      //!< Field usage Green
      Blue = 8,       //!< Field usage Blue
      Alpha = 9,      //!< Field usage Alpha
      RedMin = 10,    //!< Field usage RedMin
      GreenMin = 11,  //!< Field usage GreenMin
      BlueMin = 12,   //!< Field usage BlueMin
      AlphaMin = 13,  //!< Field usage AlphaMin
      RedMax = 14,    //!< Field usage RedMax
      GreenMax = 15,  //!< Field usage GreenMax
      BlueMax = 16,   //!< Field usage BlueMax
      AlphaMax = 17,  //!< Field usage AlphaMax
      MaxCount        //!< Not used by QGIS: GDAL Maximum GFU value (equals to GFU_AlphaMax+1 currently)
    };
    Q_ENUM( RasterAttributeTableFieldUsage )

    /**
     * \brief The RasterAttributeTableType enum represents the type of RAT.
     *  note Directly mapped from GDALRATTableType enum values.
     * \since QGIS 3.30
     */
    enum class RasterAttributeTableType : int
    {
      Thematic = 0,
      Athematic = 1
    };
    Q_ENUM( RasterAttributeTableType )

    /**
     * Raster file export types.
     *
     * Prior to QGIS 3.32 this was available as QgsRasterFileWriter::Mode
     * \since QGIS 3.32
     */
    enum class RasterExportType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRasterFileWriter, Mode ) : int
    {
      Raw = 0,                                               //!< Raw data
      RenderedImage SIP_MONKEYPATCH_COMPAT_NAME( Image ) = 1 //!< Rendered image
    };
    Q_ENUM( RasterExportType )

    /**
     * Raster file export results.
     *
     * Prior to QGIS 3.32 this was available as QgsRasterFileWriter::WriterError
     * \since QGIS 3.32
     */
    enum class RasterFileWriterResult SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRasterFileWriter, WriterError ) : int
    {
      Success SIP_MONKEYPATCH_COMPAT_NAME( NoError ) = 0,                            //!< Successful export
      SourceProviderError = 1,                                                       //!< Source data provider error
      DestinationProviderError SIP_MONKEYPATCH_COMPAT_NAME( DestProviderError ) = 2, //!< Destination data provider error
      CreateDatasourceError = 3,                                                     //!< Data source creation error
      WriteError = 4,                                                                //!< Write error
      NoDataConflict = 5,                                                            //!< Internal error if a value used for 'no data' was found in input
      Canceled SIP_MONKEYPATCH_COMPAT_NAME( WriteCanceled ) = 6,                     //!< Writing was manually canceled
    };
    Q_ENUM( RasterFileWriterResult )

    /**
     * Type of error that can occur during mesh frame editing.
     *
     * \since QGIS 3.22
     */
    enum class MeshEditingErrorType : int
    {
      NoError,               //!< No type
      InvalidFace,           //!< An error occurs due to an invalid face (for example, vertex indexes are unordered)
      TooManyVerticesInFace, //!< A face has more vertices than the maximum number supported per face
      FlatFace,              //!< A flat face is present
      UniqueSharedVertex,    //!< A least two faces share only one vertices
      InvalidVertex,         //!< An error occurs due to an invalid vertex (for example, vertex index is out of range the available vertex)
      ManifoldFace,          //!< ManifoldFace
    };
    Q_ENUM( MeshEditingErrorType )

    /**
     * File path types.
     *
     * \since QGIS 3.22
     */
    enum class FilePathType : int
    {
      Absolute, //!< Absolute path
      Relative, //!< Relative path
    };
    Q_ENUM( FilePathType )

    /**
     * Specifies how to handle layer sources with multiple sublayers.
     *
     * \since QGIS 3.22
     */
    enum class SublayerPromptMode : int
    {
      AlwaysAsk,               //!< Always ask users to select from available sublayers, if sublayers are present
      AskExcludingRasterBands, //!< Ask users to select from available sublayers, unless only raster bands are present
      NeverAskSkip,            //!< Never ask users to select sublayers, instead don't load anything
      NeverAskLoadAll,         //!< Never ask users to select sublayers, instead automatically load all available sublayers
    };
    Q_ENUM( SublayerPromptMode )

    /**
     * Field origin.
     *
     * \note Prior to QGIS 3.38 this was available as QgsFields::FieldOrigin
     *
     * \since QGIS 3.38
    */
    enum class FieldOrigin SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsFields, FieldOrigin ) : int
    {
      Unknown SIP_MONKEYPATCH_COMPAT_NAME( OriginUnknown ),      //!< The field origin has not been specified
      Provider SIP_MONKEYPATCH_COMPAT_NAME( OriginProvider ),    //!< Field originates from the underlying data provider of the vector layer
      Join SIP_MONKEYPATCH_COMPAT_NAME( OriginJoin ),            //!< Field originates from a joined layer
      Edit SIP_MONKEYPATCH_COMPAT_NAME( OriginEdit ),            //!< Field has been temporarily added in editing mode
      Expression SIP_MONKEYPATCH_COMPAT_NAME( OriginExpression ) //!< Field is calculated from an expression
    };
    Q_ENUM( FieldOrigin )

    /**
     * Configuration flags for fields
     * These flags are meant to be user-configurable
     * and are not describing any information from the data provider.
     * \note FieldConfigurationFlag are expressed in the negative forms so that default flags is NoFlag.
     * \since QGIS 3.34
     */
    enum class FieldConfigurationFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      NoFlag = 0,             //!< No flag is defined
      NotSearchable = 1 << 1, //!< Defines if the field is searchable (used in the locator search for instance)
      HideFromWms = 1 << 2,   //!< Field is not available if layer is served as WMS from QGIS server
      HideFromWfs = 1 << 3,   //!< Field is not available if layer is served as WFS from QGIS server
    };
    Q_ENUM( FieldConfigurationFlag )

    /**
     * Configuration flags for fields
     * These flags are meant to be user-configurable
     * and are not describing any information from the data provider.
     * \note FieldConfigurationFlag are expressed in the negative forms so that default flags is NoFlag.
     * \since QGIS 3.34
     */
    Q_DECLARE_FLAGS( FieldConfigurationFlags, FieldConfigurationFlag )
    Q_FLAG( FieldConfigurationFlags )

    /**
     * Standard field metadata values.
     *
     * \since QGIS 3.30
     */
    enum class FieldMetadataProperty : int
    {
      GeometryCrs = 0x1000,      //!< Available for geometry field types with a specific associated coordinate reference system (as a QgsCoordinateReferenceSystem value)
      GeometryWkbType = 0x1001,  //!< Available for geometry field types which accept geometries of a specific WKB type only (as a QgsWkbTypes::Type value)
      CustomProperty = 0x100000, //!< Starting point for custom user set properties
    };
    Q_ENUM( FieldMetadataProperty )

    /**
     * Specifies how a selection should be rendered.
     *
     * \since QGIS 3.34
     */
    enum class SelectionRenderingMode : int
    {
      Default,      //!< Use default symbol and selection colors
      CustomColor,  //!< Use default symbol with a custom selection color
      CustomSymbol, //!< Use a custom symbol
    };
    Q_ENUM( SelectionRenderingMode )

    /**
     * Specifies how a selection should be applied.
     *
     * \since QGIS 3.22
     */
    enum class SelectBehavior SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsVectorLayer, SelectBehavior ) : int
    {
      SetSelection,        //!< Set selection, removing any existing selection
      AddToSelection,      //!< Add selection to current selection
      IntersectSelection,  //!< Modify current selection to include only select features which match
      RemoveFromSelection, //!< Remove from current selection
    };
    Q_ENUM( SelectBehavior )

    /**
     * Geometry relationship test to apply for selecting features.
     *
     * \since QGIS 3.28
     */
    enum class SelectGeometryRelationship : int
    {
      Intersect, //!< Select where features intersect the reference geometry
      Within,    //!< Select where features are within the reference geometry
    };
    Q_ENUM( SelectGeometryRelationship )

    /**
     * Flags which control feature selection behavior.
     *
     * \since QGIS 3.28
     */
    enum class SelectionFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      SingleFeatureSelection = 1 << 0, //!< Select only a single feature, picking the "best" match for the selection geometry
      ToggleSelection = 1 << 1, //!< Enables a "toggle" selection mode, where previously selected matching features will be deselected and previously deselected features will be selected. This flag works only when the SingleFeatureSelection flag is also set.
    };

    /**
     * Flags which control feature selection behavior.
     *
     * \since QGIS 3.28
     */
    Q_DECLARE_FLAGS( SelectionFlags, SelectionFlag )

    Q_ENUM( SelectionFlag )
    Q_FLAG( SelectionFlags )

    /**
     * Specifies the result of a vector layer edit operation
     *
     * \since QGIS 3.22
     */
    enum class VectorEditResult SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsVectorLayer, EditResult ) : int
    {
      Success = 0,            //!< Edit operation was successful
      EmptyGeometry = 1,      //!< Edit operation resulted in an empty geometry
      EditFailed = 2,         //!< Edit operation failed
      FetchFeatureFailed = 3, //!< Unable to fetch requested feature
      InvalidLayer = 4,       //!< Edit failed due to invalid layer
    };
    Q_ENUM( VectorEditResult )

    /**
     * Editing vertex markers, used for showing vertices during a edit operation.
     *
     * \since QGIS 3.22
     */
    enum class VertexMarkerType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsSymbolLayerUtils, VertexMarkerType ) : int
    {
      SemiTransparentCircle, //!< Semi-transparent circle marker
      Cross,                 //!< Cross marker
      NoMarker,              //!< No marker
    };
    Q_ENUM( VertexMarkerType )

    /**
     * Status for fetched or stored content
     * \since QGIS 3.22
     */
    enum class ContentStatus : int
    {
      NotStarted, //!< Content fetching/storing has not started yet
      Running,    //!< Content fetching/storing is in progress
      Finished,   //!< Content fetching/storing is finished and successful
      Failed,     //!< Content fetching/storing has failed
      Canceled,   //!< Content fetching/storing has been canceled
    };
    Q_ENUM( ContentStatus )

    /**
     * GPS connection types.
     *
     * \since QGIS 3.30
     */
    enum class GpsConnectionType : int
    {
      Automatic, //!< Automatically detected GPS device connection
      Internal,  //!< Internal GPS device
      Serial,    //!< Serial port GPS device
      Gpsd,      //!< GPSD device
    };
    Q_ENUM( GpsConnectionType )

    /**
     * GPS connection status.
     *
     * \since QGIS 3.30
     */
    enum class DeviceConnectionStatus SIP_MONKEYPATCH_SCOPEENUM_UNNEST( Qgis, GpsConnectionStatus ) : int
    {
      Disconnected, //!< Device is disconnected
      Connecting,   //!< Device is connecting
      Connected,    //!< Device is successfully connected
    };
    Q_ENUM( DeviceConnectionStatus )

    /**
     * GPS fix status.
     *
     * \note Prior to QGIS 3.30 this was available as QgsGpsInformation::FixStatus
     *
     * \since QGIS 3.30
     */
    enum class GpsFixStatus SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsGpsInformation, FixStatus ) : int
    {
      NoData, //!< No fix data available
      NoFix,  //!< GPS is not fixed
      Fix2D,  //!< 2D fix
      Fix3D   //!< 3D fix
    };
    Q_ENUM( GpsFixStatus );


    /**
     * GNSS constellation
     *
     * \since QGIS 3.30
     */
    enum class GnssConstellation
    {
      Unknown, //!< Unknown/other system
      Gps,     //!< Global Positioning System (GPS)
      Glonass, //!< Global Navigation Satellite System (GLONASS)
      Galileo, //!< Galileo
      BeiDou,  //!< BeiDou
      Qzss,    //!< Quasi Zenith Satellite System (QZSS)
      Navic,   //!< Indian Regional Navigation Satellite System (IRNSS) / NAVIC
      Sbas,    //!< SBAS
    };
    Q_ENUM( GnssConstellation );

    /**
     * GPS signal quality indicator
     *
     * \since QGIS 3.22.6
     */
    enum class GpsQualityIndicator
    {
      Unknown = -1, //!< Unknown
      Invalid,      //!< Invalid
      GPS,          //!< Standalone
      DGPS,         //!< Differential GPS
      PPS,          //!< PPS
      RTK,          //!< Real-time-kynematic
      FloatRTK,     //!< Float real-time-kynematic
      Estimated,    //!< Estimated
      Manual,       //!< Manual input mode
      Simulation,   //!< Simulation mode
    };
    Q_ENUM( GpsQualityIndicator )

    /**
     * GPS navigation status.
     *
     * \since QGIS 3.38
     */
    enum class GpsNavigationStatus : int
    {
      NotValid, //!< Navigation status not valid
      Safe,     //!< Safe
      Caution,  //!< Caution
      Unsafe,   //!< Unsafe
    };
    Q_ENUM( GpsNavigationStatus );

    /**
     * GPS information component.
     *
     * \since QGIS 3.30
     */
    enum class GpsInformationComponent : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Location = 1 << 0,                     //!< 2D location (latitude/longitude), as a QgsPointXY value
      Altitude = 1 << 1,                     //!< Altitude/elevation above or below the mean sea level
      GroundSpeed = 1 << 2,                  //!< Ground speed
      Bearing = 1 << 3,                      //!< Bearing measured in degrees clockwise from true north to the direction of travel
      TotalTrackLength = 1 << 4,             //!< Total distance of current GPS track (available from QgsGpsLogger class only)
      TrackDistanceFromStart = 1 << 5,       //!< Direct distance from first vertex in current GPS track to last vertex (available from QgsGpsLogger class only)
      Pdop = 1 << 6,                         //!< Dilution of precision
      Hdop = 1 << 7,                         //!< Horizontal dilution of precision
      Vdop = 1 << 8,                         //!< Vertical dilution of precision
      HorizontalAccuracy = 1 << 9,           //!< Horizontal accuracy in meters
      VerticalAccuracy = 1 << 10,            //!< Vertical accuracy in meters
      HvAccuracy = 1 << 11,                  //!< 3D RMS
      SatellitesUsed = 1 << 12,              //!< Count of satellites used in obtaining the fix
      Timestamp = 1 << 13,                   //!< Timestamp
      TrackStartTime = 1 << 14,              //!< Timestamp at start of current track (available from QgsGpsLogger class only)
      TrackEndTime = 1 << 15,                //!< Timestamp at end (current point) of current track (available from QgsGpsLogger class only)
      TrackDistanceSinceLastPoint = 1 << 16, //!< Distance since last recorded location (available from QgsGpsLogger class only)
      TrackTimeSinceLastPoint = 1 << 17,     //!< Time since last recorded location (available from QgsGpsLogger class only)
      GeoidalSeparation = 1 << 18,           //!< Geoidal separation, the difference between the WGS-84 Earth ellipsoid and mean-sea-level (geoid), "-" means mean-sea-level below ellipsoid
      EllipsoidAltitude = 1 << 19,           //!< Altitude/elevation above or below the WGS-84 Earth ellipsoid
    };

    /**
     * GPS information component.
     *
     * \since QGIS 3.30
     */
    Q_DECLARE_FLAGS( GpsInformationComponents, GpsInformationComponent )
    Q_ENUM( GpsInformationComponent )
    Q_FLAG( GpsInformationComponents )

    /**
     * Babel GPS format capabilities.
     *
     * \since QGIS 3.22
     */
    enum class BabelFormatCapability : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Import = 1 << 0,    //!< Format supports importing
      Export = 1 << 1,    //!< Format supports exporting
      Waypoints = 1 << 2, //!< Format supports waypoints
      Routes = 1 << 3,    //!< Format supports routes
      Tracks = 1 << 4,    //!< Format supports tracks
    };
    //! Babel GPS format capabilities
    Q_DECLARE_FLAGS( BabelFormatCapabilities, BabelFormatCapability )
    Q_ENUM( BabelFormatCapability )
    Q_FLAG( BabelFormatCapabilities )

    /**
     * Babel command flags, which control how commands and arguments
     * are generated for executing GPSBabel processes.
     *
     * \since QGIS 3.22
     */
    enum class BabelCommandFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      QuoteFilePaths = 1 << 0, //!< File paths should be enclosed in quotations and escaped
    };
    //! Babel command flags
    Q_DECLARE_FLAGS( BabelCommandFlags, BabelCommandFlag )
    Q_ENUM( BabelCommandFlag )
    Q_FLAG( BabelCommandFlags )

    /**
     * GPS feature types.
     *
     * \since QGIS 3.22
     */
    enum class GpsFeatureType : int
    {
      Waypoint, //!< Waypoint
      Route,    //!< Route
      Track,    //!< Track
    };
    Q_ENUM( GpsFeatureType )

    /**
     * Success or failure of a geometry operation.
     *
     * This enum gives details about cause of failure.
     *
     * \since QGIS 3.22
     */
    enum class GeometryOperationResult SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsGeometry, OperationResult ) : int
    {
      Success = 0,               //!< Operation succeeded
      NothingHappened = 1000,    //!< Nothing happened, without any error
      InvalidBaseGeometry,       //!< The base geometry on which the operation is done is invalid or empty
      InvalidInputGeometryType,  //!< The input geometry (ring, part, split line, etc.) has not the correct geometry type
      SelectionIsEmpty,          //!< No features were selected
      SelectionIsGreaterThanOne, //!< More than one features were selected
      GeometryEngineError,       //!< Geometry engine misses a method implemented or an error occurred in the geometry engine
      LayerNotEditable,          //!< Cannot edit layer
      // Add part issues
      AddPartSelectedGeometryNotFound, //!< The selected geometry cannot be found
      AddPartNotMultiGeometry,         //!< The source geometry is not multi
      // Add ring issues
      AddRingNotClosed,            //!< The input ring is not closed
      AddRingNotValid,             //!< The input ring is not valid
      AddRingCrossesExistingRings, //!< The input ring crosses existing rings (it is not disjoint)
      AddRingNotInExistingFeature, //!< The input ring doesn't have any existing ring to fit into
      // Split features
      SplitCannotSplitPoint,  //!< Cannot split points
      GeometryTypeHasChanged, //!< Operation has changed geometry type
    };
    Q_ENUM( GeometryOperationResult )

    /**
     * Geometry validity check flags.
     *
     * \since QGIS 3.22
     */
    enum class GeometryValidityFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsGeometry, ValidityFlag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      AllowSelfTouchingHoles SIP_MONKEYPATCH_COMPAT_NAME( FlagAllowSelfTouchingHoles )
      = 1 << 0, //!< Indicates that self-touching holes are permitted. OGC validity states that self-touching holes are NOT permitted, whilst other vendor validity checks (e.g. ESRI) permit self-touching holes.
    };
    //! Geometry validity flags
    Q_DECLARE_FLAGS( GeometryValidityFlags, GeometryValidityFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsGeometry, ValidityFlags )
    Q_ENUM( GeometryValidityFlag )
    Q_FLAG( GeometryValidityFlags )

    /**
     * Available engines for validating geometries.
     * \since QGIS 3.22
     */
    enum class GeometryValidationEngine SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsGeometry, ValidationMethod ) : int
      {
      QgisInternal SIP_MONKEYPATCH_COMPAT_NAME( ValidatorQgisInternal ), //!< Use internal QgsGeometryValidator method
      Geos SIP_MONKEYPATCH_COMPAT_NAME( ValidatorGeos ), //!< Use GEOS validation methods
      Sfcgal, //!< Use SFCGAL validation methods. Only available for QGIS builds with SFCGAL support enabled. \since QGIS 4.4
    };
    Q_ENUM( GeometryValidationEngine )

    /**
     * Side of line to buffer.
     *
     * \since QGIS 3.22
     */
    enum class BufferSide SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsGeometry, BufferSide ) : int
    {
      Left SIP_MONKEYPATCH_COMPAT_NAME( SideLeft ) = 0, //!< Buffer to left of line
      Right SIP_MONKEYPATCH_COMPAT_NAME( SideRight ),   //!< Buffer to right of line
    };
    Q_ENUM( BufferSide )

    /**
     * End cap styles for buffers.
     *
     * \since QGIS 3.22
     */
    enum class EndCapStyle SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsGeometry, EndCapStyle ) : int
    {
      Round SIP_MONKEYPATCH_COMPAT_NAME( CapRound ) = 1, //!< Round cap
      Flat SIP_MONKEYPATCH_COMPAT_NAME( CapFlat ),       //!< Flat cap (in line with start/end of line)
      Square SIP_MONKEYPATCH_COMPAT_NAME( CapSquare ),   //!< Square cap (extends past start/end of line by buffer distance)
    };
    Q_ENUM( EndCapStyle )

    /**
     * Join styles for buffers.
     *
     * \since QGIS 3.22
     */
    enum class JoinStyle SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsGeometry, JoinStyle ) : int
    {
      Round SIP_MONKEYPATCH_COMPAT_NAME( JoinStyleRound ) = 1, //!< Use rounded joins
      Miter SIP_MONKEYPATCH_COMPAT_NAME( JoinStyleMiter ),     //!< Use mitered joins
      Bevel SIP_MONKEYPATCH_COMPAT_NAME( JoinStyleBevel ),     //!< Use beveled joins
    };
    Q_ENUM( JoinStyle )

    /**
     * Join styles for 3D buffers.
     *
     * \since QGIS 4.0
     */
    enum class JoinStyle3D : int
    {
      Round = 1,           //!< Smooth, rounded buffer around the input geometry
      Flat,                //!< Flat ends and constant width along the linestring
      CylindersAndSpheres, //!< Cylinders along the linestring segments with spheres at the vertices
    };
    Q_ENUM( JoinStyle3D )

    /**
     * Geometry backend for QgsGeometry.
     *
     * \since QGIS 4.2
     */
    enum class GeometryBackend : int
    {
      QGIS = 1, //!< Use internal implementation
      GEOS,     //!< Use GEOS implementation
    };
    Q_ENUM( GeometryBackend )

    /**
     * Flags which control geos geometry creation behavior.
     *
     * \since QGIS 3.40
     */
    enum class GeosCreationFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      RejectOnInvalidSubGeometry = 1 << 0, //!< Don't allow geometries with invalid sub-geometries to be created
      SkipEmptyInteriorRings = 1 << 1,     //!< Skip any empty polygon interior ring
    };
    Q_ENUM( GeosCreationFlag )

    /**
     * Geos geometry creation behavior flags.
     *
     * \since QGIS 3.40
     */
    Q_DECLARE_FLAGS( GeosCreationFlags, GeosCreationFlag )
    Q_FLAG( GeosCreationFlags )

    /**
     * Coverage validity results.
     *
     * \since QGIS 3.36
     */
    enum class CoverageValidityResult : int
    {
      Invalid = 0, //!< Coverage is invalid. Invalidity includes polygons that overlap, that have gaps smaller than the gap width, or non-polygonal entries in the input collection.
      Valid = 1,   //!< Coverage is valid
      Error = 2,   //!< An exception occurred while determining validity
    };
    Q_ENUM( CoverageValidityResult )

    /**
     * Coverage edge types.
     *
     * \since QGIS 4.4
     */
    enum class CoverageEdgeType : int
    {
      AllEdges = 0, //!< All edges (both exterior and interior)
      Exterior = 1, //!< Exterior (non-shared) edges
      Interior = 2, //!< Interior (shared) edges
    };
    Q_ENUM( CoverageEdgeType )

    /**
     * Algorithms to use when repairing invalid geometries.
     *
     * \since QGIS 3.28
     */
    enum class MakeValidMethod : int
    {
      Linework = 0,  //!< Combines all rings into a set of noded lines and then extracts valid polygons from that linework.
      Structure = 1, //!< Structured method, first makes all rings valid and then merges shells and subtracts holes from shells to generate valid result. Assumes that holes and shells are correctly categorized. Requires GEOS 3.10+.
    };
    Q_ENUM( MakeValidMethod )


    /**
     * Flags for controlling feature requests.
     *
     * \note Prior to QGIS 3.36 this was available as QgsFeatureRequest::Flag
     *
     * \since QGIS 3.36
     */
    enum class FeatureRequestFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsFeatureRequest, Flag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      NoFlags = 0,            //!< No flags are set
      NoGeometry = 1,         //!< Geometry is not required. It may still be returned if e.g. required for a filter condition.
      SubsetOfAttributes = 2, //!< Fetch only a subset of attributes (setSubsetOfAttributes sets this flag)
      ExactIntersect = 4,     //!< Use exact geometry intersection (slower) instead of bounding boxes
      IgnoreStaticNodesDuringExpressionCompilation
      = 8, //!< If a feature request uses a filter expression which can be partially precalculated due to static nodes in the expression, setting this flag will prevent these precalculated values from being utilized during compilation of the filter for the backend provider. This flag significantly slows down feature requests and should be used for debugging purposes only. \since QGIS 3.18
      EmbeddedSymbols = 16, //!< Retrieve any embedded feature symbology \since QGIS 3.20
    };
    Q_ENUM( FeatureRequestFlag )

    /**
     * Flags for controlling feature requests.
     *
     * \note Prior to QGIS 3.36 this was available as QgsFeatureRequest::Flags
     *
     * \since QGIS 3.36
     */
    Q_DECLARE_FLAGS( FeatureRequestFlags, FeatureRequestFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsFeatureRequest, Flags )
    Q_FLAG( FeatureRequestFlags )

    /**
     * Types of feature request filters.
     *
     * \note Prior to QGIS 3.36 this was available as QgsFeatureRequest::FilterType
     *
     * \since QGIS 3.36
     */
    enum class FeatureRequestFilterType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsFeatureRequest, FilterType ) : int
      {
      NoFilter SIP_MONKEYPATCH_COMPAT_NAME( FilterNone ), //!< No filter is applied
      Fid SIP_MONKEYPATCH_COMPAT_NAME( FilterFid ), //!< Filter using feature ID
      Expression SIP_MONKEYPATCH_COMPAT_NAME( FilterExpression ), //!< Filter using expression
      Fids SIP_MONKEYPATCH_COMPAT_NAME( FilterFids ) //!< Filter using feature IDs
    };
    Q_ENUM( FeatureRequestFilterType )

    /**
     * Methods for handling of features with invalid geometries
     *
     * \note Prior to QGIS 3.36 this was available as QgsFeatureRequest::InvalidGeometryCheck
     *
     * \since QGIS 3.36
     */
    enum class InvalidGeometryCheck SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsFeatureRequest, InvalidGeometryCheck ) : int
    {
      NoCheck SIP_MONKEYPATCH_COMPAT_NAME( GeometryNoCheck ) = 0,         //!< No invalid geometry checking
      SkipInvalid SIP_MONKEYPATCH_COMPAT_NAME( GeometrySkipInvalid ) = 1, //!< Skip any features with invalid geometry. This requires a slow geometry validity check for every feature.
      AbortOnInvalid SIP_MONKEYPATCH_COMPAT_NAME( GeometryAbortOnInvalid ) = 2, //!< Close iterator on encountering any features with invalid geometry. This requires a slow geometry validity check for every feature.
    };
    Q_ENUM( InvalidGeometryCheck )

    /**
     * Feature request spatial filter types.
     *
     * \since QGIS 3.22
     */
    enum class SpatialFilterType : int
    {
      NoFilter,       //!< No spatial filtering of features
      BoundingBox,    //!< Filter using a bounding box
      DistanceWithin, //!< Filter by distance to reference geometry
    };
    Q_ENUM( SpatialFilterType )

    /**
     * File operation flags.
     *
     * \since QGIS 3.22
     */
    enum class FileOperationFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      IncludeMetadataFile = 1 << 0, //!< Indicates that any associated .qmd metadata file should be included with the operation
      IncludeStyleFile = 1 << 1,    //!< Indicates that any associated .qml styling file should be included with the operation
    };
    //! File operation flags
    Q_DECLARE_FLAGS( FileOperationFlags, FileOperationFlag )
    Q_ENUM( FileOperationFlag )
    Q_FLAG( FileOperationFlags )

    /**
     * Generic map layer properties.
     *
     * \since QGIS 3.22
     */
    enum class MapLayerProperty : int SIP_ENUM_BASETYPE( IntFlag )
    {
      UsersCannotToggleEditing
      = 1 << 0, //!< Indicates that users are not allowed to toggle editing for this layer. Note that this does not imply that the layer is non-editable (see isEditable(), supportsEditing() ), rather that the editable status of the layer cannot be changed by users manually \since QGIS 3.22
      IsBasemapLayer = 1 << 1, //!< Layer is considered a 'basemap' layer, and certain properties of the layer should be ignored when calculating project-level properties. For instance, the extent of basemap layers is ignored when calculating the extent of a project, as these layers are typically global and extend outside of a project's area of interest \since QGIS 3.26
      Is3DBasemapLayer = 1 << 2, //!< Layer is considered a '3D basemap' layer. This flag is similar to IsBasemapLayer, but reserved for layers which contain 3D data \since QGIS 3.44
    };
    //! Map layer properties
    Q_DECLARE_FLAGS( MapLayerProperties, MapLayerProperty )
    Q_ENUM( MapLayerProperty )
    Q_FLAG( MapLayerProperties )

    /**
     * Map layer automatic refresh modes.
     *
     * \since QGIS 3.34
     */
    enum class AutoRefreshMode : int
    {
      Disabled = 0,   //!< Automatic refreshing is disabled
      ReloadData = 1, //!< Reload data (and draw the new data)
      RedrawOnly = 2, //!< Redraw current data only
    };
    Q_ENUM( AutoRefreshMode )

    /**
     * Generic data provider flags.
     *
     * \since QGIS 3.26
     */
    enum class DataProviderFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      IsBasemapSource = 1 << 1,   //!< Associated source should be considered a 'basemap' layer. See Qgis::MapLayerProperty::IsBasemapLayer.
      FastExtent2D = 1 << 2,      //!< Provider's 2D extent retrieval via QgsDataProvider::extent() is always guaranteed to be trivial/fast to calculate \since QGIS 3.38
      FastExtent3D = 1 << 3,      //!< Provider's 3D extent retrieval via QgsDataProvider::extent3D() is always guaranteed to be trivial/fast to calculate \since QGIS 3.38
      Is3DBasemapSource = 1 << 4, //!< Associated source should be considered a '3D basemap' layer. See Qgis::MapLayerProperty::Is3DBasemapLayer. \since QGIS 3.44
    };
    //! Data provider flags
    Q_DECLARE_FLAGS( DataProviderFlags, DataProviderFlag )
    Q_ENUM( DataProviderFlag )
    Q_FLAG( DataProviderFlags )

    /**
     * Coordinate reference system types.
     *
     * Contains a subset of Proj's PJ_TYPE enum, specifically the types which relate to CRS types.
     *
     * \since QGIS 3.34
     */
    enum class CrsType : int
    {
      Unknown,          //!< Unknown type
      Geodetic,         //!< Geodetic CRS
      Geocentric,       //!< Geocentric CRS
      Geographic2d,     //!< 2D geographic CRS
      Geographic3d,     //!< 3D geopraphic CRS
      Vertical,         //!< Vertical CRS
      Projected,        //!< Projected CRS
      Compound,         //!< Compound (horizontal + vertical) CRS
      Temporal,         //!< Temporal CRS
      Engineering,      //!< Engineering CRS
      Bound,            //!< Bound CRS
      Other,            //!< Other type
      DerivedProjected, //!< Derived projected CRS
    };
    Q_ENUM( CrsType )

    /**
     * Coordinate reference system axis directions.
     *
     * From "Geographic information — Well-known text representation of coordinate reference systems", section 7.5.1.
     *
     * \since QGIS 3.26
     */
    enum class CrsAxisDirection : int
    {
      North,            //!< North
      NorthNorthEast,   //!< North North East
      NorthEast,        //!< North East
      EastNorthEast,    //!< East North East
      East,             //!< East
      EastSouthEast,    //!< East South East
      SouthEast,        //!< South East
      SouthSouthEast,   //!< South South East
      South,            //!< South
      SouthSouthWest,   //!< South South West
      SouthWest,        //!< South West
      WestSouthWest,    //!< West South West
      West,             //!< West
      WestNorthWest,    //!< West North West
      NorthWest,        //!< North West
      NorthNorthWest,   //!< North North West
      GeocentricX,      //!< Geocentric (X)
      GeocentricY,      //!< Geocentric (Y)
      GeocentricZ,      //!< Geocentric (Z)
      Up,               //!< Up
      Down,             //!< Down
      Forward,          //!< Forward
      Aft,              //!< Aft
      Port,             //!< Port
      Starboard,        //!< Starboard
      Clockwise,        //!< Clockwise
      CounterClockwise, //!< Counter clockwise
      ColumnPositive,   //!< Column positive
      ColumnNegative,   //!< Column negative
      RowPositive,      //!< Row positive
      RowNegative,      //!< Row negative
      DisplayRight,     //!< Display right
      DisplayLeft,      //!< Display left
      DisplayUp,        //!< Display up
      DisplayDown,      //!< Display down
      Future,           //!< Future
      Past,             //!< Past
      Towards,          //!< Towards
      AwayFrom,         //!< Away from
      Unspecified,      //!< Unspecified
    };
    Q_ENUM( CrsAxisDirection )

    /**
     * Cardinal directions.
     *
     * \since QGIS 4.6
     */
    enum class CardinalDirection : int
    {
      North, //!< North
      East,  //!< East
      South, //!< South
      West,  //!< West
    };
    Q_ENUM( CardinalDirection )

    /**
     * Order of coordinates.
     *
     * \since QGIS 3.26
     */
    enum class CoordinateOrder : int
    {
      Default, //!< Respect the default axis ordering for the CRS, as defined in the CRS's parameters
      XY,      //!< Easting/Northing (or Longitude/Latitude for geographic CRS)
      YX,      //!< Northing/Easting (or Latitude/Longitude for geographic CRS)
    };
    Q_ENUM( CoordinateOrder )

    /**
     * Available identifier string types for representing coordinate reference systems
     *
     * \note Prior to QGIS 3.36 this was available as QgsCoordinateReferenceSystem::IdentifierType
     *
     * \since QGIS 3.36
     */
    enum class CrsIdentifierType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsCoordinateReferenceSystem, IdentifierType ) : int
    {
      ShortString,  //!< A heavily abbreviated string, for use when a compact representation is required
      MediumString, //!< A medium-length string, recommended for general purpose use
      FullString,   //!< Full definition -- possibly a very lengthy string, e.g. with no truncation of custom WKT definitions
    };
    Q_ENUM( CrsIdentifierType )

    /**
     * Coordinate reference system WKT formatting variants.
     *
     * \note Prior to QGIS 3.36 this was available as QgsCoordinateReferenceSystem::WktVariant
     *
     * \since QGIS 3.36
     */
    enum class CrsWktVariant SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsCoordinateReferenceSystem, WktVariant ) : int
    {
      Wkt1Gdal SIP_MONKEYPATCH_COMPAT_NAME(
        WKT1_GDAL
      ), //!< WKT1 as traditionally output by GDAL, deriving from OGC 01-009. A notable departure from WKT1_GDAL with respect to OGC 01-009 is that in WKT1_GDAL, the unit of the PRIMEM value is always degrees.
      Wkt1Esri SIP_MONKEYPATCH_COMPAT_NAME( WKT1_ESRI ),  //!< WKT1 as traditionally output by ESRI software, deriving from OGC 99-049.
      Wkt2_2015 SIP_MONKEYPATCH_COMPAT_NAME( WKT2_2015 ), //!< Full WKT2 string, conforming to ISO 19162:2015(E) / OGC 12-063r5 with all possible nodes and new keyword names.
      Wkt2_2015Simplified SIP_MONKEYPATCH_COMPAT_NAME(
        WKT2_2015_SIMPLIFIED
      ), //!< Same as WKT2_2015 with the following exceptions: UNIT keyword used. ID node only on top element. No ORDER element in AXIS element. PRIMEM node omitted if it is Greenwich.  ELLIPSOID.UNIT node omitted if it is UnitOfMeasure::METRE. PARAMETER.UNIT / PRIMEM.UNIT omitted if same as AXIS. AXIS.UNIT omitted and replaced by a common GEODCRS.UNIT if they are all the same on all axis.
      Wkt2_2019 SIP_MONKEYPATCH_COMPAT_NAME(
        WKT2_2019
      ), //!< Full WKT2 string, conforming to ISO 19162:2019 / OGC 18-010, with all possible nodes and new keyword names. Non-normative list of differences: WKT2_2019 uses GEOGCRS / BASEGEOGCRS keywords for GeographicCRS.
      Wkt2_2019Simplified SIP_MONKEYPATCH_COMPAT_NAME( WKT2_2019_SIMPLIFIED ), //!< WKT2_2019 with the simplification rule of WKT2_SIMPLIFIED
      Preferred SIP_MONKEYPATCH_COMPAT_NAME( WKT_PREFERRED ) = Wkt2_2019, //!< Preferred format, matching the most recent WKT ISO standard. Currently an alias to WKT2_2019, but may change in future versions.
      PreferredSimplified SIP_MONKEYPATCH_COMPAT_NAME( WKT_PREFERRED_SIMPLIFIED )
      = Wkt2_2019Simplified, //!< Preferred simplified format, matching the most recent WKT ISO standard. Currently an alias to WKT2_2019_SIMPLIFIED, but may change in future versions.
      PreferredGdal SIP_MONKEYPATCH_COMPAT_NAME( WKT_PREFERRED_GDAL ) = Wkt2_2019, //!< Preferred format for conversion of CRS to WKT for use with the GDAL library.
    };
    Q_ENUM( CrsWktVariant )

    /**
     * Behavior to use when encountering a layer with an unknown (invalid) CRS.
     *
     * \since QGIS 4.2
     */
    enum class UnknownLayerCrsBehavior : int
    {
      NoAction = 0,         //!< Take no action and leave as unknown CRS
      PromptUserForCrs = 1, //!< User is prompted for a CRS choice
      UseProjectCrs = 2,    //!< Copy the current project's CRS
      UseDefaultCrs = 3,    //!< Use the default layer CRS set via QGIS options
    };
    Q_ENUM( UnknownLayerCrsBehavior )

    /**
     * Cartesian axes.
     *
     * \since QGIS 3.34
     */
    enum class Axis : int
    {
      X, //!< X-axis
      Y, //!< Y-axis
      Z  //!< Z-axis
    };
    Q_ENUM( Axis )

    /**
     * Flags for annotation items.
     *
     * \since QGIS 3.22
     */
    enum class AnnotationItemFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      ScaleDependentBoundingBox = 1 << 0, //!< Item's bounding box will vary depending on map scale
      SupportsReferenceScale = 1 << 1,    //!< Item supports reference scale based rendering \since QGIS 3.40
      SupportsCallouts = 1 << 2,          //!< Item supports callouts \since QGIS 3.40
    };
    //! Annotation item flags
    Q_DECLARE_FLAGS( AnnotationItemFlags, AnnotationItemFlag )
    Q_ENUM( AnnotationItemFlag )
    Q_FLAG( AnnotationItemFlags )

    /**
     * Annotation item placement modes.
     *
     * \since QGIS 3.40
     */
    enum class AnnotationPlacementMode : int
    {
      SpatialBounds = 0,  //!< Item is rendered inside fixed spatial bounds, and size will depend on map scale
      FixedSize,          //!< Item is rendered at a fixed size, regardless of map scale. Item's location is georeferenced to a spatial location.
      RelativeToMapFrame, //!< Items size and placement is relative to the map's frame, and the item will always be rendered in the same visible location regardless of map extent or scale.
    };
    Q_ENUM( AnnotationPlacementMode )

    /**
     * Flags for controlling how an annotation item behaves in the GUI.
     *
     * \since QGIS 3.22
     */
    enum class AnnotationItemGuiFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      FlagNoCreationTools = 1 << 0, //!< Do not show item creation tools for the item type
    };
    //! Annotation item GUI flags
    Q_DECLARE_FLAGS( AnnotationItemGuiFlags, AnnotationItemGuiFlag )
    Q_ENUM( AnnotationItemGuiFlag )
    Q_FLAG( AnnotationItemGuiFlags )

    /**
     * Annotation item node types.
     *
     * \since QGIS 3.22
     */
    enum class AnnotationItemNodeType : int
    {
      VertexHandle,  //!< Node is a handle for manipulating vertices
      CalloutHandle, //!< Node is a handle for manipulating callouts \since QGIS 3.40
    };
    Q_ENUM( AnnotationItemNodeType )

    /**
     * Results from an edit operation on an annotation item.
     *
     * \since QGIS 3.22
     */
    enum class AnnotationItemEditOperationResult : int
    {
      Success,     //!< Item was modified successfully
      Invalid,     //!< Operation has invalid parameters for the item, no change occurred
      ItemCleared, //!< The operation results in the item being cleared, and the item should be removed from the layer as a result
    };
    Q_ENUM( AnnotationItemEditOperationResult )

    /**
     * Temporal navigation modes.
     *
     * \note Prior to QGIS 3.36 this was available as QgsTemporalNavigationObject::NavigationMode
     *
     * \since QGIS 3.36
     */
    enum class TemporalNavigationMode SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsTemporalNavigationObject, NavigationMode ) : int
    {
      Disabled SIP_MONKEYPATCH_COMPAT_NAME( NavigationOff ), //!< Temporal navigation is disabled
      Animated,                                              //!< Temporal navigation relies on frames within a datetime range
      FixedRange,                                            //!< Temporal navigation relies on a fixed datetime range
      Movie,                                                 //!< Movie mode -- behaves like a video player, with a fixed frame duration and no temporal range \since QGIS 3.36
    };
    Q_ENUM( TemporalNavigationMode )

    /**
     * Animation states.
     *
     * \note Prior to QGIS 3.36 this was available as QgsTemporalNavigationObject::AnimationState
     *
     * \since QGIS 3.36
     */
    enum class AnimationState SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsTemporalNavigationObject, AnimationState ) : int
    {
      Forward, //!< Animation is playing forward.
      Reverse, //!< Animation is playing in reverse.
      Idle,    //!< Animation is paused.
    };
    Q_ENUM( AnimationState )

    /**
     * Media playback operations.
     *
     * \since QGIS 3.36
     */
    enum class PlaybackOperation : int
    {
      SkipToStart,   //!< Jump to start of playback
      PreviousFrame, //!< Step to previous frame
      PlayReverse,   //!< Play in reverse
      Pause,         //!< Pause playback
      PlayForward,   //!< Play forward
      NextFrame,     //!< Step to next frame
      SkipToEnd,     //!< Jump to end of playback
    };
    Q_ENUM( PlaybackOperation )

    /**
     * Vector layer temporal feature modes
     *
     * \since QGIS 3.22
     */
    enum class VectorTemporalMode SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsVectorLayerTemporalProperties, TemporalMode ) : int
    {
      FixedTemporalRange SIP_MONKEYPATCH_COMPAT_NAME( ModeFixedTemporalRange ) = 0,                                           //!< Mode when temporal properties have fixed start and end datetimes.
      FeatureDateTimeInstantFromField SIP_MONKEYPATCH_COMPAT_NAME( ModeFeatureDateTimeInstantFromField ),                     //!< Mode when features have a datetime instant taken from a single field
      FeatureDateTimeStartAndEndFromFields SIP_MONKEYPATCH_COMPAT_NAME( ModeFeatureDateTimeStartAndEndFromFields ),           //!< Mode when features have separate fields for start and end times
      FeatureDateTimeStartAndDurationFromFields SIP_MONKEYPATCH_COMPAT_NAME( ModeFeatureDateTimeStartAndDurationFromFields ), //!< Mode when features have a field for start time and a field for event duration
      FeatureDateTimeStartAndEndFromExpressions SIP_MONKEYPATCH_COMPAT_NAME( ModeFeatureDateTimeStartAndEndFromExpressions ), //!< Mode when features use expressions for start and end times
      RedrawLayerOnly SIP_MONKEYPATCH_COMPAT_NAME(
        ModeRedrawLayerOnly
      ), //!< Redraw the layer when temporal range changes, but don't apply any filtering. Useful when symbology or rule based renderer expressions depend on the time range.
    };
    Q_ENUM( VectorTemporalMode )

    /**
     * Mode for the handling of the limits of the filtering timeframe for vector features
     *
     * \since QGIS 3.22
     */
    enum class VectorTemporalLimitMode : int
    {
      IncludeBeginExcludeEnd = 0, //!< Default mode: include the Begin limit, but exclude the End limit
      IncludeBeginIncludeEnd,     //!< Mode to include both limits of the filtering timeframe
    };
    Q_ENUM( VectorTemporalLimitMode )

    /**
     * Vector data provider temporal handling modes.
     *
     * \since QGIS 3.22
     */
    enum class VectorDataProviderTemporalMode SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsVectorDataProviderTemporalCapabilities, TemporalMode ) : int
    {
      HasFixedTemporalRange SIP_MONKEYPATCH_COMPAT_NAME( ProviderHasFixedTemporalRange ) = 0,                         //!< Entire dataset from provider has a fixed start and end datetime.
      StoresFeatureDateTimeInstantInField SIP_MONKEYPATCH_COMPAT_NAME( ProviderStoresFeatureDateTimeInstantInField ), //!< Dataset has feature datetime instants stored in a single field
      StoresFeatureDateTimeStartAndEndInSeparateFields SIP_MONKEYPATCH_COMPAT_NAME( ProviderStoresFeatureDateTimeStartAndEndInSeparateFields ), //!< Dataset stores feature start and end datetimes in separate fields
    };
    Q_ENUM( VectorDataProviderTemporalMode )

    /**
     * Raster layer temporal modes
     *
     * \since QGIS 3.22
     */
    enum class RasterTemporalMode SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRasterLayerTemporalProperties, TemporalMode ) : int
    {
      FixedTemporalRange SIP_MONKEYPATCH_COMPAT_NAME( ModeFixedTemporalRange ) = 0,                       //!< Mode when temporal properties have fixed start and end datetimes.
      TemporalRangeFromDataProvider SIP_MONKEYPATCH_COMPAT_NAME( ModeTemporalRangeFromDataProvider ) = 1, //!< Mode when raster layer delegates temporal range handling to the dataprovider.
      RedrawLayerOnly SIP_MONKEYPATCH_COMPAT_NAME( ModeRedrawLayerOnly )
      = 2,                   //!< Redraw the layer when temporal range changes, but don't apply any filtering. Useful when raster symbology expressions depend on the time range. \since QGIS 3.22
      FixedRangePerBand = 3, //!< Layer has a fixed temporal range per band \since QGIS 3.38
      RepresentsTemporalValues = 4, //!< Pixel values represent an datetime
      FixedDateTime = 5,            //!< Layer has a fixed date time instant. \since QGIS 3.44
    };
    Q_ENUM( RasterTemporalMode )

    /**
     * Method to use when resolving a temporal range to a data provider layer or band.
     *
     * \since QGIS 3.22
     */
    enum class TemporalIntervalMatchMethod SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRasterDataProviderTemporalCapabilities, IntervalHandlingMethod ) : int
    {
      MatchUsingWholeRange,           //!< Use an exact match to the whole temporal range
      MatchExactUsingStartOfRange,    //!< Match the start of the temporal range to a corresponding layer or band, and only use exact matching results
      MatchExactUsingEndOfRange,      //!< Match the end of the temporal range to a corresponding layer or band, and only use exact matching results
      FindClosestMatchToStartOfRange, //!< Match the start of the temporal range to the least previous closest datetime.
      FindClosestMatchToEndOfRange    //!< Match the end of the temporal range to the least previous closest datetime.
    };
    Q_ENUM( TemporalIntervalMatchMethod )

    /**
     * Flags for raster layer temporal capabilities.
     *
     * \since QGIS 3.28
     */
    enum class RasterTemporalCapabilityFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      RequestedTimesMustExactlyMatchAllAvailableTemporalRanges
      = 1 << 0, //!< If present, indicates that the provider must only request temporal values which are exact matches for the values present in QgsRasterDataProviderTemporalCapabilities::allAvailableTemporalRanges().
    };
    Q_ENUM( RasterTemporalCapabilityFlag )

    /**
     * Flags for raster layer temporal capabilities.
     *
     * \since QGIS 3.28
     */
    Q_DECLARE_FLAGS( RasterTemporalCapabilityFlags, RasterTemporalCapabilityFlag )
    Q_FLAG( RasterTemporalCapabilityFlags )

    /**
     * Indicates the direction (forward or inverse) of a transform.
     *
     * \since QGIS 3.22
     */
    enum class TransformDirection SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsCoordinateTransform, TransformDirection ) : int
    {
      Forward SIP_MONKEYPATCH_COMPAT_NAME( ForwardTransform ), //!< Forward transform (from source to destination)
      Reverse SIP_MONKEYPATCH_COMPAT_NAME( ReverseTransform )  //!< Reverse/inverse transform (from destination to source)
    };
    Q_ENUM( TransformDirection )

    /**
     * Flags which adjust the coordinate transformations behave.
     *
     * \since QGIS 3.26
     */
    enum class CoordinateTransformationFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      BallparkTransformsAreAppropriate
      = 1 << 0, //!< Indicates that approximate "ballpark" results are appropriate for this coordinate transform. See QgsCoordinateTransform::setBallparkTransformsAreAppropriate() for further details.
      IgnoreImpossibleTransformations
      = 1 << 1, //!< Indicates that impossible transformations (such as those which attempt to transform between two different celestial bodies) should be silently handled and marked as invalid. See QgsCoordinateTransform::isTransformationPossible() and QgsCoordinateTransform::isValid().
    };
    Q_ENUM( CoordinateTransformationFlag )

    /**
     * Coordinate transformation flags.
     *
     * \since QGIS 3.26
     */
    Q_DECLARE_FLAGS( CoordinateTransformationFlags, CoordinateTransformationFlag )
    Q_FLAG( CoordinateTransformationFlags )

    /**
     * Policies controlling when rasterisation of content during renders is permitted.
     *
     * \since QGIS 3.44
     */
    enum class RasterizedRenderingPolicy : int
    {
      Default,      //!< Allow raster-based rendering in situations where it is required for correct rendering or where it will be faster than vector based rendering.
      PreferVector, //!< Prefer vector-based rendering, when the result will still be visually near-identical to a raster-based render. The render may be slower or result in larger output file sizes.
      ForceVector, //!< Always force vector-based rendering, even when the result will be visually different to a raster-based render. For example, this policy will ignore effects which require flattened rasters during renders such as layer-wide opacity or blend modes.
    };
    Q_ENUM( RasterizedRenderingPolicy )

    /**
     * Rendering formats.
     *
     * \since QGIS 4.4
     */
    enum class RenderFormat : int
    {
      Raster, //!< Raster-based rendering
      Vector, //!< Vector-based rendering
    };
    Q_ENUM( RenderFormat )

    /**
     * Flags which adjust the way maps are rendered.
     *
     * \since QGIS 3.22
     */
    enum class MapSettingsFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsMapSettings, Flag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Antialiasing = 0x01,             //!< Enable anti-aliasing for map rendering
      DrawEditingInfo = 0x02,          //!< Enable drawing of vertex markers for layers in editing mode
      ForceVectorOutput = 0x04,        //!< Vector graphics should not be cached and drawn as raster images. \deprecated QGIS 3.44. Use Qgis::RasterizedRenderingPolicy instead.
      UseAdvancedEffects = 0x08,       //!< Enable layer opacity and blending effects \deprecated QGIS 3.44. Use Qgis::RasterizedRenderingPolicy instead.
      DrawLabeling = 0x10,             //!< Enable drawing of labels on top of the map
      UseRenderingOptimization = 0x20, //!< Enable vector simplification and other rendering optimizations
      DrawSelection = 0x40,            //!< Whether vector selections should be shown in the rendered map
      DrawSymbolBounds = 0x80,         //!< Draw bounds of symbols (for debugging/testing)
      RenderMapTile = 0x100,           //!< Draw map such that there are no problems between adjacent tiles
      RenderPartialOutput = 0x200,     //!< Whether to make extra effort to update map image with partially rendered layers (better for interactive map canvas). Added in QGIS 3.0
      RenderPreviewJob = 0x400,        //!< Render is a 'canvas preview' render, and shortcuts should be taken to ensure fast rendering
      RenderBlocking = 0x800, //!< Render and load remote sources in the same thread to ensure rendering remote sources (svg and images). WARNING: this flag must NEVER be used from GUI based applications (like the main QGIS application) or crashes will result. Only for use in external scripts or QGIS server.
      LosslessImageRendering
      = 0x1000, //!< Render images losslessly whenever possible, instead of the default lossy jpeg rendering used for some destination devices (e.g. PDF). This flag only works with builds based on Qt 5.13 or later.
      Render3DMap = 0x2000,                //!< Render is for a 3D map
      HighQualityImageTransforms = 0x4000, //!< Enable high quality image transformations, which results in better appearance of scaled or rotated raster components of a map \since QGIS 3.24
      SkipSymbolRendering = 0x8000,        //!< Disable symbol rendering while still drawing labels if enabled \since QGIS 3.24
      ForceRasterMasks = 0x10000, //!< Force symbol masking to be applied using a raster method. This is considerably faster when compared to the vector method, but results in a inferior quality output. \since QGIS 3.26.1
      RecordProfile = 0x20000, //!< Enable run-time profiling while rendering \since QGIS 3.34
      AlwaysUseGlobalMasks
      = 0x40000, //!< When applying clipping paths for selective masking, always use global ("entire map") paths, instead of calculating local clipping paths per rendered feature. This results in considerably more complex vector exports in all current Qt versions. This flag only applies to vector map exports. \since QGIS 3.38
      DrawLabelSelection = 0x80000 //!< Whether vector selections should be change the rendering of associated labels \since QGIS 4.4
    };
    //! Map settings flags
    Q_DECLARE_FLAGS( MapSettingsFlags, MapSettingsFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsMapSettings, Flags )
    Q_ENUM( MapSettingsFlag )
    Q_FLAG( MapSettingsFlags )

    /**
     * Flags which affect rendering operations.
     *
     * \since QGIS 3.22
     */
    enum class RenderContextFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRenderContext, Flag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      DrawEditingInfo          = 0x01,  //!< Enable drawing of vertex markers for layers in editing mode
      ForceVectorOutput        = 0x02,  //!< Vector graphics should not be cached and drawn as raster images \deprecated QGIS 3.44. Use Qgis::RasterizedRenderingPolicy instead.
      UseAdvancedEffects       = 0x04,  //!< Enable layer opacity and blending effects \deprecated QGIS 3.44. Use Qgis::RasterizedRenderingPolicy instead.
      UseRenderingOptimization = 0x08,  //!< Enable vector simplification and other rendering optimizations
      DrawSelection            = 0x10,  //!< Whether vector selections should be shown in the rendered map
      DrawSymbolBounds         = 0x20,  //!< Draw bounds of symbols (for debugging/testing)
      RenderMapTile            = 0x40,  //!< Draw map such that there are no problems between adjacent tiles
      Antialiasing             = 0x80,  //!< Use antialiasing while drawing
      RenderPartialOutput      = 0x100, //!< Whether to make extra effort to update map image with partially rendered layers (better for interactive map canvas). Added in QGIS 3.0
      RenderPreviewJob         = 0x200, //!< Render is a 'canvas preview' render, and shortcuts should be taken to ensure fast rendering
      RenderBlocking           = 0x400, //!< Render and load remote sources in the same thread to ensure rendering remote sources (svg and images). WARNING: this flag must NEVER be used from GUI based applications (like the main QGIS application) or crashes will result. Only for use in external scripts or QGIS server.
      RenderSymbolPreview      = 0x800, //!< The render is for a symbol preview only and map based properties may not be available, so care should be taken to handle map unit based sizes in an appropriate way.
      LosslessImageRendering   = 0x1000, //!< Render images losslessly whenever possible, instead of the default lossy jpeg rendering used for some destination devices (e.g. PDF). This flag only works with builds based on Qt 5.13 or later.
      ApplyScalingWorkaroundForTextRendering = 0x2000, //!< Whether a scaling workaround designed to stablise the rendering of small font sizes (or for painters scaled out by a large amount) when rendering text. Generally this is recommended, but it may incur some performance cost.
      Render3DMap              = 0x4000, //!< Render is for a 3D map
      ApplyClipAfterReprojection = 0x8000, //!< Feature geometry clipping to mapExtent() must be performed after the geometries are transformed using coordinateTransform(). Usually feature geometry clipping occurs using the extent() in the layer's CRS prior to geometry transformation, but in some cases when extent() could not be accurately calculated it is necessary to clip geometries to mapExtent() AFTER transforming them using coordinateTransform().
      RenderingSubSymbol       = 0x10000, //!< Set whenever a sub-symbol of a parent symbol is currently being rendered. Can be used during symbol and symbol layer rendering to determine whether the symbol being rendered is a subsymbol. \since QGIS 3.24
      HighQualityImageTransforms = 0x20000, //!< Enable high quality image transformations, which results in better appearance of scaled or rotated raster components of a map \since QGIS 3.24
      SkipSymbolRendering      = 0x40000, //!< Disable symbol rendering while still drawing labels if enabled \since QGIS 3.24
      RecordProfile            = 0x80000, //!< Enable run-time profiling while rendering \since QGIS 3.34
      AlwaysUseGlobalMasks     = 0x100000, //!< When applying clipping paths for selective masking, always use global ("entire map") paths, instead of calculating local clipping paths per rendered feature. This results in considerably more complex vector exports in all current Qt versions. This flag only applies to vector map exports. \since QGIS 3.38
      DisableSymbolClippingToExtent = 0x200000, //!< Force symbol clipping to map extent to be disabled in all situations. This will result in slower rendering, and should only be used in situations where the feature clipping is always undesirable. \since QGIS 3.40
      RenderLayerTree = 0x400000,        //!< The render is for a layer tree display where map based properties are not available and where avoidance of long rendering freeze is crucial \since QGIS 3.44
      DrawLabelSelection = 0x800000     //!< Whether vector selections should be change the rendering of associated labels \since QGIS 4.4
    };
    //! Render context flags
    Q_DECLARE_FLAGS( RenderContextFlags, RenderContextFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsRenderContext, Flags )
    Q_ENUM( RenderContextFlag )
    Q_FLAG( RenderContextFlags )

    /**
     * Flags which control how map layer renderers behave.
     *
     * \since QGIS 3.34
     */
    enum class MapLayerRendererFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      RenderPartialOutputs = 1 << 0,  //!< The renderer benefits from rendering temporary in-progress preview renders. These are temporary results which will be used for the layer during rendering in-progress compositions, which will differ from the final layer render. They can be used for showing overlays or other information to users which help inform them about what is actually occurring during a slow layer render, but where these overlays and additional content is not wanted in the final layer renders. Another use case is rendering unsorted results as soon as they are available, before doing a final sorted render of the entire layer contents.
      RenderPartialOutputOverPreviousCachedImage = 1 << 1,//!< When rendering temporary in-progress preview renders, these preview renders can be drawn over any previously cached layer render we have for the same region. This can allow eg a low-resolution zoomed in version of the last map render to be used as a base painting surface to overdraw with incremental preview render outputs. If not set, an empty image will be used as the starting point for the render preview image.
      AffectsLabeling = 1 << 2, //!< The layer rendering will interact with the map labeling \since QGIS 3.40
    };
    Q_ENUM( MapLayerRendererFlag )

    /**
     * Flags which control how map layer renderers behave.
     *
     * \since QGIS 3.34
     */
    Q_DECLARE_FLAGS( MapLayerRendererFlags, MapLayerRendererFlag )
    Q_FLAG( MapLayerRendererFlags )

    /**
     * Flags which control how paint effects behave.
     *
     * \since QGIS 3.44
     */
    enum class PaintEffectFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      RequiresRasterization = 1 << 0, //!< The effect requires raster-based rendering.
    };
    Q_ENUM( PaintEffectFlag )

    /**
     * Flags which control how paint effects behave.
     *
     * \since QGIS 3.44
     */
    Q_DECLARE_FLAGS( PaintEffectFlags, PaintEffectFlag )
    Q_FLAG( PaintEffectFlags )

    // refs for below dox: https://github.com/qgis/QGIS/pull/1286#issuecomment-39806854
    // https://github.com/qgis/QGIS/pull/8573#issuecomment-445585826

    /**
     * Options for rendering text.
     * \since QGIS 3.22
     */
    enum class TextRenderFormat SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRenderContext, TextRenderFormat ) : int
    {
      AlwaysOutlines SIP_MONKEYPATCH_COMPAT_NAME(
        TextFormatAlwaysOutlines
      ), //!< Always render text using path objects (AKA outlines/curves). This setting guarantees the best quality rendering, even when using a raster paint surface (where sub-pixel path based text rendering is superior to sub-pixel text-based rendering). The downside is that text is converted to paths only, so users cannot open created vector outputs for post-processing in other applications and retain text editability.  This setting also guarantees complete compatibility with the full range of formatting options available through QgsTextRenderer and QgsTextFormat, some of which may not be possible to reproduce when using a vector-based paint surface and TextFormatAlwaysText mode. A final benefit to this setting is that vector exports created using text as outlines do not require all users to have the original fonts installed in order to display the text in its original style.
      AlwaysText SIP_MONKEYPATCH_COMPAT_NAME(
        TextFormatAlwaysText
      ), //!< Always render text as text objects. While this mode preserves text objects as text for post-processing in external vector editing applications, it can result in rendering artifacts or poor quality rendering, depending on the text format settings. Even with raster based paint devices, TextFormatAlwaysText can result in inferior rendering quality to TextFormatAlwaysOutlines. When rendering using TextFormatAlwaysText to a vector based device (e.g. PDF or SVG), care must be taken to ensure that the required fonts are available to users when opening the created files, or default fallback fonts will be used to display the output instead. (Although PDF exports MAY automatically embed some fonts when possible, depending on the user's platform).
      PreferText, //!< Render text as text objects, unless doing so results in rendering artifacts or poor quality rendering (depending on text format settings). When rendering using TextFormatAlwaysText to a vector based device (e.g. PDF or SVG), care must be taken to ensure that the required fonts are available to users when opening the created files, or default fallback fonts will be used to display the output instead. (Although PDF exports MAY automatically embed some fonts when possible, depending on the user's platform). \since QGIS 3.40
    };
    Q_ENUM( TextRenderFormat )

    /**
     * Various flags that affect drawing and placement of labels.
     *
     * Prior to QGIS 3.30 this was available as QgsLabelingEngineSettings::Flag
     *
     * \since QGIS 3.30
     */
    enum class LabelingFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLabelingEngineSettings, Flag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      UseAllLabels = 1 << 1,         //!< Whether to draw all labels even if there would be collisions
      UsePartialCandidates = 1 << 2, //!< Whether to use also label candidates that are partially outside of the map view
      // TODO QGIS 5.0: remove
      RenderOutlineLabels = 1 << 3,   //!< Whether to render labels as text or outlines. Deprecated and of QGIS 3.4.3 - use defaultTextRenderFormat() instead.
      DrawLabelRectOnly = 1 << 4,     //!< Whether to only draw the label rect and not the actual label text (used for unit tests)
      DrawCandidates = 1 << 5,        //!< Whether to draw rectangles of generated candidates (good for debugging)
      DrawUnplacedLabels = 1 << 6,    //!< Whether to render unplaced labels as an indicator/warning for users
      CollectUnplacedLabels = 1 << 7, //!< Whether unplaced labels should be collected in the labeling results (regardless of whether they are being rendered) \since QGIS 3.20
      DrawLabelMetrics = 1 << 8,      //!< Whether to render label metric guides (for debugging) \since QGIS 3.30
      IgnoreObstacles = 1 << 9,       //!< Disable obstacle handling \since QGIS 4.4
      SingleCandidateOnly = 1 << 10,  //!< Generate only the single least-cost candidate for each feature. Useful for fast labeling, such as interactive labeling previews. \since QGIS 4.4
      IgnoreOverlaps = 1 << 11,       //!< Disable overlap detection and search solver, immediately returning lowest cost candidate per feature \since QGIS 4.4
      DisableSearchTree = 1 << 12,    //!< Disable the creation of the label search tree \since QGIS 4.4
    };
    Q_ENUM( LabelingFlag )

    /**
     * Flags that affect drawing and placement of labels.
     *
     * Prior to QGIS 3.30 this was available as QgsLabelingEngineSettings::Flags
     *
     * \since QGIS 3.30
     */
    Q_DECLARE_FLAGS( LabelingFlags, LabelingFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsLabelingEngineSettings, Flags )
    Q_FLAG( LabelingFlags )

    /**
     * Labeling placement engine version.
     *
     * Prior to QGIS 3.30 this was available as QgsLabelingEngineSettings::PlacementEngineVersion
     *
     * \since QGIS 3.30
     */
    enum class LabelPlacementEngineVersion SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLabelingEngineSettings, PlacementEngineVersion ) : int
      {
      Version1 SIP_MONKEYPATCH_COMPAT_NAME( PlacementEngineVersion1 ), //!< Version 1, matches placement from QGIS <= 3.10.1
      Version2 SIP_MONKEYPATCH_COMPAT_NAME( PlacementEngineVersion2 ), //!< Version 2 (default for new projects since QGIS 3.12)
    };
    Q_ENUM( LabelPlacementEngineVersion )

    /**
     * Text orientations.
     *
     * \note Prior to QGIS 3.28 this was available as QgsTextFormat::TextOrientation
     *
     * \since QGIS 3.28
     */
    enum class TextOrientation SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsTextFormat, TextOrientation ) : int
    {
      Horizontal SIP_MONKEYPATCH_COMPAT_NAME( HorizontalOrientation ),       //!< Horizontally oriented text
      Vertical SIP_MONKEYPATCH_COMPAT_NAME( VerticalOrientation ),           //!< Vertically oriented text
      RotationBased SIP_MONKEYPATCH_COMPAT_NAME( RotationBasedOrientation ), //!< Horizontally or vertically oriented text based on rotation (only available for map labeling)
    };
    Q_ENUM( TextOrientation )

    /**
     * Text layout modes.
     *
     * \note Prior to QGIS 3.28 this was available as QgsTextRenderer::DrawMode
     *
     * \since QGIS 3.28
     */
    enum class TextLayoutMode SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsTextRenderer, DrawMode ) : int
    {
      Rectangle SIP_MONKEYPATCH_COMPAT_NAME( Rect ), //!< Text within rectangle layout mode
      Point,                                         //!< Text at point of origin layout mode
      Labeling SIP_MONKEYPATCH_COMPAT_NAME( Label ), //!< Labeling-specific layout mode
      RectangleCapHeightBased, //!< Similar to Rectangle mode, but uses cap height only when calculating font heights for the first line of text, and cap height + descent for subsequent lines of text \since QGIS 3.30
      RectangleAscentBased, //!< Similar to Rectangle mode, but uses ascents only when calculating font and line heights. \since QGIS 3.30
    };
    Q_ENUM( TextLayoutMode )

    /**
     * Text components.
     *
     * \note Prior to QGIS 3.28 this was available as QgsTextRenderer::TextPart
     *
     * \since QGIS 3.28
     */
    enum class TextComponent SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsTextRenderer, TextPart ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Text = 1 << 0,       //!< Text component
      Buffer = 1 << 1,     //!< Buffer component
      Background = 1 << 2, //!< Background shape
      Shadow = 1 << 3,     //!< Drop shadow
    };
    Q_ENUM( TextComponent )

    /**
     * Text components.
     *
     * \since QGIS 3.42
     */
    Q_DECLARE_FLAGS( TextComponents, TextComponent )
    Q_FLAG( TextComponents )

    /**
     * Text horizontal alignment.
     *
     * \note Prior to QGIS 3.28 this was available as QgsTextRenderer::HAlignment
     *
     * \since QGIS 3.28
     */
    enum class TextHorizontalAlignment SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsTextRenderer, HAlignment ) : int
    {
      Left SIP_MONKEYPATCH_COMPAT_NAME( AlignLeft ),       //!< Left align
      Center SIP_MONKEYPATCH_COMPAT_NAME( AlignCenter ),   //!< Center align
      Right SIP_MONKEYPATCH_COMPAT_NAME( AlignRight ),     //!< Right align
      Justify SIP_MONKEYPATCH_COMPAT_NAME( AlignJustify ), //!< Justify align
    };
    Q_ENUM( TextHorizontalAlignment )

    /**
     * Text vertical alignment.
     *
     * This enum controls vertical alignment of text in a predefined rectangular
     * bounding box. See also Qgis::TextCharacterVerticalAlignment.
     *
     * \note Prior to QGIS 3.28 this was available as QgsTextRenderer::VAlignment
     *
     * \since QGIS 3.28
     */
    enum class TextVerticalAlignment SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsTextRenderer, VAlignment ) : int
    {
      Top SIP_MONKEYPATCH_COMPAT_NAME( AlignTop ),                //!< Align to top
      VerticalCenter SIP_MONKEYPATCH_COMPAT_NAME( AlignVCenter ), //!< Center align
      Bottom SIP_MONKEYPATCH_COMPAT_NAME( AlignBottom ),          //!< Align to bottom
    };
    Q_ENUM( TextVerticalAlignment )

    /**
     * Text vertical alignment for characters.
     *
     * This enum controls vertical alignment of individual characters within a block
     * of text.
     *
     * \since QGIS 3.30
     */
    enum class TextCharacterVerticalAlignment : int
    {
      Normal,      //!< Adjacent characters are positioned in the standard way for text in the writing system in use
      SuperScript, //!< Characters are placed above the base line for normal text.
      SubScript,   //!< Characters are placed below the base line for normal text.
    };
    Q_ENUM( TextCharacterVerticalAlignment )

    /**
     * Flags controlling behavior of curved text generation.
     *
     * \since QGIS 4.0. Prior to QGIS 4.0 this was available as QgsTextRendererUtils::CurvedTextFlag
     */
    enum class CurvedTextFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsTextRendererUtils, CurvedTextFlag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      TruncateStringWhenLineIsTooShort = 1 << 0, //!< When a string is too long for the line, truncate characters instead of aborting the placement
      UseBaselinePlacement = 1 << 1,             //!< Generate placement based on the character baselines instead of centers
      UprightCharactersOnly = 1 << 2,            //!< Permit upright characters only. If not present then upside down text placement is permitted.
      ExtendLineToFitText = 1 << 3,              //!< When a string is too long for the line, extend the line's final segment to fit the entire string. \since QGIS 4.0
    };
    Q_ENUM( CurvedTextFlag )

    /**
     * Flags controlling behavior of curved text generation.
     *
     * \since QGIS 4.0. Prior to QGIS 4.0 this was available as QgsTextRendererUtils::CurvedTextFlags
     */
    Q_DECLARE_FLAGS( CurvedTextFlags, CurvedTextFlag )SIP_MONKEYPATCH_FLAGS_UNNEST( QgsTextRendererUtils, CurvedTextFlags )

    /**
     * Simplification algorithms for vector features.
     *
     * \note Prior to QGIS 3.38 this was available as QgsVectorSimplifyMethod::SimplifyAlgorithm
     *
     * \since QGIS 3.38
     */
    enum class VectorSimplificationAlgorithm SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsVectorSimplifyMethod, SimplifyAlgorithm ) : int
      {
      Distance = 0, //!< The simplification uses the distance between points to remove duplicate points
      SnapToGrid = 1, //!< The simplification uses a grid (similar to ST_SnapToGrid) to remove duplicate points
      Visvalingam = 2, //!< The simplification gives each point in a line an importance weighting, so that least important points are removed first
      SnappedToGridGlobal = 3, //!< Snap to a global grid based on the tolerance. Good for consistent results for incoming vertices, regardless of their feature
    };
    Q_ENUM( VectorSimplificationAlgorithm )

    /**
     * Simplification flags for vector feature rendering.
     *
     * \note Prior to QGIS 3.38 this was available as QgsVectorSimplifyMethod::SimplifyHint
     *
     * \since QGIS 3.38
     */
    enum class VectorRenderingSimplificationFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsVectorSimplifyMethod, SimplifyHint ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      NoSimplification = 0,           //!< No simplification can be applied
      GeometrySimplification = 1,     //!< The geometries can be simplified using the current map2pixel context state
      AntialiasingSimplification = 2, //!< The geometries can be rendered with 'AntiAliasing' disabled because of it is '1-pixel size'
      FullSimplification = 3,         //!< All simplification hints can be applied ( Geometry + AA-disabling )
    };
    Q_ENUM( VectorRenderingSimplificationFlag )

    /**
     * Simplification flags for vector feature rendering.
     *
     * \note Prior to QGIS 3.38 this was available as QgsVectorSimplifyMethod::SimplifyHints
     *
     * \since QGIS 3.38
     */
    Q_DECLARE_FLAGS( VectorRenderingSimplificationFlags, VectorRenderingSimplificationFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsVectorSimplifyMethod, SimplifyHints )
    Q_FLAG( VectorRenderingSimplificationFlags )

    /**
     * Rendering subcomponent properties.
     *
     * \since QGIS 3.22
     */
    enum class RenderSubcomponentProperty : int
    {
      Generic, //!< Generic subcomponent property
      ShadowOffset, //!< Shadow offset
      BlurSize, //!< Blur size
      GlowSpread, //!< Glow spread size
    };
    Q_ENUM( RenderSubcomponentProperty )

    /**
     * Selective masking source types.
     *
     * \since QGIS 4.0
     */
    enum class SelectiveMaskSourceType : int
    {
      SymbolLayer, //!< A mask generated from a symbol layer
      Label,       //!< A mask generated from a labeling provider
    };
    Q_ENUM( SelectiveMaskSourceType )

    /**
     * Types of vertex.
     * \since QGIS 3.22
     */
    enum class VertexType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsVertexId, VertexType ) : int
    {
      Segment SIP_MONKEYPATCH_COMPAT_NAME( SegmentVertex ) = 1,           //!< The actual start or end point of a segment
      Curve SIP_MONKEYPATCH_COMPAT_NAME( CurveVertex ) = 2,               //!< An intermediate point on a segment defining the curvature of the segment
      ControlPoint SIP_MONKEYPATCH_COMPAT_NAME( ControlPointVertex ) = 3, //!< A NURBS control point (does not lie on the curve) \since QGIS 4.0
    };
    Q_ENUM( VertexType )

    /**
     * Marker shapes.
     *
     * \note Prior to QGIS 3.24 this was available as QgsSimpleMarkerSymbolLayerBase::Shape
     *
     * \since QGIS 3.24
     */
    enum class MarkerShape SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsSimpleMarkerSymbolLayerBase, Shape ) : int
    {
      Square,              //!< Square
      Diamond,             //!< Diamond
      Pentagon,            //!< Pentagon
      Hexagon,             //!< Hexagon
      Triangle,            //!< Triangle
      EquilateralTriangle, //!< Equilateral triangle
      Star,                //!< Star
      Arrow,               //!< Arrow
      Circle,              //!< Circle
      Cross,               //!< Cross (lines only)
      CrossFill,           //!< Solid filled cross
      Cross2,              //!< Rotated cross (lines only), 'x' shape
      Line,                //!< Vertical line
      ArrowHead,           //!< Right facing arrow head (unfilled, lines only)
      ArrowHeadFilled,     //!< Right facing filled arrow head
      SemiCircle,          //!< Semi circle (top half)
      ThirdCircle,         //!< One third circle (top left third)
      QuarterCircle,       //!< Quarter circle (top left quarter)
      QuarterSquare,       //!< Quarter square (top left quarter)
      HalfSquare,          //!< Half square (left half)
      DiagonalHalfSquare,  //!< Diagonal half square (bottom left half)
      RightHalfTriangle,   //!< Right half of triangle
      LeftHalfTriangle,    //!< Left half of triangle
      Octagon,             //!< Octagon \since QGIS 3.18
      SquareWithCorners,   //!< A square with diagonal corners \since QGIS 3.18
      AsteriskFill,        //!< A filled asterisk shape \since QGIS 3.18
      HalfArc,             //!< A line-only half arc \since QGIS 3.20
      ThirdArc,            //!< A line-only one third arc \since QGIS 3.20
      QuarterArc,          //!< A line-only one quarter arc \since QGIS 3.20
      ParallelogramRight,  //!< Parallelogram that slants right \since QGIS 3.28
      ParallelogramLeft,   //!< Parallelogram that slants left \since QGIS 3.28
      Trapezoid,           //!< Trapezoid \since QGIS 3.28
      Shield,              //!< A shape consisting of a triangle attached to a rectangle \since QGIS 3.28
      DiamondStar,         //!< A 4-sided star \since QGIS 3.28
      Heart,               //!< Heart \since QGIS 3.28
      Decagon,             //!< Decagon \since QGIS 3.28
      RoundedSquare,       //!< A square with rounded corners \since QGIS 3.28
    };
    Q_ENUM( MarkerShape )

    /**
     * Defines how/where the symbols should be placed on a line.
     *
     * \note Prior to QGIS 3.24 this was available as QgsTemplatedLineSymbolLayerBase::Placement
     *
     * \since QGIS 3.24
     */
    enum class MarkerLinePlacement SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsTemplatedLineSymbolLayerBase, Placement ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Interval = 1 << 0,      //!< Place symbols at regular intervals
      Vertex = 1 << 1,        //!< Place symbols on every vertex in the line
      LastVertex = 1 << 2,    //!< Place symbols on the last vertex in the line
      FirstVertex = 1 << 3,   //!< Place symbols on the first vertex in the line
      CentralPoint = 1 << 4,  //!< Place symbols at the mid point of the line
      CurvePoint = 1 << 5,    //!< Place symbols at every virtual curve point in the line (used when rendering curved geometry types only)
      SegmentCenter = 1 << 6, //!< Place symbols at the center of every line segment
      InnerVertices = 1 << 7, //!< Inner vertices (i.e. all vertices except the first and last vertex) \since QGIS 3.24
    };
    Q_ENUM( MarkerLinePlacement )
    Q_DECLARE_FLAGS( MarkerLinePlacements, MarkerLinePlacement )
    Q_FLAG( MarkerLinePlacements )

    /**
     * Defines how/where the labels should be placed in a linear referencing symbol layer.
     *
     * \since QGIS 3.40
     */
    enum class LinearReferencingPlacement : int SIP_ENUM_BASETYPE( IntFlag )
    {
      IntervalCartesian2D = 1 << 0, //!< Place labels at regular intervals, using Cartesian distance calculations on a 2D plane
      IntervalZ = 1 << 1,           //!< Place labels at regular intervals, linearly interpolated using Z values
      IntervalM = 1 << 2,           //!< Place labels at regular intervals, linearly interpolated using M values
      Vertex = 1 << 3,              //!< Place labels on every vertex in the line
    };
    Q_ENUM( LinearReferencingPlacement )

    /**
     * Defines what quantity to use for the labels shown in a linear referencing symbol layer.
     *
     * \since QGIS 3.40
     */
    enum class LinearReferencingLabelSource : int
    {
      CartesianDistance2D, //!< Distance along line, calculated using Cartesian calculations on a 2D plane.
      Z,                   //!< Z values
      M,                   //!< M values
    };
    Q_ENUM( LinearReferencingLabelSource )

    /**
     * Gradient color sources.
     *
     * \note Prior to QGIS 3.24 this was available as QgsGradientFillSymbolLayer::GradientColorType
     *
     * \since QGIS 3.24
     */
    enum class GradientColorSource SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsGradientFillSymbolLayer, GradientColorType ) : int
    {
      SimpleTwoColor, //!< Simple two color gradient
      ColorRamp,      //!< Gradient color ramp
    };
    Q_ENUM( GradientColorSource )

    /**
     * Gradient types.
     *
     * \note Prior to QGIS 3.24 this was available as QgsGradientFillSymbolLayer::GradientType
     *
     * \since QGIS 3.24
     */
    enum class GradientType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsGradientFillSymbolLayer, GradientType ) : int
    {
      Linear,  //!< Linear gradient
      Radial,  //!< Radial (circular) gradient
      Conical, //!< Conical (polar) gradient
    };
    Q_ENUM( GradientType )

    /**
     * Symbol coordinate reference modes.
     *
     * \note Prior to QGIS 3.24 this was available as QgsGradientFillSymbolLayer::GradientCoordinateMode
     *
     * \since QGIS 3.24
     */
    enum class SymbolCoordinateReference SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsGradientFillSymbolLayer, GradientCoordinateMode ) : int
    {
      Feature,  //!< Relative to feature/shape being rendered
      Viewport, //!< Relative to the whole viewport/output device
    };
    Q_ENUM( SymbolCoordinateReference )

    /**
     * Gradient spread options, which control how gradients are rendered outside of their
     * start and end points.
     *
     * \note Prior to QGIS 3.24 this was available as QgsGradientFillSymbolLayer::GradientSpread
     *
     * \since QGIS 3.24
     */
    enum class GradientSpread SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsGradientFillSymbolLayer, GradientSpread ) : int
    {
      Pad,     //!< Pad out gradient using colors at endpoint of gradient
      Reflect, //!< Reflect gradient
      Repeat,  //!< Repeat gradient
    };
    Q_ENUM( GradientSpread )

    /**
     * Methods which define the number of points randomly filling a polygon.
     *
     * \note Prior to QGIS 3.24 this was available as QgsRandomMarkerFillSymbolLayer::CountMethod
     *
     * \since QGIS 3.24
     */
    enum class PointCountMethod SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRandomMarkerFillSymbolLayer, CountMethod ) : int
    {
      Absolute SIP_MONKEYPATCH_COMPAT_NAME( AbsoluteCount ),         //!< The point count is used as an absolute count of markers
      DensityBased SIP_MONKEYPATCH_COMPAT_NAME( DensityBasedCount ), //!< The point count is part of a marker density count
    };
    Q_ENUM( PointCountMethod )

    /**
     * Marker clipping modes.
     *
     * \since QGIS 3.24
     */
    enum class MarkerClipMode : int
    {
      NoClipping,       //!< No clipping, render complete markers
      Shape,            //!< Clip to polygon shape
      CentroidWithin,   //!< Render complete markers wherever their centroid falls within the polygon shape
      CompletelyWithin, //!< Render complete markers wherever the completely fall within the polygon shape
    };
    Q_ENUM( MarkerClipMode )

    /**
     * Line clipping modes.
     *
     * \since QGIS 3.24
     */
    enum class LineClipMode : int
    {
      ClipPainterOnly,    //!< Applying clipping on the painter only (i.e. line endpoints will coincide with polygon bounding box, but will not be part of the visible portion of the line)
      ClipToIntersection, //!< Clip lines to intersection with polygon shape (slower) (i.e. line endpoints will coincide with polygon exterior)
      NoClipping,         //!< Lines are not clipped, will extend to shape's bounding box.
    };
    Q_ENUM( LineClipMode )

    /**
     * Dash pattern line ending rules.
     *
     * \since QGIS 3.24
     */
    enum class DashPatternLineEndingRule : int
    {
      NoRule,   //!< No special rule
      FullDash, //!< Start or finish the pattern with a full dash
      HalfDash, //!< Start or finish the pattern with a half length dash
      FullGap,  //!< Start or finish the pattern with a full gap
      HalfGap,  //!< Start or finish the pattern with a half length gap
    };
    Q_ENUM( DashPatternLineEndingRule )

    /**
     * Dash pattern size adjustment options.
     *
     * \since QGIS 3.24
     */
    enum class DashPatternSizeAdjustment : int
    {
      ScaleBothDashAndGap, //!< Both the dash and gap lengths are adjusted equally
      ScaleDashOnly,       //!< Only dash lengths are adjusted
      ScaleGapOnly,        //!< Only gap lengths are adjusted
    };
    Q_ENUM( DashPatternSizeAdjustment )

    /**
     * Methods for modifying symbols by range in a graduated symbol renderer.
     *
     * \note Prior to QGIS 3.26 this was available as QgsGraduatedSymbolRenderer::GraduatedMethod
     *
     * \since QGIS 3.26
     */
    enum class GraduatedMethod SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsGraduatedSymbolRenderer, GraduatedMethod ) : int
    {
      Color SIP_MONKEYPATCH_COMPAT_NAME( GraduatedColor ), //!< Alter color of symbols
      Size SIP_MONKEYPATCH_COMPAT_NAME( GraduatedSize ),   //!< Alter size of symbols
    };
    Q_ENUM( GraduatedMethod )

    /**
     * Placement options for suffixes in the labels for axis of plots.
     *
     * \since QGIS 3.32
     */
    enum class PlotAxisSuffixPlacement
    {
      NoLabels,           //!< Do not place suffixes
      EveryLabel,         //!< Place suffix after every value label
      FirstLabel,         //!< Place suffix after the first label value only
      LastLabel,          //!< Place suffix after the last label value only
      FirstAndLastLabels, //!< Place suffix after the first and last label values only
    };
    Q_ENUM( PlotAxisSuffixPlacement )


    /**
     * Plots axis types.
     *
     * \since QGIS 4.0
     */
    enum class PlotAxisType
    {
      Interval,    //!< The axis represents a range of values
      Categorical, //!< The axis represents categories
    };
    Q_ENUM( PlotAxisType )

    /**
     * Pie chart label types.
     *
     * \since QGIS 4.0
     */
    enum class PieChartLabelType : int
    {
      NoLabels,   //!< Labels are not drawn
      Categories, //!< Category labels are drawn
      Values,     //!< Value labels are drawn
    };
    Q_ENUM( PieChartLabelType )

    /**
     * DpiMode enum
     * \since QGIS 3.26
     */
    enum class DpiMode
    {
      All = 7,       //!< All
      Off = 0,       //!< Off
      QGIS = 1,      //!< QGIS
      UMN = 2,       //!< UMN
      GeoServer = 4, //!< GeoServer
    };
    Q_ENUM( DpiMode )

    /**
     * DpiMode enum
     * \since QGIS 3.30
     */
    enum class TilePixelRatio
    {
      Undefined = 0,   //!< Undefined (not scale)
      StandardDpi = 1, //!< Standard (96 DPI)
      HighDpi = 2,     //!< High (192 DPI)
    };
    Q_ENUM( TilePixelRatio )

    // NOTE -- the hardcoded numbers here must match QFont::Capitalization!

    /**
     * String capitalization options.
     *
     * \note Prior to QGIS 3.24 this was available as QgsStringUtils::Capitalization
     *
     * \since QGIS 3.24
     */
    enum class Capitalization SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsStringUtils, Capitalization ) : int
    {
      MixedCase = 0,                 //!< Mixed case, ie no change
      AllUppercase = 1,              //!< Convert all characters to uppercase
      AllLowercase = 2,              //!< Convert all characters to lowercase
      ForceFirstLetterToCapital = 4, //!< Convert just the first letter of each word to uppercase, leave the rest untouched
      SmallCaps = 5,                 //!< Mixed case small caps \since QGIS 3.24
      TitleCase = 1004, //!< Simple title case conversion - does not fully grammatically parse the text and uses simple rules only. Note that this method does not convert any characters to lowercase, it only uppercases required letters. Callers must ensure that input strings are already lowercased.
      UpperCamelCase = 1005, //!< Convert the string to upper camel case. Note that this method does not unaccent characters.
      AllSmallCaps = 1006,   //!< Force all characters to small caps \since QGIS 3.24
    };
    Q_ENUM( Capitalization )

    /**
     * Flags which control the behavior of rendering text.
     *
     * \since QGIS 3.24
     */
    enum class TextRendererFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      WrapLines = 1 << 0, //!< Automatically wrap long lines of text
    };
    Q_ENUM( TextRendererFlag )
    Q_DECLARE_FLAGS( TextRendererFlags, TextRendererFlag )
    Q_FLAG( TextRendererFlags )

    /**
     * Available methods for converting map scales to tile zoom levels.
     *
     * \since QGIS 3.26
     */
    enum class ScaleToTileZoomLevelMethod : int
    {
      MapBox, //!< Uses a scale doubling approach to account for hi-DPI tiles, and rounds to the nearest tile level for the map scale
      Esri,   //!< No scale doubling, always rounds down when matching to available tile levels
    };
    Q_ENUM( ScaleToTileZoomLevelMethod );

    /**
     * Angular directions.
     *
     * \since QGIS 3.24
     */
    enum class AngularDirection SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsCurve, Orientation ) : int
    {
      Clockwise,        //!< Clockwise direction
      CounterClockwise, //!< Counter-clockwise direction
      NoOrientation,    //!< Unknown orientation or sentinel value
    };
    Q_ENUM( AngularDirection )

    /**
     * Usage of the renderer.
     *
     * \since QGIS 3.24
     */
    enum class RendererUsage : int
    {
      View,    //!< Renderer used for displaying on screen
      Export,  //!< Renderer used for printing or exporting to a file
      Unknown, //!< Renderer used for unknown usage
    };
    Q_ENUM( RendererUsage )

    /**
     * Flags controlling behavior of map canvases.
     *
     * \since QGIS 3.40
     */
    enum class MapCanvasFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      ShowMainAnnotationLayer = 1 << 0, //!< The project's main annotation layer should be rendered in the canvas
    };
    Q_ENUM( MapCanvasFlag )

    /**
     * Flags controlling behavior of map canvases.
     *
     * \since QGIS 3.40
     */
    Q_DECLARE_FLAGS( MapCanvasFlags, MapCanvasFlag )
    Q_FLAG( MapCanvasFlags )

    /**
     * Synchronization of 2D map canvas and 3D view
     *
     * \since QGIS 3.26
     */
    enum class ViewSyncModeFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Sync3DTo2D = 1 << 0, //!< Synchronize 3D view camera to the main map canvas extent
      Sync2DTo3D = 1 << 1, //!< Update the 2D main canvas extent to include the viewed area from the 3D view
    };
    Q_ENUM( ViewSyncModeFlag )
    Q_DECLARE_FLAGS( ViewSyncModeFlags, ViewSyncModeFlag )

    /**
     * Modes for recentering map canvases.
     *
     * \since QGIS 3.30
     */
    enum class MapRecenteringMode
    {
      Always,                   //!< Always recenter map
      WhenOutsideVisibleExtent, //!< Only recenter map when new center would be outside of current visible extent
      Never,                    //!< Never recenter map
    };
    Q_ENUM( MapRecenteringMode )

    /**
     * History provider backends.
     *
     * \since QGIS 3.24
     */
    enum class HistoryProviderBackend : int SIP_ENUM_BASETYPE( IntFlag )
    {
      LocalProfile = 1 << 0, //!< Local profile
                             //      Project = 1 << 1, //!< QGIS Project  (not yet implemented)
    };
    Q_ENUM( HistoryProviderBackend )
    Q_DECLARE_FLAGS( HistoryProviderBackends, HistoryProviderBackend )
    Q_FLAG( HistoryProviderBackends )

    /**
     * Stored query storage backends.
     *
     * \since QGIS 3.44
     */
    enum class QueryStorageBackend : int
    {
      LocalProfile,   //!< Local user profile
      CurrentProject, //!< Current QGIS project
    };
    Q_ENUM( QueryStorageBackend )

    /**
     * Processing data source types.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessing::SourceType
     *
     * \since QGIS 3.36
     */
    enum class ProcessingSourceType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProcessing, SourceType ) : int
    {
      MapLayer SIP_MONKEYPATCH_COMPAT_NAME( TypeMapLayer ) = -2,                   //!< Any map layer type (raster, vector, mesh, point cloud, annotation or plugin layer)
      VectorAnyGeometry SIP_MONKEYPATCH_COMPAT_NAME( TypeVectorAnyGeometry ) = -1, //!< Any vector layer with geometry
      VectorPoint SIP_MONKEYPATCH_COMPAT_NAME( TypeVectorPoint ) = 0,              //!< Vector point layers
      VectorLine SIP_MONKEYPATCH_COMPAT_NAME( TypeVectorLine ) = 1,                //!< Vector line layers
      VectorPolygon SIP_MONKEYPATCH_COMPAT_NAME( TypeVectorPolygon ) = 2,          //!< Vector polygon layers
      Raster SIP_MONKEYPATCH_COMPAT_NAME( TypeRaster ) = 3,                        //!< Raster layers
      File SIP_MONKEYPATCH_COMPAT_NAME( TypeFile ) = 4,                            //!< Files (i.e. non map layer sources, such as text files)
      Vector SIP_MONKEYPATCH_COMPAT_NAME( TypeVector ) = 5,          //!< Tables (i.e. vector layers with or without geometry). When used for a sink this indicates the sink has no geometry.
      Mesh SIP_MONKEYPATCH_COMPAT_NAME( TypeMesh ) = 6,              //!< Mesh layers \since QGIS 3.6
      Plugin SIP_MONKEYPATCH_COMPAT_NAME( TypePlugin ) = 7,          //!< Plugin layers \since QGIS 3.22
      PointCloud SIP_MONKEYPATCH_COMPAT_NAME( TypePointCloud ) = 8,  //!< Point cloud layers \since QGIS 3.22
      Annotation SIP_MONKEYPATCH_COMPAT_NAME( TypeAnnotation ) = 9,  //!< Annotation layers \since QGIS 3.22
      VectorTile SIP_MONKEYPATCH_COMPAT_NAME( TypeVectorTile ) = 10, //!< Vector tile layers \since QGIS 3.32
      TiledScene = 11                                                //!< Tiled scene layers \since QGIS 4.0
    };
    Q_ENUM( ProcessingSourceType )


    /**
     * Flags indicating how and when an processing provider operates and should be exposed to users.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingProvider::Flag
     *
     * \since QGIS 3.36
     */
    enum class ProcessingProviderFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProcessingProvider, Flag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      DeemphasiseSearchResults SIP_MONKEYPATCH_COMPAT_NAME( FlagDeemphasiseSearchResults )
      = 1 << 1, //!< Algorithms should be de-emphasised in the search results when searching for algorithms. Use for low-priority providers or those with substantial known issues.
      CompatibleWithVirtualRaster SIP_MONKEYPATCH_COMPAT_NAME( FlagCompatibleWithVirtualRaster ) = 1 << 2, //!< The processing provider's algorithms can work with QGIS virtualraster data provider \since QGIS 3.36
    };
    Q_ENUM( ProcessingProviderFlag );

    /**
     * Flags indicating how and when an processing provider operates and should be exposed to users.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingProvider::Flags
     *
     * \since QGIS 3.36
     */
    Q_DECLARE_FLAGS( ProcessingProviderFlags, ProcessingProviderFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsProcessingProvider, Flags )
    Q_FLAG( ProcessingProviderFlags )

    /**
     * Flags indicating how and when an algorithm operates and should be exposed to users.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingAlgorithm::Flag
     *
     * \since QGIS 3.36
     */
    enum class ProcessingAlgorithmFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProcessingAlgorithm, Flag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      HideFromToolbox SIP_MONKEYPATCH_COMPAT_NAME( FlagHideFromToolbox ) = 1 << 1, //!< Algorithm should be hidden from the toolbox
      HideFromModeler SIP_MONKEYPATCH_COMPAT_NAME( FlagHideFromModeler ) = 1 << 2, //!< Algorithm should be hidden from the modeler
      SupportsBatch SIP_MONKEYPATCH_COMPAT_NAME( FlagSupportsBatch ) = 1 << 3,  //!< Algorithm supports batch mode
      CanCancel SIP_MONKEYPATCH_COMPAT_NAME( FlagCanCancel ) = 1 << 4, //!< Algorithm can be canceled
      RequiresMatchingCrs SIP_MONKEYPATCH_COMPAT_NAME( FlagRequiresMatchingCrs ) = 1 << 5, //!< Algorithm requires that all input layers have matching coordinate reference systems
      NoThreading SIP_MONKEYPATCH_COMPAT_NAME( FlagNoThreading ) = 1 << 6, //!< Algorithm is not thread safe and cannot be run in a background thread, e.g. for algorithms which manipulate the current project, layer selections, or with external dependencies which are not thread-safe.
      DisplayNameIsLiteral SIP_MONKEYPATCH_COMPAT_NAME( FlagDisplayNameIsLiteral ) = 1 << 7, //!< Algorithm's display name is a static literal string, and should not be translated or automatically formatted. For use with algorithms named after commands, e.g. GRASS 'v.in.ogr'.
      SupportsInPlaceEdits SIP_MONKEYPATCH_COMPAT_NAME( FlagSupportsInPlaceEdits ) = 1 << 8, //!< Algorithm supports in-place editing
      KnownIssues SIP_MONKEYPATCH_COMPAT_NAME( FlagKnownIssues ) = 1 << 9, //!< Algorithm has known issues
      CustomException SIP_MONKEYPATCH_COMPAT_NAME( FlagCustomException ) = 1 << 10, //!< Algorithm raises custom exception notices, don't use the standard ones
      PruneModelBranchesBasedOnAlgorithmResults SIP_MONKEYPATCH_COMPAT_NAME( FlagPruneModelBranchesBasedOnAlgorithmResults ) = 1 << 11, //!< Algorithm results will cause remaining model branches to be pruned based on the results of running the algorithm
      SkipGenericModelLogging SIP_MONKEYPATCH_COMPAT_NAME( FlagSkipGenericModelLogging ) = 1 << 12, //!< When running as part of a model, the generic algorithm setup and results logging should be skipped
      NotAvailableInStandaloneTool SIP_MONKEYPATCH_COMPAT_NAME( FlagNotAvailableInStandaloneTool ) = 1 << 13, //!< Algorithm should not be available from the standalone "qgis_process" tool. Used to flag algorithms which make no sense outside of the QGIS application, such as "select by..." style algorithms.
      RequiresProject SIP_MONKEYPATCH_COMPAT_NAME( FlagRequiresProject ) = 1 << 14, //!< The algorithm requires that a valid QgsProject is available from the processing context in order to execute
      SecurityRisk = 1 << 15, //!< The algorithm represents a potential security risk if executed with untrusted inputs. \since QGIS 3.40
      Deprecated SIP_MONKEYPATCH_COMPAT_NAME( FlagDeprecated ) = HideFromToolbox | HideFromModeler, //!< Algorithm is deprecated
    };
    Q_ENUM( ProcessingAlgorithmFlag );

    /**
     * Flags indicating how and when an algorithm operates and should be exposed to users.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingAlgorithm::Flags
     *
     * \since QGIS 3.36
     */
    Q_DECLARE_FLAGS( ProcessingAlgorithmFlags, ProcessingAlgorithmFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsProcessingAlgorithm, Flags )
    Q_FLAG( ProcessingAlgorithmFlags )

    /**
     * Flags describing algorithm behavior for documentation purposes.
     *
     * \since QGIS 3.40
     */
    enum class ProcessingAlgorithmDocumentationFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      RegeneratesPrimaryKey = 1 << 0, //!< Algorithm always drops any existing primary keys or FID values and regenerates them in outputs
      RegeneratesPrimaryKeyInSomeScenarios = 1 << 1, //!< Algorithm may drop the existing primary keys or FID values in some scenarios, depending on algorithm inputs and parameters
      RespectsEllipsoid = 1 << 2, //!< Algorithm respects the context's ellipsoid settings, and uses ellipsoidal based measurements. \since QGIS 4.0
    };
    Q_ENUM( ProcessingAlgorithmDocumentationFlag )

    /**
     * Flags describing algorithm behavior for documentation purposes.
     *
     * \since QGIS 3.40
     */
    Q_DECLARE_FLAGS( ProcessingAlgorithmDocumentationFlags, ProcessingAlgorithmDocumentationFlag )
    Q_FLAG( ProcessingAlgorithmDocumentationFlags )

    /**
     * Property availability, used for QgsProcessingAlgorithm::VectorProperties
     * in order to determine if properties are available or not.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingAlgorithm::PropertyAvailability
     *
     * \since QGIS 3.36
     */
    enum class ProcessingPropertyAvailability SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProcessingAlgorithm, PropertyAvailability ) : int
    {
      NotAvailable, //!< Properties are not available
      Available,    //!< Properties are available
    };
    Q_ENUM( ProcessingPropertyAvailability )

    /**
     * Logging level for algorithms to use when pushing feedback messages.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingContext::LogLevel
     *
     * \since QGIS 3.36
     */
    enum class ProcessingLogLevel SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProcessingContext, LogLevel ) : int
    {
      DefaultLevel = 0, //!< Default logging level
      Verbose,          //!< Verbose logging
      ModelDebug,       //!< Model debug level logging. Includes verbose logging and other outputs useful for debugging models \since QGIS 3.34
    };
    Q_ENUM( ProcessingLogLevel )

    /**
     * Types of modes which Processing widgets can be created for.
     *
     * \note Prior to QGIS 3.44 this was available as QgsProcessingGui::WidgetType
     *
     * \since QGIS 3.44
     */
    enum class ProcessingMode
    {
      Standard, //!< Standard (single-run) algorithm mode
      Batch,    //!< Batch processing mode
      Modeler,  //!< Modeler mode
    };
    Q_ENUM( ProcessingMode )

    /**
     * Standard menu groups for Processing tools
     *
     * \since QGIS 4.4
     */
    enum class ProcessingMenu
    {
      VectorAnalysis,       //!< Vector Analysis menu
      VectorResearch,       //!< Vector Research menu
      VectorGeoprocessing,  //!< Vector Geoprocessing menu
      VectorGeometry,       //!< Vector Geometry menu
      VectorDataManagement, //!< Vector Data Management menu
      VectorGeneral,        //!< Vector (top-level) menu
      RasterProjections,    //!< Raster Projections menu
      RasterConversion,     //!< Raster Conversion menu
      RasterExtraction,     //!< Raster Extraction menu
      RasterAnalysis,       //!< Raster Analysis menu
      RasterMiscellaneous,  //!< Raster Miscellaneous menu
      RasterGeneral,        //!< Raster (top-level) menu
    };
    Q_ENUM( ProcessingMenu )

    /**
     * Flags which control behavior for a Processing feature source.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingFeatureSourceDefinition::Flag
     *
     * \since QGIS 3.36
     */
    enum class ProcessingFeatureSourceDefinitionFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProcessingFeatureSourceDefinition, Flag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      OverrideDefaultGeometryCheck SIP_MONKEYPATCH_COMPAT_NAME( FlagOverrideDefaultGeometryCheck )
      = 1 << 0, //!< If set, the default geometry check method (as dictated by QgsProcessingContext) will be overridden for this source
      CreateIndividualOutputPerInputFeature SIP_MONKEYPATCH_COMPAT_NAME( FlagCreateIndividualOutputPerInputFeature )
      = 1 << 1, //!< If set, every feature processed from this source will be placed into its own individually created output destination. Support for this flag depends on how an algorithm is executed.
    };
    Q_ENUM( ProcessingFeatureSourceDefinitionFlag )

    /**
     * Flags which control behavior for a Processing feature source.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingFeatureSourceDefinition::Flags
     *
     * \since QGIS 3.36
     */
    Q_DECLARE_FLAGS( ProcessingFeatureSourceDefinitionFlags, ProcessingFeatureSourceDefinitionFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsProcessingFeatureSourceDefinition, Flags )
    Q_FLAG( ProcessingFeatureSourceDefinitionFlags )

    /**
     * Flags which control how QgsProcessingFeatureSource fetches features.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingFeatureSource::Flag
     *
     * \since QGIS 3.36
     */
    enum class ProcessingFeatureSourceFlag SIP_ENUM_BASETYPE( IntFlag ) SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProcessingFeatureSource, Flag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      SkipGeometryValidityChecks SIP_MONKEYPATCH_COMPAT_NAME( FlagSkipGeometryValidityChecks ) = 1 << 1, //!< Invalid geometry checks should always be skipped. This flag can be useful for algorithms which always require invalid geometries, regardless of any user settings (e.g. "repair geometry" type algorithms).
    };
    Q_ENUM( ProcessingFeatureSourceFlag )

    /**
     * Flags which control how QgsProcessingFeatureSource fetches features.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingFeatureSource::Flags
     *
     * \since QGIS 3.36
     */
    Q_DECLARE_FLAGS( ProcessingFeatureSourceFlags, ProcessingFeatureSourceFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsProcessingFeatureSource, Flags )
    Q_FLAG( ProcessingFeatureSourceFlags )

    /**
     * Flags which dictate the behavior of Processing parameter types.
     *
     * Each parameter type can offer a number of additional flags to fine tune its behavior
     * and capabilities.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingParameterType::ParameterFlag
     *
     * \since QGIS 3.36
     */
    enum class ProcessingParameterTypeFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProcessingParameterType, ParameterFlag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      ExposeToModeler = 1 //!< Is this parameter available in the modeler. Is set to on by default.
    };
    Q_ENUM( ProcessingParameterTypeFlag )

    /**
     * Flags which dictate the behavior of Processing parameter types.
     *
     * Each parameter type can offer a number of additional flags to fine tune its behavior
     * and capabilities.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingParameterType::ParameterFlags
     *
     * \since QGIS 3.36
     */
    Q_DECLARE_FLAGS( ProcessingParameterTypeFlags, ProcessingParameterTypeFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsProcessingParameterType, ParameterFlags )
    Q_FLAG( ProcessingParameterTypeFlags )

    /**
     * Flags which dictate the behavior of Processing parameters.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingParameterDefinition::Flag
     *
     * \since QGIS 3.36
     */
    enum class ProcessingParameterFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProcessingParameterDefinition, Flag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Advanced SIP_MONKEYPATCH_COMPAT_NAME( FlagAdvanced ) = 1 << 1, //!< Parameter is an advanced parameter which should be hidden from users by default
      Hidden SIP_MONKEYPATCH_COMPAT_NAME( FlagHidden ) = 1 << 2, //!< Parameter is hidden and should not be shown to users
      Optional SIP_MONKEYPATCH_COMPAT_NAME( FlagOptional ) = 1 << 3, //!< Parameter is optional
      IsModelOutput SIP_MONKEYPATCH_COMPAT_NAME( FlagIsModelOutput ) = 1 << 4, //!< Destination parameter is final output. The parameter name will be used.
    };
    Q_ENUM( ProcessingParameterFlag )

    /**
     * Flags which dictate the behavior of Processing parameters.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingParameterDefinition::Flags
     *
     * \since QGIS 3.36
     */
    Q_DECLARE_FLAGS( ProcessingParameterFlags, ProcessingParameterFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsProcessingParameterDefinition, Flags )
    Q_FLAG( ProcessingParameterFlags )

    /**
     * Flags which dictate the behavior of QgsProcessingParameterFile.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingParameterFile::Behavior
     *
     * \since QGIS 3.36
     */
    enum class ProcessingFileParameterBehavior SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProcessingParameterFile, Behavior ) : int
      {
      File = 0, //!< Parameter is a single file
      Folder, //!< Parameter is a folder
    };
    Q_ENUM( ProcessingFileParameterBehavior )

    /**
     * Processing numeric parameter data types.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingParameterNumber::Type
     *
     * \since QGIS 3.36
     */
    enum class ProcessingNumberParameterType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProcessingParameterNumber, Type ) : int
    {
      Integer, //!< Integer values
      Double,  //!< Double/float values
    };
    Q_ENUM( ProcessingNumberParameterType )

    /**
     * Processing field parameter data types.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingParameterField::DataType
     *
     * \since QGIS 3.36
     */
    enum class ProcessingFieldParameterDataType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProcessingParameterField, DataType ) : int
    {
      Any = -1,     //!< Accepts any field
      Numeric = 0,  //!< Accepts numeric fields
      String = 1,   //!< Accepts string fields
      DateTime = 2, //!< Accepts datetime fields
      Binary = 3,   //!< Accepts binary fields, since QGIS 3.34
      Boolean = 4,  //!< Accepts boolean fields, since QGIS 3.34
    };
    Q_ENUM( ProcessingFieldParameterDataType )

    /**
     * Processing date time parameter data types.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingParameterDateTime::Type
     *
     * \since QGIS 3.36
     */
    enum class ProcessingDateTimeParameterDataType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProcessingParameterDateTime, Type ) : int
    {
      DateTime, //!< Datetime values
      Date,     //!< Date values
      Time,     //!< Time values
    };
    Q_ENUM( ProcessingDateTimeParameterDataType )

    /**
     * Processing model child parameter sources.
     *
     * \since QGIS 3.34
     */
    enum class ProcessingModelChildParameterSource : int
    {
      ModelParameter, //!< Parameter value is taken from a parent model parameter
      ChildOutput,    //!< Parameter value is taken from an output generated by a child algorithm
      StaticValue,    //!< Parameter value is a static value
      Expression,     //!< Parameter value is taken from an expression, evaluated just before the algorithm runs
      ExpressionText, //!< Parameter value is taken from a text with expressions, evaluated just before the algorithm runs. \deprecated QGIS 4.4. Use Expression or StaticValue instead.
      ModelOutput,    //!< Parameter value is linked to an output parameter for the model
    };
    Q_ENUM( ProcessingModelChildParameterSource )

    /**
     * Reflects the status of a child algorithm in a Processing model.
     *
     * \since QGIS 3.38
     */
    enum class ProcessingModelChildAlgorithmExecutionStatus : int
    {
      NotExecuted, //!< Child has not been executed
      Success,     //!< Child was successfully executed
      Failed,      //!< Child encountered an error while executing
    };
    Q_ENUM( ProcessingModelChildAlgorithmExecutionStatus )

    /**
     * Defines the type of input layer for a Processing TIN input.
     *
     * \note Prior to QGIS 3.36 this was available as QgsProcessingParameterTinInputLayers::Type
     *
     * \since QGIS 3.36
     */
    enum class ProcessingTinInputLayerType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProcessingParameterTinInputLayers, Type ) : int
    {
      Vertices,       //!< Input that adds only vertices
      StructureLines, //!< Input that adds add structure lines
      BreakLines      //!< Input that adds vertices and break lines
    };
    Q_ENUM( ProcessingTinInputLayerType )

    /**
     * CRS definition formats.
     *
     * \since QGIS 3.24
     */
    enum class CrsDefinitionFormat SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsCoordinateReferenceSystem, Format ) : int
    {
      Wkt SIP_MONKEYPATCH_COMPAT_NAME( FormatWkt ),   //!< WKT format (always recommended over proj string format)
      Proj SIP_MONKEYPATCH_COMPAT_NAME( FormatProj ), //!< Proj string format
    };
    Q_ENUM( CrsDefinitionFormat )

    /**
     * Split policy for field domains.
     *
     * When a feature is split into multiple parts, defines how the value of attributes
     * following the domain are computed.
     *
     * \since QGIS 3.26
     */
    enum class FieldDomainSplitPolicy : int
    {
      DefaultValue,  //!< Use default field value
      Duplicate,     //!< Duplicate original value
      GeometryRatio, //!< New values are computed by the ratio of their area/length compared to the area/length of the original feature
      UnsetField,    //!< Clears the field value so that the data provider backend will populate using any backend triggers or similar logic \since QGIS 3.30
    };
    Q_ENUM( FieldDomainSplitPolicy )

    /**
     * Merge policy for field domains.
     *
     * When a feature is built by merging multiple features, defines how the value of
     * attributes following the domain are computed.
     *
     * \since QGIS 3.26
     */
    enum class FieldDomainMergePolicy : int
    {
      DefaultValue,     //!< Use default field value
      Sum,              //!< Sum of values
      GeometryWeighted, //!< New values are computed as the weighted average of the source values
      UnsetField,       //!< Clears the field value so that the data provider backend will populate using any backend triggers or similar logic \since QGIS 3.44
      LargestGeometry,  //!< Use value from the feature with the largest geometry \since QGIS 3.44
      MinimumValue,     //!< Use the minimum value from the features-to-be-merged \since QGIS 3.44
      MaximumValue,     //!< Use the maximum value from the features-to-be-merged \since QGIS 3.44
      SetToNull,        //!< Use a null value \since QGIS 3.44
    };
    Q_ENUM( FieldDomainMergePolicy )

    /**
     * Duplicate policy for fields.
     *
     * When a feature is duplicated, defines how the value of attributes are computed.
     *
     * \since QGIS 3.38
     */
    enum class FieldDuplicatePolicy : int
    {
      DefaultValue, //!< Use default field value
      Duplicate,    //!< Duplicate original value
      UnsetField,   //!< Clears the field value so that the data provider backend will populate using any backend triggers or similar logic \since QGIS 3.30
    };
    Q_ENUM( FieldDuplicatePolicy )

    /**
     * Types of field domain
     *
     * \since QGIS 3.26
     */
    enum class FieldDomainType : int
    {
      Coded, //!< Coded field domain
      Range, //!< Numeric range field domain (min/max)
      Glob,  //!< Glob string pattern field domain
    };
    Q_ENUM( FieldDomainType )

    /**
     * Transaction mode.
     *
     * \since QGIS 3.26
     */
    enum class TransactionMode : int
    {
      Disabled = 0,        //!< Edits are buffered locally and sent to the provider when toggling layer editing mode.
      AutomaticGroups = 1, //!< Automatic transactional editing means that on supported datasources (postgres and geopackage databases) the edit state of all tables that originate from the same database are synchronized and executed in a server side transaction.
      BufferedGroups = 2, //!< Buffered transactional editing means that all editable layers in the buffered transaction group are toggled synchronously and all edits are saved in a local edit buffer. Saving changes is executed within a single transaction on all layers (per provider).
    };
    Q_ENUM( TransactionMode )

    /**
     * Altitude clamping.
     *
     * \since QGIS 3.26
     */
    enum class AltitudeClamping : int
    {
      Absolute, //!< Elevation is taken directly from feature and is independent of terrain height (final elevation = feature elevation)
      Relative, //!< Elevation is relative to terrain height (final elevation = terrain elevation + feature elevation)
      Terrain,  //!< Elevation is clamped to terrain (final elevation = terrain elevation)
    };
    Q_ENUM( AltitudeClamping )

    /**
     * Altitude binding.
     *
     * \since QGIS 3.26
     */
    enum class AltitudeBinding : int
    {
      Vertex,   //!< Clamp every vertex of feature
      Centroid, //!< Clamp just centroid of feature
    };
    Q_ENUM( AltitudeBinding )

    /**
     * Describes how the limits of a range are handled.
     *
     * \since QGIS 3.38
     */
    enum class RangeLimits : int
    {
      IncludeBoth = 0,          //!< Both lower and upper values are included in the range
      IncludeLowerExcludeUpper, //!< Lower value is included in the range, upper value is excluded
      ExcludeLowerIncludeUpper, //!< Lower value is excluded from the range, upper value in inccluded
      ExcludeBoth,              //!< Both lower and upper values are excluded from the range
    };
    Q_ENUM( RangeLimits )

    /**
     * Raster layer elevation modes.
     *
     * \since QGIS 3.38
     */
    enum class RasterElevationMode : int
    {
      FixedElevationRange = 0,        //!< Layer has a fixed elevation range
      RepresentsElevationSurface = 1, //!< Pixel values represent an elevation surface
      FixedRangePerBand = 2,          //!< Layer has a fixed (manually specified) elevation range per band
      DynamicRangePerBand = 3,        //!< Layer has a elevation range per band, calculated dynamically from an expression
    };
    Q_ENUM( RasterElevationMode )

    /**
     * Mesh layer elevation modes.
     *
     * \since QGIS 3.38
     */
    enum class MeshElevationMode : int
    {
      FixedElevationRange = 0, //!< Layer has a fixed elevation range
      FromVertices = 1,        //!< Elevation should be taken from mesh vertices
      FixedRangePerGroup = 2,  //!< Layer has a fixed (manually specified) elevation range per group
    };
    Q_ENUM( MeshElevationMode )

    /**
     * Between line constraints which can be enabled
     *
     * \since QGIS 3.26
     */
    enum class BetweenLineConstraint SIP_MONKEYPATCH_SCOPEENUM : int
    {
      NoConstraint,  //!< No additional constraint
      Perpendicular, //!< Perpendicular
      Parallel       //!< Parallel
    };
    Q_ENUM( BetweenLineConstraint )

    /**
     * Designates whether the line extension constraint is currently soft locked
     * with the previous or next vertex of the locked one.
     * \since QGIS 3.26
     */
    enum class LineExtensionSide : int
    {
      BeforeVertex, //!< Lock to previous vertex
      AfterVertex,  //!< Lock to next vertex
      NoVertex,     //!< Don't lock to vertex
    };
    Q_ENUM( LineExtensionSide )


    /**
     * Advanced digitizing constraint type.
     * \since QGIS 3.32
     */
    enum class CadConstraintType : int
    {
      Generic,     //!< Generic value
      Angle,       //!< Angle value
      Distance,    //!< Distance value
      XCoordinate, //!< X Coordinate value
      YCoordinate, //!< Y Coordinate value
      ZValue,      //!< Z value
      MValue,      //!< M value
    };
    Q_ENUM( CadConstraintType )

    /**
     * Advanced digitizing measurement display types.
     * \since QGIS 4.0
     */
    enum class CadMeasurementDisplayType : int
    {
      Hidden,      //!< Hide measurement
      Cartesian,   //!< Use Cartesian measurements
      Ellipsoidal, //!< Use Ellipsoidal measurements
    };
    Q_ENUM( CadMeasurementDisplayType )

    /**
     * Flags which control the behavior of QgsProjects.
     *
     * \since QGIS 3.26
     */
    enum class ProjectFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      EvaluateDefaultValuesOnProviderSide = 1 << 0, //!< If set, default values for fields will be evaluated on the provider side when features from the project are created instead of when they are committed.
      TrustStoredLayerStatistics
      = 1 << 1, //!< If set, then layer statistics (such as the layer extent) will be read from values stored in the project instead of requesting updated values from the data provider. Additionally, when this flag is set, primary key unicity is not checked for views and materialized views with Postgres provider.
      RememberLayerEditStatusBetweenSessions = 1 << 2, //!< If set, then any layers set to be editable will be stored in the project and immediately made editable whenever that project is restored
      RememberAttributeTableWindowsBetweenSessions = 1 << 3, //!< If set, then any open attribute tables will be stored in the project and immediately reopened when the project is restored
    };
    Q_ENUM( ProjectFlag )
    Q_DECLARE_FLAGS( ProjectFlags, ProjectFlag )
    Q_FLAG( ProjectFlags )

    /**
     * Flags that control the way the QgsPlotTools operate.
     *
     * \since QGIS 3.26
     */
    enum class PlotToolFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      ShowContextMenu = 1 << 0, //!< Show a context menu when right-clicking with the tool.
    };
    Q_ENUM( PlotToolFlag )
    Q_DECLARE_FLAGS( PlotToolFlags, PlotToolFlag )
    Q_FLAG( PlotToolFlags )

    /**
     * Flags that control debug options for 3D maps.
     *
     * \warning These are debugging options only, and are not considered part of stable API.
     *
     * \since QGIS 4.2
     */
    enum class Map3DDebugFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      ShowTerrainBoundingBoxes = 1 << 0, //!< Displays bounding boxes of terrain tiles.
      ShowTerrainTileInfo = 1 << 1,      //!< Displays extra tile info on top of terrain tiles.
      ShowCameraViewCenter = 1 << 2,     //!< Shows the camera's view center as a sphere.
      ShowCameraRotationCenter = 1 << 3, //!< Shows the camera's rotation center as a sphere.
      ShowLightSourceOrigins = 1 << 4,   //!< Shows the light source origins as a sphere.
      ShowFPS = 1 << 5,                  //!< Shows the frames per second (FPS).
      ShowDebugPanel = 1 << 6,           //!< Shows the debug panel next to the map.
    };
    Q_ENUM( Map3DDebugFlag )
    Q_DECLARE_FLAGS( Map3DDebugFlags, Map3DDebugFlag )
    Q_FLAG( Map3DDebugFlags )

    /**
     * 3D map projection type
     *
     * \since QGIS 4.2
     */
    enum class Map3DProjectionType : int
    {
      Orthographic = 0, //!< Orthogonal projection
      Perspective = 1,  //!< Perspective projection
    };
    Q_ENUM( Map3DProjectionType )

    /**
     * 3D point shape types.
     *
     * \note Prior to QGIS 3.36 this was available as QgsPoint3DSymbol::Shape
     *
     * \since QGIS 3.36
     */
    enum class Point3DShape : int
    {
      Cylinder,     //!< Cylinder
      Sphere,       //!< Sphere
      Cone,         //!< Cone
      Cube,         //!< Cube
      Torus,        //!< Torus
      Plane,        //!< Flat plane
      ExtrudedText, //!< Extruded text
      Model,        //!< Model
      Billboard,    //!< Billboard
    };
    Q_ENUM( Point3DShape )

    /**
     * Material rendering techniques.
     *
     * \warning This is not considered stable API, and may change in future QGIS releases. It is
     * exposed to the Python bindings as a tech preview only.
     *
     * \since QGIS 4.2
     */
    enum class MaterialRenderingTechnique : int
    {
      Triangles,                 //!< Triangle based rendering (default)
      Lines,                     //!< Line based rendering, requires line data
      InstancedPoints,           //!< Instanced based rendering, requiring triangles and point data
      Points,                    //!< Point based rendering, requires point data
      TrianglesWithFixedTexture, //!< Triangle based rendering, using a fixed, non-user-configurable texture (e.g. for terrain rendering)
      TrianglesFromModel,        //!< Triangle based rendering, using a model object source
      TrianglesDataDefined,      //!< Triangle based rendering with possibility of datadefined color
      Billboards,                //!< Flat billboard rendering
    };
    Q_ENUM( MaterialRenderingTechnique )

    /**
     * Modes for material settings widgets.
     *
     * \since QGIS 4.4
     */
    enum class MaterialWidgetMode : int
    {
      Compact, //!< Shows only the main material settings
      Full,    //!< Shows all material settings
    };
    Q_ENUM( MaterialWidgetMode )

    /**
     * Optional per-instance properties of instanced materials.
     *
     * \since QGIS 4.2
     */
    enum class InstancedMaterialFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      DataDefinedScale = 1 << 0,    //!< Per-instance data-defined scale
      DataDefinedRotation = 1 << 1, //!< Per-instance data-defined rotation
    };
    Q_ENUM( InstancedMaterialFlag )
    Q_DECLARE_FLAGS( InstancedMaterialFlags, InstancedMaterialFlag )
    Q_FLAG( InstancedMaterialFlags )

    /**
     * 3D billboard scaling modes.
     *
     * \since QGIS 4.4
     */
    enum class BillboardScaleMode : int
    {
      ViewIndependent, //!< Billboard has a fixed pixel size on the screen, regardless of the camera distance
      Perspective      //!< Billboard size is scaled with perspective distance from camera, using world units
    };
    Q_ENUM( BillboardScaleMode )

    /**
     * Texture filtering qualities.
     *
     * \since QGIS 4.2
     */
    enum class TextureFilterQuality : int
    {
      Trilinear,      //!< Trilinear (LinearMipmapLinear)
      Anisotropic2x,  //!< Anisotropic filtering (2x)
      Anisotropic4x,  //!< Anisotropic filtering (4x)
      Anisotropic8x,  //!< Anisotropic filtering (8x)
      Anisotropic16x, //!< Anisotropic filtering (16x)
    };
    Q_ENUM( TextureFilterQuality )

    /**
     * Shadow texture quality.
     *
     * \since QGIS 4.2
     */
    enum class ShadowQuality : int
    {
      Low,      //!< Low quality
      Medium,   //!< Medium quality
      High,     //!< High quality
      VeryHigh, //!< Very high quality
      Extreme,  //!< Extremely high quality
    };
    Q_ENUM( ShadowQuality )

    /**
     * Light source types for 3D scenes.
     *
     * \since QGIS 3.26
     */
    enum class LightSourceType : int
    {
      Point,       //!< Point light source
      Directional, //!< Directional light source
      Sun,         //!< Sun based light source \since QGIS 4.2
    };
    Q_ENUM( LightSourceType )

    /**
     * Background types for 3D map view.
     * \since QGIS 4.2
     */
    enum class Map3DBackgroundType : int
    {
      NoBackground,            //!< No background
      FixedGradientBackground, //!< Two color gradient, fixed in place
      DistinctTextureSkybox,   //!< Skybox with 6 distinct textures for different faces
    };
    Q_ENUM( Map3DBackgroundType )

    /**
     * Skybox texture cube mapping for distinct texture skyboxes.
     *
     * \since QGIS 4.2
     */
    enum class SkyboxCubeMapping : int
    {
      NativeZUp,             //!< Textures exported for Z-up (+X Right, +Y Forward, +Z Up)
      OpenGLYUp,             //!< Standard OpenGL/WebGL standard (+X Right, +Y Top, -Z Forward)
      GodotYUp,              //!< Godot standard (+X Right, +Y Top, -Z Forward, with vertical flip)
      UnrealEngineZUp,       //!< Unreal engine standard (+X Forward, +Y Right, +Z Up, Left-handed)
      LeftHandedYUpMirrored, //!< Left-Handed, Y-Up coordinate systems (e.g., Unity convention +X Right, +Y Top, +Z Forward, with horizontal mirror)
    };
    Q_ENUM( SkyboxCubeMapping )

    /**
     * The navigation mode used by 3D cameras.
     *
     * \since QGIS 3.30
     */
    enum class NavigationMode : int
    {
      TerrainBased,      //!< The default navigation based on the terrain
      Walk,              //!< Uses WASD keys or arrows to navigate in walking (first person) manner
      GlobeTerrainBased, //!< Navigation similar to TerrainBased, but for use with globe  \since QGIS 3.44
      Orbit,             //!< Left button orbits around the pivot point, right button pans, double-click sets new pivot point. \since QGIS 4.6
    };
    Q_ENUM( NavigationMode )

    /**
     * The 3D scene mode used in 3D map views.
     *
     * \since QGIS 3.44
     */
    enum class SceneMode : int
    {
      Local, //!< Local scene based on a projected CRS
      Globe  //!< Scene is represented as a globe using a geocentric CRS
    };
    Q_ENUM( SceneMode )

    /**
     * Vertical axis inversion options for 3D views.
     *
     * \since QGIS 3.30
     */
    enum class VerticalAxisInversion : int SIP_ENUM_BASETYPE( IntFlag )
    {
      WhenRotatingDragging = 1 << 0, //!< When rotating camera around self with mouse captured \since QGIS 4.2
      WhenRotatingCaptured = 1 << 1, //!< When rotating camera around self with mouse button pressed \since QGIS 4.2
      WhenPivoting = 1 << 2,         //!< When pivoting camera around point in terrain \since QGIS 4.2

      // Legacy aliases for old flying-only enum:

      Never = WhenRotatingDragging | WhenRotatingCaptured | WhenPivoting, //!< Never invert vertical axis movements \deprecated QGIS 4.2
      WhenDragging = WhenRotatingCaptured | WhenPivoting,                 //!< Invert vertical axis movements when dragging in first person modes \deprecated QGIS 4.2
      Always = WhenPivoting,                                              //!< Always invert vertical axis movements \deprecated QGIS 4.2
    };
    Q_ENUM( VerticalAxisInversion )
    Q_DECLARE_FLAGS( VerticalAxisInversionFlags, VerticalAxisInversion )
    Q_FLAG( VerticalAxisInversionFlags )

    /**
     * Defines the method used to map High Dynamic Range (HDR) scene colors
     * to the Standard Dynamic Range (SDR) of a display monitor.
     *
     * \since QGIS 4.2
     */
    enum class ToneMappingMethod : int
    {
      Clamp, //!< Clamp HDR colors to SDR color ranges, leave SDR colors unchanged. This is computationally cheap and ensures exact reproduction of SDR colors, but causes bright highlights to visibly clip and lose detail.
      Aces, //!< Applies an approximation to the Academy Color Encoding System (ACES) filmic tone curve. This provides a natural, cinematic highlight roll-off and preserves detail in extreme brightness.
    };
    Q_ENUM( ToneMappingMethod )

    /**
     * The file format used when exporting a 3D scene.
     *
     * \since QGIS 4.2
     */
    enum class Export3DSceneFormat : int
    {
      Obj,     //!< Wavefront OBJ format.
      StlAscii //!< STL ascii format.
    };
    Q_ENUM( Export3DSceneFormat )

    /**
     * Surface symbology type for elevation profile plots.
     *
     * \since QGIS 3.26
     */
    enum class ProfileSurfaceSymbology : int
    {
      Line,      //!< The elevation surface will be rendered using a line symbol
      FillBelow, //!< The elevation surface will be rendered using a fill symbol below the surface level
      FillAbove, //!< The elevation surface will be rendered using a fill symbol above the surface level \since QGIS 3.32
    };
    Q_ENUM( ProfileSurfaceSymbology );

    /**
     * Types of elevation profiles to generate for vector sources.
     *
     * \since QGIS 3.26
     */
    enum class VectorProfileType : int
    {
      IndividualFeatures, //!< Treat each feature as an individual object (eg buildings)
      ContinuousSurface,  //!< The features should be treated as representing values on a continuous surface (eg contour lines)
    };
    Q_ENUM( VectorProfileType );

    /**
     * Types of elevation profiles to generate for point cloud sources.
     *
     * \since QGIS 4.0
     */
    enum class PointCloudProfileType : int
    {
      IndividualPoints,    //!< Sample individual points from the point cloud
      TriangulatedSurface, //!< Create a TIN from the point cloud using Delaunay triangulation
    };
    Q_ENUM( PointCloudProfileType );

    /**
     * Flags that control the way the QgsAbstractProfileGenerator operate.
     *
     * \since QGIS 3.26
     */
    enum class ProfileGeneratorFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      RespectsMaximumErrorMapUnit = 1 << 0, //!< Generated profile respects the QgsProfileGenerationContext::maximumErrorMapUnits() property.
      RespectsDistanceRange = 1 << 1,       //!< Generated profile respects the QgsProfileGenerationContext::distanceRange() property.
      RespectsElevationRange = 1 << 2,      //!< Generated profile respects the QgsProfileGenerationContext::elevationRange() property.
    };
    Q_ENUM( ProfileGeneratorFlag )
    Q_DECLARE_FLAGS( ProfileGeneratorFlags, ProfileGeneratorFlag )
    Q_FLAG( ProfileGeneratorFlags )

    /**
     * Types of export for elevation profiles.
     *
     * \since QGIS 3.32
     */
    enum class ProfileExportType : int
    {
      Features3D,               //!< Export profiles as 3D features, with elevation values stored in exported geometry Z values
      Profile2D,                //!< Export profiles as 2D profile lines, with elevation stored in exported geometry Y dimension and distance in X dimension
      DistanceVsElevationTable, //!< Export profiles as a table of sampled distance vs elevation values
    };
    Q_ENUM( ProfileExportType );

    /**
     * Rendering symbols for point cloud points.
     *
     * \since QGIS 3.26
     */
    enum class PointCloudSymbol SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsPointCloudRenderer, PointSymbol ) : int
    {
      Square, //!< Renders points as squares
      Circle, //!< Renders points as circles
    };
    Q_ENUM( PointCloudSymbol )

    /**
     * Pointcloud rendering order for 2d views
     *
     * /since QGIS 3.26
     */
    enum class PointCloudDrawOrder SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsPointCloudRenderer, DrawOrder ) : int
    {
      Default,     //!< Draw points in the order they are stored
      BottomToTop, //!< Draw points with larger Z values last
      TopToBottom, //!< Draw points with larger Z values first
    };
    Q_ENUM( PointCloudDrawOrder )

    /**
     * Flags which control how intersections of pre-existing feature are handled when digitizing new features.
     *
     * \note Prior to QGIS 3.26 this was available as QgsProject::AvoidIntersectionsMode
     *
     * \since QGIS 3.26
     */
    enum class AvoidIntersectionsMode SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProject, AvoidIntersectionsMode ) : int
    {
      AllowIntersections,             //!< Overlap with any feature allowed when digitizing new features
      AvoidIntersectionsCurrentLayer, //!< Overlap with features from the active layer when digitizing new features not allowed
      AvoidIntersectionsLayers,       //!< Overlap with features from a specified list of layers when digitizing new features not allowed
    };
    Q_ENUM( AvoidIntersectionsMode )

    /**
     * Flags which control project read behavior.
     *
     * \note Prior to QGIS 3.26 this was available as QgsProject::FileFormat
     *
     * \since QGIS 3.26
     */
    enum class ProjectFileFormat SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProject, FileFormat ) : int
    {
      Qgz, //!< Archive file format, supports auxiliary data
      Qgs, //!< Project saved in a clear text, does not support auxiliary data
    };
    Q_ENUM( ProjectFileFormat )

    /**
     * Flags which control project read behavior.
     *
     * \note Prior to QGIS 3.26 this was available as QgsProject::ReadFlag
     *
     * \since QGIS 3.26
     */
    enum class ProjectReadFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsProject, ReadFlag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      DontResolveLayers SIP_MONKEYPATCH_COMPAT_NAME( FlagDontResolveLayers )
      = 1 << 0, //!< Don't resolve layer paths (i.e. don't load any layer content). Dramatically improves project read time if the actual data from the layers is not required.
      DontLoadLayouts SIP_MONKEYPATCH_COMPAT_NAME( FlagDontLoadLayouts )
      = 1 << 1, //!< Don't load print layouts. Improves project read time if layouts are not required, and allows projects to be safely read in background threads (since print layouts are not thread safe).
      TrustLayerMetadata SIP_MONKEYPATCH_COMPAT_NAME( FlagTrustLayerMetadata )
      = 1 << 2, //!< Trust layer metadata. Improves project read time. Do not use it if layers' extent is not fixed during the project's use by QGIS and QGIS Server.
      DontStoreOriginalStyles SIP_MONKEYPATCH_COMPAT_NAME( FlagDontStoreOriginalStyles ) = 1 << 3, //!< Skip the initial XML style storage for layers. Useful for minimising project load times in non-interactive contexts.
      DontLoad3DViews SIP_MONKEYPATCH_COMPAT_NAME( FlagDontLoad3DViews ) = 1 << 4, //!< Skip loading 3D views \since QGIS 3.26
      DontLoadProjectStyles = 1 << 5,                                              //!< Skip loading project style databases (deprecated -- use ProjectCapability::ProjectStyles flag instead)
      ForceReadOnlyLayers = 1 << 6,                                                //!< Open layers in a read-only mode. \since QGIS 3.28
      DontUpgradeAnnotations = 1 << 7,                                             //!< Don't upgrade old annotation items to QgsAnnotationItem \since QGIS 3.40
    };
    Q_ENUM( ProjectReadFlag )

    /**
     * Project load flags.
     *
     * \note Prior to QGIS 3.26 this was available as QgsProject::ReadFlags.
     *
     * \since QGIS 3.26
     */
    Q_DECLARE_FLAGS( ProjectReadFlags, ProjectReadFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsProject, ReadFlags )
    Q_FLAG( ProjectReadFlags )

    /**
     * Flags which control project capabilities.
     *
     * These flags are specific upfront on creation of a QgsProject object, and can
     * be used to selectively enable potentially costly functionality for the project.
     *
     * \since QGIS 3.26.1
     */
    enum class ProjectCapability : int SIP_ENUM_BASETYPE( IntFlag )
    {
      ProjectStyles = 1 << 0, //!< Enable the project embedded style library. Enabling this flag can increase the time required to clear and load projects.
    };
    Q_ENUM( ProjectCapability )

    /**
     * Flags which control project capabilities.
     *
     * \since QGIS 3.26.1
     */
    Q_DECLARE_FLAGS( ProjectCapabilities, ProjectCapability )
    Q_FLAG( ProjectCapabilities )

    /**
     * Available MapBox GL style source types.
     *
     * \since QGIS 3.28
     */
    enum class MapBoxGlStyleSourceType : int
    {
      Vector,    //!< Vector source
      Raster,    //!< Raster source
      RasterDem, //!< Raster DEM source
      GeoJson,   //!< GeoJSON source
      Image,     //!< Image source
      Video,     //!< Video source
      Unknown,   //!< Other/unknown source type
    };
    Q_ENUM( MapBoxGlStyleSourceType )

    /**
     * Available ArcGIS REST service types.
     *
     * \note Prior to QGIS 3.26 this was available as QgsArcGisPortalUtils::ItemType.
     *
     * \since QGIS 3.28
     */
    enum class ArcGisRestServiceType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsArcGisPortalUtils, ItemType ) : int
    {
      FeatureServer SIP_MONKEYPATCH_COMPAT_NAME( FeatureService ), //!< FeatureServer
      MapServer SIP_MONKEYPATCH_COMPAT_NAME( MapService ),         //!< MapServer
      ImageServer SIP_MONKEYPATCH_COMPAT_NAME( ImageService ),     //!< ImageServer
      GlobeServer,                                                 //!< GlobeServer
      GPServer,                                                    //!< GPServer
      GeocodeServer,                                               //!< GeocodeServer
      Unknown,                                                     //!< Other unknown/unsupported type
      SceneServer,                                                 //!< SceneServer
    };
    Q_ENUM( ArcGisRestServiceType )

    /**
     * Available ArcGIS REST service capabilities.
     *
     * This enum contains a subset of the capabilities returned by ArcGIS REST services. May be
     * extended in future with additional capabilities when required.
     *
     * \since QGIS 4.2
     */
    enum class ArcGisRestServiceCapability : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Map = 1 << 0,       //!< Render map
      Query = 1 << 1,     //!< Query features
      Update = 1 << 2,    //!< Update features
      Delete = 1 << 3,    //!< Delete features
      Create = 1 << 4,    //!< Create features
      Image = 1 << 5,     //!< Image capabilities
      TilesOnly = 1 << 6, //!< Service supports tiled image requests only
    };
    Q_ENUM( ArcGisRestServiceCapability )

    /**
     * Available ArcGIS REST service capabilities.
     *
     * \since QGIS 4.2
     */
    Q_DECLARE_FLAGS( ArcGisRestServiceCapabilities, ArcGisRestServiceCapability )
    Q_FLAG( ArcGisRestServiceCapabilities )

    /**
     * Relationship types.
     *
     * \note Prior to QGIS 3.28 this was available as QgsRelation::RelationType.
     *
     * \since QGIS 3.28
     */
    enum class RelationshipType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRelation, RelationType ) : int
    {
      Normal,    //!< A normal relation
      Generated, //!< A generated relation is a child of a polymorphic relation
    };
    Q_ENUM( RelationshipType )

    /**
     * Relationship strength.
     *
     * \note Prior to QGIS 3.28 this was available as QgsRelation::RelationStrength.
     *
     * \since QGIS 3.28
     */
    enum class RelationshipStrength SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRelation, RelationStrength ) : int
    {
      Association, //!< Loose relation, related elements are not part of the parent and a parent copy will not copy any children.
      Composition, //!< Fix relation, related elements are part of the parent and a parent copy will copy any children or delete of parent will delete children
    };
    Q_ENUM( RelationshipStrength )

    /**
     * Relationship cardinality.
     *
     * \since QGIS 3.28
     */
    enum class RelationshipCardinality : int
    {
      OneToOne,   //!< One to one relationship
      OneToMany,  //!< One to many relationship
      ManyToOne,  //!< Many to one relationship
      ManyToMany, //!< Many to many relationship
    };
    Q_ENUM( RelationshipCardinality )

    /**
     * Relationship capabilities.
     *
     * \since QGIS 3.30
     */
    enum class RelationshipCapability : int SIP_ENUM_BASETYPE( IntFlag )
    {
      MultipleFieldKeys = 1 << 0, //!< Supports multiple field keys (as opposed to a singular field)
      ForwardPathLabel = 1 << 1,  //!< Supports forward path labels
      BackwardPathLabel = 1 << 2, //!< Supports backward path labels
    };
    Q_ENUM( RelationshipCapability )

    /**
     * Relationship capabilities.
     *
     * \since QGIS 3.30
     */
    Q_DECLARE_FLAGS( RelationshipCapabilities, RelationshipCapability )
    Q_FLAG( RelationshipCapabilities )

    /**
     * Formats for displaying coordinates
     *
     * \since QGIS 3.28
     */
    enum class CoordinateDisplayType : int
    {
      MapCrs,        //!< Map CRS
      MapGeographic, //!< Map Geographic CRS equivalent (stays unchanged if the map CRS is geographic)
      CustomCrs,     //!< Custom CRS
    };
    Q_ENUM( CoordinateDisplayType )

    /**
     * The setting origin describes where a setting is stored.
     *
     * \since QGIS 3.30
     */
    enum class SettingsOrigin : int
    {
      Any,    //!< From any origin
      Global, //!< Global settings are stored in `qgis_global_settings.ini`
      Local,  //!< Local settings are stored in the user profile
    };
    Q_ENUM( SettingsOrigin )

    /**
     * Scripting languages.
     *
     * \since QGIS 3.30
     */
    enum class ScriptLanguage : int
    {
      Css,            //!< CSS
      QgisExpression, //!< QGIS expressions
      Html,           //!< HTML
      JavaScript,     //!< JavaScript
      Json,           //!< JSON
      Python,         //!< Python
      R,              //!< R Stats
      Sql,            //!< SQL
      Batch,          //!< Windows batch files
      Bash,           //!< Bash scripts
      Unknown,        //!< Unknown/other language
    };
    Q_ENUM( ScriptLanguage )

    /**
     * Script language capabilities.
     *
     * The flags reflect the support capabilities of a scripting language.
     *
     * \since QGIS 3.32
     */
    enum class ScriptLanguageCapability : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Reformat = 1 << 0,      //!< Language supports automatic code reformatting
      CheckSyntax = 1 << 1,   //!< Language supports syntax checking
      ToggleComment = 1 << 2, //!< Language supports comment toggling
    };
    Q_ENUM( ScriptLanguageCapability )

    /**
     * Script language capabilities.
     *
     * \since QGIS 3.32
     */
    Q_DECLARE_FLAGS( ScriptLanguageCapabilities, ScriptLanguageCapability )
    Q_FLAG( ScriptLanguageCapabilities )

    /**
     * Layer tree insertion methods
     *
     * \since QGIS 3.30
     */
    enum class LayerTreeInsertionMethod : int
    {
      AboveInsertionPoint,     //!< Layers are added in the tree above the insertion point
      TopOfTree,               //!< Layers are added at the top of the layer tree
      OptimalInInsertionGroup, //!< Layers are added at optimal locations across the insertion point's group
    };
    Q_ENUM( LayerTreeInsertionMethod )

    /**
     * Action performed when double-clicking a layer in the legend.
     *
     * \since QGIS 4.0
     */
    enum class LegendLayerDoubleClickAction : int
    {
      LayerProperties = 0, //!< Open the layer properties dialog
      AttributeTable = 1,  //!< Open the attribute table
      LayerStyling = 2,    //!< Open the layer styling dock
    };
    Q_ENUM( LegendLayerDoubleClickAction )

    /**
     * Layer tree filter flags.
     *
     * \since QGIS 3.32
     */
    enum class LayerTreeFilterFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      SkipVisibilityCheck = 1 << 0, //!< If set, the standard visibility check should be skipped
    };
    Q_ENUM( LayerTreeFilterFlag )

    /**
     * Layer tree filter flags.
     *
     * \since QGIS 3.32
     */
    Q_DECLARE_FLAGS( LayerTreeFilterFlags, LayerTreeFilterFlag )
    Q_FLAG( LayerTreeFilterFlags )

    /**
     * Map layer legend flags.
     *
     * \since QGIS 4.0
     */
    enum class MapLayerLegendFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      ExcludeByDefault = 1 << 0, //!< If set, the layer should not be included in legends by default, and must be manually added by a user
    };
    Q_ENUM( MapLayerLegendFlag )

    /**
     * Map layer legend flags.
     *
     * \since QGIS 4.0
     */
    Q_DECLARE_FLAGS( MapLayerLegendFlags, MapLayerLegendFlag )
    Q_FLAG( MapLayerLegendFlags )

    /**
     * Component of legends which can be styled.
     *
     * Prior to QGIS 3.42 this was available as QgsLegendStyle::Style
     *
     * \since QGIS 3.42
     */
    enum class LegendComponent SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLegendStyle, Style ) : int
    {
      Undefined,   //!< Should not happen, only if corrupted project file
      Hidden,      //!< Special style, item is hidden including margins around
      Title,       //!< Legend title
      Group,       //!< Legend group title
      Subgroup,    //!< Legend subgroup title
      Symbol,      //!< Symbol icon (excluding label)
      SymbolLabel, //!< Symbol label (excluding icon)
    };
    // !!! WARNING: If adding new values to this enum, make sure you update QgsLegendSettings constructor accordingly!!
    Q_ENUM( LegendComponent )

    /**
     * Legend synchronization mode.
     *
     * \since QGIS 4.0
     */
    enum class LegendSyncMode : int
    {
      AllProjectLayers, //!< Synchronize to all project layers.
      VisibleLayers,    //!< Synchronize to map layers. The legend will include layers which are included in the linked map only.
      Manual,           //!< No automatic synchronization of legend layers. The legend will be manually populated.
    };
    Q_ENUM( LegendSyncMode )

    /**
     * Legend JSON export flags.
     *
     * Flags to control JSON attributes when exporting a legend in JSON format.
     *
     * \since QGIS 3.36
     */
    enum class LegendJsonRenderFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      ShowRuleDetails = 1 << 0, //!< If set, the rule expression of a rule based renderer legend item will be added to the JSON
    };
    Q_ENUM( LegendJsonRenderFlag )
    Q_DECLARE_FLAGS( LegendJsonRenderFlags, LegendJsonRenderFlag )
    Q_FLAG( LegendJsonRenderFlags )

    /**
     * GeoJson export Profile according to OGC Features and Geometries JSON - Part 1: Core
     * https://docs.ogc.org/is/21-045r1/21-045r1.html
     * \since QGIS 4.2
     */
    enum class GeoJsonProfile : int
    {
      Legacy, //!< Legacy GeoJson profile used in QGIS prior to 4.2, which included some non-standard extensions and deviations from the RFC7946 standard, such as support for  transforming geometries to a CRS different than CRS84. This profile is still available for backward compatibility but is not recommended for new projects.
      Rfc7946,    //!< GeoJson profile compliant with RFC7946 standard "http://www.opengis.net/def/profile/OGC/0/rfc7946"
      JsonFg,     //!< GeoJson profile from OGC Features and Geometries JSON Part 1: core "http://www.opengis.net/def/profile/OGC/0/jsonfg"
      JsonFgPlus, //!< GeoJson profile from OGC Features and Geometries JSON Part 1: core "http://www.opengis.net/def/profile/OGC/0/jsonfg-plus"
    };
    Q_ENUM( GeoJsonProfile )

    /**
     * Action types.
     *
     * Prior to QGIS 3.30 this was available as QgsActionMenu::ActionType
     *
     * \since QGIS 3.30
     */
    enum class ActionType : int
    {
      Invalid,        //!< Invalid
      MapLayerAction, //!< Standard actions (defined by core or plugins), corresponds to QgsMapLayerAction class.
      AttributeAction //!< Custom actions (manually defined in layer properties), corresponds to QgsAction class.
    };
    Q_ENUM( ActionType )

    /**
     * Map layer action targets.
     *
     * Prior to QGIS 3.30 this was available as QgsMapLayerAction::Target
     *
     * \since QGIS 3.30
     */
    enum class MapLayerActionTarget : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Layer = 1 << 0,            //!< Action targets a complete layer
      SingleFeature = 1 << 1,    //!< Action targets a single feature from a layer
      MultipleFeatures = 1 << 2, //!< Action targets multiple features from a layer
      AllActions = Layer | SingleFeature | MultipleFeatures
    };
    Q_ENUM( MapLayerActionTarget )

    /**
     * Map layer action targets.
     *
     * Prior to QGIS 3.30 this was available as QgsMapLayerAction::Targets
     *
     * \since QGIS 3.30
     */
    Q_DECLARE_FLAGS( MapLayerActionTargets, MapLayerActionTarget )
    Q_FLAG( MapLayerActionTargets )

    /**
     * Map layer action flags.
     *
     * Prior to QGIS 3.30 this was available as QgsMapLayerAction::Flag
     *
     * \since QGIS 3.30
     */
    enum class MapLayerActionFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      EnabledOnlyWhenEditable = 1 << 1,   //!< Action should be shown only for editable layers
      EnableOnlyWhenHasGeometry = 1 << 2, //!< Action should be shown only for layers with geometry, \since QGIS 3.42
    };
    Q_ENUM( MapLayerActionFlag )

    /**
     * Map layer action flags.
     *
     * Prior to QGIS 3.30 this was available as QgsMapLayerAction::Flags
     *
     * \since QGIS 3.30
     */
    Q_DECLARE_FLAGS( MapLayerActionFlags, MapLayerActionFlag )
    Q_FLAG( MapLayerActionFlags )

    /**
     * Attribute action types.
     *
     * Prior to QGIS 3.30 this was available as QgsAction::ActionType
     *
     * \since QGIS 3.30
     */
    enum class AttributeActionType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsAction, ActionType ) : int
    {
      Generic,            //!< Generic
      GenericPython,      //!< Python
      Mac,                //!< MacOS specific
      Windows,            //!< Windows specific
      Unix,               //!< Unix specific
      OpenUrl,            //!< Open URL action
      SubmitUrlEncoded,   //!< POST data to an URL, using "application/x-www-form-urlencoded" or "application/json" if the body is valid JSON \since QGIS 3.24
      SubmitUrlMultipart, //!< POST data to an URL using "multipart/form-data"  \since QGIS 3.24
    };
    Q_ENUM( AttributeActionType )

    /**
     * Date types for metadata.
     *
     * \since QGIS 3.30
     */
    enum class MetadataDateType
    {
      Created,    //!< Date created
      Published,  //!< Date published
      Revised,    //!< Date revised
      Superseded, //!< Date superseded
    };
    Q_ENUM( MetadataDateType )

    /**
     * Type of academic reference.
     * \since QGIS 4.4
     */
    enum class AcademicReferenceType : int
    {
      Unknown,        //!< Unknown or generic reference
      Book,           //!< Book
      JournalArticle, //!< Journal or periodical article
      Presentation,   //!< Conference paper, presentation, or proceeding
      WebPage,        //!< Web page or online resource
      Preprint        //!< Preprint or repository paper
    };
    Q_ENUM( AcademicReferenceType )

    /**
     * Raster color interpretation.
     *
     * This is a modified copy of the GDAL GDALColorInterp enum.
     *
     * \note Prior to QGIS 3.30 this was available as QgsRaster::ColorInterpretation
     *
     * \since QGIS 3.30
     */

    enum class RasterColorInterpretation SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRaster, ColorInterpretation ) : int
    {
      Undefined SIP_MONKEYPATCH_COMPAT_NAME( UndefinedColorInterpretation ) = 0, //!< Undefined
      GrayIndex = 1,                                                             //!< Grayscale
      PaletteIndex = 2,                                                          //!< Paletted (see associated color table)
      RedBand = 3,                                                               //!< Red band of RGBA image, or red spectral band [0.62 - 0.69 um]
      GreenBand = 4,                                                             //!< Green band of RGBA image, or green spectral band [0.51 - 0.60 um]
      BlueBand = 5,                                                              //!< Blue band of RGBA image, or blue spectral band [0.45 - 0.53 um]
      AlphaBand = 6,                                                             //!< Alpha (0=transparent, 255=opaque)
      HueBand = 7,                                                               //!< Hue band of HLS image
      SaturationBand = 8,                                                        //!< Saturation band of HLS image
      LightnessBand = 9,                                                         //!< Lightness band of HLS image
      CyanBand = 10,                                                             //!< Cyan band of CMYK image
      MagentaBand = 11,                                                          //!< Magenta band of CMYK image
      YellowBand = 12,                                                           //!< Yellow band of CMYK image, or yellow spectral band [0.58 - 0.62 um]
      BlackBand = 13,                                                            //!< Black band of CMLY image
      YCbCr_YBand = 14,                                                          //!< Y Luminance
      YCbCr_CbBand = 15,                                                         //!< Cb Chroma
      YCbCr_CrBand = 16,                                                         //!< Cr Chroma
      ContinuousPalette = 17,                                                    //!< Continuous palette, QGIS addition, GRASS

      // Note: values between PanBand and SAR_P_Band match additions done in
      // GDAL 3.10, except that the numeric values of the constant don't match GDAL ones

      PanBand = 18,     //!< Panchromatic band [0.40 - 1.00 um] \since QGIS 3.40
      CoastalBand = 19, //!< Coastal band [0.40 - 0.45 um] \since QGIS 3.40
      RedEdgeBand = 20, //!< Red-edge band [0.69 - 0.79 um] \since QGIS 3.40
      NIRBand = 21,     //!< Near-InfraRed (NIR) band [0.75 - 1.40 um] \since QGIS 3.40
      SWIRBand = 22,    //!< Short-Wavelength InfraRed (SWIR) band [1.40 - 3.00 um] \since QGIS 3.40
      MWIRBand = 23,    //!< Mid-Wavelength InfraRed (MWIR) band [3.00 - 8.00 um] \since QGIS 3.40
      LWIRBand = 24,    //!< Long-Wavelength InfraRed (LWIR) band [8.00 - 15 um] \since QGIS 3.40
      TIRBand = 25,     //!< Thermal InfraRed (TIR) band (MWIR or LWIR) [3 - 15 um] \since QGIS 3.40
      OtherIRBand = 26, //!< Other infrared band [0.75 - 1000 um] \since QGIS 3.40
      SAR_Ka_Band = 27, //!< Synthetic Aperture Radar (SAR) Ka band [0.8 - 1.1 cm / 27 - 40 GHz] \since QGIS 3.40
      SAR_K_Band = 28,  //!< Synthetic Aperture Radar (SAR) K band [1.1 - 1.7 cm / 18 - 27 GHz] \since QGIS 3.40
      SAR_Ku_Band = 30, //!< Synthetic Aperture Radar (SAR) Ku band [1.7 - 2.4 cm / 12 - 18 GHz] \since QGIS 3.40
      SAR_X_Band = 31,  //!< Synthetic Aperture Radar (SAR) X band [2.4 - 3.8 cm / 8 - 12 GHz] \since QGIS 3.40
      SAR_C_Band = 32,  //!< Synthetic Aperture Radar (SAR) C band [3.8 - 7.5 cm / 4 - 8 GHz] \since QGIS 3.40
      SAR_S_Band = 33,  //!< Synthetic Aperture Radar (SAR) S band [7.5 - 15 cm / 2 - 4 GHz] \since QGIS 3.40
      SAR_L_Band = 34,  //!< Synthetic Aperture Radar (SAR) L band [15 - 30 cm / 1 - 2 GHz] \since QGIS 3.40
      SAR_P_Band = 35,  //!< Synthetic Aperture Radar (SAR) P band [30 - 100 cm / 0.3 - 1 GHz] \since QGIS 3.40
    };
    Q_ENUM( RasterColorInterpretation )

    /**
     * Raster layer types.
     *
     * \note Prior to QGIS 3.30 this was available as QgsRasterLayer::LayerType
     *
     * \since QGIS 3.30
    */
    enum class RasterLayerType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRasterLayer, LayerType ) : int
    {
      GrayOrUndefined,                                               //!< Gray or undefined
      Palette,                                                       //!< Palette
      MultiBand SIP_MONKEYPATCH_COMPAT_NAME( Multiband ),            //!< Multi band
      SingleBandColorData SIP_MONKEYPATCH_COMPAT_NAME( ColorLayer ), //!< Single band containing color data
    };
    Q_ENUM( RasterLayerType )

    /**
     * Raster drawing styles.
     *
     * \note Prior to QGIS 3.30 this was available as QgsRaster::DrawingStyle
     *
     * \since QGIS 3.30
    */
    enum class RasterDrawingStyle SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRaster, DrawingStyle ) : int
    {
      Undefined SIP_MONKEYPATCH_COMPAT_NAME( UndefinedDrawingStyle ), //!< Undefined
      SingleBandGray,                                                 //!< A single band image drawn as a range of gray colors
      SingleBandPseudoColor,                                          //!< A single band image drawn using a pseudocolor algorithm
      PalettedColor,                                                  //!< A "Palette" image drawn using color table
      PalettedSingleBandGray,                                         //!< A "Palette" layer drawn in gray scale
      PalettedSingleBandPseudoColor,                                  //!< A "Palette" layerdrawn using a pseudocolor algorithm
      PalettedMultiBandColor,                                         //!< Currently not supported
      MultiBandSingleBandGray,                                        //!< A layer containing 2 or more bands, but a single band drawn as a range of gray colors
      MultiBandSingleBandPseudoColor,                                 //!< A layer containing 2 or more bands, but a single band drawn using a pseudocolor algorithm
      MultiBandColor, //!< A layer containing 2 or more bands, mapped to RGB color space. In the case of a multiband with only two bands, one band will be mapped to more than one color.
      SingleBandColorData SIP_MONKEYPATCH_COMPAT_NAME( SingleBandColorDataStyle ), //!< ARGB values rendered directly
    };
    Q_ENUM( RasterDrawingStyle )

    /**
     * Raster pyramid formats.
     *
     * \note Prior to QGIS 3.30 this was available as QgsRaster::RasterPyramidsFormat
     *
     * \since QGIS 3.30
     */
    enum class RasterPyramidFormat SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRaster, RasterPyramidsFormat ) : int
    {
      GeoTiff SIP_MONKEYPATCH_COMPAT_NAME( PyramidsGTiff ) = 0,     //!< Geotiff .ovr (external)
      Internal SIP_MONKEYPATCH_COMPAT_NAME( PyramidsInternal ) = 1, //!< Internal
      Erdas SIP_MONKEYPATCH_COMPAT_NAME( PyramidsErdas ) = 2        //!< Erdas Image .aux (external)
    };
    Q_ENUM( RasterPyramidFormat )

    /**
     * Raster pyramid building options.
     *
     * \note Prior to QGIS 3.30 this was available as QgsRaster::RasterBuildPyramids
     *
     * \since QGIS 3.30
     */
    enum class RasterBuildPyramidOption SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRaster, RasterBuildPyramids ) : int
    {
      No SIP_MONKEYPATCH_COMPAT_NAME( PyramidsFlagNo ) = 0,                //!< Never
      Yes SIP_MONKEYPATCH_COMPAT_NAME( PyramidsFlagYes ) = 1,              //!< Yes
      CopyExisting SIP_MONKEYPATCH_COMPAT_NAME( PyramidsCopyExisting ) = 2 //!< Copy existing
    };
    Q_ENUM( RasterBuildPyramidOption )

    /**
     * Raster identify formats.
     *
     * \note Prior to QGIS 3.30 this was available as QgsRaster::IdentifyFormat
     *
     * \since QGIS 3.30
     */
    enum class RasterIdentifyFormat SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRaster, IdentifyFormat ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Undefined SIP_MONKEYPATCH_COMPAT_NAME( IdentifyFormatUndefined ) = 0,  //!< Undefined
      Value SIP_MONKEYPATCH_COMPAT_NAME( IdentifyFormatValue ) = 1,          //!< Numerical pixel value
      Text SIP_MONKEYPATCH_COMPAT_NAME( IdentifyFormatText ) = 1 << 1,       //!< WMS text
      Html SIP_MONKEYPATCH_COMPAT_NAME( IdentifyFormatHtml ) = 1 << 2,       //!< WMS HTML
      Feature SIP_MONKEYPATCH_COMPAT_NAME( IdentifyFormatFeature ) = 1 << 3, //!< WMS GML/JSON -> feature
    };
    Q_ENUM( RasterIdentifyFormat )

    // TODO QGIS 5 -- remove NoCapabilities and rely on RasterInterfaceCapabilities() instead
    // remove deprecated members
    // Remove "Identify" member, and replace with combinations of IdentifyValue/IdentifyText/etc

    /**
     * Raster interface capabilities.
     *
     * \note Prior to QGIS 3.38 this was available as QgsRasterInterface::Capability
     *
     * \since QGIS 3.38
     */
    enum class RasterInterfaceCapability SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRasterInterface, Capability ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      NoCapabilities = 0,       //!< No capabilities
      Size = 1 << 1,            //!< Original data source size (and thus resolution) is known, it is not always available, for example for WMS
      Create = 1 << 2,          //!< Create new datasets (Unused and deprecated -- will be removed in QGIS 5)
      Remove = 1 << 3,          //!< Delete datasets (Unused and deprecated -- will be removed in QGIS 5)
      BuildPyramids = 1 << 4,   //!< Supports building of pyramids (overviews) (Deprecated since QGIS 3.38 -- use RasterProviderCapability::BuildPyramids instead)
      Identify = 1 << 5,        //!< At least one identify format supported
      IdentifyValue = 1 << 6,   //!< Numerical values
      IdentifyText = 1 << 7,    //!< WMS text
      IdentifyHtml = 1 << 8,    //!< WMS HTML
      IdentifyFeature = 1 << 9, //!< WMS GML -> feature
      Prefetch = 1 << 10,       //!< Allow prefetching of out-of-view images
    };
    Q_ENUM( RasterInterfaceCapability )

    /**
     * Raster interface capabilities.
     *
     * \since QGIS 3.38
     */
    Q_DECLARE_FLAGS( RasterInterfaceCapabilities, RasterInterfaceCapability )
    Q_FLAG( RasterInterfaceCapabilities )

    // TODO QGIS 5 -- remove NoProviderCapabilities and rely on RasterProviderCapabilities() instead

    /**
     * Raster data provider capabilities.
     *
     * \note Prior to QGIS 3.38 this was available as QgsRasterDataProvider::ProviderCapability
     *
     * \since QGIS 3.38
     */
    enum class RasterProviderCapability SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRasterDataProvider, ProviderCapability ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      NoProviderCapabilities = 0,                        //!< Provider has no capabilities
      ReadLayerMetadata = 1 << 1,                        //!< Provider can read layer metadata from data store. Since QGIS 3.0. See QgsDataProvider::layerMetadata()
      WriteLayerMetadata = 1 << 2,                       //!< Provider can write layer metadata to the data store. Since QGIS 3.0. See QgsDataProvider::writeLayerMetadata()
      ProviderHintBenefitsFromResampling = 1 << 3,       //!< Provider benefits from resampling and should apply user default resampling settings \since QGIS 3.10
      ProviderHintCanPerformProviderResampling = 1 << 4, //!< Provider can perform resampling (to be opposed to post rendering resampling) \since QGIS 3.16
      ReloadData = 1 << 5,                               //!< Is able to force reload data / clear local caches. Since QGIS 3.18, see QgsDataProvider::reloadProviderData()
      DpiDependentData = 1 << 6,                         //!< Provider's rendering is dependent on requested pixel size of the viewport \since QGIS 3.20
      NativeRasterAttributeTable = 1 << 7,               //!< Indicates that the provider supports native raster attribute table \since QGIS 3.30
      BuildPyramids = 1 << 8,                            //!< Supports building of pyramids (overviews) (since QGIS 3.38 -- this is a replacement for RasterInterfaceCapability::BuildPyramids)
    };
    Q_ENUM( RasterProviderCapability )

    /**
     * Raster data provider capabilities.
     *
     * \note Prior to QGIS 3.38 this was available as QgsRasterDataProvider::ProviderCapabilities
     *
     * \since QGIS 3.38
     */
    Q_DECLARE_FLAGS( RasterProviderCapabilities, RasterProviderCapability ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsRasterDataProvider, ProviderCapabilities )
    Q_FLAG( RasterProviderCapabilities )

    /**
     * Methods used to select the elevation when two elevation maps are combined
     *
     * \since QGIS 3.30
     */
    enum class ElevationMapCombineMethod : int
    {
      HighestElevation, //!< Keep the highest elevation if it is not null
      NewerElevation, //!< Keep the new elevation regardless of its value if it is not null
    };
    Q_ENUM( ElevationMapCombineMethod )

    /**
     * Blending modes defining the available composition modes that can
     * be used when painting.
     *
     * \note Prior to QGIS 3.30 this was available as QgsPainting::BlendMode.
     *
     * \since QGIS 3.30
     */
    enum class BlendMode SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsPainting, BlendMode ) : int
    {
      Normal SIP_MONKEYPATCH_COMPAT_NAME( BlendNormal ),                   //!< Normal
      Lighten SIP_MONKEYPATCH_COMPAT_NAME( BlendLighten ),                 //!< Lighten
      Screen SIP_MONKEYPATCH_COMPAT_NAME( BlendScreen ),                   //!< Screen
      Dodge SIP_MONKEYPATCH_COMPAT_NAME( BlendDodge ),                     //!< Dodge
      Addition SIP_MONKEYPATCH_COMPAT_NAME( BlendAddition ),               //!< Addition
      Darken SIP_MONKEYPATCH_COMPAT_NAME( BlendDarken ),                   //!< Darken
      Multiply SIP_MONKEYPATCH_COMPAT_NAME( BlendMultiply ),               //!< Multiple
      Burn SIP_MONKEYPATCH_COMPAT_NAME( BlendBurn ),                       //!< Burn
      Overlay SIP_MONKEYPATCH_COMPAT_NAME( BlendOverlay ),                 //!< Overlay
      SoftLight SIP_MONKEYPATCH_COMPAT_NAME( BlendSoftLight ),             //!< Soft light
      HardLight SIP_MONKEYPATCH_COMPAT_NAME( BlendHardLight ),             //!< Hard light
      Difference SIP_MONKEYPATCH_COMPAT_NAME( BlendDifference ),           //!< Difference
      Subtract SIP_MONKEYPATCH_COMPAT_NAME( BlendSubtract ),               //!< Subtract
      Source SIP_MONKEYPATCH_COMPAT_NAME( BlendSource ),                   //!< Source
      DestinationOver SIP_MONKEYPATCH_COMPAT_NAME( BlendDestinationOver ), //!< Destination over
      Clear SIP_MONKEYPATCH_COMPAT_NAME( BlendClear ),                     //!< Clear
      Destination SIP_MONKEYPATCH_COMPAT_NAME( BlendDestination ),         //!< Destination
      SourceIn SIP_MONKEYPATCH_COMPAT_NAME( BlendSourceIn ),               //!< Source in
      DestinationIn SIP_MONKEYPATCH_COMPAT_NAME( BlendDestinationIn ),     //!< Destination in
      SourceOut SIP_MONKEYPATCH_COMPAT_NAME( BlendSourceOut ),             //!< Source out
      DestinationOut SIP_MONKEYPATCH_COMPAT_NAME( BlendDestinationOut ),   //!< Destination out
      SourceAtop SIP_MONKEYPATCH_COMPAT_NAME( BlendSourceAtop ),           //!< Source atop
      DestinationAtop SIP_MONKEYPATCH_COMPAT_NAME( BlendDestinationAtop ), //!< Destination atop
      Xor SIP_MONKEYPATCH_COMPAT_NAME( BlendXor ),                         //!< XOR
    };
    Q_ENUM( BlendMode )

    /**
     * Systems of unit measurement.
     *
     * \note Prior to QGIS 3.30 this was available as QgsUnitTypes::SystemOfMeasurement.
     *
     * \since QGIS 3.30
     */
    enum class SystemOfMeasurement SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsUnitTypes, SystemOfMeasurement ) : int
    {
      Unknown SIP_MONKEYPATCH_COMPAT_NAME( UnknownSystem ) = 0, //!< Unknown system of measurement
      Metric SIP_MONKEYPATCH_COMPAT_NAME( MetricSystem ),       //!< International System of Units (SI)
      Imperial SIP_MONKEYPATCH_COMPAT_NAME( ImperialSystem ),   //!< British Imperial
      USCS SIP_MONKEYPATCH_COMPAT_NAME( USCSSystem ),           //!< United States customary system
    };
    Q_ENUM( SystemOfMeasurement )

    /**
    * Type of unit of tolerance value from settings.
    * For map (project) units, use MapToolUnit::Project.
    *
    * \since QGIS 3.32
    */
    enum class MapToolUnit SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsTolerance, UnitType ) : int
    {
      Layer SIP_MONKEYPATCH_COMPAT_NAME( LayerUnits ),    //!< Layer unit value
      Pixels,                                             //!< Pixels unit of tolerance
      Project SIP_MONKEYPATCH_COMPAT_NAME( ProjectUnits ) //!< Map (project) units
    };
    Q_ENUM( MapToolUnit )

    /**
     * Unit types.
     *
     * \note Prior to QGIS 3.30 this was available as QgsUnitTypes::UnitType.
     *
     * \since QGIS 3.30
     */
    enum class UnitType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsUnitTypes, UnitType ) : int
    {
      Distance SIP_MONKEYPATCH_COMPAT_NAME( TypeDistance ) = 0, //!< Distance unit
      Area SIP_MONKEYPATCH_COMPAT_NAME( TypeArea ),             //!< Area unit
      Volume SIP_MONKEYPATCH_COMPAT_NAME( TypeVolume ),         //!< Volume unit
      Unknown SIP_MONKEYPATCH_COMPAT_NAME( TypeUnknown ),       //!< Unknown unit type
      Temporal SIP_MONKEYPATCH_COMPAT_NAME( TypeTemporal ),     //!< Temporal unit
    };
    Q_ENUM( UnitType )

    /**
     * Units of distance
     *
     * \note Prior to QGIS 3.30 this was available as QgsUnitTypes::DistanceUnit.
     *
     * \since QGIS 3.30
     */
    enum class DistanceUnit SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsUnitTypes, DistanceUnit ) : int
    {
      Meters SIP_MONKEYPATCH_COMPAT_NAME( DistanceMeters ),               //!< Meters
      Kilometers SIP_MONKEYPATCH_COMPAT_NAME( DistanceKilometers ),       //!< Kilometers
      Feet SIP_MONKEYPATCH_COMPAT_NAME( DistanceFeet ),                   //!< Imperial feet
      NauticalMiles SIP_MONKEYPATCH_COMPAT_NAME( DistanceNauticalMiles ), //!< Nautical miles
      Yards SIP_MONKEYPATCH_COMPAT_NAME( DistanceYards ),                 //!< Imperial yards
      Miles SIP_MONKEYPATCH_COMPAT_NAME( DistanceMiles ),                 //!< Terrestrial miles
      Degrees SIP_MONKEYPATCH_COMPAT_NAME( DistanceDegrees ),             //!< Degrees, for planar geographic CRS distance measurements
      Centimeters SIP_MONKEYPATCH_COMPAT_NAME( DistanceCentimeters ),     //!< Centimeters
      Millimeters SIP_MONKEYPATCH_COMPAT_NAME( DistanceMillimeters ),     //!< Millimeters
      Inches,                                                             //!< Inches \since QGIS 3.32
      ChainsInternational,                                                //!< International chains \since QGIS 3.40
      ChainsBritishBenoit1895A,                                           //!< British chains (Benoit 1895 A) \since QGIS 3.40
      ChainsBritishBenoit1895B,                                           //!< British chains (Benoit 1895 B) \since QGIS 3.40
      ChainsBritishSears1922Truncated,                                    //!< British chains (Sears 1922 truncated) \since QGIS 3.40
      ChainsBritishSears1922,                                             //!< British chains (Sears 1922) \since QGIS 3.40
      ChainsClarkes,                                                      //!< Clarke's chains \since QGIS 3.40
      ChainsUSSurvey,                                                     //!< US Survey chains \since QGIS 3.40
      FeetBritish1865,                                                    //!< British feet (1865) \since QGIS 3.40
      FeetBritish1936,                                                    //!< British feet (1936) \since QGIS 3.40
      FeetBritishBenoit1895A,                                             //!< British feet (Benoit 1895 A) \since QGIS 3.40
      FeetBritishBenoit1895B,                                             //!< British feet (Benoit 1895 B) \since QGIS 3.40
      FeetBritishSears1922Truncated,                                      //!< British feet (Sears 1922 truncated) \since QGIS 3.40
      FeetBritishSears1922,                                               //!< British feet (Sears 1922) \since QGIS 3.40
      FeetClarkes,                                                        //!< Clarke's feet \since QGIS 3.40
      FeetGoldCoast,                                                      //!< Gold Coast feet \since QGIS 3.40
      FeetIndian,                                                         //!< Indian (geodetic) feet \since QGIS 3.40
      FeetIndian1937,                                                     //!< Indian feet (1937) \since QGIS 3.40
      FeetIndian1962,                                                     //!< Indian feet (1962) \since QGIS 3.40
      FeetIndian1975,                                                     //!< Indian feet (1975) \since QGIS 3.40
      FeetUSSurvey,                                                       //!< US Survey feet \since QGIS 3.40
      LinksInternational,                                                 //!< International links \since QGIS 3.40
      LinksBritishBenoit1895A,                                            //!< British links (Benoit 1895 A) \since QGIS 3.40
      LinksBritishBenoit1895B,                                            //!< British links (Benoit 1895 B) \since QGIS 3.40
      LinksBritishSears1922Truncated,                                     //!< British links (Sears 1922 truncated) \since QGIS 3.40
      LinksBritishSears1922,                                              //!< British links (Sears 1922) \since QGIS 3.40
      LinksClarkes,                                                       //!< Clarke's links \since QGIS 3.40
      LinksUSSurvey,                                                      //!< US Survey links \since QGIS 3.40
      YardsBritishBenoit1895A,                                            //!< British yards (Benoit 1895 A) \since QGIS 3.40
      YardsBritishBenoit1895B,                                            //!< British yards (Benoit 1895 B) \since QGIS 3.40
      YardsBritishSears1922Truncated,                                     //!< British yards (Sears 1922 truncated) \since QGIS 3.40
      YardsBritishSears1922,                                              //!< British yards (Sears 1922) \since QGIS 3.40
      YardsClarkes,                                                       //!< Clarke's yards \since QGIS 3.40
      YardsIndian,                                                        //!< Indian yards \since QGIS 3.40
      YardsIndian1937,                                                    //!< Indian yards (1937) \since QGIS 3.40
      YardsIndian1962,                                                    //!< Indian yards (1962) \since QGIS 3.40
      YardsIndian1975,                                                    //!< Indian yards (1975) \since QGIS 3.40
      MilesUSSurvey,                                                      //!< US Survey miles \since QGIS 3.40
      Fathoms,                                                            //!< Fathoms \since QGIS 3.40
      MetersGermanLegal,                                                  //!< German legal meter \since QGIS 3.40
      Unknown SIP_MONKEYPATCH_COMPAT_NAME( DistanceUnknownUnit ),         //!< Unknown distance unit
    };
    Q_ENUM( DistanceUnit )

    /**
     * Types of distance units
     *
     * \note Prior to QGIS 3.30 this was available as QgsUnitTypes::DistanceUnitType.
     *
     * \since QGIS 3.30
     */
    enum class DistanceUnitType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsUnitTypes, DistanceUnitType ) : int
    {
      Standard,                                           //!< Unit is a standard measurement unit
      Geographic,                                         //!< Unit is a geographic (e.g., degree based) unit
      Unknown SIP_MONKEYPATCH_COMPAT_NAME( UnknownType ), //!< Unknown unit type
    };
    Q_ENUM( DistanceUnitType )

    /**
     * Units of area
     *
     * \note Prior to QGIS 3.30 this was available as QgsUnitTypes::AreaUnit.
     *
     * \since QGIS 3.30
     */
    enum class AreaUnit SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsUnitTypes, AreaUnit ) : int
    {
      SquareMeters SIP_MONKEYPATCH_COMPAT_NAME( AreaSquareMeters ),               //!< Square meters
      SquareKilometers SIP_MONKEYPATCH_COMPAT_NAME( AreaSquareKilometers ),       //!< Square kilometers
      SquareFeet SIP_MONKEYPATCH_COMPAT_NAME( AreaSquareFeet ),                   //!< Square feet
      SquareYards SIP_MONKEYPATCH_COMPAT_NAME( AreaSquareYards ),                 //!< Square yards
      SquareMiles SIP_MONKEYPATCH_COMPAT_NAME( AreaSquareMiles ),                 //!< Square miles
      Hectares SIP_MONKEYPATCH_COMPAT_NAME( AreaHectares ),                       //!< Hectares
      Acres SIP_MONKEYPATCH_COMPAT_NAME( AreaAcres ),                             //!< Acres
      SquareNauticalMiles SIP_MONKEYPATCH_COMPAT_NAME( AreaSquareNauticalMiles ), //!< Square nautical miles
      SquareDegrees SIP_MONKEYPATCH_COMPAT_NAME( AreaSquareDegrees ),             //!< Square degrees, for planar geographic CRS area measurements
      SquareCentimeters SIP_MONKEYPATCH_COMPAT_NAME( AreaSquareCentimeters ),     //!< Square centimeters
      SquareMillimeters SIP_MONKEYPATCH_COMPAT_NAME( AreaSquareMillimeters ),     //!< Square millimeters
      SquareInches,                                                               //!< Square inches \since QGIS 3.32
      Unknown SIP_MONKEYPATCH_COMPAT_NAME( AreaUnknownUnit ),                     //!< Unknown areal unit
    };
    Q_ENUM( AreaUnit )

    /**
     * Units of volume.
     *
     * \note Prior to QGIS 3.30 this was available as QgsUnitTypes::VolumeUnit.
     *
     * \since QGIS 3.30
     */
    enum class VolumeUnit SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsUnitTypes, VolumeUnit ) : int
    {
      CubicMeters SIP_MONKEYPATCH_COMPAT_NAME( VolumeCubicMeters ),         //!< Cubic meters
      CubicFeet SIP_MONKEYPATCH_COMPAT_NAME( VolumeCubicFeet ),             //!< Cubic feet
      CubicYards SIP_MONKEYPATCH_COMPAT_NAME( VolumeCubicYards ),           //!< Cubic yards
      Barrel SIP_MONKEYPATCH_COMPAT_NAME( VolumeBarrel ),                   //!< Barrels
      CubicDecimeter SIP_MONKEYPATCH_COMPAT_NAME( VolumeCubicDecimeter ),   //!< Cubic decimeters
      Liters SIP_MONKEYPATCH_COMPAT_NAME( VolumeLiters ),                   //!< Litres
      GallonUS SIP_MONKEYPATCH_COMPAT_NAME( VolumeGallonUS ),               //!< US Gallons
      CubicInch SIP_MONKEYPATCH_COMPAT_NAME( VolumeCubicInch ),             //!< Cubic inches
      CubicCentimeter SIP_MONKEYPATCH_COMPAT_NAME( VolumeCubicCentimeter ), //!< Cubic Centimeters
      CubicDegrees SIP_MONKEYPATCH_COMPAT_NAME( VolumeCubicDegrees ),       //!< Cubic degrees, for planar geographic CRS volume measurements
      Unknown SIP_MONKEYPATCH_COMPAT_NAME( VolumeUnknownUnit ),             //!< Unknown volume unit
    };
    Q_ENUM( VolumeUnit )

    /**
     * Units of angles.
     *
     * \note Prior to QGIS 3.30 this was available as QgsUnitTypes::AngleUnit.
     *
     * \since QGIS 3.30
     */
    enum class AngleUnit SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsUnitTypes, AngleUnit ) : int
    {
      Degrees SIP_MONKEYPATCH_COMPAT_NAME( AngleDegrees ),               //!< Degrees
      Radians SIP_MONKEYPATCH_COMPAT_NAME( AngleRadians ),               //!< Square kilometers
      Gon SIP_MONKEYPATCH_COMPAT_NAME( AngleGon ),                       //!< Gon/gradian
      MinutesOfArc SIP_MONKEYPATCH_COMPAT_NAME( AngleMinutesOfArc ),     //!< Minutes of arc
      SecondsOfArc SIP_MONKEYPATCH_COMPAT_NAME( AngleSecondsOfArc ),     //!< Seconds of arc
      Turn SIP_MONKEYPATCH_COMPAT_NAME( AngleTurn ),                     //!< Turn/revolutions
      MilliradiansSI SIP_MONKEYPATCH_COMPAT_NAME( AngleMilliradiansSI ), //!< Angular milliradians (SI definition, 1/1000 of radian)
      MilNATO SIP_MONKEYPATCH_COMPAT_NAME( AngleMilNATO ),               //!< Angular mil (NATO definition, 6400 mil = 2PI radians)
      Unknown SIP_MONKEYPATCH_COMPAT_NAME( AngleUnknownUnit ),           //!< Unknown angle unit
    };
    Q_ENUM( AngleUnit )

    /**
     * Wind speed units.
     *
     * Wind barbs use knots so we use this enum for preset conversion values.
     *
     * \note Prior to QGIS 4.4 this was available as QgsMeshRendererVectorWindBarbSettings::WindSpeedUnit.
     *
     * \since QGIS 4.4
     */
    enum class WindSpeedUnit SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsMeshRendererVectorWindBarbSettings, WindSpeedUnit ) : int
    {
      MetersPerSecond = 0, //!< Meters per second
      KilometersPerHour,   //!< Kilometers per hour
      Knots,               //!< Knots (Nautical miles per hour)
      MilesPerHour,        //!< Miles per hour
      FeetPerSecond,       //!< Feet per second
      OtherUnit            //!< Other unit
    };
    Q_ENUM( WindSpeedUnit )

    /**
     * Temporal units.
     *
     * \note Prior to QGIS 3.30 this was available as QgsUnitTypes::TemporalUnit.
     *
     * \since QGIS 3.30
     */
    enum class TemporalUnit SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsUnitTypes, TemporalUnit ) : int
    {
      Milliseconds SIP_MONKEYPATCH_COMPAT_NAME( TemporalMilliseconds ),   //!< Milliseconds
      Seconds SIP_MONKEYPATCH_COMPAT_NAME( TemporalSeconds ),             //!< Seconds
      Minutes SIP_MONKEYPATCH_COMPAT_NAME( TemporalMinutes ),             //!< Minutes
      Hours SIP_MONKEYPATCH_COMPAT_NAME( TemporalHours ),                 //!< Hours
      Days SIP_MONKEYPATCH_COMPAT_NAME( TemporalDays ),                   //!< Days
      Weeks SIP_MONKEYPATCH_COMPAT_NAME( TemporalWeeks ),                 //!< Weeks
      Months SIP_MONKEYPATCH_COMPAT_NAME( TemporalMonths ),               //!< Months
      Years SIP_MONKEYPATCH_COMPAT_NAME( TemporalYears ),                 //!< Years
      Decades SIP_MONKEYPATCH_COMPAT_NAME( TemporalDecades ),             //!< Decades
      Centuries SIP_MONKEYPATCH_COMPAT_NAME( TemporalCenturies ),         //!< Centuries
      IrregularStep SIP_MONKEYPATCH_COMPAT_NAME( TemporalIrregularStep ), //!< Special 'irregular step' time unit, used for temporal data which uses irregular, non-real-world unit steps \since QGIS 3.20
      Unknown SIP_MONKEYPATCH_COMPAT_NAME( TemporalUnknownUnit )          //!< Unknown time unit
    };
    Q_ENUM( TemporalUnit )

    /**
     * Rendering size units
     *
     * \note Prior to QGIS 3.30 this was available as QgsUnitTypes::RenderUnit.
     *
     * \since QGIS 3.30
     */
    enum class RenderUnit SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsUnitTypes, RenderUnit ) : int
    {
      Millimeters SIP_MONKEYPATCH_COMPAT_NAME( RenderMillimeters ),           //!< Millimeters
      MapUnits SIP_MONKEYPATCH_COMPAT_NAME( RenderMapUnits ),                 //!< Map units
      Pixels SIP_MONKEYPATCH_COMPAT_NAME( RenderPixels ),                     //!< Pixels
      Percentage SIP_MONKEYPATCH_COMPAT_NAME( RenderPercentage ),             //!< Percentage of another measurement (e.g., canvas size, feature size)
      Points SIP_MONKEYPATCH_COMPAT_NAME( RenderPoints ),                     //!< Points (e.g., for font sizes)
      Inches SIP_MONKEYPATCH_COMPAT_NAME( RenderInches ),                     //!< Inches
      Unknown SIP_MONKEYPATCH_COMPAT_NAME( RenderUnknownUnit ),               //!< Mixed or unknown units
      MetersInMapUnits SIP_MONKEYPATCH_COMPAT_NAME( RenderMetersInMapUnits ), //!< Meters value as Map units
    };
    Q_ENUM( RenderUnit )

    /**
     * Layout measurement units
     *
     * \note Prior to QGIS 3.30 this was available as QgsUnitTypes::LayoutUnit.
     *
     * \since QGIS 3.30
     */
    enum class LayoutUnit SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsUnitTypes, LayoutUnit ) : int
    {
      Millimeters SIP_MONKEYPATCH_COMPAT_NAME( LayoutMillimeters ), //!< Millimeters
      Centimeters SIP_MONKEYPATCH_COMPAT_NAME( LayoutCentimeters ), //!< Centimeters
      Meters SIP_MONKEYPATCH_COMPAT_NAME( LayoutMeters ),           //!< Meters
      Inches SIP_MONKEYPATCH_COMPAT_NAME( LayoutInches ),           //!< Inches
      Feet SIP_MONKEYPATCH_COMPAT_NAME( LayoutFeet ),               //!< Feet
      Points SIP_MONKEYPATCH_COMPAT_NAME( LayoutPoints ),           //!< Typographic points
      Picas SIP_MONKEYPATCH_COMPAT_NAME( LayoutPicas ),             //!< Typographic picas
      Pixels SIP_MONKEYPATCH_COMPAT_NAME( LayoutPixels )            //!< Pixels
    };
    Q_ENUM( LayoutUnit )

    /**
     * Types of layout units
     *
     * \note Prior to QGIS 3.30 this was available as QgsUnitTypes::LayoutUnitType.
     *
     * \since QGIS 3.30
     */
    enum class LayoutUnitType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsUnitTypes, LayoutUnitType ) : int
    {
      PaperUnits SIP_MONKEYPATCH_COMPAT_NAME( LayoutPaperUnits ),  //!< Unit is a paper based measurement unit
      ScreenUnits SIP_MONKEYPATCH_COMPAT_NAME( LayoutScreenUnits ) //!< Unit is a screen based measurement unit
    };
    Q_ENUM( LayoutUnitType )

    /**
     * Flags for controlling how a layout is rendered.
     *
     * \note Prior to QGIS 3.44 this was available as QgsLayoutRenderContext::Flag
     *
     * \since QGIS 3.44
    */
    enum class LayoutRenderFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLayoutRenderContext, Flag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Debug SIP_MONKEYPATCH_COMPAT_NAME( FlagDebug ) = 1 << 1,                           //!< Debug/testing mode, items are drawn as solid rectangles.
      OutlineOnly SIP_MONKEYPATCH_COMPAT_NAME( FlagOutlineOnly ) = 1 << 2,               //!< Render items as outlines only.
      Antialiasing SIP_MONKEYPATCH_COMPAT_NAME( FlagAntialiasing ) = 1 << 3,             //!< Use antialiasing when drawing items.
      UseAdvancedEffects SIP_MONKEYPATCH_COMPAT_NAME( FlagUseAdvancedEffects ) = 1 << 4, //!< Enable advanced effects such as blend modes. \deprecated QGIS 3.44. Use rasterizedRenderingPolicy() instead.
      ForceVectorOutput SIP_MONKEYPATCH_COMPAT_NAME( FlagForceVectorOutput )
      = 1 << 5, //!< Force output in vector format where possible, even if items require rasterization to keep their correct appearance. \deprecated QGIS 3.44. Use rasterizedRenderingPolicy() instead.
      HideCoverageLayer SIP_MONKEYPATCH_COMPAT_NAME( FlagHideCoverageLayer ) = 1 << 6, //!< Hide coverage layer in outputs
      DrawSelection SIP_MONKEYPATCH_COMPAT_NAME( FlagDrawSelection ) = 1 << 7,         //!< Draw selection
      DisableTiledRasterLayerRenders SIP_MONKEYPATCH_COMPAT_NAME( FlagDisableTiledRasterLayerRenders )
      = 1 << 8, //!< If set, then raster layers will not be drawn as separate tiles. This may improve the appearance in exported files, at the cost of much higher memory usage during exports.
      RenderLabelsByMapLayer SIP_MONKEYPATCH_COMPAT_NAME( FlagRenderLabelsByMapLayer )
      = 1 << 9, //!< When rendering map items to multi-layered exports, render labels belonging to different layers into separate export layers
      LosslessImageRendering SIP_MONKEYPATCH_COMPAT_NAME( FlagLosslessImageRendering )
      = 1 << 10, //!< Render images losslessly whenever possible, instead of the default lossy jpeg rendering used for some destination devices (e.g. PDF).
      SynchronousLegendGraphics SIP_MONKEYPATCH_COMPAT_NAME( FlagSynchronousLegendGraphics ) = 1 << 11, //!< Query legend graphics synchronously.
      AlwaysUseGlobalMasks SIP_MONKEYPATCH_COMPAT_NAME( FlagAlwaysUseGlobalMasks )
      = 1 << 12, //!< When applying clipping paths for selective masking, always use global ("entire map") paths, instead of calculating local clipping paths per rendered feature. This results in considerably more complex layout exports in all current Qt versions. This flag only applies to vector layout exports. \since QGIS 3.38
      LimitCoverageLayerRenderToCurrentFeature = 1 << 13, //!< Limit coverage layer rendering to the current atlas feature. \since QGIS 4.0
    };
    Q_ENUM( LayoutRenderFlag )

    /**
     * Flags for controlling how a layout is rendered.
     *
     * \note Prior to QGIS 3.44 this was available as QgsLayoutRenderContext::Flags
     *
     * \since QGIS 3.44
    */
    Q_DECLARE_FLAGS( LayoutRenderFlags, LayoutRenderFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsLayoutRenderContext, Flags )
    Q_FLAG( LayoutRenderFlags )

    /**
     * Picture formats.
     *
     * \note Prior to QGIS 3.40 this was available as QgsLayoutItemPicture::Format.
     *
     * \since QGIS 3.40
     */
    enum class PictureFormat SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLayoutItemPicture, Format ) : int
      {
      SVG SIP_MONKEYPATCH_COMPAT_NAME( FormatSVG ) = 0, //!< SVG image
      Raster SIP_MONKEYPATCH_COMPAT_NAME( FormatRaster ), //!< Raster image
      Unknown SIP_MONKEYPATCH_COMPAT_NAME( FormatUnknown ), //!< Invalid or unknown image type
    };
    Q_ENUM( PictureFormat )

    /**
     * Scale calculation logic.
     *
     * \since QGIS 3.40
     */
    enum class ScaleCalculationMethod : int
    {
      HorizontalTop = 0, //!< Calculate horizontally, across top of map
      HorizontalMiddle,  //!< Calculate horizontally, across midle of map
      HorizontalBottom,  //!< Calculate horizontally, across bottom of map
      HorizontalAverage, //!< Calculate horizontally, using the average of the top, middle and bottom scales
      AtEquator, //!< Always calculate the scale at the equator, regardless of the actual visible map extent. This method can be used to provide a consistent, static scale for maps in geographic reference systems, regardless of the latitudes actually visible in the map (permitting consistent appearance of these maps when rendering relies on scale based visibility or calculations). This method is only applicable when calculating scales with a degree based reference system. \since QGIS 3.44
    };
    Q_ENUM( ScaleCalculationMethod )

    /**
     * Scalebar alignment.
     *
     * \note Prior to QGIS 3.40 this was available as QgsScaleBarSettings::Alignment.
     *
     * \since QGIS 3.40
     */
    enum class ScaleBarAlignment SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsScaleBarSettings, Alignment ) : int
    {
      Left SIP_MONKEYPATCH_COMPAT_NAME( AlignLeft ) = 0, //!< Left aligned
      Middle SIP_MONKEYPATCH_COMPAT_NAME( AlignMiddle ), //!< Center aligned
      Right SIP_MONKEYPATCH_COMPAT_NAME( AlignRight ),   //!< Right aligned
    };
    Q_ENUM( ScaleBarAlignment )

    /**
     * Modes for setting size for scale bar segments.
     *
     * \note Prior to QGIS 3.40 this was available as QgsScaleBarSettings::SegmentSizeMode.
     *
     * \since QGIS 3.40
     */
    enum class ScaleBarSegmentSizeMode SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsScaleBarSettings, SegmentSizeMode ) : int
    {
      Fixed SIP_MONKEYPATCH_COMPAT_NAME( SegmentSizeFixed ) = 0,      //!< Scale bar segment size is fixed to a map unit
      FitWidth SIP_MONKEYPATCH_COMPAT_NAME( SegmentSizeFitWidth ) = 1 //!< Scale bar segment size is calculated to fit a size range
    };
    Q_ENUM( ScaleBarSegmentSizeMode )

    /**
     * Scale bar distance label vertical placement.
     *
     * \note Prior to QGIS 3.40 this was available as QgsScaleBarSettings::LabelVerticalPlacement.
     *
     * \since QGIS 3.40
     */
    enum class ScaleBarDistanceLabelVerticalPlacement SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsScaleBarSettings, LabelVerticalPlacement ) : int
    {
      AboveSegment SIP_MONKEYPATCH_COMPAT_NAME( LabelAboveSegment ) = 0, //!< Labels are drawn above the scalebar
      BelowSegment SIP_MONKEYPATCH_COMPAT_NAME( LabelBelowSegment ),     //!< Labels are drawn below the scalebar
    };
    Q_ENUM( ScaleBarDistanceLabelVerticalPlacement )

    /**
     * Scale bar distance label horizontal placement.
     *
     * \note Prior to QGIS 3.40 this was available as QgsScaleBarSettings::LabelHorizontalPlacement.
     *
     * \since QGIS 3.40
     */
    enum class ScaleBarDistanceLabelHorizontalPlacement SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsScaleBarSettings, LabelHorizontalPlacement ) : int
    {
      CenteredEdge SIP_MONKEYPATCH_COMPAT_NAME( LabelCenteredEdge ) = 0,   //!< Labels are drawn centered relative to segment's edge
      CenteredSegment SIP_MONKEYPATCH_COMPAT_NAME( LabelCenteredSegment ), //!< Labels are drawn centered relative to segment
    };
    Q_ENUM( ScaleBarDistanceLabelHorizontalPlacement )

    /**
     * Available placement options for a scale bar's unit label.
     *
     * This is exposed as a flag type enum to support multiple placements.
     *
     * \since QGIS 4.4
     */
    enum class ScaleBarUnitLabelPlacement : int SIP_ENUM_BASETYPE( IntFlag )
    {
      BeforeBar = 1 << 1,                 //!< Vertically centered on the bar, before the bar begins
      AfterBar = 1 << 2,                  //!< Vertically centered on the bar, after the bar ends
      LeftAbove = 1 << 3,                 //!< Text centered over the left edge of the bar, above the bar
      CenteredAbove = 1 << 4,             //!< Horizontally centered on the bar, above the bar
      RightAbove = 1 << 5,                //!< Text centered over the right edge of the bar, above the bar
      LeftBelow = 1 << 6,                 //!< Text centered over the left edge of the bar, below the bar
      CenteredBelow = 1 << 7,             //!< Horizontally centered on the bar, below the bar
      RightBelow = 1 << 8,                //!< Text centered over the right edge of the bar, below the bar
      BeforeFirstDistanceLabel = 1 << 9,  //!< Placed before the first distance label
      AfterLastDistanceLabel = 1 << 10,   //!< Placed after the last distance label
      OnBarAfterFirstDivision = 1 << 11,  //!< Placed on top of the bar, after the first bar division
      BeforeEveryDistanceLabel = 1 << 12, //!< Placed before every distance label (as part of the distance label text)
      AfterEveryDistanceLabel = 1 << 13,  //!< Placed after every distance label (as part of the distance label text)
    };
    Q_ENUM( ScaleBarUnitLabelPlacement )

    /**
     * Available placement options for a scale bar's unit label.
     *
     * This is exposed as a flag type enum to support multiple placements.
     *
     * \since QGIS 4.4
     */
    Q_DECLARE_FLAGS( ScaleBarUnitLabelPlacements, ScaleBarUnitLabelPlacement )
    Q_FLAG( ScaleBarUnitLabelPlacements )

    /**
     * Units for map grid values.
     *
     * \note Prior to QGIS 4.0 this was available as QgsLayoutItemMapGrid::GridUnit.
     *
     * \since QGIS 4.0
     */
    enum class MapGridUnit SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLayoutItemMapGrid, GridUnit ) : int
    {
      MapUnits SIP_MONKEYPATCH_COMPAT_NAME( MapUnit ), //!< Grid units follow map units
      Millimeters SIP_MONKEYPATCH_COMPAT_NAME( MM ),   //!< Grid units in millimeters
      Centimeters SIP_MONKEYPATCH_COMPAT_NAME( CM ),   //!< Grid units in centimeters
      DynamicPageSizeBased,                            //!< Dynamically sized, based on a on-page size range
    };
    Q_ENUM( MapGridUnit )

    /**
     * Map grid drawing styles.
     *
     * \note Prior to QGIS 4.0 this was available as QgsLayoutItemMapGrid::GridStyle.
     *
     * \since QGIS 4.0
     */
    enum class MapGridStyle SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLayoutItemMapGrid, GridStyle ) : int
    {
      Lines SIP_MONKEYPATCH_COMPAT_NAME( Solid ) = 0,                             //!< Draw lines for grid
      LineCrosses SIP_MONKEYPATCH_COMPAT_NAME( Cross ),                           //!< Draw line crosses at intersections of grid lines
      Markers,                                                                    //!< Draw markers at intersections of grid lines
      FrameAndAnnotationsOnly SIP_MONKEYPATCH_COMPAT_NAME( FrameAnnotationsOnly ) //!< No grid lines over the map, only draw frame and annotations
    };
    Q_ENUM( MapGridStyle )

    /**
     * Visibility display settings for map grid annotations and frames.
     *
     * \note Prior to QGIS 4.0 this was available as QgsLayoutItemMapGrid::DisplayMode.
     *
     * \since QGIS 4.0
     */
    enum class MapGridComponentVisibility SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLayoutItemMapGrid, DisplayMode ) : int
    {
      ShowAll = 0,   //!< Show both latitude and longitude annotations/divisions
      LatitudeOnly,  //!< Show latitude/y annotations/divisions only
      LongitudeOnly, //!< Show longitude/x annotations/divisions only
      HideAll        //!< No annotations
    };
    Q_ENUM( MapGridComponentVisibility )

    /**
     * Position for map grid annotations.
     *
     * \note Prior to QGIS 4.0 this was available as QgsLayoutItemMapGrid::AnnotationPosition.
     *
     * \since QGIS 4.0
     */
    enum class MapGridAnnotationPosition SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLayoutItemMapGrid, AnnotationPosition ) : int
    {
      InsideMapFrame = 0, //!< Draw annotations inside the map frame
      OutsideMapFrame,    //!< Draw annotations outside the map frame
    };
    Q_ENUM( MapGridAnnotationPosition )

    /**
     * Direction of grid annotations.
     *
     * \note Prior to QGIS 4.0 this was available as QgsLayoutItemMapGrid::AnnotationDirection.
     *
     * \since QGIS 4.0
     */
    enum class MapGridAnnotationDirection SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLayoutItemMapGrid, AnnotationDirection ) : int
    {
      Horizontal = 0,     //!< Draw annotations horizontally
      Vertical,           //!< Draw annotations vertically, ascending
      VerticalDescending, //!< Draw annotations vertically, descending
      BoundaryDirection,  //!< Annotations follow the boundary direction
      AboveTick,          //!< Draw annotations parallel to tick (above the line)
      OnTick,             //!< Draw annotations parallel to tick (on the line)
      UnderTick,          //!< Draw annotations parallel to tick (under the line)
    };
    Q_ENUM( MapGridAnnotationDirection )

    /**
     * Format for displaying map grid annotations.
     *
     * \note Prior to QGIS 4.0 this was available as QgsLayoutItemMapGrid::AnnotationFormat.
     *
     * \since QGIS 4.0
     */
    enum class MapGridAnnotationFormat SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLayoutItemMapGrid, AnnotationFormat ) : int
    {
      Decimal = 0,                //!< Decimal degrees, use - for S/W coordinates
      DegreeMinute,               //!< Degree/minutes, use NSEW suffix
      DegreeMinuteSecond,         //!< Degree/minutes/seconds, use NSEW suffix
      DecimalWithSuffix,          //!< Decimal degrees, use NSEW suffix
      DegreeMinuteNoSuffix,       //!< Degree/minutes, use - for S/W coordinates
      DegreeMinutePadded,         //!< Degree/minutes, with minutes using leading zeros where required
      DegreeMinuteSecondNoSuffix, //!< Degree/minutes/seconds, use - for S/W coordinates
      DegreeMinuteSecondPadded,   //!< Degree/minutes/seconds, with minutes using leading zeros where required
      CustomFormat                //!< Custom expression-based format
    };
    Q_ENUM( MapGridAnnotationFormat )

    /**
     * Border sides for map grid annotations.
     *
     * \note Prior to QGIS 4.0 this was available as QgsLayoutItemMapGrid::BorderSide.
     *
     * \since QGIS 4.0
     */
    enum class MapGridBorderSide SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLayoutItemMapGrid, BorderSide ) : int
    {
      Left,   //!< Left border
      Right,  //!< Right border
      Bottom, //!< Bottom border
      Top,    //!< Top border
    };
    Q_ENUM( MapGridBorderSide )

    /**
     * Style for map grid frames.
     *
     * \note Prior to QGIS 4.0 this was available as QgsLayoutItemMapGrid::FrameStyle.
     *
     * \since QGIS 4.0
     */
    enum class MapGridFrameStyle SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLayoutItemMapGrid, FrameStyle ) : int
    {
      NoFrame = 0,           //!< Disable grid frame
      Zebra,                 //!< Black/white pattern
      InteriorTicks,         //!< Tick markers drawn inside map frame
      ExteriorTicks,         //!< Tick markers drawn outside map frame
      InteriorExteriorTicks, //!< Tick markers drawn both inside and outside the map frame
      LineBorder,            //!< Simple solid line frame
      LineBorderNautical,    //!< Simple solid line frame, with nautical style diagonals on corners
      ZebraNautical,         //!< Black/white pattern, with nautical style diagonals on corners
    };
    Q_ENUM( MapGridFrameStyle )

    /**
     * Map grid tick length mode (useful for rotated grids).
     *
     * \note Prior to QGIS 4.0 this was available as QgsLayoutItemMapGrid::TickLengthMode.
     *
     * \since QGIS 4.0
     */
    enum class MapGridTickLengthMode SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLayoutItemMapGrid, TickLengthMode ) : int
    {
      OrthogonalTicks = 0, //!< Align ticks orthogonaly
      NormalizedTicks,     //!< Constant tick lengths
    };
    Q_ENUM( MapGridTickLengthMode )


    /**
     * Flags for controlling which side of the map a frame is drawn on.
     *
     * \note Prior to QGIS 4.0 this was available as QgsLayoutItemMapGrid::FrameSideFlag.
     *
     * \since QGIS 4.0
     */
    enum class MapGridFrameSideFlag SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLayoutItemMapGrid, FrameSideFlag ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Left SIP_MONKEYPATCH_COMPAT_NAME( FrameLeft ) = 0x01,    //!< Left side of map
      Right SIP_MONKEYPATCH_COMPAT_NAME( FrameRight ) = 0x02,  //!< Right side of map
      Top SIP_MONKEYPATCH_COMPAT_NAME( FrameTop ) = 0x04,      //!< Top side of map
      Bottom SIP_MONKEYPATCH_COMPAT_NAME( FrameBottom ) = 0x08 //!< Bottom side of map
    };
    Q_ENUM( MapGridFrameSideFlag )

    /**
     * Flags for controlling which side of the map a frame is drawn on.
     *
     * \note Prior to QGIS 4.0 this was available as QgsLayoutItemMapGrid::FrameSideFlags.
     *
     * \since QGIS 4.0
     */
    Q_DECLARE_FLAGS( MapGridFrameSideFlags, MapGridFrameSideFlag ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsLayoutItemMapGrid, FrameSideFlags )
    Q_FLAG( MapGridFrameSideFlags )

    /**
     * Annotation coordinate type.
     *
     * \note Prior to QGIS 4.0 this was available as QgsLayoutItemMapGrid::AnnotationCoordinate.
     *
     * \since QGIS 4.0
     */
    enum class MapGridAnnotationType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsLayoutItemMapGrid, AnnotationCoordinate ) : int
      {
      Longitude = 0, //!< Coordinate is a longitude value
      Latitude //!< Coordinate is a latitude value
    };
    Q_ENUM( MapGridAnnotationType )

    /**
     * Elevation profile range calculation methods.
     *
     * \since QGIS 4.4
     */
    enum class ElevationProfileRangeMethod : int
    {
      ManualRange = 0, //!< Distance/elevation ranges are manually set
      FixedScale       //!< Distance and elevation ranges are calculated from fixed scales.
    };
    Q_ENUM( ElevationProfileRangeMethod )

    /**
     * Input controller types.
     *
     * \since QGIS 3.34
     */
    enum class InputControllerType : int
    {
      Map2D, //!< 2D map controller
      Map3D  //!< 3D map controller
    };
    Q_ENUM( InputControllerType );

    /**
     * Postgres database relkind options.
     *
     * \since QGIS 3.32
     */
    enum class PostgresRelKind
    {
      NotSet,           //!< Not set
      Unknown,          //!< Unknown
      OrdinaryTable,    //!< Ordinary table
      Index,            //!< Index
      Sequence,         //!< Sequence
      View,             //!< View
      MaterializedView, //!< Materialized view
      CompositeType,    //!< Composition type
      ToastTable,       //!< TOAST table
      ForeignTable,     //!< Foreign table
      PartitionedTable, //!< Partitioned table
    };
    Q_ENUM( PostgresRelKind )

    /**
     * The Capability enum represents the extended operations supported by the connection.
     *
     * \since QGIS 3.32
     */
    enum class DatabaseProviderConnectionCapability2 : int SIP_ENUM_BASETYPE( IntFlag )
    {
      SetFieldComment = 1 << 0,   //!< Can set comments for fields via setFieldComment()
      SetFieldAlias = 1 << 1,     //!< Can set aliases for fields via setFieldAlias()
      SetTableComment = 1 << 2,   //!< Can set comments for tables via setTableComment() \since QGIS 3.44
      EditFieldDomain = 1 << 3,   //!< Can edit existing field domain \since QGIS 4.0
      DeleteFieldDomain = 1 << 4, //!< Can delete existing field domain \since QGIS 4.0
      StyleStorage = 1 << 5,      //!< Can save/load styles to/from the database \since QGIS 4.4
      CreateIndex = 1 << 6,       //!< Can create an index on a column via createIndex() \since QGIS 4.6
      ListIndexes = 1 << 7,       //!< Can list all indexes defined on a table via indexes() \since QGIS 4.6
      DeleteIndex = 1 << 8,       //!< Can delete an index by name via deleteIndex() \since QGIS 4.6
    };
    Q_ENUM( DatabaseProviderConnectionCapability2 )
    Q_DECLARE_FLAGS( DatabaseProviderConnectionCapabilities2, DatabaseProviderConnectionCapability2 )
    Q_FLAG( DatabaseProviderConnectionCapabilities2 )

    /**
     * Represents capabilities of a database provider connection when importing table data.
     *
     * \since QGIS 3.44
     */
    enum class DatabaseProviderTableImportCapability : int SIP_ENUM_BASETYPE( IntFlag )
    {
      SetGeometryColumnName = 1 << 0, //!< Can set the name of the geometry column
      SetPrimaryKeyName = 1 << 1,     //!< Can set the name of the primary key column
    };
    Q_ENUM( DatabaseProviderTableImportCapability )
    Q_DECLARE_FLAGS( DatabaseProviderTableImportCapabilities, DatabaseProviderTableImportCapability )
    Q_FLAG( DatabaseProviderTableImportCapabilities )

    /**
     * The StorageCapability enum represents the style storage operations supported by the provider.
     *
     * \since QGIS 3.34
     */
    enum class ProviderStyleStorageCapability : int SIP_ENUM_BASETYPE( IntFlag )
    {
      SaveToDatabase = 1 << 1,
      LoadFromDatabase = 1 << 2,
      DeleteFromDatabase = 1 << 3
    };
    Q_ENUM( ProviderStyleStorageCapability );
    Q_DECLARE_FLAGS( ProviderStyleStorageCapabilities, ProviderStyleStorageCapability )
    Q_FLAG( ProviderStyleStorageCapabilities )

    /**
     * User profile selection policy.
     *
     * \since QGIS 3.32
     */
    enum class UserProfileSelectionPolicy : int
    {
      LastProfile,    //!< Open the last closed profile (only mode supported prior to QGIS 3.32)
      DefaultProfile, //!< Open a specific profile
      AskUser,        //!< Let the user choose which profile to open
    };
    Q_ENUM( UserProfileSelectionPolicy )

    /**
     * Attribute editor types.
     *
     * \note Prior to QGIS 3.32 this was available as QgsAttributeEditorElement::AttributeEditorType.
     *
     * \since QGIS 3.32
     */
    enum class AttributeEditorType SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsAttributeEditorElement, AttributeEditorType ) : int
    {
      Container SIP_MONKEYPATCH_COMPAT_NAME( AeTypeContainer ),         //!< A container
      Field SIP_MONKEYPATCH_COMPAT_NAME( AeTypeField ),                 //!< A field
      Relation SIP_MONKEYPATCH_COMPAT_NAME( AeTypeRelation ),           //!< A relation
      QmlElement SIP_MONKEYPATCH_COMPAT_NAME( AeTypeQmlElement ),       //!< A QML element
      HtmlElement SIP_MONKEYPATCH_COMPAT_NAME( AeTypeHtmlElement ),     //!< A HTML element
      Action SIP_MONKEYPATCH_COMPAT_NAME( AeTypeAction ),               //!< A layer action element \since QGIS 3.22
      TextElement SIP_MONKEYPATCH_COMPAT_NAME( AeTypeTextElement ),     //!< A text element \since QGIS 3.30
      SpacerElement SIP_MONKEYPATCH_COMPAT_NAME( AeTypeSpacerElement ), //!< A spacer element \since QGIS 3.30
      Invalid SIP_MONKEYPATCH_COMPAT_NAME( AeTypeInvalid ),             //!< Invalid
    };
    Q_ENUM( AttributeEditorType )

    /**
     * Attribute editor container types.
     *
     * \since QGIS 3.32
     */
    enum class AttributeEditorContainerType : int
    {
      GroupBox, //!< A group box
      Tab,      //!< A tab widget
      Row,      //!< A row of editors (horizontal layout)
    };
    Q_ENUM( AttributeEditorContainerType )

    /**
     * Available form types for layout of the attribute form editor.
     *
     * \note Prior to QGIS 3.32 this was available as QgsEditFormConfig::EditorLayout.
     *
     * \since QGIS 3.32
     */
    enum class AttributeFormLayout SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsEditFormConfig, EditorLayout ) : int
    {
      AutoGenerated SIP_MONKEYPATCH_COMPAT_NAME( GeneratedLayout ) = 0, //!< Autogenerate a simple tabular layout for the form
      DragAndDrop SIP_MONKEYPATCH_COMPAT_NAME( TabLayout ) = 1,         //!< "Drag and drop" layout. Needs to be configured.
      UiFile SIP_MONKEYPATCH_COMPAT_NAME( UiFileLayout ) = 2            //!< Load a .ui file for the layout. Needs to be configured.
    };
    Q_ENUM( AttributeFormLayout )

    /**
     * Available form types for layout of the attribute form editor.
     *
     * \note Prior to QGIS 3.32 this was available as QgsEditFormConfig::FeatureFormSuppress.
     *
     * \since QGIS 3.32
     */
    enum class AttributeFormSuppression SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsEditFormConfig, FeatureFormSuppress ) : int
    {
      Default SIP_MONKEYPATCH_COMPAT_NAME( SuppressDefault ) = 0, //!< Use the application-wide setting.
      On SIP_MONKEYPATCH_COMPAT_NAME( SuppressOn ) = 1,           //!< Always suppress feature form.
      Off SIP_MONKEYPATCH_COMPAT_NAME( SuppressOff ) = 2          //!< Never suppress feature form.
    };
    Q_ENUM( AttributeFormSuppression )

    /**
     * The Python init code source for attribute forms.
     *
     * \note Prior to QGIS 3.32 this was available as QgsEditFormConfig::PythonInitCodeSource.
     *
     * \since QGIS 3.32
     */
    enum class AttributeFormPythonInitCodeSource SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsEditFormConfig, PythonInitCodeSource ) : int
    {
      NoSource SIP_MONKEYPATCH_COMPAT_NAME( CodeSourceNone ) = 0,          //!< Do not use Python code at all
      File SIP_MONKEYPATCH_COMPAT_NAME( CodeSourceFile ) = 1,              //!< Load the Python code from an external file
      Dialog SIP_MONKEYPATCH_COMPAT_NAME( CodeSourceDialog ) = 2,          //!< Use the Python code provided in the dialog
      Environment SIP_MONKEYPATCH_COMPAT_NAME( CodeSourceEnvironment ) = 3 //!< Use the Python code available in the Python environment
    };
    Q_ENUM( AttributeFormPythonInitCodeSource )

    /**
     * Attribute form policy for reusing last entered values.
     *
     * \since QGIS 4.0
     */
    enum class AttributeFormReuseLastValuePolicy : int
    {
      NotAllowed = 0,        //!< Reuse of last values not allowed
      AllowedDefaultOn = 1,  //!< Reuse of last values allowed and enabled by default
      AllowedDefaultOff = 2, //!< Reuse of last values allowed and disabled by default
    };
    Q_ENUM( AttributeFormReuseLastValuePolicy )

    /**
     * Expression types
     *
     * \since QGIS 3.32
     */
    enum class ExpressionType
    {
      Qgis,             //!< Native QGIS expression
      PointCloud,       //!< Point cloud expression
      RasterCalculator, //!< Raster calculator expression \since QGIS 3.34
    };
    Q_ENUM( ExpressionType )

    /**
     * Options for exporting features considering their symbology.
     *
     * \note Prior to QGIS 3.32 this was available as QgsVectorFileWriter::SymbologyExport.
     *
     * \since QGIS 3.32
     */
    enum class FeatureSymbologyExport SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsVectorFileWriter, SymbologyExport ) : int
    {
      NoSymbology = 0,                                                   //!< Export only data
      PerFeature SIP_MONKEYPATCH_COMPAT_NAME( FeatureSymbology ),        //!< Keeps the number of features and export symbology per feature
      PerSymbolLayer SIP_MONKEYPATCH_COMPAT_NAME( SymbolLayerSymbology ) //!< Exports one feature per symbol layer (considering symbol levels)
    };
    Q_ENUM( FeatureSymbologyExport )

    /**
     * Flags for vector tile data providers.
     *
     * \since QGIS 3.32
     */
    enum class VectorTileProviderFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      AlwaysUseTileMatrixSetFromProvider = 1 << 1, //!< Vector tile layer must always use the tile matrix set from the data provider, and should never store, restore or override the definition of this matrix set.
    };
    Q_ENUM( VectorTileProviderFlag )

    /**
     * Vector tile data provider flags.
     *
     * \since QGIS 3.32
     */
    Q_DECLARE_FLAGS( VectorTileProviderFlags, VectorTileProviderFlag )
    Q_FLAG( VectorTileProviderFlags )

    /**
     * Enumeration with capabilities that vector tile data providers might implement.
     * \since QGIS 3.32
     */
    enum class VectorTileProviderCapability : int SIP_ENUM_BASETYPE( IntFlag )
    {
      ReadLayerMetadata = 1 << 1, //!< Provider can read layer metadata from data store. See QgsDataProvider::layerMetadata()
    };
    Q_ENUM( VectorTileProviderCapability )

    /**
     * Vector tile data provider capabilities.
     *
     * \since QGIS 3.32
     */
    Q_DECLARE_FLAGS( VectorTileProviderCapabilities, VectorTileProviderCapability )
    Q_FLAG( VectorTileProviderCapabilities )

    /**
     * Possible availability states for a tile within a tile matrix.
     *
     * \since QGIS 3.32
     */
    enum class TileAvailability
    {
      Available,             //!< Tile is available within the matrix
      NotAvailable,          //!< Tile is not available within the matrix, e.g. there is no content for the tile
      AvailableNoChildren,   //!< Tile is available within the matrix, and is known to have no children (ie no higher zoom level tiles exist covering this tile's region)
      UseLowerZoomLevelTile, //!< Tile is not available at the requested zoom level, it should be replaced by a tile from a lower zoom level instead182
    };
    Q_ENUM( TileAvailability )

    /**
     * Tiled scene data provider capabilities.
     *
     * \since QGIS 3.34
     */
    enum class TiledSceneProviderCapability : int SIP_ENUM_BASETYPE( IntFlag )
    {
      ReadLayerMetadata = 1 << 1, //!< Provider can read layer metadata from data store. See QgsDataProvider::layerMetadata()
    };
    Q_ENUM( TiledSceneProviderCapability )

    /**
     * Tiled scene data provider capabilities.
     *
     * \since QGIS 3.34
     */
    Q_DECLARE_FLAGS( TiledSceneProviderCapabilities, TiledSceneProviderCapability )
    Q_FLAG( TiledSceneProviderCapabilities )

    /**
     * Tiled scene bounding volume types.
     *
     * \since QGIS 3.34
     */
    enum class TiledSceneBoundingVolumeType
    {
      Region,      //!< Region type
      OrientedBox, //!< Oriented bounding box (rotated box)
      Sphere,      //!< Sphere
    };
    Q_ENUM( TiledSceneBoundingVolumeType )

    /**
     * Tiled scene tile refinement processes.
     *
     * Refinement determines the process by which a lower resolution parent tile
     * renders when its higher resolution children are selected to be rendered.
     *
     * \since QGIS 3.34
     */
    enum class TileRefinementProcess
    {
      Replacement, //!< When tile is refined then its children should be used in place of itself.
      Additive,    //!< When tile is refined its content should be used alongside its children simultaneously.
    };
    Q_ENUM( TileRefinementProcess )

    /**
     * Possible availability states for a tile's children.
     *
     * \since QGIS 3.34
     */
    enum class TileChildrenAvailability
    {
      NoChildren,   //!< Tile is known to have no children
      Available,    //!< Tile children are already available
      NeedFetching, //!< Tile has children, but they are not yet available and must be fetched
    };
    Q_ENUM( TileChildrenAvailability )

    /**
     * Flags which control how tiled scene requests behave.
     *
     * \since QGIS 3.34
     */
    enum class TiledSceneRequestFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      NoHierarchyFetch = 1 << 0, //!< Do not allow hierarchy fetching when hierarchy is not currently available. Avoids network requests, but may result in an incomplete tile set. If set, then callers will need to manually perform hierarchy fetches as required.
    };
    Q_ENUM( TiledSceneRequestFlag )

    /**
     * Flags which control how tiled scene requests behave.
     *
     * \since QGIS 3.34
     */
    Q_DECLARE_FLAGS( TiledSceneRequestFlags, TiledSceneRequestFlag )
    Q_FLAG( TiledSceneRequestFlags )

    /**
     * Flags which control how tiled scene 2D renderers behave.
     *
     * \since QGIS 3.34
     */
    enum class TiledSceneRendererFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      RequiresTextures = 1 << 0,  //!< Renderer requires textures
      ForceRasterRender = 1 << 1, //!< Layer should always be rendered as a raster image
      RendersTriangles = 1 << 2,  //!< Renderer can render triangle primitives
      RendersLines = 1 << 3,      //!< Renderer can render line primitives
    };
    Q_ENUM( TiledSceneRendererFlag )

    /**
     * Flags which control how tiled scene 2D renderers behave.
     *
     * \since QGIS 3.34
     */
    Q_DECLARE_FLAGS( TiledSceneRendererFlags, TiledSceneRendererFlag )
    Q_FLAG( TiledSceneRendererFlags )

    /**
     * Resampling algorithm to be used (equivalent to GDAL's enum GDALResampleAlg)
     * \note RA_Max, RA_Min, RA_Median, RA_Q1 and RA_Q3 are available on GDAL >= 2.0 builds only
     * \since QGIS 3.34
     */
    enum class GdalResampleAlgorithm : int
    {
      RA_NearestNeighbour = 0, //!< Nearest neighbour (select on one input pixel)
      RA_Bilinear = 1,         //!< Bilinear (2x2 kernel)
      RA_Cubic = 2,            //!< Cubic Convolution Approximation (4x4 kernel)
      RA_CubicSpline = 3,      //!< Cubic B-Spline Approximation (4x4 kernel)
      RA_Lanczos = 4,          //!< Lanczos windowed sinc interpolation (6x6 kernel)
      RA_Average = 5,          //!< Average (computes the average of all non-NODATA contributing pixels)
      RA_Mode = 6,             //!< Mode (selects the value which appears most often of all the sampled points)
      RA_Max = 8,              //!< Maximum (selects the maximum of all non-NODATA contributing pixels)
      RA_Min = 9,              //!< Minimum (selects the minimum of all non-NODATA contributing pixels)
      RA_Median = 10,          //!< Median (selects the median of all non-NODATA contributing pixels)
      RA_Q1 = 11,              //!< First quartile (selects the first quartile of all non-NODATA contributing pixels)
      RA_Q3 = 12,              //!< Third quartile (selects the third quartile of all non-NODATA contributing pixels)
    };
    Q_ENUM( GdalResampleAlgorithm )

    /**
     * GDAL VSI handler types.
     *
     * \since QGIS 3.40
     */
    enum class VsiHandlerType : int
    {
      Invalid, //!< Invalid type, i.e. not a valid VSI handler
      Archive, //!< File archive type (e.g. vsizip)
      Network, //!< Generic network types (e.g. vsicurl)
      Cloud,   //!< Specific cloud provider types (e.g. vsis3)
      Memory,  //!< In-memory types (e.g. vsimem)
      Other,   //!< All other types
    };
    Q_ENUM( VsiHandlerType )

    // TODO QGIS 5: make All include all values (we can't do this before 4.0, as we need to keep
    // compatibility with code which expects all these statistics to give numeric results)

    /**
     * Statistics to be calculated during a zonal statistics operation.
     *
     * \since QGIS 3.36. Prior to 3.36 this was available as QgsZonalStatistics::Statistic.
     */
    enum class ZonalStatistic : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Count = 1 << 0,         //!< Pixel count
      Sum = 1 << 1,           //!< Sum of pixel values
      Mean = 1 << 2,          //!< Mean of pixel values
      Median = 1 << 3,        //!< Median of pixel values
      StDev = 1 << 4,         //!< Standard deviation of pixel values
      Min = 1 << 5,           //!< Min of pixel values
      Max = 1 << 6,           //!< Max of pixel values
      Range = 1 << 7,         //!< Range of pixel values (max - min)
      Minority = 1 << 8,      //!< Minority of pixel values
      Majority = 1 << 9,      //!< Majority of pixel values
      Variety = 1 << 10,      //!< Variety (count of distinct) pixel values
      Variance = 1 << 11,     //!< Variance of pixel values
      MinimumPoint = 1 << 12, //!< Pixel centroid for minimum pixel value \since QGIS 3.42
      MaximumPoint = 1 << 13, //!< Pixel centroid for maximum pixel value \since QGIS 3.42
      // clang-format off
      All = Count | Sum | Mean | Median | StDev | Max | Min | Range | Minority | Majority | Variety | Variance, //!< All statistics. For QGIS 3.x this includes ONLY numeric statistics, but for 4.0 this will be extended to included non-numeric statistics. Consider using AllNumeric instead.
      // clang-format on
      AllNumeric = Count | Sum | Mean | Median | StDev | Max | Min | Range | Minority | Majority | Variety | Variance, //!< All numeric statistics \since QGIS 3.42
      Default = Count | Sum | Mean,                                                                                    //!< Default statistics
    };
    Q_ENUM( ZonalStatistic )

    /**
     * Statistics to be calculated during a zonal statistics operation.
     *
     * \since QGIS 3.36. Prior to 3.36 this was available as QgsZonalStatistics::Statistic.
     */
    Q_DECLARE_FLAGS( ZonalStatistics, ZonalStatistic ) SIP_MONKEYPATCH_FLAGS_UNNEST( Qgis, ZonalStatistics )
    Q_FLAG( ZonalStatistics )

    /**
     * Zonal statistics result codes.
     *
     * \since QGIS 3.36. Prior to 3.36 this was available as QgsZonalStatistics::Result.
     */
    enum class ZonalStatisticResult : int
    {
      Success = 0, //!< Success
      LayerTypeWrong = 1, //!< Layer is not a polygon layer
      LayerInvalid, //!< Layer is invalid
      RasterInvalid, //!< Raster layer is invalid
      RasterBandInvalid, //!< The raster band does not exist on the raster layer
      FailedToCreateField = 8, //!< Output fields could not be created
      Canceled = 9 //!< Algorithm was canceled
    };
    Q_ENUM( ZonalStatisticResult )

    /**
     * Available aggregates to calculate. Not all aggregates are available for all field
     * types.
     *
     * \since QGIS 3.36. Prior to 3.36 this was available as QgsAggregateCalculator::Aggregate.
     */
    enum class Aggregate SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsAggregateCalculator, Aggregate ) : int
    {
      Count,                  //!< Count
      CountDistinct,          //!< Number of distinct values
      CountMissing,           //!< Number of missing (null) values
      Min,                    //!< Min of values
      Max,                    //!< Max of values
      Sum,                    //!< Sum of values
      Mean,                   //!< Mean of values (numeric fields only)
      Median,                 //!< Median of values (numeric fields only)
      StDev,                  //!< Standard deviation of values (numeric fields only)
      StDevSample,            //!< Sample standard deviation of values (numeric fields only)
      Range,                  //!< Range of values (max - min) (numeric and datetime fields only)
      Minority,               //!< Minority of values
      Majority,               //!< Majority of values
      FirstQuartile,          //!< First quartile (numeric fields only)
      ThirdQuartile,          //!< Third quartile (numeric fields only)
      InterQuartileRange,     //!< Inter quartile range (IQR) (numeric fields only)
      StringMinimumLength,    //!< Minimum length of string (string fields only)
      StringMaximumLength,    //!< Maximum length of string (string fields only)
      StringConcatenate,      //!< Concatenate values with a joining string (string fields only). Specify the delimiter using setDelimiter().
      GeometryCollect,        //!< Create a multipart geometry from aggregated geometries
      ArrayAggregate,         //!< Create an array of values
      StringConcatenateUnique //!< Concatenate unique values with a joining string (string fields only). Specify the delimiter using setDelimiter().
    };
    Q_ENUM( Aggregate )

    /**
     * Available generic statistics.
     *
     * \since QGIS 3.36. Prior to 3.36 this was available as QgsStatisticalSummary::Statistic.
     */
    enum class Statistic SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsStatisticalSummary, Statistic ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Count = 1 << 0,               //!< Count
      CountMissing = 1 << 15,       //!< Number of missing (null) values
      Sum = 1 << 1,                 //!< Sum of values
      Mean = 1 << 2,                //!< Mean of values
      Median = 1 << 3,              //!< Median of values
      StDev = 1 << 4,               //!< Standard deviation of values
      StDevSample = 1 << 5,         //!< Sample standard deviation of values
      Min = 1 << 6,                 //!< Min of values
      Max = 1 << 7,                 //!< Max of values
      Range = 1 << 8,               //!< Range of values (max - min)
      Minority = 1 << 9,            //!< Minority of values
      Majority = 1 << 10,           //!< Majority of values
      Variety = 1 << 11,            //!< Variety (count of distinct) values
      FirstQuartile = 1 << 12,      //!< First quartile
      ThirdQuartile = 1 << 13,      //!< Third quartile
      InterQuartileRange = 1 << 14, //!< Inter quartile range (IQR)
      First = 1 << 16,              //!< First value \since QGIS 3.6
      Last = 1 << 17,               //!< Last value \since QGIS 3.6
      All = Count | CountMissing | Sum | Mean | Median | StDev | Max | Min | Range | Minority | Majority | Variety | FirstQuartile | ThirdQuartile | InterQuartileRange | First | Last //!< All statistics
    };
    Q_ENUM( Statistic )

    /**
     * Statistics to be calculated for generic values.
     *
     * \since QGIS 3.36. Prior to 3.36 this was available as QgsStatisticalSummary::Statistics.
     */
    Q_DECLARE_FLAGS( Statistics, Statistic ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsStatisticalSummary, Statistics )
    Q_FLAG( Statistics )

    /**
     * Available date/time statistics.
     *
     * \since QGIS 3.36. Prior to 3.36 this was available as QgsDateTimeStatisticalSummary::Statistic.
     */
    enum class DateTimeStatistic SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsDateTimeStatisticalSummary, Statistic ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Count = 1,  //!< Count
      CountDistinct = 2,  //!< Number of distinct datetime values
      CountMissing = 4,  //!< Number of missing (null) values
      Min = 8, //!< Minimum (earliest) datetime value
      Max = 16, //!< Maximum (latest) datetime value
      Range = 32, //!< Interval between earliest and latest datetime value
      All = Count | CountDistinct | CountMissing | Min | Max | Range, //!< All statistics
    };
    Q_ENUM( DateTimeStatistic )

    /**
     * Statistics to be calculated for date/time values.
     *
     * \since QGIS 3.36. Prior to 3.36 this was available as QgsDateTimeStatisticalSummary::Statistic.
     */
    Q_DECLARE_FLAGS( DateTimeStatistics, DateTimeStatistic ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsDateTimeStatisticalSummary, Statistics )
    Q_FLAG( DateTimeStatistics )

    /**
     * Available string statistics.
     *
     * \since QGIS 3.36. Prior to 3.36 this was available as QgsStringStatisticalSummary::Statistic.
     */
    enum class StringStatistic SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsStringStatisticalSummary, Statistic ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Count = 1,  //!< Count
      CountDistinct = 2,  //!< Number of distinct string values
      CountMissing = 4,  //!< Number of missing (null) values
      Min = 8, //!< Minimum string value
      Max = 16, //!< Maximum string value
      MinimumLength = 32, //!< Minimum length of string
      MaximumLength = 64, //!< Maximum length of string
      MeanLength = 128, //!< Mean length of strings
      Minority = 256, //!< Minority of strings
      Majority = 512, //!< Majority of strings
      All = Count | CountDistinct | CountMissing | Min | Max | MinimumLength | MaximumLength | MeanLength | Minority | Majority, //!< All statistics
    };
    Q_ENUM( StringStatistic )

    /**
     * Statistics to be calculated for string values.
     *
     * \since QGIS 3.36. Prior to 3.36 this was available as QgsStringStatisticalSummary::Statistic.
     */
    Q_DECLARE_FLAGS( StringStatistics, StringStatistic ) SIP_MONKEYPATCH_FLAGS_UNNEST( QgsStringStatisticalSummary, Statistics )
    Q_FLAG( StringStatistics )

    /**
     * Available raster band statistics.
     *
     * \since QGIS 3.36. Prior to 3.36 this was available as QgsRasterBandStats::Stats.
     */
    enum class RasterBandStatistic SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsRasterBandStats, Stats ) : int SIP_ENUM_BASETYPE( IntFlag )
    {
      NoStatistic = 0, //!< No statistic
      Min = 1, //!< Minimum
      Max = 1 << 1, //!< Maximum
      Range = 1 << 2, //!< Range
      Sum = 1 << 3, //!< Sum
      Mean = 1 << 4, //!< Mean
      StdDev = 1 << 5, //!< Standard deviation
      SumOfSquares = 1 << 6, //!< Sum of squares
      All = Min | Max | Range | Sum | Mean | StdDev | SumOfSquares //!< All available statistics
    };
    Q_ENUM( RasterBandStatistic )

    /**
     * Statistics to be calculated for raster bands.
     *
     * \since QGIS 3.36. Prior to 3.36 this was available as QgsRasterBandStats::Stats.
     */
    Q_DECLARE_FLAGS( RasterBandStatistics, RasterBandStatistic ) SIP_MONKEYPATCH_FLAGS_UNNEST( Qgis, RasterBandStatistics )
    Q_FLAG( RasterBandStatistics )

    /**
     * Interpolation source types.
     *
     * \since QGIS 4.4. Prior to 4.4 this was available as QgsInterpolator::SourceType.
     */
    enum class InterpolationSourceType : int
    {
      Points,  //!< Point source
      StructureLines, //!< Structure lines
      BreakLines, //!< Break lines
    };
    Q_ENUM( InterpolationSourceType )

    /**
     * Source for interpolated values from features.
     *
     * \since QGIS 4.4. Prior to 4.4 this was available as QgsInterpolator::ValueSource.
     */
    enum class InterpolationValueSource : int
    {
      Attribute, //!< Take value from feature's attribute
      Z,         //!< Use feature's geometry Z values for interpolation
      M,         //!< Use feature's geometry M values for interpolation
    };
    Q_ENUM( InterpolationValueSource )

    /**
     * OGC SensorThings API versions.
     *
     * \since QGIS 4.2
     */
    enum class SensorThingsVersion : int
    {
      Version1_1, //!< 1.1
      Version2_0, //!< 2.0
    };
    Q_ENUM( SensorThingsVersion );

    /**
     * OGC SensorThings extensions.
     *
     * \since QGIS 4.2
     */
    enum class SensorThingsExtension : int SIP_ENUM_BASETYPE( IntFlag )
    {
      MultiDatastream = 1 << 0,                          //!< MultiDatastream extension
      SensingExtensionObservationsMeasurements = 1 << 1, //!< Sensing Extension (Observations & Measurements)
      SensingExtensionSampling = 1 << 2,                 //!< Sensing Extension (Sampling)
      SensingExtensionRelations = 1 << 3,                //!< Sensing Extension (Relations)
    };
    Q_ENUM( SensorThingsExtension );

    /**
     * OGC SensorThings extensions.
     *
     * \since QGIS 4.2
     */
    Q_DECLARE_FLAGS( SensorThingsExtensions, SensorThingsExtension )
    Q_FLAG( SensorThingsExtensions )

    /**
     * OGC SensorThings API entity types.
     *
     * \since QGIS 3.36
     */
    enum class SensorThingsEntity : int
    {
      Invalid, //!< An invalid/unknown entity
      Thing, //!< A Thing is an object of the physical world (physical things) or the information world (virtual things) that is capable of being identified and integrated into communication networks
      Location,           //!< A Location entity locates the Thing or the Things it associated with. A Thing’s Location entity is defined as the last known location of the Thing
      HistoricalLocation, //!< A Thing’s HistoricalLocation entity set provides the times of the current (i.e., last known) and previous locations of the Thing
      Datastream,         //!< A Datastream groups a collection of Observations measuring the same ObservedProperty and produced by the same Sensor
      Sensor,             //!< A Sensor is an instrument that observes a property or phenomenon with the goal of producing an estimate of the value of the property
      ObservedProperty,   //!< An ObservedProperty specifies the phenomenon of an Observation
      Observation,        //!< An Observation is the act of measuring or otherwise determining the value of a property
      FeatureOfInterest, //!< In the context of the Internet of Things, many Observations’ FeatureOfInterest can be the Location of the Thing. For example, the FeatureOfInterest of a wifi-connect thermostat can be the Location of the thermostat (i.e., the living room where the thermostat is located in). In the case of remote sensing, the FeatureOfInterest can be the geographical area or volume that is being sensed
      MultiDatastream, //!< A MultiDatastream groups a collection of Observations and the Observations in a MultiDatastream have a complex result type. Implemented in the SensorThings version 1.1 "MultiDatastream extension". \since QGIS 3.38
      // version 2.0
      Feature, //!< A Feature is an abstraction of real-world phenomena. It acts as an independent entity that can represent the proximate feature (e.g., a physical sample) or the ultimate real-world object being observed, replacing the v1.1 FeatureOfInterest. \since QGIS 4.2
      FeatureType, //!< A FeatureType provides the classification and schema definition for a Feature, describing the common properties and structure expected for a specific category of Features. \since QGIS 4.2
      Deployment, //!< A Deployment is the association of a Sensor to a Thing that hosts this Sensor, and to the Datastreams that contain the Observations produced by the Sensor while it is/was hosted on this Thing. Implemented in the "Sensing Extension (Observations & Measurements)". \since QGIS 4.2
      ObservingProcedure, //!< An Observing Procedure. Implemented in the "Sensing Extension (Observations & Measurements)". \since QGIS 4.2
      Sampling, //!< The Sampling is the act of taking one or more Samples. The Sampling takes Samples from a SampledFeature. The Sampling is executed by a Sampler, following a SamplingProcedure. The Sampling can be associated with a Thing. Implemented in the "Sampling Extension". \since QGIS 4.2
      SamplingProcedure, //!< The SamplingProcedure describes the method, or procedure, that the Sampler uses to create Samples. A Sampler must implement at least one SamplingProcedure, but can implement many. A Sample is created using one SamplingProcedure, though this SamplingProcedure may not be known. Implemented in the "Sampling Extension". \since QGIS 4.2
      Sampler, //!< The Sampler describes the machine, device, human or other entity that executed the sampling procedure to produce a sample. Implemented in the "Sampling Extension". \since QGIS 4.2
      PreparationStep, //!< When applying a PreparationProcdedure to a Sample, the process is recorded in individual PreparationSteps. For a simple, short PreparationProcedure, a single PreparationStep can be sufficient to record the fact that the preparation procedure was applied to the Sample, and the time at which the procedure was applied. For a complex procedure, that takes a long time, many PreparationSteps may be recorded. Implemented in the "Sampling Extension". \since QGIS 4.2
      PreparationProcedure, //!< After a sample is taken, a preparation procedure can be applied to it. The difference with the sampling procedure is that the preparation procedure does not result in one or more new samples, but that an existing sample is modified. The PreparationProcedure stores the generic procedure that can be applied to many samples. Implemented in the "Sampling Extension". \since QGIS 4.2
      ThingRelation, //!< A ThingRelation Entity relates a source Thing to a target Thing, or to an external resource, using a RelationRole. Implemented in the "Relations Extension". \since QGIS 4.2
      RelationRole,  //!< The RelationRole Entity holds a name and definition for both directions of the relation. Implemented in the "Relations Extension". \since QGIS 4.2
      FeatureRelation, //!< A FeatureRelation Entity relates a source Feature to a target Feature, or to an external resource, using a RelationRole. Implemented in the "Relations Extension". \since QGIS 4.2
      DatastreamRelation, //!< A DatastreamRelation Entity relates a source Datastream to a target Datastream, or to an external resource, using a RelationRole. Implemented in the "Relations Extension". \since QGIS 4.2
      ObservationRelation, //!< A ObservationRelation Entity relates a source Observation to a target Observation, or to an external resource, using a RelationRole. Implemented in the "Relations Extension". \since QGIS 4.2
    };
    Q_ENUM( SensorThingsEntity )

    /**
     * Color model types
     *
     * \since QGIS 3.40
     */
    enum class ColorModel : int
    {
      Rgb,  //!< RGB color model
      Cmyk, //!< CMYK color model
    };
    Q_ENUM( ColorModel )

    /**
     * Documentation API
     *
     * \since QGIS 3.42
     */
    enum class DocumentationApi : int
    {
      PyQgis,       //!< PyQgis API documentation
      PyQgisSearch, //!< Search in PyQgis API documentation
      CppQgis,      //!< C++ QGIS API documentation
      Qt,           //!< Qt API documentation
    };
    Q_ENUM( DocumentationApi )

    /**
     * Documentation API browser
     *
     * \since QGIS 3.42
     */
    enum class DocumentationBrowser : int
    {
      DeveloperToolsPanel, //!< Embedded webview in the DevTools panel
      SystemWebBrowser,    //!< Default system web browser
    };
    Q_ENUM( DocumentationBrowser )

    /**
     * Action to be performed by the mouse handles
     *
     * \since QGIS 3.42
     */
    enum class MouseHandlesAction : int
    {
      MoveItem,          //!< Move item
      ResizeUp,          //!< Resize up (Top handle)
      ResizeDown,        //!< Resize down (Bottom handle)
      ResizeLeft,        //!< Resize left (Left handle)
      ResizeRight,       //!< Resize right (Right handle)
      ResizeLeftUp,      //!< Resize left up (Top left handle)
      ResizeRightUp,     //!< Resize right up (Top right handle)
      ResizeLeftDown,    //!< Resize left down (Bottom left handle)
      ResizeRightDown,   //!< Resize right down (Bottom right handle)
      RotateTopLeft,     //!< Rotate from top left handle. \since QGIS 4.0
      RotateTopRight,    //!< Rotate from top right handle. \since QGIS 4.0
      RotateBottomLeft,  //!< Rotate from bottom left handle. \since QGIS 4.0
      RotateBottomRight, //!< Rotate right bottom right handle. \since QGIS 4.0
      SelectItem,        //!< Select item
      NoAction           //!< No action
    };
    Q_ENUM( MouseHandlesAction )

    /**
     * Describes the limits used to compute mesh ranges (min/max values).
     * \since QGIS 3.42
     */
    enum class MeshRangeLimit : int
    {
      NotSet,         //!< User defined
      MinimumMaximum, //!< Real min-max values
    };
    Q_ENUM( MeshRangeLimit )

    /**
     * Describes the extent used to compute mesh ranges (min/max values).
     *
     * \since QGIS 3.42
     */
    enum class MeshRangeExtent : int
    {
      WholeMesh,     //!< Whole mesh is used to compute statistics
      FixedCanvas,   //!< Current extent of the canvas (at the time of computation) is used to compute statistics
      UpdatedCanvas, //!< Constantly updated extent of the canvas is used to compute statistics
    };
    Q_ENUM( MeshRangeExtent )

    /**
     * The access type of the data, local is for local files and remote for remote files (over HTTP).
     * \see QgsPointCloudIndex
     *
     * \since QGIS 3.42
     */
    enum class PointCloudAccessType : int
    {
      Local, //!< Local means the source is a local file on the machine
      Remote //!< Remote means it's loaded through a protocol like HTTP
    };
    Q_ENUM( PointCloudAccessType )

    /**
     * Point cloud zoom out options
     * \since QGIS 3.42
     */
    enum class PointCloudZoomOutRenderBehavior : int
    {
      RenderExtents,           //!< Render only point cloud extents when zoomed out
      RenderOverview,          //!< Render overview point cloud when zoomed out
      RenderOverviewAndExtents //!< Render point cloud extents over overview point cloud
    };
    Q_ENUM( PointCloudZoomOutRenderBehavior )

    /**
     * brief Method used to calculate the number of segments for circle approximation
     * \since QGIS 3.44
     */
    enum class SegmentCalculationMethod : int
    {
      Standard = 0,   //!< Standard sagitta-based calculation
      Adaptive,       //!< Adaptive calculation based on radius size
      AreaError,      //!< Calculation based on area error
      ConstantDensity //!< Simple calculation with constant segment density
    };
    Q_ENUM( SegmentCalculationMethod )

    /**
    * Available types of stac objects
    * \since QGIS 3.44
    */
    enum class StacObjectType : int
    {
      Unknown,    //!< Type is not known
      Catalog,    //!< STAC catalog
      Collection, //!< STAC collection
      Item,       //!< STAC item
    };
    Q_ENUM( StacObjectType )

    /**
     * Capabilities of a raster layer processing parameter.
     * \since QGIS 4.0
     */
    enum class RasterProcessingParameterCapability : int SIP_ENUM_BASETYPE( IntFlag )
    {
      WmsScale = 1 << 0, //!< The parameter supports a reference scale for WMS source layers
      WmsDpi = 1 << 1,   //!< The parameter supports a server resolution for WMS source layers
    };
    Q_ENUM( RasterProcessingParameterCapability )

    /**
     * Raster layer processing parameter capabilities.
     * \since QGIS 4.0
     */
    Q_DECLARE_FLAGS( RasterProcessingParameterCapabilities, RasterProcessingParameterCapability )
    Q_FLAG( RasterProcessingParameterCapabilities )

    /**
     * Dev tools node custom data roles.
     * \since QGIS 4.0
     */
    enum class DevToolsNodeRole
    {
      Status = Qt::UserRole + 1, //!< Request status role
      Id,                        //!< Request ID role
      ElapsedTime,               //!< Elapsed time
      MaximumTime,               //!< Maximum encountered elapsed time
      Sort,                      //!< Sort order role
    };
    Q_ENUM( DevToolsNodeRole )

    /**
     * Extrusion face types for the QgsTessellator.
     *
     * \since QGIS 4.0
     */
    enum class ExtrusionFace : int SIP_ENUM_BASETYPE( IntFlag )
    {
      NoFace = 0,
      Walls = 1 << 0,
      Roof = 1 << 1,
      Floor = 1 << 2
    };
    Q_ENUM( ExtrusionFace )

    /**
    * Tessellator extrusion face types.
    * \since QGIS 4.0
    */
    Q_DECLARE_FLAGS( ExtrusionFaces, ExtrusionFace )
    Q_FLAG( ExtrusionFaces )

    /**
     * Triangulation algorithms.
     * \since QGIS 4.0
     */
    enum class TriangulationAlgorithm : int SIP_ENUM_BASETYPE( IntFlag )
    {
      ConstrainedDelaunay = 0,
      Earcut = 1 << 0
    };
    Q_ENUM( TriangulationAlgorithm )

    /**
     * Request mode of groups in a WMS context.
     *
     * When a group is opaque, WMS treats it as a single opaque layer instead
     * of a collection of individual layers.
     * Its child layers are hidden from GetCapabilities requests.
     * Any direct requests (like GetMap or GetFeatureInfo etc.) for a child layer will result in an error.
     * Child layers are rendered whenever a request is made for the group itself.
     *
     * \since QGIS 4.2
    */
    enum class WmsGroupRequestMode : int
    {
      Normal, //!< Group and children can be requested
      Opaque, //!< Group can be requested, children cannot (appears like a single layer)
    };
    Q_ENUM( WmsGroupRequestMode )

    /**
     * Dockable widget initial states.
     *
     * \since QGIS 4.2
     */
    enum class DockableWidgetInitialState : int
    {
      RestorePreviousState, //!< Restore the previous state of this dock
      ForceDocked,          //!< Force the widget to be docked
      ForceDialog,          //!< Force the widget to be shown in a dialog
    };
    Q_ENUM( DockableWidgetInitialState )

    /**
     * Merge strategies for coverage cleaning operations.
     *
     * \since QGIS 4.4
     */
    enum class CoverageCleanOverlapMergeStrategy : int
    {
      LongestBorder = 0, //!< Polygon with longest common border is selected to merge overlapping polygons into
      MaximumArea = 1,   //!< Polygon with largest area is selected to merge overlapping polygons into
      MinimumArea = 2,   //!< Polygon with minimum area is selected to merge overlapping polygons into
      MinimumIndex = 3,  //!< Polygon with smallest input index is selected to merge overlapping polygons into
    };
    Q_ENUM( CoverageCleanOverlapMergeStrategy )

    /**
     * PDF rendering flags.
     *
     * \since QGIS 4.4
     */
    enum class PdfRenderFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      RenderTextAsText = 1 << 0, //!< Render text items as text objects, not painter paths
    };
    Q_ENUM( PdfRenderFlag )

    /**
     * PDF rendering flags.
     *
     * \since QGIS 4.4
     */
    Q_DECLARE_FLAGS( PdfRenderFlags, PdfRenderFlag )
    Q_FLAG( PdfRenderFlags )


    /**
     * QGIS Server WMS Dimension default display types
     *
     * \note Prior to QGIS 4.4 this was available as QgsServerWmsDimensionProperties::WmsDimensionInfo::DefaultDisplay
     *
     * \since QGIS 4.4
     */
    enum class WmsDimensionDefaultDisplay : int
    {
      AllValues = 0,      //!< Display all values of the dimension
      MinValue = 1,       //!< Display minimum value of the dimension
      MaxValue = 2,       //!< Display maximum value of the dimension
      ReferenceValue = 3, //!< Display a reference value
    };
    Q_ENUM( WmsDimensionDefaultDisplay )

    /**
     * QGIS Server WMS time dimension resolution type
     *
     * \since QGIS 4.6
     */
    enum class WmsDimensionResolutionType : int
    {
      Disabled = 0,    //!< A resolution is not provided for the dataset
      Yearly = 1,      //!< Data available every year
      Monthly = 2,     //!< Data available every month
      Weekly = 3,      //!< Data available every week
      Daily = 4,       //!< Data available every day
      Hourly = 5,      //!< Data available every hour
      EveryMinute = 6, //!< Data available every minute
      EverySecond = 7, //!< Data available every second
      Custom = 8,      //!< A custom resolution needs to be provided, since the standard ones don't match
    };
    Q_ENUM( WmsDimensionResolutionType )

    /**
     * Rubber band icon type.
     *
     * \since QGIS 4.4. Prior to QGIS 4.4 this was available as QgsRubberBand::IconType
     */
    enum class RubberBandIconType : int
    {
      NoIcon,        //!< No icon is used
      CrossPlus,     //!< A cross is used to highlight points (+)
      CrossX,        //!< A cross is used to highlight points (x)
      Box,           //!< A box is used to highlight points (□)
      Circle,        //!< A circle is used to highlight points (○)
      BoxFilled,     //!< A filled box is used to highlight points (■)
      Diamond,       //!< A diamond is used to highlight points (◇)
      DiamondFilled, //!< A filled diamond is used to highlight points (◆)
      SVG            //!< An SVG image is used to highlight points
    };
    Q_ENUM( RubberBandIconType )

    /**
     * Rubber band components.
     *
     * \since QGIS 4.4
     */
    enum class RubberBandComponent : int SIP_ENUM_BASETYPE( IntFlag )
    {
      Symbol = 1 << 0,       //!< Base symbol component
      PreviewItems = 1 << 1, //!< Preview overlayer items
    };
    Q_ENUM( RubberBandComponent )

    /**
     * Rubber band components.
     *
     * \since QGIS 4.4
     */
    Q_DECLARE_FLAGS( RubberBandComponents, RubberBandComponent )
    Q_FLAG( RubberBandComponents )

    /**
     * Icon types for icons shown in the user interface.
     *
     * \since QGIS 4.4
     */
    enum class UserInterfaceIconType : int
    {
      MainWindowToolbar, //!< Main window toolbar icons
      DockedToolbar,     //!< Toolbars for docked windows
    };
    Q_ENUM( UserInterfaceIconType )

    /**
     * Algorithm to transform vector magnitude to length of arrow on the device in pixels.
     *
     * \note Prior to QGIS 4.4 this was available as QgsMeshRendererVectorArrowSettings::ArrowScalingMethod.
     *
     * \since QGIS 4.4
     */
    enum class VectorFieldArrowScalingMethod SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsMeshRendererVectorArrowSettings, ArrowScalingMethod ) : int
    {
      MinMax = 0, //!< Scale vector magnitude linearly to fit in range of vectorFilterMin() and vectorFilterMax()
      Scaled,     //!< Scale vector magnitude by factor scaleFactor()
      Fixed       //!< Use fixed length fixedShaftLength() regardless of vector's magnitude
    };
    Q_ENUM( VectorFieldArrowScalingMethod )

    /**
     * Defines the symbology of vector field rendering.
     *
     * \note Prior to QGIS 4.4 this was available as QgsMeshRendererVectorSettings::Symbology.
     *
     * \since QGIS 4.4
     */
    enum class VectorFieldSymbology SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsMeshRendererVectorSettings, Symbology ) : int
    {
      Arrows = 0,  //!< Displaying vector dataset with arrows
      Streamlines, //!< Displaying vector dataset with streamlines
      Traces,      //!< Displaying vector dataset with particle traces
      WindBarbs    //!< Displaying vector dataset with wind barbs
    };
    Q_ENUM( VectorFieldSymbology )

    /**
     * Method used to define start points that are used to draw streamlines.
     *
     * \note Prior to QGIS 4.4 this was available as QgsMeshRendererVectorStreamlineSettings::SeedingStartPointsMethod.
     *
     * \since QGIS 4.4
     */
    enum class VectorFieldSeedingMethod SIP_MONKEYPATCH_SCOPEENUM_UNNEST( QgsMeshRendererVectorStreamlineSettings, SeedingStartPointsMethod ) : int
    {
      Gridded SIP_MONKEYPATCH_COMPAT_NAME( MeshGridded ) = 0, //!< Seeds start points on data grid or user regular grid
      Random                                                  //!< Seeds start points randomly
    };
    Q_ENUM( VectorFieldSeedingMethod )

    /**
     * Defines how a raster vector field renderer reads the vectors from the raster bands.
     *
     * \since QGIS 4.4
     */
    enum class RasterVectorFieldSourceMode : int
    {
      CartesianComponents = 0, //!< Two bands holding the x and y components of the vectors
      EncodedDirection,        //!< A single band holding integer coded compass directions, see Qgis::RasterDirectionEncoding
    };
    Q_ENUM( RasterVectorFieldSourceMode )

    /**
     * Schemes used to encode a compass direction as an integer raster value.
     *
     * These are the conventions of the D8 flow direction rasters produced by different software
     *
     * \since QGIS 4.4
     */
    enum class RasterDirectionEncoding : int
    {
      Esri = 0, //!< Esri: 1=E, 2=SE, 4=S, 8=SW, 16=W, 32=NW, 64=N, 128=NE
      Grass,    //!< GRASS: 1=NE, 2=N, 3=NW, 4=W, 5=SW, 6=S, 7=SE, 8=E
      Saga,     //!< SAGA: 0=N, 1=NE, 2=E, 3=SE, 4=S, 5=SW, 6=W, 7=NW
      PcRaster, //!< PCRaster: 1=SW, 2=S, 3=SE, 4=W, 6=E, 7=NW, 8=N, 9=NE
    };
    Q_ENUM( RasterDirectionEncoding )

    /**
     * Mathematical methods to use for solving linear matrix equations.
     *
     * \since QGIS 4.4
     */
    enum class LinearMatrixMethod : int
    {
      Lu = 0,               //!< Fast lower-upper (LU) decomposition (fails on singular/collinear matrices)
      Svd = 1,              //!< Singular Value Decomposition (handles collinearity and rank deficiency)
      LuWithSvdFallback = 2 //!< Try LU first; fallback to SVD on singularity
    };
    Q_ENUM( LinearMatrixMethod )

    /**
     * Defines how rows in attribute tables should be filtered.
     *
     * \note Prior to QGIS 4.4 this was available as QgsAttributeTableFilterModel::FilterMode.
     *
     * \since QGIS 4.4
     */
    enum class AttributeTableFilterMode : int
    {
      ShowAll,          //!< Show all features
      ShowSelected,     //!< Show only selected features
      ShowVisible,      //!< Show only visible features (depends on the map canvas)
      ShowFilteredList, //!< Show only features whose IDs are on the filter list
      ShowEdited,       //!< Show only features which have unsaved changes
      ShowInvalid,      //!< Show only features not respecting constraints \since QGIS 3.30
    };
    Q_ENUM( AttributeTableFilterMode )

    /**
     * Point cloud output formats allowed for a point cloud destination.
     *
     * \since QGIS 4.4
     */
    enum class PointCloudOutputsTypes : int
    {
      All,     //!< All point cloud formats supported by the processing provider
      OnlyVPC, //!< Only virtual point cloud formats (VPC and VPZ)
    };
    Q_ENUM( PointCloudOutputsTypes )

    /**
     * Style save format
     *
     * \since QGIS 4.4
     */
    enum class SaveStyleFormat : int SIP_ENUM_BASETYPE( IntFlag )
    {
      QML = 1 << 0, //!< QML style format
      SLD = 1 << 1, //!< SLD style format
    };
    Q_ENUM( SaveStyleFormat )
    Q_DECLARE_FLAGS( SaveStyleFormats, SaveStyleFormat )
    Q_FLAG( SaveStyleFormats )

    /**
     * Network edge directions.
     *
     * Edges can be one-way with direct flow (one can move only from the start
     * point to the end point), one-way with reversed flow (one can move only
     * from the end point to the start point) and bidirectional or two-way
     * (one can move in any direction).
     *
     * \note Prior to QGIS 4.6 this was available as QgsVectorLayerDirector::Direction.
     *
     * \since QGIS 4.6
     */
    enum class NetworkEdgeDirection
    {
      Forward,  //!< One-way forward
      Backward, //!< One-way reversed
      Both,     //!< Two-way
    };
    Q_ENUM( NetworkEdgeDirection )

    /**
     * Graph director flags.
     *
     * \since QGIS 4.6
     */
    enum class GraphDirectorFlag : int SIP_ENUM_BASETYPE( IntFlag )
    {
      UseSegmentsAsEdges = 1 << 0, //!< Incoming geometries are split to separate two-vertex line segments before being added to the graph. \deprecated QGIS 4.6. Will be removed in QGIS 5.0, the caller should manually convert geometries to line segments if this behavior is desired.
    };
    Q_ENUM( GraphDirectorFlag )

    /**
     * Graph director flags.
     *
     * \since QGIS 4.6
     */
    Q_DECLARE_FLAGS( GraphDirectorFlags, GraphDirectorFlag )
    Q_FLAG( GraphDirectorFlags )

    /**
     * Identify search radius in mm
     */
    static const double DEFAULT_SEARCH_RADIUS_MM;

    //! Default threshold between map coordinates and device coordinates for map2pixel simplification
    static const float DEFAULT_MAPTOPIXEL_THRESHOLD;

    /**
     * Default highlight color.  The transparency is expected to only be applied to polygon
     * fill. Lines and outlines are rendered opaque.
     *
     */
    static const QColor DEFAULT_HIGHLIGHT_COLOR;

    /**
     * Default highlight buffer in mm.
     */
    static const double DEFAULT_HIGHLIGHT_BUFFER_MM;

    /**
     * Default highlight line/stroke minimum width in mm.
     */
    static const double DEFAULT_HIGHLIGHT_MIN_WIDTH_MM;

    /**
     * Fudge factor used to compare two scales. The code is often going from scale to scale
     *  denominator. So it looses precision and, when a limit is inclusive, can lead to errors.
     *  To avoid that, use this factor instead of using <= or >=.
     *
     * \deprecated QGIS 3.40. No longer used by QGIS and will be removed in QGIS 5.0.
     */
    Q_DECL_DEPRECATED static const double SCALE_PRECISION;

    /**
     * Default Z coordinate value.
     * This value have to be assigned to the Z coordinate for the vertex.
     */
    static const double DEFAULT_Z_COORDINATE;

    /**
     * Default M coordinate value.
     * This value have to be assigned to the M coordinate for the vertex.
     * \since QGIS 3.20
     */
    static const double DEFAULT_M_COORDINATE;

    /**
     * UI scaling factor. This should be applied to all widget sizes obtained from font metrics,
     * to account for differences in the default font sizes across different platforms.
     */
    static const double UI_SCALE_FACTOR;

    /**
     * Default snapping distance tolerance.
     */
    static const double DEFAULT_SNAP_TOLERANCE;

    /**
     * Default snapping distance units.
     */
    static const Qgis::MapToolUnit DEFAULT_SNAP_UNITS;

    /**
     * Minimum ID number for a user-defined projection.
    */
    static const int USER_CRS_START_ID;

    //! The default size (in millimeters) for point marker symbols
    static const double DEFAULT_POINT_SIZE;

    //! The default width (in millimeters) for line symbols
    static const double DEFAULT_LINE_WIDTH;

    //! Default snapping tolerance for segments
    static const double DEFAULT_SEGMENT_EPSILON;

    //! Delay between the scheduling of 2 preview jobs
    SIP_SKIP static const int PREVIEW_JOB_DELAY_MS;

    //! Maximum rendering time for a layer of a preview job
    SIP_SKIP static const int MAXIMUM_LAYER_PREVIEW_TIME_MS;

    /**
     * A string with default project scales.
     *
     * \since QGIS 3.12
     */
    static QString defaultProjectScales();

    /**
     * GEOS version number linked
     *
     * \since QGIS 3.20
     */
    static int geosVersionInt();

    /**
     * GEOS Major version number linked
     *
     * \since QGIS 3.20
     */
    static int geosVersionMajor();

    /**
     * GEOS Minor version number linked
     *
     * \since QGIS 3.20
     */
    static int geosVersionMinor();

    /**
     * GEOS Patch version number linked
     *
     * \since QGIS 3.20
     */
    static int geosVersionPatch();

    /**
     * GEOS string version linked
     *
     * \since QGIS 3.20
     */
    static QString geosVersion();

    /**
     * Returns TRUE if the QGIS build contains SFCGAL.
     *
     * \since QGIS 4.0
     */
    static bool hasSfcgal();

    /**
     * Returns the version of the SFCGAL library if QGIS is built with SFCGAL. Else throws an exception.
     *
     * \throws QgsNotSupportedException on QGIS builds based without SFCGAL.
     * \since QGIS 4.0
     */
    static int sfcgalVersionInt();

    /**
     * Returns TRUE if the QGIS build contains GeographicLib.
     *
     * \since QGIS 4.0
     */
    static bool hasGeographicLib();

    /**
     * Returns the version of the GeographicLib library if QGIS is built with GeographicLib support.
     *
     * \throws QgsNotSupportedException on QGIS builds based without GeographicLib.
     * \since QGIS 4.0
     */
    static int geographicLibVersion();

    /**
     * Returns FALSE.
     *
     * \deprecated QGIS 4.0. WebKit-Support was removed.
     */
    Q_DECL_DEPRECATED static bool hasQtWebkit();

    /**
     * Constant that holds the string representation for "No ellipse/No CRS".
     *
     * \since QGIS 3.44
     */
    static QString geoNone() { return u"NONE"_s; }

    /**
     * Geographic coordinate system auth:id string for a default geographic CRS (EPSG:4326).
     *
     * \since QGIS 3.44
     */
    static QString geographicCrsAuthId() { return u"EPSG:4326"_s; }

    /**
    * WKT string that represents a geographic coord system
    * \deprecated QGIS 3.44. Will be removed in QGIS 5.0.
    */
    Q_DECL_DEPRECATED static QString geoWkt()
    {
      return QStringLiteral(
        R"""(GEOGCRS["WGS 84",DATUM["World Geodetic System 1984",ELLIPSOID["WGS 84",6378137,298.257223563,LENGTHUNIT["metre",1]]],PRIMEM["Greenwich",0,ANGLEUNIT["degree",0.0174532925199433]],CS[ellipsoidal,2],AXIS["geodetic latitude (Lat)",north,ORDER[1],ANGLEUNIT["degree",0.0174532925199433]],AXIS["geodetic longitude (Lon)",east,ORDER[2],ANGLEUNIT["degree",0.0174532925199433]],USAGE[SCOPE["unknown"],AREA["World"],BBOX[-90,-180,90,180]],ID["EPSG",4326]] )"""
      );
    }

    /**
     * PROJ4 string that represents a geographic coord system.
     * \deprecated QGIS 3.44. Will be removed in QGIS 5.0.
     */
    Q_DECL_DEPRECATED static QString geoProj4() { return u"+proj=longlat +datum=WGS84 +no_defs"_s; }
};

QHASH_FOR_CLASS_ENUM( Qgis::CaptureTechnique )
QHASH_FOR_CLASS_ENUM( Qgis::RasterAttributeTableFieldUsage )

Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::NetworkRequestFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::AnnotationItemFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::AnnotationItemGuiFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::AuthConfigurationStorageCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::BabelCommandFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::BabelFormatCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::BrowserItemCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::BrowserItemFilterFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::CoordinateTransformationFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::DatabaseProviderConnectionCapabilities2 )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::DatabaseProviderTableImportCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::DataProviderFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::FileOperationFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::GeometryValidityFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::GpsInformationComponents )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::HistoryProviderBackends )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::LabelingFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::LabelLinePlacementFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::LabelPolygonPlacementFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::LayerTreeFilterFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::LegendJsonRenderFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::MapLayerActionFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::MapLayerActionTargets )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::MapLayerProperties )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::MapLayerRendererFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::LoadStyleFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::MapSettingsFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::MarkerLinePlacements )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::PlotToolFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::VerticalAxisInversionFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::ProfileGeneratorFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::ProjectCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::ProjectReadFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::RasterRendererFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::RasterRendererCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::RasterTemporalCapabilityFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::RelationshipCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::RenderContextFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::ScriptLanguageCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::SelectionFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::SettingsTreeNodeOptions )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::SnappingTypes )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::SqlLayerDefinitionCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::UriCleaningFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::SublayerFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::SublayerQueryFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::FeatureRendererFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::SymbolFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::SymbolLayerFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::SymbolLayerUserFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::SymbolPreviewFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::SymbolRenderHints )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::PaintEffectFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::TextComponents )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::TextRendererFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::TiledSceneProviderCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::TiledSceneRendererFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::FieldConfigurationFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::LayerFilters )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::TiledSceneRequestFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::VectorDataProviderAttributeEditCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::VectorFileWriterCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::VectorLayerTypeFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::VectorTileProviderCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::VectorTileProviderFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::GeosCreationFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::FeatureRequestFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::ProcessingFeatureSourceDefinitionFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::ZonalStatistics )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::Statistics )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::DateTimeStatistics )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::StringStatistics )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::RasterBandStatistics )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::RasterInterfaceCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::RasterProviderCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::RasterProcessingParameterCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::ProcessingProviderFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::ProcessingAlgorithmFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::ProcessingAlgorithmDocumentationFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::ProcessingFeatureSourceFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::ProcessingParameterTypeFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::ProcessingParameterFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::DataItemProviderCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::VectorRenderingSimplificationFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::DataProviderReadFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::VectorProviderCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::MapCanvasFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::LayoutRenderFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::MapLayerLegendFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::CurvedTextFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::ExtrusionFaces )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::MapGridFrameSideFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::SymbolConverterCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::ArcGisRestServiceCapabilities )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::InstancedMaterialFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::Map3DDebugFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::SensorThingsExtensions )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::PdfRenderFlags )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::RubberBandComponents )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::ScaleBarUnitLabelPlacements )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::SaveStyleFormats )
Q_DECLARE_OPERATORS_FOR_FLAGS( Qgis::GraphDirectorFlags )
Q_DECLARE_METATYPE( Qgis::LayoutRenderFlags )
Q_DECLARE_METATYPE( QTimeZone )

// hack to workaround warnings when casting void pointers
// retrieved from QLibrary::resolve to function pointers.
// It's assumed that this works on all systems supporting
// QLibrary
#define cast_to_fptr( f ) f


/**
 * \ingroup core
 * \brief RAII signal blocking class. Used for temporarily blocking signals from a QObject
 * for the lifetime of QgsSignalBlocker object.
 * \see whileBlocking()
 * \note not available in Python bindings
 */
// based on Boojum's code from http://stackoverflow.com/questions/3556687/prevent-firing-signals-in-qt
template<class Object> class QgsSignalBlocker SIP_SKIP SIP_SKIP // clazy:exclude=rule-of-three
{
  public:
    /**
     * Constructor for QgsSignalBlocker
     * \param object QObject to block signals from
     */
    explicit QgsSignalBlocker( Object *object )
      : mObject( object )
      , mPreviousState( object->blockSignals( true ) )
    {}

    ~QgsSignalBlocker() { mObject->blockSignals( mPreviousState ); }

    //! Returns pointer to blocked QObject
    Object *operator->() { return mObject; }

  private:
    Object *mObject = nullptr;
    bool mPreviousState;
};

/**
 * Temporarily blocks signals from a QObject while calling a single method from the object.
 *
 * Usage:
 *   whileBlocking( checkBox )->setChecked( true );
 *   whileBlocking( spinBox )->setValue( 50 );
 *
 * No signals will be emitted when calling these methods.
 *
 * \see QgsSignalBlocker
 * \note not available in Python bindings
 */
// based on Boojum's code from http://stackoverflow.com/questions/3556687/prevent-firing-signals-in-qt
template<class Object> inline QgsSignalBlocker<Object> whileBlocking( Object *object ) SIP_SKIP SIP_SKIP
{
  return QgsSignalBlocker<Object>( object );
}

//! Hash for QVariant
CORE_EXPORT size_t qHash( const QVariant &variant );

/**
 * Returns a string representation of a double
 * \param a double value
 * \param precision number of decimal places to retain
 */
inline QString qgsDoubleToString( double a, int precision = 17 )
{
  QString str;
  if ( precision )
  {
    if ( precision < 0 )
    {
      const double roundFactor = std::pow( 10, -precision );
      str = QString::number( static_cast< long long >( std::round( a / roundFactor ) * roundFactor ) );
    }
    else
    {
      str = QString::number( a, 'f', precision );
      if ( str.contains( '.'_L1 ) )
      {
        // remove ending 0s
        int idx = str.length() - 1;
        while ( str.at( idx ) == '0' && idx > 1 )
        {
          idx--;
        }
        if ( idx < str.length() - 1 )
          str.truncate( str.at( idx ) == '.' ? idx : idx + 1 );
      }
    }
  }
  else
  {
    str = QString::number( a, 'f', precision );
  }
  // avoid printing -0
  // see https://bugreports.qt.io/browse/QTBUG-71439
  if ( str == "-0"_L1 )
  {
    return "0"_L1;
  }
  return str;
}

/**
 * Compare two doubles, treating nan values as equal
 * \param a first double
 * \param b second double
 * \since QGIS 3.20
 */
inline bool qgsNanCompatibleEquals( double a, double b )
{
  if ( a == b )
    return true;

  if ( std::isnan( a ) && std::isnan( b ) ) [[unlikely]]
    return true;

  return false;
}

#ifndef SIP_RUN

/**
 * Compare two numbers of type T (but allow some difference)
 * \param a first number
 * \param b second number
 * \param epsilon maximum difference allowable between numbers
 * \since QGIS 3.36
 */
template<typename T> inline bool qgsNumberNear( T a, T b, T epsilon = std::numeric_limits<T>::epsilon() * 4 )
{
  static_assert( std::is_floating_point<T>::value, "qgsNumberNear requires floating-point types" );

  if ( a == b )
    return true;

  // if either 'a' or 'b' is NaN, 'diff' becomes NaN.
  // comparisons (>= or <=) against NaN evaluate to false, which will fallback
  // to the nan related logic at the end of this function
  const T diff = a - b;
  if ( diff >= -epsilon && diff <= epsilon )
    return true;

  // defer expensive nan checks to last -- calling std::isnan is NOT cheap!
  if ( std::isnan( a ) && std::isnan( b ) ) [[unlikely]]
    return true;

  return false;
}
#endif

/**
 * Compare two doubles (but allow some difference)
 * \param a first double
 * \param b second double
 * \param epsilon maximum difference allowable between doubles
 */
inline bool qgsDoubleNear( double a, double b, double epsilon = 4 * std::numeric_limits<double>::epsilon() )
{
  return qgsNumberNear<double>( a, b, epsilon );
}

/**
 * Compare two doubles to see if one is less than the other or very near to the other.
 * \param a first double
 * \param b second double
 * \param epsilon maximum tolerance when comparing near values
 *
 * \since QGIS 4.2
 */
inline bool qgsDoubleLessThanOrNear( double a, double b, double epsilon = 4 * std::numeric_limits<double>::epsilon() )
{
  // fast check first
  if ( a <= b )
    return true;

  // => a > b
  // => a - b > 0
  // we only need to check the upper epsilon bound for the fuzzy equality
  if ( a - b <= epsilon )
    return true;

  // defer expensive nan checks to last -- calling std::isnan is NOT cheap!
  if ( std::isnan( a ) && std::isnan( b ) ) [[unlikely]]
    return true;

  return false;
}

/**
 * Compare two doubles to see if one is greater than the other or very near to the other.
 * \param a first double
 * \param b second double
 * \param epsilon maximum tolerance when comparing near values
 *
 * \since QGIS 4.2
 */
inline bool qgsDoubleGreaterThanOrNear( double a, double b, double epsilon = 4 * std::numeric_limits<double>::epsilon() )
{
  // fast check first
  if ( a >= b )
    return true;

  // => a < b
  // => b - a > 0
  // we only need to check the upper epsilon bound for the fuzzy equality
  if ( b - a <= epsilon )
    return true;

  // defer expensive nan checks to last -- calling std::isnan is NOT cheap!
  if ( std::isnan( a ) && std::isnan( b ) ) [[unlikely]]
    return true;

  return false;
}

/**
 * Compare two floats (but allow some difference)
 * \param a first float
 * \param b second float
 * \param epsilon maximum difference allowable between floats
 */
inline bool qgsFloatNear( float a, float b, float epsilon = 4 * FLT_EPSILON )
{
  return qgsNumberNear<float>( a, b, epsilon );
}

//! Compare two doubles using specified number of significant digits
inline bool qgsDoubleNearSig( double a, double b, int significantDigits = 10 )
{
  const bool aIsNan = std::isnan( a );
  const bool bIsNan = std::isnan( b );
  if ( aIsNan || bIsNan )
    return aIsNan && bIsNan;

  // The most simple would be to print numbers as %.xe and compare as strings
  // but that is probably too costly
  // Then the fastest would be to set some bits directly, but little/big endian
  // has to be considered (maybe TODO)
  // Is there a better way?
  int aexp, bexp;
  const double ar = std::frexp( a, &aexp );
  const double br = std::frexp( b, &bexp );

  return aexp == bexp && std::round( ar * std::pow( 10.0, significantDigits ) ) == std::round( br * std::pow( 10.0, significantDigits ) );
}

/**
 * Returns a double \a number, rounded (as close as possible) to the specified number of \a places.
 *
 */
inline double qgsRound( double number, int places )
{
  const double m = ( number < 0.0 ) ? -1.0 : 1.0;
  const double scaleFactor = std::pow( 10.0, places );
  return ( std::round( number * m * scaleFactor ) / scaleFactor ) * m;
}

#ifndef SIP_RUN

/**
 * Joins all the \a map keys into a single string with each element separated by the given
 * \a separator.
 * This method avoid calling keys() before joining because it creates an unneeded temporary list
 * see clazy container-anti-pattern
 */
template<class Key, class Value> QString qgsMapJoinKeys( const QMap<Key, Value> &map, const QString &separator )
{
  QString result;
  for ( auto it = map.constBegin(); it != map.constEnd(); it++ )
    result += QString( "%1%2" ).arg( it.key() ).arg( separator );

  result.chop( separator.size() );
  return result;
}

/**
 * Joins all the \a map values into a single string with each element separated by the given
 * \a separator.
 * This method avoid calling values() before joining because it creates an unneeded temporary list
 * see clazy container-anti-pattern
 */
template<class Key, class Value> QString qgsMapJoinValues( const QMap<Key, Value> &map, const QString &separator )
{
  QString result;
  for ( auto it = map.constBegin(); it != map.constEnd(); it++ )
    result += QString( "%1%2" ).arg( it.value() ).arg( separator );

  result.chop( separator.size() );
  return result;
}

/**
 * Joins all the \a set values into a single string with each element separated by the given
 * \a separator.
 * This method avoid calling values() before joining because it creates an unneeded temporary list
 * see clazy container-anti-pattern
 */
template<class T> QString qgsSetJoin( const QSet<T> &set, const QString &separator )
{
  QString result;
  for ( auto it = set.constBegin(); it != set.constEnd(); it++ )
    result += QString( "%1%2" ).arg( *it ).arg( separator );

  result.chop( separator.size() );
  return result;
}

///@cond PRIVATE

/**
 * Contains "polyfills" for backporting c++ features from standards > c++11 and Qt global methods
 * added later than our minimum version.
 *
 * To be removed when minimum c++ or Qt build requirement includes the std implementation
 * for these features.
 *
 * \note not available in Python bindings.
 */
namespace qgis
{

  /**
   * Use qgis::down_cast<Derived*>(pointer_to_base) as equivalent of
   * static_cast<Derived*>(pointer_to_base) with safe checking in debug
   * mode.
   *
   * Only works if no virtual inheritance is involved.
   *
   * Ported from GDAL's cpl::down_cast method.
   *
   * \param f pointer to a base class
   * \return pointer to a derived class
   */
  template<typename To, typename From> inline To down_cast( From *f )
  {
    static_assert( ( std::is_base_of<From, typename std::remove_pointer<To>::type>::value ), "target type not derived from source type" );
    Q_ASSERT( f == nullptr || dynamic_cast<To>( f ) != nullptr );
    return static_cast<To>( f );
  }

  template<class T> QSet<T> listToSet( const QList<T> &list )
  {
    return QSet<T>( list.begin(), list.end() );
  }

  template<class T> QList<T> setToList( const QSet<T> &set )
  {
    return QList<T>( set.begin(), set.end() );
  }

  /**
   * Use unique_ptr_static_cast to static_cast a std::unique_ptr as equivalent of
   * static_cast<Derived*>(unique_ptr_to_base.release()) with safe checking in debug
   * mode.
   *
   * \param f std::unique_ptr to a base class
   * \return std::unique_ptr to a derived class
   */
  template<typename To, typename From> inline std::unique_ptr<To> unique_ptr_static_cast( std::unique_ptr<From> f )
  {
    static_assert( ( std::is_base_of<From, To>::value ), "target type not derived from source type" );
    Q_ASSERT( !f || dynamic_cast<To *>( f.get() ) != nullptr );
    return std::unique_ptr<To>( static_cast<To *>( f.release() ) );
  }

  /**
   * dynamic_cast a std::unique_ptr. If cast fails, \a f is unchanged. If cast succeeds, memory
   * ownership is transferred to returned unique_ptr and \a f is empty
   *
   * \param f std::unique_ptr to a base class
   * \return std::unique_ptr to a derived class
   */
  template<typename To, typename From> inline std::unique_ptr<To> unique_ptr_dynamic_cast( std::unique_ptr<From> &&f )
  {
    static_assert( ( std::is_base_of<From, To>::value ), "target type not derived from source type" );
    if ( To *casted = dynamic_cast<To *>( f.get() ) )
    {
      return std::unique_ptr< To >( dynamic_cast<To *>( f.release() ) );
    }
    else
    {
      //could not cast
      return nullptr;
    }
  }


} //namespace qgis

///@endcond
#endif

/**
 * Returns a list all enum entries.
 * The enum must have been declared using Q_ENUM or Q_FLAG.
 */
template<class T> const QList<T> qgsEnumList() SIP_SKIP
{
  const QMetaEnum metaEnum = QMetaEnum::fromType<T>();
  Q_ASSERT( metaEnum.isValid() );
  QList<T> enumList;
  for ( int idx = 0; idx < metaEnum.keyCount(); ++idx )
  {
    enumList.append( static_cast<T>( metaEnum.value( idx ) ) );
  }
  return enumList;
}

/**
 * Returns a map of all enum entries.
 * The map has the enum values (int) as keys and the enum keys (QString) as values.
 * The enum must have been declared using Q_ENUM or Q_FLAG.
 */
template<class T> const QMap<T, QString> qgsEnumMap() SIP_SKIP
{
  const QMetaEnum metaEnum = QMetaEnum::fromType<T>();
  Q_ASSERT( metaEnum.isValid() );
  QMap<T, QString> enumMap;
  for ( int idx = 0; idx < metaEnum.keyCount(); ++idx )
  {
    enumMap.insert( static_cast<T>( metaEnum.value( idx ) ), QString( metaEnum.key( idx ) ) );
  }
  return enumMap;
}

/**
 * Returns the value for the given key of an enum.
 * If \a returnOk is given, it defines if the value could be converted to the key
 * \since QGIS 3.6
 */
template<class T> QString qgsEnumValueToKey( const T &value, bool *returnOk = nullptr ) SIP_SKIP
{
  const QMetaEnum metaEnum = QMetaEnum::fromType<T>();
  Q_ASSERT( metaEnum.isValid() );
  const char *key = metaEnum.valueToKey( static_cast<int>( value ) );
  if ( returnOk )
  {
    *returnOk = key ? true : false;
  }
  return QString::fromUtf8( key );
}

/**
 * Returns the value corresponding to the given \a key of an enum.
 * If the key is invalid, it will return the \a defaultValue.
 * If \a tryValueAsKey is TRUE, it will try to convert the string key to an enum value
 * If \a returnOk is given, it defines if the key could be converted to the value or if it had returned the default
 * \since QGIS 3.6
 */
template<class T> T qgsEnumKeyToValue( const QString &key, const T &defaultValue, bool tryValueAsKey = true, bool *returnOk = nullptr ) SIP_SKIP
{
  const QMetaEnum metaEnum = QMetaEnum::fromType<T>();
  Q_ASSERT( metaEnum.isValid() );
  bool ok = false;
  T v = static_cast<T>( metaEnum.keyToValue( key.toUtf8().data(), &ok ) );
  if ( returnOk )
  {
    *returnOk = ok;
  }
  if ( ok )
  {
    return v;
  }
  else
  {
    // if conversion has failed, try with conversion from int value
    if ( tryValueAsKey )
    {
      bool canConvert = false;
      const int intValue = key.toInt( &canConvert );
      if ( canConvert && metaEnum.valueToKey( intValue ) )
      {
        if ( returnOk )
        {
          *returnOk = true;
        }
        return static_cast<T>( intValue );
      }
    }
  }
  return defaultValue;
}

/**
 * Returns the value for the given keys of a flag.
 * If \a returnOk is given, it defines if the value could be converted to the keys
 * \since QGIS 3.16
 */
template<class T> QString qgsFlagValueToKeys( const T &value, bool *returnOk = nullptr ) SIP_SKIP
{
  const QMetaEnum metaEnum = QMetaEnum::fromType<T>();
  Q_ASSERT( metaEnum.isValid() );
  int intValue = static_cast<int>( value );
  if ( intValue == 0 )
  {
    if ( returnOk )
      *returnOk = true;
    return u"0"_s;
  }

  const QByteArray ba = metaEnum.valueToKeys( intValue );
  // check that the int value does correspond to a flag
  // see https://stackoverflow.com/a/68495949/1548052
  const int intValueCheck = metaEnum.keysToValue( ba );
  bool ok = intValue == intValueCheck;
  if ( returnOk )
    *returnOk = ok;
  return ok ? QString::fromUtf8( ba ) : QString();
}

/**
 * Returns the value corresponding to the given \a keys of a flag.
 * If the keys are invalid, it will return the \a defaultValue.
 * If \a tryValueAsKey is TRUE, it will try to convert the string key to an enum value.
 * If \a returnOk is given, it defines if the key could be converted to the value or if it had returned the default
 * \since QGIS 3.16
 */
template<class T> T qgsFlagKeysToValue( const QString &keys, const T &defaultValue, bool tryValueAsKey = true, bool *returnOk = nullptr ) SIP_SKIP
{
  if ( keys.isEmpty() )
  {
    if ( returnOk )
    {
      *returnOk = false;
    }
    return defaultValue;
  }
  else if ( keys == "0"_L1 )
  {
    if ( returnOk )
    {
      *returnOk = true;
    }
    return T();
  }
  const QMetaEnum metaEnum = QMetaEnum::fromType<T>();
  Q_ASSERT( metaEnum.isValid() );
  bool ok = false;
  T v = static_cast<T>( metaEnum.keysToValue( keys.toUtf8().constData(), &ok ) );
  if ( returnOk )
  {
    *returnOk = ok;
  }
  if ( ok )
  {
    return v;
  }
  else
  {
    // if conversion has failed, try with conversion from int value
    if ( tryValueAsKey )
    {
      bool canConvert = false;
      const int intValue = keys.toInt( &canConvert );
      if ( canConvert )
      {
        const QByteArray keyArray = metaEnum.valueToKeys( intValue );
        const int intValueCheck = metaEnum.keysToValue( keyArray );
        if ( !keyArray.isEmpty() && intValue == intValueCheck )
        {
          if ( returnOk )
          {
            *returnOk = true;
          }
          return T( intValue );
        }
      }
    }
  }
  return defaultValue;
}


/**
 * Converts a string to a double in a permissive way, e.g., allowing for incorrect
 * numbers of digits between thousand separators
 * \param string string to convert
 * \param ok will be set to TRUE if conversion was successful
 * \returns string converted to double if possible
 * \see permissiveToInt
 */
CORE_EXPORT double qgsPermissiveToDouble( QString string, bool &ok );

/**
 * Converts a string to an integer in a permissive way, e.g., allowing for incorrect
 * numbers of digits between thousand separators
 * \param string string to convert
 * \param ok will be set to TRUE if conversion was successful
 * \returns string converted to int if possible
 * \see permissiveToDouble
 */
CORE_EXPORT int qgsPermissiveToInt( QString string, bool &ok );

/**
 * Converts a string to an qlonglong in a permissive way, e.g., allowing for incorrect
 * numbers of digits between thousand separators
 * \param string string to convert
 * \param ok will be set to TRUE if conversion was successful
 * \returns string converted to int if possible
 * \see permissiveToInt
 * \since QGIS 3.4
 */
CORE_EXPORT qlonglong qgsPermissiveToLongLong( QString string, bool &ok );

/**
 * Compares two QVariant values.
 *
 * \returns < 0 if lhs < rhs, > 0 if lhs > rhs, or 0 if lhs == rhs
 *
 * Useful for sorting lists of variants, correctly handling sorting of the various
 * QVariant data types (such as strings, numeric values, dates and times)
 *
 * Invalid < NULL < Values
 *
 * Since QGIS 4.0 the \a strictTypeCheck argument can be used to specify that variants
 * of different types should be compared using their userType ID only, and not attempt
 * to check the actual variant value.
 *
 * \see qgsVariantLessThan()
 * \see qgsVariantGreaterThan()
 *
 * \since QGIS 3.44
 */
CORE_EXPORT int qgsVariantCompare( const QVariant &lhs, const QVariant &rhs, bool strictTypeCheck = false );

/**
 * Compares two QVariant values and returns whether the first is less than the second.
 * Useful for sorting lists of variants, correctly handling sorting of the various
 * QVariant data types (such as strings, numeric values, dates and times)
 *
 * Invalid < NULL < Values

 * \see qgsVariantGreaterThan()
 * \see qgsVariantCompare()
 */
CORE_EXPORT bool qgsVariantLessThan( const QVariant &lhs, const QVariant &rhs );

/**
 * Compares two QVariant values and returns whether they are equal, two NULL values are
 * always treated as equal and 0 is not treated as equal with NULL
 *
 * \param lhs first value
 * \param rhs second value
 * \return TRUE if values are equal
 */
CORE_EXPORT bool qgsVariantEqual( const QVariant &lhs, const QVariant &rhs );

/**
 * Compares two QVariant values and returns whether the first is greater than the second.
 * Useful for sorting lists of variants, correctly handling sorting of the various
 * QVariant data types (such as strings, numeric values, dates and times)
 *
 * \see qgsVariantLessThan()
 * \see qgsVariantCompare()
 */
CORE_EXPORT bool qgsVariantGreaterThan( const QVariant &lhs, const QVariant &rhs );

/**
 * Compares two QVariant values and returns whether the first is greater than the second.
 *
 * \note This method performs strict type checking, and considers variants of different
 * types using their userType ID only. It is accordingly appropriate for use with QMap
 * with QVariant keys. If loose type checking is required then the qgsVariantGreaterThan()
 * function should be used.
 *
 * \see qgsVariantLessThan()
 * \see qgsVariantGreaterThan()
 */
inline bool operator>( const QVariant &v1, const QVariant &v2 )
{
  return qgsVariantCompare( v1, v2, true ) > 0;
}

/**
 * Compares two QVariant values and returns whether the first is less than the second.
 *
 * \note This method performs strict type checking, and considers variants of different
 * types using their userType ID only. It is accordingly appropriate for use with QMap
 * with QVariant keys. If loose type checking is required then the qgsVariantLessThan()
 * function should be used.
 *
 * \see qgsVariantLessThan()
 * \see qgsVariantGreaterThan()
 */
inline bool operator<( const QVariant &v1, const QVariant &v2 )
{
  return qgsVariantCompare( v1, v2, true ) < 0;
}

/**
 * Returns a the vsi prefix which corresponds to a file \a path, or an empty
 * string if the path is not associated with a vsi prefix.
 *
 * \deprecated QGIS 3.44. Use QgsGdalUtils::vsiPrefixForPath() instead.
 */
Q_DECL_DEPRECATED CORE_EXPORT QString qgsVsiPrefix( const QString &path ) SIP_DEPRECATED;

/**
 * Allocates size bytes and returns a pointer to the allocated  memory.
 * Works like C malloc() but prints debug message by QgsLogger if allocation fails.
 * \param size size in bytes
 */
void CORE_EXPORT *qgsMalloc( size_t size ) SIP_SKIP;

/**
 * Frees the memory space  pointed  to  by  ptr. Works like C free().
 * \param ptr pointer to memory space
 */
void CORE_EXPORT qgsFree( void *ptr ) SIP_SKIP;

#ifndef SIP_RUN

///@cond PRIVATE
class ScopedIntIncrementor
{
  public:
    ScopedIntIncrementor( int *variable )
      : mVariable( variable )
    {
      ( *mVariable )++;
    }

    ScopedIntIncrementor( const ScopedIntIncrementor &other ) = delete;
    ScopedIntIncrementor &operator=( const ScopedIntIncrementor &other ) = delete;

    void release()
    {
      if ( mVariable )
        ( *mVariable )--;

      mVariable = nullptr;
    }

    ~ScopedIntIncrementor() { release(); }

  private:
    int *mVariable = nullptr;
};
///@endcond

#endif

/**
 * Numeric ID for the EPSG:4326 geographic coordinate system.
 *
 * \deprecated QGIS 3.44. Will be removed in QGIS 5.0.
 */
Q_DECL_DEPRECATED const long GEOSRID = 4326;

/**
 * Numeric ID for the EPSG:4326 geographic coordinate system in QGIS internal srs database.
 *
 * \deprecated QGIS 3.44. Will be removed in QGIS 5.0.
 */
Q_DECL_DEPRECATED const long GEOCRS_ID = 3452;

/**
 * Numeric ID for the EPSG:4326 geographic coordinate system.
 *
 * \deprecated QGIS 3.44. Will be removed in QGIS 5.0.
 */
Q_DECL_DEPRECATED const long GEO_EPSG_CRS_ID = 4326;

typedef QMap<QString, QString> QgsStringMap SIP_SKIP;

/**
 * Qgssize is used instead of size_t, because size_t is stdlib type, unknown
 *  by SIP, and it would be hard to define size_t correctly in SIP.
 *  Currently used "unsigned long long" was introduced in C++11 (2011)
 *  but it was supported already before C++11 on common platforms.
 *  "unsigned long long int" gives syntax error in SIP.
 *  KEEP IN SYNC WITH qgssize defined in SIP!
*/
typedef unsigned long long qgssize;

#ifndef SIP_RUN
#if ( __GNUC__ > 4 || ( __GNUC__ == 4 && __GNUC_MINOR__ >= 6 ) ) || defined( __clang__ )

#define Q_NOWARN_DEPRECATED_PUSH _Pragma( "GCC diagnostic push" ) _Pragma( "GCC diagnostic ignored \"-Wdeprecated-declarations\"" );
#define Q_NOWARN_DEPRECATED_POP _Pragma( "GCC diagnostic pop" );
#define Q_NOWARN_UNREACHABLE_PUSH
#define Q_NOWARN_UNREACHABLE_POP

#elif defined( _MSC_VER )

#define Q_NOWARN_DEPRECATED_PUSH __pragma( warning( push ) ) __pragma( warning( disable : 4996 ) )
#define Q_NOWARN_DEPRECATED_POP __pragma( warning( pop ) )
#define Q_NOWARN_UNREACHABLE_PUSH __pragma( warning( push ) ) __pragma( warning( disable : 4702 ) )
#define Q_NOWARN_UNREACHABLE_POP __pragma( warning( pop ) )
#else

#define Q_NOWARN_DEPRECATED_PUSH
#define Q_NOWARN_DEPRECATED_POP
#define Q_NOWARN_UNREACHABLE_PUSH
#define Q_NOWARN_UNREACHABLE_POP

#endif
#endif

#ifndef QGISEXTERN
#ifdef Q_OS_WIN
#define QGISEXTERN extern "C" __declspec( dllexport )
#else
#if defined( __GNUC__ ) || defined( __clang__ )
#define QGISEXTERN extern "C" __attribute__( ( visibility( "default" ) ) )
#else
#define QGISEXTERN extern "C"
#endif
#endif
#endif
#endif

#ifndef SIP_RUN
#ifdef _MSC_VER
#define BUILTIN_UNREACHABLE __assume( false );
#elif defined( __GNUC__ ) && !defined( __clang__ )
// Workaround a GCC bug where a -Wreturn-type warning is emitted in constructs
// like:
// switch( mVariableThatCanOnlyBeXorY )
// {
//    case X:
//        return "foo";
//    case Y:
//        return "foo";
// }
// See https://gcc.gnu.org/bugzilla/show_bug.cgi?id=87951
#define BUILTIN_UNREACHABLE __builtin_unreachable();
#else
#define BUILTIN_UNREACHABLE
#endif
#endif // SIP_RUN
