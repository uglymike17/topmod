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
#include <DLFLOpenEdges.hh>
#include <DLFLExtrude.hh>
#include <DLFLSubdiv.hh>
#include <DLFLDual.hh>
#include <DLFLConnect.hh>
#include <DLFLCrust.hh>
#include <MeshFile.hh>
#include <Description.hh>
#include <Tubes.hh>

#include <algorithm>
#include <climits>
#include <cstring>
#include <string>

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
static PyObject *dlfl_create_mesh(PyObject *self, PyObject *args);
static PyObject *dlfl_values(PyObject *self, PyObject *args);
static PyObject *dlfl_surface(PyObject *self, PyObject *args, PyObject *names);
static PyObject *dlfl_tubes(PyObject *self, PyObject *args, PyObject *names);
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
	{"createMesh",     dlfl_create_mesh,    METH_VARARGS, "Replace the model with one made from points and faces: createMesh(points, faces)"},
	{"values",         dlfl_values,         METH_VARARGS, "The values of a generator, by name: values(GENERATOR)"},
	{"surface",        (PyCFunction)(void(*)(void))dlfl_surface, METH_VARARGS | METH_KEYWORDS,
	 "The points and faces around the negative values of a grid: surface(values, (nx,ny,nz), cell, (x,y,z)[, largest, crossing])"},
	{"tubes",          (PyCFunction)(void(*)(void))dlfl_tubes, METH_VARARGS | METH_KEYWORDS,
	 "The points and faces of one surface around lines: tubes([(start, end, radius[, end radius]),...], cell[, blend])"},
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
// The model of the window, which belongs to the window
static DLFL::DLFLObject *windowObj = 0;
// The models that load() read without the window, by their IDs. A killed
// one leaves a null pointer, so that the IDs of the others stay.
static DLFL::DLFLObjectPtrArray objArray;
// In the window: reads a file into the window's model
static PyDLFL::Loader loader;
// In the window: called once, just before a command first changes the
// window's model, and then forgotten
static PyDLFL::ChangeHook changeHook;
static std::function<bool(size_t)> meshHook;
// In the window: gives a text in its language
static PyDLFL::Translator translator;

// Every command calls this just before it changes the model. It raises
// dlfl.error and gives false if the window can't keep the model for undo.
static bool changing(DLFL::DLFLObjectPtr obj) {
	if( obj != windowObj || !changeHook )
		return true;
	PyDLFL::ChangeHook hook = std::move(changeHook);
	changeHook = nullptr;
	const std::string error = hook();
	if( error.empty() )
		return true;
	// The script may catch the error and go on: the next command asks again
	changeHook = std::move(hook);
	PyErr_SetString(DLFLError, error.c_str());
	return false;
}

// The same for a command that changes the shape of the model. It raises
// dlfl.error and gives false if the model has open edges that the command
// can't work with. The tools of the window do it in startOperation().
static bool closedEnough(DLFL::DLFLObjectPtr obj, DLFL::Operation operation) {
	if( const size_t open = DLFL::openEdgesInTheWay(*obj, operation) ) {
		std::string text = translator ? translator(DLFL::needsClosedModelText) : DLFL::needsClosedModelText;
		const size_t number = text.find("%1");
		if( number != std::string::npos )
			text.replace(number, 2, std::to_string(open));
		PyErr_SetString(DLFLError, text.c_str());
		return false;
	}
	return true;
}

static bool changing(DLFL::DLFLObjectPtr obj, DLFL::Operation operation) {
	return closedEnough(obj, operation) && changing(obj);
}

// The ID of a model, as load() gives it
static int modelId(DLFL::DLFLObjectPtr obj) {
	DLFL::DLFLObjectPtrArray::iterator it = std::find(objArray.begin(), objArray.end(), obj);
	return it == objArray.end() ? -1 : int(it - objArray.begin());
}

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
  const char *filename;
  int objId = -1;

  if( !PyArg_ParseTuple(args, "s", &filename) )
    return NULL;

  if( !usingGUI ) {
    DLFL::DLFLObjectPtr obj;
    if( MeshFile::typeOf( filename ) != MeshFile::None ) {
      MeshFile::Mesh mesh;
      const std::string error = MeshFile::read( filename, mesh );
      if( !error.empty() ) {
        PyErr_Format(DLFLError, "Can't read %s: %s", filename, error.c_str());
        return NULL;
      }
      // Without a file name, so that save() doesn't write over this file
      obj = new DLFL::DLFLObject;
      DLFL::buildMesh( *obj, mesh.points, mesh.faces );
      obj->computeNormals( );
    } else
      obj = DLFL::readObjectFile( filename );
    if( !obj ) {
      PyErr_Format(DLFLError, "Could not read %s", filename);
      return NULL;
    }
    currObj = obj;
    objArray.push_back( currObj );
    objId = (int)objArray.size()-1;
  } else {
    // The window reads the file into its own model
    if( !windowObj || !loader ) {
      PyErr_SetString(DLFLError, "The window can't load a file now");
      return NULL;
    }
    // First the window checks the file, so that a wrong one changes nothing
    std::string error = loader( filename, false );
    if( error.empty() ) {
      if( !changing( windowObj ) )
        return NULL;
      error = loader( filename, true );
    }
    if( !error.empty() ) {
      PyErr_SetString(DLFLError, error.c_str());
      return NULL;
    }
    currObj = windowObj;
    objId = modelId( windowObj );
  }
  return Py_BuildValue("i", objId );
}

