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

/**
 * \file DLFLObject.cc
 */

#include "DLFLObject.hh"
#include "DLFLPicture.hh"

#include <algorithm>

using namespace std;

namespace DLFL {

  uint DLFLObject::suLastID = 0;
  Transformation DLFLObject::tr;

  void DLFLObject::dump(ostream& o) const {
    o << "DLFLObject" << endl;

    int i=0;

    o << "VertexList" << endl;
  
    DLFLVertexPtrList::const_iterator vfirst=vertex_list.begin(), vlast=vertex_list.end();
  
    while ( vfirst != vlast ) {
      o << i << " : " << (*vfirst) << endl;
      (*vfirst)->dump(o);
      ++vfirst; ++i;
    }

    i = 0;
    o << "EdgeList" << endl;
    DLFLEdgePtrList::const_iterator efirst=edge_list.begin(), elast=edge_list.end();
    while ( efirst != elast ) {
      o << i << " : " << (*efirst) << endl;
      (*efirst)->dump(o);
      ++efirst; ++i;
    }
         
    i = 0;
    o << "FaceList" << endl;
    DLFLFacePtrList::const_iterator ffirst=face_list.begin(), flast=face_list.end();
    while ( ffirst != flast ) {
      o << i << " : " << (*ffirst) << endl;
      (*ffirst)->dump(o);
      ++ffirst; ++i;
    }
  }

  void DLFLObject::splice(DLFLObject& object) {
    // Combine 2 objects. The lists are simply spliced together.
    // Entities must be removed from the second object to prevent dangling pointers
    // when it is destroyed.
    vertex_list.splice(vertex_list.end(),object.vertex_list);
    edge_list.splice(edge_list.end(),object.edge_list);
    face_list.splice(face_list.end(),object.face_list);
    matl_list.splice(matl_list.end(),object.matl_list);
  }

  void DLFLObject::swap(DLFLObject& object) noexcept {
    std::swap(position,object.position);
    std::swap(scale_factor,object.scale_factor);
    std::swap(rotation,object.rotation);
    std::swap(uID,object.uID);
    swapMesh(object);
  }

  void DLFLObject::swapMesh(DLFLObject& object) noexcept {
    vertex_list.swap(object.vertex_list);
    edge_list.swap(object.edge_list);
    face_list.swap(object.face_list);
    matl_list.swap(object.matl_list);
  }

  // Reverse the orientation of all faces in the object
  // This also requires reversing all edges in the object
  void DLFLObject::reverse(void)
  {
    // Reverse the edges first, since they depend on the ordering of the
    // original faces.
    DLFLEdgePtrList::iterator efirst=edge_list.begin(), elast=edge_list.end();
    while ( efirst != elast ) {
      (*efirst)->reverse();
      ++efirst;
    }
  
    DLFLFacePtrList::iterator ffirst=face_list.begin(), flast=face_list.end();
    while ( ffirst != flast ) {
      (*ffirst)->reverse();
      ++ffirst;
    }
  }

  bool DLFLObject::edgeExists(DLFLVertexPtr vptr1, DLFLVertexPtr vptr2) {
    // Check if an edge exists between two given vertices
    bool edgeexists = false;

    // Try to find an edge from vptr1 to vptr2
    if ( vptr1->getEdgeTo(vptr2) != NULL ) edgeexists = true;

    return edgeexists;
  }

  /**
   * Tile Texturing, written by Avneet, Ergun
   */

  void DLFLObject::assignTileTexEdgeFlags(int n, int (*any)()) {
    // Assign flags to edge corners based on tiling factor
    // Flags are stored in the first component of the texture coordinate in each face vertex
    int randomvariable1, randomvariable2;
    DLFLEdgePtrList :: const_iterator first = edge_list.begin(), last = edge_list.end();
    while ( first != last ) {
      DLFLFaceVertexPtr fvp1,fvp2;     
      (*first)->getFaceVertexPointers(fvp1,fvp2);

      randomvariable1 = any() % (n/2);
      randomvariable2 = any() % 2;

      fvp1->texcoord[0] = 2*randomvariable1 + randomvariable2;
      fvp2->texcoord[0] = 2*randomvariable1 + ((randomvariable2+1) % 2);

      ++first;
    }
  }

