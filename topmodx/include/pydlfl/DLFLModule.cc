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

// Python comes first
#include "PythonInclude.hh"
#include "DLFLModule.hh"

#include <DLFLCore.hh>
#include <DLFLExtrude.hh>
#include <DLFLSubdiv.hh>
#include <DLFLDual.hh>
#include <DLFLConnect.hh>
#include <DLFLCrust.hh>

#include <climits>

using namespace std;

typedef DLFL::DLFLFaceVertex Corner;
typedef DLFL::DLFLFaceVertexPtr CornerPtr;
typedef DLFL::DLFLFaceVertexPtrArray CornerPtrArray;

/// Prototypes

/* Object Management */
static PyObject *dlfl_load_obj(PyObject *self, PyObject *args);
static PyObject *dlfl_kill_obj(PyObject *self, PyObject *args);
static PyObject *dlfl_switch_obj(PyObject *self, PyObject *args);
static PyObject *dlfl_save_obj(PyObject *self, PyObject *args);
// static PyObject *dlfl_save_lg3d(PyObject *self, PyObject *args);
// static PyObject *dlfl_save_stl(PyObject *self, PyObject *args);
//static PyObject *dlfl_query_obj(PyObject *self, PyObject *args);

/* Core */
static PyObject *dlfl_insert_edge(PyObject *self, PyObject *args);
static PyObject *dlfl_delete_edge(PyObject *self, PyObject *args);
static PyObject *dlfl_collapse_edge(PyObject *self, PyObject *args);
static PyObject *dlfl_subdivide_edge(PyObject *self, PyObject *args);

static PyObject *dlfl_create_vertex(PyObject *self, PyObject *args);
static PyObject *dlfl_remove_vertex(PyObject *self, PyObject *args);

static PyObject *dlfl_create_face(PyObject *self, PyObject *args);

/* Remove from then object's lists, then delete from memory */
/* DANGEROUS!! - don't work in GUI mode, better to just use deleteEdge */
//static PyObject *dlfl_destroy_vertex(PyObject *self, PyObject *args);
//static PyObject *dlfl_destroy_edge(PyObject *self, PyObject *args);
//static PyObject *dlfl_destroy_face(PyObject *self, PyObject *args);

/* IDs */
static PyObject *dlfl_faces(PyObject *self, PyObject *args);
static PyObject *dlfl_edges(PyObject *self, PyObject *args);
static PyObject *dlfl_verts(PyObject *self, PyObject *args);
static PyObject *dlfl_corners(PyObject *self, PyObject *args);

//static PyObject *dlfl_boundary_walk(PyObject *self, PyObject *args);
static PyObject *dlfl_walk(PyObject *self, PyObject *args);
static PyObject *dlfl_corner_walk(PyObject *self, PyObject *args);
static PyObject *dlfl_next(PyObject *self, PyObject *args);
static PyObject *dlfl_prev(PyObject *self, PyObject *args);
static PyObject *dlfl_cornerFromEdgeFace(PyObject *self, PyObject *args);
static PyObject *dlfl_saveCorner(PyObject *self, PyObject *args);
static PyObject *dlfl_restoreCorner(PyObject *self, PyObject *args);
//static PyObject *dlfl_walk_vertices(PyObject *self, PyObject *args);
//static PyObject *dlfl_walk_edges(PyObject *self, PyObject *args);

/* Info */
static PyObject *dlfl_print_object(PyObject *self, PyObject *args);
static PyObject *dlfl_vertexInfo(PyObject *self, PyObject *args);
static PyObject *dlfl_vertexEdges(PyObject *self, PyObject *args);
static PyObject *dlfl_edgeInfo(PyObject *self, PyObject *args);
static PyObject *dlfl_faceInfo(PyObject *self, PyObject *args);
static PyObject *dlfl_cornerInfo(PyObject *self, PyObject *args);
static PyObject *dlfl_centroid(PyObject *self, PyObject *args);

/* Auxiliary */
static PyObject *dlfl_extrude(PyObject *self, PyObject *args);
static PyObject *dlfl_subdivide(PyObject *self, PyObject *args);
static PyObject *dlfl_subdivide_face(PyObject *self, PyObject *args);
static PyObject *dlfl_subdivide_faces(PyObject *self, PyObject *args);
static PyObject *dlfl_dual(PyObject *self, PyObject *args);
static PyObject *dlfl_connectEdges(PyObject *self, PyObject *args);
static PyObject *dlfl_connectCorners(PyObject *self, PyObject *args);
static PyObject *dlfl_connectFaces(PyObject *self, PyObject *args);
static PyObject *dlfl_addHandle(PyObject *self, PyObject *args);
static PyObject *dlfl_rindmodel(PyObject *self, PyObject *args);
static PyObject *dlfl_wireframe(PyObject *self, PyObject *args);
static PyObject *dlfl_column(PyObject *self, PyObject *args);
//static PyObject *dlfl_sierpinsky(PyObject *self, PyObject *args);
//static PyObject *dlfl_multiface(PyObject *self, PyObject *args);
//static PyObject *dlfl_menger(PyObject *self, PyObject *args);

/* Transform */
static PyObject *dlfl_translate(PyObject *self, PyObject *args);
static PyObject *dlfl_scale(PyObject *self, PyObject *args);
static PyObject *dlfl_freezeTrans(PyObject *self, PyObject *args);
static PyObject *dlfl_move(PyObject *self, PyObject *args);

PyMODINIT_FUNC initdlfl(void);