// The index of a model that load() read
static bool modelIndex(PyObject *args, int &idx) {
  if( !PyArg_ParseTuple(args, "i", &idx) )
    return false;
  if( idx < 0 || idx >= (int)objArray.size() || !objArray[idx] ) {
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
  DLFL::DLFLObjectPtr obj = objArray[idx];
  if( obj == windowObj ) {
    PyErr_SetString(DLFLError, "The model of the window can't be killed");
    return NULL;
  }

  objArray[idx] = NULL;
  if( currObj == obj )
    currObj = usingGUI ? windowObj : NULL;
  delete obj;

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
  const char *filename = NULL;
  if( !PyArg_ParseTuple(args, "|s", &filename) )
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
  if( !changing( obj, DLFL::Operation::InsertEdge ) )
    return NULL;
  int edgeId = DLFL::insertEdge( obj, f1, v1, f2, v2, f1b, v1b, f2b, v2b, check, false );
  obj->clearSelected( );

  return Py_BuildValue("i,(ii)(ii)(ii)(ii)", edgeId, f1, v1, f2, v2, f1b, v1b, f2b, v2b );
}

static PyObject *
dlfl_delete_edge(PyObject *self, PyObject *args)
{
	int edgeId;
  int cleanup = 1;
  if( !PyArg_ParseTuple(args, "i|p", &edgeId, &cleanup) )
    return NULL;
  DLFL::DLFLObjectPtr obj = model();
  if( !obj || !findEdge(obj, edgeId) )
    return NULL;

  if( !changing( obj, DLFL::Operation::DeleteEdge ) )
    return NULL;
  std::vector<int> faceIds = DLFL::deleteEdgeID( obj, edgeId, cleanup );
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

  if( !changing( obj, DLFL::Operation::CollapseEdge ) )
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

  if( !changing( obj, DLFL::Operation::SubdivideEdge ) )
    return NULL;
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
		if( currObj == NULL ) {
			currObj = new DLFL::DLFLObject;
			objArray.push_back( currObj );
		}
	}
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	if( !changing( obj ) )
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
	if( !changing( obj ) )
		return NULL;
	obj->removePointSphere( corners.front() );
	obj->clearSelected( );
	Py_RETURN_NONE;
}

/**
 * createMesh(): the points and faces out of Python's own lists
 */

// Owns a reference
struct Reference {
	PyObject *object;
	explicit Reference(PyObject *o) : object(o) {}
	~Reference() { Py_XDECREF(object); }
	Reference(const Reference &) = delete;
	Reference &operator=(const Reference &) = delete;
};

// A value that isn't what it should be raises dlfl.error with this text. Other
// errors stay: they come from the script's own code, or it was stopped.
static bool wrongInput(const std::string &what) {
	if( !PyErr_Occurred() || PyErr_ExceptionMatches(PyExc_TypeError) || PyErr_ExceptionMatches(PyExc_ValueError)
			|| PyErr_ExceptionMatches(PyExc_OverflowError) )
		PyErr_SetString(DLFLError, what.c_str());
	return false;
}

static bool meshPoints(PyObject *list, DLFL::Vector3dArray &points) {
	Reference items(PySequence_Tuple(list));
	if( !items.object )
		return wrongInput("The points are not a list");
	const Py_ssize_t size = PyTuple_GET_SIZE(items.object);
	points.reserve(size);
	for( Py_ssize_t i = 0; i < size; i++ ) {
		const auto wrong = [i]() { return wrongInput("Point " + std::to_string(i) + " is not three numbers (x, y, z)"); };
		Reference point(PySequence_Tuple(PyTuple_GET_ITEM(items.object, i)));
		if( !point.object || PyTuple_GET_SIZE(point.object) != 3 )
			return wrong();
		Vector3d p;
		for( int k = 0; k < 3; k++ ) {
			p[k] = PyFloat_AsDouble(PyTuple_GET_ITEM(point.object, k));
			if( PyErr_Occurred() )
				return wrong();
		}
		points.push_back(p);
	}
	return true;
}

static bool meshFaces(PyObject *list, DLFL::MeshFaceArray &faces) {
	Reference items(PySequence_Tuple(list));
	if( !items.object )
		return wrongInput("The faces are not a list");
	const Py_ssize_t size = PyTuple_GET_SIZE(items.object);
	faces.reserve(size);
	for( Py_ssize_t i = 0; i < size; i++ ) {
		const auto wrong = [i]() { return wrongInput("Face " + std::to_string(i) + " is not a list of point numbers"); };
		Reference corners(PySequence_Tuple(PyTuple_GET_ITEM(items.object, i)));
		if( !corners.object )
			return wrong();
		DLFL::MeshFace face;
		for( Py_ssize_t k = 0; k < PyTuple_GET_SIZE(corners.object); k++ ) {
			// Whole numbers only, also those of other types than int
			Reference number(PyNumber_Index(PyTuple_GET_ITEM(corners.object, k)));
			if( !number.object )
				return wrong();
			int overflow = 0;
			long long point = PyLong_AsLongLongAndOverflow(number.object, &overflow);
			if( overflow )
				return wrongInput("Face " + std::to_string(i) + " has a point number that is too large");
			if( point == -1 && PyErr_Occurred() )
				return wrong();
			face.push_back(point);
		}
		faces.push_back(face);
	}
	return true;
}

