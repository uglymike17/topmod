/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#include "CalculatedPicking.hh"
#include "FaceTriangles.hh"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <future>
#include <list>
#include <thread>

namespace {

// A point as the camera sees it: what is inside the area has x, y and z from -w
// to w, and z/w is its depth
struct Seen { double x, y, z, w; };

// The six sides of what can be found: how far inside each of them a point is
double inside(const Seen& p, int side) {
	switch ( side ) {
	case 0: return p.w + p.x;
	case 1: return p.w - p.x;
	case 2: return p.w + p.y;
	case 3: return p.w - p.y;
	case 4: return p.w + p.z;
	default: return p.w - p.z;
	}
}

// The sides that the point is outside of, as bits. A number that isn't one is
// outside of them all.
unsigned outside(const Seen& p) {
	return unsigned(!(p.x >= -p.w)) | unsigned(!(p.x <= p.w)) << 1 | unsigned(!(p.y >= -p.w)) << 2 | unsigned(!(p.y <= p.w)) << 3
		| unsigned(!(p.z >= -p.w)) << 4 | unsigned(!(p.z <= p.w)) << 5;
}

Seen between(const Seen& a, const Seen& b, double t) {
	return { a.x + t*(b.x - a.x), a.y + t*(b.y - a.y), a.z + t*(b.z - a.z), a.w + t*(b.w - a.w) };
}

double depthOf(const Seen& p) { return p.w > 0 ? 0.5*(p.z/p.w + 1) : 0; }

bool isNumber(const Seen& p) { return std::isfinite(p.x + p.y + p.z + p.w); }

// As OpenGL gives it: the whole range of the number
unsigned int asNumber(double depth) {
	return (unsigned int)std::floor(std::min(1.0, std::max(0.0, depth))*4294967295.0 + 0.5);
}

const double nothing = 2; // deeper than anything

class Area {
	double m[4][4];

public :
	Area(const ViewScene& scene, const PickArea& area) {
		double view[4][4], projection[4][4];
		scene.camera->getMatrices(scene.width, scene.height, view, projection);
		for ( int row = 0; row < 4; row++ )
			for ( int c = 0; c < 4; c++ ) {
				m[row][c] = 0;
				for ( int k = 0; k < 4; k++ ) m[row][c] += projection[row][k]*view[k][c];
			}
		// The area instead of the whole view, as gluPickMatrix does it. Like that,
		// it leaves the whole view if the area is empty.
		if ( area.width <= 0 || area.height <= 0 ) return;
		const double scaleX = double(scene.width)/area.width, scaleY = double(scene.height)/area.height;
		const double moveX = (scene.width - 2.0*area.x)/area.width, moveY = (scene.height - 2.0*area.y)/area.height;
		for ( int c = 0; c < 4; c++ ) {
			m[0][c] = scaleX*m[0][c] + moveX*m[3][c];
			m[1][c] = scaleY*m[1][c] + moveY*m[3][c];
		}
	}

