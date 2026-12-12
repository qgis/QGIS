/***************************************************************************
                             qgsmaplayerserverproperties.h
                             ------------------
  begin                : June 21, 2021
  copyright            : (C) 2021 by Etienne Trimaille
  email                : etrimaille at 3liz dot com
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef QGSMAPLAYERSERVERPROPERTIES_H
#define QGSMAPLAYERSERVERPROPERTIES_H

#include "qgis.h"
#include "qgis_core.h"
#include "qgis_sip.h"

#include <QMap>
#include <QMetaType>
#include <QString>
#include <QVariant>

class QgsMapLayer;

class QDomNode;
class QDomDocument;

/**
 * \ingroup core
 * \brief Manages QGIS Server properties for a map layer.
 * \since QGIS 3.22
 */
class CORE_EXPORT QgsServerMetadataUrlProperties
{
    Q_GADGET

  public:
    /**
     * \brief MetadataUrl structure.
     * MetadataUrl is a link to the detailed, standardized metadata about the data.
     * \ingroup core
     */
    struct CORE_EXPORT MetadataUrl
    {
        /**
       * Constructor for MetadataUrl.
       */
        MetadataUrl( const QString &url = QString(), const QString &type = QString(), const QString &format = QString() )
          : url( url )
          , type( type )
          , format( format )
        {}

        /**
       * URL of the link
       */
        QString url;

        /**
       * Link type. Suggested to use FGDC or TC211.
       */
        QString type;

        /**
       * Format specification of online resource. It is strongly suggested to either use text/plain or text/xml.
       */
        QString format;

        // TODO c++20 - replace with = default

        //! Compare two MetadataUrl structure.
        bool operator==( const QgsServerMetadataUrlProperties::MetadataUrl &other ) const;
    };

    virtual ~QgsServerMetadataUrlProperties() = default;

    /**
     * Returns a list of metadataUrl resources associated for the layer.
     * \returns the list of metadata URLs
     * \see setMetadataUrls()
     */
    QList<QgsServerMetadataUrlProperties::MetadataUrl> metadataUrls() const { return mMetadataUrls; };

    /**
     * Sets a the list of metadata URL for the layer
     * \see metadataUrls()
     * \see addMetadataUrl()
     */
    void setMetadataUrls( const QList<QgsServerMetadataUrlProperties::MetadataUrl> &metaUrls ) { mMetadataUrls = metaUrls; };

    /**
     * Add a metadataUrl for the layer
     * \see setMetadataUrls()
     */
    void addMetadataUrl( const QgsServerMetadataUrlProperties::MetadataUrl &metaUrl ) { mMetadataUrls << metaUrl; };

    //! Gets the parent layer
    virtual const QgsMapLayer *layer() const = 0;

    // TODO c++20 - replace with = default

    bool operator==( const QgsServerMetadataUrlProperties &other ) const;
    bool operator!=( const QgsServerMetadataUrlProperties &other ) const;

  protected:
    //! Saves server properties to xml under the layer node
    void writeXml( QDomNode &layerNode, QDomDocument &document ) const SIP_SKIP;

    //! Reads server properties from project file.
    void readXml( const QDomNode &layerNode ) SIP_SKIP;

    /**
     * Copy properties to another instance
     *
     * \param properties The properties to copy to
     */
    void copyTo( QgsServerMetadataUrlProperties *properties ) const SIP_SKIP;

    //! Reset properties to default
    void reset() SIP_SKIP;

  private:
    QList<MetadataUrl> mMetadataUrls;
};


/**
 * \ingroup core
 * \brief Manages QGIS Server properties for WMS dimensions.
 * \since QGIS 3.22
 */
class CORE_EXPORT QgsServerWmsDimensionProperties
{
    Q_GADGET

  public:
    /**
     * Predefined/Restricted WMS Dimension name
     */
    enum PredefinedWmsDimensionName
    {
      TIME,
      DATE,
      ELEVATION
    };
    Q_ENUM( PredefinedWmsDimensionName )

    SIP_SKIP static constexpr const char *TIME_DIMENSION_NAME = "TIME";

