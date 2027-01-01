// Checks that a mesh is sound: used by the core tests and the user interface
// tests.

#ifndef TOPMOD_TESTS_MESH_CHECK_HH
#define TOPMOD_TESTS_MESH_CHECK_HH

#include <DLFLObject.hh>

#include <cmath>
#include <cstdint>
#include <map>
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

// Everything an undo has to give back, every number with all its bits: the points,
// edges, faces, texture coordinates and materials, in their order. Two models are
// the same if this is the same. What points to something deleted, in a damaged
// model, isn't part of it.
inline std::string exactly(DLFL::DLFLObject& o) {
  using namespace DLFL;
  std::string all;
  const auto put = [&all](const auto& value) { all.append(reinterpret_cast<const char*>(&value), sizeof value); };
  const auto find = [](const auto& places, auto key) {
    const auto it = places.find(key);
    return it == places.end() ? int64_t(-1) : it->second;
  };
  std::map<const void*, int64_t> vertices, corners, materials;
  put(int64_t(o.num_vertices()));
  for (auto v = o.beginVertex(); v != o.endVertex(); ++v) {
    vertices.emplace(*v, int64_t(vertices.size()));
    for (int i = 0; i < 3; i++) put(double((*v)->coords[i]));
  }
  put(int64_t(o.num_materials()));
  for (auto m = o.beginMaterial(); m != o.endMaterial(); ++m) {
    materials.emplace(*m, int64_t(materials.size()));
    all += (*m)->name + std::string(1, '\0');
    for (double n : { (*m)->color.r, (*m)->color.g, (*m)->color.b, (*m)->Ka, (*m)->Kd, (*m)->Ks }) put(n);
  }
  put(int64_t(o.num_faces()));
  for (auto f = o.beginFace(); f != o.endFace(); ++f) {
    put(find(materials, (*f)->material()));
    for (DLFLFaceVertexPtr c = (*f)->front(); c && corners.emplace(c, int64_t(corners.size())).second; c = c->next()) {
      put(find(vertices, c->vertex));
      for (int i = 0; i < 2; i++) put(double(c->texcoord[i]));
    }
    put(int64_t(-2));
  }
  for (auto e = o.beginEdge(); e != o.endEdge(); ++e) {
    const int64_t a = find(corners, (*e)->getFaceVertexPtr1()), b = find(corners, (*e)->getFaceVertexPtr2());
    if ( a >= 0 && b >= 0 ) { put(a); put(b); }
  }
  return all;
}

// Numbers that have more digits than a file keeps, in all places: points, texture
// coordinates and materials, two of them with the same name. The first faces don't
// have the default material.
inline void fillWithDigits(DLFL::DLFLObject& o, double size = 1) {
  using namespace DLFL;
  for (auto v = o.beginVertex(); v != o.endVertex(); ++v) (*v)->coords *= size*(1 - 1/300007.0);
  DLFLMaterialPtr red = o.addMaterial(RGBColor(1, 1/3.0, 1/7.0)), blue = o.addMaterial(RGBColor(1/9.0, 0, 1));
  blue->setName(red->name);
  int n = 0;
  for (auto f = o.beginFace(); f != o.endFace(); ++f, ++n) {
    if ( n < 2 || n % 5 == 3 ) (*f)->setMaterial(red);
    else if ( n % 5 == 1 ) (*f)->setMaterial(blue);
    DLFLFaceVertexPtr head = (*f)->front(), c = head;
    if ( head ) do { c->texcoord.set(n/7.0, -n/11.0 + 1/3.0); c = c->next(); } while ( c != head );
  }
}

} // namespace meshcheck

#endif
