/***************************************************************************
                             qgsmodelgraphicsscene.cpp
                             ----------------------------------
    Date                 : March 2020
    Copyright            : (C) 2020 Nyall Dawson
    Email                : nyall dot dawson at gmail dot com
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qgsmodelgraphicsscene.h"

#include "qgsmessagebar.h"
#include "qgsmessagebaritem.h"
#include "qgsmessagelog.h"
#include "qgsmessageviewer.h"
#include "qgsmodelarrowitem.h"
#include "qgsmodelcomponentgraphicitem.h"
#include "qgsmodelgraphicitem.h"
#include "qgsprocessingmodelalgorithm.h"
#include "qgsprocessingmodelchildparametersource.h"
#include "qgsprocessingmodelfeedback.h"
#include "qgsprocessingmodelgroupbox.h"
#include "qgsvectorlayer.h"

#include <QGraphicsSceneMouseEvent>
#include <QGraphicsTextItem>
#include <QPushButton>
#include <QString>

#include "moc_qgsmodelgraphicsscene.cpp"

using namespace Qt::StringLiterals;

///@cond NOT_STABLE

QgsModelGraphicsScene::QgsModelGraphicsScene( QObject *parent )
  : QGraphicsScene( parent )
{
  setItemIndexMethod( QGraphicsScene::NoIndex );

  connect( this, &QgsModelGraphicsScene::componentChanged, this, &QgsModelGraphicsScene::updateBounds );
}

QgsProcessingModelAlgorithm *QgsModelGraphicsScene::model()
{
  return mModel;
}

void QgsModelGraphicsScene::setModel( QgsProcessingModelAlgorithm *model )
{
  mModel = model;
}

void QgsModelGraphicsScene::setFlag( QgsModelGraphicsScene::Flag flag, bool on )
{
  if ( on )
    mFlags |= flag;
  else
    mFlags &= ~flag;
}

void QgsModelGraphicsScene::mousePressEvent( QGraphicsSceneMouseEvent *event )
{
  if ( event->button() != Qt::LeftButton )
    return;
  QGraphicsScene::mousePressEvent( event );
}

void QgsModelGraphicsScene::updateBounds()
{
  //start with an empty rectangle
  QRectF bounds;

  //add all  items
  const QList<QGraphicsItem *> constItems = items();
  for ( QGraphicsItem *item : constItems )
  {
    QgsModelComponentGraphicItem *componentItem = dynamic_cast<QgsModelComponentGraphicItem *>( item );
    if ( componentItem )
      bounds = bounds.united( componentItem->sceneBoundingRect() );
  }

  if ( bounds.isValid() )
  {
    // Add a margin and ensure bounds are rounded to integer-like values
    bounds.adjust( -SCENE_COMPONENT_MARGIN, -SCENE_COMPONENT_MARGIN, SCENE_COMPONENT_MARGIN, SCENE_COMPONENT_MARGIN );
    bounds.setLeft( std::floor( bounds.left() ) );
    bounds.setTop( std::floor( bounds.top() ) );
    bounds.setRight( std::ceil( bounds.right() ) );
    bounds.setBottom( std::ceil( bounds.bottom() ) );
  }

  setSceneRect( bounds );
}

void QgsModelGraphicsScene::setupFeedbackConnections( QgsProcessingModelFeedback *feedback )
{
  connect( feedback, &QgsProcessingModelFeedback::childProgressChanged, this, [this]( const QString &childId, double progress ) {
    if ( QgsModelChildAlgorithmGraphicItem *item = childAlgorithmItem( childId ) )
    {
      item->setProgress( progress );
    }
  } );

  connect( feedback, &QgsProcessingModelFeedback::childStarted, this, [this]( const QString &childId ) {
    if ( QgsModelChildAlgorithmGraphicItem *item = childAlgorithmItem( childId ) )
    {
      item->setStarted();
    }
  } );

  connect( feedback, &QgsProcessingModelFeedback::childResultReported, this, [this]( const QString &childId, const QgsProcessingModelChildAlgorithmResult &result ) {
    if ( QgsModelChildAlgorithmGraphicItem *item = childAlgorithmItem( childId ) )
    {
      item->setResults( result );
    }
  } );

  connect( feedback, &QgsProcessingModelFeedback::childSinkFeatureCountChanged, this, [this]( const QString &childId, const QString &outputName, long long featureCount ) {
    if ( QgsModelChildAlgorithmGraphicItem *item = childAlgorithmItem( childId ) )
    {
      item->setSinkFeatureCount( outputName, featureCount );
    }
  } );

  connect( feedback, &QgsProcessingModelFeedback::childSourceLoaded, this, [this]( const QString &childId, const QString &parameterName, long long featureCount ) {
    if ( QgsModelChildAlgorithmGraphicItem *item = childAlgorithmItem( childId ) )
    {
      item->setSourceFeatureCount( parameterName, featureCount );
    }
  } );
}

void QgsModelGraphicsScene::flagChildrenAsOutdated( const QSet<QString> &children )
{
  for ( const QString &child : children )
  {
    if ( QgsModelChildAlgorithmGraphicItem *item = childAlgorithmItem( child ) )
    {
      item->setOutdated();
    }
  }
}

void QgsModelGraphicsScene::registerWidgetContextGenerator( QgsProcessingWidgetContextGenerator *generator )
{
  mWidgetContextGenerator = generator;
}

void QgsModelGraphicsScene::highlightInputParameter( const QString &parameterName )
{
  for ( auto it = mParameterItems.constBegin(); it != mParameterItems.constEnd(); ++it )
  {
    it.value()->setHighlighted( it.key() == parameterName && !parameterName.isEmpty() );
  }
}

void QgsModelGraphicsScene::highlightChildAlgorithmOutput( const QString &childId, const QString &outputName )
{
  for ( auto it = mChildAlgorithmItems.constBegin(); it != mChildAlgorithmItems.constEnd(); ++it )
  {
    it.value()->setHighlighted( it.key() == childId && !childId.isEmpty() );
    it.value()->setHighlightedOutput( outputName );
  }
}

QgsModelParameterGraphicItem *QgsModelGraphicsScene::createParameterGraphicItem( QgsProcessingModelAlgorithm *model, QgsProcessingModelParameter *param ) const
{
  return new QgsModelParameterGraphicItem( param, model, nullptr );
}

QgsModelChildAlgorithmGraphicItem *QgsModelGraphicsScene::createChildAlgGraphicItem( QgsProcessingModelAlgorithm *model, QgsProcessingModelChildAlgorithm *child ) const
{
  return new QgsModelChildAlgorithmGraphicItem( child, model, nullptr );
}

QgsModelOutputGraphicItem *QgsModelGraphicsScene::createOutputGraphicItem( QgsProcessingModelAlgorithm *model, QgsProcessingModelOutput *output ) const
{
  return new QgsModelOutputGraphicItem( output, model, nullptr );
}

QgsModelCommentGraphicItem *QgsModelGraphicsScene::createCommentGraphicItem( QgsProcessingModelAlgorithm *model, QgsProcessingModelComment *comment, QgsModelComponentGraphicItem *parentItem ) const
{
  return new QgsModelCommentGraphicItem( comment, parentItem, model, nullptr );
}

QgsModelGroupBoxGraphicItem *QgsModelGraphicsScene::createGroupBoxGraphicItem( QgsProcessingModelAlgorithm *model, QgsProcessingModelGroupBox *box ) const
{
  return new QgsModelGroupBoxGraphicItem( box, model, nullptr );
}

void QgsModelGraphicsScene::createItems( QgsProcessingModelAlgorithm *model, QgsProcessingContext &context )
{
  // model group boxes
  const QList<QgsProcessingModelGroupBox> boxes = model->groupBoxes();
  mGroupBoxItems.clear();
  for ( const QgsProcessingModelGroupBox &box : boxes )
  {
    QgsModelGroupBoxGraphicItem *item = createGroupBoxGraphicItem( model, box.clone() );
    item->registerWidgetContextGenerator( mWidgetContextGenerator );
    addItem( item );
    item->setPos( box.position().x(), box.position().y() );
    mGroupBoxItems.insert( box.uuid(), item );
    connect( item, &QgsModelComponentGraphicItem::requestModelRepaint, this, &QgsModelGraphicsScene::rebuildRequired );
    connect( item, &QgsModelComponentGraphicItem::childAlgorithmDeleted, this, &QgsModelGraphicsScene::childAlgorithmDeleted );
    connect( item, &QgsModelComponentGraphicItem::changed, this, &QgsModelGraphicsScene::componentChanged );
    connect( item, &QgsModelComponentGraphicItem::aboutToChange, this, &QgsModelGraphicsScene::componentAboutToChange );
  }

  // model input parameters
  const QMap<QString, QgsProcessingModelParameter> params = model->parameterComponents();
  for ( auto it = params.constBegin(); it != params.constEnd(); ++it )
  {
    QgsModelParameterGraphicItem *item = createParameterGraphicItem( model, it.value().clone() );
    item->registerWidgetContextGenerator( mWidgetContextGenerator );
    addItem( item );
    item->setPos( it.value().position().x(), it.value().position().y() );
    mParameterItems.insert( it.value().parameterName(), item );
    connect( item, &QgsModelComponentGraphicItem::requestModelRepaint, this, &QgsModelGraphicsScene::rebuildRequired );
    connect( item, &QgsModelComponentGraphicItem::changed, this, &QgsModelGraphicsScene::componentChanged );
    connect( item, &QgsModelComponentGraphicItem::aboutToChange, this, &QgsModelGraphicsScene::componentAboutToChange );

    addCommentItemForComponent( model, it.value(), item );
  }

  // input dependency arrows
  for ( auto it = params.constBegin(); it != params.constEnd(); ++it )
  {
    const QgsProcessingParameterDefinition *parameterDef = model->parameterDefinition( it.key() );
    const QStringList parameterLinks = parameterDef->dependsOnOtherParameters();
    for ( const QString &otherName : parameterLinks )
    {
      if ( mParameterItems.contains( it.key() ) && mParameterItems.contains( otherName ) )
      {
        auto arrow = std::make_unique<QgsModelArrowItem>( mParameterItems.value( otherName ), QgsModelArrowItem::Marker::Circle, mParameterItems.value( it.key() ), QgsModelArrowItem::Marker::ArrowHead );
        arrow->setPenStyle( Qt::DotLine );
        addItem( arrow.release() );
      }
    }
  }

  // child algorithms
  const QMap<QString, QgsProcessingModelChildAlgorithm> childAlgs = model->childAlgorithms();
  for ( auto it = childAlgs.constBegin(); it != childAlgs.constEnd(); ++it )
  {
    QgsModelChildAlgorithmGraphicItem *item = createChildAlgGraphicItem( model, it.value().clone() );
    item->registerWidgetContextGenerator( mWidgetContextGenerator );
    addItem( item );
    item->setPos( it.value().position().x(), it.value().position().y() );

    const QString childId = it.value().childId();
    mChildAlgorithmItems.insert( childId, item );
    connect( item, &QgsModelComponentGraphicItem::requestModelRepaint, this, &QgsModelGraphicsScene::rebuildRequired );
    connect( item, &QgsModelComponentGraphicItem::changed, this, &QgsModelGraphicsScene::componentChanged );
    connect( item, &QgsModelComponentGraphicItem::aboutToChange, this, &QgsModelGraphicsScene::componentAboutToChange );
    connect( item, &QgsModelChildAlgorithmGraphicItem::childAlgorithmDeleted, this, [this, childId] { emit childAlgorithmDeleted( childId ); } );
    connect( item, &QgsModelChildAlgorithmGraphicItem::runFromHere, this, [this, childId] { emit runFromChild( childId ); } );
    connect( item, &QgsModelChildAlgorithmGraphicItem::runSelected, this, &QgsModelGraphicsScene::runSelected );
    connect( item, &QgsModelChildAlgorithmGraphicItem::showPreviousResults, this, [this, childId] { emit showChildAlgorithmOutputs( childId ); } );
    connect( item, &QgsModelChildAlgorithmGraphicItem::showLog, this, [this, childId] { emit showChildAlgorithmLog( childId ); } );

    addCommentItemForComponent( model, it.value(), item );
  }

  // arrows linking child algorithms
  for ( auto it = childAlgs.constBegin(); it != childAlgs.constEnd(); ++it )
  {
    int topIdx = 0;
    int bottomIdx = 0;
    if ( !it.value().algorithm() )
      continue;

    const QgsProcessingParameterDefinitions parameters = it.value().algorithm()->parameterDefinitions();
    for ( const QgsProcessingParameterDefinition *parameter : parameters )
    {
      if ( !( parameter->flags() & Qgis::ProcessingParameterFlag::Hidden ) )
      {
        QList<QgsProcessingModelChildParameterSource> sources;
        if ( it.value().parameterSources().contains( parameter->name() ) )
          sources = it.value().parameterSources()[parameter->name()];
        for ( const QgsProcessingModelChildParameterSource &source : std::as_const( sources ) )
        {
          const QList<LinkSource> sourceItems = linkSourcesForParameterValue( model, QVariant::fromValue( source ), it.value().childId(), context );
          for ( const LinkSource &link : sourceItems )
          {
            if ( !link.item )
              continue;
            QgsModelArrowItem *arrow = nullptr;
            if ( link.linkIndex == -1 )
            {
              arrow = new QgsModelArrowItem(
                link.item,
                QgsModelArrowItem::Marker::NoMarker,
                mChildAlgorithmItems.value( it.value().childId() ),
                parameter->isDestination() ? Qt::BottomEdge : Qt::TopEdge,
                parameter->isDestination() ? bottomIdx : topIdx,
                QgsModelArrowItem::Marker::Circle
              );
            }
            else
            {
              arrow = new QgsModelArrowItem(
                link.item,
                link.edge,
                link.linkIndex,
                true,
                QgsModelArrowItem::Marker::NoMarker,
                mChildAlgorithmItems.value( it.value().childId() ),
                parameter->isDestination() ? Qt::BottomEdge : Qt::TopEdge,
                parameter->isDestination() ? bottomIdx : topIdx,
                true,
                QgsModelArrowItem::Marker::NoMarker
              );
            }
            addItem( arrow );

            const QString layerId = mLastResult.childResults().value( it.value().childId() ).inputs().value( parameter->name() ).toString();
            addFeatureCountItemForArrow( arrow, layerId );


            // For the dataviewer button we actually need the name of the parent child algorithm
            QMap<QString, QgsProcessingModelChildParameterSources> childParams = mModel->childAlgorithm( ( it.value().childId() ) ).parameterSources();
            QMap<QString, QgsProcessingModelChildParameterSources>::const_iterator paramIt = childParams.constBegin();
            for ( ; paramIt != childParams.constEnd(); ++paramIt )
            {
              const auto constValue = paramIt.value();
              for ( const QgsProcessingModelChildParameterSource &source : constValue )
              {
                switch ( source.source() )
                {
                  case Qgis::ProcessingModelChildParameterSource::ChildOutput:
                  {
                    if ( paramIt.key() == parameter->name() )
                    {
                      addDataViewerButtonForArrow( arrow, source.outputChildId(), source.outputName() );
                      break;
                    }
                    break;
                  }
                  case Qgis::ProcessingModelChildParameterSource::ModelParameter:
                  case Qgis::ProcessingModelChildParameterSource::StaticValue:
                  case Qgis::ProcessingModelChildParameterSource::Expression:
                  case Qgis::ProcessingModelChildParameterSource::ExpressionText:
                  case Qgis::ProcessingModelChildParameterSource::ModelOutput:
                    break;
                }
              }
            }
          }
        }
        if ( parameter->isDestination() )
          bottomIdx++;
        else
          topIdx++;
      }
    }
    const QList<QgsProcessingModelChildDependency> dependencies = it.value().dependencies();
    for ( const QgsProcessingModelChildDependency &depend : dependencies )
    {
      if ( depend.conditionalBranch.isEmpty() || !model->childAlgorithm( depend.fromChildId ).algorithm() )
      {
        addItem(
          new QgsModelArrowItem( mChildAlgorithmItems.value( depend.fromChildId ), QgsModelArrowItem::Marker::Circle, mChildAlgorithmItems.value( it.value().childId() ), QgsModelArrowItem::Marker::ArrowHead )
        );
      }
      else
      {
        // find branch link point
        const QgsProcessingOutputDefinitions outputs = model->childAlgorithm( depend.fromChildId ).algorithm()->outputDefinitions();
        int i = 0;
        bool found = false;
        for ( const QgsProcessingOutputDefinition *output : outputs )
        {
          if ( output->name() == depend.conditionalBranch )
          {
            found = true;
            break;
          }
          i++;
        }
        if ( found )
          addItem(
            new QgsModelArrowItem( mChildAlgorithmItems.value( depend.fromChildId ), Qt::BottomEdge, i, QgsModelArrowItem::Marker::Circle, mChildAlgorithmItems.value( it.value().childId() ), QgsModelArrowItem::Marker::ArrowHead )
          );
      }
    }
  }

  // and finally the model outputs
  for ( auto it = childAlgs.constBegin(); it != childAlgs.constEnd(); ++it )
  {
    const QMap<QString, QgsProcessingModelOutput> outputs = it.value().modelOutputs();
    QMap<QString, QgsModelOutputGraphicItem *> outputItems;

    // offsets from algorithm item needed to correctly place output items
    // which does not have valid position assigned (https://github.com/qgis/QGIS/issues/48132)
    QgsProcessingModelComponent *algItem = mChildAlgorithmItems[it.value().childId()]->component();
    const double outputOffsetX = algItem->size().width();
    double outputOffsetY = 1.5 * algItem->size().height();

    for ( auto outputIt = outputs.constBegin(); outputIt != outputs.constEnd(); ++outputIt )
    {
      QgsModelOutputGraphicItem *item = createOutputGraphicItem( model, outputIt.value().clone() );
      item->registerWidgetContextGenerator( mWidgetContextGenerator );
      addItem( item );
      connect( item, &QgsModelComponentGraphicItem::requestModelRepaint, this, &QgsModelGraphicsScene::rebuildRequired );
      connect( item, &QgsModelComponentGraphicItem::changed, this, &QgsModelGraphicsScene::componentChanged );
      connect( item, &QgsModelComponentGraphicItem::aboutToChange, this, &QgsModelGraphicsScene::componentAboutToChange );

      // if output added not at the same time as algorithm then it does not have
      // valid position and will be placed at (0,0). We need to calculate better position.
      // See https://github.com/qgis/QGIS/issues/48132.
      QPointF pos = outputIt.value().position();
      if ( pos.isNull() )
      {
        pos = algItem->position() + QPointF( outputOffsetX, outputOffsetY );
        outputOffsetY += 1.5 * outputIt.value().size().height();
      }
      int idx = -1;
      int i = 0;
      // find the actual index of the linked output from the child algorithm it comes from
      if ( it.value().algorithm() )
      {
        const QgsProcessingOutputDefinitions sourceChildAlgOutputs = it.value().algorithm()->outputDefinitions();
        for ( const QgsProcessingOutputDefinition *childAlgOutput : sourceChildAlgOutputs )
        {
          if ( childAlgOutput->name() == outputIt.value().childOutputName() )
          {
            idx = i;
            break;
          }
          i++;
        }
      }

      item->setPos( pos );
      item->component()->setPosition( pos );
      outputItems.insert( outputIt.value().childOutputName(), item );
      QgsModelArrowItem *arrow = new QgsModelArrowItem( mChildAlgorithmItems[it.value().childId()], Qt::BottomEdge, idx, QgsModelArrowItem::Marker::Circle, item, QgsModelArrowItem::Marker::Circle );
      addItem( arrow );

      QString layerId = mLastResult.childResults().value( it.value().childId() ).outputs().value( outputIt.value().childOutputName() ).toString();
      addFeatureCountItemForArrow( arrow, layerId );
      addDataViewerButtonForArrow( arrow, it.value().childId(), outputIt.value().childOutputName() );

      addCommentItemForComponent( model, outputIt.value(), item );
    }
    mOutputItems.insert( it.value().childId(), outputItems );
  }

  // update last results -- this MUST happen after all arrows have been created
  for ( auto it = childAlgs.constBegin(); it != childAlgs.constEnd(); ++it )
  {
    const QString childId = it.value().childId();
    if ( QgsModelChildAlgorithmGraphicItem *item = childAlgorithmItem( it.key() ) )
    {
      item->setResults( mLastResult.childResults().value( childId ) );
    }
  }
}

QList<QgsModelComponentGraphicItem *> QgsModelGraphicsScene::selectedComponentItems()
{
  QList<QgsModelComponentGraphicItem *> componentItemList;

  const QList<QGraphicsItem *> graphicsItemList = selectedItems();
  for ( QGraphicsItem *item : graphicsItemList )
  {
    if ( QgsModelComponentGraphicItem *componentItem = dynamic_cast<QgsModelComponentGraphicItem *>( item ) )
    {
      componentItemList.push_back( componentItem );
    }
  }

  return componentItemList;
}

QgsModelComponentGraphicItem *QgsModelGraphicsScene::componentItemAt( QPointF position ) const
{
  //get a list of items which intersect the specified position, in descending z order
  const QList<QGraphicsItem *> itemList = items( position, Qt::IntersectsItemShape, Qt::DescendingOrder );

  for ( QGraphicsItem *graphicsItem : itemList )
  {
    if ( QgsModelComponentGraphicItem *componentItem = dynamic_cast<QgsModelComponentGraphicItem *>( graphicsItem ) )
    {
      return componentItem;
    }
  }
  return nullptr;
}

QgsModelGroupBoxGraphicItem *QgsModelGraphicsScene::groupBoxItem( const QString &uuid )
{
  return mGroupBoxItems.value( uuid );
}

QgsModelChildAlgorithmGraphicItem *QgsModelGraphicsScene::childAlgorithmItem( const QString &childId )
{
  return mChildAlgorithmItems.value( childId );
}

void QgsModelGraphicsScene::resetChildAlgorithmItems( const QSet<QString> &childAlgorithmSubset )
{
  if ( !childAlgorithmSubset.isEmpty() )
  {
    for ( const QString &childId : childAlgorithmSubset )
    {
      if ( QgsModelChildAlgorithmGraphicItem *item = childAlgorithmItem( childId ) )
      {
        item->setResults( QgsProcessingModelChildAlgorithmResult() );
      }
    }
  }
  else
  {
    for ( auto it = mChildAlgorithmItems.constBegin(); it != mChildAlgorithmItems.constEnd(); ++it )
    {
      it.value()->setResults( QgsProcessingModelChildAlgorithmResult() );
    }
  }
}

QgsModelParameterGraphicItem *QgsModelGraphicsScene::parameterItem( const QString &name )
{
  return mParameterItems.value( name );
}

QgsModelOutputGraphicItem *QgsModelGraphicsScene::outputItem( const QString &childId, const QString &childOutputName )
{
  auto it = mOutputItems.constFind( childId );
  if ( it == mOutputItems.constEnd() )
    return nullptr;

  auto outputIt = it->constFind( childOutputName );
  if ( outputIt == it->constEnd() )
    return nullptr;

  return outputIt.value();
}

void QgsModelGraphicsScene::selectAll()
{
  //select all items in scene
  QgsModelComponentGraphicItem *focusedItem = nullptr;
  const QList<QGraphicsItem *> itemList = items();
  for ( QGraphicsItem *graphicsItem : itemList )
  {
    if ( QgsModelComponentGraphicItem *componentItem = dynamic_cast<QgsModelComponentGraphicItem *>( graphicsItem ) )
    {
      componentItem->setSelected( true );
      if ( !focusedItem )
        focusedItem = componentItem;
    }
  }
  emit selectedItemChanged( focusedItem );
}

void QgsModelGraphicsScene::deselectAll()
{
  //we can't use QGraphicsScene::clearSelection, as that emits no signals
  //and we don't know which items are being deselected
  //instead, do the clear selection manually...
  const QList<QGraphicsItem *> selectedItemList = selectedItems();
  for ( QGraphicsItem *item : selectedItemList )
  {
    if ( QgsModelComponentGraphicItem *componentItem = dynamic_cast<QgsModelComponentGraphicItem *>( item ) )
    {
      componentItem->setSelected( false );
    }
  }
  emit selectedItemChanged( nullptr );
}

void QgsModelGraphicsScene::setSelectedItem( QgsModelComponentGraphicItem *item )
{
  whileBlocking( this )->deselectAll();
  if ( item )
  {
    item->setSelected( true );
  }
  emit selectedItemChanged( item );
}

void QgsModelGraphicsScene::setLastRunResult( const QgsProcessingModelResult &result, QgsProcessingContext &context )
{
  mLastResult = result;

  const auto childResults = mLastResult.childResults();
  for ( auto it = childResults.constBegin(); it != childResults.constEnd(); ++it )
  {
    if ( QgsModelChildAlgorithmGraphicItem *item = mChildAlgorithmItems.value( it.key() ) )
    {
      item->setResults( it.value() );
    }
  }

  mLastResultCount.clear();
  // Match inputs and outputs to corresponding layer and get feature counts if possible
  for ( auto it = childResults.constBegin(); it != childResults.constEnd(); ++it )
  {
    QVariantMap inputs = childResults.value( it.key() ).inputs();
    for ( auto inputIt = inputs.constBegin(); inputIt != inputs.constEnd(); inputIt++ )
    {
      if ( QgsMapLayer *resultMapLayer = QgsProcessingUtils::mapLayerFromString( inputs.value( inputIt.key() ).toString(), context, false ) )
      {
        QgsVectorLayer *vl = qobject_cast<QgsVectorLayer *>( resultMapLayer );
        if ( vl && vl->featureCount() >= 0 )
        {
          mLastResultCount.insert( inputs.value( inputIt.key() ).toString(), vl->featureCount() );
        }
      }
    }

    QVariantMap outputs = childResults.value( it.key() ).outputs();
    for ( auto outputIt = outputs.constBegin(); outputIt != outputs.constEnd(); outputIt++ )
    {
      if ( QgsMapLayer *resultMapLayer = QgsProcessingUtils::mapLayerFromString( outputs.value( outputIt.key() ).toString(), context, false ) )
      {
        QgsVectorLayer *vl = qobject_cast<QgsVectorLayer *>( resultMapLayer );
        if ( vl && vl->featureCount() >= 0 )
        {
          mLastResultCount.insert( outputs.value( outputIt.key() ).toString(), vl->featureCount() );
        }
      }
    }
  }

  emit requestRebuildRequired();
}

QList<QgsModelGraphicsScene::LinkSource> QgsModelGraphicsScene::linkSourcesForParameterValue(
  QgsProcessingModelAlgorithm *model, const QVariant &value, const QString &childId, QgsProcessingContext &context
) const
{
  QList<QgsModelGraphicsScene::LinkSource> res;
  if ( value.userType() == QMetaType::Type::QVariantList )
  {
    const QVariantList list = value.toList();
    for ( const QVariant &v : list )
      res.append( linkSourcesForParameterValue( model, v, childId, context ) );
  }
  else if ( value.userType() == QMetaType::Type::QStringList )
  {
    const QStringList list = value.toStringList();
    for ( const QString &v : list )
      res.append( linkSourcesForParameterValue( model, v, childId, context ) );
  }
  else if ( value.userType() == qMetaTypeId<QgsProcessingModelChildParameterSource>() )
  {
    const QgsProcessingModelChildParameterSource source = value.value<QgsProcessingModelChildParameterSource>();
    switch ( source.source() )
    {
      case Qgis::ProcessingModelChildParameterSource::ModelParameter:
      {
        LinkSource l;
        l.item = mParameterItems.value( source.parameterName() );
        l.edge = Qt::BottomEdge;
        l.linkIndex = 0;

        res.append( l );
        break;
      }
      case Qgis::ProcessingModelChildParameterSource::ChildOutput:
      {
        if ( !model->childAlgorithm( source.outputChildId() ).algorithm() )
          break;

        const QgsProcessingOutputDefinitions outputs = model->childAlgorithm( source.outputChildId() ).algorithm()->outputDefinitions();
        int i = 0;
        for ( const QgsProcessingOutputDefinition *output : outputs )
        {
          if ( output->name() == source.outputName() )
            break;
          i++;
        }
        if ( mChildAlgorithmItems.contains( source.outputChildId() ) )
        {
          LinkSource l;
          l.item = mChildAlgorithmItems.value( source.outputChildId() );
          l.edge = Qt::BottomEdge;

          // do sanity check of linked index
          if ( i >= model->childAlgorithm( source.outputChildId() ).algorithm()->outputDefinitions().length() )
          {
            QString short_message = tr( "Check output links for alg: %1" ).arg( model->childAlgorithm( source.outputChildId() ).algorithm()->name() );
            QString long_message = tr( "Cannot link output for alg: %1" ).arg( model->childAlgorithm( source.outputChildId() ).algorithm()->name() );
            QString title( tr( "Algorithm link error" ) );
            if ( messageBar() )
              showWarning( const_cast<QString &>( short_message ), const_cast<QString &>( title ), const_cast<QString &>( long_message ) );
            else
              QgsMessageLog::logMessage( long_message, "QgsModelGraphicsScene", Qgis::MessageLevel::Warning, true );
            break;
          }

          l.linkIndex = i;
          res.append( l );
        }

        break;
      }

      case Qgis::ProcessingModelChildParameterSource::Expression:
      {
        const QMap<QString, QgsProcessingModelAlgorithm::VariableDefinition> variables = model->variablesForChildAlgorithm( childId, &context );
        const QgsExpression exp( source.expression() );
        const QSet<QString> vars = exp.referencedVariables();
        for ( const QString &v : vars )
        {
          if ( variables.contains( v ) )
          {
            res.append( linkSourcesForParameterValue( model, QVariant::fromValue( variables.value( v ).source ), childId, context ) );
          }
        }
        break;
      }

      case Qgis::ProcessingModelChildParameterSource::StaticValue:
      case Qgis::ProcessingModelChildParameterSource::ExpressionText:
      case Qgis::ProcessingModelChildParameterSource::ModelOutput:
        break;
    }
  }
  return res;
}

void QgsModelGraphicsScene::addCommentItemForComponent( QgsProcessingModelAlgorithm *model, const QgsProcessingModelComponent &component, QgsModelComponentGraphicItem *parentItem )
{
  if ( mFlags & FlagHideComments || !component.comment() || component.comment()->description().isEmpty() )
    return;

  QgsModelComponentGraphicItem *commentItem = createCommentGraphicItem( model, component.comment()->clone(), parentItem );
  commentItem->registerWidgetContextGenerator( mWidgetContextGenerator );
  commentItem->setPos( component.comment()->position().x(), component.comment()->position().y() );
  addItem( commentItem );
  connect( commentItem, &QgsModelComponentGraphicItem::requestModelRepaint, this, &QgsModelGraphicsScene::rebuildRequired );
  connect( commentItem, &QgsModelComponentGraphicItem::changed, this, &QgsModelGraphicsScene::componentChanged );
  connect( commentItem, &QgsModelComponentGraphicItem::aboutToChange, this, &QgsModelGraphicsScene::componentAboutToChange );

  auto arrow = std::make_unique<QgsModelArrowItem>( parentItem, QgsModelArrowItem::Circle, commentItem, QgsModelArrowItem::Circle );
  arrow->setPenStyle( Qt::DotLine );
  addItem( arrow.release() );
}


void QgsModelGraphicsScene::addFeatureCountItemForArrow( QgsModelArrowItem *arrow, const QString &layerId )
{
  if ( mFlags & FlagHideFeatureCount )
  {
    arrow->setShowBadge( false );
    return;
  }

  if ( !mLastResultCount.contains( layerId ) )
  {
    arrow->setShowBadge( false );
    return;
  }

  arrow->setShowBadge( true );
  if ( QgsModelDesignerArrowBadgeItem *badge = arrow->badgeItem() )
  {
    badge->setValue( mLastResultCount.value( layerId ) );
  }
}

void QgsModelGraphicsScene::addDataViewerButtonForArrow( QgsModelArrowItem *arrow, const QString &childId, const QString &paramOrOutputName )
{
  if ( !( mLastResult.childResults().value( childId ).inputs().contains( paramOrOutputName ) || mLastResult.childResults().value( childId ).outputs().contains( paramOrOutputName ) ) )
  {
    return;
  }

  arrow->setDataViewerButton( childId, paramOrOutputName );
  connect( arrow, &QgsModelArrowItem::showDataViewerDock, this, &QgsModelGraphicsScene::showDataViewerDock );
}

QgsMessageBar *QgsModelGraphicsScene::messageBar() const
{
  return mMessageBar;
}

void QgsModelGraphicsScene::setMessageBar( QgsMessageBar *messageBar )
{
  mMessageBar = messageBar;
}

void QgsModelGraphicsScene::showWarning( const QString &shortMessage, const QString &title, const QString &longMessage, Qgis::MessageLevel level ) const
{
  QgsMessageBarItem *messageWidget = QgsMessageBar::createMessage( QString(), shortMessage );
  QPushButton *detailsButton = new QPushButton( tr( "Details" ) );
  connect( detailsButton, &QPushButton::clicked, detailsButton, [detailsButton, title, longMessage] {
    QgsMessageViewer *dialog = new QgsMessageViewer( detailsButton );
    dialog->setTitle( title );
    dialog->setMessage( longMessage, Qgis::StringFormat::Html );
    dialog->showMessage();
  } );
  messageWidget->layout()->addWidget( detailsButton );
  mMessageBar->clearWidgets();
  mMessageBar->pushWidget( messageWidget, level, 0 );
}

void QgsModelGraphicsScene::requestRebuildRequired()
{
  emit rebuildRequired();
}

///@endcond