static PyObject *dlfl_create_mesh(PyObject *self, PyObject *args) {
	PyObject *pointList, *faceList;
	if( !PyArg_ParseTuple(args, "OO", &pointList, &faceList) )
		return NULL;
	try {
		DLFL::Vector3dArray points;
		DLFL::MeshFaceArray faces;
		if( !meshPoints(pointList, points) || !meshFaces(faceList, faces) )
			return NULL;
		const std::string error = DLFL::checkMesh(points, faces).error;
		if( !error.empty() ) {
			PyErr_SetString(DLFLError, error.c_str());
			return NULL;
		}
		if( meshHook && !meshHook(faces.size()) ) {
			PyErr_SetString(DLFLError, "Stopped before the model was made");
			return NULL;
		}
		if( !usingGUI && currObj == NULL ) {
			currObj = new DLFL::DLFLObject;
			objArray.push_back( currObj );
		}
		DLFL::DLFLObjectPtr obj = model();
		if( !obj )
			return NULL;
		if( !changing( obj ) )
			return NULL;
		const size_t openEdges = DLFL::buildMesh(*obj, points, faces).openEdges;
		obj->computeNormals();
		return PyLong_FromSize_t( openEdges );
	} catch( const std::exception & ) { // such as std::bad_alloc
		return PyErr_NoMemory();
	}
}

// (points, faces) as createMesh() takes them
static PyObject *surfaceLists(const Shapes::Surface &surface) {
	Reference points(PyList_New(surface.points.size())), faces(PyList_New(surface.faces.size()));
	if( !points.object || !faces.object )
		return NULL;
	for( size_t i = 0; i < surface.points.size(); i++ ) {
		const Vector3d &p = surface.points[i];
		PyObject *point = Py_BuildValue("(ddd)", p[0], p[1], p[2]);
		if( !point )
			return NULL;
		PyList_SET_ITEM(points.object, i, point);
	}
	for( size_t i = 0; i < surface.faces.size(); i++ ) {
		const DLFL::MeshFace &corners = surface.faces[i];
		PyObject *face = PyTuple_New(corners.size());
		if( !face )
			return NULL;
		PyList_SET_ITEM(faces.object, i, face);
		for( size_t k = 0; k < corners.size(); k++ ) {
			PyObject *number = PyLong_FromLongLong(corners[k]);
			if( !number )
				return NULL;
			PyTuple_SET_ITEM(face, k, number);
		}
	}
	return PyTuple_Pack(2, points.object, faces.object);
}

// The numbers of a list, an array.array or anything else like it
static bool gridValues(PyObject *list, std::vector<double> &values) {
	if( PyObject_CheckBuffer(list) ) {
		Py_buffer view;
		if( PyObject_GetBuffer(list, &view, PyBUF_CONTIG_RO | PyBUF_FORMAT) == 0 ) {
			const bool doubles = view.format && strcmp(view.format, "d") == 0;
			if( doubles ) {
				const double *first = static_cast<const double*>(view.buf);
				values.assign(first, first + view.len/sizeof(double));
			}
			PyBuffer_Release(&view);
			if( doubles )
				return true;
		} else
			PyErr_Clear();
	}
	Reference items(PySequence_Tuple(list));
	if( !items.object )
		return wrongInput("The values are not a list");
	const Py_ssize_t size = PyTuple_GET_SIZE(items.object);
	values.reserve(size);
	for( Py_ssize_t i = 0; i < size; i++ ) {
		values.push_back(PyFloat_AsDouble(PyTuple_GET_ITEM(items.object, i)));
		if( PyErr_Occurred() )
			return wrongInput("Value " + std::to_string(i) + " is not a number");
	}
	return true;
}

static PyObject *dlfl_surface(PyObject *self, PyObject *args, PyObject *names) {
	static const char *keywords[] = { "values", "size", "cell", "position", "largest", "crossing", NULL };
	PyObject *list, *sizes, *cell, *position, *crossing = Py_None;
	int largest = 0;
	if( !PyArg_ParseTupleAndKeywords(args, names, "OOOO|pO", const_cast<char**>(keywords), &list, &sizes, &cell, &position, &largest, &crossing) )
		return NULL;
	try {
		Shapes::Grid grid;
		Reference n(PySequence_Tuple(sizes)), at(PySequence_Tuple(position));
		if( !n.object || !at.object || PyTuple_GET_SIZE(n.object) != 3 || PyTuple_GET_SIZE(at.object) != 3 ) {
			const bool size = !n.object || PyTuple_GET_SIZE(n.object) != 3;
			wrongInput(size ? "The size is not three whole numbers (nx, ny, nz)" : "The position is not three numbers (x, y, z)");
			return NULL;
		}
		size_t *counts[] = { &grid.nx, &grid.ny, &grid.nz };
		for( int k = 0; k < 3; k++ ) {
			Reference number(PyNumber_Index(PyTuple_GET_ITEM(n.object, k)));
			const long long count = number.object ? PyLong_AsLongLong(number.object) : -1;
			if( PyErr_Occurred() || count < 0 ) {
				wrongInput("The size is not three whole numbers (nx, ny, nz)");
				return NULL;
			}
			*counts[k] = size_t(count);
			grid.position[k] = PyFloat_AsDouble(PyTuple_GET_ITEM(at.object, k));
			if( PyErr_Occurred() ) {
				wrongInput("The position is not three numbers (x, y, z)");
				return NULL;
			}
		}
		grid.cell = PyFloat_AsDouble(cell);
		if( PyErr_Occurred() ) {
			wrongInput("The size of a cell is not a number");
			return NULL;
		}
		if( crossing != Py_None && !PyCallable_Check(crossing) ) {
			PyErr_SetString(DLFLError, "The crossing is not a function");
			return NULL;
		}
		if( !gridValues(list, grid.values) )
			return NULL;
		Shapes::Crossing where;
		if( crossing != Py_None )
			// Not a number ends it: the script's own error, or a wrong result
			where = [crossing](size_t point, int axis) -> double {
				Reference result(PyObject_CallFunction(crossing, "ni", Py_ssize_t(point), axis));
				if( !result.object )
					return Py_NAN;
				const double way = PyFloat_AsDouble(result.object);
				if( PyErr_Occurred() ) {
					PyErr_Clear();
					return Py_NAN;
				}
				return way;
			};
		Shapes::Surface surface;
		const std::string error = Shapes::gridSurface(grid, surface, largest ? Shapes::LargestPart : Shapes::AllParts, where);
		if( !error.empty() ) {
			if( !PyErr_Occurred() )
				PyErr_SetString(DLFLError, error.c_str());
			return NULL;
		}
		return surfaceLists(surface);
	} catch( const std::exception & ) { // such as std::bad_alloc
		return PyErr_NoMemory();
	}
}

