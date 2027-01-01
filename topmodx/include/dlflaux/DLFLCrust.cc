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


/*
  Crust modeling routines for DLFL
*/
#include "DLFLCrust.hh"

#include <DLFLCore.hh>
#include <DLFLCoreExt.hh>
#include <DLFLStored.hh>
#include "DLFLConvexHull.hh"
#include "DLFLConnect.hh"
#include "DLFLSubdiv.hh"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <unordered_map>
#include <utility>

using namespace std;

namespace DLFL {

  static size_t crust_num_old_faces;

  namespace {

    // The IDs the crust faces had when they were made. A face of the crust is
    // still there if the object has a face at its address with that ID: an ID
    // is never used twice, an address may be.
    std::vector<uint> crustid1, crustid2;

    void rememberCrust() {
      crustid1.assign(crustfp1.size(), 0); crustid2.assign(crustfp2.size(), 0);
      for (size_t i=0; i < crustfp1.size() && i < crustfp2.size(); ++i) {
        if ( crustfp1[i] ) crustid1[i] = crustfp1[i]->getID();
        if ( crustfp2[i] ) crustid2[i] = crustfp2[i]->getID();
      }
    }

    // The faces of the object, with their IDs
    typedef std::unordered_map<DLFLFacePtr, uint> FaceIds;

    FaceIds faceIds(DLFLObjectPtr obj) {
      FaceIds faces;
      for (DLFLFacePtrList::iterator it = obj->beginFace(); it != obj->endFace(); ++it)
        faces[*it] = (*it)->getID();
      return faces;
    }

    bool stillThere(const FaceIds& faces, DLFLFacePtr fp, uint id) {
      FaceIds::const_iterator it = faces.find(fp);
      return fp != NULL && it != faces.end() && it->second == id;
    }

    size_t crustSize() {
      return std::min(std::min(crustfp1.size(), crustfp2.size()), std::min(crustid1.size(), crustid2.size()));
    }

    // Can a hole still be made between the two faces at this place?
    bool bothThere(const FaceIds& faces, size_t i) {
      return stillThere(faces, crustfp1[i], crustid1[i]) && stillThere(faces, crustfp2[i], crustid2[i]);
    }

    // The place of a face of the object in the crust arrays, on the outer or
    // the inner shell, if a hole can be made there. Otherwise crustSize().
    size_t crustIndex(const FaceIds& faces, DLFLFacePtr fp) {
      const size_t n = crustSize();
      FaceIds::const_iterator it = faces.find(fp);
      if ( it == faces.end() ) return n;
      for (size_t i=0; i < n; ++i)
        if ( (crustfp1[i] == fp && crustid1[i] == it->second) || (crustfp2[i] == fp && crustid2[i] == it->second) )
          return bothThere(faces, i) ? i : n;
      return n;
    }

    void makeHole(DLFLObjectPtr obj, size_t index, bool cleanup);

    // How far to move a vertex along the average of its normals, to be the
    // given distance from each of its faces. Where the two cancel out, as at
    // the edge of a flat double-sided model, there is no such distance.
    double uniformThickness(double thickness, const Vector3d& avenormal, const Vector3dArray& normals) {
      double sum = 0.0;
      for (size_t i=0; i < normals.size(); ++i) {
        const double along = avenormal*normals[i];
        sum += isNonZero(along) ? thickness/along : thickness;
      }
      return normals.empty() ? thickness : sum/normals.size();
    }

  } // namespace

  /*
    Create a crust for this object.
    Creates an inner (outer if thickness is negative) surface
    duplicating the existing surface and moving every vertex along
    the average normal at the vertex for the given distance.
    Boolean flag indicates if crust should be of uniform thickness
    which means thickness at vertices will be adjusted to account
    for normal averaging.
  */