	Seen see(const Vector3d& p) const {
		const double x = p[0], y = p[1], z = p[2];
		return { m[0][0]*x + m[0][1]*y + m[0][2]*z + m[0][3], m[1][0]*x + m[1][1]*y + m[1][2]*z + m[1][3],
			m[2][0]*x + m[2][1]*y + m[2][2]*z + m[2][3], m[3][0]*x + m[3][1]*y + m[3][2]*z + m[3][3] };
	}
};

// Each gives the depth of the nearest part that is inside, or nothing

double pointDepth(const Seen& p) { return outside(p) ? nothing : depthOf(p); }

double lineDepth(const Seen& a, const Seen& b) {
	const unsigned outA = outside(a), outB = outside(b);
	if ( (outA & outB) || !isNumber(a) || !isNumber(b) ) return nothing;
	double from = 0, to = 1;
	for ( int side = 0; side < 6; side++ ) {
		if ( !((outA | outB) >> side & 1) ) continue;
		const double inA = inside(a, side), inB = inside(b, side), t = inA/(inA - inB);
		if ( outA >> side & 1 ) from = std::max(from, t);
		else to = std::min(to, t);
	}
	if ( !(from <= to) ) return nothing;
	return std::min(depthOf(between(a, b, from)), depthOf(between(a, b, to)));
}

double triangleDepth(const Seen& a, const Seen& b, const Seen& c) {
	if ( !isNumber(a) || !isNumber(b) || !isNumber(c) ) return nothing;
	// Each side adds one corner at most. There is room for more, if the rounding
	// has bent it.
	Seen shapes[2][40];
	shapes[0][0] = a; shapes[0][1] = b; shapes[0][2] = c;
	int n = 3, now = 0;
	for ( int side = 0; side < 6; side++ ) {
		const Seen *in = shapes[now];
		Seen *out = shapes[1 - now];
		int kept = 0;
		for ( int i = 0; i < n; i++ ) {
			const Seen& p = in[i], & q = in[(i + 1) % n];
			const double dp = inside(p, side), dq = inside(q, side);
			if ( dp >= 0 ) out[kept++] = p;
			// From the outer to the inner point, also for the face on the other side
			// of this edge
			if ( (dp >= 0) != (dq >= 0) ) out[kept++] = dp >= 0 ? between(q, p, dq/(dq - dp)) : between(p, q, dp/(dp - dq));
		}
		if ( kept == 0 ) return nothing;
		n = kept;
		now = 1 - now;
	}
	double depth = nothing;
	for ( int i = 0; i < n; i++ ) depth = std::min(depth, depthOf(shapes[now][i]));
	return depth;
}

// Seen from its front: its corners go around counterclockwise. This is right also
// if a part of it is behind the camera.
bool toTheFront(const Seen& a, const Seen& b, const Seen& c) {
	return a.x*(b.y*c.w - c.y*b.w) - a.y*(b.x*c.w - c.x*b.w) + a.w*(b.x*c.y - c.x*b.y) > 0;
}

// The faces, edges and corners of a large model are all over the memory, and each
// is only found through the one before: reading them one by one is mostly waiting.
// So a number of faces or edges is read side by side first, when the processor can
// wait for all of them at once. That makes a click several times as fast.
const int sideBySide = 64;
std::atomic<size_t> alreadyRead; // so that the compiler doesn't leave the reading out

void readAhead(DLFLFacePtr *faces, int n) {
	DLFLFaceVertexPtr corners[sideBySide];
	size_t sum = 0;
	for ( int i = 0; i < n; i++ ) corners[i] = faces[i]->front();
	// The first corners are enough for most faces
	for ( int step = 0; step < 4; step++ ) {
		DLFLVertexPtr vertices[sideBySide];
		for ( int i = 0; i < n; i++ ) {
			vertices[i] = corners[i] ? corners[i]->vertex : NULL;
			corners[i] = corners[i] ? corners[i]->next() : NULL;
		}
		for ( int i = 0; i < n; i++ ) if ( vertices[i] ) sum += vertices[i]->coords[0] != 0;
	}
	alreadyRead.store(sum, std::memory_order_relaxed);
}

void readAhead(DLFLEdgePtr *edges, int n) {
	DLFLFaceVertexPtr ends[2*sideBySide];
	DLFLVertexPtr vertices[2*sideBySide];
	size_t sum = 0;
	for ( int i = 0; i < n; i++ ) edges[i]->getFaceVertexPointers(ends[2*i], ends[2*i + 1]);
	for ( int i = 0; i < 2*n; i++ ) vertices[i] = ends[i] ? ends[i]->vertex : NULL;
	for ( int i = 0; i < 2*n; i++ ) if ( vertices[i] ) sum += vertices[i]->coords[0] != 0;
	alreadyRead.store(sum, std::memory_order_relaxed);
}

// The items of a list. It is read from both ends at once, for the same reason.
template <class T> std::vector<T> itemsOf(const std::list<T>& list) {
	std::vector<T> items(list.size());
	size_t first = 0, last = items.size();
	auto forwards = list.begin();
	auto backwards = list.end();
	while ( last - first >= 2 ) {
		items[first++] = *forwards++;
		items[--last] = *--backwards;
	}
	if ( first < last ) items[first] = *forwards;
	return items;
}

// What look finds in the list, in its order. A large model is divided among some
// threads; look(items, how many, found) only reads the model.
template <class T, class Look> std::vector<PickHit<T>> findIn(const std::list<T>& list, const Look& look) {
	const std::vector<T> items = itemsOf(list);
	const auto lookFrom = [&](size_t from, size_t to) {
		std::vector<PickHit<T>> found;
		T some[sideBySide];
		for ( size_t i = from; i < to; i += sideBySide ) {
			const int n = int(std::min<size_t>(sideBySide, to - i));
			std::copy(items.begin() + i, items.begin() + i + n, some);
			readAhead(some, n);
			look(some, n, found);
		}
		return found;
	};
	const size_t enough = 10000; // for a thread: with less, starting it takes longer than it saves
	const size_t threads = std::min<size_t>(std::min<size_t>(8, std::max(1u, std::thread::hardware_concurrency())), items.size()/enough);
	if ( threads < 2 ) return lookFrom(0, items.size());
	std::vector<std::future<std::vector<PickHit<T>>>> others;
	for ( size_t i = 1; i < threads; i++ )
		others.push_back(std::async(std::launch::async, lookFrom, items.size()*i/threads, items.size()*(i + 1)/threads));
	std::vector<PickHit<T>> found = lookFrom(0, items.size()/threads);
	for ( auto& other : others ) {
		const std::vector<PickHit<T>> more = other.get();
		found.insert(found.end(), more.begin(), more.end());
	}
	return found;
}

}

