// Tests of models with open edges, which have a face on one side only.
//
//   open_edges_tests <test name> [refused] [alone]
//   open_edges_tests walks [seed] [number of walks]
//
// Each OP entry is an operation of DLFLOpenEdges.hh. If it needs a closed
// model, the check must keep it from the open ones. Else it runs on them: on
// every face, edge or pair of corners there is. The result may be wrong, but the
// program and its memory have to survive it, also when the result is drawn,
// saved or read back, and when any other operation that may run comes next.
//
// "alone" leaves out what comes next. With "refused", an operation that needs a closed model runs all the same, to
// see whether it still has to be refused.

#include <DLFLCast.hh>
#include <DLFLConnect.hh>
#include <DLFLConvexHull.hh>
#include <DLFLCore.hh>
#include <DLFLCrust.hh>
#include <DLFLDual.hh>
#include <DLFLExtrude.hh>
#include <DLFLMeshSmooth.hh>
#include <DLFLMultiConnect.hh>
#include <DLFLOpenEdges.hh>
#include <DLFLSculpting.hh>
#include <DLFLStored.hh>
#include <DLFLSubdiv.hh>
#include <MeshFile.hh>

#include "mesh_check.hh"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <iterator>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#ifdef _MSC_VER
#include <crtdbg.h>
#endif

using namespace DLFL;

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
  if ( !ok && ++failures <= 10 ) printf("  FAIL %s\n", what.c_str());
}

// As OBJ files hold them, with the number of their open edges
struct Model { const char *name, *file; size_t openEdges; };

const Model models[] = {
  { "sheet", "v 0 0 0\nv 1 0 0\nv 2 0 0\nv 0 1 0\nv 1 1 0\nv 2 1 0\nv 0 2 0\nv 1 2 0\nv 2 2 0\n"
             "f 1 2 5 4\nf 2 3 6 5\nf 4 5 8 7\nf 5 6 9 8\n", 8 },
  { "open box", "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nv 0 0 1\nv 1 0 1\nv 1 1 1\nv 0 1 1\n"
                "f 4 3 2 1\nf 1 2 6 5\nf 2 3 7 6\nf 3 4 8 7\nf 4 1 5 8\n", 4 },
  { "triangle", "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n", 3 },
  // A sheet with a hole in it: two borders, and no corner inside
  { "ring", "v 0 0 0\nv 1 0 0\nv 2 0 0\nv 3 0 0\nv 0 1 0\nv 1 1 0\nv 2 1 0\nv 3 1 0\n"
            "v 0 2 0\nv 1 2 0\nv 2 2 0\nv 3 2 0\nv 0 3 0\nv 1 3 0\nv 2 3 0\nv 3 3 0\n"
            "f 1 2 6 5\nf 2 3 7 6\nf 3 4 8 7\nf 5 6 10 9\nf 7 8 12 11\nf 9 10 14 13\nf 10 11 15 14\nf 11 12 16 15\n", 16 },
};

const char *const cube = "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nv 0 0 1\nv 1 0 1\nv 1 1 1\nv 0 1 1\n"
  "f 4 3 2 1\nf 1 2 6 5\nf 2 3 7 6\nf 3 4 8 7\nf 4 1 5 8\nf 5 6 7 8\n";

void read(DLFLObject& o, const char *file) {
  std::istringstream s(file);
  std::istringstream materials;
  o.readObject(s, materials);
}

// As an undo does
void undo(DLFLObject& o) {
  const std::string before = meshcheck::exactly(o);
  StoredModel(o).restore(o);
  check(meshcheck::exactly(o) == before, "an undo changed the model");
}

