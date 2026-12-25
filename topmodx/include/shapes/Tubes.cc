/*
 * One closed surface around lines: see Tubes.hh.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file Tubes.cc
 */

#include "Tubes.hh"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace Shapes {

  namespace {

    // The distance to the surface of a bar, negative inside, and the direction
    // in which it grows
    struct Distance {
      double value;
      Vector3d away;
    };

    // A bar is what two balls and everything between them take up
    struct Bar {
      Vector3d a, along; // one end, and the direction to the other
      double length, ra, rb;
      double sine, cosine; // how the side slopes

      explicit Bar( const Line& line ) : a(line.start), length(0), ra(line.startRadius), rb(line.endRadius), sine(0), cosine(1) {
	Vector3d b = line.end;
	length = norm(b - a);
	if ( length <= std::fabs(ra - rb) ) { // one ball inside the other
	  if ( rb > ra ) { a = b; ra = rb; }
	  length = 0;
	}
	if ( length > 0 ) {
	  along = (b - a)/length;
	  sine = (ra - rb)/length;
	  cosine = std::sqrt(1 - sine*sine);
	}
      }

      static Distance ball( const Vector3d& p, double r ) {
	const double d = norm(p);
	return { d - r, d > 0 ? p/d : Vector3d(0, 0, 0) };
      }

      Distance distance( const Vector3d& point ) const {
	const Vector3d p = point - a;
	if ( length == 0 ) return ball(p, ra);
	const double y = p*along;
	const Vector3d side = p - along*y;
	const double x = norm(side);
	const double at = cosine*y - sine*x;
	if ( at <= 0 ) return ball(p, ra);
	if ( at >= cosine*length ) return ball(p - along*length, rb);
	return { cosine*x + sine*y - ra, (x > 0 ? side*(cosine/x) : Vector3d(0, 0, 0)) + along*sine };
      }
    };

    // The distance to two bars with a rounding of radius blend between them: as
    // a ball rolls into the corner between two planes that go the way the two
    // surfaces do here
    double joined( const Distance& a, const Distance& b, double blend ) {
      const double nearest = std::min(a.value, b.value);
      const double u = blend - a.value, v = blend - b.value, c = a.away*b.away;
      if ( u <= c*v || v <= c*u ) return nearest; // out of the corner
      const double sine2 = 1 - c*c;
      if ( sine2 < 1e-9 && c > 0 ) return nearest;
      const double distance = blend - std::sqrt(std::max(0.0, u*u + v*v - 2*u*v*c)/std::max(sine2, 1e-9));
      return std::max(std::min(distance, nearest), nearest - blend);
    }

    std::string number( double x ) {
      char text[40];
      snprintf(text, sizeof text, "%.3g", x);
      std::string s(text);
      std::replace(s.begin(), s.end(), ',', '.'); // in every language
      return s;
    }

  } // namespace

  std::string tubes( const std::vector<Line>& lines, double cell, double blend, Surface& surface ) {
    surface = Surface();
    if ( lines.empty() ) return "There are no lines";
    if ( !(cell > 0) || !std::isfinite(cell) ) return "The size of a cell must be more than 0";
    if ( !(blend >= 0) || !std::isfinite(blend) ) return "The rounding must be 0 or more";
    Vector3d low = lines[0].start, high = low;
    for ( size_t i = 0; i < lines.size(); ++i ) {
      const Line& line = lines[i];
      const std::string name = "Line " + std::to_string(i);
      for ( int k = 0; k < 3; ++k )
	if ( !std::isfinite(line.start[k]) || !std::isfinite(line.end[k]) ) return name + " has a coordinate that is not a number";
      for ( double r : { line.startRadius, line.endRadius } ) {
	if ( !(r > 0) || !std::isfinite(r) ) return name + " has a radius that is not more than 0";
	// A thinner bar could pass between the grid points
	if ( r < cell*(1 - 1e-9) )
	  return name + " is too thin for this grid: its radius is " + number(r) + ", and a cell " + number(cell)
	    + ". Use a radius of at least " + number(cell) + ", or smaller cells";
      }
      for ( int k = 0; k < 3; ++k ) {
	low[k] = std::min({ low[k], line.start[k] - line.startRadius, line.end[k] - line.endRadius });
	high[k] = std::max({ high[k], line.start[k] + line.startRadius, line.end[k] + line.endRadius });
      }
    }

    // The lines in the middle of the grid, with one layer of points around them
    Grid grid;
    size_t* const sizes[3] = { &grid.nx, &grid.ny, &grid.nz };
    const double most = 40e6;
    double count = 1;
    for ( int k = 0; k < 3; ++k ) {
      const double points = std::floor((high[k] - low[k])/cell + 1e-6) + 2;
      count *= points;
      if ( !(count <= most) )
	return "The lines need a grid of more than " + number(most/1e6) + " million points: use larger cells";
      *sizes[k] = size_t(points);
      grid.position[k] = (low[k] + high[k])/2 - (points - 1)/2*cell;
    }
    grid.cell = cell;
    const size_t n[3] = { grid.nx, grid.ny, grid.nz };
    // Further away than this, a bar changes nothing
    const double reach = 2*cell + 2*blend;
    grid.values.assign(n[0]*n[1]*n[2], reach);

    // The grid in blocks, each with the bars that come near it
    const size_t side = 8;
    size_t blocks[3];
    for ( int k = 0; k < 3; ++k ) blocks[k] = (n[k] + side - 1)/side;
    std::vector<Bar> bars;
    std::vector<std::vector<size_t> > close(blocks[0]*blocks[1]*blocks[2]);
    const double around = std::sqrt(3.0)/2*double(side - 1)*cell; // from the middle of a block to its corners
    for ( size_t i = 0; i < lines.size(); ++i ) {
      const Line& line = lines[i];
      bars.push_back(Bar(line));
      size_t first[3], last[3];
      const double r = std::max(line.startRadius, line.endRadius) + reach;
      for ( int k = 0; k < 3; ++k ) {
	const double from = (std::min(line.start[k], line.end[k]) - r - grid.position[k])/cell;
	const double to = (std::max(line.start[k], line.end[k]) + r - grid.position[k])/cell;
	first[k] = size_t(std::max(0.0, std::floor(from)))/side;
	last[k] = std::min(size_t(std::max(0.0, std::ceil(to))), n[k] - 1)/side;
      }
      for ( size_t z = first[2]; z <= last[2]; ++z )
	for ( size_t y = first[1]; y <= last[1]; ++y )
	  for ( size_t x = first[0]; x <= last[0]; ++x ) {
	    const Vector3d middle = grid.position + Vector3d(double(x), double(y), double(z))*(double(side)*cell)
	      + Vector3d(1, 1, 1)*(double(side - 1)/2*cell);
	    if ( bars.back().distance(middle).value < reach + around*(1 + 1e-9) ) close[(z*blocks[1] + y)*blocks[0] + x].push_back(i);
	  }
    }

    std::vector<Distance> here;
    for ( size_t i = 0; i < grid.values.size(); ++i ) {
      const size_t x = i % n[0], y = i/n[0] % n[1], z = i/n[0]/n[1];
      const std::vector<size_t>& candidates = close[(z/side*blocks[1] + y/side)*blocks[0] + x/side];
      if ( candidates.empty() ) continue;
      const Vector3d point = grid.position + Vector3d(double(x), double(y), double(z))*cell;
      double value = reach;
      here.clear();
      for ( size_t bar : candidates ) {
	const Distance d = bars[bar].distance(point);
	if ( d.value < reach ) here.push_back(d);
	value = std::min(value, d.value);
      }
      if ( blend > 0 )
	for ( size_t a = 0; a < here.size(); ++a )
	  for ( size_t b = a + 1; b < here.size(); ++b ) value = std::min(value, joined(here[a], here[b], blend));
      // The lines and what is between them stay within the outer layer; this
      // is for the last digits
      if ( x == 0 || y == 0 || z == 0 || x == n[0]-1 || y == n[1]-1 || z == n[2]-1 ) value = std::max(value, 1e-9*cell);
      grid.values[i] = value;
    }
    return gridSurface(grid, surface, OuterParts);
  }

} // end namespace
