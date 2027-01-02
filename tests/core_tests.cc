// Tests for the geometry core.
//
//   core_tests <test name> <directory with the sample .obj files>
//
// OP entries run a modeling operation on every sample model, with the default
// settings of the GUI, and check that the result is a sound mesh. They also run
// it on an empty mesh, as when nothing is loaded. FACE_OP entries do the same
// with an operation on one face, which an empty mesh doesn't have.

#include <DLFLBuild.hh>
#include <DLFLOpenEdges.hh>
#include <DLFLCore.hh>
#include <DLFLCast.hh>
#include <DLFLConnect.hh>
#include <DLFLConvexHull.hh>
#include <DLFLCrust.hh>
#include <DLFLDual.hh>
#include <DLFLExtrude.hh>
#include <DLFLMeshSmooth.hh>
#include <DLFLMultiConnect.hh>
#include <DLFLPicture.hh>
#include <DLFLStored.hh>
#include <DLFLSculpting.hh>
#include <DLFLSubdiv.hh>
#include <MeshFile.hh>
#include <Description.hh>
#include <Tubes.hh>

#include "failing_new.hh"
#include "mesh_check.hh"

#include "Base/NumberText.hh"
#include "Text.hh"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <limits>
#include <locale>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#ifdef _MSC_VER
#include <crtdbg.h>
#endif

using namespace DLFL;

namespace {

typedef std::unique_ptr<DLFLObject> Mesh;

using meshcheck::Counts;
using meshcheck::countsOf;
using meshcheck::euler;
using meshcheck::text;

std::string modelDir;
int failures = 0;

void fail(const std::string& what) {
  // One broken mesh can fail thousands of checks: the first few say enough
  if ( ++failures <= 10 ) printf("  FAIL %s\n", what.c_str());
}

void check(bool ok, const std::string& what) { if ( !ok ) fail(what); }

void checkCounts(DLFLObject& o, int v, int e, int f, const std::string& what) {
  Counts want = { v, e, f }, got = countsOf(o);
  check(got.v == v && got.e == e && got.f == f,
        what + ": expected " + text(want) + ", got " + text(got));
}

// A name without a folder is one of the models that come with the program
Mesh load(const std::string& name) {
  const std::string path = name.find('/') == std::string::npos ? modelDir + "/" + name : name;
  Mesh m( readObjectFile(path.c_str()) );
  if ( !m ) { printf("  can't read %s\n", path.c_str()); exit(2); }
  return m;
}

void checkMesh(DLFLObject& o, const std::string& what) {
  for (const std::string& problem : meshcheck::problems(o)) fail(what + ": " + problem);
}

// Closed surfaces that are small enough to run every operation on
const char* const models[] = {
  "tetrahedron.obj", "cube.obj", "octahedron.obj", "dodecahedron.obj", "icosahedron.obj",
  "soccerball.obj", "soccerballdual.obj", "sphericalcube.obj", "geodesicdome.obj",
  "donuthexa1.obj", "genus3hexa1.obj", "buckminister.obj", "beveledcube.obj" };

// These are not proper closed surfaces: the old copies of two models, which
// topmodx/objs has repaired. In beveledcube.obj four faces have their corners in
// the wrong order. soccerballdual.obj has two faces with two corners each, whose
// sides an OBJ file can't tell apart from those of the faces next to them.
const char* const damaged[] = { TOPMOD_TEST_DATA "/beveledcube.obj", TOPMOD_TEST_DATA "/soccerballdual.obj" };

// The points and faces of a mesh, as buildMesh() takes them
struct Lists {
  Vector3dArray points;
  MeshFaceArray faces;
};

Lists listsOf(DLFLObject& o) {
  Lists lists;
  std::map<DLFLVertexPtr, long long> number;
  for (auto v = o.beginVertex(); v != o.endVertex(); ++v) {
    number[*v] = (long long)lists.points.size();
    lists.points.push_back((*v)->coords);
  }
  for (auto f = o.beginFace(); f != o.endFace(); ++f) {
    DLFLFaceVertexPtrArray corners;
    (*f)->getCorners(corners);
    MeshFace face;
    for (DLFLFaceVertexPtr c : corners) face.push_back(number[c->vertex]);
    lists.faces.push_back(face);
  }
  return lists;
}

Lists cubeLists() {
  Lists cube;
  for (int i = 0; i < 8; i++) cube.points.push_back(Vector3d(i & 1, (i >> 1) & 1, i >> 2));
  cube.faces = { {0,2,3,1}, {4,5,7,6}, {0,1,5,4}, {2,6,7,3}, {0,4,6,2}, {1,3,7,5} };
  return cube;
}

// A flat sheet of n x n squares, open all around
Lists sheetLists(int n) {
  Lists sheet;
  for (int y = 0; y <= n; y++)
    for (int x = 0; x <= n; x++) sheet.points.push_back(Vector3d(x, y, 0));
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++) {
      const long long p = y*(n+1) + x;
      sheet.faces.push_back({ p, p+1, p+n+2, p+n+1 });
    }
  return sheet;
}

// Six times the volume: positive when the faces of a closed mesh look outwards
double signedVolume(DLFLObject& o) {
  double volume = 0;
  for (auto f = o.beginFace(); f != o.endFace(); ++f) {
    Vector3dArray p;
    (*f)->getVertexCoords(p);
    for (size_t i = 2; i < p.size(); i++) volume += p[0] * (p[i-1] % p[i]);
  }
  return volume;
}

// The mesh as a .dlfl file keeps it
std::string snapshot(DLFLObject& o) {
  std::stringstream mesh, materials;
  o.writeDLFL(mesh, materials);
  return mesh.str() + materials.str();
}

// A number as a file has it, with a point in every language
std::string number(double n, int digits = 9) {
  std::ostringstream s;
  s.imbue(std::locale::classic());
  s.precision(digits);
  s << n;
  return s.str();
}

// The bytes of a number, in either order
template <class T> std::string bytes(T n, bool bigEndian = false) {
  std::string s(sizeof n, '\0');
  memcpy(&s[0], &n, sizeof n);
  const int one = 1;
  if ( (*(const char*)&one == 1) == bigEndian ) std::reverse(s.begin(), s.end());
  return s;
}

// The triangles of a mesh, each as three points
std::vector<Vector3dArray> trianglesOf(const Lists& m) {
  std::vector<Vector3dArray> triangles;
  for (const MeshFace& f : m.faces)
    for (size_t i = 2; i < f.size(); i++)
      triangles.push_back({ m.points[f[0]], m.points[f[i-1]], m.points[f[i]] });
  return triangles;
}

std::string textSTL(const Lists& m, int digits = 9) {
  std::string s = "solid a name with facet in it\n";
  for (const Vector3dArray& t : trianglesOf(m)) {
    s += "  facet normal nan 0 0\n    outer loop\n";
    for (const Vector3d& p : t) s += "      vertex " + number(p[0], digits) + " " + number(p[1], digits) + " " + number(p[2], digits) + "\n";
    s += "    endloop\n  endfacet\n";
  }
  return s + "endsolid a name\n";
}

std::string binarySTL(const Lists& m, std::string header = "made by a test") {
  header.resize(80);
  const std::vector<Vector3dArray> triangles = trianglesOf(m);
  std::string s = header + bytes(uint32_t(triangles.size()));
  for (const Vector3dArray& t : triangles) {
    s += std::string(12, '\0');
    for (const Vector3d& p : t) for (int i = 0; i < 3; i++) s += bytes(float(p[i]));
    s += std::string(2, '\7');
  }
  return s;
}

// With values around those that count, which a reader has to skip
std::string anyPLY(const Lists& m, const std::string& format, const std::string& lineEnd = "\n") {
  const bool text = format == "ascii", big = format == "binary_big_endian";
  std::string s;
  const std::string header[] = { "ply", "format " + format + " 1.0", "comment element vertex 99", "obj_info nothing",
    "element camera 1", "property double far", "property list uchar short view",
    "element vertex " + std::to_string(m.points.size()), "property uchar red", "property float x", "property double y",
    "property list ushort float weights", "property float z",
    "element face " + std::to_string(m.faces.size()), "property short flags", "property list uchar int vertex_indices", "property float area",
    "element edge 0", "property int vertex1", "end_header" };
  for (const std::string& line : header) s += line + lineEnd;
  if ( text ) s += "1.5 3 1 -2 3" + lineEnd;
  else s += bytes(1.5, big) + bytes(uint8_t(3)) + bytes(int16_t(1), big) + bytes(int16_t(-2), big) + bytes(int16_t(3), big);
  int n = 0;
  for (const Vector3d& p : m.points) {
    const int weights = n++ % 3;
    if ( text ) {
      s += "200 " + number(p[0]) + " " + number(p[1]) + " " + std::to_string(weights);
      for (int i = 0; i < weights; i++) s += " 0.5";
      s += " " + number(p[2]) + lineEnd;
    } else {
      s += bytes(uint8_t(200)) + bytes(float(p[0]), big) + bytes(double(p[1]), big) + bytes(uint16_t(weights), big);
      for (int i = 0; i < weights; i++) s += bytes(0.5f, big);
      s += bytes(float(p[2]), big);
    }
  }
  for (const MeshFace& f : m.faces) {
    if ( text ) {
      s += "-7 " + std::to_string(f.size());
      for (long long p : f) s += " " + std::to_string(p);
      s += " 0.25" + lineEnd;
    } else {
      s += bytes(int16_t(-7), big) + bytes(uint8_t(f.size()));
      for (long long p : f) s += bytes(int32_t(p), big);
      s += bytes(0.25f, big);
    }
  }
  return s;
}

std::string anyOFF(const Lists& m) {
  std::string s = "COFF # colours\n# a comment\n\n" + std::to_string(m.points.size()) + " " + std::to_string(m.faces.size()) + " 0 # counts\n";
  for (const Vector3d& p : m.points) s += number(p[0]) + " " + number(p[1]) + "\t" + number(p[2]) + " 1 0 0 1\n#\n";
  for (const MeshFace& f : m.faces) {
    s += std::to_string(f.size());
    for (long long p : f) s += " " + std::to_string(p);
    s += "  0.5 0.5 1 # blue\n";
  }
  return s;
}

// Reads a file as File > Open does. Says so if the text can't be read.
void open(DLFLObject& o, MeshFile::Type type, const std::string& contents, const std::string& what) {
  MeshFile::Mesh mesh;
  const std::string error = MeshFile::parse(type, contents, mesh);
  check(error.empty(), what + ": " + error);
  if ( error.empty() ) check(buildMesh(o, mesh.points, mesh.faces).ok(), what + ": parse() accepts what buildMesh() doesn't");
}

void checkCube(MeshFile::Type type, const std::string& contents, const std::string& what) {
  DLFLObject o;
  open(o, type, contents, what);
  if ( type == MeshFile::STL ) checkCounts(o, 8, 18, 12, what);
  else checkCounts(o, 8, 12, 6, what);
  checkMesh(o, what);
  check(countOpenEdges(o) == 0, what + ": open edges");
  // The sides of the cube are 1 long
  check(std::fabs(signedVolume(o) - 6) < 1e-4, what + ": the shape is wrong");
}

void checkRefused(MeshFile::Type type, const std::string& contents, const std::string& text) {
  MeshFile::Mesh mesh;
  const std::string error = MeshFile::parse(type, contents, mesh);
  check(error.find(text) != std::string::npos, "expected \"" + text + "\", got \"" + error + "\"");
}

std::string replaced(std::string s, const std::string& from, const std::string& to) {
  const size_t at = s.find(from);
  if ( at == std::string::npos ) { fail("\"" + from + "\" is not in the test file"); return s; }
  return s.replace(at, from.size(), to);
}

// Cuts the file off at each length and changes its bytes. Whatever comes of
// it, nothing crashes, and what is accepted can be built.
void damage(MeshFile::Type type, const std::string& contents, const std::string& what) {
  const auto survive = [&](const std::string& damaged) {
    MeshFile::Mesh mesh;
    if ( !MeshFile::parse(type, damaged, mesh).empty() ) return;
    DLFLObject o;
    check(buildMesh(o, mesh.points, mesh.faces).ok(), what + ": parse() accepts what buildMesh() doesn't");
    check(std::isfinite(signedVolume(o)), what + ": a damaged file gives a model that can't be measured");
  };
  for (size_t size = 0; size < contents.size(); size++) survive(contents.substr(0, size));
  std::mt19937 random(27);
  const char bad[] = { '\0', '\n', '\r', ' ', '-', '9', 'e', '.', '\x7f', '\xff' };
  for (int i = 0; i < 6000; i++) {
    std::string s = contents;
    for (int n = 1 + int(random() % 3); n > 0; n--) {
      const size_t at = random() % s.size();
      switch ( random() % 4 ) {
      case 0: s[at] = char(random() % 256); break;
      case 1: s[at] = bad[random() % sizeof bad]; break;
      case 2: s.erase(at, 1 + random() % 8); break;
      default: s.insert(at, 1 + random() % 8, bad[random() % sizeof bad]);
      }
      if ( s.empty() ) break;
    }
    survive(s);
  }
}

typedef std::function<void(DLFLObject&)> Operation;

// Each place for extra numbers, where the curved patches leave theirs, gets one of its own
void fillExtraNumbers(DLFLObject& o) {
  double n = 1000;
  const auto next = [&n]() { n += 1; return Vector3d(n, -2*n, 0.5*n); };
  for (auto v = o.beginVertex(); v != o.endVertex(); ++v) { (*v)->setAuxCoords(next()); (*v)->setAuxNormal(next()); }
  for (auto e = o.beginEdge(); e != o.endEdge(); ++e) { (*e)->setAuxCoords(next()); (*e)->setAuxNormal(next()); }
  for (auto f = o.beginFace(); f != o.endFace(); ++f) {
    (*f)->setAuxCoords(next()); (*f)->setAuxNormal(next());
    DLFLFaceVertexPtrArray corners;
    (*f)->getCorners(corners);
    for (DLFLFaceVertexPtr c : corners) { c->setAuxCoords(next()); c->setAuxNormal(next()); c->setDS2Coords(next(), next(), next(), next()); }
  }
}

// The points of all faces in their order, with every digit
std::vector<double> numbersOf(DLFLObject& o) {
  std::vector<double> numbers;
  for (auto f = o.beginFace(); f != o.endFace(); ++f) {
    DLFLFaceVertexPtrArray corners;
    (*f)->getCorners(corners);
    numbers.push_back(double(corners.size()));
    for (DLFLFaceVertexPtr c : corners) for (int i = 0; i < 3; i++) numbers.push_back(c->getVertexCoords()[i]);
  }
  return numbers;
}

// On closed models; open_edges_tests has those with open edges
void runOnModels(bool keepsTopology, bool onEmpty, const Operation& op) {
  if ( onEmpty ) {
    printf("  empty mesh\n"); fflush(stdout);
    DLFLObject empty;
    op(empty);
    checkMesh(empty, "empty mesh");
  }
  for (const char* name : models) {
    Mesh m = load(name);
    Counts before = countsOf(*m);
    printf("  %s\n", name); fflush(stdout);
    srand(27);
    op(*m);
    checkMesh(*m, name);
    // What the curved patches have left in the model, or not, changes nothing
    Mesh filled = load(name);
    fillExtraNumbers(*filled);
    srand(27);
    op(*filled);
    check(numbersOf(*m) == numbersOf(*filled), std::string(name) + ": the result depends on numbers that are left over");
    if ( keepsTopology )
      check(euler(countsOf(*m)) == euler(before),
            std::string(name) + ": topology changed from " + text(before) + " to " + text(countsOf(*m)));
  }
}

// The largest distance from the origin along an axis
double extentOf(DLFLObject& o) {
  double e = 0;
  for (auto v = o.beginVertex(); v != o.endVertex(); ++v)
    for (int i = 0; i < 3; i++) e = std::max(e, std::fabs((*v)->coords[i]));
  return e;
}