// What the window does with every model: draw it and save it
void use(DLFLObject& o) {
  o.computeNormals();
  for (auto v = o.beginVertex(); v != o.endVertex(); ++v) {
    DLFLFaceVertexPtrArray corners;
    DLFLEdgePtrArray edges;
    DLFLFacePtrArray faces;
    (*v)->getOrderedCorners(corners);
    (*v)->getEdges(edges);
    (*v)->getFaces(faces);
  }
  for (auto f = o.beginFace(); f != o.endFace(); ++f) {
    DLFLFacePtrArray neighbours;
    (*f)->getNeighboringFaces(neighbours);
    (*f)->geomCentroid();
  }
  std::ostringstream obj, objMaterials, stl;
  o.writeObject(obj, objMaterials, true, true);
  DLFLObject copy;
  std::stringstream mesh, materials;
  o.writeDLFL(mesh, materials);
  copy.readDLFL(mesh, materials);
  check(copy.num_faces() == o.num_faces(), "the model can't be read back");
  triangulateAllFaces(&copy);
  copy.writeSTL(stl);
  std::ostringstream off;
  MeshFile::write(MeshFile::OFF, off, o);
}

// --- The operations --------------------------------------------------------------

DLFLFacePtr face(DLFLObject& o, size_t i) { return *std::next(o.beginFace(), i % o.num_faces()); }
DLFLEdgePtr edge(DLFLObject& o, size_t i) { return *std::next(o.beginEdge(), i % o.num_edges()); }

DLFLVertexPtr vertex(DLFLObject& o, size_t i) { return *std::next(o.beginVertex(), i % o.num_vertices()); }

DLFLFaceVertexPtrArray corners(DLFLObject& o) {
  DLFLFaceVertexPtrArray all, some;
  for (auto f = o.beginFace(); f != o.endFace(); ++f) {
    (*f)->getCorners(some);
    all.insert(all.end(), some.begin(), some.end());
  }
  return all;
}

// Where an operation works: how many places there are to choose from
typedef size_t (*Places)(DLFLObject&);
size_t everywhere(DLFLObject&) { return 1; }
size_t faces(DLFLObject& o) { return o.num_faces(); }
size_t edges(DLFLObject& o) { return o.num_edges(); }
size_t vertices(DLFLObject& o) { return o.num_vertices(); }
size_t facePairs(DLFLObject& o) { return o.num_faces()*o.num_faces(); }
size_t cornerPairs(DLFLObject& o) { const size_t n = corners(o).size(); return n*n; }

struct Entry {
  Operation operation;
  Places places;
  std::function<void(DLFLObject&, size_t)> run;
};
typedef std::map<std::string, Entry> Entries;

