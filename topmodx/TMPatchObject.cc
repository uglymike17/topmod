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

#include "TMPatchObject.hh"

using namespace std;

void TMPatchObject::updateForPatches( DLFLObjectPtr obj ) {
  DLFLFacePtrList face_list = obj->getFaceList( );
  DLFLEdgePtrList edge_list = obj->getEdgeList( );
  DLFLVertexPtrList vertex_list = obj->getVertexList( );

  // Update information stored at each face, vertex, edge and corner for patch rendering

  // Compute doo-sabin coordinates for each face and store them in the auxcoord field of the corner
  // Update the auxcoord field of the face
  Vector3dArray coords;
  DLFLFacePtrList::iterator ffirst=face_list.begin(), flast=face_list.end();
  DLFLFacePtr fp;
  DLFLFaceVertexPtrArray corners;
  size_t valence;
       
  while ( ffirst != flast ) {
    fp = *ffirst; ++ffirst;
    fp->getCornersAndCoords(corners,coords);
    valence = coords.size();

    if ( valence > 0 ) {
      // Compute Doo-Sabin coordinates - Level 1
      DLFL::computeDooSabinCoords(coords);
      for (size_t i=0; i < valence; ++i) 
				corners[i]->setAuxCoords(coords[i]);

      // Compute Doo-Sabin coordinates - Level 2
      DLFL::computeDooSabinCoords(coords);
      for (size_t i=0; i < valence; ++i) 
				corners[i]->setDS2Coord2(coords[i]);

      // Compute the patch point and patch normal
      Vector3d pp, pn;
      DLFL::computeCentroidAndNormal(coords,pp,pn);
      fp->setAuxCoords(pp); fp->setAuxNormal(pn);
    }
  }

  // Compute patch point and normal for all edges
  DLFLEdgePtrList::iterator efirst=edge_list.begin(), elast=edge_list.end();
  DLFLEdgePtr ep;
  while ( efirst != elast ) {
    ep = *efirst; ++efirst;

    Vector3dArray p;
    ep->getEFCornersAuxCoords(p);
            
    // Compute Doo-Sabin coordinates - Level 2
    DLFL::computeDooSabinCoords(p);

    Vector3d pp,pn;
    computeCentroidAndNormal(p,pp,pn);
    ep->setAuxCoords(pp); ep->setAuxNormal(pn);

    DLFLFaceVertexPtrArray fvp;
    ep->getEFCorners(fvp);
    fvp[0]->setDS2Coord3(p[0]); fvp[1]->setDS2Coord1(p[1]);
    fvp[2]->setDS2Coord3(p[2]); fvp[3]->setDS2Coord1(p[3]);
  }

  // Compute patch point and normal for all vertices
  DLFLVertexPtrList::iterator vfirst=vertex_list.begin(), vlast=vertex_list.end();
  DLFLVertexPtr vp;
  while ( vfirst != vlast ) {
    vp = *vfirst; ++vfirst;
    Vector3dArray p;
    vp->getOrderedCornerAuxCoords(p);

    // Compute Doo-Sabin coordinates - Level 2
    DLFL::computeDooSabinCoords(p);

    Vector3d pp,pn;
    DLFL::computeCentroidAndNormal(p,pp,pn);
    vp->setAuxCoords(pp); vp->setAuxNormal(-pn); // Reverse the normal since the rotation order around the vertex is clockwise
            
    DLFLFaceVertexPtrArray fvp;
    vp->getOrderedCorners(fvp);
    for (size_t i=0; i < fvp.size(); ++i) 
      fvp[i]->setDS2Coord0(p[i]);
  }
}

void TMPatchObject::for_each(void (TMPatchFace::*func)(void)) {
  for( it = patch_list.begin(); it != patch_list.end(); it++ ) {
    TMPatchFacePtr pfp = *it;
    (pfp->*func)();
  }
}

// Free the memory allocated for the patches
void TMPatchObject::destroyPatches() {
	TMPatchFacePtrList::iterator first = patch_list.begin(), last = patch_list.end();
	TMPatchFacePtr pfp = NULL;
	while ( first != last ) {
		pfp = (*first); ++first;
		delete pfp;
	}
	patch_list.clear();
}