    /**
     * Setting to define QGIS Server WMS Dimension.
     * \since QGIS 3.10
     */
    struct CORE_EXPORT WmsDimensionInfo
    {
        /**
       * Constructor for WmsDimensionInfo.
       */
        explicit WmsDimensionInfo(
          const QString &dimName,
          const QString &dimFieldName,
          const QString &dimEndFieldName = QString(),
          const QString &dimUnits = QString(),
          const QString &dimUnitSymbol = QString(),
          Qgis::WmsDimensionDefaultDisplay dimDefaultDisplayType = Qgis::WmsDimensionDefaultDisplay::AllValues,
          const QVariant &dimReferenceValue = QVariant(),
          const bool dimUseInterval = false,
          Qgis::WmsDimensionResolutionType dimResolutionType = Qgis::WmsDimensionResolutionType::Disabled,
          const QString &dimCustomResolution = QString()
        )
          : name( dimName )
          , fieldName( dimFieldName )
          , endFieldName( dimEndFieldName )
          , units( dimUnits )
          , unitSymbol( dimUnitSymbol )
          , defaultDisplayType( dimDefaultDisplayType )
          , useInterval( dimUseInterval )
          , resolutionType( dimResolutionType )
          , customResolution( dimCustomResolution )
          , mReferenceValue( dimReferenceValue )
        {}

        /**
         * Constructor for layer tree group TIME WmsDimensionInfo which doesn't require field and unit information.
         * \param dimName dimension name (expected to be "TIME" for time dimension)
         * \param dimDefaultDisplayType dimension default value for display type
         * \param dimReferenceValue dimension reference value used if default display type is Qgis::WmsDimensionDefaultDisplay::ReferenceValue
         */
        explicit WmsDimensionInfo(
          const QString &dimName, Qgis::WmsDimensionDefaultDisplay dimDefaultDisplayType = Qgis::WmsDimensionDefaultDisplay::AllValues, const QVariant &dimReferenceValue = QVariant()
        )
          : name( dimName )
          , defaultDisplayType( dimDefaultDisplayType )
          , mReferenceValue( dimReferenceValue )
        {}

        bool operator==( const WmsDimensionInfo &other ) const;
        bool operator!=( const WmsDimensionInfo &other ) const;

        /**
     * Returns reference value used when default display type is Qgis::WmsDimensionDefaultDisplay::ReferenceValue
     *
     * \since QGIS 4.4
     */
        QVariant referenceValue() const SIP_PYNAME( _referenceValue ) { return mReferenceValue; }

        /**
     * Set \a referenceValue used when default display type is Qgis::WmsDimensionDefaultDisplay::ReferenceValue
     *
     * \since QGIS 4.4
     */
        void setReferenceValue( const QVariant &referenceValue ) { mReferenceValue = referenceValue; }

        /**
     * Returns the dimension resolution (periodicity) of the available values.
     *
     * \param dimResolutionType Base resolution type.
     * \param dimCustomResolution Text with the custom resolution, if any.
     *
     * \since QGIS 4.6
     */
        static QString resolutionString( Qgis::WmsDimensionResolutionType dimResolutionType, const QString &dimCustomResolution );


        /**
     * Returns a display string corresponding to the dimension resolution (periodicity) of the available values.
     *
     * The returned display string is human readable.
     *
     * \param ok Whether the resolution set internally is valid or not.
     * \since QGIS 4.6
     */
        QString resolutionDisplayString( bool &ok SIP_OUT ) const;

        /**
     * Returns a display string corresponding to the dimension resolution (periodicity) of the available values.
     *
     * The returned display string is human readable.
     *
     * \param dimResolutionType Base resolution type.
     * \param dimCustomResolution Text with the custom resolution, if any.
     * \param ok Whether the resolution is valid or not.
     * \since QGIS 4.6
     */
        static QString resolutionDisplayString( Qgis::WmsDimensionResolutionType dimResolutionType, const QString &dimCustomResolution, bool &ok SIP_OUT );

        /**
     * Returns a display string corresponding to the dimension interval.
     *
     * The returned display string is human readable.
     *
     * \param minimumValue Minimum value of the interval.
     * \param maximumValue Maximum value of the interval.
     * \since QGIS 4.6
     */
        static QString intervalDisplayString( const QVariant &minimumValue, const QVariant &maximumValue );

        /**
     * Returns a string corresponding to the dimension interval and resolution.
     *
     * The returned string is ready to be used in the capabilities document.
     * The interval is defined based on the \a minimumValue, the \a maximumValue, and the resolution set internally.
     *
     * \since QGIS 4.6
     */
        QString intervalResolutionString( const QVariant &minimumValue, const QVariant &maximumValue ) const;

