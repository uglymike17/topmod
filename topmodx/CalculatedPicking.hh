/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#ifndef _CALCULATED_PICKING_HH_
#define _CALCULATED_PICKING_HH_

#include "FixedDrawing.hh"

/*!
	\file CalculatedPicking.hh
	\brief Finds what the mouse points at from the camera and the model, without OpenGL

	The results are those of the selection mode of OpenGL, which FixedDrawing uses,
	but for faces with corners that point inwards: these are only found where they
	are, not in their notches. As before, it looks at the model where its points say
	it is, without the transformation of the object.

	It draws as FixedDrawing. ShaderDrawing, which TopMod27 draws with unless it can't,
	picks in the same way. The picking of FixedDrawing is still there for
	tests/drawing_tests.cc to compare.
*/

class CalculatedPicking : public FixedDrawing {
public :
	std::vector<PickHit<DLFLVertexPtr>> pickVertices(const ViewScene& scene, const PickArea& area) override;
	std::vector<PickHit<DLFLEdgePtr>> pickEdges(const ViewScene& scene, const PickArea& area) override;
	std::vector<PickHit<DLFLFacePtr>> pickFaces(const ViewScene& scene, const PickArea& area, bool frontOnly) override;
	std::vector<PickHit<DLFLFaceVertexPtr>> pickCorners(const ViewScene& scene, const PickArea& area, DLFLFacePtr face) override;
	std::vector<PickHit<int>> pickAxes(const ViewScene& scene, const PickArea& area) override;
};

#endif /* _CALCULATED_PICKING_HH_ */