// Build the list of patch faces
void TMPatchObject::createPatches( DLFLObjectPtr obj ) {
  destroyPatches();
	TMPatchMap patchMap; // the patch of each corner, while they are made
  DLFLFacePtrList face_list = obj->getFaceList( );
	DLFLFacePtrList::iterator ffirst = face_list.begin(), flast = face_list.end();
	DLFLFacePtr fp = NULL;
	TMPatchFacePtr pfp = NULL;

	while ( ffirst != flast ) {
		fp = (*ffirst); ++ffirst;
		// In a damaged mesh, with faces whose corners are in the wrong order, some
		// corners have no edge. Such a face gets no patches.
		bool allEdges = true;
		DLFLFaceVertexPtrArray corners;
		fp->getCorners(corners);
		for ( DLFLFaceVertexPtr c : corners )
			if ( c->getEdgePtr() == NULL ) allEdges = false;
		if ( !allEdges ) continue;
		pfp = new TMPatchFace(patchsize);
		pfp->createPatches(fp, patchMap);
		patch_list.push_back(pfp);
	}

	// Adjust the edge points for all patches
	DLFLEdgePtrList edge_list = obj->getEdgeList();
	DLFLEdgePtrList::iterator efirst = edge_list.begin(), elast = edge_list.end();
	DLFLEdgePtr ep = NULL;
	DLFLFaceVertexPtr fvp1,fvp2;
	TMPatchPtr pp1, pp2;
	Vector3d p00,p01,p10,p11,ip;
	while ( efirst != elast ) {
		ep = (*efirst); ++efirst;
		ep->getCorners(fvp1,fvp2);
		pp1 = getPatchPtr(patchMap,fvp1); pp2 = getPatchPtr(patchMap,fvp2);

		if( pp1 == NULL || pp2 == NULL )
			continue;

		p00 = pp1->getControlPoint(2,0); 
		p01 = pp2->getControlPoint(2,0);
		p10 = pp1->getControlPoint(3,1); 
		p11 = pp2->getControlPoint(3,1);
		ip = intersectCoplanarLines(p00,p01,p10,p11);

		pp1->setControlPoint(3,0,ip); pp2->setControlPoint(3,0,ip);
		pp1->updateGLPointArray(); pp2->updateGLPointArray();

		pp1 = getPatchPtr(patchMap,fvp1->next()); pp2 = getPatchPtr(patchMap,fvp2->next());
		pp1->setControlPoint(0,3,ip); pp2->setControlPoint(0,3,ip);
		pp1->updateGLPointArray(); pp2->updateGLPointArray();
	}

	// Adjust the vertex points for 4-valence vertices
	DLFLVertexPtrList vertex_list = obj->getVertexList( );
	DLFLVertexPtrList::iterator vfirst = vertex_list.begin(), vlast = vertex_list.end();
	DLFLVertexPtr vp = NULL;
	while ( vfirst != vlast ) {
		vp = (*vfirst); ++vfirst;
		if ( vp->valence() == 4 ) {
			DLFLFaceVertexPtrArray vcorners;
			vp->getOrderedCorners(vcorners);
			// In a damaged mesh: not all four corners are found, or have patches
			if ( vcorners.size() != 4 ) continue;
			bool allPatches = true;
			for ( int i = 0; i < 4; ++i )
				if ( getPatchPtr(patchMap,vcorners[i]) == NULL ) allPatches = false;
			if ( !allPatches ) continue;
			pp1 = getPatchPtr(patchMap,vcorners[0]); pp2 = getPatchPtr(patchMap,vcorners[2]);

			p00 = pp1->getControlPoint(1,0); p01 = pp2->getControlPoint(1,0);
			p10 = pp1->getControlPoint(0,1); p11 = pp2->getControlPoint(0,1);
			ip = intersectCoplanarLines(p00,p01,p10,p11);
				
			for( int i = 0; i < 4; ++i ) {
				pp1 = getPatchPtr(patchMap,vcorners[i]);
				pp1->setControlPoint(0,0,ip);
				pp1->updateGLPointArray();
			}
		}
	}
}

/* stuart - bezier export */
void TMPatchObject::objPatchWrite( ostream& o ) {
  o << "g patches" << '\n'
    << "mg 1 0.5"  << '\n' << '\n';
  TMPatchFacePtrList::const_iterator first = patch_list.begin(), last = patch_list.end();
  int i = 0;
  int v = 0;
  while( first != last ) {
    o << "# Face " << NumberText(i+1) << '\n';
    size_t npatches = (*first)->print(o);
    size_t j = 0;
    while( j < npatches ) {
      o << "# Patch" << NumberText(i+j+1) << '\n';
      o << "cstype bezier" << '\n'
	<< "deg 3 3" << '\n'
	<< "surf 0.000000 1.000000 0.000000 1.000000 " 
	<< NumberText(1+v) << " " << NumberText(2+v) << " " << NumberText(3+v) << " " << NumberText(4+v) << " " << NumberText(5+v) << " " << NumberText(6+v) << " " << NumberText(7+v) << " " << NumberText(8+v) << " " << NumberText(9+v) << " " << NumberText(10+v) << " " << NumberText(11+v) << " " << NumberText(12+v) << " " << NumberText(13+v) << " " << NumberText(14+v) << " " << NumberText(15+v) << " " << NumberText(16+v) << '\n'
	<< "parm u 0.000000 1.000000" << '\n'
	<< "parm v 0.000000 1.000000" << '\n'
	<< "end" << '\n' << '\n';
      j++;
      v += 16;
    }
    ++first;
    i++;
  }
}