  void createCrust(const DLFLObjectPtr obj, double thickness, bool uniform) {
    if ( !isNonZero(thickness) ) return;

    // Clear the arrays used to store crust modeling information
    crustfp1.clear(); crustfp2.clear();

    // Resize the arrays to appropriate size
    crust_num_old_faces = obj->num_faces();
    crustfp1.resize(crust_num_old_faces,NULL);
    crustfp2.resize(crust_num_old_faces,NULL);
  
    size_t num_old_verts = obj->num_vertices();

    // A copy with the faces reversed, after what is there
    StoredModel(*obj).append(*obj, true);

    // Fill the arrays storing information for crust modeling
    // Since we are traversing the faces, also compute and store
    // the normals at corners of each face for use later
    DLFLFacePtrList::iterator fl_first, fl_last;
    DLFLFacePtr fp;
    size_t num_faces = 0;
    fl_first = obj->beginFace(); fl_last = obj->endFace();
    while ( num_faces < crust_num_old_faces ) {
      fp = *fl_first;
      crustfp1[num_faces] = fp; fp->makeUnique(); fp->storeNormals();
      ++fl_first; ++num_faces;
    }
    num_faces = 0; 
    while ( fl_first != fl_last ) {
      fp = *fl_first;
      crustfp2[num_faces] = fp; fp->makeUnique(); fp->storeNormals();
      ++fl_first; ++num_faces;
    }

    // If thickness is negative move the old vertices outward
    // Otherwise move the new vertices inward
    DLFLVertexPtrList::iterator vl_first, vl_last;
    DLFLVertexPtr vp;
    Vector3dArray normals;
    Vector3d avenormal, newpos;
    double mod_thickness; // Modified thickness for uniform thickness shells
    size_t num_verts = 0;
		//negative thickness
    if ( thickness < 0.0 ) {
      vl_first = obj->beginVertex();
      while ( num_verts < num_old_verts ) {
				vp = (*vl_first); ++vl_first; ++num_verts;

				// If uniform thickness is required, adjust thickness appropriately
				if ( uniform ) {
				  avenormal = vp->getNormals(normals);
				  mod_thickness = uniformThickness(thickness, avenormal, normals);
				} else {
				  avenormal = vp->averageNormal();
				  mod_thickness = thickness;
				}
				// Negative sign because thickness is negative and normal is outward
				// Use the modified thickness
				newpos = vp->coords - mod_thickness*avenormal;
				vp->coords = newpos;
      }
    }
		//thickness > 0
		else {
      vl_first = obj->beginVertex(); vl_last = obj->endVertex();
      advance(vl_first,num_old_verts);
      while ( vl_first != vl_last ) {
				vp = (*vl_first); ++vl_first;
				// If uniform thickness is required, adjust thickness appropriately
				if ( uniform ) {
				  avenormal = vp->getNormals(normals);
				  mod_thickness = uniformThickness(thickness, avenormal, normals);
				}
				else {
				  avenormal = vp->averageNormal();
				  mod_thickness = thickness;
				}
				// Positive sign because thickness is positive and normal is inward
				// Use the modified thickness
				newpos = vp->coords + mod_thickness*avenormal; 
				vp->coords = newpos;
      }
    }
    rememberCrust();
  }

  /*
    Create a crust for this object.
    Creates an inner (outer if scale_factor is negative) surface
    duplicating the existing surface and scaling the inner or outer surface
    w.r.t centroid of object.
  */

  void createCrustWithScaling(DLFLObjectPtr obj, double scale_factor) {
    if ( !isNonZero(scale_factor) ) return;
  
    // Clear the arrays used to store crust modeling information
    crustfp1.clear(); crustfp2.clear();

    // Resize the arrays to appropriate size
    crust_num_old_faces = obj->num_faces();
    crustfp1.resize(crust_num_old_faces,NULL);
    crustfp2.resize(crust_num_old_faces,NULL);
  
    int num_old_verts = 0;
    Vector3d objcen;
    // We need to find the centroid of the object
    // We can find num of vertices at the same time
    DLFLVertexPtrList::iterator first, last;
    first = obj->beginVertex(); last = obj->endVertex();
    objcen.reset(); num_old_verts = 0;
    while ( first != last ) {
      objcen += (*first)->coords; ++first; ++num_old_verts;
    }
    objcen /= num_old_verts;

    // A copy with the faces reversed, after what is there
    StoredModel(*obj).append(*obj, true);

    // Fill the arrays storing information for crust modeling
    DLFLFacePtrList::iterator fl_first, fl_last;
    DLFLFacePtr fp;
    size_t num_faces = 0;
    fl_first = obj->beginFace(); fl_last = obj->endFace();
    while ( num_faces < crust_num_old_faces ) {
      fp = *fl_first;
      crustfp1[num_faces] = fp; fp->makeUnique();
      ++fl_first; ++num_faces;
    }
    num_faces = 0; 
    while ( fl_first != fl_last ) {
      fp = *fl_first;
      crustfp2[num_faces] = fp; fp->makeUnique();
      // Until they are calculated again, the corners have the normals of those
      // that they were copied from
      DLFLFaceVertexPtr from = crustfp1[num_faces]->front(), to = fp->front();
      for (uint i = fp->size(); i > 0; --i, from = from->next(), to = to->prev()) to->normal = from->normal;
      ++fl_first; ++num_faces;
    }

    // Clamp the scale factor to lie between -1 and 1. If negative use inverse of scale factor
    // to get scale factor > 1
    if ( scale_factor < -1.0 ) scale_factor = -1.0;
    else if ( scale_factor > 1.0 ) scale_factor = 1.0;
  
    // If scale_factor is negative scale the old vertices using scale_factor > 1
    // Otherwise scale the new vertices using scale_factor < 1
    DLFLVertexPtrList::iterator vl_first, vl_last;
    DLFLVertexPtr vp;
    Vector3d normal, newpos;
    int num_verts = 0;
    if ( scale_factor < 0.0 ) {
      scale_factor = -1.0/scale_factor;
      vl_first = obj->beginVertex();
      while ( num_verts < num_old_verts ) {
				vp = (*vl_first); ++vl_first; ++num_verts;
				newpos = (vp->coords - objcen)*scale_factor + objcen;
				vp->coords = newpos;
      }
    }
    else {
      vl_first = obj->beginVertex(); vl_last = obj->endVertex();
      advance(vl_first,num_old_verts);
      while ( vl_first != vl_last ) {
				vp = (*vl_first); ++vl_first;
				newpos = (vp->coords - objcen)*scale_factor + objcen;
				vp->coords = newpos;
      }
    }

    rememberCrust();
  }

