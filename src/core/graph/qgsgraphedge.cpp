/***************************************************************************
  qgsgraphedge.cpp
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

#include "qgsgraphedge.h"

QgsGraphEdge::QgsGraphEdge( qsizetype id, qsizetype fromVertex, qsizetype toVertex, const QgsGeometry &geometry )
  : mId( id )
  , mFromIdx( fromVertex )
  , mToIdx( toVertex )
  , mGeometry( geometry )
{}

QVariant QgsGraphEdge::cost( int i ) const
{
  return mStrategies[i];
}

QVector<QVariant> QgsGraphEdge::strategies() const
{
  return mStrategies;
}

qsizetype QgsGraphEdge::fromVertex() const
{
  return mFromIdx;
}

qsizetype QgsGraphEdge::toVertex() const
{
  return mToIdx;
}