static PyMethodDef DLFLMethods[] = {
	/* Object Management */
  {"load",           dlfl_load_obj,       METH_VARARGS, "load(string)"},
  {"save",           dlfl_save_obj,       METH_VARARGS, "save(string)"},  
  // {"saveLG3d",       dlfl_save_lg3d,      METH_VARARGS, "saveLG3d(string)"},  
  // {"saveSTL",        dlfl_save_stl,       METH_VARARGS, "saveSTL(string)"},  
  {"kill",           dlfl_kill_obj,       METH_VARARGS, "kill(object id)"},
  {"switch",         dlfl_switch_obj,     METH_VARARGS, "switch(object id)"},
  //{"query",          dlfl_query_obj,      METH_VARARGS, "query()"},
	/* Core */
  {"insertEdge",     dlfl_insert_edge,    METH_VARARGS, "Inserts an Edge"},
  {"deleteEdge",     dlfl_delete_edge,    METH_VARARGS, "Delete an Edge."},
  {"collapseEdge",   dlfl_collapse_edge,  METH_VARARGS, "Collapse an Edge."},
  {"subdivideEdge",  dlfl_subdivide_edge, METH_VARARGS, "Subdivide an Edge."},
	{"createVertex",   dlfl_create_vertex,  METH_VARARGS, "Create a vertex at (x,y,z)"},
	{"removeVertex",   dlfl_remove_vertex,  METH_VARARGS, "Remove a vertex by ID"},
	/*{"destroyVertex",  dlfl_destroy_vertex, METH_VARARGS, "Remove a vertex from the object"},
	{"destroyEdge",    dlfl_destroy_edge,   METH_VARARGS, "Remove a edge from the object"},
	{"destroyFace",    dlfl_destroy_face,   METH_VARARGS, "Remove a face from the object"},*/
	{"createFace",     dlfl_create_face,    METH_VARARGS, "Create a face from a list of coordinates (specified as 3-tuples)"},
	/* IDs */
  {"faces",          dlfl_faces,          METH_VARARGS, "Grab all/selected the faces of the object"},
  {"edges",          dlfl_edges,          METH_VARARGS, "Grab all/selected the edges of the object"},
  {"verts",          dlfl_verts,          METH_VARARGS, "Grab all/selected the vertices of the object"},
  {"corners",        dlfl_corners,        METH_VARARGS, "Grab all/selected the face-vertices of the object"},
  {"walk",           dlfl_walk,           METH_VARARGS, "Walk around a face and get all of the vertices/edges in lists"},
  {"cornerWalk",     dlfl_corner_walk,    METH_VARARGS, "Walk around a face and get all of the corners in a list"},
  {"next",           dlfl_next,           METH_VARARGS, "Walk to next corner in Linked List"},
  {"prev",           dlfl_prev,           METH_VARARGS, "Walk to previous corner in Linked List"},
  {"getCorner",  dlfl_cornerFromEdgeFace, METH_VARARGS, "Get a corner given an edge and a face pointer"},
  {"saveCorner",     dlfl_saveCorner,     METH_VARARGS, "Saves a corner by grabbing a corner ID. This can then be restored later. This is useful when performing operations like insertEdge that change face ids"},
  {"restoreCorner",  dlfl_restoreCorner,  METH_VARARGS, "Restores a corner from a corner ID. Returns (faceid,vertexid). This is useful when performing operations like insertEdge that change face ids"},
  /*{"walkVertices",   dlfl_walk_vertices,  METH_VARARGS, "walk_vertices(int)"},
		{"walkEdges",      dlfl_walk_edges,     METH_VARARGS, "walk_edges(int)"},*/
	/* Info */
  {"printObject",   dlfl_print_object,   METH_VARARGS, "Print object information"},
  {"vertexInfo",    dlfl_vertexInfo,     METH_VARARGS, "Position,Valence,etc into dictionary"},
  {"vertexEdges",    dlfl_vertexEdges,     METH_VARARGS, "List of Edges IDs"},
  {"edgeInfo",      dlfl_edgeInfo,       METH_VARARGS, "Midpoint,Verts,etc into dictionary"},
  {"faceInfo",      dlfl_faceInfo,       METH_VARARGS, "Centroid,Verts,etc into dictionary"},
	{"cornerInfo",    dlfl_cornerInfo,     METH_VARARGS, "Face,Vertex,Edge,etc into dictionary"},
  {"centroid",      dlfl_centroid,       METH_VARARGS, "Get centroid of vertices"},
  /* Auxiliary Below */
  {"extrude",        dlfl_extrude,        METH_VARARGS, "Extrude a face"},
  {"subdivide",      dlfl_subdivide,      METH_VARARGS, "Subdivide a mesh"},
  {"subdivideFace",  dlfl_subdivide_face, METH_VARARGS, "Subdivide a Face"},
  {"subdivideFaces",  dlfl_subdivide_faces, METH_VARARGS, "Subdivide a list of Faces"},
  {"dual",           dlfl_dual,           METH_VARARGS, "Dual of mesh"},
  {"connectEdges",   dlfl_connectEdges,   METH_VARARGS, "Connect an edge on one face with another"},
  {"connectCorners", dlfl_connectCorners, METH_VARARGS, "Connect two corners (i.e. Add Hole/Handle)"},
  {"connectFaces",   dlfl_connectFaces,   METH_VARARGS, "Connect two faces (i.e. Add Hole/Handle Closest Vertex)"},
  {"addHandle",      dlfl_addHandle,      METH_VARARGS, "Connect two faces (i.e. Add Hole/Handle Shape Interpolation). Choose either \"hermite\" or \"bezier\""},
	{"rind",           dlfl_rindmodel,      METH_VARARGS, "Rind modeling. Given a set of faces, create a crust"},
	{"wireframe",      dlfl_wireframe,      METH_VARARGS, "Creates a wireframe of the mesh"},
	{"column",         dlfl_column,         METH_VARARGS, "Creates a wireframe of the mesh via column modeling"},
	/*	{"sierpinsky",     dlfl_sierpinsky,     METH_VARARGS, ""},
	{"multiface",      dlfl_multiface,      METH_VARARGS, ""},
	{"menger",         dlfl_menger,         METH_VARARGS, ""},*/
	/* Transform */
  {"translate",      dlfl_translate,      METH_VARARGS, "Translate Object"},
  {"scale",          dlfl_scale,          METH_VARARGS, "Scale Object"},
	{"freezeTrans",    dlfl_freezeTrans,    METH_VARARGS, "Freeze Transformations"},
  {"move",      dlfl_move,      METH_VARARGS, "Move Vertices"},
  {NULL, NULL, 0, NULL}        /* Sentinel */
};

static PyObject *DLFLError;
static bool usingGUI = false;

// Pointer to the current object that we are editing
static DLFL::DLFLObject *currObj = 0;
static DLFL::DLFLObjectPtrArray objArray;

/**
 * Checks. Each one raises dlfl.error with a message when it fails, so that
 * a command can simply return NULL then.
 */

// The model the commands work on
static DLFL::DLFLObjectPtr model() {
	if( !currObj )
		PyErr_SetString(DLFLError, usingGUI ? "There is no model" : "There is no model: load() one first");
	return currObj;
}

static DLFL::DLFLFacePtr findFace(DLFL::DLFLObjectPtr obj, int id) {
	DLFL::DLFLFacePtr fp = id >= 0 ? obj->findFace(id) : NULL;
	if( !fp )
		PyErr_Format(DLFLError, "There is no face %d", id);
	return fp;
}

static DLFL::DLFLEdgePtr findEdge(DLFL::DLFLObjectPtr obj, int id) {
	DLFL::DLFLEdgePtr ep = id >= 0 ? obj->findEdge(id) : NULL;
	if( !ep )
		PyErr_Format(DLFLError, "There is no edge %d", id);
	return ep;
}

static DLFL::DLFLVertexPtr findVertex(DLFL::DLFLObjectPtr obj, int id) {
	DLFL::DLFLVertexPtr vp = id >= 0 ? obj->findVertex(id) : NULL;
	if( !vp )
		PyErr_Format(DLFLError, "There is no vertex %d", id);
	return vp;
}

// A corner, given as (face ID, vertex ID)
static CornerPtr findCorner(DLFL::DLFLObjectPtr obj, int faceId, int vertId) {
	DLFL::DLFLFacePtr fp = findFace(obj, faceId);
	if( !fp )
		return NULL;
	CornerPtr fvp = vertId >= 0 ? fp->findFaceVertex(vertId) : NULL;
	if( !fvp )
		PyErr_Format(DLFLError, "Face %d has no corner at vertex %d", faceId, vertId);
	return fvp;
}