  // Finds the face in the crust arrays, rather than by its ID: after an undo
  // the faces have new IDs, which don't count up from the first crust face.
  void cmMakeHole(DLFLObjectPtr obj, DLFLFacePtr fp, bool cleanup) {
    const FaceIds faces = faceIds(obj);
    const size_t index = crustIndex(faces, fp);
    if ( index < crustSize() ) makeHole(obj, index, cleanup);
  }

  CrustPlaces crustPlaces(DLFLObjectPtr obj) {
    CrustPlaces places;
    places.faces = obj->num_faces();
    const size_t size = crustSize();
    if ( size == 0 ) return places;
    std::unordered_map<DLFLFacePtr, size_t> where;
    size_t n = 0;
    for (DLFLFacePtrList::iterator it = obj->beginFace(); it != obj->endFace(); ++it) where[*it] = n++;
    const FaceIds faces = faceIds(obj);
    places.outer.assign(size, CrustPlaces::none); places.inner.assign(size, CrustPlaces::none);
    for (size_t i=0; i < size; ++i)
      if ( bothThere(faces, i) ) { places.outer[i] = where[crustfp1[i]]; places.inner[i] = where[crustfp2[i]]; }
    return places;
  }

  void restoreCrust(DLFLObjectPtr obj, const CrustPlaces& places) {
    DLFLFacePtrArray outer(places.outer.size(), NULL), inner(places.inner.size(), NULL);
    std::vector<uint> outerId(outer.size(), 0), innerId(inner.size(), 0);
    // A mesh read back from an undo step has its faces in the order they were
    // written. With another number of faces it isn't the mesh of these places.
    if ( obj->num_faces() == places.faces && places.outer.size() == places.inner.size() ) {
      const std::vector<DLFLFacePtr> faces(obj->beginFace(), obj->endFace());
      for (size_t i=0; i < places.outer.size(); ++i)
        if ( places.outer[i] < faces.size() && places.inner[i] < faces.size() ) {
          outer[i] = faces[places.outer[i]]; inner[i] = faces[places.inner[i]];
          outerId[i] = outer[i]->getID(); innerId[i] = inner[i]->getID();
        }
    }
    // Nothing has changed until here, if there wasn't enough memory
    crustfp1.swap(outer); crustfp2.swap(inner);
    crustid1.swap(outerId); crustid2.swap(innerId);
    crust_num_old_faces = crustfp1.size();
  }

  namespace {

  // The two faces at this place in the crust arrays must still be there
  void makeHole(DLFLObjectPtr obj, size_t index, bool cleanup) {
    DLFLFacePtr fp1,fp2;
    DLFLFaceVertexPtr fvp1,fvp2;
    DLFLEdgePtrArray eparray1, eparray2;

    fp1 = crustfp1[index]; fp2 = crustfp2[index];
    if ( fp1 != NULL && fp2 != NULL ) {
      fvp1 = fp1->firstVertex(); fvp2 = fp2->firstVertex();
      //fvp2 = fp2->findClosest(fvp1->vertex->coords);
      if ( cleanup ) {
				// Find edges in the 2 faces and store them in the arrays. These
				// will be used to cleanup the edges afterwards.
				fp1->getEdges(eparray1); fp2->getEdges(eparray2);
      }
      connectFaces(obj,fvp1,fvp2);
      crustfp1[index] = crustfp2[index] = NULL; // These face pointers are no longer valid

      // Do the cleanup if required
      if ( cleanup ) {
				// Traverse eparray1 in forward direction, eparray2 in reverse direction
				size_t num_edges = eparray1.size();
				DLFLEdgePtr ep1, ep2;
				DLFLFacePtr fp11,fp12,fp21,fp22;
				for (size_t i=0; i < num_edges; ++i) {
				  ep1 = eparray1[i]; ep2 = eparray2[num_edges-i-1];
				  ep1->getFacePointers(fp11,fp12); ep2->getFacePointers(fp21,fp22);
				  if ( ( (fp11 == fp21) && (fp12 == fp22) ) ||
				       ( (fp11 == fp22) && (fp12 == fp21) ) ) {
				    // Both edges are adjacent to the same 2 faces.
				    // We have an infinitesimally thin face which we want to remove
				    // We can use either of the 2 faces to do the deletion of the edges
				    DLFLEdgePtrArray eparray;
						
				    // Get all the edges in one of the faces
				    fp11->getEdges(eparray);

				    // Go through the edges obtained above and delete them
				    // Point-spheres will be cleaned up by default
				    for (size_t j=0; j < eparray.size(); ++j)
				      deleteEdge(obj,eparray[j]);
				  }
				}
			}
		}
		else cerr << "NULL pointers found" << endl;
		
	}

  } // namespace

