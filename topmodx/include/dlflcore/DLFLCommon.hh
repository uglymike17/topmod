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

/**
 * \file DLFLCommon.hh
 */

#ifndef _DLFL_COMMON_HH_
#define _DLFL_COMMON_HH_

// Common includes, definitions and declarations for DLFL

#include <vector>
#include <list>
#include <cmath>
#include <algorithm>
#include <iterator>
#include <Vector2d.hh>
#include <Vector3d.hh>
#include <Matrix4x4.hh>
#include <Base/Portability.hh>
#include <Base/Inlines.hh>
#include <Base/StreamIO.hh>
#include <Graphics/Color.hh>
#include <cstdio>
#include <cstring>
#include <cstdlib>

#include <fstream>
#include <sstream>
#include <string>

typedef std::stringstream StringStream;

  // Removes the item from the list. What gets removed has often just been added,
  // or a tool goes through the list and removes one item after the other: so
  // this searches from both ends at once.
  template <class T>
  inline void removeFromList( std::list<T>& items, T item ) {
    typename std::list<T>::iterator front = items.begin(), back = items.end();
    while ( front != back ) {
      if ( *(--back) == item ) { items.erase(back); return; }
      if ( front == back ) return;
      if ( *front == item ) { items.erase(front); return; }
      ++front;
    }
  }

// Forward declare all the classes and define typedefs for simplicity

namespace DLFL {

  class DLFLVertex;
  class DLFLFaceVertex;
  class DLFLEdge;
  class DLFLFace;
  class DLFLObject;
  class DLFLMaterial;
  //class TMPatch;
  //class TMPatchFace;

  typedef DLFLVertex * DLFLVertexPtr;
  typedef DLFLFaceVertex * DLFLFaceVertexPtr;
  typedef DLFLEdge * DLFLEdgePtr;
  typedef DLFLFace * DLFLFacePtr;
  typedef DLFLObject * DLFLObjectPtr;
  typedef DLFLMaterial * DLFLMaterialPtr;
  //typedef TMPatch * TMPatchPtr;
  //typedef TMPatchFace * TMPatchFacePtr;

  typedef std::vector<DLFLVertex> DLFLVertexArray;
  typedef std::vector<DLFLVertexPtr> DLFLVertexPtrArray;
  typedef std::list<DLFLVertex> DLFLVertexList;
  typedef std::list<DLFLVertexPtr> DLFLVertexPtrList;

  typedef std::vector<DLFLFaceVertex> DLFLFaceVertexArray;
  typedef std::vector<DLFLFaceVertexPtr> DLFLFaceVertexPtrArray;
  typedef std::list<DLFLFaceVertex> DLFLFaceVertexList;
  typedef std::list<DLFLFaceVertexPtr> DLFLFaceVertexPtrList;

  typedef std::vector<DLFLEdge> DLFLEdgeArray;
  typedef std::vector<DLFLEdgePtr> DLFLEdgePtrArray;
  typedef std::list<DLFLEdge> DLFLEdgeList;
  typedef std::list<DLFLEdgePtr> DLFLEdgePtrList;

  typedef std::vector<DLFLFace> DLFLFaceArray;
  typedef std::vector<DLFLFacePtr> DLFLFacePtrArray;
  typedef std::list<DLFLFace> DLFLFaceList;
  typedef std::list<DLFLFacePtr> DLFLFacePtrList;

  typedef std::vector<DLFLObject> DLFLObjectArray;
  typedef std::vector<DLFLObjectPtr> DLFLObjectPtrArray;
  typedef std::list<DLFLObject> DLFLObjectList;
  typedef std::list<DLFLObjectPtr> DLFLObjectPtrList;

  typedef std::vector<DLFLMaterial> DLFLMaterialArray;
  typedef std::vector<DLFLMaterialPtr> DLFLMaterialPtrArray;
  typedef std::list<DLFLMaterial> DLFLMaterialList;
  typedef std::list<DLFLMaterialPtr> DLFLMaterialPtrList;

  typedef std::vector<Vector4d> Vector4dArray;
  typedef std::vector<Vector4dPtr> Vector4dPtrArray;
  typedef std::list<Vector4d> Vector4dList;
  typedef std::list<Vector4dPtr> Vector4dPtrList;

