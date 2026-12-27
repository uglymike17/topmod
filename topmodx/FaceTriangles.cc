/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#include "FaceTriangles.hh"

#include <algorithm>
#include <cmath>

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

// Whether a line goes through the inside of the triangle, and not only along its
// border. The triangle turns left.
bool goesThrough(const Point& from, const Point& to, const Point& a, const Point& b, const Point& c) {
	double first = 0, last = 1;
	const Point *corners[4] = { &a, &b, &c, &a };
	for ( int side = 0; side < 3; side++ ) {
		const double inFrom = turn(*corners[side], *corners[side + 1], from) - straightness;
		const double inTo = turn(*corners[side], *corners[side + 1], to) - straightness;
		if ( inFrom <= 0 && inTo <= 0 ) return false;
		if ( inFrom < 0 ) first = std::max(first, inFrom/(inFrom - inTo));
		else if ( inTo < 0 ) last = std::min(last, inFrom/(inFrom - inTo));
	}
	return first < last;
}

// Cuts off one corner after the other, where the triangle is inside the face and
// nothing else of the face is in it. False if there is no such corner.
//
// "Inside" is where the outline goes around once. A hole that an edge joins to the
// outline is outside: the outline goes around it once forwards and once backwards.
// Each triangle takes away a part where the outline went around once, and nothing
// is left in the end. So this can't succeed with a face that crosses itself: at a
// crossing there is always a part where the outline goes around another number of
// times.
bool cutCorners(const std::vector<Point>& p, std::vector<int>& triangles) {
	const int n = int(p.size());
	std::vector<int> before(n), after(n);
	for ( int i = 0; i < n; i++ ) { before[i] = (i + n - 1) % n; after[i] = (i + 1) % n; }
	const auto turnAt = [&](int i) { return turn(p[before[i]], p[i], p[after[i]]); };
	const auto samePlace = [&](int i, int k) { return p[i].x == p[k].x && p[i].y == p[k].y; };
	// Most triangles that can't be cut have one of these inside: the corners that
	// don't turn left
	std::vector<int> inward;
	for ( int i = 0; i < n; i++ ) if ( turnAt(i) <= straightness ) inward.push_back(i);

	// However many corners there are, this ends soon enough
	double work = 0;
	int left = n;

	// With touching, other corners may be on the border of the triangle. At its
	// corners they always may, as where an edge joins a hole to the outline.
	const auto canCut = [&](int i, bool touching) {
		const int a = before[i], c = after[i];
		if ( turnAt(i) <= straightness ) return false;
		const double low = std::min(p[a].x, std::min(p[i].x, p[c].x)), high = std::max(p[a].x, std::max(p[i].x, p[c].x));
		const double border = touching ? straightness : -straightness;
		work += double(inward.size());
		for ( int k : inward ) {
			if ( k == a || k == i || k == c || p[k].x < low || p[k].x > high || samePlace(k, a) || samePlace(k, i) || samePlace(k, c) ) continue;
			if ( turn(p[a], p[i], p[k]) >= border && turn(p[i], p[c], p[k]) >= border && turn(p[c], p[a], p[k]) >= border ) return false;
		}
		// The edges, and how often they go around the middle of the triangle
		const Point middle = { (p[a].x + p[i].x + p[c].x)/3, (p[a].y + p[i].y + p[c].y)/3 };
		int around = 0;
		work += left;
		int k = i;
		do {
			const Point& from = p[k], & to = p[after[k]];
			if ( k != a && k != i && std::max(from.x, to.x) > low && std::min(from.x, to.x) < high && goesThrough(from, to, p[a], p[i], p[c]) ) return false;
			if ( (from.y > middle.y) != (to.y > middle.y) && from.x + (middle.y - from.y)/(to.y - from.y)*(to.x - from.x) > middle.x )
				around += to.y > from.y ? 1 : -1;
			k = after[k];
		} while ( k != i );
		return around == 1;
	};
	const auto cut = [&](int i) {
		const int a = before[i], c = after[i];
		triangles.insert(triangles.end(), { a, i, c });
		after[a] = c; before[c] = a;
		left--;
		inward.erase(std::remove_if(inward.begin(), inward.end(),
			[&](int k) { return k == i || ((k == a || k == c) && turnAt(k) > straightness); }), inward.end());
		// An edge that goes back over itself can make a corner turn less
		for ( int k : { a, c } ) if ( turnAt(k) <= straightness && std::find(inward.begin(), inward.end(), k) == inward.end() ) inward.push_back(k);
	};

	int i = 0, tried = 0;
	while ( left > 3 ) {
		if ( work > 2e8 ) return false;
		if ( canCut(i, false) ) { cut(i); tried = 0; }
		else if ( ++tried >= left ) {
			// Only straight corners may be in the way, or an edge that goes back over
			// itself: a triangle without area is right there
			int k = after[i], looked = 0;
			while ( looked < left && std::fabs(turnAt(k)) > straightness ) { k = after[k]; looked++; }
			if ( looked == left ) {
				// Or parts of the face that touch each other
				looked = 0;
				while ( looked < left && work <= 2e8 && !canCut(k, true) ) { k = after[k]; looked++; }
				if ( looked == left || work > 2e8 ) return false;
			}
			i = k;
			cut(i); tried = 0;
		}
		i = after[i];
	}
	triangles.insert(triangles.end(), { before[i], i, after[i] });
	return turnAt(i) >= -straightness;
}

// All corners turn left or go straight on, and none goes back
bool isConvex(const std::vector<Point>& p) {
	const size_t n = p.size();
	for ( size_t i = 0; i < n; i++ ) {
		const Point& a = p[(i + n - 1) % n], & b = p[i], & c = p[(i + 1) % n];
		const double t = turn(a, b, c);
		if ( t < -straightness ) return false;
		if ( t <= straightness && (b.x - a.x)*(c.x - b.x) + (b.y - a.y)*(c.y - b.y) < 0 ) return false;
	}
	return true;
}

}

void splitFace(const std::vector<Vector3d>& corners, std::vector<int>& triangles) {
	triangles.clear();
	const int n = int(corners.size());
	if ( n < 3 ) return;
	std::vector<Point> flat;
	if ( n > 3 && flatten(corners, flat) && !isConvex(flat) && cutCorners(flat, triangles) ) return;
	triangles.clear();
	for ( int i = 1; i + 1 < n; i++ ) triangles.insert(triangles.end(), { 0, i, i + 1 });
}