// Three numbers
static bool pointOf(PyObject *object, Vector3d &point) {
	Reference numbers(PySequence_Tuple(object));
	if( !numbers.object || PyTuple_GET_SIZE(numbers.object) != 3 )
		return false;
	for( int k = 0; k < 3; k++ ) {
		point[k] = PyFloat_AsDouble(PyTuple_GET_ITEM(numbers.object, k));
		if( PyErr_Occurred() )
			return false;
	}
	return true;
}

static PyObject *dlfl_tubes(PyObject *self, PyObject *args, PyObject *names) {
	static const char *keywords[] = { "lines", "cell", "blend", NULL };
	PyObject *list, *cellSize, *rounding = Py_None;
	if( !PyArg_ParseTupleAndKeywords(args, names, "OO|O", const_cast<char**>(keywords), &list, &cellSize, &rounding) )
		return NULL;
	try {
		Reference items(PySequence_Tuple(list));
		if( !items.object ) {
			wrongInput("The lines are not a list");
			return NULL;
		}
		std::vector<Shapes::Line> lines;
		double thinnest = 0;
		for( Py_ssize_t i = 0; i < PyTuple_GET_SIZE(items.object); i++ ) {
			Reference parts(PySequence_Tuple(PyTuple_GET_ITEM(items.object, i)));
			const Py_ssize_t size = parts.object ? PyTuple_GET_SIZE(parts.object) : 0;
			Shapes::Line line;
			bool right = (size == 3 || size == 4) && pointOf(PyTuple_GET_ITEM(parts.object, 0), line.start)
				&& pointOf(PyTuple_GET_ITEM(parts.object, 1), line.end);
			if( right ) {
				line.startRadius = PyFloat_AsDouble(PyTuple_GET_ITEM(parts.object, 2));
				right = !PyErr_Occurred();
			}
			if( right ) {
				line.endRadius = size == 4 ? PyFloat_AsDouble(PyTuple_GET_ITEM(parts.object, 3)) : line.startRadius;
				right = !PyErr_Occurred();
			}
			if( !right ) {
				wrongInput("Line " + std::to_string(i) + " is not two points (x, y, z) and one or two radiuses");
				return NULL;
			}
			lines.push_back(line);
			const double thin = std::min(line.startRadius, line.endRadius);
			thinnest = i == 0 ? thin : std::min(thinnest, thin);
		}
		const double cell = PyFloat_AsDouble(cellSize);
		if( PyErr_Occurred() ) {
			wrongInput("The size of a cell is not a number");
			return NULL;
		}
		const double blend = rounding == Py_None ? std::max(0.0, thinnest/2) : PyFloat_AsDouble(rounding);
		if( PyErr_Occurred() ) {
			wrongInput("The rounding is not a number");
			return NULL;
		}
		Shapes::Surface surface;
		const std::string error = Shapes::tubes(lines, cell, blend, surface);
		if( !error.empty() ) {
			PyErr_SetString(DLFLError, error.c_str());
			return NULL;
		}
		return surfaceLists(surface);
	} catch( const std::exception & ) { // such as std::bad_alloc
		return PyErr_NoMemory();
	}
}

/**
 * values(): the values that a generator describes
 */

static Shapes::Settings currentValues;
static bool haveValues = false;

void PyDLFL::setValues(const Shapes::Settings *settings) {
	haveValues = settings != NULL;
	currentValues = settings ? *settings : Shapes::Settings();
}

// Python's own objects as the description that is read from a file; gives
// what is wrong, or nothing
static std::string literalOf(PyObject *object, Shapes::Literal &literal, int depth) {
	const auto text = [](PyObject *o, std::string &s) {
		Py_ssize_t size = 0;
		const char *utf8 = PyUnicode_Check(o) ? PyUnicode_AsUTF8AndSize(o, &size) : NULL;
		if( utf8 )
			s.assign(utf8, size);
		else
			PyErr_Clear();
		return utf8 != NULL;
	};
	const std::string wrong = "GENERATOR has something in it that is not a text, a number, True, False, a list or a dictionary";
	if( depth > 20 )
		return wrong;
	if( object == Py_None )
		return std::string();
	if( PyBool_Check(object) ) {
		literal.kind = Shapes::Literal::Truth;
		literal.number = object == Py_True;
	} else if( PyFloat_Check(object) || PyLong_Check(object) ) {
		literal.kind = Shapes::Literal::Number;
		literal.number = PyFloat_AsDouble(object);
		if( PyErr_Occurred() ) {
			PyErr_Clear();
			return "GENERATOR has a number that is too large";
		}
	} else if( PyUnicode_Check(object) ) {
		literal.kind = Shapes::Literal::Text;
		if( !text(object, literal.text) )
			return wrong;
	} else if( PyList_Check(object) || PyTuple_Check(object) ) {
		literal.kind = Shapes::Literal::List;
		for( Py_ssize_t i = 0; i < PySequence_Fast_GET_SIZE(object); i++ ) {
			literal.items.push_back(Shapes::Literal());
			const std::string error = literalOf(PySequence_Fast_GET_ITEM(object, i), literal.items.back(), depth + 1);
			if( !error.empty() )
				return error;
		}
	} else if( PyDict_Check(object) ) {
		literal.kind = Shapes::Literal::Dictionary;
		PyObject *key, *value;
		Py_ssize_t place = 0;
		while( PyDict_Next(object, &place, &key, &value) ) {
			literal.entries.push_back({ std::string(), Shapes::Literal() });
			if( !text(key, literal.entries.back().first) )
				return "GENERATOR has a name that is not a text";
			const std::string error = literalOf(value, literal.entries.back().second, depth + 1);
			if( !error.empty() )
				return error;
		}
	} else
		return wrong;
	return std::string();
}