  typedef std::vector<Vector4dArray> Vector4dGrid;
  typedef std::vector<Vector4dPtrArray> Vector4dPtrGrid;

  typedef std::vector<Vector3d> Vector3dArray;
  typedef std::vector<Vector3dPtr> Vector3dPtrArray;
  typedef std::list<Vector3d> Vector3dList;
  typedef std::list<Vector3dPtr> Vector3dPtrList;

  typedef std::vector<Vector3dArray> Vector3dGrid;
  typedef std::vector<Vector3dPtrArray> Vector3dPtrGrid;

  typedef std::vector<Vector2d> Vector2dArray;
  typedef std::vector<Vector2dPtr> Vector2dPtrArray;
  typedef std::list<Vector2d> Vector2dList;
  typedef std::list<Vector2dPtr> Vector2dPtrList;

  typedef std::vector<Vector2dArray> Vector2dGrid;
  typedef std::vector<Vector2dPtrArray> Vector2dPtrGrid;

  typedef std::vector<double> DoubleArray;
  typedef std::list<double> DoubleList;

  typedef std::vector<DoubleArray> DoubleGrid;

  typedef std::vector<int> IntArray;
  typedef std::list<int> IntList;

  typedef std::vector<IntArray> IntGrid;

  // Define some types/flags needed for subdivision surfaces and other operations
  enum DLFLVertexType { 
    VTNormal=0, 
    VTNewFacePoint=1, 
    VTNewEdgePoint=2, 
    VTNewPoint=3, 
    VTOld=4, 
    VTNewSub=5,
    VTWireInside=6, 
    VTWire=7, 
    VTWireSubD=8, 
    VTWireSubDInside=9 };

  enum DLFLFaceVertexType { 
    FVTNormal=0, 
    FVTNew=1, 
    FVTWire=2 };

  enum DLFLEdgeType { 
    ETNormal=0, 
    ETNew=1, 
    ETCollapse=2, 
    ETCollapseAux=3,
    ETOriginal=4, 
    ETChull=5, 
    ETdoNotDelete=6, 
    ETdoDelete=7 };

  enum DLFLFaceType { 
    FTNormal=0, 
    FTNew=1, 
    FTHole=2, 
    FTHoleInside=3,
    FTWire=4 };


  //-- Common utility functions --//

  /*
    Remove node specified by index from vector specified by array
    It is assumed that order of elements within the array is not important.
    Copy the last element to the specified index and delete the last element.
    Iterators pointing to the deleted index and to the last element are invalidated.
    Relative ordering of iterators is also changed for index, last element and adjacent nodes.
  */

  template <class T, class Alloc>
  inline void remove(std::vector<T,Alloc>& array, typename std::vector<T,Alloc>::size_type index) {
    array[index] = array.back();
    array.pop_back();
  }

  // Functions to clear lists/arrays of pointers, where the lists/arrays own
  // the objects pointed to.
  // These are needed since the STL functions merely erase the node

  void erase_dvp(DLFLVertexPtr vp);
  void erase_dfvp(DLFLFaceVertexPtr fvp);
  void erase_dep(DLFLEdgePtr ep);
  void erase_dfp(DLFLFacePtr fp);
  void erase_dop(DLFLObjectPtr op);
  void erase_dmp(DLFLMaterialPtr mp);

  void clear(DLFLVertexPtrArray& vparray);
  void clear(DLFLFaceVertexPtrArray& fvparray);
  void clear(DLFLEdgePtrArray& eparray);
  void clear(DLFLFacePtrArray& fparray);
  void clear(DLFLObjectPtrArray& oparray);
  void clear(DLFLMaterialPtrArray& mparray);

  void clear(DLFLVertexPtrList& vplist);
  void clear(DLFLFaceVertexPtrList& fvplist);
  void clear(DLFLEdgePtrList& eplist);
  void clear(DLFLFacePtrList& fplist);
  void clear(DLFLObjectPtrList& oplist);
  void clear(DLFLMaterialPtrList& mplist);

} // end namespace

#endif /* #ifndef _DLFL_COMMON_HH_ */
