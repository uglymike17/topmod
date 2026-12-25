/*
 * The surface around part of a grid: see GridSurface.hh.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file GridSurface.cc
 */

#include "GridSurface.hh"

#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <utility>

namespace Shapes {

  namespace {

    // An edge of a grid cell: its lower corner and the axis along which it
    // runs. A corner is a number of 3 bits: x, y, z.
    struct CellEdge { int corner, axis; };
    typedef std::vector<CellEdge> Loop;

    CellEdge edgeBetween( int a, int b ) {
      const int along = a ^ b;
      return { std::min(a, b), along == 1 ? 0 : along == 2 ? 1 : 2 };
    }

    bool operator==( const CellEdge& a, const CellEdge& b ) { return a.corner == b.corner && a.axis == b.axis; }

    // The polygons that part the inside corners of a cell from the others. Bit
    // c of inside stands for corner c.
    std::vector<Loop> loopsOfACell( int inside ) {
      const auto in = [inside]( int corner ) { return (inside >> corner & 1) != 0; };
      std::vector<std::pair<CellEdge, CellEdge> > follows; // each edge, and the next one of its polygon
      for ( int axis = 0; axis < 3; ++axis ) {
	const int u = 1 << (axis + 1) % 3, v = 1 << (axis + 2) % 3;
	for ( int side : { 0, 1 << axis } ) {
	  // The corners of this side of the cell, counterclockwise from outside
	  int ring[4] = { side, side | u, side | u | v, side | v };
	  if ( side == 0 ) std::reverse(ring, ring + 4);
	  // Every run of inside corners is cut off from the rest. The cell on
	  // the other side of these 4 corners does the same, so that the two
	  // fit together: no holes, and no edge with more than 2 faces.
	  for ( int i = 0; i < 4; ++i ) {
	    const int a = ring[(i + 3) % 4], b = ring[i];
	    if ( in(a) || !in(b) ) continue;
	    int k = i;
	    while ( in(ring[(k + 1) % 4]) ) ++k;
	    follows.push_back({ edgeBetween(a, b), edgeBetween(ring[k % 4], ring[(k + 1) % 4]) });
	  }
	}
      }
      std::vector<Loop> loops;
      while ( !follows.empty() ) {
	const CellEdge start = follows.back().first;
	CellEdge at = follows.back().second;
	follows.pop_back();
	Loop loop(1, start);
	while ( !(at == start) ) {
	  loop.push_back(at);
	  const auto next = std::find_if(follows.begin(), follows.end(),
					 [&at]( const std::pair<CellEdge, CellEdge>& f ) { return f.first == at; });
	  at = next->second;
	  follows.erase(next);
	}
	loops.push_back(loop);
      }
      return loops;
    }

    void keepParts( Surface& surface, Parts parts ) {
      const size_t none = size_t(-1);
      std::vector<size_t> part(surface.points.size());
      for ( size_t p = 0; p < part.size(); ++p ) part[p] = p;
      const auto find = [&part]( size_t p ) {
	while ( part[p] != p ) { part[p] = part[part[p]]; p = part[p]; }
	return p;
      };
      for ( const DLFL::MeshFace& face : surface.faces ) {
	const size_t first = find(size_t(face[0]));
	for ( long long p : face ) part[find(size_t(p))] = first;
      }
      // Of two parts with as many faces, the one whose first face comes first
      std::vector<size_t> size(part.size(), 0), order;
      for ( const DLFL::MeshFace& face : surface.faces ) {
	const size_t name = find(size_t(face[0]));
	if ( size[name]++ == 0 ) order.push_back(name);
      }
      if ( order.size() < 2 ) return;
      std::vector<bool> keep(part.size(), false);
      if ( parts == LargestPart ) {
	size_t largest = order[0];
	for ( size_t name : order ) if ( size[name] > size[largest] ) largest = name;
	keep[largest] = true;
      }
      else {
	// The walls of a hollow look into it, so that their volume is negative
	std::vector<double> volume(part.size(), 0);
	for ( const DLFL::MeshFace& face : surface.faces ) {
	  const Vector3d& a = surface.points[size_t(face[0])];
	  for ( size_t i = 1; i + 1 < face.size(); ++i )
	    volume[find(size_t(face[0]))] += a * (surface.points[size_t(face[i])] % surface.points[size_t(face[i+1])]);
	}
	for ( size_t name : order ) keep[name] = volume[name] > 0;
      }

      Surface kept;
      std::vector<size_t> number(part.size(), none);
      for ( size_t p = 0; p < part.size(); ++p )
	if ( keep[find(p)] ) { number[p] = kept.points.size(); kept.points.push_back(surface.points[p]); }
      for ( const DLFL::MeshFace& face : surface.faces ) {
	if ( number[size_t(face[0])] == none ) continue;
	kept.faces.push_back(face);
	for ( long long& p : kept.faces.back() ) p = (long long)number[size_t(p)];
      }
      std::swap(surface, kept);
    }

  } // namespace