static PyObject *dlfl_values(PyObject *self, PyObject *args) {
	PyObject *dictionary;
	if( !PyArg_ParseTuple(args, "O", &dictionary) )
		return NULL;
	try {
		Shapes::Literal literal;
		Shapes::Description description;
		std::string error = literalOf(dictionary, literal, 0);
		if( error.empty() )
			error = Shapes::describe(literal, description);
		Reference result(PyDict_New());
		if( !result.object )
			return NULL;
		for( const Shapes::Value &value : description.values ) {
			Shapes::Setting setting = value.standard;
			if( haveValues ) {
				const auto set = currentValues.find(value.name);
				if( set != currentValues.end() ) {
					setting = set->second;
					error = value.check(setting);
					if( !error.empty() )
						break;
				}
			}
			PyObject *object;
			switch( value.type ) {
				case Shapes::Value::Choice: object = PyUnicode_FromStringAndSize(setting.text.data(), setting.text.size()); break;
				case Shapes::Value::YesNo: object = PyBool_FromLong(setting.number != 0); break;
				case Shapes::Value::WholeNumber: object = PyLong_FromDouble(setting.number); break;
				default: object = PyFloat_FromDouble(setting.number);
			}
			Reference held(object);
			if( !object || PyDict_SetItemString(result.object, value.name.c_str(), object) != 0 )
				return NULL;
		}
		if( !error.empty() ) {
			PyErr_SetString(DLFLError, error.c_str());
			return NULL;
		}
		Py_INCREF(result.object);
		return result.object;
	} catch( const std::exception & ) { // such as std::bad_alloc
		return PyErr_NoMemory();
	}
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

	if( !changing( obj ) )
		return NULL;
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
  // Through Python's sys.stdout, so that the script editor shows it
  PySys_FormatStdout("Number of vertices : %zu\nNumber of faces : %zu\nNumber of edges : %zu\n"
                     "Number of materials : %zu\nGenus : %lld\n",
                     obj->num_vertices(), obj->num_faces(), obj->num_edges(),
                     obj->num_materials(), obj->genus());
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

	const Vector3d coords = vp->getCoords();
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
		const Vector3d midpoint = ep->getMidPoint();
		const Vector3d normal = ep->getNormal(true); // calculated now: reading a model doesn't do it

		CornerPtr fvpa, fvpb;
		ep->getFaceVertexPointers( fvpa, fvpb );
		int fa = fvpa->getFaceID();
		int va = fvpa->getVertexID();
		int fd = fvpb->getFaceID();
		int vd = fvpb->getVertexID();

		fvpa = fvpa->next();
		fvpb = fvpb->next();

		int fc = fvpa->getFaceID();
		int vc = fvpa->getVertexID();
		int fb = fvpb->getFaceID();
		int vb = fvpb->getVertexID();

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
		const Vector3d centroid = fp->geomCentroid();
		const Vector3d normal = fp->getNormal(true);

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

// centroid([vertex, ...]): the average of the points
static PyObject *dlfl_centroid(PyObject *self, PyObject *args) {
	PyObject *list;
	if( !PyArg_ParseTuple(args, "O!", &PyList_Type, &list) )
		return NULL;
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	DLFL::DLFLVertexPtrArray verts;
	if( !vertexList(obj, list, verts) )
		return NULL;
	if( verts.empty() ) {
		PyErr_SetString(DLFLError, "No vertices to take the centroid of");
		return NULL;
	}
	Vector3d sum;
	for( DLFL::DLFLVertexPtr vp : verts )
		sum += vp->getCoords();
	sum /= double(verts.size());
	return Py_BuildValue("(ddd)", sum[0], sum[1], sum[2]);
}

 /* Auxiliary */

// extrude(type, face, ...): after the face come the same values as in the
// window, with the window's defaults:
//   "cubical", "doo-sabin": distance, segments, rotation (twist), scale
//   "octa": distance, segments, rotation, scale, mesh
//   "dodeca": angle, segments, length1, length2, length3, hexagonalize
//   "icosa": angle, segments, length1, length2, length3
//   "stellate", "double-stellate": distance
// It returns the ID of the face at the end, or None after a stellation.
static PyObject *
dlfl_extrude(PyObject *self, PyObject *args) {
  const char *type;
  int faceid;
  PyObject *first = PyTuple_GetSlice(args, 0, 2);
  if( !first )
    return NULL;
  const int ok = PyArg_ParseTuple(first, "si:extrude", &type, &faceid);
  Py_DECREF(first);
  if( !ok )
    return NULL;
  PyObject *rest = PyTuple_GetSlice(args, 2, PyTuple_Size(args));
  if( !rest )
    return NULL;

  double dist = 2.0, rot = 0.0, sf = 1.0;
  double angle = 40.0, length1 = 0.5, length2 = 1.0, length3 = 1.0;
  int num = 1, flag = 0;
  enum { Cubical, DooSabin, Octa, Dodeca, Icosa, Stellate, DoubleStellate, Unknown } kind = Unknown;
  bool parsed = false;
  if( strcmp(type, "cubical") == 0 || strcmp(type, "doo-sabin") == 0 ) {
    kind = type[0] == 'c' ? Cubical : DooSabin;
    parsed = PyArg_ParseTuple(rest, "|didd:extrude", &dist, &num, &rot, &sf);
  } else if( strcmp(type, "octa") == 0 ) {
    kind = Octa;
    parsed = PyArg_ParseTuple(rest, "|diddp:extrude", &dist, &num, &rot, &sf, &flag);
  } else if( strcmp(type, "dodeca") == 0 ) {
    kind = Dodeca;
    parsed = PyArg_ParseTuple(rest, "|didddp:extrude", &angle, &num, &length1, &length2, &length3, &flag);
  } else if( strcmp(type, "icosa") == 0 ) {
    kind = Icosa;
    angle = 50.0; length1 = 0.5; length2 = 0.7; length3 = 0.8;
    parsed = PyArg_ParseTuple(rest, "|diddd:extrude", &angle, &num, &length1, &length2, &length3);
  } else if( strcmp(type, "stellate") == 0 || strcmp(type, "double-stellate") == 0 ) {
    kind = type[0] == 's' ? Stellate : DoubleStellate;
    parsed = PyArg_ParseTuple(rest, "|d:extrude", &dist);
  } else {
    PyErr_Format(DLFLError, "Unknown extrusion \"%s\"; the extrusions are cubical, doo-sabin, "
                 "octa, dodeca, icosa, stellate and double-stellate", type);
  }
  Py_DECREF(rest);
  if( !parsed )
    return NULL;
  if( num < 1 ) {
    PyErr_Format(DLFLError, "Can't extrude %d times", num);
    return NULL;
  }

  DLFL::DLFLObjectPtr obj = model();
  if( !obj )
    return NULL;
  DLFL::DLFLFacePtr fp = findFace(obj, faceid);
  if( !fp )
    return NULL;

  const DLFL::Operation operations[] = { DLFL::Operation::ExtrudeCubical, DLFL::Operation::ExtrudeDooSabin, DLFL::Operation::ExtrudeOcta, DLFL::Operation::ExtrudeDodeca,
    DLFL::Operation::ExtrudeIcosa, DLFL::Operation::StellateFace, DLFL::Operation::DoubleStellateFace }; // as kind
  if( !changing( obj, operations[kind] ) )
    return NULL;
  DLFL::DLFLFacePtr ofp = NULL;
  switch( kind ) {
  case Cubical: ofp = DLFL::extrudeFace( obj, fp, dist, num, rot, sf ); break;
  case DooSabin: ofp = DLFL::extrudeFaceDS( obj, fp, dist, num, rot, sf ); break;
  case Octa: ofp = DLFL::extrudeDualFace( obj, fp, dist, num, rot, sf, flag ); break;
  case Dodeca: ofp = DLFL::extrudeFaceDodeca( obj, fp, angle, num, length1, length2, length3, flag ); break;
  case Icosa: ofp = DLFL::extrudeFaceIcosa( obj, fp, angle, num, length1, length2, length3 ); break;
  case Stellate: DLFL::stellateFace( obj, fp, dist ); break;
  case DoubleStellate: DLFL::doubleStellateFace( obj, fp, dist ); break;
  case Unknown: break;
  }
  obj->clearSelected( );

  if( ofp )
    return Py_BuildValue("i", ofp->getID() );
  Py_RETURN_NONE;
}

// The schemes of subdivide(), with the numbers each one takes and their
// defaults, which are those of the window
struct Scheme {
  const char *name;
  DLFL::Operation operation;
  int numbers;
  double a, b;
  void (*run)(DLFL::DLFLObjectPtr obj, double a, double b);
};

static const Scheme schemes[] = {
  { "loop", DLFL::Operation::Loop, 0, 0, 0, [](DLFL::DLFLObjectPtr o, double, double) { DLFL::loopSubdivide(o); } },
  { "checker", DLFL::Operation::Checkerboard, 1, 0.33, 0, [](DLFL::DLFLObjectPtr o, double a, double) { DLFL::checkerBoardRemeshing(o, a); } },
  { "simplest", DLFL::Operation::Simplest, 0, 0, 0, [](DLFL::DLFLObjectPtr o, double, double) { DLFL::simplestSubdivide(o); } },
  { "vertex-cut", DLFL::Operation::VertexCutting, 1, 0.25, 0, [](DLFL::DLFLObjectPtr o, double a, double) { DLFL::vertexCuttingSubdivide(o, a); } },
  { "pentagon", DLFL::Operation::Pentagonal, 1, 0.0, 0, [](DLFL::DLFLObjectPtr o, double a, double) { DLFL::pentagonalSubdivide(o, a); } },
  { "pentagon-preserve", DLFL::Operation::PentagonPreserving, 1, 0.75, 0, [](DLFL::DLFLObjectPtr o, double a, double) { DLFL::pentagonalSubdivide2(o, a); } },
  { "honeycomb", DLFL::Operation::Honeycomb, 0, 0, 0, [](DLFL::DLFLObjectPtr o, double, double) { DLFL::honeycombSubdivide(o); } },
  { "doo-sabin", DLFL::Operation::DooSabin, 1, 1, 0, [](DLFL::DLFLObjectPtr o, double a, double) { DLFL::dooSabinSubdivide(o, a != 0); } },
  { "doo-sabin-bc", DLFL::Operation::DooSabinBC, 1, 1, 0, [](DLFL::DLFLObjectPtr o, double a, double) { DLFL::dooSabinSubdivideBC(o, a != 0); } },
  { "doo-sabin-bc-new", DLFL::Operation::DooSabinBCNew, 2, 1.0, 1.0, [](DLFL::DLFLObjectPtr o, double a, double b) { DLFL::dooSabinSubdivideBCNew(o, a, b); } },
  { "corner-cut", DLFL::Operation::CornerCutting, 1, 9.0/16.0, 0, [](DLFL::DLFLObjectPtr o, double a, double) { DLFL::cornerCuttingSubdivide(o, float(a)); } },
  { "modified-corner-cut", DLFL::Operation::ModifiedCornerCutting, 1, 0.25, 0, [](DLFL::DLFLObjectPtr o, double a, double) { DLFL::modifiedCornerCuttingSubdivide(o, a); } },
  { "root4", DLFL::Operation::Root4, 2, 0.0, 0.0, [](DLFL::DLFLObjectPtr o, double a, double b) { DLFL::root4Subdivide(o, a, b); } },
  { "catmull-clark", DLFL::Operation::CatmullClark, 0, 0, 0, [](DLFL::DLFLObjectPtr o, double, double) { DLFL::catmullClarkSubdivide(o); } },
  { "star", DLFL::Operation::Star, 1, 0.0, 0, [](DLFL::DLFLObjectPtr o, double a, double) { DLFL::starSubdivide(o, a); } },
  { "sqrt3", DLFL::Operation::Sqrt3, 0, 0, 0, [](DLFL::DLFLObjectPtr o, double, double) { DLFL::sqrt3Subdivide(o); } },
  { "fractal", DLFL::Operation::Fractal, 1, 1.0, 0, [](DLFL::DLFLObjectPtr o, double a, double) { DLFL::fractalSubdivide(o, a); } },
  { "stellate", DLFL::Operation::Stellate, 0, 0, 0, [](DLFL::DLFLObjectPtr o, double, double) { DLFL::stellateSubdivide(o); } },
  { "double-stellate", DLFL::Operation::DoubleStellate, 2, 0.0, 0.0, [](DLFL::DLFLObjectPtr o, double a, double b) { DLFL::twostellateSubdivide(o, a, b); } },
  { "dome", DLFL::Operation::Dome, 2, 1.0, 1.0, [](DLFL::DLFLObjectPtr o, double a, double b) { DLFL::domeSubdivide(o, a, b); } },
  { "dual-12.6.4", DLFL::Operation::Dual1264, 1, 0.7, 0, [](DLFL::DLFLObjectPtr o, double a, double) { DLFL::dual1264Subdivide(o, a); } },
  { "loop-style", DLFL::Operation::LoopStyle, 1, 1.0, 0, [](DLFL::DLFLObjectPtr o, double a, double) { DLFL::loopStyleSubdivide(o, a); } },
  { "linear-vertex", DLFL::Operation::SubdivideAllFaces, 1, 1, 0, [](DLFL::DLFLObjectPtr o, double a, double) { DLFL::subdivideAllFaces(o, a != 0); } },
  { "allfaces", DLFL::Operation::SubdivideAllFaces, 1, 1, 0, [](DLFL::DLFLObjectPtr o, double a, double) { DLFL::subdivideAllFaces(o, a != 0); } },
  { "root3", DLFL::Operation::Dual, 0, 0, 0, [](DLFL::DLFLObjectPtr o, double, double) {
      DLFL::createDual(o, true); // Use accurate method
      DLFL::honeycombSubdivide(o);
      DLFL::createDual(o, true); } },
};

// subdivide(scheme[, a[, b]]). The numbers that are left out keep their
// defaults; a true or false value counts as 1 or 0.
static PyObject *
dlfl_subdivide(PyObject *self, PyObject *args) {
  const char *name;
  double a = 0, b = 0;
  if( !PyArg_ParseTuple(args, "s|dd", &name, &a, &b) )
    return NULL;
  const int given = int(PyTuple_Size(args)) - 1;

  const Scheme *scheme = NULL;
  std::string names;
  for( const Scheme &s : schemes ) {
    if( strcmp(name, s.name) == 0 )
      scheme = &s;
    names += std::string(names.empty() ? "" : ", ") + s.name;
  }
  if( !scheme ) {
    PyErr_Format(DLFLError, "Unknown scheme \"%s\"; the schemes are %s", name, names.c_str());
    return NULL;
  }
  if( given > scheme->numbers ) {
    PyErr_Format(DLFLError, "subdivide(\"%s\") takes %d numbers, not %d", name, scheme->numbers, given);
    return NULL;
  }
  DLFL::DLFLObjectPtr obj = model();
  if( !obj )
    return NULL;

  if( !changing( obj, scheme->operation ) )
    return NULL;
  scheme->run( obj, given >= 1 ? a : scheme->a, given >= 2 ? b : scheme->b );
  obj->clearSelected( );
  Py_RETURN_NONE;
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
	if( !changing( obj, DLFL::Operation::SubdivideFace ) )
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
		if( !changing( obj, DLFL::Operation::SubdivideFace ) )
    return NULL;
		DLFL::subdivideFaces( obj, faces, usequads );
		obj->clearSelected( );
	}
  Py_RETURN_NONE;
}

