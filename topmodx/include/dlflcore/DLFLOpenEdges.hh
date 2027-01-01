/*
 * Open edges: edges with a face on one side only. The mesh is made for closed
 * models, and some operations can't work on a model with open edges.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file DLFLOpenEdges.hh
 */

#ifndef _DLFL_OPEN_EDGES_HH_
#define _DLFL_OPEN_EDGES_HH_

#include "DLFLObject.hh"

#include <functional>
#include <string>

namespace DLFL {

  // Whether an edge has a face on one side only, or two that don't fit together
  bool isOpenEdge( const DLFLEdge& edge );
  size_t countOpenEdges( const DLFLObject& object );

  // Gives each corner the edge that starts at it. For a model that was read
  // edge by edge: an open edge has the next corner as its other end, and may
  // have taken that corner from the edge it belongs to.
  void updateOpenEdges( DLFLObject& object );

  // What changes the shape of a model. The tools of the window and the
  // commands of the scripts name theirs before they start.
  enum class Operation {
    // Single edges, corners and faces
    InsertEdge, DeleteEdge, CollapseEdge, SubdivideEdge, SpliceCorners, SubdivideFace,
    ConnectEdges, ConnectCorners, DualConnectCorners, ConnectFaces, BezierConnect, HermiteConnect, ConnectManyFaces,
    ExtrudeCubical, ExtrudeDooSabin, ExtrudeOcta, ExtrudeDodeca, ExtrudeIcosa, ExtrudeDome, StellateFace, DoubleStellateFace,
    // Remeshing
    Dual, Loop, Checkerboard, Simplest, VertexCutting, Pentagonal, PentagonPreserving, Honeycomb,
    DooSabin, DooSabinBC, DooSabinBCNew, CornerCutting, ModifiedCornerCutting, Root4, CatmullClark, Star, Sqrt3,
    Fractal, Stellate, DoubleStellate, Dome, Dual1264, LoopStyle, Triangulate, SubdivideAllFaces, SubdivideAllEdges,
    // The whole model
    Crust, PunchHole, Wireframe, Wireframe2, Columns, Sponge, ConnectMidpoints, ConnectCrust, ModifiedConnectCrust,
    ConvexHull, DualConvexHull, CutFaces, CutEdges, CutVertices, Smooth, Spheralize, Planarize,
    SplitValence2, Cleanup2gons, CleanupWinged, CleanupEdges
  };

  // Whether the operation works only on a model without open edges: on
  // others it uses freed memory, or doesn't end. The core tests try each one.
  bool needsClosedModel( Operation operation );

  // The one check before any operation starts: the number of open edges that
  // keep it from this model, or 0 if it may run
  size_t openEdgesInTheWay( const DLFLObject& object, Operation operation );

  // What to say then, in English; %1 stands for the number of open edges
  extern const char* const needsClosedModelText;

  // Some operations can turn out to be impossible: those give false then, and leave the
  // model as it is. They call this once all is ready, just before the model changes, and
  // change nothing if it gives false. The window keeps its undo step there. What to say
  // when one can't be made, in English:
  typedef std::function<bool()> BeforeChange;
  extern const char* const noColumnsText;
  extern const char* const noHullText;
  extern const char* const noConnectionText;

} // end namespace

#endif /* _DLFL_OPEN_EDGES_HH_ */
