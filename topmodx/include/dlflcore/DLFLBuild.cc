/*
 * Building a model from points and faces: see DLFLBuild.hh.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file DLFLBuild.cc
 */

#include "DLFLBuild.hh"

#include <algorithm>
#include <cmath>

using namespace std;

namespace DLFL {

  namespace {

    const size_t NONE = size_t(-1);

    // Above this, products of coordinates, as in normals and areas, overflow
    const double LARGEST = 1e60;

    // A side of a face, from one corner to the next. The corners of all faces
    // are numbered in one row.
    struct Side {
      long long low, high;  // the points at its ends
      size_t corner;        // where it starts
      bool upwards;         // from low to high
      size_t face;

      bool operator<( const Side& s ) const {
	if ( low != s.low ) return low < s.low;
	if ( high != s.high ) return high < s.high;
	return corner < s.corner;
      }
    };

    string edgeName( const Side& s ) {
      return "The edge between points " + to_string(s.low) + " and " + to_string(s.high);
    }

    // For each corner, the corner where the other side of its edge starts,
    // or NONE at an open edge
    MeshReport findTwins( const Vector3dArray& points, const MeshFaceArray& faces, vector<size_t>& twins ) {
      MeshReport report;
      if ( faces.empty() ) {
	report.error = "The model has no faces";
	return report;
      }
      for ( size_t p = 0; p < points.size(); ++p )
	for ( int k = 0; k < 3; ++k )
	  if ( !(fabs(points[p][k]) <= LARGEST) ) { // also when it is not a number
	    report.error = "Point " + to_string(p) + ( isfinite(points[p][k]) ? " is too far away" : " has a coordinate that is not a number" );
	    return report;
	  }

      vector<Side> sides;
      size_t corners = 0;
      for ( const MeshFace& face : faces ) corners += face.size();
      sides.reserve(corners);
      vector<char> used(points.size(), 0);
      MeshFace different;
      for ( size_t f = 0; f < faces.size(); ++f ) {
	const MeshFace& face = faces[f];
	const string name = "Face " + to_string(f);
	for ( long long p : face )
	  if ( p < 0 || (unsigned long long)p >= points.size() ) {
	    report.error = name + " uses point " + to_string(p) + ", but "
	      + ( points.empty() ? string("there are no points") : "the points are numbered 0 to " + to_string(points.size()-1) );
	    return report;
	  }
	different = face;
	sort(different.begin(), different.end());
	different.erase(unique(different.begin(), different.end()), different.end());
	if ( different.size() < 3 ) {
	  report.error = name + " has " + to_string(different.size()) + " different points; it needs at least 3";
	  return report;
	}
	for ( size_t i = 0; i < face.size(); ++i ) {
	  const long long a = face[i], b = face[(i+1) % face.size()];
	  if ( a == b ) {
	    report.error = name + " has point " + to_string(a) + " twice in a row";
	    return report;
	  }
	  const Side side = { min(a,b), max(a,b), sides.size(), a < b, f };
	  sides.push_back(side);
	  used[a] = 1;
	}
      }

      sort(sides.begin(), sides.end());
      twins.assign(corners, NONE);
      for ( size_t i = 0; i < sides.size(); ) {
	size_t end = i+1;
	while ( end < sides.size() && sides[end].low == sides[i].low && sides[end].high == sides[i].high ) ++end;
	if ( end - i > 2 ) {
	  report.error = edgeName(sides[i]) + " is used " + to_string(end-i) + " times, by faces "
	    + to_string(sides[i].face) + ", " + to_string(sides[i+1].face) + " and " + to_string(sides[i+2].face)
	    + ( end - i > 3 ? " and others" : "" ) + "; an edge can have only 2 sides";
	  return report;
	}
	if ( end - i == 2 ) {
	  if ( sides[i].upwards == sides[i+1].upwards ) {
	    report.error = "Faces " + to_string(sides[i].face) + " and " + to_string(sides[i+1].face)
	      + " go around in opposite directions: both run from point "
	      + to_string(sides[i].upwards ? sides[i].low : sides[i].high) + " to point "
	      + to_string(sides[i].upwards ? sides[i].high : sides[i].low);
	    return report;
	  }
	  twins[sides[i].corner] = sides[i+1].corner;
	  twins[sides[i+1].corner] = sides[i].corner;
	}
	else report.openEdges++;
	i = end;
      }
      report.unusedPoints = size_t(count(used.begin(), used.end(), 0));
      return report;
    }

