/***************************************************************************
  qgs3dmaptool.h
  --------------------------------------
  Date                 : Sep 2018
  Copyright            : (C) 2018 by Martin Dobias
  Email                : wonder dot sk at gmail dot com
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef QGS3DMAPTOOL_H
#define QGS3DMAPTOOL_H

#include "qgis_3d.h"
#include "qgis_sip.h"

#include <QObject>
#include <QPointer>

class Qgs3DMapCanvas;
class QAction;
class QMouseEvent;
class QKeyEvent;
class QWheelEvent;


/**
 * \ingroup qgis_3d
 * \brief Base class for map tools operating on 3D map canvas.
 * \since QGIS 4.0 (since QGIS 3.36 in QGIS_3D library, since QGIS 3.4 in QGIS_APP library)
 */
class _3D_EXPORT Qgs3DMapTool : public QObject
{
    Q_OBJECT

  public:
    //! Base constructor for a Qgs3DMapTool for the specified \a canvas
    Qgs3DMapTool( Qgs3DMapCanvas *canvas );

    //! Destructor
    ~Qgs3DMapTool() override;

    //! Reimplement to handle mouse \a event forwarded by the parent Qgs3DMapCanvas
    virtual void mousePressEvent( QMouseEvent *event );
    //! Reimplement to handle mouse release \a event forwarded by the parent Qgs3DMapCanvas
    virtual void mouseReleaseEvent( QMouseEvent *event );
    //! Reimplement to handle mouse move \a event forwarded by the parent Qgs3DMapCanvas
    virtual void mouseMoveEvent( QMouseEvent *event );
    //! Reimplement to handle key press \a event forwarded by the parent Qgs3DMapCanvas
    virtual void keyPressEvent( QKeyEvent *event );
    //! Reimplement to handle key release \a event forwarded by the parent Qgs3DMapCanvas
    virtual void keyReleaseEvent( QKeyEvent *event );
    //! Reimplement to handle mouse wheel \a event forwarded by the parent Qgs3DMapCanvas
    virtual void mouseWheelEvent( QWheelEvent *event );

    /**
     * Shortcut events coming from the application for overriding. The default
     * implementation does nothing. Returns whether the event was handled by
     * the tool and should not be propagated further.
     *
     * \since QGIS 4.4.1
     */
    virtual bool shortcutEvent( QKeyEvent *event SIP_DISALLOWNONE );

    //! Called when set as currently active map tool
    virtual void activate();

    //! Called when map tool is being deactivated
    virtual void deactivate();

    //! Mouse cursor to be used when the tool is active
    virtual QCursor cursor() const;

    //! Returns the parent Qgs3DMapCanvas
    Qgs3DMapCanvas *canvas();

    /**
     * Use this to associate a QAction to this maptool. Then when the setMapTool
     * method of Qgs3DMapCanvas is called the action state will be set to checked.
     * Usually this will cause e.g. a toolbutton to appear pressed in and
     * the previously used toolbutton to pop out.
     *
     * \since QGIS 4.4.1
     */
    void setAction( QAction *action );

    /**
     * Returns the action associated with the map tool, or ``None`` if no action is associated.
     *
     * \since QGIS 4.4.1
     */
    QAction *action() const;

  private slots:
    //! Called when canvas's map setting is changed
    virtual void onMapSettingsChanged();

    //! clear pointer when action is destroyed
    void actionDestroyed();

  protected:
    QPointer<Qgs3DMapCanvas> mCanvas;

    /**
     * Optional pointer to an action that will be checked on map tool activation
     * and unchecked on map tool deactivation.
     */
    QAction *mAction = nullptr;
};

#endif // QGS3DMAPTOOL_H
