/*
 * A model as plain numbers: see DLFLStored.hh.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file DLFLStored.cc
 */

#include "DLFLStored.hh"
#include "DLFLOpenEdges.hh"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <new>

using namespace std;

namespace DLFL {

  namespace {

    const uint32_t NONE = numeric_limits<uint32_t>::max();

    uint32_t number( size_t n ) {
      if ( n >= NONE ) throw bad_alloc(); // more than any computer can hold
      return uint32_t(n);
    }

    // The place of each vertex or corner in its list. It only compares the
    // pointers, so that one to something deleted does no harm. For the many
    // corners of a large model it is several times faster than unordered_map.
    class Places {
      vector<const void*> keys;
      vector<uint32_t> places;
      size_t mask = 0, count = 0;

      size_t slot( const void *key ) const {
	size_t i = size_t((uint64_t(reinterpret_cast<uintptr_t>(key)) * 0x9E3779B97F4A7C15ull) >> 20) & mask;
	while ( keys[i] && keys[i] != key ) i = (i+1) & mask;
	return i;
      }

      void grow() {
	vector<const void*> oldKeys(max<size_t>(64, 2*keys.size()), nullptr);
	vector<uint32_t> oldPlaces(oldKeys.size());
	oldKeys.swap(keys); oldPlaces.swap(places);
	mask = keys.size() - 1;
	for ( size_t i = 0; i < oldKeys.size(); ++i )
	  if ( oldKeys[i] ) {
	    const size_t to = slot(oldKeys[i]);
	    keys[to] = oldKeys[i]; places[to] = oldPlaces[i];
	  }
      }

    public:
      // False if the key is there already
      bool add( const void *key, uint32_t place ) {
	if ( 2*(count+1) > keys.size() ) grow();
	const size_t i = slot(key);
	if ( keys[i] ) return false;
	keys[i] = key; places[i] = place; ++count;
	return true;
      }

      uint32_t of( const void *key ) const {
	if ( !key || keys.empty() ) return NONE;
	const size_t i = slot(key);
	return keys[i] ? places[i] : NONE;
      }
    };

    // Puts a new one into a list of pointers, which then owns it
    template <class T> T* keep( list<T*>& all, unique_ptr<T> one ) {
      all.push_back(one.get());
      return one.release();
    }

  } // namespace

  StoredModel::StoredModel( const DLFLObject& model ) {
    Places vertices, corners, mtls;

    coords.reserve(3*model.vertex_list.size());
    for ( DLFLVertexPtr v : model.vertex_list ) {
      vertices.add(v, number(coords.size()/3));
      for ( int k = 0; k < 3; ++k ) coords.push_back(v->coords[k]);
    }

    materials.reserve(model.matl_list.size());
    for ( DLFLMaterialPtr m : model.matl_list ) {
      mtls.add(m, number(materials.size()));
      materials.push_back({ m->name, m->color.r, m->color.g, m->color.b, m->Ka, m->Kd, m->Ks });
    }

    vector<const DLFLFaceVertex*> all; // the corners that are stored
    all.reserve(2*model.edge_list.size());
    faceSizes.reserve(model.face_list.size());
    bool textured = false;
    for ( DLFLFacePtr f : model.face_list ) {
      const size_t before = all.size();
      // In a damaged model the corners may not come back to the first one:
      // it ends at one that was there before
      const DLFLFaceVertex *c = f->front();
      while ( c && corners.add(c, number(all.size())) ) {
	if ( vertices.of(c->vertex) != NONE ) {
	  all.push_back(c);
	  // Also -0, which isn't the same number
	  textured = textured || c->texcoord[0] != 0 || c->texcoord[1] != 0 || signbit(c->texcoord[0]) || signbit(c->texcoord[1]);
	}
	c = c->next();
      }
      faceSizes.push_back(number(all.size() - before));
      // The first one is the default, for a face with an unknown material
      const uint32_t of = mtls.of(f->material()), material = of == NONE ? 0 : of;
      if ( runs.empty() || runs.back().material != material ) runs.push_back({ 0, material });
      runs.back().faces++;
    }
    runs.shrink_to_fit();

    cornerVertices.reserve(all.size());
    for ( const DLFLFaceVertex *c : all ) cornerVertices.push_back(vertices.of(c->vertex));
    if ( textured ) {
      texcoords.reserve(2*all.size());
      for ( const DLFLFaceVertex *c : all ) {
	texcoords.push_back(c->texcoord[0]); texcoords.push_back(c->texcoord[1]);
      }
    }

    edgeCorners.reserve(2*model.edge_list.size());
    for ( DLFLEdgePtr e : model.edge_list ) {
      const uint32_t a = corners.of(e->getFaceVertexPtr1()), b = corners.of(e->getFaceVertexPtr2());
      // A corner that was left out has the place of the next one
      if ( a >= all.size() || b >= all.size() || all[a] != e->getFaceVertexPtr1() || all[b] != e->getFaceVertexPtr2() ) continue;
      edgeCorners.push_back(a); edgeCorners.push_back(b);
    }
  }