// An ID out of a list of IDs
static bool listId(PyObject *list, Py_ssize_t i, const char *what, int &id) {
	PyObject *item = PyList_GetItem(list, i);
	if( !PyLong_Check(item) ) {
		PyErr_Format(PyExc_TypeError, "Item %zd of the list is not a %s ID", i, what);
		return false;
	}
	long value = PyLong_AsLong(item);
	if( value == -1 && PyErr_Occurred() )
		return false;
	id = value < INT_MIN || value > INT_MAX ? -1 : int(value);
	return true;
}

// The faces of a list of face IDs
static bool faceList(DLFL::DLFLObjectPtr obj, PyObject *list, DLFL::DLFLFacePtrArray &faces) {
	for( Py_ssize_t i = 0; i < PyList_Size(list); i++ ) {
		int id;
		if( !listId(list, i, "face", id) )
			return false;
		DLFL::DLFLFacePtr fp = findFace(obj, id);
		if( !fp )
			return false;
		faces.push_back(fp);
	}
	return true;
}

// The vertices of a list of vertex IDs
static bool vertexList(DLFL::DLFLObjectPtr obj, PyObject *list, DLFL::DLFLVertexPtrArray &verts) {
	for( Py_ssize_t i = 0; i < PyList_Size(list); i++ ) {
		int id;
		if( !listId(list, i, "vertex", id) )
			return false;
		DLFL::DLFLVertexPtr vp = findVertex(obj, id);
		if( !vp )
			return false;
		verts.push_back(vp);
	}
	return true;
}

// A Python list of numbers
static PyObject *intList(const std::vector<int> &ids) {
	PyObject *list = PyList_New(ids.size());
	if( !list )
		return NULL;
	for( size_t i = 0; i < ids.size(); i++ )
		PyList_SET_ITEM(list, i, PyLong_FromLong(ids[i]));
	return list;
}

/**
 *  Load/Save Files
 */

static PyObject *
dlfl_load_obj(PyObject *self, PyObject *args)
{
  char *filename;
  Py_ssize_t size;
  int objId = -1;

  if( !PyArg_ParseTuple(args, "s#", &filename, &size) )
    return NULL;

  if( !usingGUI ) {
    DLFL::DLFLObjectPtr obj = DLFL::readObjectFile( filename );
    if( !obj ) {
      PyErr_Format(DLFLError, "Could not read %s", filename);
      return NULL;
    }
    currObj = obj;
    objArray.push_back( currObj );
    objId = (int)objArray.size()-1;
  }
  return Py_BuildValue("i", objId );
}

// The index of a model that load() read
static bool modelIndex(PyObject *args, int &idx) {
  if( !PyArg_ParseTuple(args, "i", &idx) )
    return false;
  if( idx < 0 || idx >= (int)objArray.size() ) {
    PyErr_Format(DLFLError, "There is no model %d", idx);
    return false;
  }
  return true;
}

static PyObject *
dlfl_kill_obj(PyObject *self, PyObject *args)
{
  int idx;
  if( !modelIndex(args, idx) )
    return NULL;

  objArray.erase( objArray.begin() + idx );
  currObj = NULL;

  Py_RETURN_NONE;
}

static PyObject *
dlfl_switch_obj(PyObject *self, PyObject *args)
{
  int idx;
  if( !modelIndex(args, idx) )
    return NULL;
  currObj = objArray[idx];
  return Py_BuildValue("i", idx );
}

static PyObject *
dlfl_save_obj(PyObject *self, PyObject *args)
{
  char *filename = NULL; Py_ssize_t size;
  if( !PyArg_ParseTuple(args, "|s#", &filename, &size) )
    return NULL;
  DLFL::DLFLObjectPtr obj = model();
  if( !obj )
    return NULL;
  if( !filename && !obj->getFilename() ) {
    PyErr_SetString(DLFLError, "The model has no file name yet: give one");
    return NULL;
  }
  if( !DLFL::writeObjectFile( obj, filename ) ) {
    PyErr_Format(DLFLError, "Could not write %s", filename ? filename : obj->getFilename());
    return NULL;
  }
  Py_RETURN_TRUE;
}

/**
 * Insert/Delete/Collapse/Subdivide Edge
 */

static PyObject *
dlfl_insert_edge(PyObject *self, PyObject *args)
{
  int faceId1, vertId1, faceId2, vertId2;
  int check = 1;

  if( !PyArg_ParseTuple(args, "(ii)(ii)|p", &faceId1, &vertId1, &faceId2, &vertId2, &check) )
    return NULL;
  DLFL::DLFLObjectPtr obj = model();
  if( !obj || !findCorner(obj, faceId1, vertId1) || !findCorner(obj, faceId2, vertId2) )
    return NULL;

  uint f1 = faceId1, v1 = vertId1, f2 = faceId2, v2 = vertId2;
  uint f1b = 0, v1b = 0, f2b = 0, v2b = 0;
  int edgeId = DLFL::insertEdge( obj, f1, v1, f2, v2, f1b, v1b, f2b, v2b, check, false );
  obj->clearSelected( );

  return Py_BuildValue("i,(ii)(ii)(ii)(ii)", edgeId, f1, v1, f2, v2, f1b, v1b, f2b, v2b );
}

static PyObject *
dlfl_delete_edge(PyObject *self, PyObject *args)
{
	int edgeId;
  if( !PyArg_ParseTuple(args, "i", &edgeId) )
    return NULL;
  DLFL::DLFLObjectPtr obj = model();
  if( !obj || !findEdge(obj, edgeId) )
    return NULL;

  std::vector<int> faceIds = DLFL::deleteEdgeID( obj, edgeId );
  obj->clearSelected( );
	return intList(faceIds);
}

static PyObject *
dlfl_collapse_edge(PyObject *self, PyObject *args)
{
  int edgeId;
  if( !PyArg_ParseTuple(args, "i", &edgeId) )
    return NULL;
  DLFL::DLFLObjectPtr obj = model();
  if( !obj || !findEdge(obj, edgeId) )
    return NULL;

  int vertId = DLFL::collapseEdgeID( obj, edgeId );
  obj->clearSelected( );
  return Py_BuildValue("i", vertId );
}

// subdivideEdge(edge) or subdivideEdge(divisions, edge)
static PyObject *
dlfl_subdivide_edge(PyObject *self, PyObject *args)
{
  int edgeId, numDivs = 2;
  const bool divisions = PyTuple_Size(args) > 1;
  if( divisions ? !PyArg_ParseTuple(args, "ii", &numDivs, &edgeId) : !PyArg_ParseTuple(args, "i", &edgeId) )
    return NULL;
  DLFL::DLFLObjectPtr obj = model();
  if( !obj || !findEdge(obj, edgeId) )
    return NULL;
  if( numDivs < 2 ) {
    PyErr_Format(DLFLError, "An edge can't be divided into %d pieces", numDivs);
    return NULL;
  }

  std::vector<int> verts;
  if( divisions )
    verts = DLFL::subdivideEdgeID( obj, numDivs, edgeId );
  else
    verts.push_back( DLFL::subdivideEdgeID( obj, edgeId ) );
  obj->clearSelected( );
  return intList(verts);
}


