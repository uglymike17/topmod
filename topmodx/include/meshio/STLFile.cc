/*
 * STL files, text and binary. They hold triangles without saying which ones
 * belong together: each has its corners as coordinates. Triangles are
 * neighbours here when their corners are equal, or differ by rounding.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file STLFile.cc
 */

#include "Readers.hh"

#include <algorithm>
#include <cmath>
#include <functional>
#include <unordered_map>

using DLFL::MeshFace;
using DLFL::MeshFaceArray;
using DLFL::MeshReport;
using DLFL::Vector3dArray;

namespace MeshFile {

  namespace {

    // A binary file: 80 bytes of anything, the number of triangles, and 50
    // bytes for each
    const size_t HEADER = 84, TRIANGLE = 50;

    uint64_t binarySize( std::string_view contents ) {
      return HEADER + TRIANGLE * bytesAt(contents.data() + 80, 4);
    }

    void readBinary( std::string_view contents, Mesh& mesh ) {
      const size_t count = (contents.size() - HEADER) / TRIANGLE;
      mesh.points.reserve(3*count);
      mesh.faces.reserve(count);
      for ( size_t t = 0; t < count; ++t ) {
	// After the normal, which follows from the corners
	const char *at = contents.data() + HEADER + t*TRIANGLE + 12;
	for ( int corner = 0; corner < 3; ++corner, at += 12 ) {
	  const Vector3d p(floatAt(at), floatAt(at + 4), floatAt(at + 8));
	  if ( !std::isfinite(p[0]) || !std::isfinite(p[1]) || !std::isfinite(p[2]) )
	    throw Error{ "Triangle " + std::to_string(t+1) + " has a coordinate that is not a number" };
	  mesh.points.push_back(p);
	}
	const long long first = 3*(long long)t;
	mesh.faces.push_back({ first, first+1, first+2 });
      }
    }

    void readText( std::string_view contents, Mesh& mesh ) {
      Text text(contents);
      const auto expect = [&text]( const char *what ) {
	if ( lowerCase(text.word()) != what ) text.failWord(what);
      };
      if ( lowerCase(text.word()) != "solid" ) throw Error{ "This is not an STL file" };
      bool inside = true; // of a solid
      text.restOfLine(); // its name
      for ( ;; ) {
	const std::string word = lowerCase(text.word());
	if ( word.empty() ) {
	  if ( inside ) text.failEnd();
	  return;
	}
	if ( word == "solid" && !inside ) { inside = true; text.restOfLine(); continue; }
	if ( word == "endsolid" && inside ) { inside = false; text.restOfLine(); continue; }
	if ( word != "facet" || !inside ) text.failWord("facet");
	expect("normal");
	// Some programs write "nan" for the normal of a very thin triangle
	for ( int i = 0; i < 3; ++i ) if ( text.word().empty() ) text.failEnd();
	expect("outer");
	expect("loop");
	MeshFace face;
	std::string next;
	while ( (next = lowerCase(text.word())) == "vertex" ) {
	  Vector3d p;
	  for ( int i = 0; i < 3; ++i ) p[i] = text.toNumberOrFail(text.word());
	  face.push_back((long long)mesh.points.size());
	  mesh.points.push_back(p);
	}
	if ( next != "endloop" ) text.failWord("endloop");
	if ( face.size() < 3 ) text.fail("a facet has fewer than 3 corners");
	expect("endfacet");
	mesh.faces.push_back(face);
      }
    }

    struct Hash {
      size_t operator()( const Vector3d& p ) const {
	const std::hash<double> hash;
	size_t h = hash(p[0]);
	h = h*1000003 ^ hash(p[1]);
	return h*1000003 ^ hash(p[2]);
      }
    };
    struct Equal {
      bool operator()( const Vector3d& a, const Vector3d& b ) const { return a[0] == b[0] && a[1] == b[1] && a[2] == b[2]; }
    };

    // Puts the new number of each point into the faces. Corners that have
    // become one count once, and a face without 3 different ones is gone: its
    // neighbours then meet each other.
    MeshFaceArray renumber( const MeshFaceArray& faces, const std::vector<long long>& number ) {
      MeshFaceArray result;
      result.reserve(faces.size());
      MeshFace face, different;
      for ( const MeshFace& old : faces ) {
	face.clear();
	for ( long long p : old )
	  if ( face.empty() || face.back() != number[size_t(p)] ) face.push_back(number[size_t(p)]);
	while ( face.size() > 1 && face.front() == face.back() ) face.pop_back();
	different = face;
	std::sort(different.begin(), different.end());
	if ( std::unique(different.begin(), different.end()) - different.begin() >= 3 ) result.push_back(face);
      }
      return result;
    }

    void joinEqual( Mesh& mesh ) {
      std::unordered_map<Vector3d, long long, Hash, Equal> seen;
      seen.reserve(mesh.points.size() / 4);
      std::vector<long long> number;
      number.reserve(mesh.points.size());
      Vector3dArray points;
      for ( Vector3d p : mesh.points ) {
	for ( int i = 0; i < 3; ++i ) p[i] += 0.0; // -0 is 0
	const auto found = seen.emplace(p, (long long)points.size());
	if ( found.second ) points.push_back(p);
	number.push_back(found.first->second);
      }
      mesh.faces = renumber(mesh.faces, number);
      mesh.points.swap(points);
    }