  // Makes the vertices, edges and faces in an object that has none yet
  void StoredModel::build( DLFLObject& part, const vector<DLFLMaterialPtr>& uses, bool reversed ) const {
    vector<DLFLVertexPtr> vertices;
    vertices.reserve(coords.size()/3);
    for ( size_t i = 0; i < coords.size(); i += 3 )
      vertices.push_back(keep(part.vertex_list, make_unique<DLFLVertex>(coords[i], coords[i+1], coords[i+2])));

    vector<DLFLFaceVertexPtr> corners;
    corners.reserve(cornerVertices.size());
    size_t run = 0;
    uint32_t left = runs.empty() ? 0 : runs[0].faces;
    for ( const uint32_t size : faceSizes ) {
      while ( left == 0 ) left = runs[++run].faces;
      --left;
      unique_ptr<DLFLFace> face = make_unique<DLFLFace>();
      for ( uint32_t i = 0; i < size; ++i ) {
	const size_t n = corners.size();
	DLFLFaceVertexPtr corner = new DLFLFaceVertex;
	corner->vertex = vertices[cornerVertices[n]];
	if ( !texcoords.empty() ) corner->texcoord.set(texcoords[2*n], texcoords[2*n+1]);
	face->addVertexPtr(corner); // the face owns it now
	corners.push_back(corner);
      }
      // The first corner stays the first one
      if ( reversed ) face->reverse();
      face->setMaterial(uses[runs[run].material]);
      keep(part.face_list, std::move(face))->addFaceVerticesToVertices();
    }

    for ( size_t i = 0; i < edgeCorners.size(); i += 2 ) {
      DLFLFaceVertexPtr a = corners[edgeCorners[i]], b = corners[edgeCorners[i+1]];
      // The other way around, an edge starts where it ended before
      if ( reversed ) { a = a->prev(); b = b->prev(); }
      DLFLEdgePtr edge = keep(part.edge_list, make_unique<DLFLEdge>());
      edge->setFaceVertexPointers(a, b, false);
      edge->updateFaceVertices();
    }
  }

  void StoredModel::restore( DLFLObject& object ) const {
    DLFLObject model;
    vector<DLFLMaterialPtr> uses;
    if ( materials.empty() ) uses.push_back(model.matl_list.front());
    else model.clearLists(); // the default material
    uses.reserve(materials.size());
    for ( const Material& m : materials ) {
      unique_ptr<DLFLMaterial> made = make_unique<DLFLMaterial>(m.name.c_str(), m.r, m.g, m.b);
      made->Ka = m.Ka; made->Kd = m.Kd; made->Ks = m.Ks;
      uses.push_back(keep(model.matl_list, std::move(made)));
    }
    build(model, uses, false);
    updateOpenEdges(model);
    model.makeUnique();
    object.swapMesh(model); // from here on nothing needs memory
  }

  void StoredModel::append( DLFLObject& object, bool reversed ) const {
    vector<DLFLMaterialPtr> uses(object.matl_list.begin(), object.matl_list.end());
    uses.resize(max<size_t>(1, max(uses.size(), materials.size())), object.matl_list.front());
    DLFLObject part;
    build(part, uses, reversed);
    object.vertex_list.splice(object.vertex_list.end(), part.vertex_list);
    object.edge_list.splice(object.edge_list.end(), part.edge_list);
    object.face_list.splice(object.face_list.end(), part.face_list);
    object.makeUnique();
    updateOpenEdges(object);
  }

  size_t StoredModel::bytes() const {
    size_t sum = sizeof *this + coords.capacity()*sizeof(double) + texcoords.capacity()*sizeof(double)
      + (cornerVertices.capacity() + edgeCorners.capacity() + faceSizes.capacity())*sizeof(uint32_t)
      + runs.capacity()*sizeof(Run) + materials.capacity()*sizeof(Material);
    for ( const Material& m : materials ) sum += m.name.capacity();
    return sum;
  }

} // end namespace
