/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#ifndef _FIXED_DRAWING_HH_
#define _FIXED_DRAWING_HH_

#include <functional>

#include "ViewDrawing.hh"

/*!
	\file FixedDrawing.hh
	\brief Draws and picks with the fixed functions of OpenGL 2.1: glBegin and GL_SELECT
*/

class FixedDrawing : public ViewDrawing {
public :
	void initialize(const ViewScene& scene) override;
	void draw(const ViewScene& scene) override;
	void drawAxisIndicator(const ViewScene& scene) override;

	std::vector<PickHit<DLFLVertexPtr>> pickVertices(const ViewScene& scene, const PickArea& area) override;
	std::vector<PickHit<DLFLEdgePtr>> pickEdges(const ViewScene& scene, const PickArea& area) override;
	std::vector<PickHit<DLFLFacePtr>> pickFaces(const ViewScene& scene, const PickArea& area, bool frontOnly) override;
	std::vector<PickHit<DLFLFaceVertexPtr>> pickCorners(const ViewScene& scene, const PickArea& area, DLFLFacePtr face) override;
	std::vector<PickHit<int>> pickAxes(const ViewScene& scene, const PickArea& area) override;

private :
	void drawSelected(const ViewScene& scene);
	//! What drawNamed draws inside the area: the numbers it gave to glLoadName
	std::vector<PickHit<int>> pick(const ViewScene& scene, const PickArea& area, const std::function<void()>& drawNamed);
};

#endif /* _FIXED_DRAWING_HH_ */
