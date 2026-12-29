/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#ifndef _VIEW_DRAWING_HH_
#define _VIEW_DRAWING_HH_

#include <vector>

#include <QColor>

#include <DLFLObject.hh>

#include "Camera3.hh"
#include "DLFLLocator.hh"
#include "DLFLRenderer.hh"
#include "TMPatchObject.hh"

/*!
	\file ViewDrawing.hh
	\brief How the 3D view is drawn, and how the mouse finds what it points at

	GLWidget does both through this interface, so that the new drawing (ShaderDrawing)
	and the old one (FixedDrawing) can stand beside each other, and
	tests/drawing_tests.cc can compare them. What is drawn with QPainter on top of
	the scene, such as the IDs, stays in GLWidget.
*/

//! What the view shows, and from where. The selected elements are in the object.
struct ViewScene {
	DLFLObjectPtr object;
	TMPatchObjectPtr patchObject;     //!< its curved patches, or NULL
	DLFLRendererPtr renderer;         //!< which of the renderers, with its colors and line widths
	bool showObject;
	PerspCamera *camera;
	int width, height;                //!< of the view, in the units of Qt
	double pixelRatio;                //!< device pixels for each of those units
	QColor background;
	bool showAxes;                    //!< the long ones through the origin
	bool smoothLines;
	DLFLLocatorPtr selectedLocator;   //!< the axes at a vertex that is being moved, or NULL
	DLFLLocatorPtr locator;           //!< the one that pickAxes looks at
	QColor selectedVertexColor, selectedEdgeColor, selectedFaceColor;
	double selectedVertexThickness, selectedEdgeThickness;
	bool onlyCameraMoved;             //!< since the last picture: the rest needn't be looked at again
};

//! A rectangle of the view: its middle, with y upwards from the bottom, and its size
struct PickArea { int x, y, width, height; };

//! Something inside a PickArea, and how deep: 0 is nearest
template <class T> struct PickHit { unsigned int depth; T item; };

class ViewDrawing {
public :
	virtual ~ViewDrawing() {}

	// All of these are called with the OpenGL context of the view current

	//! Before anything else, and again if the view gets another OpenGL context
	virtual void initialize(const ViewScene& scene) = 0;
	//! The background, the object, and what is selected
	virtual void draw(const ViewScene& scene) = 0;
	//! The small axes in the bottom left corner, on top of all else
	virtual void drawAxisIndicator(const ViewScene& scene) = 0;
	//! Whether the object is still as the last picture shows it, for a drawing that
	//! keeps what it draws
	virtual bool isCurrent(const ViewScene& scene) { return true; }
	//! Frees what OpenGL keeps for it, before the context goes away
	virtual void release() {}

	// Everything inside the area, hidden behind something else or not, in the
	// order of the lists of the object
	virtual std::vector<PickHit<DLFLVertexPtr>> pickVertices(const ViewScene& scene, const PickArea& area) = 0;
	virtual std::vector<PickHit<DLFLEdgePtr>> pickEdges(const ViewScene& scene, const PickArea& area) = 0;
	//! With frontOnly, without the faces that are turned away
	virtual std::vector<PickHit<DLFLFacePtr>> pickFaces(const ViewScene& scene, const PickArea& area, bool frontOnly) = 0;
	//! The corners of this face
	virtual std::vector<PickHit<DLFLFaceVertexPtr>> pickCorners(const ViewScene& scene, const PickArea& area, DLFLFacePtr face) = 0;
	//! The axes of scene.locator: 0, 1 and 2 for x, y and z
	virtual std::vector<PickHit<int>> pickAxes(const ViewScene& scene, const PickArea& area) = 0;
};

#endif /* _VIEW_DRAWING_HH_ */
