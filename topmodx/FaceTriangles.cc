/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#include "FaceTriangles.hh"

#include <algorithm>
#include <cmath>
#include <tuple>

namespace {

// How far a corner of a flat face may be beside its plane, and how straight a
// corner may be to count as straight: as parts of the size of the face
const double flatness = 1e-3;
const double straightness = 1e-10;

struct Point { double x, y; };

// Twice the area of the triangle, positive if it turns left at b
double turn(const Point& a, const Point& b, const Point& c) {
	return (b.x - a.x)*(c.y - b.y) - (b.y - a.y)*(c.x - b.x);
}

// The corners as seen from the front of the face, with the size of the face as 1.
// False if it isn't flat or has no area.
bool flatten(const std::vector<Vector3d>& corners, std::vector<Point>& flat) {
	const size_t n = corners.size();
	Vector3d low = corners[0], high = corners[0], middle;
	for ( const Vector3d& p : corners )
		for ( int k = 0; k < 3; k++ ) {
			low[k] = std::min(low[k], p[k]);
			high[k] = std::max(high[k], p[k]);
			middle[k] += p[k]/double(n);
		}
	const double size = std::max(high[0] - low[0], std::max(high[1] - low[1], high[2] - low[2]));
	// Written so that a number that isn't one fails too
	if ( !(size > 0) || !std::isfinite(size) || !std::isfinite(middle[0] + middle[1] + middle[2]) ) return false;

	std::vector<Vector3d> p(n);
	for ( size_t i = 0; i < n; i++ )
		for ( int k = 0; k < 3; k++ ) p[i][k] = (corners[i][k] - middle[k])/size;
	Vector3d normal;
	for ( size_t i = 0; i < n; i++ ) normal += p[i] % p[(i + 1) % n];
	const double area = norm(normal);
	if ( !(area > straightness) ) return false;
	normal /= area;
	for ( size_t i = 0; i < n; i++ ) if ( !(std::fabs(p[i]*normal) <= flatness) ) return false;

	// Two directions in the plane; the first is square to the axis that is
	// furthest from the normal
	int least = 0;
	for ( int k = 1; k < 3; k++ ) if ( std::fabs(normal[k]) < std::fabs(normal[least]) ) least = k;
	Vector3d axis;
	axis[least] = 1;
	const Vector3d right = normalized(axis % normal), up = normal % right;
	flat.resize(n);
	for ( size_t i = 0; i < n; i++ ) flat[i] = { p[i]*right, p[i]*up };
	return true;
}

bool equalPoints(const std::vector<Vector3d>& corners) {
	std::vector<std::tuple<double, double, double>> sorted;
	for ( const Vector3d& p : corners ) sorted.emplace_back(p[0], p[1], p[2]);
	std::sort(sorted.begin(), sorted.end());
	return std::adjacent_find(sorted.begin(), sorted.end()) != sorted.end();
}

// Cuts off one corner after the other, where nothing else of the face is inside
// the triangle. False if there is no such corner, as in a face that crosses itself.
bool cutCorners(const std::vector<Point>& p, std::vector<int>& triangles) {
	const int n = int(p.size());
	std::vector<int> before(n), after(n);
	for ( int i = 0; i < n; i++ ) { before[i] = (i + n - 1) % n; after[i] = (i + 1) % n; }
	const auto turnAt = [&](int i) { return turn(p[before[i]], p[i], p[after[i]]); };
	// Only these can be inside a triangle: the corners that don't turn left
	std::vector<int> inward;
	for ( int i = 0; i < n; i++ ) if ( turnAt(i) <= straightness ) inward.push_back(i);

	const auto canCut = [&](int i) {
		const int a = before[i], c = after[i];
		if ( turn(p[a], p[i], p[c]) <= straightness ) return false;
		const double left = std::min(p[a].x, std::min(p[i].x, p[c].x)), right = std::max(p[a].x, std::max(p[i].x, p[c].x));
		for ( int k : inward ) {
			if ( k == a || k == i || k == c || p[k].x < left || p[k].x > right ) continue;
			if ( turn(p[a], p[i], p[k]) >= -straightness && turn(p[i], p[c], p[k]) >= -straightness && turn(p[c], p[a], p[k]) >= -straightness ) return false;
		}
		return true;
	};
	const auto cut = [&](int i) {
		const int a = before[i], c = after[i];
		triangles.insert(triangles.end(), { a, i, c });
		after[a] = c; before[c] = a;
		inward.erase(std::remove_if(inward.begin(), inward.end(),
			[&](int k) { return k == i || ((k == a || k == c) && turnAt(k) > straightness); }), inward.end());
	};

	// However many corners there are, this ends soon enough
	double work = 0;
	int left = n, i = 0, tried = 0;
	while ( left > 3 ) {
		work += double(inward.size()) + 1;
		if ( work > 2e8 ) return false;
		if ( canCut(i) ) { cut(i); left--; tried = 0; }
		else if ( ++tried >= left ) {
			// Only straight corners may be in the way: a triangle without area is right there
			int k = after[i], looked = 0;
			while ( looked < left && std::fabs(turnAt(k)) > straightness ) { k = after[k]; looked++; }
			if ( looked == left ) return false;
			i = k;
			cut(i); left--; tried = 0;
		}
		i = after[i];
	}
	triangles.insert(triangles.end(), { before[i], i, after[i] });
	return turnAt(i) >= -straightness;
}

}

void splitFace(const std::vector<Vector3d>& corners, std::vector<int>& triangles) {
	triangles.clear();
	const int n = int(corners.size());
	if ( n < 3 ) return;
	std::vector<Point> flat;
	if ( n > 3 && flatten(corners, flat) ) {
		bool convex = true;
		for ( int i = 0; i < n && convex; i++ ) convex = turn(flat[(i + n - 1) % n], flat[i], flat[(i + 1) % n]) >= -straightness;
		if ( !convex && !equalPoints(corners) && cutCorners(flat, triangles) ) return;
	}
	triangles.clear();
	for ( int i = 1; i + 1 < n; i++ ) triangles.insert(triangles.end(), { 0, i, i + 1 });
}