static PyObject *dlfl_create_vertex(PyObject *self, PyObject *args) {
	double x, y, z;

	if( !PyArg_ParseTuple(args, "(ddd)", &x, &y, &z) )
			return NULL;

	if( !usingGUI ) {
		if( currObj == NULL )
			currObj = new DLFL::DLFLObject;
	}
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	DLFL::DLFLFaceVertexPtr fvp = obj->createPointSphere(Vector3d(x,y,z));
	return Py_BuildValue("(ii)", fvp->getFaceID(), fvp->getVertexID() );
}

// Only a vertex without edges, as createVertex() makes it
static PyObject *dlfl_remove_vertex(PyObject *self, PyObject *args) {
	int vid;
	if( !PyArg_ParseTuple(args, "i", &vid) )
		return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	DLFL::DLFLVertexPtr vp = findVertex(obj, vid);
	if( !vp )
		return NULL;
	DLFL::DLFLFaceVertexPtrList corners = vp->getFaceVertexList();
	if( corners.size() != 1 || corners.front()->getEdgePtr() != NULL ) {
		PyErr_Format(DLFLError, "Vertex %d has edges: only a vertex on its own can be removed", vid);
		return NULL;
	}
	obj->removePointSphere( corners.front() );
	obj->clearSelected( );
	Py_RETURN_NONE;
}

static PyObject *dlfl_create_face(PyObject *self, PyObject *args) {
	PyObject *list;
	int bothNew = 0;
	if( !PyArg_ParseTuple(args, "O!|p", &PyList_Type, &list, &bothNew) )
		return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;

	std::vector<Vector3d> varray;
	for( Py_ssize_t i = 0; i < PyList_Size(list); i++ ) {
		PyObject *tuple = PyList_GetItem(list, i);
		Vector3d vec;
		if( !PyArg_ParseTuple(tuple, "ddd", &vec[0], &vec[1], &vec[2]) ) {
			PyErr_Clear();
			PyErr_Format(PyExc_TypeError, "Item %zd of the list is not a point (x, y, z)", i);
			return NULL;
		}
		varray.push_back(vec);
	}
	if( varray.size() < 3 ) {
		PyErr_SetString(DLFLError, "A face needs at least 3 points");
		return NULL;
	}

	DLFL::DLFLFacePtrArray fpa = obj->createFace( varray, NULL, bothNew );
	if( !bothNew )
		obj->lastFace()->setType(DLFL::FTNew);
	obj->clearSelected( );

	if( fpa.size() == 2 )
		return Py_BuildValue( "ii", fpa[0]->getID(), fpa[1]->getID() );
	Py_RETURN_NONE;
}

/* Mesh Identification Helpers (Verts,Edges,Faces, FaceVertices ) */

// In the window, the selected ones by default; else all
static bool selectedOnly(PyObject *args, int &selected) {
  selected = usingGUI;
  return PyArg_ParseTuple(args, "|p", &selected );
}

static PyObject *
dlfl_faces(PyObject *self, PyObject *args)
{
  int selected;
  if( !selectedOnly(args, selected) )
    return NULL;
  DLFL::DLFLObjectPtr obj = model();
  if( !obj )
    return NULL;

  std::vector<int> ids;
  if( selected ) {
    for( DLFL::DLFLFacePtr fp : obj->sel_fptr_array )
      ids.push_back(fp->getID());
  } else {
    for( DLFL::DLFLFacePtr fp : obj->getFaceList() )
      ids.push_back(fp->getID());
  }
  return intList(ids);
}

static PyObject *
dlfl_edges(PyObject *self, PyObject *args)
{
  int selected;
  if( !selectedOnly(args, selected) )
    return NULL;
  DLFL::DLFLObjectPtr obj = model();
  if( !obj )
    return NULL;

  std::vector<int> ids;
  if( selected ) {
    for( DLFL::DLFLEdgePtr ep : obj->sel_eptr_array )
      ids.push_back(ep->getID());
  } else {
    for( DLFL::DLFLEdgePtr ep : obj->getEdgeList() )
      ids.push_back(ep->getID());
  }
  return intList(ids);
}

static PyObject *
dlfl_verts(PyObject *self, PyObject *args)
{
  int selected;
  if( !selectedOnly(args, selected) )
    return NULL;
  DLFL::DLFLObjectPtr obj = model();
  if( !obj )
    return NULL;

  std::vector<int> ids;
  if( selected ) {
    for( DLFL::DLFLVertexPtr vp : obj->sel_vptr_array )
      ids.push_back(vp->getID());
  } else {
    for( DLFL::DLFLVertexPtr vp : obj->getVertexList() )
      ids.push_back(vp->getID());
  }
  return intList(ids);
}

static PyObject *
dlfl_corners(PyObject *self, PyObject *args)
{
  int selected;
  if( !selectedOnly(args, selected) )
    return NULL;
  DLFL::DLFLObjectPtr obj = model();
  if( !obj )
    return NULL;

  CornerPtrArray fvpa;
  if( selected ) {
    fvpa = obj->sel_fvptr_array;
  } else {
    for( DLFL::DLFLFacePtr fp : obj->getFaceList() ) {
      CornerPtr head = fp->front();
      CornerPtr curr = head;
      if( !head )
        continue;
      do {
        fvpa.push_back(curr);
        DLFL::advance(curr);
      } while(curr != head);
    }
  }
  PyObject *fvlist = PyList_New(fvpa.size());
  if( !fvlist )
    return NULL;
  for( size_t i = 0; i < fvpa.size(); i++ )
    PyList_SET_ITEM(fvlist, i, Py_BuildValue("(ii)", fvpa[i]->getFaceID(), fvpa[i]->getVertexID()));
  return fvlist;
}

static PyObject *dlfl_corner_walk(PyObject *self, PyObject *args) {
  int faceId;
  if( !PyArg_ParseTuple(args, "i", &faceId) )
    return NULL;
  DLFL::DLFLObjectPtr obj = model();
  if( !obj || !findFace(obj, faceId) )
    return NULL;

  vector<int> verts; // output: verts walked
  vector<int> edges; // not using here, just to pass
	obj->walk( faceId, verts, edges );

  PyObject *list = PyList_New(verts.size());
  if( !list )
    return NULL;
  for( size_t i = 0; i < verts.size(); i++)
    PyList_SET_ITEM(list, i, Py_BuildValue("(ii)", faceId, verts[i]));
  return list;
}

