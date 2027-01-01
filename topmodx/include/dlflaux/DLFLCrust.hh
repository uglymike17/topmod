/*
*
* ***** BEGIN GPL LICENSE BLOCK *****
*
* This program is free software; you can redistribute it and/or
* modify it under the terms of the GNU General Public License
* as published by the Free Software Foundation; either version 2
* of the License, or (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program; if not, write to the Free Software  Foundation,
* Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
*
* The Original Code is Copyright (C) 2005 by xxxxxxxxxxxxxx
* All rights reserved.
*
* The Original Code is: all of this file.
*
* Contributor(s): none yet.
*
* ***** END GPL LICENSE BLOCK *****
*/

#ifndef _DLFLCRUST_H_
#define _DLFLCRUST_H_

#include <DLFLOpenEdges.hh>
#include <DLFLObject.hh>

#include <vector>

namespace DLFL {

  // The faces of the last crust: crustfp1[i] on the outer shell, crustfp2[i]
  // the one facing it on the inner shell. One copy for all files.
  inline DLFLFacePtrArray crustfp1;
  inline DLFLFacePtrArray crustfp2;

  /*
    Create a crust for this object.
    Creates an inner (outer if thickness is negative) surface
    duplicating the existing surface and moving every vertex along
    the average normal at the vertex for the given distance.
    Boolean flag indicates if crust should be of uniform thickness
    which means thickness at vertices will be adjusted to account
    for normal averaging.
  */
  void createCrust(const DLFLObjectPtr obj, double thickness, bool uniform = true);

  /*
    Create a crust for this object.
    Creates an inner (outer if scale_factor is negative) surface
    duplicating the existing surface and scaling the inner or outer surface
    w.r.t centroid of object.
  */
  void createCrustWithScaling(DLFLObjectPtr obj, double scale_factor = 0.9 );
  // Connects a face of the crust with the one facing it on the other shell
  void cmMakeHole(DLFLObjectPtr obj, DLFLFacePtr fp, bool cleanup = true );

  // The crust as places in the list of faces, to keep with an undo step. An undo
  // reads the mesh back with its faces in the same order, but with new IDs.
  struct CrustPlaces {
    static constexpr size_t none = size_t(-1);
    size_t faces = 0;                  // in the mesh
    std::vector<size_t> outer, inner;  // the place of crustfp1[i] and crustfp2[i], or none
  };
  CrustPlaces crustPlaces(DLFLObjectPtr obj);
  // After an undo or a redo: the crust as it was in that step
  void restoreCrust(DLFLObjectPtr obj, const CrustPlaces& places);
  void createCrustForWireframe(DLFLObjectPtr obj, double thickness = 0.1 );
  void createCrustForWireframe2(DLFLObjectPtr obj, double scale_factor = 0.1 );
	void tagMatchingFaces(DLFLObjectPtr obj, DLFLFacePtr fptr);
	void selectMatchingFaces(DLFLObjectPtr obj, DLFLFacePtr fptr, DLFLFacePtrArray &fparray);
	void selectMatchingEdges(DLFLObjectPtr obj, DLFLEdgePtr eptr, DLFLEdgePtrArray &eparray);
	void selectMatchingVertices(DLFLObjectPtr obj, DLFLVertexPtr vptr, DLFLVertexPtrArray &vparray);
	void selectFacesByArea(DLFLObjectPtr obj, DLFLFacePtr fptr, DLFLFacePtrArray &fparray, float delta = 0.1);
	void selectFacesByColor(DLFLObjectPtr obj, DLFLFacePtr fptr, DLFLFacePtrArray &fparray, float delta = 0.0);
  void punchHoles(DLFLObjectPtr obj);
  void makeWireframe(DLFLObjectPtr obj, double crust_thickness = 0.1, bool split = true );
  void makeWireframe2(DLFLObjectPtr obj, double crust_thickness = 0.1, double crust_width = 0.1, bool split = true );
  // A column of so many sides in place of each edge, and a joint in place of each vertex.
  // False if a joint can't be made: then the model is as it was.
  bool makeWireframeWithColumns(DLFLObjectPtr obj, double wireframe_thickness, int wireframe_segments, const BeforeChange& changing = BeforeChange());

} // end namespace

#endif // _DLFLCRUST_H_