  void DLFLObject::assignTileTexCoords(int n, int (*any)()) {
    // Compute the texture coordinates for each corner in each face. The picture has
    // n*n by n*n tiles: the flags of the edges choose one for each face.
    n = std::max(n, 2);

    // Assign edge flags first
    DLFLFaceVertexPtrArray corners;
    for ( DLFLFacePtr face : face_list ) {
      face->getCorners(corners);
      for ( DLFLFaceVertexPtr corner : corners ) corner->texcoord.set(0, 0);
    }
    assignTileTexEdgeFlags(n, any);

    // Compute texture coordinates using the edge flags
    Vector3dArray points;
    Vector2dArray places;
    const int tiles = n*n;
    for ( DLFLFacePtr face : face_list ) {
      face->getCornersAndCoords(corners, points);
      if ( corners.empty() ) continue;
      int flag[4]; // a face with fewer corners uses its flags again
      for ( size_t i = 0; i < 4; ++i ) flag[i] = int(corners[i % corners.size()]->texcoord[0]);

      // From the right and from the top, as the picture isn't mirrored
      const int column = tiles - 1 - (n*flag[0] + flag[1]), row = tiles - 1 - (n*flag[2] + flag[3]);
      if ( corners.size() == 4 ) {
        // From the first corner at the top right, counterclockwise
        places.resize(4);
        for ( int i = 0; i < 4; ++i ) places[i] = Vector2d(1 - ((i+1)%4)/2, 1 - i/2);
      }
      else wholePicture(points, places);
      for ( size_t i = 0; i < corners.size(); ++i )
        corners[i]->texcoord.set((column + places[i][0])/tiles, (row + places[i][1])/tiles);
    }
  }

  void DLFLObject::randomAssignTexCoords( ) {
    // FOR QUADS ONLY - randomly assign texture coordinates from a unit square to the 4 corners
    DLFLFacePtrList :: iterator first, last;
    first = face_list.begin(); last = face_list.end();
    while ( first != last ) {
      (*first)->randomAssignTexCoords();
      ++first;
    }
  }

  DLFLFacePtrArray DLFLObject::createFace(const Vector3dArray& verts, DLFLMaterialPtr matl, bool set_type) {
    // Create 2 new faces with the given vertex coordinates. The 2 faces will have the same
    // vertices and share the same edges, but will have opposite rotation orders.
    // This essentially creates a 2 manifold with 2 faces with no volume.
    if ( verts.empty() ) return DLFLFacePtrArray(); // no face without points
    size_t numverts = verts.size();
    DLFLFacePtr newface1, newface2;
    DLFLVertexPtr vptr, tempvptr = NULL;
    DLFLFaceVertex fv;
    DLFLFaceVertexPtr fvptr;

    if ( matl == NULL ) matl = firstMaterial();
  
    newface1 = new DLFLFace; newface2 = new DLFLFace;

    if ( set_type ) {
      newface1->setType(FTNew); newface2->setType(FTNew);
    }
  
    for (size_t i=0; i < numverts; ++i) {
      vptr = new DLFLVertex(verts[i]); if ( i == 0 ) tempvptr = vptr;
      addVertexPtr(vptr);
      fv.setVertexPtr(vptr);
      newface1->addVertex(fv); newface2->addVertex(fv);
    }

    // Reverse one of the new faces
    newface2->reverse();

    // These updates have to be done before the reorder
    newface1->addFaceVerticesToVertices(); newface2->addFaceVerticesToVertices();

    // Reorder the second new face so that the first vertex is the first vertex in the array
    DLFLFaceVertexPtrList fvplist = tempvptr->getFaceVertexList();
    fvptr = fvplist.front();
    if ( fvptr->getFacePtr() != newface2 ) fvptr = fvplist.back();
    newface2->reorder(fvptr);
  
    // Add the new faces to the list
    addFacePtr(newface1); addFacePtr(newface2);
    newface1->setMaterial(matl); newface2->setMaterial(matl);

    newface1->computeNormal(); newface2->computeNormal();

    // Create the new edges
    // Traverse the 2 faces in opposite orders
    DLFLFaceVertexPtr head1, current1;
    DLFLFaceVertexPtr head2, current2;
    DLFLEdgePtr eptr;

    head1 = newface1->front(); head2 = newface2->back();

    // Assume that head1 and head2 are not NULL
    current1 = head1; current2 = head2;
    eptr = new DLFLEdge(current1,current2);
    eptr->updateFaceVertices();
    addEdgePtr(eptr);
    current1 = current1->next(); current2 = current2->prev();
    while ( current1 != head1 && current2 != head2 ) {
      eptr = new DLFLEdge(current1,current2,false);
      eptr->updateFaceVertices();
      addEdgePtr(eptr);
      current1 = current1->next(); current2 = current2->prev();
    }

		DLFLFacePtrArray newverts;
		newverts.push_back( newface1 );
		newverts.push_back( newface2 );

		return newverts;
  }