  void createCrustForWireframe(DLFLObjectPtr obj, double thickness) {
	
		bool uniform = true;
		
    if ( !isNonZero(thickness) ) return;

    // Clear the arrays used to store crust modeling information
    crustfp1.clear(); crustfp2.clear();

    // Resize the arrays to appropriate size
    crust_num_old_faces = obj->num_faces();
    crustfp1.resize(crust_num_old_faces,NULL);
    crustfp2.resize(crust_num_old_faces,NULL);
  
    size_t num_old_verts = obj->num_vertices();

    // A copy with the faces reversed, after what is there
    StoredModel(*obj).append(*obj, true);

    // Fill the arrays storing information for crust modeling
    // Since we are traversing the faces, also compute and store
    // the normals at corners of each face for use later
    DLFLFacePtrList::iterator fl_first, fl_last;
    DLFLFacePtr fp;
    size_t num_faces = 0;
    fl_first = obj->beginFace(); fl_last = obj->endFace();
    while ( num_faces < crust_num_old_faces ) {
      fp = *fl_first;
      crustfp1[num_faces] = fp; fp->makeUnique(); fp->storeNormals();
      ++fl_first; ++num_faces;
    }
    num_faces = 0; 
    while ( fl_first != fl_last ) {
      fp = *fl_first;
      crustfp2[num_faces] = fp; fp->makeUnique(); fp->storeNormals();
      ++fl_first; ++num_faces;
    }

    // If thickness is negative move the old vertices outward
    // Otherwise move the new vertices inward

    DLFLVertexPtrList::iterator vl_first, vl_first_old, vl_last;
    DLFLVertexPtr vp,vpNew;
    Vector3d normal, newpos;
	  Vector3dArray normals;
	  Vector3d avenormal;
	  double mod_thickness; // Modified thickness for uniform thickness shells
	  size_t num_verts = 0;

    if ( thickness < 0.0 ) {
	    vl_first = obj->beginVertex();
	    while ( num_verts < num_old_verts ) {
					vp = (*vl_first); ++vl_first; ++num_verts;

					// If uniform thickness is required, adjust thickness appropriately
					if ( uniform ) {
					  avenormal = vp->getNormals(normals);
					  mod_thickness = uniformThickness(thickness, avenormal, normals);
					} else {
					  avenormal = vp->averageNormal();
					  mod_thickness = thickness;
					}
					// Negative sign because thickness is negative and normal is outward
					// Use the modified thickness
					newpos = vp->coords - mod_thickness*avenormal;
					vp->coords = newpos;
	    }
    }
    if ( thickness > 0.0 ) {
      vl_first = obj->beginVertex(); vl_first_old= obj->beginVertex();
      for (size_t i = 0; i < num_old_verts; i++) 
				++vl_first_old;
				
				      while (  num_verts < num_old_verts) {
				vpNew = (*vl_first_old); vp = (*vl_first); ++vl_first; ++num_verts; ++vl_first_old;
				
				DLFLFaceVertexPtrList fvpList;
				DLFLFaceVertexPtr fvp1,fvp2,fvp0, fvp3, fvp4, fvptemp, fvptemp1, fvptemp2;
				DLFLFacePtr fphole = NULL, fp1, fp2, fp;
				DLFLEdgePtr ep1, ep0;
				Vector3d v0, v1, v2, v3, v4, n1, n2, n3 ,n4, ntemp;
				DLFLFaceVertexPtrList fvplist;
				fvplist=vp->getFaceVertexList();
				
				// get the face that has the current vertex as one of its vertices
				// and is marked for making a hole
				DLFLFaceVertexPtrList::iterator first = fvplist.begin(), last = fvplist.end();
				while ( first != last ) {
					fvptemp = (*first);
					fp = fvptemp->getFacePtr();		
				
				 	if ( fp->getType() == FTHole ) {
				   	fphole = fp; break;
				 	}
				 	++first;
				}
				if ( fphole == NULL ) continue;
				fp = fphole;
				
				fvp0 = vp->getFaceVertexInFace(fp);
				fvp1 = fvp0->next();
				fvp2 = fvp0->prev();
				
				// get vertex pointers
				// vp1 = fvp1->getVertexPtr(); vp2 = fvp2->getVertexPtr();
				
				// Get the two edges originating from the present vertex
				ep0 = fvp0->getEdgePtr(); ep1 = fvp2->getEdgePtr(); 
				
				// For the edge starting at v0 to wards v1 
				ep0->getFacePointers(fp1,fp2);
				
				// get the face to NOT be holed
				if ( fp1->getType() == FTHole ) fp = fp2;
				else fp = fp1;
					    
				// get the three face vertices
				fvptemp = vp->getFaceVertexInFace(fp);
				fvptemp1 = fvptemp->next();
				
				// get the vertices of the other two vertices in the face
				//vptemp1 = fvptemp1->getVertexPtr();
				
				fvp3 = fvptemp1;
				
				// For the edge starting at v1 towards v0
				// Same as before after this
				ep1->getFacePointers(fp1, fp2);
				if ( fp1->getType() == FTHole ) fp = fp2;
				else fp = fp1;
				
				fvptemp = vp->getFaceVertexInFace(fp);
				fvptemp2 = fvptemp->prev();
				
				//vptemp2 = fvptemp2->getVertexPtr();
				fvp4 = fvptemp2;
				
				// Get the vertex coordinates of the five face vertices found
				v0 = fvp0->getVertexCoords();
				v1 = fvp1->getVertexCoords();
				v2 = fvp2->getVertexCoords();
				v3 = fvp3->getVertexCoords();
				v4 = fvp4->getVertexCoords();
						
				n1 = normalized( (v1-v0) % (v3-v0) );
				n2 = normalized( n1 % (v1-v0) );
				n3 = normalized( (v2-v0)% ( v4-v0) );
				n4 = normalized( (v2-v0) % n3 );
				normal = normalized(n2 % n4); // normal is the direction in which the new_pos will lie.
				
				newpos = vpNew->coords - thickness*normal;
				vpNew->coords = newpos;
				      }
				// vl_first = obj->beginVertex(); vl_last = obj->endVertex();
				// 		    advance(vl_first,num_old_verts);
				// 		    while ( vl_first != vl_last ) {
				// 		vp = (*vl_first); ++vl_first;
				// 		// If uniform thickness is required, adjust thickness appropriately
				// 		if ( uniform ) {
				// 		  avenormal = vp->getNormals(normals);
				// 		  mod_thickness = 0.0;
				// 		  for (int i=0; i < normals.size(); ++i)
				// 		    mod_thickness += thickness/(avenormal*normals[i]);
				// 		  mod_thickness /= normals.size();
				// 		}
				// 		else {
				// 		  avenormal = vp->averageNormal();
				// 		  mod_thickness = thickness;
				// 		}
				// 		// Positive sign because thickness is positive and normal is inward
				// 		// Use the modified thickness
				// 		newpos = vp->coords + mod_thickness*avenormal; 
				// 		vp->coords = newpos;
				// 		    }
		    
    }

    rememberCrust();
  }

