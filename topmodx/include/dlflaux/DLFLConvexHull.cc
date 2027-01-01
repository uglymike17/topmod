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
*
* Short description of this file
*
* name of .hh file containing function prototypes
*
*/

// Source code for DLFLConvexHull class

#include "DLFLConvexHull.hh"
#include "DLFLSubdiv.hh"
#include <DLFLCore.hh>
#include <algorithm>
#include <cmath>
#include <utility>

using namespace std;

namespace DLFL {

  long DLFLConvexHull::remove = 1;               // Edge needs to be removed
  long DLFLConvexHull::border = 2;                  // Edge is a border edge
  unsigned long DLFLConvexHull::visible = 1;        // Face is visible from new point
  unsigned long DLFLConvexHull::invisible = 2;    // Face is invisible from new point

  // What is taken for the same place or line, compared with the size of the points
  static const double samePlace = 1e-9, sameLine = 1e-9;
  // And for the same plane: a bit more than rounding gives. In a file the points have few
  // digits, so that a flat face isn't quite flat. With a limit near that, a point can be
  // in front of one part of the face and not of another, and the hull gets a hole. Then a
  // wider limit is tried.
  static const double samePlanes[] = { 1e-13, 1e-11, 1e-9, 1e-7 };

  // Are the 3 given points colinear?
  bool DLFLConvexHull::colinear(const Vector3d& p1, const Vector3d& p2, const Vector3d& p3) const {
    // The cross product of any two vectors formed by the 3 points determines
    // the area of the triangle formed by them
    return !(norm((p2-p1) % (p3-p1)) > sameLine*extent*extent);
  }

  // Find sign of volume of tetrahedron formed by given face and given point
  // If given face is not a triangle returns 0.
  int DLFLConvexHull::volumeSign(DLFLFacePtr face, const Vector3d& p) const {
    if ( !face || face->size() != 3 ) return 0;
    Vector3dArray points;
    face->getVertexCoords(points);
    // From one of the points: the place of the hull in space costs no digits then
    const double volume = -(((points[1]-points[0]) % (points[2]-points[0])) * (p-points[0]))/6.0;
    const double nothing = samePlane*extent*extent*extent;
    return volume > nothing ? 1 : volume < -nothing ? -1 : 0;
  }

  bool DLFLConvexHull::doubleTriangle( ) {
    InputVertex iv1,iv2,iv3;
    DLFLFaceVertexPtrArray fvptrArray; // Esan
    size_t numverts = vertices.size();
    size_t i;
    if ( numverts < 3 ) return false;
  
    // The first triangle: the first point, the next one that isn't in the same
    // place, and the next one that isn't on the line through those two
    size_t second = 1;
    while ( second < numverts && !(norm(vertices[second].point - vertices[0].point) > samePlace*extent) ) ++second;
    if ( second+1 >= numverts ) return false; // All points are on one line
    size_t third = second+1;
    while ( colinear(vertices[0].point,vertices[second].point,vertices[third].point) ) {
      if ( ++third >= numverts ) return false; // All points are colinear
    }
    // The code below takes them to be the points 0, 1 and 2. Each keeps its
    // index, which says where it was in the input.
    std::swap(vertices[1], vertices[second]);
    std::swap(vertices[2], vertices[third]);
    iv1 = vertices[0]; iv2 = vertices[1]; iv3 = vertices[2];

    // Set the processed flag for the 3 input vertices chosen for initial triangle
    vertices[0].processed = vertices[1].processed = vertices[2].processed = true;

    Vector3dArray triangle;
    triangle.resize(3);
    triangle[0] = iv1.point; triangle[1] = iv2.point; triangle[2] = iv3.point;

    // Create two "twin" faces
    createFace(triangle);

    DLFLFacePtr tfp = firstFace(); // Face which is in the given order (iv1,iv2,iv3)

    // Added by Esan
    tfp->getCorners(fvptrArray);
    (fvptrArray[0]->getVertexPtr())->CHullIndex = vertices[0].index;
    (fvptrArray[1]->getVertexPtr())->CHullIndex = vertices[1].index;
    (fvptrArray[2]->getVertexPtr())->CHullIndex = vertices[2].index;
    // End additions by Esan

    // Find a fourth noncoplanar vertex to form the tetrahedron
    for (i=0; i < numverts; ++i) {
      int volsign = volumeSign(tfp,vertices[i].point);
      if ( vertices[i].processed == false && volsign != 0) {
	// Make sure this vertex is the first one added
	// Swap this vertex with the vertex at the beginning of the array
	// Even if the first vertex in the array is part of the initial triangle, it doesn't
	// affect anything, since it's already been processed and will not be considered again
	std::swap(vertices[0], vertices[i]);
	break;
      }
    }
    if ( i == numverts ) return false; // All points are coplanar

    return true;
  }