    // The points at open edges
    std::vector<char> openPoints( const Mesh& mesh ) {
      std::vector<std::pair<long long, long long> > sides;
      for ( const MeshFace& face : mesh.faces )
	for ( size_t i = 0; i < face.size(); ++i ) {
	  const long long a = face[i], b = face[(i+1) % face.size()];
	  sides.push_back({ std::min(a,b), std::max(a,b) });
	}
      std::sort(sides.begin(), sides.end());
      std::vector<char> open(mesh.points.size(), 0);
      for ( size_t i = 0; i < sides.size(); ++i ) {
	if ( i+1 < sides.size() && sides[i] == sides[i+1] ) { ++i; continue; }
	open[size_t(sides[i].first)] = open[size_t(sides[i].second)] = 1;
      }
      return open;
    }

    // Joins the points at open edges that differ by no more than the
    // tolerance. Points elsewhere are left alone: the surface is closed there,
    // and what is so close together is a detail of the model.
    Mesh joinNear( const Mesh& mesh, double tolerance ) {
      const std::vector<char> open = openPoints(mesh);
      typedef std::unordered_map<uint64_t, std::vector<size_t> > Grid;
      Grid grid;
      // The largest coordinate is at most a million tolerances, which fits
      // in 21 bits with its sign
      const auto cell = [tolerance]( double x ) { return (long long)std::floor(x / tolerance); };
      const auto key = []( long long x, long long y, long long z ) {
	const long long half = 1 << 20;
	const uint64_t mask = (uint64_t(1) << 21) - 1;
	return (uint64_t(x + half) & mask) << 42 | (uint64_t(y + half) & mask) << 21 | (uint64_t(z + half) & mask);
      };
      std::vector<long long> number(mesh.points.size());
      for ( size_t p = 0; p < mesh.points.size(); ++p ) {
	number[p] = (long long)p;
	if ( !open[p] ) continue;
	const Vector3d& at = mesh.points[p];
	const long long x = cell(at[0]), y = cell(at[1]), z = cell(at[2]);
	double nearest = 2*tolerance;
	for ( long long i = x-1; i <= x+1; ++i )
	  for ( long long j = y-1; j <= y+1; ++j )
	    for ( long long k = z-1; k <= z+1; ++k ) {
	      const Grid::const_iterator there = grid.find(key(i, j, k));
	      if ( there == grid.end() ) continue;
	      for ( size_t q : there->second ) {
		const Vector3d& to = mesh.points[q];
		const double apart = std::max({ std::fabs(at[0]-to[0]), std::fabs(at[1]-to[1]), std::fabs(at[2]-to[2]) });
		if ( apart <= tolerance && apart < nearest ) { nearest = apart; number[p] = (long long)q; }
	      }
	    }
	if ( number[p] == (long long)p ) grid[key(x, y, z)].push_back(p);
      }
      Mesh joined;
      joined.points = mesh.points; // those not used any more are left out later
      joined.faces = renumber(mesh.faces, number);
      return joined;
    }

  } // namespace

  void readSTL( std::string_view contents, Mesh& mesh ) {
    // Text files start with "solid", and so do some binary ones: only the
    // size tells. A text file of the size that its bytes 81 to 84 would give
    // as a binary one has to have more than 25 GB.
    const bool solid = lowerCase(contents.substr(0, 5)) == "solid";
    const bool binary = contents.size() >= HEADER && contents.size() == binarySize(contents);
    const bool zeros = contents.substr(0, 1000).find('\0') != std::string_view::npos;
    if ( !binary && ( zeros || (!solid && lowerCase(Text(contents).word()) != "solid") ) ) {
      if ( contents.size() < HEADER ) throw Error{ "This is not an STL file, or it is cut off" };
      throw Error{ "This is not an STL file, or it is damaged or cut off: it has " + std::to_string(contents.size())
	+ " bytes, but a binary one with " + std::to_string(bytesAt(contents.data() + 80, 4)) + " triangles has "
	+ std::to_string(binarySize(contents)) };
    }
    if ( binary ) readBinary(contents, mesh);
    else readText(contents, mesh);
    if ( mesh.faces.empty() ) throw Error{ "The file holds no triangles" };

    double largest = 0;
    for ( const Vector3d& p : mesh.points )
      for ( int i = 0; i < 3; ++i ) largest = std::max(largest, std::fabs(p[i]));

    joinEqual(mesh);
    if ( mesh.faces.empty() ) throw Error{ "All triangles in the file are only points or lines" };

    // Where the surface is still open, the cause may be rounding: the last of
    // the 6 digits that text files usually have, or that of the binary numbers
    const MeshReport equal = DLFL::checkMesh(mesh.points, mesh.faces);
    if ( equal.ok() && equal.openEdges > 0 ) {
      Mesh joined = joinNear(mesh, largest * (binary ? 1e-6 : 1.1e-5));
      const MeshReport loose = DLFL::checkMesh(joined.points, joined.faces);
      if ( loose.ok() && loose.openEdges < equal.openEdges ) mesh = std::move(joined);
    }
  }

} // namespace MeshFile