static PyObject *dlfl_walk(PyObject *self, PyObject *args) {
  int faceId; // input: face to walk
  if( !PyArg_ParseTuple(args, "i", &faceId) )
    return NULL;
  DLFL::DLFLObjectPtr obj = model();
  if( !obj || !findFace(obj, faceId) )
    return NULL;

	vector<int> verts; // output: verts walked
  vector<int> edges; // output: edges walked
  obj->walk( faceId, verts, edges );

  PyObject *vlist = intList(verts);
  PyObject *elist = intList(edges);
  PyObject *ret = vlist && elist ? Py_BuildValue("OO", vlist, elist) : NULL;
  Py_XDECREF(vlist);
  Py_XDECREF(elist);
  return ret;
}

// The corner after or before (face, vertex)
static PyObject *walkCorner(PyObject *args, bool forward) {
	int faceId, vertId;
	if( !PyArg_ParseTuple(args, "(ii)", &faceId, &vertId) )
    return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	CornerPtr fvp1 = findCorner(obj, faceId, vertId);
	if( !fvp1 )
		return NULL;
	CornerPtr fvp2 = forward ? fvp1->next() : fvp1->prev();
  return Py_BuildValue("(ii)", fvp2->getFaceID(), fvp2->getVertexID() );
}

static PyObject *dlfl_next(PyObject *self, PyObject *args) {
	return walkCorner(args, true);
}

static PyObject *dlfl_prev(PyObject *self, PyObject *args) {
	return walkCorner(args, false);
}

static PyObject *dlfl_cornerFromEdgeFace(PyObject *self, PyObject *args) {
	int faceId, edgeId;
	if( !PyArg_ParseTuple(args, "ii", &edgeId, &faceId) )
    return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	DLFL::DLFLEdgePtr ep = findEdge(obj, edgeId);
	DLFL::DLFLFacePtr fp = ep ? findFace(obj, faceId) : NULL;
	if( !fp )
		return NULL;
	CornerPtr fvp = ep->getFaceVertexPtr(fp);
	if( !fvp ) {
		PyErr_Format(DLFLError, "Edge %d is not on face %d", edgeId, faceId);
		return NULL;
	}
  return Py_BuildValue("(ii)", fvp->getFaceID(), fvp->getVertexID() );
}

static PyObject *dlfl_saveCorner(PyObject *self, PyObject *args) {
	int faceId, vertId;
	if( !PyArg_ParseTuple(args, "(ii)", &faceId, &vertId) )
    return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	CornerPtr fvp = findCorner(obj, faceId, vertId);
	if( !fvp )
		return NULL;
	return Py_BuildValue("i", fvp->getID( ) );
}

static PyObject *dlfl_restoreCorner(PyObject *self, PyObject *args) {
	int cornerId;
	if( !PyArg_ParseTuple(args, "i", &cornerId) )
    return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	CornerPtr fvp = cornerId >= 0 ? obj->findFaceVertex(cornerId) : NULL;
	if( !fvp ) {
		PyErr_Format(DLFLError, "There is no corner %d", cornerId);
		return NULL;
	}
	return Py_BuildValue("(ii)", fvp->getFaceID(), fvp->getVertexID() );
}


static PyObject *
dlfl_print_object(PyObject *self, PyObject *args) {
  DLFL::DLFLObjectPtr obj = model();
  if( !obj )
    return NULL;
  obj->print();
  Py_RETURN_NONE;
}

static PyObject *dlfl_vertexInfo(PyObject *self, PyObject *args) {
	int id;
	if( !PyArg_ParseTuple(args, "i", &id) )
		return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	DLFL::DLFLVertexPtr vp = findVertex(obj, id);
	if( !vp )
		return NULL;

	const double *coords = (vp->getCoords()).getCArray();
	int valence = (int)vp->valence();
	const char* type;
	switch( vp->getType() ) {
		case 1: type = "newFace"; break;
		case 2: type = "newEdge"; break;
		case 3: type = "new"; break;
		case 4: type = "old"; break;
		case 5: type = "newSub"; break;
		case 6: type = "wireIn"; break;
		case 7: type = "wire"; break;
		case 8: type = "wireSub"; break;
		case 9: type = "wireSubIn"; break;
		default: type = "normal";
	}

	return Py_BuildValue("{s:i,s:s,s:(ddd),s:i}",
											 "id", id,
											 "type", type,
											 "coords", coords[0], coords[1], coords[2],
											 "valence", valence);
}

static PyObject *dlfl_vertexEdges(PyObject *self, PyObject *args) {
	int id;
	if( !PyArg_ParseTuple(args, "i", &id) )
		return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	DLFL::DLFLVertexPtr vp = findVertex(obj, id);
	if( !vp )
		return NULL;

	DLFL::DLFLEdgePtrArray epa;
	vp->getEdges(epa);
	std::vector<int> ids;
	for( DLFL::DLFLEdgePtr ep : epa )
		ids.push_back(ep->getID());
	return intList(ids);
}

static PyObject *dlfl_edgeInfo(PyObject *self, PyObject *args) {
		int id;
		if( !PyArg_ParseTuple(args, "i", &id) )
			return NULL;
		DLFL::DLFLObjectPtr obj = model();
		if( !obj )
			return NULL;
		DLFL::DLFLEdgePtr ep = findEdge(obj, id);
		if( !ep )
			return NULL;
		const double *midpoint = (ep->getMidPoint()).getCArray();
		const double *normal = (ep->getNormal()).getCArray();

		CornerPtr fvpa, fvpb;
		ep->getFaceVertexPointers( fvpa, fvpb );
		int fa = fvpa->getFaceID();
		int va = fvpa->getVertexID();
		int fd = fvpb->getFaceID();
		int vd = fvpa->getVertexID();

		fvpa = fvpa->next();
		fvpb = fvpb->next();

		int fc = fvpa->getFaceID();
		int vc = fvpa->getVertexID();
		int fb = fvpb->getFaceID();
		int vb = fvpa->getVertexID();

		double length = ep->length();

		const char* type;
		switch( ep->getType() ) {
		case 1: type = "new"; break;
		case 2: type = "collapse"; break;
		case 3: type = "collapseAux"; break;
		case 4: type = "original"; break;
		case 5: type = "convexHull"; break;
		case 6: type = "noDelete"; break;
		case 7: type = "delete"; break;
		default: type = "normal";
		}

		return Py_BuildValue("{s:i,s:s,s:(ddd),s:(ddd),s:(ii),s:(ii),s:(ii),s:(ii),s:d}",
																	 "id", id,
																	 "type", type,
																	 "midpoint", midpoint[0], midpoint[1], midpoint[2],
																	 "normal", normal[0], normal[1], normal[2],
																	 "cornerA", fa, va,
																	 "cornerB", fb, vb,
																	 "cornerC", fc, vc,
																	 "cornerD", fd, vd,
																	 "length", length );
}