  bool DLFLConvexHull::addOne(InputVertex& iv) {
    // Add given vertex to hull
    // Assumes that iv has not been processed yet

    Vector3d p = iv.point;
    bool foundvisible = false;
  
    // Mark the faces that are visible from p (iv)
    DLFLFacePtrList::iterator ffirst, flast;
    DLFLFacePtr fp;
  
    ffirst = face_list.begin(); flast = face_list.end();
    while ( ffirst != flast ) {
      fp = (*ffirst); ++ffirst;
      if ( volumeSign(fp,p) < 0 ) {
	fp->flags = DLFLConvexHull::visible;
	foundvisible = true;
      } else
	fp->flags = DLFLConvexHull::invisible;
    }

    // If no faces are visible from p then p is inside the hull
    if ( foundvisible == false ) {
      iv.onhull = false;
      return false;
    }

    // Mark edges in the interior of visible region for deletion
    // Create a new face based on each border edge
    // A border edge is one where only one of the adjacent faces is visible
    DLFLEdgePtrList::iterator efirst, elast;
    DLFLEdgePtr ep;
    DLFLFacePtr fp1,fp2;
    DLFLEdgePtrList remove_list; // List of edges to be removed
    DLFLEdgePtrList border_list; // List of border edges

    efirst = edge_list.begin(); elast = edge_list.end();
    while ( efirst != elast ) {
      ep = (*efirst); ++efirst;
      ep->getFacePointers(fp1,fp2);
      if ( fp1->flags == DLFLConvexHull::visible && fp2->flags == DLFLConvexHull::visible ) {
	// Interior edge : add edge to remove_list
	remove_list.push_back(ep);
      } else if ( fp1->flags == DLFLConvexHull::visible || fp2->flags == DLFLConvexHull::visible ) {
	// Border edge : add edge to border_list
	border_list.push_back(ep);
      }
    }

    // Go through remove_list and remove all edges
    while ( !remove_list.empty() ) {
      ep = remove_list.front(); remove_list.pop_front();
      deleteEdge(this,ep,true);
    }

    // Find the face bounded by the border edges - call it the conebase
    // This can be done by taking any border edge and finding the face
    // adjacent to it which is not invisible.
    DLFLFacePtr conebase = NULL;

    ep = border_list.front();
    ep->getFacePointers(fp1,fp2);

    if ( fp1->flags == DLFLConvexHull::invisible ) conebase = fp2;
    else if ( fp2->flags == DLFLConvexHull::invisible ) conebase = fp1;
    else {
      // This should not happen. Problem somewhere
      cerr << "Oops! Something went wrong somewhere!" << endl;
      return false;
    }

    // Subdivide the conebase face using triangles. This will create a new point
    // at the centroid, which can then simply be moved to the apex of the cone
    subdivideFace(this,conebase,false);

    // The centroid will be the last DLFLVertex in the vertex_list
    DLFLVertexPtr apex = vertex_list.back();

    // Adjust coordinates of the apex to be the new point we are adding to the hull
    apex->coords = p;
    apex->CHullIndex = iv.index;

    return true;
  }
  

  bool DLFLConvexHull::constructHull( ) {
    const InputVertexArray input(vertices);
    for ( const double limit : samePlanes ) {
      reset();
      vertices = input;
      // Coordinates that are large compared with the size have fewer digits left for it
      samePlane = std::max(limit, 1e-15*furthest/extent);
      // Create Initial double-triangle
      if ( doubleTriangle() == false ) continue;

      // Go through list of InputVertices and add ones which have not been processed yet
      for (size_t i=0; i < vertices.size(); ++i) {
	if ( vertices[i].processed ) continue;
	vertices[i].processed = true;
	addOne(vertices[i]);
      }
      // A closed surface of triangles without handles. A point that was on the hull can
      // be inside after a later one.
      if ( num_faces() == 2*num_vertices() - 4 && num_edges() == 3*num_vertices() - 6 )
	return num_vertices() == vertices.size();
    }
    // There is no hull, and nothing is left of it
    cerr << "Could not form a convex hull" << endl;
    reset();
    return false;
  }

  // Create a convex hull from given list of vertices
  // Old object is destroyed
  bool DLFLConvexHull::createHull(const Vector3dArray& p) {
    reset(); // Inherited from DLFLObject class
    vertices.clear(); vertices.resize(p.size());
    extent = furthest = 0;
    for (size_t i=0; i < p.size(); ++i) {
      vertices[i].point = p[i];
      vertices[i].index = i;
      vertices[i].processed = false;
      for (int k=0; k < 3; ++k) {
	extent = std::max(extent, std::fabs(p[i][k] - p[0][k]));
	furthest = std::max(furthest, std::fabs(p[i][k]));
      }
    }
    return extent > 0 && constructHull();
  }

} // end namespace
