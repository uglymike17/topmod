/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file DLFLOpenEdges.cc
 */

#include "DLFLOpenEdges.hh"

namespace DLFL {

  bool isOpenEdge( const DLFLEdge& edge ) {
    DLFLFaceVertexPtr a, b;
    edge.getCorners(a, b);
    if ( !a || !b || a == b ) return true;
    // The two sides of a proper edge run in opposite directions. An open edge
    // that was read from a file has two corners of its one side; what a tool
    // makes of a model with open edges can be anything else.
    return a->vertex != b->next()->vertex || b->vertex != a->next()->vertex;
  }

  size_t countOpenEdges( const DLFLObject& object ) {
    size_t open = 0;
    for ( DLFLEdgePtr edge : object.getEdgeList() )
      if ( isOpenEdge(*edge) ) ++open;
    return open;
  }

  void updateOpenEdges( DLFLObject& object ) {
    for ( DLFLEdgePtr edge : object.getEdgeList() ) {
      DLFLFaceVertexPtr a, b;
      edge->getCorners(a, b);
      if ( a ) a->setEdgePtr(edge);
      if ( b && !(a && a->next() == b && isOpenEdge(*edge)) ) b->setEdgePtr(edge);
    }
  }

  const char* const needsClosedModelText =
    "This tool needs a closed model, and this one has open edges: %1. An open edge has a face on one side only.";

  const char* const noColumnsText =
    "The columns can't be made: at some point of the model they don't fit together. That happens when two points are in the same place, or two edges on top of each other. The model stays as it is.";
  const char* const noHullText =
    "There is no convex hull, because all points are in one plane. The model stays as it is.";
  const char* const noConnectionText =
    "These faces can't be connected, because all their points are in one plane. The model stays as it is.";

  bool needsClosedModel( Operation operation ) {
    switch ( operation ) {
    case Operation::DeleteEdge:
    case Operation::CollapseEdge:
    case Operation::SpliceCorners:
    case Operation::ConnectManyFaces:
    case Operation::ExtrudeOcta:
    case Operation::Dual:
    case Operation::Simplest:
    case Operation::VertexCutting:
    case Operation::DooSabin:
    case Operation::DooSabinBC:
    case Operation::DooSabinBCNew:
    case Operation::Root4:
    case Operation::Sqrt3:
    case Operation::Fractal:
    case Operation::Stellate:
    case Operation::DoubleStellate:
    case Operation::Dome:
    case Operation::LoopStyle:
    case Operation::SubdivideAllFaces:
    case Operation::Crust:
    case Operation::Wireframe:
    case Operation::Wireframe2:
    case Operation::Columns:
    case Operation::Sponge:
    case Operation::ConnectMidpoints:
    case Operation::CutFaces:
    case Operation::CutEdges:
    case Operation::CutVertices:
    case Operation::Cleanup2gons:
    case Operation::CleanupWinged:
    case Operation::CleanupEdges:
      return true;
    default:
      return false;
    }
  }

  size_t openEdgesInTheWay( const DLFLObject& object, Operation operation ) {
    return needsClosedModel(operation) ? countOpenEdges(object) : 0;
  }

} // end namespace