  void createCrustForWireframe2(DLFLObjectPtr obj, double scale_factor) {
    if ( !isNonZero(scale_factor) ) return;

    // Clear the arrays used to store crust modeling information
    crustfp1.clear(); crustfp2.clear();

    // Resize the arrays to appropriate size
    crust_num_old_faces = obj->num_faces();
    crustfp1.resize(crust_num_old_faces,NULL);
    crustfp2.resize(crust_num_old_faces,NULL);
  
    size_t num_old_verts = obj->num_vertices();

    // A copy with the faces reversed, after what is there
    StoredModel(*obj).append(*obj, true);

    // Fill the arrays storing information for crust modeling
    // Since we are traversing the faces, also compute and store
    // the normals at corners of each face for use later
    DLFLFacePtrList::iterator fl_first, fl_last;
    DLFLFacePtr fp;
    size_t num_faces = 0;
    fl_first = obj->beginFace(); fl_last = obj->endFace();
    while ( num_faces < crust_num_old_faces ) {
      fp = *fl_first;
      crustfp1[num_faces] = fp; fp->makeUnique(); fp->storeNormals();
      ++fl_first; ++num_faces;
    }
    num_faces = 0; 
    while ( fl_first != fl_last ) {
      fp = *fl_first;
      crustfp2[num_faces] = fp; fp->makeUnique(); fp->storeNormals();
      ++fl_first; ++num_faces;
    }

    // If scale_factor is negative move the old vertices outward
    // Otherwise move the new vertices inward

    DLFLVertexPtrList::iterator vl_first, vl_first_old;
    DLFLVertexPtr vp,vpNew;
    Vector3d normal, newpos;
    size_t num_verts = 0;

    if ( scale_factor < 0.0 ) {
      cerr<<"ERROR: scale_factor should be positive"<<endl;
      return;
    }
    if ( scale_factor > 0.0 ) {
      vl_first = obj->beginVertex(); vl_first_old= obj->beginVertex();
      for (size_t i = 0; i < num_old_verts; i++) 
				++vl_first_old;

      while (  num_verts < num_old_verts) {
				vpNew = (*vl_first_old); vp = (*vl_first); ++vl_first; ++num_verts; ++vl_first_old;

				DLFLFaceVertexPtrList fvpList;
				DLFLFaceVertexPtr fvp1,fvp2,fvp0, fvp3, fvp4, fvptemp, fvptemp1, fvptemp2;
				DLFLFacePtr fphole = NULL, fp1, fp2, fp;
				DLFLEdgePtr ep1, ep0;
				Vector3d v0, v1, v2, v3, v4, n1, n2, n3 ,n4, ntemp;
				DLFLFaceVertexPtrList fvplist;
				fvplist=vp->getFaceVertexList();

				// get the face that has the current vertex as one of its vertices
				// and is marked for making a hole
				DLFLFaceVertexPtrList::iterator first = fvplist.begin(), last = fvplist.end();
				while ( first != last ) {
					fvptemp = (*first);
					fp = fvptemp->getFacePtr();		

				 	if ( fp->getType() == FTHole ) {
				   	fphole = fp; break;
				 	}
				 	++first;
				}
				if ( fphole == NULL ) continue;
				fp = fphole;

				fvp0 = vp->getFaceVertexInFace(fp);
				fvp1 = fvp0->next();
				fvp2 = fvp0->prev();

				// get vertex pointers
				//vp1 = fvp1->getVertexPtr(); vp2 = fvp2->getVertexPtr();

				// Get the two edges originating from the present vertex
				ep0 = fvp0->getEdgePtr(); ep1 = fvp2->getEdgePtr(); 

				// For the edge starting at v0 to wards v1 
				ep0->getFacePointers(fp1,fp2);

				// get the face to NOT be holed
				if ( fp1->getType() == FTHole ) fp = fp2;
				else fp = fp1;
	    
				// get the three face vertices
				fvptemp = vp->getFaceVertexInFace(fp);
				fvptemp1 = fvptemp->next();

				// get the vertices of the other two vertices in the face
				//vptemp1 = fvptemp1->getVertexPtr();

				fvp3 = fvptemp1;

				// For the edge starting at v1 towards v0
				// Same as before after this
				ep1->getFacePointers(fp1, fp2);
				if ( fp1->getType() == FTHole ) fp = fp2;
				else fp = fp1;

				fvptemp = vp->getFaceVertexInFace(fp);
				fvptemp2 = fvptemp->prev();

				//vptemp2 = fvptemp2->getVertexPtr();
				fvp4 = fvptemp2;

				// Get the vertex coordinates of the five face vertices found
				v0 = fvp0->getVertexCoords();
				v1 = fvp1->getVertexCoords();
				v2 = fvp2->getVertexCoords();
				v3 = fvp3->getVertexCoords();
				v4 = fvp4->getVertexCoords();
		
				n1 = normalized( (v1-v0) % (v3-v0) );
				n2 = normalized( n1 % (v1-v0) );
				n3 = normalized( (v2-v0)% ( v4-v0) );
				n4 = normalized( (v2-v0) % n3 );
				normal = normalized(n2 % n4); // normal is the direction in which the new_pos will lie.

				//****by dave - experimental - find the centroid of the faces that contain the current vertex
				Vector3d vpcen; vpcen.reset();
		    // We need to find the centroid of the object
		    // We can find num of vertices at the same time
				DLFLEdgePtrArray eparr;
				vpNew->getEdges(eparr);
		    DLFLEdgePtrArray::iterator it;
				for (it = eparr.begin(); it != eparr.end(); it++){
					// vpcen += (*it)->getMidPoint(true);
					vpcen += (*it)->getOtherVertexPointer(vpNew)->coords;
				}
				vpcen /= double(eparr.size());

				newpos = (vpNew->coords - vpcen)*scale_factor*2 + vpcen;
				// newpos = vpNew->coords - scale*normal;
				vpNew->coords = newpos;
      }
    }

    rememberCrust();
  }