  std::string gridSurface( const Grid& grid, Surface& surface, Parts parts, const Crossing& crossing ) {
    surface = Surface();
    const size_t nx = grid.nx, ny = grid.ny, nz = grid.nz, count = grid.values.size();
    const auto text = []( size_t n ) { return std::to_string(n); };
    const std::string size = text(nx) + " x " + text(ny) + " x " + text(nz);
    if ( nx < 3 || ny < 3 || nz < 3 )
      return "The grid is " + size + " points; it needs at least 3 in each direction";
    // Divided rather than multiplied, which could overflow
    if ( count/nx/ny != nz || count % nx != 0 || count/nx % ny != 0 )
      return "A grid of " + size + " points needs as many values; there are " + text(count);
    if ( !(grid.cell > 0) || !std::isfinite(grid.cell) ) return "The size of a cell must be more than 0";
    for ( int k = 0; k < 3; ++k )
      if ( !std::isfinite(grid.position[k]) ) return "The position is not three numbers (x, y, z)";
    const std::vector<double>& values = grid.values;
    for ( size_t i = 0; i < count; ++i ) {
      if ( !std::isfinite(values[i]) ) return "Value " + text(i) + " is not a number";
      const size_t x = i % nx, y = i/nx % ny, z = i/nx/ny;
      if ( values[i] < 0 && (x == 0 || y == 0 || z == 0 || x == nx-1 || y == ny-1 || z == nz-1) )
	return "Value " + text(i) + ", on the outside of the grid, is negative: the surface would be open there";
    }

    std::vector<std::vector<Loop> > table;
    for ( int inside = 0; inside < 256; ++inside ) table.push_back(loopsOfACell(inside));
    const size_t step[3] = { 1, nx, nx*ny };
    size_t corner[8];
    for ( size_t c = 0; c < 8; ++c ) corner[c] = (c & 1)*step[0] + (c >> 1 & 1)*step[1] + (c >> 2)*step[2];

    std::unordered_map<size_t, long long> numbers; // the point on each grid edge: 3*(grid point) + axis
    for ( size_t z = 0; z + 1 < nz; ++z )
      for ( size_t y = 0; y + 1 < ny; ++y )
	for ( size_t x = 0; x + 1 < nx; ++x ) {
	  const size_t i = (z*ny + y)*nx + x;
	  int inside = 0;
	  for ( int c = 0; c < 8; ++c ) if ( values[i + corner[c]] < 0 ) inside |= 1 << c;
	  for ( const Loop& loop : table[size_t(inside)] ) {
	    DLFL::MeshFace face;
	    for ( const CellEdge& edge : loop ) {
	      const size_t at = i + corner[edge.corner];
	      const auto found = numbers.insert({ 3*at + size_t(edge.axis), (long long)surface.points.size() });
	      if ( found.second ) {
		double way;
		if ( crossing ) way = crossing(at, edge.axis);
		else way = values[at]/(values[at] - values[at + step[edge.axis]]);
		if ( std::isnan(way) ) return "The crossing after grid point " + text(at) + " is not a number";
		Vector3d point(double(at % nx), double(at/nx % ny), double(at/nx/ny));
		// Not quite up to the grid point, where faces would shrink to
		// nothing
		point[edge.axis] += std::min(std::max(way, 0.05), 0.95);
		surface.points.push_back(grid.position + point*grid.cell);
	      }
	      face.push_back(found.first->second);
	    }
	    surface.faces.push_back(face);
	  }
	}
    if ( parts != AllParts ) keepParts(surface, parts);
    return std::string();
  }

} // end namespace
