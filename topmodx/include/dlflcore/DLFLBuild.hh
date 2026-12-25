/*
 * One way to build a model: from a list of points and a list of faces, each
 * face a list of point numbers that start at 0. Files of other programs and
 * the scripts' createMesh() go through here.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file DLFLBuild.hh
 */

#ifndef _DLFL_BUILD_HH_
#define _DLFL_BUILD_HH_

#include "DLFLObject.hh"

#include <string>
#include <vector>

namespace DLFL {

  // The numbers of the points around a face. Wide enough for any number in a
  // file, so that one that is too large can be named in the error.
  typedef std::vector<long long> MeshFace;
  typedef std::vector<MeshFace> MeshFaceArray;

  struct MeshReport {
    std::string error;      // why the model can't be built, or empty
    size_t openEdges = 0;   // edges with a face on one side only
    size_t unusedPoints = 0; // points that no face uses; they are left out
    size_t splitPoints = 0; // points added where parts of the surface only
                            // touch in a point: each part gets its own

    bool ok() const { return error.empty(); }
  };

  // Checks the points and faces without building anything:
  // - every coordinate is a number, and not too large to calculate with
  // - every point number is in range
  // - every face has at least 3 different points, and no point twice in a row
  // - no edge is used more than twice, and the faces on its two sides go
  //   around in the same direction
  // Open edges are allowed. In the error, points are numbered as in the
  // faces, from 0, and so are the faces.
  MeshReport checkMesh( const Vector3dArray& points, const MeshFaceArray& faces );

  // Checks them, and then replaces what is in the object with the model. If
  // the report has an error, the object is as it was.
  MeshReport buildMesh( DLFLObject& object, const Vector3dArray& points, const MeshFaceArray& faces );

  // Whether an edge has a face on one side only
  bool isOpenEdge( const DLFLEdge& edge );
  size_t countOpenEdges( const DLFLObject& object );

  // Gives each corner the edge that starts at it. For a model that was read
  // edge by edge: an open edge has the next corner as its other end, and may
  // have taken that corner from the edge it belongs to.
  void updateOpenEdges( DLFLObject& object );

} // end namespace

#endif /* _DLFL_BUILD_HH_ */