  namespace {

  // The columns in place of the edges. False if a joint can't be made: then the model is
  // damaged, so this works on a copy.
  bool replaceByColumns(DLFLObjectPtr obj, double thickness, size_t numSides) {
    // How much further from the vertex each column begins than the one before it. Columns
    // that begin equally far can have their corners in the same place.
    const double step = 0.001*thickness;

    // The two ends of the column of each edge
    const DLFLEdgePtrArray edges(obj->beginEdge(), obj->endEdge());
    std::unordered_map<DLFLEdgePtr, std::array<DLFLFacePtr,2>> ends;
    for ( DLFLEdgePtr edge : edges ) ends[edge] = { { NULL, NULL } };
    const auto addEnd = [&ends](DLFLEdgePtr edge, DLFLFacePtr face) {
      std::array<DLFLFacePtr,2>& both = ends[edge];
      if ( both[1] ) return false;
      both[both[0] ? 1 : 0] = face;
      return true;
    };

    const DLFLVertexPtrArray vertices(obj->beginVertex(), obj->endVertex());
    for ( DLFLVertexPtr vp : vertices ) {
      const Vector3d place = vp->getCoords();

      // The corners around the vertex, in their order
      DLFLFaceVertexPtrArray corners;
      vp->getFaceVertices(corners);
      const size_t valence = corners.size();
      if ( valence == 0 || (valence == 1 && corners[0]->getEdgePtr() == NULL) ) continue; // a point by itself
      for ( size_t i=1; i < valence; ++i ) corners[i] = corners[i-1]->vnext();

      std::vector<Vector3d> axes;
      for ( DLFLFaceVertexPtr corner : corners )
	axes.push_back(normalized(corner->getEdgePtr()->getOtherVertexPointer(vp)->getCoords() - place));

      // How far from the vertex the columns have to begin, so that they don't cut each other
      double length = valence == 1 ? 0 : -1;
      for ( size_t i=0; i < valence; ++i )
	for ( size_t j=0; j < valence; ++j ) {
	  if ( corners[i]->getEdgePtr() == corners[j]->getEdgePtr() ) continue;
	  const double cosine = std::max(-1.0, std::min(1.0, axes[i]*axes[j]));
	  const double L = thickness/tan(acos(cosine)/2);
	  if ( L > length ) length = L + fabs(cosine*thickness) + 0.001*thickness;
	}
      if ( !(length >= 0) || !std::isfinite(length) ) return false;

      // The end of each column: a ring of points around its edge
      Vector3dArray points;
      for ( size_t i=0; i < valence; ++i ) {
	const Vector3d axis = axes[i];
	// Where the first point is, seen from the edge
	const Vector3d across = fabs(axis[0]) < 1 - 1e-9 ? Vector3d(1,0,0) : Vector3d(0,1,0);
	Vector3d dir = axis % across;
	if ( valence > 1 ) {
	  DLFLFacePtr sides[2];
	  corners[i]->getEdgePtr()->getFacePointers(sides[0],sides[1]);
	  Vector3d middle;
	  for ( DLFLFacePtr side : sides ) {
	    if ( valence == 2 ) { middle += side->computeNormal(); continue; }
	    DLFLFaceVertexPtr corner = vp->getFaceVertexInFace(side);
	    if ( corner == NULL ) return false;
	    middle += normalized(normalized(corner->next()->getVertexCoords() - place) % normalized(corner->prev()->getVertexCoords() - place));
	  }
	  middle -= (middle*axis)*axis;
	  // Two faces back to back have no middle
	  if ( norm(middle) > 1e-6 ) dir = middle;
	}
	length += step;
	const Vector3d first = length*axis + thickness*normalized(dir);
	for ( size_t j=0; j < numSides; ++j ) {
	  Quaternion rot;
	  rot.setAxisAndAngle(axis, ((2*3.15)/numSides)*j);
	  normalize(rot);
	  const Quaternion turned = rot * first * conjugate(rot);
	  points.push_back(Vector3d(turned[0],turned[1],turned[2]) + place);
	}
      }

      if ( valence == 1 ) {
	// The column just ends here: it makes two faces, one for each side
	obj->createFace(points);
	if ( !addEnd(corners[0]->getEdgePtr(), *std::prev(obj->endFace(),2)) ) return false;
	continue;
      }

      // The joint is the convex hull of the rings. Each ring has to be one of its faces.
      DLFLConvexHull joint;
      if ( !joint.createHull(points) ) return false;
      edgeCleanup(&joint);
      DLFLVertexPtrArray ordered(points.size(), NULL);
      for ( DLFLVertexPtrList::iterator it = joint.beginVertex(); it != joint.endVertex(); ++it )
	if ( (*it)->CHullIndex < ordered.size() ) ordered[(*it)->CHullIndex] = *it;
      if ( std::count(ordered.begin(), ordered.end(), DLFLVertexPtr(NULL)) ) return false;
      DLFLFacePtrArray rings(valence, NULL);
      for ( DLFLFacePtrList::iterator it = joint.beginFace(); it != joint.endFace(); ++it ) {
	if ( (*it)->size() != numSides ) continue;
	DLFLFaceVertexPtrArray around;
	(*it)->getCorners(around);
	const size_t ring = around[0]->getVertexPtr()->CHullIndex / numSides;
	bool whole = true;
	for ( DLFLFaceVertexPtr corner : around ) whole = whole && corner->getVertexPtr()->CHullIndex / numSides == ring;
	if ( whole ) rings[ring] = *it;
      }
      for ( size_t i=0; i < valence; ++i ) {
	if ( rings[i] == NULL || !addEnd(corners[i]->getEdgePtr(), rings[i]) ) return false;
	DLFLEdgePtrArray around;
	rings[i]->getEdges(around);
	for ( DLFLEdgePtr edge : around ) edge->setType(ETdoNotDelete);
      }

      // Between the rings only one kind of edges stays: those between corners that are
      // both even or both odd, or the other ones, as the shortest edge is
      for ( DLFLVertexPtr corner : ordered ) corner->CHullIndex %= numSides;
      const auto similar = [](DLFLEdgePtr edge) {
	DLFLVertexPtr a, b;
	edge->getVertexPointers(a,b);
	return a->CHullIndex % 2 == b->CHullIndex % 2;
      };
      DLFLEdgePtr shortest = NULL;
      double least = std::numeric_limits<double>::infinity();
      DLFLEdgePtrArray around;
      for ( DLFLVertexPtr corner : ordered ) {
	corner->getEdges(around);
	// Of those that are equally long the first one, and not the one that rounding made shorter
	for ( DLFLEdgePtr edge : around )
	  if ( edge->getType() != ETdoNotDelete && edge->length() < least*(1 - 1e-9) ) { shortest = edge; least = edge->length(); }
      }
      if ( shortest != NULL ) {
	const bool kind = similar(shortest);
	for ( DLFLEdgePtrList::iterator it = joint.beginEdge(); it != joint.endEdge(); ++it )
	  if ( (*it)->getType() != ETdoNotDelete && similar(*it) != kind ) (*it)->setType(ETdoDelete);
      }
      obj->splice(joint);
    }

    for ( DLFLEdgePtr edge : edges )
      if ( !ends[edge][0] || !ends[edge][1] ) return false;
    for ( DLFLEdgePtr edge : edges ) {
      connectFaces(obj,ends[edge][0],ends[edge][1],1);
      deleteEdge(obj,edge);
    }
    DLFLEdgePtrArray inner;
    for ( DLFLEdgePtrList::iterator it = obj->beginEdge(); it != obj->endEdge(); ++it ) {
      if ( (*it)->getType() == ETdoDelete ) inner.push_back(*it);
      (*it)->resetType();
    }
    for ( DLFLEdgePtr edge : inner ) deleteEdge(obj,edge);
    return true;
  }

  } // namespace