static PyObject *dlfl_faceInfo(PyObject *self, PyObject *args) {
		int id;
		if( !PyArg_ParseTuple(args, "i", &id) )
			return NULL;
		DLFL::DLFLObjectPtr obj = model();
		if( !obj )
			return NULL;
		DLFL::DLFLFacePtr fp = findFace(obj, id);
		if( !fp )
			return NULL;
		const double *centroid = (fp->geomCentroid()).getCArray();
		const double *normal = (fp->getNormal(true)).getCArray();

		const char* type;
		switch( fp->getType() ) {
		case 1: type = "new"; break;
		case 2: type = "hole"; break;
		case 3: type = "holeIn"; break;
		case 4: type = "wire"; break;
		default: type = "normal";
		}

		return Py_BuildValue("{s:i,s:s,s:(ddd),s:(ddd),s:i}",
																	"id", id,
																	"type", type,
																	"centroid", centroid[0], centroid[1], centroid[2],
																	"normal", normal[0], normal[1], normal[2],
																	"size", fp->size());
}

static PyObject *dlfl_cornerInfo(PyObject *self, PyObject *args) {
		int fid, vid;
		if( !PyArg_ParseTuple(args, "(ii)", &fid, &vid) )
			return NULL;
		DLFL::DLFLObjectPtr obj = model();
		if( !obj )
			return NULL;
		CornerPtr fvp = findCorner(obj, fid, vid);
		if( !fvp )
			return NULL;
		int eid = fvp->getEdgeID();

		const char* type;
		switch( fvp->getType() ) {
		case 1: type = "new"; break;
		case 2: type = "wire"; break;
		default: type = "normal";
		}

		return Py_BuildValue("{s:i,s:i,s:i,s:s}",
																	 "face", fid,
																	 "vertex", vid,
																	 "edge", eid,
																	 "type", type );
}

static PyObject *dlfl_centroid(PyObject *self, PyObject *args) {
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	Py_RETURN_NONE;
}

 /* Auxiliary */

static PyObject *
dlfl_extrude(PyObject *self, PyObject *args) {
  const char* choices[] = { "doo-sabin",
			    "dodeca",
			    "icosa",
			    "octa",
			    "stellate",
			    "double-stellate",
			    "cubical" };

  char* extrudeType;
  Py_ssize_t size; int faceid;
  double dist = 2.0; int num = 1; double rotTwist = 0.0; double sf = 1.0; int boolean = 0;
  if( !PyArg_ParseTuple(args, "s#i|diddp", &extrudeType, &size, &faceid,
			&dist, &num, &rotTwist, &sf, &boolean ) )
    return NULL;
  DLFL::DLFLObjectPtr obj = model();
  if( !obj )
    return NULL;
  DLFL::DLFLFacePtr fp = findFace(obj, faceid);
  if( !fp )
    return NULL;

  int choice = -1;
  for(int i = 0; i < 7; i++ ) {
    if( strncmp(extrudeType,choices[i],size) == 0 ) {
      choice = i;
      break;
    }
  }

  DLFL::DLFLFacePtr ofp = 0;
  int outFaceID = -1;

  if( choice != -1 ) {
    switch( choice ) {
    case 0 : // doo-sabin
      ofp = DLFL::extrudeFaceDS( obj, fp, dist, num, rotTwist, sf );
      break;
    case 1 : // dodeca
      ofp = DLFL::extrudeFaceDodeca( obj, fp, dist, num, rotTwist, sf, boolean );
      break;
    case 2 : // icosa
      ofp = DLFL::extrudeFaceIcosa( obj, fp, dist, num, rotTwist, sf );
      break;
    case 3 : // octa a.k.a. extrude dual face
      ofp = DLFL::extrudeDualFace( obj, fp, dist, num, rotTwist, sf, boolean );
      break;
    case 4 : // stellate
      DLFL::stellateFace( obj, fp, dist );
      break;
    case 5 : // double-stellate
      DLFL::doubleStellateFace( obj, fp, dist );
      break;
    case 6 : // cubical
    default : // cubical
      ofp = DLFL::extrudeFace( obj, fp, dist, num, rotTwist, sf );
    }

    if( ofp )
      outFaceID = ofp->getID();

    obj->clearSelected( );

    return Py_BuildValue("i", outFaceID );
  }

  Py_RETURN_NONE;
}

static PyObject *
dlfl_subdivide(PyObject *self, PyObject *args) {
  DLFL::DLFLObjectPtr obj = model();
  if( !obj )
    return NULL;

  int choiceSize = 26;
  const char* choices[] = { "loop",
														"checker",
														"simplest",
														"vertex-cut",
														"pentagon",
														"pentagon-preserve",
														"honeycomb",
														"doo-sabin",
														"doo-sabin-bc",
														"doo-sabin-bc-new",
														"corner-cut",
														"modified-corner-cut",
														"root4",
														"catmull-clark",
														"star",
														"sqrt3",
														"fractal",
														"stellate",
														"double-stellate",
														"dome",
														"dual-12.6.4",
														"loop-style",
														"linear-vertex",
														"allfaces",
														"root3"};

  char* subdivType;
  Py_ssize_t size;
  double attrb1 = 0, attrb2 = 0; 
  bool battrb1 = false, battrb2 = false; 
  int argc = PyArg_ParseTuple(args, "s#|ddbb", &subdivType, &size, &attrb1, &attrb2 );
  if( !argc )
    return NULL;
  if( argc >= 3 )
    battrb1 = true;
  if( argc >= 4)
    battrb2 = true;

  int choice = -1;
  for(int i = 0; i < choiceSize; i++ ) {
    if( strncmp(subdivType,choices[i],size) == 0 ) {
      choice = i;
      break;
    }
  }

  if( choice != -1 ) {
    switch( choice ) {
    case 0 : // loop
      DLFL::loopSubdivide( obj );
      break;
    case 1 : // checker
      if( battrb1 ) DLFL::checkerBoardRemeshing( obj, attrb1 );
      else DLFL::checkerBoardRemeshing( obj );
      break;
    case 2 : // simplest
      DLFL::simplestSubdivide( obj );
      break;
    case 3 : // vertex-cut
      if( battrb1 ) DLFL::vertexCuttingSubdivide( obj, attrb1 );
      else DLFL::vertexCuttingSubdivide( obj );
      break;
    case 4 : // pentagon
      DLFL::pentagonalSubdivide( obj, attrb1 ); // since default is 0 don't need if...else
      break;
    case 5 : // dual-pentagon
      if( battrb1 ) DLFL::pentagonalSubdivide2( obj, attrb1 );
      else DLFL::pentagonalSubdivide2( obj );
      break;
    case 6 : // honeycomb
      DLFL::honeycombSubdivide( obj );
      break;
    case 7 : // doo-sabin
      if( battrb1 ) DLFL::dooSabinSubdivide( obj, (bool)attrb1 );
      else DLFL::dooSabinSubdivide( obj );
      break;
    case 8 : // doo-sabin-bc
      if( battrb1 ) DLFL::dooSabinSubdivideBC( obj, (bool)attrb1 );
      else DLFL::dooSabinSubdivideBC( obj );
      break;
    case 9 : // doo-sabin-bc-new
      DLFL::dooSabinSubdivideBCNew( obj, attrb1, attrb2 ); // no defaults
      break;
    case 10 : // corner-cut
      DLFL::cornerCuttingSubdivide( obj, (float)attrb1 );
      break;
    case 11 : // modified-corner-cut
      DLFL::modifiedCornerCuttingSubdivide( obj, attrb1 );
      break;
    case 12 : // root4
      if( battrb1 && battrb2 ) DLFL::root4Subdivide( obj, attrb1, attrb2 );
      else if( battrb1 ) DLFL::root4Subdivide( obj, attrb1 );
      else DLFL::root4Subdivide( obj );
      break;
    case 13 : // catmull-clark
      DLFL::catmullClarkSubdivide( obj );
      break;
    case 14 : // star
      if( battrb1 ) DLFL::starSubdivide( obj, attrb1 );
      else DLFL::starSubdivide( obj );
      break;
    case 15 : // sqrt3
      DLFL::sqrt3Subdivide( obj );
      break;
    case 16 : // fractal
      if( battrb1 ) DLFL::fractalSubdivide( obj, attrb1 );
      else DLFL::fractalSubdivide( obj );
      break;
    case 17 : // stellate
      DLFL::stellateSubdivide( obj );
      break;
    case 18 : // double-stellate
      DLFL::twostellateSubdivide( obj, attrb1, attrb2 ); // no defaults
      break;
    case 19 : // dome
      DLFL::domeSubdivide( obj, attrb1, attrb2 ); // no defaults
      break;
    case 20 : // dual-12.6.4
      DLFL::dual1264Subdivide( obj, attrb1 ); // no defaults
      break;
		case 21 : // loop style
			DLFL::loopStyleSubdivide( obj, attrb1 );
			break;
		case 24 : // root3 - dave
			DLFL::createDual(obj, true); // Use accurate method
			DLFL::honeycombSubdivide(obj);
			DLFL::createDual(obj,true); // Use accurate method
			break;
		case 22 : // linear-vertex
		case 23 : // allfaces
    default : // allfaces
      if( battrb1 ) DLFL::subdivideAllFaces( obj, (bool)attrb1 );
      else DLFL::subdivideAllFaces( obj );
    }
  }
  Py_INCREF(Py_None);
  return Py_None;
}