// The model, so large and there
Mesh loadAt(const std::string& name, double size, const Vector3d& place = Vector3d()) {
  Mesh m = load(name == "large" ? "cube.obj" : name);
  if ( name == "large" ) for (int i = 0; i < 3; i++) catmullClarkSubdivide(m.get());
  const double factor = size/extentOf(*m);
  for (auto v = m->beginVertex(); v != m->endVertex(); ++v) (*v)->coords = (*v)->coords*factor + place;
  m->computeNormals();
  return m;
}

// Columns of so many sides: at each size the same, a closed model, and one column for each
// edge. They were lost or damaged when the model was small or large. Size 1 comes first.
void testColumns(int sides, const std::vector<const char*>& names, const std::vector<double>& sizes) {
  for (const char* name : names)
    for (double thickness : { 0.03, 0.1 }) {
      Counts first = { 0, 0, 0 };
      double extent = 0;
      for (double size : sizes) {
        std::ostringstream what;
        what << name << ", " << sides << " sides, thickness " << thickness << ", size " << size;
        const Mesh m = loadAt(name, size);
        const Counts before = countsOf(*m);
        check(makeWireframeWithColumns(m.get(), thickness*size, sides), what.str() + ": not made");
        checkMesh(*m, what.str());
        check(countOpenEdges(*m) == 0, what.str() + ": not closed");
        const Counts now = countsOf(*m);
        if ( size == 1 ) {
          first = now;
          extent = extentOf(*m);
          check(now.v == 2*sides*before.e && euler(now) == 2*(before.v - before.e), what.str() + ": " + text(now));
        }
        check(text(now) == text(first), what.str() + ": " + text(now) + " instead of " + text(first));
        check(std::fabs(extentOf(*m)/size - extent) < 1e-6, what.str() + ": not as large");
      }
    }
}

void testColumns(int sides) {
  testColumns(sides, { "tetrahedron.obj", "cube.obj", "octahedron.obj", "dodecahedron.obj", "icosahedron.obj", "soccerball.obj" },
              { 1, 0.001, 0.01, 0.1, 10, 100, 1e3, 1e4, 1e5, 1e6 });
}

void testLargeColumns(int sides) { testColumns(sides, { "large" }, { 1, 0.001, 1e3, 1e6 }); }

DLFLFacePtr firstFace(DLFLObject& o) { return *o.beginFace(); }

typedef std::map<std::string, std::function<void()> > Tests;