  void tagMatchingFaces(DLFLObjectPtr obj, DLFLFacePtr fptr) {
    uint facevalence = fptr->size();
    const FaceIds faces = faceIds(obj);

    // Look at only the outer crust, where a hole can still be made
    for (size_t i=0; i < crustSize(); ++i)
      if ( bothThere(faces, i) && crustfp1[i]->size() == facevalence ) crustfp1[i]->setType(FTHole);
  }

	//selects all faces with same number of vertices as the face passed to the function
	//initializes them in fparray by reference
	void selectMatchingFaces(DLFLObjectPtr obj, DLFLFacePtr fptr, DLFLFacePtrArray &fparray) {
		fparray.clear();
		DLFLFacePtrList::iterator fl_first=obj->beginFace(), fl_last = obj->endFace();

		while ( fl_first != fl_last )	{
			if ( (*fl_first)->size() == fptr->size() ) fparray.push_back(*fl_first);
			fl_first++;
		}
	}

	void selectMatchingEdges(DLFLObjectPtr obj, DLFLEdgePtr eptr, DLFLEdgePtrArray &eparray) {
		eparray.clear();
		DLFLEdgePtrList::iterator el_first=obj->beginEdge(), el_last = obj->endEdge();
		DLFLVertexPtr vp1,vp2,v2,v1;
		eptr->getVertexPointers(v2,v1);
		while ( el_first != el_last )	{
			(*el_first)->getVertexPointers(vp1,vp2);
			
			if ( (vp1->numEdges() == v1->numEdges() && vp2->numEdges() == v2->numEdges()) ||
			 		 (vp1->numEdges() == v2->numEdges() && vp2->numEdges() == v1->numEdges())   ) {
				eparray.push_back(*el_first);
			}
			el_first++;
		}
	}