std::vector<PickHit<DLFLVertexPtr>> CalculatedPicking::pickVertices(const ViewScene& scene, const PickArea& area) {
	const Area look(scene, area);
	std::vector<PickHit<DLFLVertexPtr>> found;
	for ( DLFLVertexPtr v : itemsOf(const_cast<const DLFLObject*>(scene.object)->getVertexList()) ) {
		const double depth = pointDepth(look.see(v->coords));
		if ( depth < nothing ) found.push_back({ asNumber(depth), v });
	}
	return found;
}

std::vector<PickHit<DLFLEdgePtr>> CalculatedPicking::pickEdges(const ViewScene& scene, const PickArea& area) {
	const Area look(scene, area);
	return findIn(const_cast<const DLFLObject*>(scene.object)->getEdgeList(), [&](DLFLEdgePtr *edges, int n, std::vector<PickHit<DLFLEdgePtr>>& found) {
	for ( int i = 0; i < n; i++ ) {
		const DLFLEdgePtr e = edges[i];
		DLFLFaceVertexPtr a, b;
		e->getFaceVertexPointers(a, b);
		if ( !a || !b || !a->vertex || !b->vertex ) continue;
		const double depth = lineDepth(look.see(a->vertex->coords), look.see(b->vertex->coords));
		if ( depth < nothing ) found.push_back({ asNumber(depth), e });
	}
	});
}

std::vector<PickHit<DLFLFacePtr>> CalculatedPicking::pickFaces(const ViewScene& scene, const PickArea& area, bool frontOnly) {
	const Area look(scene, area);
	return findIn(const_cast<const DLFLObject*>(scene.object)->getFaceList(), [&](DLFLFacePtr *faces, int count, std::vector<PickHit<DLFLFacePtr>>& found) {
	std::vector<Seen> seen;
	std::vector<Vector3d> corners;
	std::vector<int> triangles;
	for ( int which = 0; which < count; which++ ) {
		const DLFLFacePtr f = faces[which];
		const DLFLFaceVertexPtr first = f->front();
		if ( !first ) continue;
		// Most faces are beside the area: this has to be quick
		seen.clear();
		unsigned all = ~0u, any = 0;
		DLFLFaceVertexPtr corner = first;
		do {
			if ( corner->vertex ) {
				seen.push_back(look.see(corner->vertex->coords));
				const unsigned out = outside(seen.back());
				all &= out; any |= out;
			}
			corner = corner->next();
		} while ( corner != first );
		if ( all ) continue;

		double depth = nothing;
		const size_t n = seen.size();
		if ( n == 1 ) {
			// A face of one corner is a point, a bit in front of what is there
			depth = pointDepth(seen[0]);
			if ( depth < nothing ) depth *= 1 - 0.005;
		}
		else if ( n == 2 ) depth = lineDepth(seen[0], seen[1]);
		else if ( !any && !frontOnly ) for ( const Seen& p : seen ) depth = std::min(depth, depthOf(p));
		else {
			corners.clear();
			corner = first;
			do { if ( corner->vertex ) corners.push_back(corner->vertex->coords); corner = corner->next(); } while ( corner != first );
			splitFace(corners, triangles);
			for ( size_t i = 0; i < triangles.size(); i += 3 ) {
				const Seen& a = seen[triangles[i]], & b = seen[triangles[i + 1]], & c = seen[triangles[i + 2]];
				if ( frontOnly && !toTheFront(a, b, c) ) continue;
				depth = std::min(depth, triangleDepth(a, b, c));
			}
		}
		if ( depth < nothing ) found.push_back({ asNumber(depth), f });
	}
	});
}

std::vector<PickHit<DLFLFaceVertexPtr>> CalculatedPicking::pickCorners(const ViewScene& scene, const PickArea& area, DLFLFacePtr face) {
	const Area look(scene, area);
	std::vector<PickHit<DLFLFaceVertexPtr>> found;
	const DLFLFaceVertexPtr first = face->front();
	if ( !first ) return found;
	DLFLFaceVertexPtr corner = first;
	do {
		const double depth = corner->vertex ? pointDepth(look.see(corner->vertex->coords)) : nothing;
		if ( depth < nothing ) found.push_back({ asNumber(depth), corner });
		corner = corner->next();
	} while ( corner != first );
	return found;
}

std::vector<PickHit<int>> CalculatedPicking::pickAxes(const ViewScene& scene, const PickArea& area) {
	std::vector<PickHit<int>> found;
	if ( !scene.locator->vtx ) return found;
	// The axes are at the vertex, wherever it has gone
	scene.locator->coords = scene.locator->vtx->getCoords();
	const Area look(scene, area);
	const Seen start = look.see(scene.locator->coords);
	for ( int axis = 0; axis < 3; axis++ ) {
		Vector3d end = scene.locator->coords;
		end[axis] += 2;
		const double depth = lineDepth(start, look.see(end));
		if ( depth < nothing ) found.push_back({ asNumber(depth), axis });
	}
	return found;
}
