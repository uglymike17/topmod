/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#ifndef _FACE_TRIANGLES_HH_
#define _FACE_TRIANGLES_HH_

#include <vector>

#include <Vector3d.hh>

/*!
	\file FaceTriangles.hh
	\brief Splits a face into triangles, for the picking and for the drawing
*/

//! Splits the face with these corners into triangles: three numbers of corners for
//! each, in the direction of the face. There are always two triangles less than
//! corners.
/*!
	A flat face with corners that point inwards is split along lines inside it. That
	includes a face with holes, each joined to the outline or to another hole by an
	edge that is used twice, as Insert Edge between two faces makes them: the
	triangles leave the holes open. Any other face is split as OpenGL does with a
	convex one, all triangles from its first corner: that is right when it is convex,
	and all that can be done when it isn't flat, crosses itself or has no area.
*/
void splitFace(const std::vector<Vector3d>& corners, std::vector<int>& triangles);

#endif /* _FACE_TRIANGLES_HH_ */