#define OP(name, places, ...) \
  entries[#name] = { Operation::name, places, [](DLFLObject& o, size_t i) { (void) i; __VA_ARGS__; } }
#define PAIR(call) \
  const DLFLFaceVertexPtrArray c = corners(o); DLFLFaceVertexPtr a = c[i/c.size() % c.size()], b = c[i % c.size()]; \
  if ( a != b ) call

void addOperations(Entries& entries) {
  // Single edges, corners and faces
  OP(InsertEdge, cornerPairs, PAIR(insertEdge(&o, a, b, false)));
  OP(DeleteEdge, edges, deleteEdge(&o, edge(o, i), true));
  OP(CollapseEdge, edges, collapseEdge(&o, edge(o, i), true));
  OP(SubdivideEdge, edges, subdivideEdge(&o, 3, edge(o, i)));
  OP(SpliceCorners, cornerPairs, PAIR(spliceCorners(&o, a, b)));
  OP(SubdivideFace, faces, DLFLFacePtrArray f(1, face(o, i)); subdivideFaces(&o, f, i % 2 == 0));
  OP(ConnectEdges, cornerPairs, PAIR(connectEdges(&o, a->getEdgePtr(), a->getFacePtr(), b->getEdgePtr(), b->getFacePtr())));
  OP(ConnectCorners, cornerPairs, PAIR(connectFaces(&o, a, b, 2, -1)));
  OP(DualConnectCorners, cornerPairs, PAIR(dualConnectFaces(&o, a, b)));
  OP(ConnectFaces, facePairs, DLFLFacePtr a = face(o, i/o.num_faces()), b = face(o, i); if ( a != b ) connectFaces(&o, a, b, 2));
  OP(BezierConnect, cornerPairs, PAIR(bezierConnectFaces(&o, a, b, 3, 25, 25)));
  OP(HermiteConnect, cornerPairs, PAIR(hermiteConnectFaces(&o, a, b, 3, 25, 25, -1, 0)));
  OP(ConnectManyFaces, faces, if ( o.num_faces() < 3 ) return;
    DLFLFacePtrArray f = { face(o, i), face(o, i + 1), face(o, i + 2) };
    if ( i % 2 ) multiConnectFaces(&o, f); else multiConnectFaces(&o, f, 0.5, 0.5, false));
  OP(ExtrudeCubical, faces, extrudeFace(&o, face(o, i), 2.0, 2, 10.0, 0.8));
  OP(ExtrudeDooSabin, faces, extrudeFaceDS(&o, face(o, i), 2.0, 2, 0.0, 1.0));
  OP(ExtrudeOcta, faces, extrudeDualFace(&o, face(o, i), 2.0, 2, 0.0, 1.0, i % 2 == 1));
  OP(ExtrudeDodeca, faces, extrudeFaceDodeca(&o, face(o, i), 40.0, 2, 0.5, 1.0, 1.0, i % 2 == 1));
  OP(ExtrudeIcosa, faces, extrudeFaceIcosa(&o, face(o, i), 50.0, 2, 0.5, 0.7, 0.8));
  OP(ExtrudeDome, faces, extrudeFaceDome(&o, face(o, i), 1.0, 0.0, 1.0));
  OP(StellateFace, faces, stellateFace(&o, face(o, i), 2.0));
  OP(DoubleStellateFace, faces, doubleStellateFace(&o, face(o, i), 2.0));

  // Remeshing
  OP(Dual, everywhere, createDual(&o, true));
  OP(Loop, everywhere, loopSubdivide(&o));
  OP(Checkerboard, everywhere, checkerBoardRemeshing(&o, 0.33));
  OP(Simplest, everywhere, simplestSubdivide(&o));
  OP(VertexCutting, everywhere, vertexCuttingSubdivide(&o, 0.25));
  OP(Pentagonal, everywhere, pentagonalSubdivide(&o, 0.0));
  OP(PentagonPreserving, everywhere, pentagonalSubdivide2(&o, 0.75));
  OP(Honeycomb, everywhere, honeycombSubdivide(&o));
  OP(DooSabin, everywhere, dooSabinSubdivide(&o, true));
  OP(DooSabinBC, everywhere, dooSabinSubdivideBC(&o, true));
  OP(DooSabinBCNew, everywhere, dooSabinSubdivideBCNew(&o, 1.0, 1.0));
  OP(CornerCutting, everywhere, cornerCuttingSubdivide(&o, 9.0f/16.0f));
  OP(ModifiedCornerCutting, everywhere, modifiedCornerCuttingSubdivide(&o, 0.25));
  OP(Root4, everywhere, root4Subdivide(&o, 0.0, 0.0));
  OP(CatmullClark, everywhere, catmullClarkSubdivide(&o));
  OP(Star, everywhere, starSubdivide(&o, 0.0));
  OP(Sqrt3, everywhere, sqrt3Subdivide(&o));
  OP(Fractal, everywhere, fractalSubdivide(&o, 1.0));
  OP(Stellate, everywhere, stellateSubdivide(&o));
  OP(DoubleStellate, everywhere, twostellateSubdivide(&o, 0.0, 0.0));
  OP(Dome, everywhere, domeSubdivide(&o, 1.0, 1.0));
  OP(Dual1264, everywhere, dual1264Subdivide(&o, 0.7));
  OP(LoopStyle, everywhere, loopStyleSubdivide(&o, 1.0));
  OP(Triangulate, everywhere, triangulateAllFaces(&o));
  OP(SubdivideAllFaces, everywhere, subdivideAllFaces(&o, true));
  OP(SubdivideAllEdges, everywhere, subdivideAllEdges(&o, 2));

  // The whole model
  OP(Crust, everywhere, createCrust(&o, 0.1));
  OP(PunchHole, faces, cmMakeHole(&o, face(o, i)));
  OP(Wireframe, everywhere, makeWireframe(&o, 0.25, true));
  OP(Wireframe2, everywhere, makeWireframe2(&o, 0.25, 0.25, true));
  OP(Columns, everywhere, makeWireframeWithColumns(&o, 0.25, 4));
  OP(Sponge, everywhere, createSponge(&o, 0.67, 0.0));
  OP(ConnectMidpoints, everywhere, multiConnectMidpoints(&o));
  OP(ConnectCrust, everywhere, multiConnectCrust(&o));
  OP(ModifiedConnectCrust, everywhere, modifiedMultiConnectCrust(&o));
  OP(ConvexHull, everywhere, createConvexHull(&o));
  OP(DualConvexHull, everywhere, createDualConvexHull(&o));
  OP(CutFaces, faces, o.sel_fptr_array.push_back(face(o, i)); cutSelectedFaces(&o, 0.25, 0.25, i % 2 == 1); o.clearSelected());
  OP(CutEdges, edges, o.sel_eptr_array.push_back(edge(o, i)); cutSelectedEdges(&o, 0.25, 0.25, i % 2 == 1); o.clearSelected());
  OP(CutVertices, vertices, o.sel_vptr_array.push_back(vertex(o, i)); cutSelectedVertices(&o, 0.25, 0.25, i % 2 == 1); o.clearSelected());
  OP(Smooth, everywhere, meshsmooth(&o));
  OP(Spheralize, everywhere, spheralize(&o));
  OP(Planarize, everywhere, planarize(&o));
  OP(SplitValence2, everywhere, splitValence2Vertices(&o, -0.1));
  OP(Cleanup2gons, everywhere, cleanup2gons(&o));
  OP(CleanupWinged, everywhere, cleanupWingedVertices(&o));
  OP(CleanupEdges, everywhere, edgeCleanup(&o));
}

// ---------------------------------------------------------------------------------

// Set by the command line: run what must be refused, and leave out what follows
bool force = false, alone = false;

// Runs the operation at one place, unless its check keeps it from this model.
// The window can't choose a place on an empty model either.
bool perform(const Entry& e, DLFLObject& o, size_t place, bool first) {
  if ( !(first && force) && openEdgesInTheWay(o, e.operation) > 0 ) return false;
  if ( o.num_faces() == 0 || o.num_edges() == 0 ) return false;
  e.run(o, place);
  o.clearSelected();
  return true;
}

void testOperation(const Entries& entries, const std::string& name) {
  const Entry& e = entries.at(name);
  DLFLObject closed;
  read(closed, cube);
  check(openEdgesInTheWay(closed, e.operation) == 0, "it is refused on a cube");

  for (const Model& m : models) {
    DLFLObject o;
    read(o, m.file);
    check(openEdgesInTheWay(o, e.operation) == (needsClosedModel(e.operation) ? m.openEdges : 0),
          std::string(m.name) + ": the number of open edges in the way");
  }
  if ( needsClosedModel(e.operation) && !force ) return;

  for (const Model& m : models)
    for (bool afterUndo : { false, true }) {
      size_t places;
      { DLFLObject o; read(o, m.file); places = e.places(o); }
      // Up to 400 pairs of corners in small models; a spread of the 1024 in the ring
      const size_t step = places > 400 ? places/61 : 1;
      for (size_t place = 0; place < places; place += step) {
        const auto start = [&](DLFLObject& o) {
          read(o, m.file);
          if ( afterUndo ) undo(o);
          return perform(e, o, place, true);
        };
        printf("  %s%s, place %d\n", m.name, afterUndo ? " after an undo" : "", int(place)); fflush(stdout);
        {
          DLFLObject o;
          if ( !start(o) ) continue;
          use(o);
          undo(o);
          use(o);
          if ( perform(e, o, place, true) ) use(o);
        }
        // Then each other operation, after this one at the first place, one in
        // the middle and the last
        const size_t middle = places/2/step*step, last = (places - 1)/step*step;
        if ( alone || (place != 0 && place != middle && place != last) ) continue;
        for (const auto& next : entries)
          for (size_t second : { 0, 5 }) {
            if ( second > 0 && next.second.places == everywhere ) continue;
            DLFLObject o;
            start(o);
            printf("    then %s, place %d\n", next.first.c_str(), int(second)); fflush(stdout);
            if ( perform(next.second, o, second, false) ) use(o);
          }
      }
    }
}

// Users do more than two things in a row: walks of six operations, each at a
// random place, as long as the model has open edges. What tools do to a closed
// model isn't tested here. The numbers are the same each time.
void testWalks(const Entries& entries, unsigned seed, int walks) {
  std::vector<std::string> names;
  for (const auto& e : entries) names.push_back(e.first);
  std::mt19937 random(seed);
  for (int walk = 0; walk < walks; walk++) {
    const Model& m = models[random() % std::size(models)];
    DLFLObject o;
    read(o, m.file);
    std::string done = m.name;
    for (int step = 0; step < 6 && o.num_edges() < 1000 && countOpenEdges(o) > 0; step++) {
      const Entry& e = entries.at(names[random() % names.size()]);
      const size_t place = random();
      done += ", " + names[std::find_if(names.begin(), names.end(), [&](const std::string& n) { return &entries.at(n) == &e; }) - names.begin()];
      printf("  %s, place %u\n", done.c_str(), unsigned(place)); fflush(stdout);
      if ( o.num_faces() == 0 || o.num_edges() == 0 ) break;
      if ( perform(e, o, place % e.places(o), false) ) use(o);
      if ( random() % 4 == 0 ) undo(o);
    }
  }
}

// Every corner knows the edge that starts at it: in a model read from an OBJ
// file, and after an undo
void testCorners() {
  for (const Model& m : models) {
    DLFLObject o;
    read(o, m.file);
    for (const char *when : { "opened", "after an undo", "after two" }) {
      const std::string what = std::string(m.name) + ", " + when;
      check(countOpenEdges(o) == m.openEdges, what + ": the number of open edges");
      for (DLFLFaceVertexPtr c : corners(o)) {
        DLFLVertexPtr a = NULL, b = NULL;
        if ( c->getEdgePtr() ) c->getEdgePtr()->getVertexPointers(a, b);
        const DLFLVertexPtr n = c->next()->vertex;
        check((a == c->vertex && b == n) || (b == c->vertex && a == n), what + ": a corner has the edge of another");
      }
      use(o);
      undo(o);
    }
  }
  DLFLObject closed, empty;
  read(closed, cube);
  check(countOpenEdges(closed) == 0 && countOpenEdges(empty) == 0, "a closed or empty model has open edges");
  // A line into a face has the face on both sides
  DLFLFaceVertexPtr c = face(closed, 0)->front();
  subdivideEdge(&closed, c->getEdgePtr());
  check(countOpenEdges(closed) == 0, "an edge with a new point is open");
}

} // namespace

int main(int argc, char **argv) {
#ifdef _MSC_VER
  // Report a failed runtime check as text, not in a message box
  _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
  for (int type : { _CRT_ASSERT, _CRT_ERROR }) {
    _CrtSetReportMode(type, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(type, _CRTDBG_FILE_STDERR);
  }
#endif
  Entries entries;
  addOperations(entries);
  const std::string name = argc > 1 ? argv[1] : "";
  for (int i = 2; i < argc; i++) {
    if ( !strcmp(argv[i], "refused") ) force = true;
    if ( !strcmp(argv[i], "alone") ) alone = true;
  }
  if ( name == "corners" ) testCorners();
  else if ( name == "walks" ) testWalks(entries, argc > 2 ? atoi(argv[2]) : 27, argc > 3 ? atoi(argv[3]) : 400);
  else if ( entries.count(name) ) testOperation(entries, name);
  else {
    printf("usage: open_edges_tests <test> [refused] [alone]\n\ntests:\n  corners\n  walks\n");
    for (const auto& e : entries) printf("  %s\n", e.first.c_str());
    return 2;
  }
  if ( failures ) printf("%d checks failed\n", failures);
  return failures ? 1 : 0;
}
