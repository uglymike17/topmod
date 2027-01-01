/*
 * A model as plain numbers, for the undo steps and for copies of a model.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file DLFLStored.hh
 */

#ifndef _DLFL_STORED_HH_
#define _DLFL_STORED_HH_

#include "DLFLObject.hh"

#include <cstdint>
#include <string>
#include <vector>

namespace DLFL {

  // Keeps what makes up a model, every number exactly as it is, and the
  // vertices, edges, faces and materials in the order of their lists:
  // - the coordinates of the vertices
  // - the vertex of each corner, and its texture coordinates unless all are 0
  // - the two corners of each edge, and the number of corners of each face
  // - the materials, and which faces have them
  //
  // It doesn't keep what can be calculated (normals, the light), the IDs, and
  // what only belongs to the work on a model: marks, types, flags, the
  // selection, and the position, scale and rotation that aren't frozen yet: a
  // model that is restored keeps its own.
  //
  // It works for every model, also one with open edges, or one that a tool has
  // damaged. In a damaged one a pointer may lead to something that was deleted:
  // no such pointer is followed. A corner without its vertex, and an edge without
  // its two corners, are left out.
  //
  // If memory runs out, each function throws std::bad_alloc and the models it
  // was given are as they were.
  class StoredModel {
  public:
    explicit StoredModel( const DLFLObject& model );

    // Replaces what is in the object with this model. Everything gets a new
    // ID, and the normals are left to the caller: see computeNormals().
    void restore( DLFLObject& object ) const;

    // Adds this model to what is in the object, if reversed with its faces
    // turned around. Its faces get the materials of the object, which then
    // has to be the one that was stored. Everything in the object gets a new ID.
    void append( DLFLObject& object, bool reversed ) const;

    // The memory that it takes
    size_t bytes() const;

  private:
    struct Material { std::string name; double r, g, b, Ka, Kd, Ks; };
    struct Run { uint32_t faces, material; };   // faces in a row with the same material

    std::vector<double> coords;            // 3 for each vertex
    std::vector<uint32_t> cornerVertices;  // face by face
    std::vector<double> texcoords;         // 2 for each corner, or none
    std::vector<uint32_t> edgeCorners;     // 2 for each edge
    std::vector<uint32_t> faceSizes;
    std::vector<Run> runs;
    std::vector<Material> materials;

    void build( DLFLObject& part, const std::vector<DLFLMaterialPtr>& uses, bool reversed ) const;
  };

} // end namespace

#endif /* _DLFL_STORED_HH_ */