        /**
     * Returns a string corresponding to the dimension interval and resolution.
     *
     * The returned string is ready to be used in the capabilities document.
     * The interval is defined based on the \a minimumValue, the \a maximumValue, the \a dimResolutionType, and the \a dimCustomResolution, if any.
     *
     * \since QGIS 4.6
     */
        static QString intervalResolutionString( const QVariant &minimumValue, const QVariant &maximumValue, Qgis::WmsDimensionResolutionType dimResolutionType, const QString &dimCustomResolution );

        /**
     * Returns a display string corresponding to the dimension interval and resolution.
     *
     * The returned display string is human readable.
     *
     * \param minimumValue Minimum value of the interval.
     * \param maximumValue Maximum value of the interval.
     * \param dimResolutionType Base resolution type.
     * \param dimCustomResolution Text with the custom resolution, if any.
     * \param resolutionOk Whether the given resolution is valid or not.
     *
     * \since QGIS 4.6
     */
        static QString intervalResolutionDisplayString(
          const QVariant &minimumValue, const QVariant &maximumValue, Qgis::WmsDimensionResolutionType dimResolutionType, const QString &dimCustomResolution, bool &resolutionOk SIP_OUT
        );

        /**
     * Returns a display string corresponding to the dimension resolution (periodicity) type of the available values.
     *
     * \since QGIS 4.6
     */
        static QString resolutionTypeToString( Qgis::WmsDimensionResolutionType resolutionType );

        QString name;
        QString fieldName;
        QString endFieldName;
        QString units;
        QString unitSymbol;
        Qgis::WmsDimensionDefaultDisplay defaultDisplayType;
        bool useInterval = false;
        Qgis::WmsDimensionResolutionType resolutionType = Qgis::WmsDimensionResolutionType::Disabled;
        QString customResolution;

      private:
        QVariant mReferenceValue;
    };

    virtual ~QgsServerWmsDimensionProperties() = default;

    // TODO c++20 - replace with = default

    bool operator==( const QgsServerWmsDimensionProperties &other ) const;
    bool operator!=( const QgsServerWmsDimensionProperties &other ) const;

    /**
     * Returns WMS Dimension default display labels
     * \since QGIS 3.10
     */
    static QMap<int, QString> wmsDimensionDefaultDisplayLabels();

    /**
     * Returns WMS Dimension default display descriptions
     * \note This method returns the same labels as wmsDimensionDefaultDisplayLabels() but keeps keys
     * as enum instead of int
     * \since QGIS 4.4
     */
    static QMap<Qgis::WmsDimensionDefaultDisplay, QString> wmsDimensionDefaultDisplayDescriptions() SIP_SKIP;

    /**
     * Adds a QGIS Server WMS Dimension
     * \param wmsDimInfo QGIS Server WMS Dimension object with, name, field, etc
     * \returns TRUE if QGIS Server WMS Dimension has been successfully added
     * \since QGIS 3.10
     */
    bool addWmsDimension( const QgsServerWmsDimensionProperties::WmsDimensionInfo &wmsDimInfo );

    /**
     * Removes a QGIS Server WMS Dimension
     * \returns TRUE if QGIS Server WMS Dimension was found and successfully removed
     * \since QGIS 3.10
     */
    bool removeWmsDimension( const QString &wmsDimName );

    /**
     * Set WMS Dimensions
     *
     * \param dimensions the new dimensions that replace the current ones.
     */
    void setWmsDimensions( const QList<QgsServerWmsDimensionProperties::WmsDimensionInfo> &dimensions );

    /**
     * Returns the QGIS Server WMS Dimension list.
     * \since QGIS 3.10
     */
    const QList<QgsServerWmsDimensionProperties::WmsDimensionInfo> wmsDimensions() const;

    //! Gets the parent layer
    virtual const QgsMapLayer *layer() const = 0;

  protected:
    /**
     * Saves server properties to xml under the layer node
     */
    void writeXml( QDomNode &layer_node, QDomDocument &document ) const SIP_SKIP;

    /**
     * Reads server properties from project file.
     */
    void readXml( const QDomNode &layer_node ) SIP_SKIP;

