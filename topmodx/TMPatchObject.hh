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

#ifndef _TM_PATCH_OBJECT_HH_
#define _TM_PATCH_OBJECT_HH_

#include "TMPatchFace.hh"

class TMPatchObject;
typedef TMPatchObject* TMPatchObjectPtr;

class TMPatchObject {
protected :

  uint uid;
  TMPatchFacePtrList patch_list;		// List of patch faces
  TMPatchFacePtrList::iterator it;
  int patchsize;				 // Size of each patch
  bool old;				 // the model has changed since the patches were made, or there are none yet

public :

  // Default constructor
  TMPatchObject( uint id ) : uid(id), patch_list(), patchsize(4), old(true) { }

  uint id( ) { return uid; };
  int size( ) { return patchsize; };
  const TMPatchFacePtrList& list( ) { return patch_list; };
  void for_each( void (TMPatchFace::*func)(void));

	/* stuart - bezier export */
	void objPatchWrite( std::ostream& o );

private :
     
  // Copy constructor - private to prevent access
  TMPatchObject(const TMPatchObject& tmpo)
    : patch_list(), patchsize(tmpo.patchsize), old(true) { }

  // Assignment operator - private to prevent access
  void operator=(const TMPatchObject& tmpo) { }
       
public :     
  // Destructor
  ~TMPatchObject() { destroyPatches(); }

protected :
  // Free the memory allocated for the patches
  void destroyPatches();
  // Build the list of patch faces
  void createPatches( DLFLObjectPtr obj );

public :

  void updateForPatches( DLFLObjectPtr obj );

  // To call when the model has changed, or when nothing shows the patches any more.
  // Frees them: on a large model they take most of the memory.
  void setOld() { destroyPatches(); old = true; }
  bool isOld() const { return old; }

  // Makes the patches if they are old. To call right before they are used, as making
  // them takes longer than anything else on a large model. Returns whether it has made
  // them: then they have no light yet.
  bool makeIfOld( DLFLObjectPtr obj ) {
    if ( !old ) return false;
    updateForPatches(obj);
    createPatches(obj);
    old = false;
    return true;
  }

  // Render the patches
  void renderPatches(void) {
    glPushMatrix();
    transform();
    for_each(&TMPatchFace::render);
    glPopMatrix();
  }

  // Render the object using wireframe patches
  void renderWireframePatches(void) {
    glPushMatrix();
    transform();
    //for_each(face_list.begin(), face_list.end(), outline);
    for_each(&TMPatchFace::outline);
    glPopMatrix();
  }

  // Render the object using point patches
  void renderPointPatches(void) {
    glPushMatrix();
    transform();
    //for_each(face_list.begin(), face_list.end(), controlpoints);
    for_each(&TMPatchFace::controlpoints);
    glPopMatrix();
  }

  void renderPatchBoundaries(void) {
    glPushMatrix();
    transform();
    //for_each(patch_list.begin(), patch_list.end(), tmpf_patch_boundary);
    for_each(&TMPatchFace::patch_boundary);
    glPopMatrix();
  }

  void renderPatchFaceBoundaries(void) {
    glPushMatrix();
    transform();
    //for_each(patch_list.begin(), patch_list.end(), tmpf_face_boundary);
    for_each(&TMPatchFace::face_boundary);
    glPopMatrix();
  }

  void renderPatchNormals(void) {
    glPushMatrix();
    transform();
    //for_each(patch_list.begin(), patch_list.end(), tmpf_render_normals);
    for_each(&TMPatchFace::renderNormals);
    glPopMatrix();
  }

  /* stuart - bezier export */
  void printPatchCVList( ) const {
    std::cout << "Patch CVs" << std::endl;
    TMPatchFacePtrList::const_iterator first = patch_list.begin(), last = patch_list.end();
    while( first != last ) {
      (*first)->print(std::cout);
      ++first;
    }
  }

	void transform( ) {
		double mat[16];
		DLFLObject::tr.fillArrayColumnMajor(mat);
		glMultMatrixd(mat);		
	}

};


#endif /* #ifndef _TM_PATCH_OBJECT_HH_ */