  DLFLFaceVertexPtr DLFLObject::createPointSphere(const Vector3d& v, DLFLMaterialPtr matl) {
    // Create a point sphere - a face with only 1 vertex
    DLFLFacePtr newface = new DLFLFace();

    if ( matl == NULL ) matl = firstMaterial();

    DLFLVertexPtr vp = new DLFLVertex(v);
    DLFLFaceVertexPtr fvp = new DLFLFaceVertex(vp,NULL);
    fvp->addSelfToVertex();
    newface->addVertexPtr(fvp);
    newface->setMaterial(matl);

    addVertexPtr(vp);
    addFacePtr(newface);

    return fvp;
  }

	void DLFLObject::removePointSphere( DLFLFaceVertexPtr fvp ) {
		if( fvp->getEdgePtr() == NULL ) {
			DLFLVertexPtr vp = fvp->getVertexPtr( );
			DLFLFacePtr fp = fvp->getFacePtr( );

			// The point sphere itself is the one corner of the vertex
			if( vp->numEdges() > 1 )
				return;

			removeVertex( vp );
			delete vp;
			// This deletes fvp too
			removeFace( fp );
			delete fp;
		}
	}

  void DLFLObject::boundingBox(Vector3d& min, Vector3d& max) const {
    DLFLVertexPtrList::const_iterator vf,vl;
    double minx,miny,minz;
    double maxx,maxy,maxz;
    double x,y,z;
    DLFLVertexPtr vptr;
  
    vf = vertex_list.begin(); vl = vertex_list.end();
    vptr = (*vf); ++vf;

    vptr->coords.get(minx,miny,minz);
    maxx = minx; maxy = miny; maxz = minz;
  
    while ( vf != vl ) {
      vptr = (*vf); ++vf;
      vptr->coords.get(x,y,z);

      (x < minx) ? minx = x : ( (x > maxx) ? maxx = x : 1);
      (y < miny) ? miny = y : ( (y > maxy) ? maxy = y : 1);
      (z < minz) ? minz = z : ( (z > maxz) ? maxz = z : 1);
    }
    min.set(minx,miny,minz); max.set(maxx,maxy,maxz);
  }

  bool DLFLObject::boundaryWalkID( uint faceId ) {
    DLFLFacePtr fp = findFace( faceId );
    if( fp ) { 
      fp->boundaryWalk();
      return true;
    } else { return false; }
  }

  void DLFLObject::walk( uint faceId, 
												 vector<int> &verts,
												 vector<int> &edges ) { 
    DLFLFacePtr fp = findFace( faceId );
    //vector<int> verts;
    if( fp ) { 
      verts = fp->vertexWalk();
      edges = fp->edgeWalk();
    }
    //return verts;
  }
	/*
		vector<int> DLFLObject::vertWalk( uint faceId ) { 
    DLFLFacePtr fp = findFace( faceId );
    vector<int> verts;
    if( fp ) { 
		verts = fp->vertexWalk();
    }
    return verts;
		}

		vector<int> DLFLObject::edgeWalk( uint faceId ) {
    DLFLFacePtr fp = findFace( faceId );
    vector<int> edges;
    if( fp ) { 
		edges = fp->edgeWalk();
    } 
    return edges;
		}
	*/
  void DLFLObject::boundaryWalk(uint face_index) {
    //Find the Face with the given face_index from the FaceList and do a boundary walk on it
    uint i = 0;
    DLFLFacePtrList::iterator first = face_list.begin();
    DLFLFacePtrList::iterator last = face_list.end();
    DLFLFacePtr faceptr = NULL;

    if (face_index > face_list.size())
      return;
    while (first != last) {
      if (i == face_index) {
				faceptr = (*first);
				break;
      }
      ++first;

      ++i;
    }
    faceptr->boundaryWalk();
  }