    // A vertex is a ring of faces, or part of one at an open edge. Where
    // several rings meet in one point, each needs a vertex of its own. Gives
    // the vertex of each corner, and the point of each vertex: first the
    // points in their order, then the extra ones.
    void findVertices( const Vector3dArray& points, const MeshFaceArray& faces, const vector<size_t>& twins,
		       vector<size_t>& vertexOf, vector<size_t>& pointOf ) {
      const size_t corners = twins.size();
      vector<size_t> next(corners), previous(corners), pointAt(corners);
      size_t c = 0;
      for ( const MeshFace& face : faces ) {
	const size_t first = c, size = face.size();
	for ( size_t i = 0; i < size; ++i, ++c ) {
	  next[c] = first + (i+1) % size;
	  previous[c] = first + (i+size-1) % size;
	  pointAt[c] = size_t(face[i]);
	}
      }

      // Number the rings, each from its first corner
      vector<size_t> ringOf(corners, NONE), ringPoint;
      for ( size_t start = 0; start < corners; ++start ) {
	if ( ringOf[start] != NONE ) continue;
	const size_t ring = ringPoint.size();
	ringPoint.push_back(pointAt[start]);
	// One way around, back to the start or to an open edge, and then from
	// the start the other way
	size_t at = start;
	do {
	  ringOf[at] = ring;
	  at = twins[at] == NONE ? NONE : next[twins[at]];
	} while ( at != NONE && at != start );
	if ( at == NONE )
	  for ( at = twins[previous[start]]; at != NONE; at = twins[previous[at]] ) ringOf[at] = ring;
      }

      vector<size_t> firstRing(points.size(), NONE), vertexOfRing(ringPoint.size(), NONE);
      for ( size_t r = 0; r < ringPoint.size(); ++r )
	if ( firstRing[ringPoint[r]] == NONE ) firstRing[ringPoint[r]] = r;
      pointOf.clear();
      for ( size_t p = 0; p < points.size(); ++p )
	if ( firstRing[p] != NONE ) { vertexOfRing[firstRing[p]] = pointOf.size(); pointOf.push_back(p); }
      for ( size_t r = 0; r < ringPoint.size(); ++r )
	if ( vertexOfRing[r] == NONE ) { vertexOfRing[r] = pointOf.size(); pointOf.push_back(ringPoint[r]); }
      vertexOf.resize(corners);
      for ( size_t i = 0; i < corners; ++i ) vertexOf[i] = vertexOfRing[ringOf[i]];
    }

  } // namespace

  MeshReport checkMesh( const Vector3dArray& points, const MeshFaceArray& faces ) {
    vector<size_t> twins, vertexOf, pointOf;
    MeshReport report = findTwins(points, faces, twins);
    if ( !report.ok() ) return report;
    findVertices(points, faces, twins, vertexOf, pointOf);
    report.splitPoints = pointOf.size() + report.unusedPoints - points.size();
    return report;
  }

  MeshReport buildMesh( DLFLObject& object, const Vector3dArray& points, const MeshFaceArray& faces ) {
    vector<size_t> twins, vertexOf, pointOf;
    MeshReport report = findTwins(points, faces, twins);
    if ( !report.ok() ) return report;
    findVertices(points, faces, twins, vertexOf, pointOf);
    report.splitPoints = pointOf.size() + report.unusedPoints - points.size();

    // Everything is right: only now does the object change
    object.clearSelected();
    object.reset();

    vector<DLFLVertexPtr> vertices;
    vertices.reserve(pointOf.size());
    for ( size_t p : pointOf ) {
      vertices.push_back(new DLFLVertex(points[p]));
      object.addVertexPtr(vertices.back());
    }
    vector<DLFLFaceVertexPtr> corners;
    corners.reserve(twins.size());
    for ( const MeshFace& face : faces ) {
      DLFLFacePtr fp = new DLFLFace;
      for ( size_t i = 0; i < face.size(); ++i ) {
	DLFLFaceVertexPtr corner = new DLFLFaceVertex;
	corner->vertex = vertices[vertexOf[corners.size()]];
	fp->addVertexPtr(corner);
	corners.push_back(corner);
      }
      object.addFacePtr(fp);
      fp->updateFacePointers();
      fp->addFaceVerticesToVertices();
    }
    // An open edge has the two ends of its one side as its corners, as in a
    // model read from an OBJ file
    for ( size_t c = 0; c < corners.size(); ++c ) {
      if ( twins[c] != NONE && twins[c] < c ) continue;
      DLFLFaceVertexPtr other = twins[c] == NONE ? corners[c]->next() : corners[twins[c]];
      DLFLEdgePtr edge = new DLFLEdge(corners[c], other, false);
      object.addEdgePtr(edge);
      corners[c]->setEdgePtr(edge);
      if ( twins[c] != NONE ) other->setEdgePtr(edge);
    }
    object.makeUnique();
    object.computeNormals();
    return report;
  }

  bool isOpenEdge( const DLFLEdge& edge ) {
    DLFLFaceVertexPtr a, b;
    edge.getCorners(a, b);
    // A proper edge can also have two corners in a row, at the end of a line
    // into a face; its second side then runs back to where the first starts
    return a && b && a->next() == b && b->next()->vertex != a->vertex;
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
      if ( b && !isOpenEdge(*edge) ) b->setEdgePtr(edge);
    }
  }

} // end namespace