    /**
     * Copy properties to another instance
     *
     * \param properties The properties to copy to
     */
    void copyTo( QgsServerWmsDimensionProperties *properties ) const SIP_SKIP;

    /**
     * Reset properties to default
     */
    void reset() SIP_SKIP;

  private: // Private attributes
    //!stores QGIS Server WMS Dimension definitions
    QList<WmsDimensionInfo> mWmsDimensions;
};


/**
 * \ingroup core
 * \brief Manages QGIS Server properties for a map layer.
 * \since QGIS 3.10
 */
class CORE_EXPORT QgsMapLayerServerProperties : public QgsServerMetadataUrlProperties, public QgsServerWmsDimensionProperties
{
    Q_GADGET

  public:
    /**
     * Constructor - Creates a Map Layer QGIS Server Properties
     *
     * \param layer The map layer
     */
    QgsMapLayerServerProperties( QgsMapLayer *layer = nullptr );

    // TODO c++20 - replace with = default

    bool operator==( const QgsMapLayerServerProperties &other ) const;
    bool operator!=( const QgsMapLayerServerProperties &other ) const;

    /**
     * Copy properties to another instance
     *
     * \param properties The properties to copy to
     */
    void copyTo( QgsMapLayerServerProperties *properties ) const;

    /**
     * Saves server properties to xml under the layer node
     * \since QGIS 3.10
     */
    void writeXml( QDomNode &layer_node, QDomDocument &document ) const; // cppcheck-suppress duplInheritedMember

    /**
     * Reads server properties from project file.
     * \since QGIS 3.10
     */
    void readXml( const QDomNode &layer_node ); // cppcheck-suppress duplInheritedMember

    /**
     * Reset properties to default
     * \since QGIS 3.22
     */
    void reset(); // cppcheck-suppress duplInheritedMember

    /**
     * Sets the short \a name of the layer used by QGIS Server to identify the layer.
     *
     * \see shortName()
     *
     * \since QGIS 3.38
     */
    void setShortName( const QString &name ) { mShortName = name; }

    /**
     * Returns the short name of the layer used by QGIS Server to identify the layer.
     *
     * \see setShortName()
     *
     * \since QGIS 3.38
     */
    QString shortName() const { return mShortName; }

    /**
     * Returns WFS typename for the layer
     * \since QGIS 4.0.0
     */
    QString wfsTypeName() const;

    /**
     * Sets the \a title of the layer used by QGIS Server in GetCapabilities request.
     *
     * \see title()
     *
     * \since QGIS 3.38
     */
    void setTitle( const QString &title ) { mTitle = title; }

    /**
     * Sets the \a title of the layer used by QGIS Server in WFS GetCapabilities request.
     *
     * \see title()
     *
     * \since QGIS 3.40
     */
    void setWfsTitle( const QString &title ) { mWfsTitle = title; }

    /**
     * Returns the title of the layer used by QGIS Server in GetCapabilities request.
     *
     * \see setTitle()
     *
     * \since QGIS 3.38
     */
    QString title() const { return mTitle; }

    /**
     * Returns the optional WFS title if set or the title of the layer used by
     * QGIS WFS in GetCapabilities request.
     *
     * \see setWfsTitle()
     *
     * \since QGIS 3.40
     */
    QString wfsTitle() const { return mWfsTitle.isEmpty() ? mTitle : mWfsTitle; }

    /**
     * Sets the \a abstract of the layer used by QGIS Server in GetCapabilities request.
     *
     * \see abstract()
     *
     * \since QGIS 3.38
     */
    void setAbstract( const QString &abstract ) { mAbstract = abstract; }

    /**
     * Returns the abstract of the layerused by QGIS Server in GetCapabilities request.
     *
     * \see setAbstract()
     *
     * \since QGIS 3.38
     */
    QString abstract() const { return mAbstract; }

    /**
     * Sets the \a keywords  list of the layerused by QGIS Server in GetCapabilities request.
     *
     * \see keywordList()
     *
     * \since QGIS 3.38
     */
    void setKeywordList( const QString &keywords ) { mKeywordList = keywords; }

    /**
     * Returns the keyword list of the layerused by QGIS Server in GetCapabilities request.
     *
     * \see setKeywordList()
     *
     * \since QGIS 3.38
     */
    QString keywordList() const { return mKeywordList; }