  void DLFLObject::vertexTrace(uint vertex_index) {
    //Find the Vertex with the given index in the VertexList and do a vertex trace on it
    uint i = 0;
    DLFLVertexPtrList::iterator first = vertex_list.begin();
    DLFLVertexPtrList::iterator last = vertex_list.end();
    DLFLVertexPtr vertexptr = NULL;

    if (vertex_index > vertex_list.size())
      return;
    while (first != last) {
      if (i == vertex_index) {
				vertexptr = (*first);
				break;
      }
      ++first;

      ++i;
    }
    vertexptr->vertexTrace();
  }

  DLFLVertexPtr DLFLObject::findVertex(const uint vid) {
    // Find a vertex with the given vertex id. Return NULL if none exists
    DLFLVertexPtrList::iterator first = vertex_list.begin(), last = vertex_list.end();
    DLFLVertexPtr sel = NULL;
    while ( first != last )
      {
				if ( (*first)->getID() == vid )
          {
            sel = (*first); break;
          }
				++first;
      }
    return sel;
  }

  DLFLEdgePtr DLFLObject::findEdge(const uint eid) {
    // Find an edge with the given edge id. Return NULL if none exists
    // This was once a table from ID to pointer, but several operations give
    // edges a new ID, after which the table pointed to the wrong edges
    DLFLEdgePtrList::iterator first = edge_list.begin(), last = edge_list.end();
    while ( first != last ) {
      if ( (*first)->getID() == eid ) return (*first);
      ++first;
    }
    return NULL;
  }
  
  DLFLFacePtr DLFLObject::findFace(const uint fid) {
    // Find a face with the given face id. Return NULL if none exists
    // This was once a table from ID to pointer, but several operations give
    // faces a new ID, after which the table pointed to the wrong faces
    DLFLFacePtrList::iterator first = face_list.begin(), last = face_list.end();
    while ( first != last ) {
      if ( (*first)->getID() == fid ) return (*first);
      ++first;
    }
    return NULL;
  }

  DLFLFaceVertexPtr DLFLObject::findFaceVertex(const uint fvid) {
    // Find a face vertex with the given face vertex id. Return NULL if none exists
    DLFLFacePtrList::iterator first = face_list.begin(), last = face_list.end();
    while ( first != last ) {
      DLFLFaceVertexPtr found = (*first)->findFaceVertexByID(fvid);
      if ( found != NULL ) return found;
      ++first;
    }
    return NULL;
  }

  void DLFLObject::addVertex(const DLFLVertex& vertex)
  {
    addVertexPtr(vertex.copy());
  }
     
  void DLFLObject::addVertex(DLFLVertexPtr vertexptr)
  {
    addVertexPtr(vertexptr->copy());
  }
     
  void DLFLObject::addEdge(const DLFLEdge& edge)
  {
    addEdgePtr(edge.copy());
  }
     
  void DLFLObject::addEdge(DLFLEdgePtr edgeptr)
  {
    addEdgePtr(edgeptr->copy());
  }
     
  void DLFLObject::addFace(const DLFLFace& face)
  {
    addFacePtr(face.copy());
  }

  void DLFLObject::addFace(DLFLFacePtr faceptr)
  {
    addFacePtr(faceptr->copy());
  }

  void DLFLObject::computeNormals( ) {
    DLFLVertexPtrList::iterator first, last;

    first = vertex_list.begin(); last = vertex_list.end();
    while ( first != last ) {
      (*first)->updateNormal();
      ++first;
    }
    DLFLFacePtrList::iterator ffirst, flast;

    ffirst = face_list.begin(); flast = face_list.end();
    while ( ffirst != flast ) {
      (*ffirst)->updateNormal();
      ++ffirst;
    }
  }
  /*
		void DLFLObject::deleteVertex(uint vertex_index) {
    // Find the VertexPtr for the given vertex_index from the VertexList and delete it
    if ( vertex_index > vertex_list.size() ) return;

    DLFLVertexPtrList::iterator i = vertex_list.begin();
    advance(i,vertex_index);
    deleteVertex(*i);
		}
  */

} // end namespace
