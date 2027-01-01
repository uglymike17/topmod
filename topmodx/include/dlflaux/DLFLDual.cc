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

#include "DLFLDual.hh"
#include "DLFLSubdiv.hh"
#include <DLFLCore.hh>
#include <DLFLOpenEdges.hh>

#include <algorithm>
#include <unordered_map>
#include <vector>

using namespace std;

namespace DLFL {

  void createDual(const DLFLObjectPtr obj, bool accurate) {
    if ( obj->num_faces() == 0 ) return;
    // Using "correct" methods seems to be VERY slow
    // We will use it only if we want accurate dual
    // Otherwise we will use old method
    if ( accurate ) {
      // Dual operation using face subdivision into quads,
      // followed by deleting old edges and cleanup of winged vertices

      // Keep count of old number of vertices
      // All old edges have to be deleted. But since old edges will be subdivided
      // we have to access the edges through the old vertices
      size_t num_old_verts = obj->num_vertices();

      // Do quad subdivision of all faces
      subdivideAllFaces(obj,true);

      // Go through all the old vertices and delete all edges connected to them
      size_t vcount = 0;
      DLFLVertexPtrList::iterator vpfirst, vplast;
      DLFLVertexPtr vp;
      DLFLEdgePtrArray eparray;
      vpfirst = obj->beginVertex(); vplast = obj->endVertex();
      while( vcount < num_old_verts ) {
	vp = (*vpfirst); ++vpfirst; ++vcount;
	vp->getEdges(eparray);
	for (size_t i=0; i < eparray.size(); ++i)
	  deleteEdge(obj,eparray[i],true);
      }

      // Cleanup valence-2 vertices
      cleanupWingedVertices(obj);
    } else {
      // A vertex in the middle of each face, and around each old vertex a face
      DLFLVertexPtrArray centroids;
      std::unordered_map<DLFLFacePtr, size_t> place;
      for ( DLFLFacePtrList::iterator it = obj->beginFace(); it != obj->endFace(); ++it ) {
	place[*it] = centroids.size();
	centroids.push_back(new DLFLVertex((*it)->geomCentroid()));
      }

      // The corners of the new faces, as places in the list above
      std::vector< std::vector<size_t> > faces;
      DLFLFaceVertexPtrArray fvparray;
      for ( DLFLVertexPtrList::iterator it = obj->beginVertex(); it != obj->endVertex(); ++it ) {
	(*it)->getFaceVertices(fvparray);
	if ( fvparray.empty() ) continue;
	// From one face vertex around the vertex, in the rotation order. This won't
	// always be the order in the list of face vertices in the vertex. Use
	// vnext and not next, since we want rotation around the vertex.
	std::vector<size_t> face;
	DLFLFaceVertexPtr curfvp = fvparray[0];
	do {
	  face.push_back(place[curfvp->getFacePtr()]);
	  curfvp = curfvp->vnext();
	} while ( curfvp != fvparray[0] && face.size() < fvparray.size() );
	// The rotation order around a vertex is opposite to that of the faces
	std::reverse(face.begin(), face.end());
	faces.push_back(face);
      }

      // The new model in place of the old one, which also loses its materials
      DLFLObject old;
      obj->swapMesh(old); // it keeps its position, scale and rotation
      for ( DLFLVertexPtr vp : centroids ) obj->addVertexPtr(vp);
      DLFLObject::EdgeIndex known;
      for ( const std::vector<size_t>& corners : faces ) {
	DLFLFacePtr fp = new DLFLFace;
	for ( size_t i : corners ) {
	  DLFLFaceVertexPtr fvp = new DLFLFaceVertex;
	  fvp->setVertexPtr(centroids[i]);
	  fp->addVertexPtr(fvp);
	}
	obj->addFacePtr(fp);
	DLFLEdge * edges = NULL;
	const int num_edges = fp->getEdges(&edges);
	obj->addEdges(edges,num_edges,known);
	delete [] edges;
      }
      obj->makeUnique();
      obj->updateEdgeList();
      obj->updateFaceList();
      updateOpenEdges(*obj);
      obj->computeNormals();
    }
  }

}