	void selectMatchingVertices(DLFLObjectPtr obj, DLFLVertexPtr vptr, DLFLVertexPtrArray &vparray) {
		vparray.clear();
		DLFLVertexPtrList::iterator vl_first=obj->beginVertex(), vl_last = obj->endVertex();

		while ( vl_first != vl_last )	{
			if ( (*vl_first)->numEdges() == vptr->numEdges() ) vparray.push_back(*vl_first);
			vl_first++;
		}
	}

	void selectFacesByArea(DLFLObjectPtr obj, DLFLFacePtr fptr, DLFLFacePtrArray &fparray, float delta ){
		fparray.clear();
		DLFLFacePtrList::iterator fl_first=obj->beginFace(), fl_last = obj->endFace();
		double area = fptr->getArea();
		while ( fl_first != fl_last )	{
			if ( (*fl_first)->getArea() <= (area+delta) && (*fl_first)->getArea() >= (area-delta) ) fparray.push_back(*fl_first);
			fl_first++;
		}
	}

	void selectFacesByColor(DLFLObjectPtr obj, DLFLFacePtr fptr, DLFLFacePtrArray &fparray, float delta ){
		//use delta later...
		fparray.clear();
		DLFLFacePtrList::iterator fl_first=obj->beginFace(), fl_last = obj->endFace();
		DLFLMaterialPtr matl = fptr->material();
		while ( fl_first != fl_last )	{
			if ( (*fl_first)->material() == matl ) fparray.push_back(*fl_first);
			fl_first++;
		}
	}

  void punchHoles( DLFLObjectPtr obj ) {
    // Go through list of faces and punch holes through faces that have type
    // flag set to FTHole
    // Assumes that the crust has already been created.
    DLFLFacePtrList::iterator fl_first=obj->beginFace(), fl_last=obj->endFace();
    DLFLFacePtrList hole_faces;
    DLFLFacePtr fp;
    while ( fl_first != fl_last ) {
      fp = (*fl_first);
      if ( fp->getType() == FTHole ) {
	hole_faces.push_back(fp);
      }
      ++fl_first;
    }
    // Each hole takes two faces away, and makes new ones that are not in the crust
    FaceIds faces = faceIds(obj);
    fl_first = hole_faces.begin(); fl_last = hole_faces.end();
    while ( fl_first != fl_last ) {
      fp = (*fl_first); ++fl_first;
      if ( !faces.count(fp) ) continue; // gone with the hole of the face it faced
      fp->resetType();
      const size_t index = crustIndex(faces, fp);
      if ( index >= crustSize() ) continue;
      faces.erase(crustfp1[index]); faces.erase(crustfp2[index]);
      makeHole(obj, index, true);
    }
  }

  void makeWireframe(DLFLObjectPtr obj, double crust_thickness, bool split) {
    // Make a wireframe from the given model.

    // First do a modified corner-cutting subdivision
    modifiedCornerCuttingSubdivide(obj,crust_thickness);

    // Split Valence 2 vertices if 'split' flag is true
    if ( split ) splitValence2Vertices(obj,-1.0);
  
    // Create a crust with specified thickness
    createCrustForWireframe(obj,crust_thickness);

    // Punch holes to get the wireframe
    punchHoles(obj);
  }

  void makeWireframe2(DLFLObjectPtr obj, double crust_thickness, double crust_width, bool split) {
    // Make a wireframe from the given model.
		// std::cout << crust_thickness << "\t" << crust_width << "\n";
    // First do a modified corner-cutting subdivision
    modifiedCornerCuttingSubdivide(obj,crust_width);

    // Split Valence 2 vertices if 'split' flag is true
    if ( split ) splitValence2Vertices(obj,-1.0);
  
    // Create a crust with specified thickness
    createCrustForWireframe(obj,crust_thickness);

    // Punch holes to get the wireframe
    punchHoles(obj);
  }

  bool makeWireframeWithColumns(DLFLObjectPtr obj, double wireframe_thickness, int wireframe_segments, const BeforeChange& changing) {
    if ( obj->num_edges() == 0 ) return true;
    if ( !(wireframe_thickness > 0) || wireframe_segments < 3 ) return false;
    DLFLObject columns;
    StoredModel(*obj).restore(columns);
    if ( !replaceByColumns(&columns,wireframe_thickness,size_t(wireframe_segments)) ) return false;
    if ( changing && !changing() ) return true;
    obj->swapMesh(columns);
    return true;
  }

} // end namespace