static PyObject *dlfl_subdivide_face(PyObject *self, PyObject *args) {
  int fid;
  int usequads = 1;

  if( !PyArg_ParseTuple(args, "i|p", &fid, &usequads) )
    return NULL;
  DLFL::DLFLObjectPtr obj = model();
  if( !obj )
    return NULL;
	DLFL::DLFLFacePtr fp = findFace(obj, fid);
	if( !fp )
		return NULL;
	DLFL::subdivideFace( obj, fp, usequads );
	obj->clearSelected( );
  Py_RETURN_NONE;
}

static PyObject *dlfl_subdivide_faces(PyObject *self, PyObject *args) {
	int usequads = 1;
	PyObject *list;
	if( !PyArg_ParseTuple( args, "O!|p", &PyList_Type, &list, &usequads ) )
		return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	DLFL::DLFLFacePtrArray faces;
	if( !faceList(obj, list, faces) )
		return NULL;

	if( !faces.empty() ) {
		DLFL::subdivideFaces( obj, faces, usequads );
		obj->clearSelected( );
	}
  Py_RETURN_NONE;
}

static
PyObject *dlfl_dual(PyObject *self, PyObject *args)
{
  int accurate = 0;
  if( !PyArg_ParseTuple(args, "|p", &accurate) )
    return NULL;
  DLFL::DLFLObjectPtr obj = model();
  if( !obj )
    return NULL;
  DLFL::createDual( obj, accurate );
  obj->clearSelected( );
  Py_RETURN_NONE;
}

// The corner of an edge on a face, as (edge, face)
static CornerPtr edgeOnFace(DLFL::DLFLObjectPtr obj, int edgeId, int faceId, DLFL::DLFLEdgePtr &ep, DLFL::DLFLFacePtr &fp) {
	ep = findEdge(obj, edgeId);
	fp = ep ? findFace(obj, faceId) : NULL;
	if( !fp )
		return NULL;
	CornerPtr fvp = ep->getFaceVertexPtr(fp);
	if( !fvp )
		PyErr_Format(DLFLError, "Edge %d is not on face %d", edgeId, faceId);
	return fvp;
}

static PyObject *dlfl_connectEdges(PyObject *self, PyObject *args) {
	int edgeId1, edgeId2;
	int faceId1, faceId2;
	int loopCheck = 0;

	if( !PyArg_ParseTuple(args, "(ii)(ii)|p", &edgeId1, &faceId1, &edgeId2, &faceId2, &loopCheck ) )
		return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	DLFL::DLFLEdgePtr e1, e2;
	DLFL::DLFLFacePtr f1, f2;
	if( !edgeOnFace(obj, edgeId1, faceId1, e1, f1) || !edgeOnFace(obj, edgeId2, faceId2, e2, f2) )
		return NULL;

	if( loopCheck )
		DLFL::connectEdges( obj, e1, f1, e2, f2 );
	else
		DLFL::connectEdgesWithoutLoopCheck( obj, e1, f1, e2, f2 );
	obj->clearSelected( );
	Py_RETURN_NONE;
}

static PyObject *dlfl_connectCorners(PyObject *self, PyObject *args) {
	int v1, v2;
	int f1, f2;
	int numsegs = 1;
	int maxconn = -1;
	char* dual = 0; Py_ssize_t size;

	if( !PyArg_ParseTuple( args, "(ii)(ii)|iis#", &f1, &v1, &f2, &v2, &numsegs, &maxconn, &dual, &size) )
		return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	if( dual && strcmp( dual, "dual" ) != 0 ) {
		PyErr_Format(DLFLError, "Unknown way to connect: \"%s\"; the only one is \"dual\"", dual);
		return NULL;
	}
	if( numsegs < 1 ) {
		PyErr_Format(DLFLError, "Can't connect with %d segments", numsegs);
		return NULL;
	}
	CornerPtr fvp1 = findCorner(obj, f1, v1);
	CornerPtr fvp2 = fvp1 ? findCorner(obj, f2, v2) : NULL;
	if( !fvp2 )
		return NULL;

	if( dual )
		DLFL::dualConnectFaces( obj, fvp1, fvp2 );
	else
		DLFL::connectFaces( obj, fvp1, fvp2, numsegs, maxconn);
	obj->clearSelected( );
	Py_RETURN_NONE;
}

static PyObject *dlfl_connectFaces(PyObject *self, PyObject *args) {
	int f1, f2;
	int numsegs = 1;
	int maxconn = -1;

	if( !PyArg_ParseTuple( args, "ii|ii", &f1, &f2, &numsegs, &maxconn ) )
		return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	if( numsegs < 1 ) {
		PyErr_Format(DLFLError, "Can't connect with %d segments", numsegs);
		return NULL;
	}
	DLFL::DLFLFacePtr fp1 = findFace(obj, f1);
	DLFL::DLFLFacePtr fp2 = fp1 ? findFace(obj, f2) : NULL;
	if( !fp2 )
		return NULL;
	DLFL::connectFaces( obj, fp1, fp2, numsegs );
	obj->clearSelected( );
	Py_RETURN_NONE;
}