#define TEST(name) tests[#name] = []()
#define OP(name, keepsTopology, call) \
  tests[#name] = []() { runOnModels(keepsTopology, true, [](DLFLObject& o) { call; }); }
#define FACE_OP(name, keepsTopology, call) \
  tests[#name] = []() { runOnModels(keepsTopology, false, [](DLFLObject& o) { call; }); }

const bool SAME = true, CHANGES = false;

void addTests(Tests& tests) {
  TEST(load_all) {
    const char* const large[] = { "donuthexa3.obj", "genus3hexa3.obj" };
    for (const char* name : models) checkMesh(*load(name), name);
    for (const char* name : large) checkMesh(*load(name), name);
    for (const char* name : damaged) load(name);
    checkCounts(*load("cube.obj"), 8, 12, 6, "cube");
    checkCounts(*load("dodecahedron.obj"), 20, 30, 12, "dodecahedron");
    checkCounts(*load("soccerball.obj"), 60, 90, 32, "soccerball");
    checkCounts(*load("soccerballdual.obj"), 32, 90, 60, "soccerballdual");
  };

  // A file with points only, as File > Save Patches writes them: the vertices
  // have no corners
  TEST(points_only) {
    {
      std::ofstream file("points.obj");
      file << "g patches\nv 0 0 0\nv 1 0 0\nv 0 1 0\ncstype bezier\ndeg 3 3\nend\n";
    }
    Mesh m( readObjectFile("points.obj") );
    if ( !m ) { fail("can't read points.obj"); return; }
    checkCounts(*m, 3, 0, 0, "points only");
    for (auto it = m->beginVertex(); it != m->endVertex(); ++it) {
      DLFLFaceVertexPtrArray corners;
      Vector3dArray coords;
      (*it)->getOrderedCorners(corners);
      (*it)->getOrderedCornerAuxCoords(coords);
      check(corners.empty() && coords.empty(), "points only: a vertex has corners");
    }
  };

  // Every model, built again from its points and faces, is the same mesh
  TEST(build_models) {
    for (const char* name : models) {
      Mesh m = load(name);
      const Counts c = countsOf(*m);
      const Lists lists = listsOf(*m);
      DLFLObject o;
      const MeshReport r = buildMesh(o, lists.points, lists.faces);
      check(r.ok(), std::string(name) + ": " + r.error);
      check(r.openEdges == 0 && r.unusedPoints == 0 && r.splitPoints == 0, std::string(name) + ": not closed");
      checkCounts(o, c.v, c.e, c.f, name);
      checkMesh(o, name);
      check(countOpenEdges(o) == 0, std::string(name) + ": countOpenEdges");
    }
    const Lists cube = cubeLists();
    DLFLObject o;
    check(buildMesh(o, cube.points, cube.faces).ok(), "cube");
    checkCounts(o, 8, 12, 6, "cube");
    check(signedVolume(o) > 5.9 && signedVolume(o) < 6.1, "the faces of the cube look inwards");
    catmullClarkSubdivide(&o);
    checkCounts(o, 26, 48, 24, "Catmull-Clark on a built cube");
    checkMesh(o, "Catmull-Clark on a built cube");
  };

  TEST(build_open_edges) {
    const Lists sheet = sheetLists(2);
    DLFLObject o;
    const MeshReport r = buildMesh(o, sheet.points, sheet.faces);
    check(r.ok(), "sheet: " + r.error);
    check(r.openEdges == 8 && countOpenEdges(o) == 8, "a sheet of 2x2 squares has 8 open edges");
    checkCounts(o, 9, 12, 4, "sheet");
    // Every corner knows the edge that starts at it: also after an undo, and in
    // a model read from an OBJ file
    const auto checkCorners = [](DLFLObject& o, const std::string& what) {
      check(countOpenEdges(o) == 8, what + ": open edges");
      for (auto f = o.beginFace(); f != o.endFace(); ++f) {
        DLFLFaceVertexPtrArray corners;
        (*f)->getCorners(corners);
        for (DLFLFaceVertexPtr c : corners) {
          DLFLVertexPtr a, b;
          check(c->getEdgePtr() != NULL, what + ": a corner without an edge");
          if ( !c->getEdgePtr() ) continue;
          c->getEdgePtr()->getVertexPointers(a, b);
          const DLFLVertexPtr n = c->next()->vertex;
          check((a == c->vertex && b == n) || (b == c->vertex && a == n), what + ": a corner has the edge of another");
        }
      }
    };
    checkCorners(o, "sheet");
    std::stringstream dlfl, obj, materials, none;
    o.writeDLFL(dlfl, materials);
    o.writeObject(obj, none, true, true);
    DLFLObject undone, read;
    undone.readDLFL(dlfl, materials);
    checkCorners(undone, "undone");
    read.readObject(obj, none);
    checkCorners(read, "OBJ");
    // One triangle on its own
    check(buildMesh(o, sheet.points, { {0,1,3} }).openEdges == 3, "a triangle has 3 open edges");
    checkCounts(o, 3, 3, 1, "triangle");
    // An edge that ends inside a face has both its sides there
    const MeshReport inside = buildMesh(o, { Vector3d(0,0,0), Vector3d(4,0,0), Vector3d(0,4,0), Vector3d(1,1,0) }, { {0,3,0,1,2}, {0,2,1} });
    check(inside.ok() && inside.openEdges == 0 && countOpenEdges(o) == 0, "an edge into a face: " + inside.error);
    checkMesh(o, "an edge into a face");
  };

  // A known fault, which File > Open warns of: at open edges, Catmull-Clark
  // makes faces on the side where there is none. 16 would be right.
  TEST(open_edges_catmull_clark) {
    DLFLObject o;
    buildMesh(o, sheetLists(2).points, sheetLists(2).faces);
    catmullClarkSubdivide(&o);
    check(o.num_faces() == 24, "Catmull-Clark on a sheet of 2x2 squares gives " + std::to_string(o.num_faces()) + " faces, not 24 as known");
  };

  // The models that come with TopMod27 have no open edges
  TEST(open_edges_of_the_models) {
    for (const char* name : models) check(countOpenEdges(*load(name)) == 0, std::string(name) + " has open edges");
    for (const char* name : damaged) printf("  %s: %d open edges\n", name, int(countOpenEdges(*load(name))));
  };

  // What is wrong is said, and the object stays as it was
  TEST(build_says_what_is_wrong) {
    const Lists cube = cubeLists();
    const double inf = std::numeric_limits<double>::infinity(), nan = std::numeric_limits<double>::quiet_NaN();
    DLFLObject o;
    buildMesh(o, cube.points, cube.faces);
    const std::string before = snapshot(o);
    const auto wrong = [&](const Vector3dArray& points, const MeshFaceArray& faces, const std::string& text) {
      const MeshReport r = buildMesh(o, points, faces);
      check(r.error.find(text) != std::string::npos, "expected \"" + text + "\", got \"" + r.error + "\"");
      check(DLFL::checkMesh(points, faces).error == r.error, "checkMesh says something else than buildMesh");
      check(snapshot(o) == before, "\"" + text + "\" changed the object");
    };
    const auto withFace = [&](const MeshFace& face) { MeshFaceArray f = cube.faces; f.push_back(face); return f; };
    const auto withPoint = [&](const Vector3d& point) { Vector3dArray p = cube.points; p[3] = point; return p; };
    wrong(cube.points, {}, "no faces");
    wrong({}, {}, "no faces");
    wrong({}, { {0,1,2} }, "there are no points");
    wrong(cube.points, withFace({0,1,8}), "Face 6 uses point 8, but the points are numbered 0 to 7");
    wrong(cube.points, withFace({0,-1,2}), "uses point -1");
    wrong(cube.points, withFace({0,1,std::numeric_limits<long long>::max()}), "uses point 9223372036854775807");
    wrong(cube.points, withFace({}), "Face 6 has 0 different points");
    wrong(cube.points, withFace({0,1}), "Face 6 has 2 different points");
    wrong(cube.points, withFace({0,1,0,1}), "Face 6 has 2 different points");
    wrong(cube.points, { {0,0,1,2} }, "Face 0 has point 0 twice in a row");
    wrong(cube.points, { {0,1,2,0} }, "Face 0 has point 0 twice in a row");
    wrong(cube.points, withFace({0,1,6}), "The edge between points 0 and 1 is used 3 times, by faces 0, 2 and 6");
    MeshFaceArray turned = cube.faces;
    std::reverse(turned[1].begin(), turned[1].end());
    wrong(cube.points, turned, "go around in opposite directions");
    wrong(withPoint(Vector3d(nan, 0, 0)), cube.faces, "Point 3 has a coordinate that is not a number");
    wrong(withPoint(Vector3d(0, inf, 0)), cube.faces, "Point 3 has a coordinate that is not a number");
    wrong(withPoint(Vector3d(0, 0, 1e200)), cube.faces, "Point 3 is too far away");
  };

  // Two tetrahedra that touch in a point are two surfaces: each gets a vertex
  // of its own there. Points without a face are left out.
  TEST(build_touching_parts) {
    const Vector3dArray points = { Vector3d(9,9,9), Vector3d(0,0,0), Vector3d(1,0,0), Vector3d(0,1,0), Vector3d(0,0,1),
      Vector3d(-1,0,0), Vector3d(0,-1,0), Vector3d(0,0,-1) };
    const MeshFaceArray faces = { {1,3,2}, {1,2,4}, {2,3,4}, {1,4,3}, {1,5,6}, {1,7,5}, {5,7,6}, {1,6,7} };
    DLFLObject o;
    const MeshReport r = buildMesh(o, points, faces);
    check(r.ok(), r.error);
    check(r.openEdges == 0 && r.unusedPoints == 1 && r.splitPoints == 1, "the report of the two tetrahedra");
    checkCounts(o, 8, 12, 8, "two tetrahedra");
    checkMesh(o, "two tetrahedra");
    for (auto v = o.beginVertex(); v != o.endVertex(); ++v) {
      DLFLFaceVertexPtrArray corners;
      (*v)->getOrderedCorners(corners);
      check(corners.size() == 3, "the walk around a vertex misses a face");
    }
    // The same with open edges: two triangles
    const MeshReport open = buildMesh(o, points, { {1,2,3}, {1,5,6} });
    check(open.ok() && open.openEdges == 6 && open.splitPoints == 1 && open.unusedPoints == 3, "two triangles that touch");
    checkCounts(o, 6, 6, 2, "two triangles");
  };

  TEST(open_stl) {
    const Lists cube = cubeLists();
    const std::string text = textSTL(cube), binary = binarySTL(cube);
    checkCube(MeshFile::STL, text, "text");
    checkCube(MeshFile::STL, binary, "binary");
    checkCube(MeshFile::STL, binarySTL(cube, "solid with a misleading name"), "binary that starts with solid");
    checkCube(MeshFile::STL, textSTL({ cube.points, { cube.faces[0], cube.faces[1], cube.faces[2] } })
      + textSTL({ cube.points, { cube.faces[3], cube.faces[4], cube.faces[5] } }), "two solids in a file");
    std::string other = text;
    std::transform(other.begin(), other.end(), other.begin(), [](char c) { return char(c == '\n' ? '\r' : toupper(c)); });
    checkCube(MeshFile::STL, replaced(other, "NAN", "0"), "capitals and old line ends");
    // The export of the program, with a point in the middle of each face
    Mesh m = load("cube.obj");
    triangulateAllFaces(m.get());
    std::stringstream saved;
    m->writeSTL(saved);
    DLFLObject o;
    open(o, MeshFile::STL, saved.str(), "exported");
    checkCounts(o, 14, 36, 24, "exported");
    checkMesh(o, "exported");
    // It writes the same triangles when the faces are cut up only in the file
    std::stringstream cut;
    load("cube.obj")->writeSTL(cut);
    DLFLObject same;
    open(same, MeshFile::STL, cut.str(), "exported from quads");
    checkCounts(same, 14, 36, 24, "exported from quads");
    checkMesh(same, "exported from quads");
    check(signedVolume(same) > 0, "exported from quads: looks inwards");

    checkRefused(MeshFile::STL, "", "empty");
    checkRefused(MeshFile::STL, "solid nothing\nendsolid nothing\n", "no triangles");
    checkRefused(MeshFile::STL, binary.substr(0, 84), "cut off");
    checkRefused(MeshFile::STL, binary.substr(0, binary.size()-1), "cut off");
    checkRefused(MeshFile::STL, binary + "x", "it has 685 bytes, but a binary one with 12 triangles has 684");
    checkRefused(MeshFile::STL, binary.substr(0, 80) + "\xff\xff\xff\xff" + binary.substr(84), "4294967295 triangles");
    checkRefused(MeshFile::STL, text.substr(0, text.size() - 30), "cut off");
    checkRefused(MeshFile::STL, replaced(text, "vertex 0", "vertex nan"), "Line 4: \"nan\" is not a number");
    checkRefused(MeshFile::STL, replaced(text, "vertex 0", "vertex 1e999"), "\"1e999\" is not a number");
    checkRefused(MeshFile::STL, replaced(text, "vertex 0", "vertex 1e250"), "too far away");
    checkRefused(MeshFile::STL, replaced(text, "vertex 0", "vertex 0,5"), "\"0,5\" is not a number");
    checkRefused(MeshFile::STL, replaced(text, "endloop", "vertex 1"), "is not a number");
    std::string infinite = binary;
    infinite.replace(84 + 12, 4, bytes(std::numeric_limits<float>::infinity()));
    checkRefused(MeshFile::STL, infinite, "Triangle 1 has a coordinate that is not a number");
  };

  // Points that differ only by rounding are one point, but the details of a
  // model stay
  TEST(open_stl_joins_points) {
    Lists cube = cubeLists();
    // Away from 0, where numbers have fewer digits after the point
    for (Vector3d& p : cube.points) p += Vector3d(1000, -2000, 0.5);
    std::vector<Vector3dArray> triangles = trianglesOf(cube);
    std::mt19937 random(27);
    for (double by : { 1e-3, 1e-1 }) {
      std::string text = "solid\n";
      Lists soup;
      for (const Vector3dArray& t : triangles) {
        text += "facet normal 0 0 1\nouter loop\n";
        for (Vector3d p : t) {
          for (int i = 0; i < 3; i++) p[i] += by * (int(random() % 3) - 1);
          text += "vertex " + number(p[0], 12) + " " + number(p[1], 12) + " " + number(p[2], 12) + "\n";
        }
        text += "endloop\nendfacet\n";
      }
      DLFLObject o;
      open(o, MeshFile::STL, text + "endsolid\n", "rounded");
      if ( by < 2e-3 ) checkCounts(o, 8, 18, 12, "rounded");
      check((countOpenEdges(o) == 0) == (by < 2e-3), "rounded: open edges");
    }
    // Binary numbers, one step up or down
    std::string binary = binarySTL(cube);
    for (size_t t = 0; t < 12; t++)
      for (int c = 0; c < 9; c++) binary[84 + 50*t + 12 + 4*c] = char(binary[84 + 50*t + 12 + 4*c] ^ (random() % 2));
    DLFLObject o;
    open(o, MeshFile::STL, binary, "rounded, binary");
    checkCounts(o, 8, 18, 12, "rounded, binary");
    checkMesh(o, "rounded, binary");

    // A closed model with a detail smaller than that keeps it
    Lists thin = cubeLists();
    for (int i = 4; i < 8; i++) thin.points[i][2] = 1e-7;
    open(o, MeshFile::STL, textSTL(thin), "a very thin box");
    checkCounts(o, 8, 18, 12, "a very thin box");
    // Triangles that are only lines go, and their neighbours meet
    std::string lines = textSTL(cubeLists());
    lines = replaced(lines, "facet normal", "facet normal 0 0 1 outer loop vertex 0 0 0 vertex 1 1 0 vertex 0 0 0 endloop endfacet facet normal");
    checkCube(MeshFile::STL, lines, "with a triangle that is a line");
    // -0 is 0
    checkCube(MeshFile::STL, replaced(textSTL(cubeLists()), "vertex 0 0 0", "vertex -0 0 -0.0e5"), "minus zero");
    // A sheet stays open
    open(o, MeshFile::STL, textSTL(sheetLists(2)), "a sheet");
    checkCounts(o, 9, 16, 8, "a sheet");
    check(countOpenEdges(o) == 8, "a sheet has 8 open edges");
  };

  // The surface around part of a grid. Random numbers give every kind of cell,
  // next to every other.
  TEST(grid_surface) {
    std::mt19937 random(5);
    for (int run = 0; run < 24; run++) {
      const std::string what = "random grid " + std::to_string(run);
      Shapes::Grid grid;
      grid.nx = 9 + size_t(run % 3); grid.ny = 14; grid.nz = 10;
      grid.cell = 0.25;
      grid.position = Vector3d(-3, 7, 1);
      const double share = 0.1 + 0.8*(run % 8)/7;
      for (size_t z = 0; z < grid.nz; z++)
        for (size_t y = 0; y < grid.ny; y++)
          for (size_t x = 0; x < grid.nx; x++) {
            const bool outside = x == 0 || y == 0 || z == 0 || x == grid.nx-1 || y == grid.ny-1 || z == grid.nz-1;
            const double value = double(random())/4294967296.0;
            grid.values.push_back(outside ? value : value < share ? -1 - value : value);
          }
      for (const Shapes::Parts parts : { Shapes::AllParts, Shapes::OuterParts, Shapes::LargestPart }) {
        Shapes::Surface surface, again;
        check(Shapes::gridSurface(grid, surface, parts).empty(), what + ": an error");
        Shapes::gridSurface(grid, again, parts);
        check(surface.faces == again.faces, what + ": not the same twice");
        for (const Vector3d& p : surface.points)
          for (int k = 0; k < 3; k++) {
            const double steps = (p[k] - grid.position[k])/grid.cell;
            check(steps > 0 && steps < double(k == 0 ? grid.nx : k == 1 ? grid.ny : grid.nz) - 1, what + ": a point outside the grid");
          }
        DLFLObject o;
        const MeshReport report = buildMesh(o, surface.points, surface.faces);
        check(report.ok(), what + ": " + report.error);
        check(report.openEdges == 0, what + ": open edges");
        check(report.unusedPoints == 0 && report.splitPoints == 0, what + ": wrong points");
        checkMesh(o, what);
        double volume = 0;
        for (const MeshFace& f : surface.faces)
          for (size_t i = 1; i + 1 < f.size(); i++)
            volume += surface.points[size_t(f[0])] * (surface.points[size_t(f[i])] % surface.points[size_t(f[i+1])]);
        check(volume > 0, what + ": it looks inwards");
      }
    }

    // A box with a hollow, and a small box beside it
    Shapes::Grid grid;
    grid.nx = 12; grid.ny = grid.nz = 7;
    for (size_t i = 0; i < 12*7*7; i++) {
      const int x = int(i % 12), y = int(i/12 % 7), z = int(i/84);
      const bool box = x >= 1 && x <= 5 && y >= 1 && y <= 5 && z >= 1 && z <= 5;
      const bool hollow = x == 3 && y == 3 && z == 3;
      grid.values.push_back((box && !hollow) || (x == 9 && y == 3 && z == 3) ? -1 : 1);
    }
    Shapes::Surface surface;
    Shapes::gridSurface(grid, surface);
    const size_t all = surface.faces.size();
    check(all == 152 + 8 + 8, "the faces of the boxes");
    Shapes::gridSurface(grid, surface, Shapes::OuterParts);
    check(surface.faces.size() == all - 8, "the hollow is still there");
    Shapes::gridSurface(grid, surface, Shapes::LargestPart);
    check(surface.faces.size() == all - 16, "the small box is still there");

    // What is wrong with a grid, and then there is no surface
    const auto wrong = [&](const std::function<void(Shapes::Grid&)>& change, const std::string& text) {
      Shapes::Grid other = grid;
      change(other);
      const std::string error = Shapes::gridSurface(other, surface);
      check(error.find(text) != std::string::npos, "\"" + error + "\" doesn't say \"" + text + "\"");
      check(surface.faces.empty() && surface.points.empty(), text + ": a surface all the same");
    };
    wrong([](Shapes::Grid& g) { g.values.pop_back(); }, "there are 587");
    wrong([](Shapes::Grid& g) { g.nx = 2; }, "at least 3");
    wrong([](Shapes::Grid& g) { g.nx = g.ny = g.nz = size_t(1) << 62; }, "needs as many values");
    wrong([](Shapes::Grid& g) { g.cell = 0; }, "more than 0");
    wrong([](Shapes::Grid& g) { g.values[200] = std::numeric_limits<double>::quiet_NaN(); }, "Value 200 is not a number");
    wrong([](Shapes::Grid& g) { g.values[3] = -1; }, "Value 3, on the outside of the grid");
    wrong([](Shapes::Grid& g) { g.position[1] = std::numeric_limits<double>::infinity(); }, "position");
  };

  // One closed surface around lines, whatever way they meet
  TEST(tubes) {
    const auto line = [](Vector3d a, Vector3d b, double r, double s) {
      Shapes::Line l;
      l.start = a; l.end = b; l.startRadius = r; l.endRadius = s;
      return l;
    };
    const auto parts = [](const Shapes::Surface& surface) {
      std::vector<size_t> part(surface.points.size());
      for (size_t i = 0; i < part.size(); i++) part[i] = i;
      const std::function<size_t(size_t)> root = [&part](size_t p) { while (part[p] != p) p = part[p] = part[part[p]]; return p; };
      size_t count = part.size();
      for (const MeshFace& f : surface.faces)
        for (long long p : f) if ( root(size_t(p)) != root(size_t(f[0])) ) { part[root(size_t(p))] = root(size_t(f[0])); count--; }
      return count;
    };
    const auto make = [&](const std::vector<Shapes::Line>& lines, double cell, double blend, size_t pieces, const std::string& what) {
      Shapes::Surface surface;
      const std::string error = Shapes::tubes(lines, cell, blend, surface);
      check(error.empty(), what + ": " + error);
      DLFLObject o;
      const MeshReport report = buildMesh(o, surface.points, surface.faces);
      check(report.ok() && report.openEdges == 0 && report.splitPoints == 0, what + ": not closed " + report.error);
      checkMesh(o, what);
      if ( pieces ) check(parts(surface) == pieces, what + ": " + std::to_string(parts(surface)) + " parts");
      double volume = 0;
      for (const MeshFace& f : surface.faces)
        for (size_t i = 1; i + 1 < f.size(); i++)
          volume += surface.points[size_t(f[0])] * (surface.points[size_t(f[i])] % surface.points[size_t(f[i+1])])/6;
      return volume;
    };
    const auto close = [](double a, double b, double share, const std::string& what) {
      check(std::fabs(a - b) < share*b, what + ": " + std::to_string(a) + " instead of " + std::to_string(b));
    };
    const double pi = 3.14159265358979;
    const Vector3d o(0, 0, 0), x(1, 0, 0), y(0, 1, 0), z(0, 0, 1);

    // The volumes that a formula gives
    close(make({ line(o, o, 0.5, 0.5) }, 0.04, 0, 1, "ball"), pi/6, 0.02, "ball");
    const double bar = pi*0.04*2 + 4*pi/3*0.008;
    close(make({ line(-x, x, 0.2, 0.2) }, 0.02, 0, 1, "bar"), bar, 0.02, "bar");
    close(make({ line(-x, x, 0.3, 0.1) }, 0.02, 0, 1, "cone"), pi/3*2*(0.09 + 0.03 + 0.01) + 2*pi/3*(0.027 + 0.001), 0.03, "cone");
    close(make({ line(o, x*0.1, 0.5, 0.1) }, 0.04, 0, 1, "one ball in the other"), pi/6, 0.02, "one ball in the other");
    // In pieces, the rounding makes a straight bar no thicker
    close(make({ line(-x, -x*0.3, 0.2, 0.2), line(-x*0.3, x*0.4, 0.2, 0.2), line(x, x*0.4, 0.2, 0.2) }, 0.02, 0.15, 1, "in pieces"), bar, 0.02, "in pieces");
    // The same whatever the order and the direction, and twice the same line
    const Shapes::Line a = line(-x, x, 0.2, 0.15), b = line(-y, y, 0.1, 0.2), c = line(o, z, 0.12, 0.12);
    Shapes::Surface one, other;
    Shapes::tubes({ a, b, c }, 0.05, 0.1, one);
    Shapes::tubes({ c, a, b, a }, 0.05, 0.1, other);
    check(one.faces == other.faces, "the order of the lines matters");
    for (size_t i = 0; i < one.points.size() && i < other.points.size(); i++) check(norm(one.points[i] - other.points[i]) < 1e-12, "the order moves points");

    // Lines that meet and cross: no walls inside. The rounding adds a little.
    double last = 0;
    for (double blend : { 0.0, 0.05, 0.1, 0.3 }) {
      const double volume = make({ line(-x, x, 0.1, 0.1), line(-y, y, 0.1, 0.1), line(-z, z, 0.1, 0.1) }, 0.04, blend, 1, "a cross");
      check(volume > last && volume < 0.4, "the rounding of the cross");
      last = volume;
    }
    make({ line(-x, x, 0.1, 0.1), line(-x + y*0.5, x + y*0.5, 0.1, 0.1) }, 0.04, 0.05, 2, "two parts");
    // Eight balls that shut a hollow in
    std::vector<Shapes::Line> box;
    for (int i = 0; i < 6; i++) {
      Vector3d m = (i/2 == 0 ? x : i/2 == 1 ? y : z)*(i % 2 ? 1 : -1);
      box.push_back(line(m, m, 0.9, 0.9));
    }
    make(box, 0.1, 0, 1, "a hollow");
    // Many at random, as thin as they may be
    std::mt19937 random(3);
    const auto number = [&random]() { return double(random())/4294967296.0; };
    for (int run = 0; run < 12; run++) {
      std::vector<Shapes::Line> lines;
      for (int i = 0; i < 25; i++) {
        const Vector3d p(number(), number(), number()), q(number(), number(), number());
        lines.push_back(line(p, q, 0.04 + 0.1*number()*(run % 3), 0.04 + 0.1*number()*(run % 2)));
      }
      make(lines, 0.04, run % 4*0.03, 0, "random lines " + std::to_string(run));
      make({ lines[0] }, 0.04, 0, 1, "random line " + std::to_string(run));
    }

    const auto wrong = [&](const std::vector<Shapes::Line>& lines, double cell, double blend, const std::string& text) {
      const std::string error = Shapes::tubes(lines, cell, blend, one);
      check(error.find(text) != std::string::npos, "\"" + error + "\" doesn't say \"" + text + "\"");
      check(one.faces.empty(), text + ": a surface all the same");
    };
    wrong({}, 0.1, 0, "no lines");
    wrong({ a, line(o, x, 0.2, 0.05) }, 0.1, 0, "Line 1 is too thin for this grid: its radius is 0.05, and a cell 0.1. Use a radius of at least 0.1, or smaller cells");
    wrong({ line(o, x, 0, 1) }, 0.1, 0, "Line 0 has a radius that is not more than 0");
    wrong({ line(o, x*std::numeric_limits<double>::infinity(), 1, 1) }, 0.1, 0, "not a number");
    wrong({ a }, 0, 0, "The size of a cell");
    wrong({ a }, 0.1, -1, "The rounding");
    wrong({ line(-x*1e5, x*1e5 + y*1e5, 1, 1) }, 0.1, 0, "use larger cells");
  };

  // What a script says about its values, read without running it
  TEST(description) {
    using namespace Shapes;
    const std::string values = R"("values": [
        {"name": "n", "label": "Cells )" "\xc3\xa9" R"(", "type": "whole number", 'default': 1_0, "min": -2, "max": 1e2, "help": "How "  # a comment
            "many"},
        {"name": 'x', "label": "X", "type": "number", "default": .5, "min": -1.5e-3, "max": +2, "help": """a "b"
c\\\n"""},
        {"name": "way", "label": "Way", "type": "choice", "choices": ("a'b", 'c"d',), "default": 'c"d', "help": ''},
        {"name": "on", "label": "On", "type": "yes/no", "default": (True), "help": "",},
    ])";
    const std::string good = "GENERATOR = { \"group\": \"Growth\", 'help': 'All\\'s well', " + values + "}  # the end\nmake()\n";
    Description d;
    bool found = false;
    const auto read = [&](const std::string& script) { return readDescription(script, d, found); };
    for (const char* before : { "", "\xef\xbb\xbf# A script\n", "'''\nGENERATOR = 5\n'''\nimport x\n", "a = [\nGENERATOR == 1,\n\"]\", ')']\nr = r'\\\\'  \n",
                                "GENERATOR == 3\nGENERATORS = 4\nif a:\n  GENERATOR = 5\nb = 1 + \\\nGENERATOR\n" })
      for (const char* end : { "\n", "\r\n", "\r" }) {
        std::string script = before + good;
        for (size_t i = 0; (i = script.find('\n', i)) != std::string::npos; i += strlen(end)) script.replace(i, 1, end);
        const std::string error = read(script);
        check(error.empty() && found, "a good description after \"" + std::string(before) + "\": " + error);
        check(d.group == "Growth" && d.help == "All's well" && d.values.size() == 4, "the description");
        if ( d.values.size() != 4 ) return;
        const Value &n = d.values[0], &x = d.values[1], &way = d.values[2], &on = d.values[3];
        check(n.type == Value::WholeNumber && n.standard == 10 && n.least == -2 && n.most == 100 && n.help == "How many" && n.label == "Cells \xc3\xa9", "a whole number");
        check(x.type == Value::Number && x.standard == 0.5 && x.least == -0.0015 && x.most == 2, "a number");
        check(x.help == "a \"b\"" + std::string(end) + "c\\\n", "a text over lines");
        check(way.type == Value::Choice && way.choices == std::vector<std::string>({ "a'b", "c\"d" }) && way.standard == std::string("c\"d"), "a choice");
        check(on.type == Value::YesNo && on.standard == 1, "yes or no");
        const Settings standard = d.standard();
        check(standard.size() == 4 && standard.at("n") == 10, "the defaults");
        // What can be set
        check(n.check(-2).empty() && n.check(100).empty() && x.check(2).empty() && way.check(std::string("a'b")).empty() && on.check(0).empty(), "good settings");
        check(n.check(101) == "Cells \xc3\xa9 must be from -2 to 100, not 101", n.check(101));
        check(n.check(1.5) == "Cells \xc3\xa9 must be a whole number, not 1.5", n.check(1.5));
        check(x.check(-0.1) == "X must be from -0.0015 to 2, not -0.1", x.check(-0.1));
        check(!x.check(std::numeric_limits<double>::quiet_NaN()).empty() && !on.check(2).empty(), "bad settings");
        check(way.check(std::string("e")) == "Way must be \"a'b\" or \"c\"d\", not \"e\"", way.check(std::string("e")));
      }
    // None, and never a wrong one
    for (const char* script : { "", "GENERATOR", "import dlfl\ndlfl.dual()\n", "'''GENERATOR = {", "  GENERATOR = {}\n", "x = '\nGENERATOR = 1", "\\", "'\\", "GENERATOR\\" }) {
      check(read(script).empty() && !found, "a script without one: " + std::string(script));
      check(d.values.empty(), "values out of nothing");
    }

    const auto wrong = [&](const std::string& script, const std::string& text) {
      const std::string error = read(script);
      check(found && error.find(text) != std::string::npos, "\"" + error + "\" doesn't say \"" + text + "\"");
      check(d.values.empty() && d.group.empty(), text + ": a description all the same");
    };
    const auto change = [&](const std::string& what, const std::string& to, const std::string& text) {
      const size_t at = good.find(what);
      check(at != std::string::npos, "the test changes nothing: " + what);
      std::string script = good;
      script.replace(at, what.size(), to);
      wrong(script, text);
    };
    wrong("GENERATOR = 5\n", "GENERATOR is not a { }");
    wrong("GENERATOR = {}\n", "GENERATOR has no \"values\"");
    wrong("\n\nGENERATOR = {'values': [\n", "Line 4: a [ without its ]");
    wrong("\nGENERATOR = {'values': [\n]", "Line 3: a { without its }");
    wrong("GENERATOR = {'values': 5}", "\"values\" is not a list");
    wrong("GENERATOR = {'values': [5]}", "Value 1 is not a { }");
    wrong("GENERATOR = {'values': []} + 1", "Line 1: there is more after the end");
    wrong("GENERATOR = {'values': [], 'values': []}", "\"values\" is there twice");
    wrong("GENERATOR = {'values': 'abc", "Line 1: a text without an end");
    wrong("GENERATOR =", "the description has no end");
    wrong("GENERATOR = {'values': " + std::string(5000, '['), "too many brackets");
    change("Growth\"", "Growth\", \"grup\": 1", "GENERATOR has \"grup\", which isn't known");
    change("1_0", "SIZE", "Line 2: \"SIZE\" can't be read without running the script");
    change("1_0", "1.0.0", "Line 2: \"1.0.0\" is not a number");
    change("1_0", "5*2", "Line 2: a , or a } is missing");
    change("1_0", "2.5", "The default of Value 1 (\"n\") is wrong: Cells \xc3\xa9 must be a whole number, not 2.5");
    change("1_0", "101", "must be from -2 to 100, not 101");
    change("1_0", "True", "The default of Value 1 (\"n\") must be a number");
    change("1_0,", "10 # no comma\n", "Line 3: a , or a } is missing");
    change("\"min\": -2, ", "", "Value 1 (\"n\") has no \"min\"");
    change("\"min\": -2", "\"min\": -2.5", "must be whole numbers");
    change("\"min\": -2", "\"min\": 200", "is more than its max");
    change("\"label\"", "\"lable\"", "Value 1 (\"n\") has \"lable\", which isn't known. It can have \"name\", \"label\"");
    change("\"whole number\"", "\"int\"", "has the type \"int\". It must be \"number\", \"whole number\", \"choice\" or \"yes/no\"");
    change("'default'", "default", "Line 2: a name in quotes is missing");
    change("'x'", "'n'", "Value 2 (\"n\") has the name of an earlier one");
    change("'x'", "'a b'", "must be of the letters");
    change("\"X\"", "\"\"", "Value 2 (\"x\") has an empty label");
    change("\"X\"", "7", "The label of Value 2 (\"x\") must be a text");
    change("\\\\\\n", "\\x41", "a text with a \\");
    change("'c\"d', \"help\"", "'e', \"help\"", "The default of Value 3 (\"way\") is wrong: Way must be");
    change("'c\"d',)", "\"a'b\")", "has a choice twice");
    change("(\"a'b\", 'c\"d',)", "[]", "has no choices");
    change("(True)", "1", "must be True or False");
    change("(True)", "True, \"min\": 0", "which only numbers have");
    // Cut off anywhere it is read or refused, never more
    for (size_t i = 0; i < good.size(); i++) {
      read(good.substr(0, i));
      read(good.substr(0, i) + good.substr(i + 1));
    }
  };

  TEST(open_ply) {
    const Lists cube = cubeLists();
    for (const char* format : { "ascii", "binary_little_endian", "binary_big_endian" })
      for (const char* lineEnd : { "\n", "\r\n", "\r" }) checkCube(MeshFile::PLY, anyPLY(cube, format, lineEnd), format);
    const std::string text = anyPLY(cube, "ascii"), binary = anyPLY(cube, "binary_little_endian");
    checkCube(MeshFile::PLY, replaced(text, "vertex_indices", "vertex_index"), "vertex_index");
    // Faces first, and a first number that looks like a line end
    const std::string first = "ply\r\nformat binary_little_endian 1.0\r\nelement face 1\r\nproperty list uchar uint8 vertex_index\r\n"
      "element vertex 10\r\nproperty int8 x\r\nproperty int8 y\r\nproperty int8 z\r\nend_header\r\n";
    std::string body = "\x0a";
    for (char i = 0; i < 10; i++) body += i;
    for (int i = 0; i < 10; i++) { body += char(i); body += char(i*i); body += '\0'; }
    DLFLObject o;
    open(o, MeshFile::PLY, first + body, "faces first");
    checkCounts(o, 10, 10, 1, "faces first");

    checkRefused(MeshFile::PLY, "plywood\n", "not a PLY file");
    checkRefused(MeshFile::PLY, "ply\nformat ascii 1.0\nelement vertex 8\n", "cut off in its header");
    checkRefused(MeshFile::PLY, replaced(text, "ascii", "ebcdic"), "a line that can't be read: \"format ebcdic 1.0\"");
    checkRefused(MeshFile::PLY, replaced(text, "element vertex 8", "element vertex -8"), "element vertex -8");
    checkRefused(MeshFile::PLY, replaced(text, "element vertex 8", "element vertex 99999999999999999999"), "can't be read");
    checkRefused(MeshFile::PLY, replaced(text, "element vertex 8", "element vertex 999999999999999999"), "it can't hold 999999999999999999 elements");
    checkRefused(MeshFile::PLY, replaced(binary, "element vertex 8", "element vertex 4000000000"), "it can't hold 4000000000 elements");
    checkRefused(MeshFile::PLY, replaced(text, "property float x", "property float u"), "The points have no x");
    checkRefused(MeshFile::PLY, replaced(text, "vertex_indices", "nothing"), "The faces have no list of points");
    checkRefused(MeshFile::PLY, text.substr(0, text.size() - 8), "cut off");
    checkRefused(MeshFile::PLY, binary.substr(0, binary.size() - 1), "cut off");
    checkRefused(MeshFile::PLY, text + "1", "goes on after its last element");
    checkRefused(MeshFile::PLY, binary + "1", "goes on after its last element");
    checkRefused(MeshFile::PLY, replaced(text, "4 0 2 3 1", "4 0 2 3 8"), "Face 0 uses point 8");
    checkRefused(MeshFile::PLY, replaced(text, "4 0 2 3 1", "4 0 2 3 -1"), "Face 0 uses point -1");
    checkRefused(MeshFile::PLY, replaced(text, "4 0 2 3 1", "4000000000 0 2 3 1"), "can't hold a list of 4000000000");
    checkRefused(MeshFile::PLY, "ply\nformat ascii 1.0\nelement vertex 1\nproperty float x\nproperty float y\nproperty float z\nend_header\n0 0 0\n", "no faces, only points");
    // An element without values has nothing to read, however many there are
    checkCube(MeshFile::PLY, replaced(text, "element camera", "element nothing 999999999999999999\nelement camera"), "empty elements");
  };

  TEST(open_off) {
    const Lists cube = cubeLists();
    const std::string text = anyOFF(cube);
    checkCube(MeshFile::OFF, text, "colours and comments");
    checkCube(MeshFile::OFF, replaced(text, "COFF # colours\n", "OFF "), "the counts after OFF");
    checkCube(MeshFile::OFF, replaced(text, "COFF # colours\n", ""), "without OFF");
    checkCube(MeshFile::OFF, replaced(text, "8 6 0", "8 6"), "without the number of edges");
    checkCube(MeshFile::OFF, replaced(text, "COFF", "STCNOFF"), "STCNOFF");
    checkRefused(MeshFile::OFF, "hello\n", "not an OFF file");
    checkRefused(MeshFile::OFF, replaced(text, "COFF", "4OFF"), "not in 3D");
    checkRefused(MeshFile::OFF, replaced(text, "COFF", "OFF BINARY"), "Binary OFF files");
    checkRefused(MeshFile::OFF, replaced(text, "8 6 0", "8 7 0"), "cut off");
    checkRefused(MeshFile::OFF, replaced(text, "8 6 0", "8 5 0"), "goes on after its last face");
    checkRefused(MeshFile::OFF, replaced(text, "8 6 0", "8 99999999999 0"), "can't hold 8 points and 99999999999 faces");
    checkRefused(MeshFile::OFF, replaced(text, "8 6 0", "-8 6 0"), "can't hold -8 points");
    checkRefused(MeshFile::OFF, replaced(text, "4 0 2 3 1", "4 0 2 3 1.5"), "\"1.5\" is not a number");
    checkRefused(MeshFile::OFF, replaced(text, "4 0 2 3 1", "4000 0 2 3 1"), "a face can't have 4000 corners");
    checkRefused(MeshFile::OFF, replaced(text, "4 0 2 3 1  0.5 0.5 1", "6 0 2 3 1"), "a number is missing");
    checkRefused(MeshFile::OFF, replaced(text, "4 0 2 3 1", "4 0 2 3 0"), "Face 0 has point 0 twice in a row");
  };

  // Files that are cut off or changed anywhere give an error or a model, but
  // never a crash
  TEST(open_damaged) {
    const Lists cube = cubeLists();
    damage(MeshFile::STL, textSTL(cube), "text STL");
    damage(MeshFile::STL, binarySTL(cube), "binary STL");
    damage(MeshFile::PLY, anyPLY(cube, "ascii"), "text PLY");
    damage(MeshFile::PLY, anyPLY(cube, "binary_little_endian"), "binary PLY");
    damage(MeshFile::PLY, anyPLY(cube, "binary_big_endian"), "binary PLY, big-endian");
    damage(MeshFile::OFF, anyOFF(cube), "OFF");
  };

  // The same numbers in a system whose decimal point is a comma
  // What is written reads back as the same model, with the same numbers and the
  // faces as they were, and the model itself isn't touched
  TEST(export_ply_off) {
    const auto roundTrip = [](DLFLObject& o, MeshFile::Type type, size_t openEdges, const std::string& what) {
      const std::string before = snapshot(o);
      std::stringstream file;
      MeshFile::write(type, file, o);
      check(!file.fail(), what + ": not written");
      check(snapshot(o) == before, what + ": the export changed the model");
      DLFLObject back;
      open(back, type, file.str(), what);
      checkCounts(back, int(o.num_vertices()), int(o.num_edges()), int(o.num_faces()), what);
      if ( openEdges == 0 ) checkMesh(back, what);
      check(countOpenEdges(back) == openEdges, what + ": open edges");
      // The same corners in the same places, to the last digit
      std::vector<std::vector<double>> corners[2];
      const DLFLObject* both[] = { &o, &back };
      for (int i = 0; i < 2; i++)
        for (DLFLFacePtr f : both[i]->getFaceList()) {
          Vector3dArray points;
          f->getVertexCoords(points);
          std::vector<double> face;
          for (const Vector3d& p : points) for (int k = 0; k < 3; k++) face.push_back(p[k]);
          corners[i].push_back(face);
        }
      check(corners[0] == corners[1], what + ": other faces");
      return file.str();
    };
    for (const MeshFile::Type type : { MeshFile::PLY, MeshFile::OFF }) {
      const std::string name = type == MeshFile::PLY ? "PLY " : "OFF ";
      for (const char* model : { "cube.obj", "dodecahedron.obj", "soccerball.obj" }) roundTrip(*load(model), type, 0, name + model);
      // Coordinates with all their digits, very small and very large ones
      Lists lists = cubeLists();
      for (Vector3d& p : lists.points) p = p / 3.0 + Vector3d(1e-17, 0.1, -1e20);
      lists.points[0] = Vector3d(-1.0/7.0, 1.2345678901234567e-30, 9.87654321e40);
      DLFLObject numbers;
      check(buildMesh(numbers, lists.points, lists.faces).ok(), "the numbers can't be built");
      roundTrip(numbers, type, 0, name + "numbers");
      DLFLObject sheet;
      buildMesh(sheet, sheetLists(3).points, sheetLists(3).faces);
      roundTrip(sheet, type, 12, name + "sheet");
      // More corners than a uchar holds
      Lists disc;
      disc.faces.resize(1);
      for (int i = 0; i < 300; i++) {
        disc.points.push_back(Vector3d(cos(i*3.14159265358979/150), sin(i*3.14159265358979/150), 0));
        disc.faces[0].push_back(i);
      }
      DLFLObject large;
      buildMesh(large, disc.points, disc.faces);
      roundTrip(large, type, 300, name + "300 corners");
      // In a language with a decimal comma and separators
      struct Comma : std::numpunct<char> {
        char do_decimal_point() const override { return ','; }
        char do_thousands_sep() const override { return '.'; }
        std::string do_grouping() const override { return "\3"; }
      };
      const std::string english = roundTrip(numbers, type, 0, name + "English");
      const std::locale before = std::locale::global(std::locale(std::locale::classic(), new Comma));
      std::ostringstream other;
      MeshFile::write(type, other, numbers);
      std::locale::global(before);
      check(other.str() == english, name + "differs by language");
    }
    std::ostringstream none;
    MeshFile::write(MeshFile::STL, none, *load("cube.obj"));
    check(none.fail() && none.str().empty(), "another type is written");
    check(!MeshFile::write("no such folder/cube.off", *load("cube.obj")), "a file that can't be written is reported as written");
  };

  TEST(open_in_every_language) {
    struct Comma : std::numpunct<char> {
      char do_decimal_point() const override { return ','; }
      char do_thousands_sep() const override { return '.'; }
      std::string do_grouping() const override { return "\3"; }
    };
    const std::locale before = std::locale::global(std::locale(std::locale::classic(), new Comma));
    for (const char* name : { "de_DE.UTF-8", "de-DE", "fr_FR.UTF-8" }) if ( setlocale(LC_ALL, name) ) break;
    // A cube from 0.5 to 1.5, which "0" and "1" can't be taken for, and
    // numbers with more digits than a double has
    Lists cube = cubeLists();
    for (Vector3d& p : cube.points) p += Vector3d(0.5, 0.5, 0.5);
    checkCube(MeshFile::STL, textSTL(cube), "STL");
    checkCube(MeshFile::PLY, anyPLY(cube, "ascii"), "PLY");
    checkCube(MeshFile::OFF, anyOFF(cube), "OFF");
    const std::pair<const char*, double> numbers[] = { { "0.1234567890123456789012345", 0.1234567890123456789012345 },
      { "1234567.0625e-3", 1234.5670625 }, { "+.5", 0.5 }, { "-3.", -3 }, { "6.02214076e+23", 6.02214076e+23 },
      { "1.7976931348623157e-290", 1.7976931348623157e-290 }, { "1e-999", 0 }, { "0e99999999999999999999", 0 },
      { "123456789012345678901234567890", 1.2345678901234568e29 }, { "0.000000000000000000000000000001", 1e-30 } };
    for (const auto& n : numbers) {
      MeshFile::Mesh mesh;
      const std::string error = MeshFile::parse(MeshFile::OFF, std::string("OFF 3 1 0\n") + n.first + " 0 0\n1 0 0\n0 1 0\n3 0 1 2\n", mesh);
      check(error.empty() && mesh.points[0][0] == n.second, std::string(n.first) + " is read as another number " + error);
    }
    setlocale(LC_ALL, "C");
    std::locale::global(before);
  };

  // A vertex on its own, as createPointSphere makes it, can be removed again.
  // Its one corner counted as an edge, so that nothing was removed.
  TEST(remove_point_sphere) {
    DLFLObject o;
    DLFLFaceVertexPtr a = o.createPointSphere(Vector3d(0, 0, 0));
    o.createPointSphere(Vector3d(1, 0, 0));
    checkCounts(o, 2, 0, 2, "two point spheres");
    o.removePointSphere(a);
    checkCounts(o, 1, 0, 1, "one removed");
  };

  // The walk around a vertex, used for the patches. In the damaged models it used
  // to go on until the memory ran out, which crashed the program on opening them.
  TEST(walk_around_vertices) {
    std::vector<const char*> names(std::begin(models), std::end(models));
    names.insert(names.end(), std::begin(damaged), std::end(damaged));
    for (const char* name : names) {
      Mesh m = load(name);
      const bool sound = std::find(std::begin(damaged), std::end(damaged), std::string(name)) == std::end(damaged);
      for (auto it = m->beginVertex(); it != m->endVertex(); ++it) {
        DLFLVertexPtr v = *it;
        DLFLFaceVertexPtrArray corners;
        Vector3dArray coords;
        v->getOrderedCorners(corners);
        v->getOrderedCornerAuxCoords(coords);
        check(corners.size() <= v->valence(), std::string(name) + ": walk around a vertex is too long");
        check(coords.size() == corners.size(), std::string(name) + ": the two walks around a vertex differ");
        for (DLFLFaceVertexPtr c : corners)
          check(c->vertex == v, std::string(name) + ": walk around a vertex left it");
        if ( sound )
          check(corners.size() == v->valence() && std::set<DLFLFaceVertexPtr>(corners.begin(), corners.end()).size() == corners.size(),
                std::string(name) + ": walk around a vertex misses corners");
      }
      // One step around the vertex, from every corner. In the damaged models this
      // crashed the release build.
      for (auto it = m->beginFace(); it != m->endFace(); ++it) {
        DLFLFaceVertexPtr head = (*it)->front(), c = head;
        if ( !head ) continue;
        do {
          DLFLFaceVertexPtr n = c->vnext(), p = c->vprev();
          check(n != NULL && p != NULL, std::string(name) + ": no corner next to a corner");
          if ( sound && n && p )
            check(n->vertex == c->vertex && p->vertex == c->vertex && n->vprev() == c,
                  std::string(name) + ": the corners next to a corner are wrong");
          c = c->next();
        } while ( c != head );
      }
    }
  };

  // A face needs points. Without any, this used to follow an uninitialized
  // pointer.
  TEST(create_face_without_points) {
    DLFLObject o;
    check(o.createFace(Vector3dArray()).empty(), "a face made from no points");
    checkCounts(o, 0, 0, 0, "no points");
  };

  TEST(find_by_id) {
    Mesh m = load("cube.obj");
    // checkMesh covers finding what exists; this is about what doesn't
    check(m->findFace(4000000000u) == NULL, "findFace for an unknown ID");
    check(m->findEdge(4000000000u) == NULL, "findEdge for an unknown ID");
    check(m->findFaceVertex(4000000000u) == NULL, "findFaceVertex for an unknown ID");
    DLFLFaceVertexPtr corner = firstFace(*m)->front();
    uint id = corner->getID();
    check(m->findFaceVertex(id) == corner, "findFaceVertex");
    // Scripts keep a corner by its ID across edits that change the faces
    insertEdge(m.get(), corner, corner->next()->next());
    check(m->findFaceVertex(id) == corner, "findFaceVertex after an edit");
    checkMesh(*m, "after insertEdge");
  };

  TEST(save_and_reload) {
    const char* const types[] = { "obj", "dlfl" };
    for (const char* name : models) {
      for (const char* type : types) {
        Mesh m = load(name);
        std::string file = std::string("saved_") + type + "." + type;
        std::string what = std::string(name) + " as " + type;
        check(writeObjectFile(m.get(), file.c_str()), what + ": save reported a failure");
        Mesh again( readObjectFile(file.c_str()) );
        if ( !again ) { fail(what + ": can't reload"); continue; }
        Counts c = countsOf(*m);
        checkCounts(*again, c.v, c.e, c.f, what);
        checkMesh(*again, what);
      }
    }
    Mesh m = load("cube.obj");
    check(writeObjectFile(m.get(), "saved.stl"), "save as stl");
    check(writeObjectFile(m.get(), "saved.m"), "save as m");
    check(!writeObjectFile(m.get(), "no_such_directory/saved.obj"), "save to a missing directory");
    check(!writeObjectFile(m.get(), "saved.xyz"), "save as an unknown type");
    check(!writeObjectFile(m.get(), "saved"), "save without a type");
    check(readObjectFile("no_such_file.obj") == NULL, "read a missing file");
  };

  // As few digits as give back every bit, and a point in every language
  TEST(number_text) {
    const auto written = [](double n) { return std::string(NumberText(n).view()); };
    const std::pair<double, const char*> numbers[] = { { 0.5, "0.5" }, { 0, "0" }, { 1, "1" }, { -2.25, "-2.25" }, { 0.1, "0.1" },
      { 1/3.0, "0.3333333333333333" }, { 100000, "100000" }, { 1e6, "1000000" }, { 0.0001, "0.0001" }, { 0.00001, "1e-05" },
      { 1234.5678, "1234.5678" }, { 1e20, "1e+20" } };
    for (const auto& n : numbers) check(written(n.first) == n.second, std::string(n.second) + " is written as " + written(n.first));
    check(std::string(NumberText(size_t(1234567)).view()) == "1234567" && std::string(NumberText(-12).view()) == "-12", "whole numbers");
    std::ostringstream o;
    o.precision(2);
    o << std::fixed << NumberText(1234.5678) << ' ' << Vector3d(1/3.0, 0.5, 1e6) << Vector2d(1234.5678, 0);
    check(o.str() == "1234.5678 [0.3333333333333333 0.5 1000000][1234.5678 0]", "on a stream with settings: " + o.str());
    // Any number that there is
    std::mt19937_64 random(1);
    std::vector<double> any = { -0.0, std::numeric_limits<double>::max(), std::numeric_limits<double>::lowest(), std::numeric_limits<double>::min(), 9007199254740993.0 };
    while (any.size() < 100000) {
      const uint64_t bits = random();
      double n;
      memcpy(&n, &bits, sizeof n);
      if ( std::isfinite(n) ) any.push_back(n);
      any.push_back(double(random())/1e19 - 0.9); // as in a model
    }
    for (double n : any) {
      const std::string text = written(n);
      std::istringstream in(text);
      in.imbue(std::locale::classic());
      double back = 1, read = 1;
      check(in >> back && memcmp(&back, &n, sizeof n) == 0, text + " is read as another number");
      if ( std::fabs(n) > 1e-290 && std::fabs(n) < 1e290 ) check(MeshFile::toNumber(text, read) && read == n, text + " is another number in an STL, PLY or OFF file");
    }
  };

  // Save, open and save again: the same model, to the last bit, and the same file
  TEST(save_open_save_is_exact) {
    struct Comma : std::numpunct<char> {
      char do_decimal_point() const override { return ','; }
      char do_thousands_sep() const override { return '.'; }
      std::string do_grouping() const override { return "\3"; }
    };
    const auto contents = [](const std::string& name) {
      std::ifstream file(name, std::ios::binary);
      return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    };
    // All numbers of the corners, face by face, with the color of the face
    const auto numbers = [](DLFLObject& o, bool all) {
      std::vector<double> n;
      for (DLFLFacePtr f : o.getFaceList()) {
        DLFLFaceVertexPtrArray corners;
        f->getCorners(corners);
        for (DLFLFaceVertexPtr c : corners) {
          for (int i = 0; i < 3; i++) n.push_back(c->vertex->coords[i]);
          if ( !all ) continue;
          for (int i = 0; i < 3; i++) n.push_back(c->getNormal()[i]);
          for (int i = 0; i < 2; i++) n.push_back(c->texcoord[i]);
        }
        if ( all ) for (double color : { f->material()->color.r, f->material()->color.g, f->material()->color.b }) n.push_back(color);
      }
      return n;
    };
    for (const char* name : models) for (const double size : { 0.0001, 1.0, 1000000.0 }) {
      const std::string what = std::string(name) + " of size " + number(size) + " as ";
      for (const std::string type : { "obj", "dlfl" }) {
        Mesh m = load(name);
        meshcheck::fillWithDigits(*m, size);
        m->setColor(RGBColor(1/3.0, 0.1, 0.5)); // that of the faces without another
        m->computeNormals();
        const std::string file = "exact_" + type + "." + type, materials = "exact_" + type + ".mtl";
        m->setFilename(file.c_str());
        check(writeObjectFile(m.get(), file.c_str(), materials.c_str()), what + type + ": not saved");
        const std::string first = contents(file), firstMaterials = contents(materials);
        {
          const std::locale before = std::locale::global(std::locale(std::locale::classic(), new Comma));
          writeObjectFile(m.get(), file.c_str(), materials.c_str());
          std::locale::global(before);
          check(contents(file) == first && contents(materials) == firstMaterials, what + type + ": differs by language");
        }
        Mesh again( readObjectFile(file.c_str(), materials.c_str()) );
        if ( !again ) { fail(what + type + ": not opened"); continue; }
        check(numbers(*m, true) == numbers(*again, true), what + type + ": other numbers");
        check(again->num_materials() == m->num_materials(), what + type + ": other materials");
        checkMesh(*again, what + type);
        // What undo gives back after opening
        const std::string opened = meshcheck::exactly(*again);
        const StoredModel stored(*again);
        catmullClarkSubdivide(again.get());
        stored.restore(*again);
        check(meshcheck::exactly(*again) == opened, what + type + ": undo gives back another model");
        again->computeNormals();
        check(writeObjectFile(again.get(), file.c_str(), materials.c_str()), what + type + ": not saved again");
        check(contents(file) == first, what + type + ": another file");
        check(contents(materials) == firstMaterials, what + type + ": another .mtl file");
      }
      // These hold no colors, and STL only triangles
      for (const MeshFile::Type type : { MeshFile::STL, MeshFile::PLY, MeshFile::OFF }) {
        const std::string kind = type == MeshFile::STL ? "stl" : type == MeshFile::PLY ? "ply" : "off";
        Mesh m = load(name);
        meshcheck::fillWithDigits(*m, size);
        if ( type == MeshFile::STL ) triangulateAllFaces(m.get());
        const auto write = [type](DLFLObject& o) {
          std::ostringstream file;
          if ( type == MeshFile::STL ) o.writeSTL(file);
          else MeshFile::write(type, file, o);
          return file.str();
        };
        const std::string first = write(*m);
        const std::locale before = std::locale::global(std::locale(std::locale::classic(), new Comma));
        check(write(*m) == first, what + kind + ": differs by language");
        std::locale::global(before);
        DLFLObject again;
        open(again, type, first, what + kind);
        check(numbers(*m, false) == numbers(again, false), what + kind + ": other numbers");
        check(write(again) == first, what + kind + ": another file");
      }
    }
  };

  // What is in a file is read exactly, also if it has more digits than a number can have
  TEST(reads_exact_numbers) {
    const std::pair<const char*, double> numbers[] = { { "0.1", 0.1 }, { "0.1234567890123456789012345", 0.1234567890123456789012345 },
      { "1234567.0625e-3", 1234.5670625 }, { "-3.", -3 }, { "+.5", 0.5 }, { "6.02214076E+23", 6.02214076e+23 }, { "0.30000000000000004", 0.30000000000000004 },
      { "9007199254740993", 9007199254740993.0 }, { "1e-05", 1e-05 }, { "-1.7976931348623157e-290", -1.7976931348623157e-290 }, { "1234.567800", 1234.5678 } };
    for (const auto& n : numbers) {
      const std::string x = n.first;
      std::istringstream obj("mtllib a.mtl\nv " + x + " 1 " + x + "\nv 1 0 0\nv 0 1 0\nvt " + x + " " + x + "\nusemtl a\nf 1/1 2/1 3/1\n"), objMaterials("newmtl a\nKd " + x + " 0.1 " + x);
      std::istringstream dlfl("DLFL\nmtllib a.mtl\n#\nv " + x + " 1 " + x + "\nv 1 0 0\nv 0 1 0\n#\nfv 0 [0 0 1] [" + x + " " + x + "]\nfv 1 [0 0 1] [" + x + " " + x
        + "]\nfv 2 [0 0 1] [" + x + " " + x + "]\n#\ne 0 1\n#\nusemtl a\nf 0 1 2\n#\n"), dlflMaterials("newmtl a\nKd " + x + " 0.1 " + x + "\n");
      DLFLObject o[2];
      o[0].readObject(obj, objMaterials);
      o[1].readDLFL(dlfl, dlflMaterials);
      for (DLFLObject& read : o) {
        const std::string what = x + (&read == o ? " in .obj" : " in .dlfl");
        if ( read.num_vertices() != 3 || read.num_faces() != 1 ) { fail(what + ": not read"); continue; }
        const Vector3d p = (*read.beginVertex())->coords;
        const DLFLFacePtr face = firstFace(read);
        const RGBColor color = face->material()->color;
        check(p[0] == n.second && p[1] == 1 && p[2] == n.second, what + ": another point");
        check(face->front()->texcoord[0] == n.second && face->front()->texcoord[1] == n.second, what + ": another texture coordinate");
        check(color.r == n.second && color.g == 0.1 && color.b == n.second, what + ": another color");
        check(read.num_materials() == 2, what + ": " + std::to_string(read.num_materials()) + " materials");
      }
    }
  };

  // Materials with the same name keep their colors. Without its .mtl file, a model
  // keeps the names, and can be saved again.
  TEST(materials_in_files) {
    for (const std::string type : { "obj", "dlfl" }) {
      Mesh m = load("dodecahedron.obj");
      std::vector<DLFLMaterialPtr> materials;
      for (int i = 0; i < 4; i++) {
        materials.push_back(m->addMaterial(RGBColor(1/(i + 3.0), 0, 1)));
        materials.back()->setName(i == 2 ? "red_2" : i == 3 ? "RED" : "red");
      }
      int n = 0;
      std::vector<double> colors;
      for (auto f = m->beginFace(); f != m->endFace(); ++f, ++n) { (*f)->setMaterial(materials[n % 4]); colors.push_back(materials[n % 4]->color.r); }
      const std::string file = "materials_" + type + "." + type, mtl = "materials_" + type + ".mtl";
      check(writeObjectFile(m.get(), file.c_str(), mtl.c_str()), type + ": not saved");
      Mesh again( readObjectFile(file.c_str(), mtl.c_str()) ), without( readObjectFile(file.c_str()) );
      n = 0;
      for (auto f = again->beginFace(); f != again->endFace(); ++f, ++n) check((*f)->material() && (*f)->material()->color.r == colors[n], type + ": another color");
      for (auto f = without->beginFace(); f != without->endFace(); ++f) check((*f)->material() != NULL, type + ": a face without a material");
      std::stringstream saved[2], none;
      none.setstate(std::ios::failbit);
      for (int i = 0; i < 2; i++) {
        DLFLObject& o = i ? *without : *again;
        if ( type == "obj" ) o.writeObject(saved[i], none);
        else o.writeDLFL(saved[i], none);
      }
      check(saved[0].str() == saved[1].str(), type + ": without its .mtl file it is saved in another way");
    }
  };

  // A .dlfl file, also of a mesh without a file name
  TEST(dlfl_snapshot) {
    Mesh m = load("cube.obj");
    std::stringstream first, firstMaterials;
    m->writeDLFL(first, firstMaterials);
    extrudeFace(m.get(), firstFace(*m), 2.0, 1, 0.0, 1.0);
    checkCounts(*m, 12, 20, 10, "extruded cube");
    m->readDLFL(first, firstMaterials);
    checkCounts(*m, 8, 12, 6, "restored cube");
    checkMesh(*m, "restored cube");

    DLFLObject unnamed;
    std::stringstream second, secondMaterials;
    m->writeDLFL(second, secondMaterials);
    unnamed.readDLFL(second, secondMaterials);
    std::stringstream third, thirdMaterials;
    unnamed.writeDLFL(third, thirdMaterials);
    check(!third.fail(), "snapshot of a mesh without a file name");
    unnamed.readDLFL(third, thirdMaterials);
    checkCounts(unnamed, 8, 12, 6, "restored mesh without a file name");
  };

  // An undo step gives back every bit, however small or large the model is, and
  // also after many of them
  TEST(stored_exactly) {
    std::vector<std::string> names(std::begin(models), std::end(models));
    names.insert(names.end(), std::begin(damaged), std::end(damaged));
    for (const std::string& name : names)
      for (double size : { 0.0001, 1.0, 1000000.0 }) {
        Mesh m = load(name);
        meshcheck::fillWithDigits(*m, size);
        const std::string before = meshcheck::exactly(*m), what = name + " of size " + number(size);
        for (int i = 0; i < 20; i++) StoredModel(*m).restore(*m);
        check(meshcheck::exactly(*m) == before, what + " isn't the same after 20 undos");
        if ( name.find('/') == std::string::npos ) checkMesh(*m, what);
      }
    // Without texture coordinates it takes less memory, and they stay 0
    Mesh plain = load("geodesicdome.obj"), textured = load("geodesicdome.obj");
    DLFLFaceVertexPtr last = (*std::prev(textured->endFace()))->back();
    last->texcoord.set(0, 1e-300);
    check(StoredModel(*plain).bytes() < 2*StoredModel(*textured).bytes()/3, "zero texture coordinates take memory");
    const std::string before = meshcheck::exactly(*textured);
    StoredModel(*textured).restore(*textured);
    check(meshcheck::exactly(*textured) == before, "the texture coordinate of one corner");
  };

  // Every kind of model that there can be
  TEST(stored_any_model) {
    const auto keeps = [](DLFLObject& o, const std::string& what, bool sound = true) {
      const std::string before = meshcheck::exactly(o);
      DLFLObject other;
      StoredModel(o).restore(other);
      check(meshcheck::exactly(o) == before, what + ": storing it changed it");
      check(meshcheck::exactly(other) == before, what + ": it comes back in another way");
      check(countOpenEdges(other) == countOpenEdges(o) || !sound, what + ": other open edges");
      if ( sound && countOpenEdges(o) == 0 ) checkMesh(other, what);
      other.computeNormals();
      std::ostringstream obj, none;
      other.writeObject(obj, none);
    };
    DLFLObject o;
    keeps(o, "empty");
    o.addVertexPtr(new DLFLVertex(1/3.0, 0, 0));
    keeps(o, "a point without a face", false);
    o.reset();
    o.createPointSphere(Vector3d(0, 1/3.0, 0));
    keeps(o, "a face with 1 corner");
    o.reset();
    o.createFace({ Vector3d(0,0,0), Vector3d(1/3.0,0,0) });
    keeps(o, "faces with 2 corners");
    o.addFacePtr(new DLFLFace);
    keeps(o, "a face without corners", false);
    buildMesh(o, sheetLists(3).points, sheetLists(3).faces);
    meshcheck::fillWithDigits(o);
    keeps(o, "open edges");
    buildMesh(o, { Vector3d(0,0,0), Vector3d(4,0,0), Vector3d(0,4,0), Vector3d(1,1,0) }, { {0,3,0,1,2}, {0,2,1} });
    keeps(o, "a spike");
    { // An edge between two faces makes one face of them, which goes around what is between
      Mesh m = load("cube.obj");
      DLFLFaceVertexPtr a = firstFace(*m)->front(), b = (*std::prev(m->endFace()))->front();
      insertEdge(m.get(), a, b);
      checkMesh(*m, "a face around two others");
      keeps(*m, "a face with a hole");
    }
    o.destroy(); // not even a material
    DLFLObject nothing;
    StoredModel(o).restore(nothing);
    checkCounts(nothing, 0, 0, 0, "nothing");
    check(nothing.num_materials() == 1, "the default material is back");
    // Damaged by a tool, also so that an edge points to a corner that was deleted
    int damagedOnes = 0, lostCorners = 0;
    for (const char* name : models)
      for (unsigned seed : { 1, 2, 3, 4, 5 }) {
        Mesh m = load(name);
        std::mt19937 random(seed);
        std::vector<std::string> found;
        while ( m->num_edges() > 0 && found.empty() ) {
          collapseEdge(m.get(), *std::next(m->beginEdge(), random() % m->num_edges()), true);
          found = meshcheck::problems(*m);
        }
        if ( found.empty() ) continue;
        damagedOnes++;
        const std::string what = std::string(name) + " with seed " + std::to_string(seed) + ", " + found.front(), before = meshcheck::exactly(*m);
        DLFLObject other;
        StoredModel(*m).restore(other);
        check(meshcheck::exactly(other) == before, what + ": it comes back in another way");
        if ( other.num_edges() != m->num_edges() ) lostCorners++;
        for (const std::string& p : meshcheck::problems(other))
          check(p != "edge points to an unknown corner" && p != "corner points to an unknown vertex", what + ": " + p + " after an undo");
        other.computeNormals();
      }
    printf("  %d damaged models, %d of them with edges to a deleted corner\n", damagedOnes, lostCorners);
    check(damagedOnes > 0, "no damaged model was tried");
  };

  // When memory runs out, at whatever moment, each model is as it was
  TEST(stored_without_memory) {
    Mesh m = load("cube.obj"), other = load("tetrahedron.obj");
    meshcheck::fillWithDigits(*m);
    const std::string cube = meshcheck::exactly(*m), tetrahedron = meshcheck::exactly(*other);
    const StoredModel stored(*m);
    const std::function<void()> tries[] = {
      [&]() { StoredModel again(*m); }, [&]() { stored.restore(*other); }, [&]() { stored.append(*m, true); } };
    for (size_t t = 0; t < 3; t++) {
      const std::string what = "try " + std::to_string(t);
      int failed = 0;
      printf("  %s\n", what.c_str()); fflush(stdout);
      for (bool done = false; !done; ) {
        const long long inUse = failing::inUse;
        failing::after(failed + 1);
        try { tries[t](); done = true; } catch ( const std::bad_alloc& ) { failed++; }
        const bool happened = failing::happened(), leaks = !done && failing::inUse != inUse; // before anything else needs memory
        check(!leaks, what + ": a failure left memory in use");
        check(happened != done, what + ": a failure was hidden");
        if ( done ) break;
        check(meshcheck::exactly(*m) == cube && meshcheck::exactly(*other) == tetrahedron, what + ": a model changed");
        checkMesh(*m, what); checkMesh(*other, what);
      }
      printf("  %s: failed at each of %d allocations\n", what.c_str(), failed);
      check(failed > 5, what + ": too few allocations");
      if ( t == 1 ) { check(meshcheck::exactly(*other) == cube, "the cube isn't there"); other = load("tetrahedron.obj"); }
    }
    checkCounts(*m, 16, 24, 12, "two cubes");
  };

  // A copy that is turned around: what the crusts are made of
  TEST(stored_reversed) {
    for (const char* name : models) {
      Mesh m = load(name);
      meshcheck::fillWithDigits(*m);
      const size_t faces = m->num_faces(), materials = m->num_materials();
      const Counts before = countsOf(*m);
      const double volume = signedVolume(*m);
      StoredModel(*m).append(*m, true);
      checkMesh(*m, name);
      checkCounts(*m, 2*before.v, 2*before.e, 2*before.f, name);
      check(m->num_materials() == materials, std::string(name) + ": other materials");
      check(std::fabs(signedVolume(*m)) < 1e-9*std::fabs(volume), std::string(name) + ": the copy isn't turned around");
      auto inner = std::next(m->beginFace(), faces);
      for (auto outer = m->beginFace(); inner != m->endFace(); ++outer, ++inner) {
        check((*inner)->material() == (*outer)->material(), std::string(name) + ": another material");
        DLFLFaceVertexPtr a = (*outer)->front(), b = (*inner)->front();
        for (uint i = 0; i < (*outer)->size(); i++, a = a->next(), b = b->prev())
          check(a->vertex->coords[0] == b->vertex->coords[0] && a->vertex->coords[1] == b->vertex->coords[1]
                && a->vertex->coords[2] == b->vertex->coords[2] && a->texcoord[0] == b->texcoord[0], std::string(name) + ": another corner");
      }
    }
  };

  // What isn't moved keeps all its digits: the inner shell of a crust to the
  // outside, and the middles of the faces in the quick dual. Both went through
  // text before, with 6 digits.
  TEST(crust_and_dual_keep_all_digits) {
    for (const char* name : models) for (const double size : {0.0001, 1.0, 1000000.0}) {
      const std::string what = std::string(name) + " of size " + std::to_string(size);
      auto sameBits = [](const Vector3d& a, const Vector3d& b) { return a[0] == b[0] && a[1] == b[1] && a[2] == b[2]; };
      for (int kind = 0; kind < 3; kind++) {
        Mesh m = load(name);
        meshcheck::fillWithDigits(*m, size);
        std::vector<Vector3d> before;
        for (auto v = m->beginVertex(); v != m->endVertex(); ++v) before.push_back((*v)->coords);
        if (kind == 2) createCrustWithScaling(m.get(), -0.8);
        else createCrust(m.get(), -0.05*size, kind == 1);
        check(m->num_vertices() == 2*before.size(), what + ": not two shells");
        auto inner = std::next(m->beginVertex(), before.size());
        for (const Vector3d& p : before) check(sameBits((*inner++)->coords, p), what + ": the crust rounds");
      }
      Mesh m = load(name);
      meshcheck::fillWithDigits(*m, size);
      std::vector<Vector3d> middles;
      for (auto f = m->beginFace(); f != m->endFace(); ++f) middles.push_back((*f)->geomCentroid());
      const Counts before = countsOf(*m);
      createDual(m.get(), false);
      checkMesh(*m, what.c_str());
      checkCounts(*m, before.f, before.e, before.v, what.c_str());
      auto v = m->beginVertex();
      for (const Vector3d& p : middles) check(sameBits((*v++)->coords, p), what + ": the dual rounds");
    }
  };

  TEST(empty_mesh) {
    DLFLObject empty;
    std::stringstream obj, dlfl, materials;
    empty.writeObject(obj, materials);
    empty.writeDLFL(dlfl, materials);
    checkCounts(empty, 0, 0, 0, "empty mesh");
  };

  // A model with many faces: a ring of 200 x 200. This took minutes when the
  // reader looked through all edges for each new one, and when a deleted face
  // was searched from one end of the list only.
  TEST(open_large_obj) {
    const int n = 200;
    std::ostringstream file;
    for (int i = 0; i < n*n; i++) {
      const double a = 2*3.14159265358979*(i/n)/n, b = 2*3.14159265358979*(i % n)/n;
      file << "v " << cos(a)*(2 + cos(b)) << " " << sin(a)*(2 + cos(b)) << " " << sin(b) << "\n";
    }
    for (int i = 0; i < n; i++)
      for (int k = 0; k < n; k++) {
        const int j = (i + 1) % n, l = (k + 1) % n;
        file << "f " << i*n + k + 1 << " " << j*n + k + 1 << " " << j*n + l + 1 << " " << i*n + l + 1 << "\n";
      }
    std::istringstream obj(file.str()), none;
    DLFLObject o;
    o.readObject(obj, none);
    checkCounts(o, n*n, 2*n*n, n*n, "the ring");
    checkMesh(o, "the ring");
    check(countOpenEdges(o) == 0, "the ring is open");
    triangulateAllFaces(&o); // as for an STL file
    checkCounts(o, 2*n*n, 6*n*n, 4*n*n, "the ring in triangles"); // around the middle of each face
    checkMesh(o, "the ring in triangles");
  };

  TEST(obj_variants) {
    const std::string v = "v 0 0 0\nv 1 0 0\nv 0 1 0\nv 0 0 1\n";
    const std::string f = "f 1 3 2\nf 1 2 4\nf 2 3 4\nf 1 4 3\n";
    std::string windows = v + f;
    for (size_t i = 0; (i = windows.find('\n', i)) != std::string::npos; i += 2) windows.replace(i, 1, "\r\n");
    const std::string inputs[][2] = {
      { "plain", v + f },
      { "Windows line ends", windows },
      { "no line end at the end", v + f.substr(0, f.size() - 1) },
      { "trailing spaces", v + "f 1 3 2  \nf 1 2 4 \nf 2 3 4\t\nf 1 4 3 \n" },
      { "texture and normal", v + "vt 0 0\nvn 0 0 1\nf 1/1/1 3/1/1 2/1/1\nf 1//1 2//1 4//1\nf 2/1 3/1 4/1\nf 1 4 3\n" },
      { "a face with a bad vertex", v + f + "f 1 2 99\n" } };
    for (const std::string* input : inputs) {
      DLFLObject o;
      std::istringstream in(input[1]);
      std::ifstream noMaterials;
      noMaterials.setstate(std::ios::failbit);
      o.readObject(in, noMaterials);
      checkCounts(o, 4, 6, 4, input[0]);
      checkMesh(o, input[0]);
    }
  };

  // The same places whatever corner comes first, upright and not mirrored
  TEST(whole_picture) {
    const auto places = [](Vector3dArray corners, size_t first) {
      std::rotate(corners.begin(), corners.begin() + first, corners.end());
      Vector2dArray p;
      wholePicture(corners, p);
      check(p.size() == corners.size(), "a place for each corner");
      std::rotate(p.begin(), p.end() - first, p.end());
      return p;
    };
    const auto same = [](const Vector2d& a, double u, double v) { return std::fabs(a[0] - u) < 1e-9 && std::fabs(a[1] - v) < 1e-9; };
    typedef Vector3d V;
    // Seen from their front: bottom left, bottom right, top right, top left
    const Vector3dArray quads[] = {
      { V(-1,-1,1), V(1,-1,1), V(1,1,1), V(-1,1,1) }, { V(1,-1,-1), V(-1,-1,-1), V(-1,1,-1), V(1,1,-1) },
      { V(1,-1,1), V(1,-1,-1), V(1,1,-1), V(1,1,1) }, { V(-1,-1,-1), V(-1,-1,1), V(-1,1,1), V(-1,1,-1) },
      { V(-1,1,1), V(1,1,1), V(1,1,-1), V(-1,1,-1) }, { V(-1,-1,-1), V(1,-1,-1), V(1,-1,1), V(-1,-1,1) },
      { V(-1,1 + 1e-7,1), V(1,1,1), V(1,1 + 1e-7,-1), V(-1,1,-1) }, // nearly level
      { V(-3,-1,0), V(3,-1.5,0), V(2,1,0), V(-1,0.8,0) } };
    for ( const Vector3dArray& quad : quads )
      for ( size_t first = 0; first < 4; first++ ) {
        const Vector2dArray p = places(quad, first);
        check(same(p[0], 0, 0) && same(p[1], 1, 0) && same(p[2], 1, 1) && same(p[3], 0, 1), "the corners of the picture");
      }
    // On one corner, two ways are as good: always the same one, also with rounding
    for ( double off : { 0.0, 1e-7, -1e-7 } ) {
      const Vector3dArray diamond = { V(0,-1 + off,0), V(1,off,0), V(off,1,0), V(-1,0,0) };
      const Vector2dArray p = places(diamond, 0);
      check(same(p[0], 0, 0) || same(p[1], 0, 0) || same(p[3], 0, 0), "a corner of the picture at each corner");
      for ( size_t first = 0; first < 4; first++ ) {
        const Vector2dArray q = places(diamond, first), level = places({ V(0,-1,0), V(1,0,0), V(0,1,0), V(-1,0,0) }, 0);
        for ( size_t i = 0; i < 4; i++ ) check(same(q[i], level[i][0], level[i][1]), "a square on its corner");
      }
    }
    for ( size_t first = 0; first < 3; first++ ) {
      const Vector2dArray p = places({ V(-2,0,5), V(2,0,5), V(1,3,5) }, first);
      check(same(p[0], 0, 0) && same(p[1], 1, 0) && same(p[2], 0.75, 1), "a triangle");
    }
    // Nothing that isn't a number, however bad the face is
    const Vector3dArray bad[] = { {}, { V(1,2,3) }, { V(1,2,3), V(1,2,3) }, { V(0,0,0), V(1,1,0) }, { V(0,0,0), V(1,0,0), V(2,0,0) },
      { V(1,1,1), V(1,1,1), V(1,1,1), V(1,1,1) }, { V(0,0,0), V(1,1,0), V(1,0,0), V(0,1,0) },
      { V(std::nan(""),0,0), V(1,0,0), V(0,1,0) }, { V(1e300,0,0), V(-1e300,0,0), V(0,1e300,0) } };
    for ( const Vector3dArray& corners : bad ) {
      const Vector2dArray p = places(corners, 0);
      for ( const Vector2d& c : p ) check(c[0] >= 0 && c[0] <= 1 && c[1] >= 0 && c[1] <= 1, "a place in the picture");
    }
  };

  TEST(texture_coordinates) {
    Mesh m = load("cube.obj");
    check(!hasTextureCoordinates(*m), "the cube has no texture coordinates");
    for ( DLFLFacePtr f : m->getFaceList() ) { DLFLFaceVertexPtrArray c; f->getCorners(c); for ( DLFLFaceVertexPtr corner : c ) corner->texcoord.set(0.3, 0.7); }
    catmullClarkSubdivide(m.get());
    check(!hasTextureCoordinates(*m), "the same everywhere is as good as none");
    // Around the model: on a cube, as the whole picture on each side
    m = load("cube.obj");
    Mesh other = load("cube.obj");
    assignWholePictures(*m);
    assignPictureAround(*other);
    check(hasTextureCoordinates(*m) && hasTextureCoordinates(*other), "assigned");
    auto g = other->getFaceList().begin();
    for ( DLFLFacePtr f : m->getFaceList() ) {
      DLFLFaceVertexPtrArray a, b;
      f->getCorners(a); (*g++)->getCorners(b);
      for ( size_t i = 0; i < a.size(); i++ ) check(norm(a[i]->texcoord - b[i]->texcoord) < 1e-9, "around the cube");
    }
    // Saved with the model
    std::stringstream file, none;
    m->writeObject(file, none);
    DLFLObject again;
    again.readObject(file, none);
    check(again.num_faces() == m->num_faces(), "all faces are there again");
    g = again.getFaceList().begin();
    for ( DLFLFacePtr f : m->getFaceList() ) {
      DLFLFaceVertexPtrArray a, b;
      f->getCorners(a); (*g++)->getCorners(b);
      for ( DLFLFaceVertexPtr c : a )
        check(std::any_of(b.begin(), b.end(), [&](DLFLFaceVertexPtr d) { return norm(c->vertex->coords - d->vertex->coords) < 1e-6 && norm(c->texcoord - d->texcoord) < 1e-6; }), "saved");
    }
    DLFLObject empty;
    assignWholePictures(empty); assignPictureAround(empty); empty.assignTileTexCoords(2);
    check(!hasTextureCoordinates(empty), "an empty model");
  };

  // Each face has one tile of the picture, or a part of it, with any number of corners
  TEST(random_tiles) {
    for ( int n : { 0, 1, 2, 3, 5, 8 } )
      for ( int corners : { 1, 2, 3, 4, 5, 9, 10, 11, 12, 40 } ) {
        DLFLObject o;
        if ( corners == 1 ) o.createPointSphere(Vector3d(1, 2, 3));
        else {
          Vector3dArray outline;
          for ( int i = 0; i < corners; i++ ) outline.push_back(Vector3d(cos(6.283185307*i/corners), sin(6.283185307*i/corners), 0));
          o.createFace(outline);
        }
        for ( DLFLFacePtr f : o.getFaceList() ) f->front()->texcoord.set(1e300, std::nan("")); // whatever was there
        o.assignTileTexCoords(n);
        const int tiles = std::max(n, 2)*std::max(n, 2);
        for ( DLFLFacePtr f : o.getFaceList() ) {
          DLFLFaceVertexPtrArray c;
          f->getCorners(c);
          check(int(c.size()) == corners, "the number of corners");
          double low[2] = { 1e9, 1e9 }, high[2] = { -1e9, -1e9 };
          for ( DLFLFaceVertexPtr corner : c )
            for ( int k = 0; k < 2; k++ ) { low[k] = std::min(low[k], corner->texcoord[k]*tiles); high[k] = std::max(high[k], corner->texcoord[k]*tiles); }
          for ( int k = 0; k < 2; k++ ) {
            const double tile = std::floor((low[k] + high[k])/2);
            check(low[k] > -1e-6 && high[k] < tiles + 1e-6 && low[k] > tile - 1e-6 && high[k] < tile + 1 + 1e-6, "inside one tile");
            if ( corners > 2 ) check(high[k] - low[k] > 1 - 1e-6, "all of the tile");
          }
          if ( corners == 4 ) {
            // From the top right, counterclockwise: not mirrored
            const double u = c[0]->texcoord[0], v = c[0]->texcoord[1], one = 1.0/tiles;
            const double at[4][2] = { { u, v }, { u - one, v }, { u - one, v - one }, { u, v - one } };
            for ( int i = 0; i < 4; i++ ) check(norm(c[i]->texcoord - Vector2d(at[i][0], at[i][1])) < 1e-9, "a tile on four corners");
          }
        }
      }
  };

  TEST(many_colors) {
    std::string s = "v 0 0 0\nv 1 0 0\nv 0 1 0\nv 0 0 1\n";
    for (int i = 0; i < 120; i++) s += "c " + std::to_string(i / 120.0) + " 0 0\n";
    s += "f 1 3 2\nf 1 2 4\nf 2 3 4\nf 1 4 3\n";
    DLFLObject o;
    std::istringstream in(s);
    std::ifstream noMaterials;
    noMaterials.setstate(std::ios::failbit);
    o.readObject(in, noMaterials);
    check(o.num_materials() >= 100, "one material per color");
    checkMesh(o, "many colors");
  };

  // Known results, worked out by hand for a cube
  TEST(cube_counts) {
    Mesh m = load("cube.obj"); createDual(m.get(), true);
    checkCounts(*m, 6, 12, 8, "dual");
    m = load("cube.obj"); catmullClarkSubdivide(m.get());
    checkCounts(*m, 26, 48, 24, "Catmull-Clark");
    m = load("cube.obj"); dooSabinSubdivide(m.get(), true);
    checkCounts(*m, 24, 48, 26, "Doo-Sabin");
    m = load("cube.obj"); triangulateAllFaces(m.get());
    checkCounts(*m, 14, 36, 24, "triangulate"); // adds a vertex in each face
    m = load("cube.obj"); extrudeFace(m.get(), firstFace(*m), 2.0, 3, 0.0, 1.0);
    checkCounts(*m, 20, 36, 18, "extrude in 3 segments");
    m = load("cube.obj"); stellateFace(m.get(), firstFace(*m), 1.0);
    checkCounts(*m, 9, 16, 9, "stellate");
  };

  // Multi-connect makes a crust and connects each outer face with the inner one.
  // Every file that included DLFLCrust.hh had its own copy of the crust arrays,
  // so the multi-connect found them empty and left only the crust.
  TEST(multi_connect_crust) {
    Mesh m = load("cube.obj"); multiConnectCrust(m.get());
    checkCounts(*m, 40, 96, 48, "multi-connect crust");
    checkMesh(*m, "multi-connect crust");
    m = load("cube.obj"); modifiedMultiConnectCrust(m.get());
    checkCounts(*m, 64, 144, 72, "modified multi-connect crust");
    checkMesh(*m, "modified multi-connect crust");
  };

  // A hole through a crust, from a face of the outer shell or of the inner one.
  // The inner faces come after the outer ones, and the first inner face did
  // nothing.
  TEST(crust_holes) {
    const int faces = 6;
    for (int which : { 0, faces - 1, faces, 2*faces - 1 }) {
      Mesh m = load("cube.obj");
      createCrust(m.get(), 0.1);
      checkCounts(*m, 16, 24, 12, "crust");
      cmMakeHole(m.get(), *std::next(m->beginFace(), which));
      checkCounts(*m, 16, 28, 14, "hole from face " + std::to_string(which));
      checkMesh(*m, "hole from face " + std::to_string(which));
    }
  };

  // Two holes next to each other merge into one: the wall between their two
  // tunnels is thin, and the cleanup takes it away. That leaves as many
  // vertices, edges and faces as one hole, through both faces.
  TEST(crust_holes_next_to_each_other) {
    Mesh m = load("cube.obj");
    createCrust(m.get(), 0.1);
    DLFLFacePtr first = firstFace(*m), next = NULL;
    DLFLEdgePtrArray edges;
    first->getEdges(edges);
    DLFLFacePtr a, b;
    edges.front()->getFacePointers(a, b);
    next = a == first ? b : a;
    const Vector3d places[] = { first->geomCentroid(), next->geomCentroid() };
    cmMakeHole(m.get(), first);
    checkCounts(*m, 16, 28, 14, "first hole");
    cmMakeHole(m.get(), next);
    checkCounts(*m, 16, 28, 14, "second hole, next to the first");
    checkMesh(*m, "second hole, next to the first");
    check(euler(countsOf(*m)) == 2, "two holes next to each other are one hole: " + text(countsOf(*m)));
    for (auto it = m->beginFace(); it != m->endFace(); ++it)
      for (const Vector3d& p : places)
        check(norm((*it)->geomCentroid() - p) > 1e-6, "a face is left where a hole should be");
  };

  // An undo step keeps the crust by the places of its faces in the list, as the
  // mesh read back has new IDs. That needs the faces to come back in the same
  // order.
  TEST(crust_after_undo) {
    Mesh m = load("cube.obj");
    createCrust(m.get(), 0.1);
    std::vector<Vector3d> order;
    for (auto it = m->beginFace(); it != m->endFace(); ++it) order.push_back((*it)->geomCentroid());
    const StoredModel step(*m);
    const CrustPlaces places = crustPlaces(m.get());
    cmMakeHole(m.get(), firstFace(*m));
    checkCounts(*m, 16, 28, 14, "hole");
    step.restore(*m);
    bool same = m->num_faces() == order.size();
    size_t i = 0;
    for (auto it = m->beginFace(); same && it != m->endFace(); ++it, ++i)
      same = norm((*it)->geomCentroid() - order[i]) < 1e-9;
    check(same, "the faces come back in another order");
    restoreCrust(m.get(), places);
    cmMakeHole(m.get(), firstFace(*m));
    checkCounts(*m, 16, 28, 14, "hole after the undo");
    checkMesh(*m, "hole after the undo");
    // The opposite face: a ring. (Next to the first hole, the two would merge
    // into one: see crust_holes_next_to_each_other.)
    cmMakeHole(m.get(), *std::next(m->beginFace(), 5));
    checkCounts(*m, 16, 32, 16, "second hole after the undo");
    checkMesh(*m, "second hole after the undo");

    // Another mesh isn't the one of these places
    Mesh other = load("cube.obj");
    restoreCrust(other.get(), places);
    cmMakeHole(other.get(), firstFace(*other));
    checkCounts(*other, 8, 12, 6, "no crust in another mesh");
  };

  // The hull starts from three points that are not on one line. It used to give
  // up when the first three were.
  TEST(convex_hull_starts_off_a_line) {
    Vector3dArray points;
    for (int i = 0; i < 8; i++) points.push_back(Vector3d(i & 1 ? 1 : -1, i & 2 ? 1 : -1, i & 4 ? 1 : -1));
    // The first point twice, so the first three are on a line
    points.insert(points.begin(), points[0]);
    DLFLConvexHull hull;
    hull.createHull(points);
    check(hull.num_vertices() == 8, "hull of a cube: " + text(countsOf(hull)));
    check(euler(countsOf(hull)) == 2, "hull of a cube is a closed surface: " + text(countsOf(hull)));
    checkMesh(hull, "hull of a cube");
    Counts c = countsOf(hull);
    // Its points are those of the cube
    for (auto it = hull.beginVertex(); it != hull.endVertex(); ++it) {
      const Vector3d& p = (*it)->getCoords();
      check(std::fabs(std::fabs(p[0]) - 1) < 1e-9 && std::fabs(std::fabs(p[1]) - 1) < 1e-9 && std::fabs(std::fabs(p[2]) - 1) < 1e-9,
            "hull point that isn't a corner of the cube, " + text(c));
    }
  };

  // Collapsing random edges until none is left, on every model, in fixed
  // orders. It must not crash. Some meshes end up damaged on the way, which
  // isn't repaired yet: a run stops there, and the test reports how often and
  // after how many collapses, without failing.
  TEST(collapse_random_edges) {
    const unsigned seeds[] = { 1, 2, 3, 4, 5 };
    int runs = 0, damaged = 0;
    for (const char* name : models) {
      for (unsigned seed : seeds) {
        Mesh m = load(name);
        std::mt19937 random(seed); // the same numbers everywhere, unlike the distributions
        int collapses = 0;
        std::string problem;
        while ( m->num_edges() > 0 && problem.empty() ) {
          DLFLEdgePtr e = *std::next(m->beginEdge(), random() % m->num_edges());
          collapseEdge(m.get(), e, true);
          collapses++;
          const std::vector<std::string> found = meshcheck::problems(*m);
          if ( !found.empty() ) problem = found.front();
        }
        runs++;
        if ( !problem.empty() ) damaged++;
        printf("  %s, seed %u: %d collapses, %s%s\n", name, seed, collapses, text(countsOf(*m)).c_str(),
               problem.empty() ? "" : (", damaged: " + problem).c_str());
        fflush(stdout);
      }
    }
    printf("  %d of %d runs ended with a damaged mesh\n", damaged, runs);
  };

  // Each vertex of the hull has the index of its own input point, which the
  // columns of the crust read. A copy of an input point left out its index,
  // so the points that the start moved to the front kept the index of the
  // place they came to.
  TEST(convex_hull_keeps_the_index) {
    Vector3dArray cube;
    for (int i = 0; i < 8; i++) cube.push_back(Vector3d(i & 1 ? 1 : -1, i & 2 ? 1 : -1, i & 4 ? 1 : -1));
    Vector3dArray line = cube;
    line.insert(line.begin() + 2, 0.5*(cube[0] + cube[1]));
    Vector3dArray twice = cube;
    twice.insert(twice.begin(), cube[0]);
    const std::pair<const char*, Vector3dArray> inputs[] = {
      { "cube", cube }, { "first three on one line", line }, { "first two equal", twice } };
    for (const auto& input : inputs) {
      const Vector3dArray& points = input.second;
      DLFLConvexHull hull;
      hull.createHull(points);
      checkCounts(hull, 8, 18, 12, input.first); // in triangles
      for (auto it = hull.beginVertex(); it != hull.endVertex(); ++it) {
        const size_t i = (*it)->CHullIndex;
        check(i < points.size() && normsqr(points[i] - (*it)->getCoords()) < 1e-18,
              std::string(input.first) + ": a hull vertex has the index " + std::to_string(i) + " of another point");
      }
    }
  };

  TEST(columns_of_3_sides) { testColumns(3); };
  TEST(columns_of_4_sides) { testColumns(4); };
  TEST(columns_of_6_sides) { testColumns(6); };
  TEST(columns_of_8_sides) { testColumns(8); };
  TEST(columns_of_3_sides_large) { testLargeColumns(3); };
  TEST(columns_of_4_sides_large) { testLargeColumns(4); };
  TEST(columns_of_6_sides_large) { testLargeColumns(6); };
  TEST(columns_of_8_sides_large) { testLargeColumns(8); };

  // A model far from the origin has the same columns
  TEST(columns_far_away) {
    for (const char* name : { "cube.obj", "icosahedron.obj", "dodecahedron.obj" })
      for (int sides : { 3, 4, 6, 8 }) {
        const Mesh here = loadAt(name, 1), there = loadAt(name, 1, Vector3d(1000, -2000, 500));
        check(makeWireframeWithColumns(here.get(), 0.05, sides) && makeWireframeWithColumns(there.get(), 0.05, sides), name);
        checkMesh(*there, name);
        check(text(countsOf(*there)) == text(countsOf(*here)), std::string(name) + ": " + text(countsOf(*there)));
      }
  };

  // The other tools that use the convex hull, at each size. These are the faces they connect.
  TEST(hull_tools_at_every_size) {
    const auto some = [](DLFLObject& o) {
      return DLFLFacePtrArray{ *o.beginFace(), *std::next(o.beginFace(), o.num_faces()/2), *std::prev(o.endFace()) };
    };
    const std::pair<const char*, std::function<bool(DLFLObject&, double)> > tools[] = {
      { "hull", [](DLFLObject& o, double) { return createConvexHull(&o); } },
      { "dual hull", [](DLFLObject& o, double) { return createDualConvexHull(&o); } },
      { "connect", [&](DLFLObject& o, double) { return multiConnectFaces(&o, some(o), 0.5, 0.0, false); } },
      { "connect, moved", [&](DLFLObject& o, double s) { return multiConnectFaces(&o, some(o), 0.5, 0.05*s, false); } },
      { "connect, largest offsets", [&](DLFLObject& o, double s) { return multiConnectFaces(&o, some(o), 1.0, 0.05*s, true); } },
      { "connect, closest edges", [&](DLFLObject& o, double) { multiConnectFaces(&o, some(o)); return true; } } };
    for (const auto& tool : tools)
      for (const char* name : { "tetrahedron.obj", "cube.obj", "octahedron.obj", "dodecahedron.obj", "icosahedron.obj", "soccerball.obj" }) {
        std::string first;
        double extent = 0;
        for (double size : { 1.0, 0.001, 10.0, 1e3, 1e6 }) {
          std::ostringstream what;
          what << name << ", " << tool.first << ", size " << size;
          const Mesh m = loadAt(name, size);
          check(tool.second(*m, size), what.str() + ": not made");
          checkMesh(*m, what.str());
          if ( size == 1 ) { first = text(countsOf(*m)); extent = extentOf(*m); }
          check(text(countsOf(*m)) == first, what.str() + ": " + text(countsOf(*m)) + " instead of " + first);
          check(std::fabs(extentOf(*m)/size - extent) < 1e-6, what.str() + ": not as large");
        }
      }
  };

  // What can't be made leaves the model as it is, and doesn't ask for an undo step
  TEST(impossible_hulls_change_nothing) {
    const auto unchanged = [](DLFLObject& o, const char* what, const std::function<bool(const BeforeChange&)>& tool) {
      const std::string before = meshcheck::exactly(o);
      bool asked = false;
      check(!tool([&]() { asked = true; return true; }), std::string(what) + ": made");
      check(!asked && meshcheck::exactly(o) == before, std::string(what) + ": changed");
    };
    const Mesh flat = loadAt("cube.obj", 1);
    for (auto v = flat->beginVertex(); v != flat->endVertex(); ++v) (*v)->coords[2] = 0;
    flat->computeNormals();
    unchanged(*flat, "hull", [&](const BeforeChange& c) { return createConvexHull(flat.get(), c); });
    unchanged(*flat, "dual hull", [&](const BeforeChange& c) { return createDualConvexHull(flat.get(), c); });
    const DLFLFacePtrArray all(flat->beginFace(), flat->endFace());
    unchanged(*flat, "connect", [&](const BeforeChange& c) { return multiConnectFaces(flat.get(), all, 0.5, 0.0, false, c); });
    const Mesh folded = loadAt("cube.obj", 1);
    DLFLVertexPtr a, b;
    (*folded->beginEdge())->getVertexPointers(a, b);
    a->coords = b->coords;
    for (double thickness : { 1e-3, 0.1, 10.0 })
      unchanged(*folded, "columns", [&](const BeforeChange& c) { return makeWireframeWithColumns(folded.get(), thickness, 4, c); });
    // Without an undo step nothing changes either, and that is no failure of the tool
    const Mesh cube = loadAt("cube.obj", 1);
    const std::string before = meshcheck::exactly(*cube);
    const BeforeChange no = []() { return false; };
    check(makeWireframeWithColumns(cube.get(), 0.1, 4, no) && createConvexHull(cube.get(), no) && createDualConvexHull(cube.get(), no)
          && multiConnectFaces(cube.get(), DLFLFacePtrArray(cube->beginFace(), cube->endFace()), 0.5, 0.0, false, no), "refused");
    check(meshcheck::exactly(*cube) == before, "changed without an undo step");
  };

  // A face so small that its edges, shorter than 1e-10, aren't normalized:
  // then every corner looks as if its angle were 180 degrees. Such a corner
  // takes the normal of the closest corner that isn't, and there was none.
  // test01.py made such faces, by scaling 14 extrusions by random numbers.
  TEST(normals_of_a_tiny_face) {
    const double s = 1e-11;
    Vector3dArray square;
    square.push_back(Vector3d(0, 0, 0)); square.push_back(Vector3d(s, 0, 0));
    square.push_back(Vector3d(s, s, 0)); square.push_back(Vector3d(0, s, 0));
    DLFLObject o;
    o.createFace(square);
    o.computeNormals();
    checkMesh(o, "tiny face");
    for (auto it = o.beginFace(); it != o.endFace(); ++it) {
      DLFLFaceVertexPtr head = (*it)->front(), c = head;
      do {
        const Vector3d n = c->getNormal();
        check(std::isfinite(n[0]) && std::isfinite(n[1]) && std::isfinite(n[2]), "a corner of the tiny face has no normal");
        c = c->next();
      } while ( c != head );
    }
  };

  // Joining two opposite faces of a cube makes a ring
  TEST(add_handle) {
    Mesh m = load("cube.obj");
    subdivideAllFaces(m.get());
    int before = euler(countsOf(*m));
    connectFaces(m.get(), firstFace(*m), *m->rbeginFace(), 1);
    checkMesh(*m, "handle");
    check(euler(countsOf(*m)) == before - 2, "a handle lowers the Euler characteristic by 2");
  };

  // Collapsing one edge after the other, until a single point is left. When
  // a collapse leaves a face of two sides, it deletes one of them. Near the
  // end it went on to read an edge that it had just deleted, when two faces
  // of three sides shared all their edges. And an edge with an end that has
  // no other edge was freed during its own collapse.
  TEST(collapse_every_edge) {
    for (const char* name : { "tetrahedron.obj", "cube.obj", "octahedron.obj", "dodecahedron.obj" }) {
      for (const char* order : { "face by face", "as listed", "backwards" }) {
        Mesh m = load(name);
        std::vector<uint> ids;
        if ( order[0] == 'f' ) {
          for (auto f = m->beginFace(); f != m->endFace(); ++f) {
            DLFLEdgePtrArray edges;
            (*f)->getEdges(edges);
            for (DLFLEdgePtr e : edges)
              if ( std::find(ids.begin(), ids.end(), e->getID()) == ids.end() ) ids.push_back(e->getID());
          }
        } else {
          for (auto e = m->beginEdge(); e != m->endEdge(); ++e) ids.push_back((*e)->getID());
          if ( order[0] == 'b' ) std::reverse(ids.begin(), ids.end());
        }
        const std::string what = std::string(name) + ", " + order;
        printf("  %s\n", what.c_str()); fflush(stdout);
        const int before = failures;
        for (uint id : ids) {
          DLFLEdgePtr e = m->findEdge(id);
          if ( !e ) continue; // deleted by an earlier collapse
          collapseEdge(m.get(), e, true);
          checkMesh(*m, what + ", edge " + std::to_string(id));
          if ( failures > before ) break;
        }
        checkCounts(*m, 1, 0, 1, what);
      }
    }
  };

  // Remeshing: a finer or different mesh of the same surface
  OP(dual, SAME, createDual(&o, true));
  OP(dual_fast, SAME, createDual(&o, false));
  OP(loop, SAME, loopSubdivide(&o));
  OP(checkerboard, SAME, checkerBoardRemeshing(&o, 0.33));
  OP(simplest, SAME, simplestSubdivide(&o));
  OP(vertex_cutting, SAME, vertexCuttingSubdivide(&o, 0.25));
  OP(pentagonal, SAME, pentagonalSubdivide(&o, 0.0));
  OP(pentagonal2, SAME, pentagonalSubdivide2(&o, 0.75));
  OP(honeycomb, SAME, honeycombSubdivide(&o));
  OP(doo_sabin, SAME, dooSabinSubdivide(&o, true));
  OP(doo_sabin_bc, SAME, dooSabinSubdivideBC(&o, true));
  OP(doo_sabin_bc_new, SAME, dooSabinSubdivideBCNew(&o, 1.0, 1.0));
  OP(corner_cutting, SAME, cornerCuttingSubdivide(&o, 9.0f/16.0f));
  OP(modified_corner_cutting, SAME, modifiedCornerCuttingSubdivide(&o, 0.25));
  OP(root4, SAME, root4Subdivide(&o, 0.0, 0.0));
  OP(catmull_clark, SAME, catmullClarkSubdivide(&o));
  OP(star, SAME, starSubdivide(&o, 0.0));
  OP(sqrt3, SAME, sqrt3Subdivide(&o));
  OP(fractal, SAME, fractalSubdivide(&o, 1.0));
  OP(stellate, SAME, stellateSubdivide(&o));
  OP(two_stellate, SAME, twostellateSubdivide(&o, 0.0, 0.0));
  OP(dome, SAME, domeSubdivide(&o, 1.0, 1.0));
  OP(dual_1264, SAME, dual1264Subdivide(&o, 0.7));
  OP(loop_style, SAME, loopStyleSubdivide(&o, 1.0));
  OP(triangulate, SAME, triangulateAllFaces(&o));
  OP(subdivide_faces, SAME, subdivideAllFaces(&o, true));
  OP(subdivide_edges, SAME, subdivideAllEdges(&o, 2));
  OP(smooth, SAME, meshsmooth(&o));
  OP(spheralize, SAME, spheralize(&o));
  OP(planarize, SAME, planarize(&o));

  // Extrusions of a single face
  FACE_OP(extrude, SAME, extrudeFace(&o, firstFace(o), 2.0, 2, 10.0, 0.8));
  FACE_OP(extrude_doo_sabin, SAME, extrudeFaceDS(&o, firstFace(o), 2.0, 2, 0.0, 1.0));
  FACE_OP(extrude_dual, SAME, extrudeDualFace(&o, firstFace(o), 2.0, 2, 0.0, 1.0, false));
  FACE_OP(extrude_dodeca, SAME, extrudeFaceDodeca(&o, firstFace(o), 40.0, 2, 0.5, 1.0, 1.0, false));
  FACE_OP(extrude_dodeca_hex, SAME, extrudeFaceDodeca(&o, firstFace(o), 40.0, 2, 0.5, 1.0, 1.0, true));
  FACE_OP(extrude_icosa, SAME, extrudeFaceIcosa(&o, firstFace(o), 50.0, 2, 0.5, 0.7, 0.8));
  FACE_OP(extrude_dome, SAME, extrudeFaceDome(&o, firstFace(o), 1.0, 0.0, 1.0));
  FACE_OP(extrude_stellate, SAME, stellateFace(&o, firstFace(o), 2.0));
  FACE_OP(extrude_double_stellate, SAME, doubleStellateFace(&o, firstFace(o), 2.0));

  // Operations that make shells, holes and handles
  OP(crust, CHANGES, createCrust(&o, 0.5));
  OP(crust_scaled, CHANGES, createCrustWithScaling(&o, 0.9));
  FACE_OP(crust_with_hole, CHANGES, createCrust(&o, 0.1); cmMakeHole(&o, firstFace(o)));
  OP(wireframe, CHANGES, makeWireframe(&o, 0.25, true));
  OP(wireframe2, CHANGES, makeWireframe2(&o, 0.25, 0.25, true));
  OP(wireframe_columns, CHANGES, makeWireframeWithColumns(&o, 0.25, 4));
  OP(sponge, CHANGES, createSponge(&o, 0.67, 0.0));
  OP(sierpinski, CHANGES, multiConnectMidpoints(&o));
  OP(convex_hull, CHANGES, createConvexHull(&o));
  OP(dual_convex_hull, CHANGES, createDualConvexHull(&o));
}

} // namespace

int main(int argc, char** argv) {
#ifdef _MSC_VER
  // Report a failed runtime check as text, instead of waiting for someone to
  // close a message box
  _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
  _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
  _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
  _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
  _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
#endif
  Tests tests;
  addTests(tests);
  if ( argc != 3 || !tests.count(argv[1]) ) {
    printf("usage: core_tests <test> <model directory>\n\ntests:\n");
    for (const Tests::value_type& t : tests) printf("  %s\n", t.first.c_str());
    return 2;
  }
  modelDir = argv[2];
  tests[argv[1]]();
  if ( failures ) printf("%d checks failed\n", failures);
  return failures ? 1 : 0;
}