static
PyObject *dlfl_dual(PyObject *self, PyObject *args)
{
  // The accurate method by default, as in the window
  int accurate = 1;
  if( !PyArg_ParseTuple(args, "|p", &accurate) )
    return NULL;
  DLFL::DLFLObjectPtr obj = model();
  if( !obj )
    return NULL;
  if( !changing( obj, DLFL::Operation::Dual ) )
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

	if( !changing( obj, DLFL::Operation::ConnectEdges ) )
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
	const char* dual = 0;

	if( !PyArg_ParseTuple( args, "(ii)(ii)|iis", &f1, &v1, &f2, &v2, &numsegs, &maxconn, &dual) )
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

	if( !changing( obj, dual ? DLFL::Operation::DualConnectCorners : DLFL::Operation::ConnectCorners ) )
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
	if( !changing( obj, DLFL::Operation::ConnectFaces ) )
    return NULL;
	DLFL::connectFaces( obj, fp1, fp2, numsegs );
	obj->clearSelected( );
	Py_RETURN_NONE;
}

static PyObject *dlfl_addHandle(PyObject *self, PyObject *args) {
	const char *type;
	int f1, f2, v1, v2;
	// The same defaults as the tools in the window
	int numsegs, maxconn=-1, numtwists=0;
	double wt1 = 25.0, wt2 = 25.0; // weights

	if( !PyArg_ParseTuple( args, "s(ii)(ii)i|ddii", &type, &f1, &v1, &f2, &v2, &numsegs, &wt1, &wt2, &maxconn, &numtwists ) )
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

	if( !changing( obj, hermite ? DLFL::Operation::HermiteConnect : DLFL::Operation::BezierConnect ) )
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

	// The crust, also without holes, as the window makes it
	if( !changing( obj, DLFL::Operation::Crust ) )
    return NULL;
	if( useScaling ) {
		DLFL::createCrustWithScaling( obj, thickScale );
	} else {
		DLFL::createCrust( obj, thickScale, uniform );
	}
	if( !faces.empty() ) {
		for( DLFL::DLFLFacePtr fp : faces )
			fp->setType(DLFL::FTHole);
		DLFL::punchHoles(obj);
	}
	obj->clearSelected( );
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
		if( !changing( obj, DLFL::Operation::Wireframe ) )
    return NULL;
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
	if( !closedEnough( obj, DLFL::Operation::Columns ) )
		return NULL;
	if( !DLFL::makeWireframeWithColumns( obj, thickness, segments, [obj]() { return changing(obj); } ) ) {
		PyErr_SetString(DLFLError, (translator ? translator(DLFL::noColumnsText) : DLFL::noColumnsText).c_str());
		return NULL;
	}
	if( PyErr_Occurred() ) // No memory for the undo step
		return NULL;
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
	if( !changing( obj ) )
		return NULL;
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
	if( !changing( obj ) )
		return NULL;
	obj->scale_factor = Vector3d(x,y,z);
	obj->transform();
	Py_RETURN_NONE;
}