static PyObject *dlfl_addHandle(PyObject *self, PyObject *args) {
	char *type;
	Py_ssize_t size;
	int f1, f2, v1, v2;
	// The same defaults as the tools in the window
	int numsegs, maxconn=-1, numtwists=0;
	double wt1 = 25.0, wt2 = 25.0; // weights

	if( !PyArg_ParseTuple( args, "s#(ii)(ii)i|ddii", &type, &size, &f1, &v1, &f2, &v2, &numsegs, &wt1, &wt2, &maxconn, &numtwists ) )
		return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	const bool hermite = strcmp( type, "hermite" ) == 0;
	if( !hermite && strcmp( type, "bezier" ) != 0 ) {
		PyErr_Format(DLFLError, "Unknown handle \"%s\": use \"hermite\" or \"bezier\"", type);
		return NULL;
	}
	if( numsegs < 1 ) {
		PyErr_Format(DLFLError, "Can't connect with %d segments", numsegs);
		return NULL;
	}
	CornerPtr fvp1 = findCorner(obj, f1, v1);
	CornerPtr fvp2 = fvp1 ? findCorner(obj, f2, v2) : NULL;
	if( !fvp2 )
		return NULL;

	if( hermite )
		DLFL::hermiteConnectFaces( obj, fvp1, fvp2, numsegs, wt1, wt2, maxconn, numtwists );
	else
		DLFL::bezierConnectFaces( obj, fvp1, fvp2, numsegs, wt1, wt2 );
	obj->clearSelected( );
	Py_RETURN_NONE;
}

static PyObject *dlfl_rindmodel(PyObject *self, PyObject *args) {
	int useScaling;
	double thickScale; // thickness if useScaling is false, else scaleFactor
	int uniform = 1;
	PyObject *list;

	if( !PyArg_ParseTuple( args, "O!pd|p", &PyList_Type, &list, &useScaling, &thickScale, &uniform ) )
		return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	DLFL::DLFLFacePtrArray faces;
	if( !faceList(obj, list, faces) )
		return NULL;

	if( !faces.empty() ) {
		if( useScaling ) {
			DLFL::createCrustWithScaling( obj, thickScale );
		} else {
			DLFL::createCrust( obj, thickScale, uniform );
		}

		for( DLFL::DLFLFacePtr fp : faces )
			fp->setType(DLFL::FTHole);
		DLFL::punchHoles(obj);
		obj->clearSelected( );
	}
  Py_RETURN_NONE;
}

static PyObject *dlfl_wireframe(PyObject *self, PyObject *args) {
	double thickness = 0.1;
	int split = 1;

	if( !PyArg_ParseTuple(args, "|dp", &thickness, &split) )
		return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	if( thickness != 0 ) {
		DLFL::makeWireframe( obj, thickness, split);
		obj->clearSelected( );
	}
	Py_RETURN_NONE;
}

static PyObject *dlfl_column(PyObject *self, PyObject *args) {
	double thickness;
	int segments;

	if( !PyArg_ParseTuple(args, "di", &thickness, &segments) )
		return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	if( segments < 4 ) {
		PyErr_Format(DLFLError, "A column needs at least 4 sides, not %d", segments);
		return NULL;
	}
	DLFL::makeWireframeWithColumns( obj, thickness, segments );
	obj->clearSelected( );
	Py_RETURN_NONE;
}

static PyObject *dlfl_translate(PyObject *self, PyObject *args) {
	double x,y,z;
	int relative = 1;
	if( !PyArg_ParseTuple(args, "(ddd)|p", &x, &y, &z, &relative) )
		return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	Vector3d pos(x,y,z);
	if( relative )
		pos = obj->position + pos;
	obj->position = pos;
	obj->transform();
	Py_RETURN_NONE;
}

static PyObject *dlfl_scale(PyObject *self, PyObject *args) {
	double x,y,z;
	if( !PyArg_ParseTuple(args, "(ddd)", &x, &y, &z) )
		return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	obj->scale_factor = Vector3d(x,y,z);
	obj->transform();
	Py_RETURN_NONE;
}

static PyObject *dlfl_freezeTrans(PyObject *self, PyObject *args) {
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	obj->freezeTransformations();
	Py_RETURN_NONE;
}

static PyObject *dlfl_move(PyObject *self, PyObject *args) {
	PyObject *list;
	int relative = 1;
	double x,y,z;
	if( !PyArg_ParseTuple(args, "O!(ddd)|p", &PyList_Type, &list, &x, &y, &z, &relative) )
		return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	DLFL::DLFLVertexPtrArray vparray;
	if( !vertexList(obj, list, vparray) )
		return NULL;

	Vector3d vec = Vector3d(x,y,z);
	for( DLFL::DLFLVertexPtr vp : vparray ) {
		if( relative )
			vp->coords += vec;
		else
			vp->coords = vec;
	}
	Py_RETURN_NONE;
}

/**
 * Initialize
 */

static struct PyModuleDef dlflModule = {
	PyModuleDef_HEAD_INIT,
	"dlfl",                                  // m_name
	"Commands that change the TopMod model", // m_doc
	-1,                                      // m_size
	DLFLMethods,                             // m_methods
	NULL,                                    // m_slots
	NULL,                                    // m_traverse
	NULL,                                    // m_clear
	NULL                                     // m_free
};

static PyObject *initModule(void)
{
	PyObject *dlfl = PyModule_Create(&dlflModule);
	if( !dlfl )
		return NULL;

	DLFLError = PyErr_NewException("dlfl.error", NULL, NULL);
	if( !DLFLError || PyModule_AddObjectRef(dlfl, "error", DLFLError) < 0 ) {
		Py_CLEAR(DLFLError);
		Py_DECREF(dlfl);
		return NULL;
	}
	return dlfl;
}

namespace PyDLFL {

	bool start(std::string *error) {
		if( Py_IsInitialized() )
			return true;
		if( PyImport_AppendInittab("dlfl", initModule) < 0 ) {
			if( error ) *error = "The dlfl module could not be added to Python";
			return false;
		}
		PyConfig config;
		PyConfig_InitPythonConfig(&config);
		// Ctrl+C belongs to TopMod, not to Python
		config.install_signal_handlers = 0;
		config.parse_argv = 0;
		PyStatus status = Py_InitializeFromConfig(&config);
		PyConfig_Clear(&config);
		if( PyStatus_Exception(status) ) {
			if( error ) *error = status.err_msg ? status.err_msg : "Python could not start";
			return false;
		}
		return true;
	}

	void useGUI(bool gui) { usingGUI = gui; }

	void setObject(DLFL::DLFLObject *obj) { currObj = obj; }

	DLFL::DLFLObject *object() { return currObj; }

} // namespace PyDLFL
