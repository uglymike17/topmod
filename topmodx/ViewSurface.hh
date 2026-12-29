/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#ifndef _VIEW_SURFACE_HH_
#define _VIEW_SURFACE_HH_

#include <QImage>

class QOpenGLContext;
class QWidget;

/*!
	\file ViewSurface.hh
	\brief The widget that a GLWidget draws on: it covers the view, and only draws

	The surface asks the view for the scene when it is painted. The mouse, the picking,
	the camera and what QPainter draws are in GLWidget, once for all surfaces.
*/

class ViewSurface {
public :
	virtual ~ViewSurface() {}
	virtual QWidget *widget() = 0;
	virtual bool isValid() const = 0; //!< Whether it has drawn, or can
	virtual QImage grab() = 0;        //!< Draws it now, with everything on top of the model
	// Only for OpenGL
	virtual void makeCurrent() {}
	virtual void doneCurrent() {}
	virtual QOpenGLContext *context() const { return nullptr; }
};

#endif /* _VIEW_SURFACE_HH_ */
