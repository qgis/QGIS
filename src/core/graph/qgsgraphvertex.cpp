/***************************************************************************
  qgsgraphvertex.cpp
  --------------------------------------
  Date                 : 2011-04-01
  Copyright            : (C) 2010 by Yakushev Sergey
  Email                : YakushevS <at> list.ru
****************************************************************************
*                                                                          *
*   This program is free software; you can redistribute it and/or modify   *
*   it under the terms of the GNU General Public License as published by   *
*   the Free Software Foundation; either version 2 of the License, or      *
*   (at your option) any later version.                                    *
*                                                                          *
***************************************************************************/

#include "qgsgraphvertex.h"

#include <QSet>

QgsGraphVertex::QgsGraphVertex( qsizetype id )
  : mId( id )
{}

QgsGraphVertex::QgsGraphVertex( const QgsPointXY &point, qsizetype id )
  : mId( id )
  , mCoordinate( point )
{}

QList<qsizetype> QgsGraphVertex::incomingEdges() const
{
  return mIncomingEdges;
}

QList<qsizetype> QgsGraphVertex::outgoingEdges() const
{
  return mOutgoingEdges;
}

QgsPointXY QgsGraphVertex::point() const
{
  return mCoordinate;
}