static PyObject *dlfl_freezeTrans(PyObject *self, PyObject *args) {
	DLFL::DLFLObjectPtr obj = model();
	if( !obj )
		return NULL;
	if( !changing( obj ) )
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

	if( !changing( obj ) )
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
	"Commands that change the TopMod27 model", // m_doc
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

	std::wstring bundledLibrary() {
		return L"python" + std::to_wstring(PY_MAJOR_VERSION) + std::to_wstring(PY_MINOR_VERSION) + L".zip";
	}

	bool start(std::string *error, const std::wstring &home) {
		if( Py_IsInitialized() )
			return true;
		if( PyImport_AppendInittab("dlfl", initModule) < 0 ) {
			if( error ) *error = "The dlfl module could not be added to Python";
			return false;
		}
		PyConfig config;
		PyStatus status = PyStatus_Ok();
		if( home.empty() ) {
			PyConfig_InitPythonConfig(&config);
			// Ctrl+C belongs to TopMod27, not to Python
			config.install_signal_handlers = 0;
			config.parse_argv = 0;
		} else {
			// Isolated: no environment variables and no user site-packages.
			// With the search path given, Python doesn't look for its library
			// anywhere else, not in the registry either.
			PyConfig_InitIsolatedConfig(&config);
#ifdef _WIN32
			const std::wstring paths[] = { home + L"\\" + bundledLibrary(), home };
#elif defined(__APPLE__)
			const std::wstring paths[] = { home + L"/Resources/" + bundledLibrary(), home + L"/Frameworks/python/lib-dynload" };
#else
			const std::wstring lib = home + L"/lib/";
			const std::wstring paths[] = { lib + bundledLibrary(),
				lib + L"python" + std::to_wstring(PY_MAJOR_VERSION) + L"." + std::to_wstring(PY_MINOR_VERSION) + L"/lib-dynload" };
#endif
			status = PyConfig_SetString(&config, &config.home, home.c_str());
			config.module_search_paths_set = 1;
			for( const std::wstring &path : paths )
				if( !PyStatus_Exception(status) )
					status = PyWideStringList_Append(&config.module_search_paths, path.c_str());
		}
		if( !PyStatus_Exception(status) )
			status = Py_InitializeFromConfig(&config);
		PyConfig_Clear(&config);
		if( PyStatus_Exception(status) ) {
			if( error ) *error = status.err_msg ? status.err_msg : "Python could not start";
			return false;
		}
		return true;
	}

	void useGUI(bool gui) { usingGUI = gui; }

	void setObject(DLFL::DLFLObject *obj) {
		if( usingGUI && obj != windowObj ) {
			// The window's model has an ID too, so that switch() comes back to it
			const int id = windowObj ? modelId( windowObj ) : -1;
			if( id >= 0 )
				objArray[id] = obj;
			else if( obj )
				objArray.push_back( obj );
			windowObj = obj;
		}
		currObj = obj;
	}

	void setLoader(Loader read) { loader = read; }

	void setTranslator(Translator translate) { translator = translate; }

	void setChangeHook(ChangeHook hook) { changeHook = hook; }
	void setMeshHook(std::function<bool(size_t faces)> hook) { meshHook = hook; }

	DLFL::DLFLObject *object() { return currObj; }

} // namespace PyDLFL
