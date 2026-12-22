// Checks that a mesh is sound: used by the core tests and the user interface
// tests.

#ifndef TOPMOD_TESTS_MESH_CHECK_HH
#define TOPMOD_TESTS_MESH_CHECK_HH

#include <DLFLObject.hh>

#include <cmath>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace meshcheck {

struct Counts { int v, e, f; };

inline Counts countsOf(DLFL::DLFLObject& o) {
  Counts c = { (int)o.num_vertices(), (int)o.num_edges(), (int)o.num_faces() };
  return c;
}

inline int euler(const Counts& c) { return c.v - c.e + c.f; }

inline std::string text(const Counts& c) {
  std::ostringstream s;
  s << "V=" << c.v << " E=" << c.e << " F=" << c.f;
  return s.str();
}

// Follows every pointer of the mesh structure and checks that they agree.
// Returns what is wrong, or nothing.
inline std::vector<std::string> problems(DLFL::DLFLObject& o) {
  using namespace DLFL;
  std::vector<std::string> found;
  auto check = [&found](bool ok, const char* what) { if ( !ok ) found.push_back(what); };

  std::set<DLFLVertexPtr> vertices(o.beginVertex(), o.endVertex());
  std::set<DLFLEdgePtr> edges(o.beginEdge(), o.endEdge());
  std::set<DLFLFacePtr> faces(o.beginFace(), o.endFace());
  std::set<DLFLFaceVertexPtr> corners;
  std::set<uint> cornerIds, edgeIds, faceIds;

  // Finding something by its ID walks through the list, so with every ID known to
  // be unique a sample is enough
  const size_t sample = 50;

  for (DLFLVertexPtr v : vertices)
    check(std::isfinite(v->coords[0]) && std::isfinite(v->coords[1]) && std::isfinite(v->coords[2]),
          "vertex with an invalid position");

  for (DLFLFacePtr f : faces) {
    check(faceIds.insert(f->getID()).second, "two faces share an ID");
    if ( faceIds.size() <= sample )
      check(o.findFace(f->getID()) == f, "findFace returns another face");
    DLFLFaceVertexPtr head = f->front(), c = head;
    if ( !head ) { found.push_back("face without corners"); continue; }
    do {
      if ( !corners.insert(c).second ) { found.push_back("corner used twice"); break; }
      cornerIds.insert(c->getID());
      check(c->getFacePtr() == f, "corner points to another face");
      check(vertices.count(c->vertex) == 1, "corner points to an unknown vertex");
      check(c->next()->prev() == c, "broken corner list");
      // A vertex on its own is a face with one corner and no edge
      if ( c->getEdgePtr() || c->next() != c )
        check(edges.count(c->getEdgePtr()) == 1, "corner points to an unknown edge");
      c = c->next();
    } while ( c != head );
  }
  check(cornerIds.size() == corners.size(), "two corners share an ID");

  for (DLFLEdgePtr e : edges) {
    check(edgeIds.insert(e->getID()).second, "two edges share an ID");
    if ( edgeIds.size() <= sample )
      check(o.findEdge(e->getID()) == e, "findEdge returns another edge");
    DLFLFaceVertexPtr a, b;
    e->getCorners(a, b);
    if ( !corners.count(a) || !corners.count(b) ) { found.push_back("edge points to an unknown corner"); continue; }
    check(a != b, "edge has the same corner twice");
    check(a->getEdgePtr() == e && b->getEdgePtr() == e, "corner and edge disagree");
    // The two sides of an edge run in opposite directions
    check(a->vertex == b->next()->vertex && b->vertex == a->next()->vertex,
          "the two sides of an edge don't match");
  }
  if ( euler(countsOf(o)) % 2 != 0 )
    found.push_back("odd Euler characteristic, " + text(countsOf(o)));
  return found;
}

} // namespace meshcheck

#endif