    /**
     * Sets the DataUrl of the layer used by QGIS Server in GetCapabilities request.
     *
     * DataUrl is a a link to the underlying data represented by a particular layer.
     *
     * \see dataUrl()
     *
     * \since QGIS 3.38
     */
    void setDataUrl( const QString &dataUrl ) { mDataUrl = dataUrl; }

    /**
     * Returns the DataUrl of the layer used by QGIS Server in GetCapabilities request.
     *
     * DataUrl is a a link to the underlying data represented by a particular layer.
     *
     * \see setDataUrl()
     *
     * \since QGIS 3.38
     */
    QString dataUrl() const { return mDataUrl; }

    /**
     * Sets the DataUrl \a format of the layerused by QGIS Server in GetCapabilities request.
     *
     * DataUrl is a a link to the underlying data represented by a particular layer.
     *
     * \see dataUrlFormat()
     *
     * \since QGIS 3.38
     */
    void setDataUrlFormat( const QString &dataUrlFormat ) { mDataUrlFormat = dataUrlFormat; }

    /**
     * Returns the DataUrl format of the layer used by QGIS Server in GetCapabilities request.
     *
     * DataUrl is a a link to the underlying data represented by a particular layer.
     *
     * \see setDataUrlFormat()
     *
     * \since QGIS 3.38
     */
    QString dataUrlFormat() const { return mDataUrlFormat; }

    /**
     * Sets the \a attribution of the layer used by QGIS Server in GetCapabilities request.
     *
     * Attribution indicates the provider of a layer or collection of layers.
     *
     * \see attribution()
     *
     * \since QGIS 3.38
     */
    void setAttribution( const QString &attrib ) { mAttribution = attrib; }

    /**
     * Returns the attribution of the layer used by QGIS Server in GetCapabilities request.
     *
     * Attribution indicates the provider of a layer or collection of layers.
     *
     * \see setAttribution()
     *
     * \since QGIS 3.38
     */
    QString attribution() const { return mAttribution; }

    /**
     * Sets the attribution \a url of the layer used by QGIS Server in GetCapabilities request.
     *
     * Attribution indicates the provider of a layer or collection of layers.
     *
     * \see attributionUrl()
     *
     * \since QGIS 3.38
     */
    void setAttributionUrl( const QString &url ) { mAttributionUrl = url; }

    /**
     * Returns the attribution URL of the layer used by QGIS Server in GetCapabilities request.
     *
     * Attribution indicates the provider of a layer or collection of layers.
     *
     * \see setAttributionUrl()
     *
     * \since QGIS 3.38
     */
    QString attributionUrl() const { return mAttributionUrl; }

    /**
     * Sets the URL for the layer's legend.
     *
     * \since QGIS 3.44
     */
    void setLegendUrl( const QString &legendUrl ) { mLegendUrl = legendUrl; }

    /**
     * Returns the URL for the layer's legend.
     *
     * \since QGIS 3.44
     */
    QString legendUrl() const { return mLegendUrl; }

    /**
     * Sets the format for a URL based layer legend.
     *
     * \since QGIS 3.44
     */
    void setLegendUrlFormat( const QString &legendUrlFormat ) { mLegendUrlFormat = legendUrlFormat; }

    /**
     * Returns the format for a URL based layer legend.
     *
     * \since QGIS 3.44
     */
    QString legendUrlFormat() const { return mLegendUrlFormat; }

    //! Gets the parent layer
    const QgsMapLayer *layer() const override { return mLayer; };

  private:
    QgsMapLayer *mLayer = nullptr;

    QString mShortName;
    QString mTitle;
    QString mWfsTitle; // optional WFS title

    QString mAttribution;
    QString mAttributionUrl;

    QString mDataUrl;
    QString mDataUrlFormat;

    QString mAbstract;
    QString mKeywordList;

    //! WMS legend
    QString mLegendUrl;
    QString mLegendUrlFormat;
};

// XXX How to make a proper SIP type alias ?
//using QgsVectorLayerServerProperties = QgsMapLayerServerProperties;

/**
 * \ingroup core
 * \brief Convenient class for API compatibility.
 * \deprecated QGIS 3.22
 * \since QGIS 3.10
 */
class CORE_EXPORT QgsVectorLayerServerProperties : public QgsMapLayerServerProperties
{
    Q_GADGET
};

#endif // QGSMAPLAYERSERVERPROPERTIES_H
