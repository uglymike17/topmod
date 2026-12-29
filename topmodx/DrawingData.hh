/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#ifndef _DRAWING_DATA_HH_
#define _DRAWING_DATA_HH_

#include <QtGlobal>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

#include "FaceTriangles.hh"
#include "ModelReading.hh"
#include "PicturePlaces.hh"

/*!
	\file DrawingData.hh
	\brief What the graphics card gets of a model, and how to see that it has changed:
	for ShaderDrawing and RhiDrawing
*/

namespace drawing_data {

// ---- What the graphics card gets

struct Corner {
	float place[3];
	float light[3];       // the color from the lighting, which can be more than 1
	float picture[2];     // the place in the texture
	quint8 material[3];
	quint8 within;        // the PictureWithin of the face
};
struct Line { float from[3], to[3]; };
struct ColoredLine { float from[3], to[3], fromColor[4], toColor[4], fromPicture[2], toPicture[2]; };
struct Dot { float place[3]; };
struct ColoredDot { float place[3], color[4], picture[2]; };

// A face of one corner is a point and one of two is a line
struct SmallFace { Corner corners[2]; int size; };

struct FaceData {
	std::vector<Corner> corners;
	std::vector<quint32> triangles;
	std::vector<SmallFace> few;
};

template <class To> void put(To *to, const Vector3d& from) { for ( int k = 0; k < 3; k++ ) to[k] = To(from[k]); }

inline Corner cornerData(DLFLFaceVertexPtr corner, const Vector2d& picture) {
	Corner c;
	put(c.place, corner->vertex->coords);
	put(c.light, corner->color.color);
	for ( int k = 0; k < 2; k++ ) c.picture[k] = float(picture[k]);
	return c;
}

// The corners of a face that are drawn
inline void cornersOf(DLFLFacePtr face, std::vector<DLFLFaceVertexPtr>& corners) {
	corners.clear();
	const DLFLFaceVertexPtr first = face->front();
	if ( !first ) return;
	DLFLFaceVertexPtr corner = first;
	do {
		if ( corner->vertex ) corners.push_back(corner);
		corner = corner->next();
	} while ( corner != first );
}

// Without texture coordinates, each face gets the whole picture
inline void addFaces(DLFLFacePtr *faces, int n, FaceData& data, bool wholePictures) {
	std::vector<DLFLFaceVertexPtr> corners;
	std::vector<Vector3d> places;
	std::vector<Vector2d> pictures;
	std::vector<int> triangles;
	for ( int i = 0; i < n; i++ ) {
		cornersOf(faces[i], corners);
		if ( corners.empty() ) continue;
		places.clear(); pictures.clear();
		for ( DLFLFaceVertexPtr corner : corners ) {
			places.push_back(corner->vertex->coords);
			pictures.push_back(corner->texcoord);
		}
		if ( wholePictures ) wholePicture(places, pictures);
		const quint8 within = quint8(picturePlaces(pictures));
		quint8 material[3] = { 0, 0, 0 };
		if ( const DLFLMaterialPtr m = faces[i]->material() )
			for ( int k = 0; k < 3; k++ ) material[k] = quint8(std::floor(std::min(1.0, std::max(0.0, m->color.color[k]))*255 + 0.5));
		if ( corners.size() < 3 ) {
			SmallFace fewCorners;
			fewCorners.size = int(corners.size());
			for ( int k = 0; k < 2; k++ ) {
				const size_t i = size_t(k) % corners.size();
				fewCorners.corners[k] = cornerData(corners[i], pictures[i]);
				std::copy(material, material + 3, fewCorners.corners[k].material);
				fewCorners.corners[k].within = within;
			}
			data.few.push_back(fewCorners);
			continue;
		}
		const quint32 first = quint32(data.corners.size());
		for ( size_t i = 0; i < corners.size(); i++ ) {
			data.corners.push_back(cornerData(corners[i], pictures[i]));
			std::copy(material, material + 3, data.corners.back().material);
			data.corners.back().within = within;
		}
		splitFace(places, triangles);
		for ( int t : triangles ) data.triangles.push_back(first + quint32(t));
	}
}

// ---- A number for everything that is drawn: with another one, it has changed

struct Print {
	quint64 number = 0xcbf29ce484222325ull;
	void add(quint64 v) {
		number = (number ^ v)*0x9e3779b97f4a7c15ull;
		number ^= number >> 32;
	}
	void add(double v) {
		quint64 bits;
		std::memcpy(&bits, &v, sizeof bits);
		add(bits);
	}
	void add(const Vector3d& v) { add(v[0]); add(v[1]); add(v[2]); }
	bool operator!=(const Print& other) const { return number != other.number; }
};

template <class T, class Read> Print printOf(const std::vector<T>& items, const Read& read) {
	Print all;
	all.add(quint64(items.size()));
	for ( const Print& part : readInParts<Print>(items, read) ) all.add(part.number);
	return all;
}

inline void addFacePrints(DLFLFacePtr *faces, int n, Print& print) {
	for ( int i = 0; i < n; i++ ) {
		const DLFLFaceVertexPtr first = faces[i]->front();
		quint64 size = 0;
		if ( first ) {
			DLFLFaceVertexPtr corner = first;
			do {
				if ( corner->vertex ) {
					print.add(corner->vertex->coords);
					print.add(corner->color.color);
					print.add(corner->texcoord[0]);
					print.add(corner->texcoord[1]);
					size++;
				}
				corner = corner->next();
			} while ( corner != first );
		}
		print.add(size);
		if ( const DLFLMaterialPtr m = faces[i]->material() ) print.add(m->color.color);
	}
}

// False for an edge without two ends
inline bool endsOf(DLFLEdgePtr edge, DLFLVertexPtr& from, DLFLVertexPtr& to) {
	DLFLFaceVertexPtr a, b;
	edge->getFaceVertexPointers(a, b);
	if ( !a || !b || !a->vertex || !b->vertex ) return false;
	from = a->vertex; to = b->vertex;
	return true;
}

inline void addEdgePrints(DLFLEdgePtr *edges, int n, Print& print) {
	for ( int i = 0; i < n; i++ ) {
		DLFLVertexPtr from, to;
		if ( !endsOf(edges[i], from, to) ) { print.add(quint64(1)); continue; }
		print.add(from->coords);
		print.add(to->coords);
	}
}

inline void addEdges(DLFLEdgePtr *edges, int n, std::vector<Line>& lines) {
	for ( int i = 0; i < n; i++ ) {
		DLFLVertexPtr from, to;
		if ( !endsOf(edges[i], from, to) ) continue;
		Line line;
		put(line.from, from->coords);
		put(line.to, to->coords);
		lines.push_back(line);
	}
}

inline void addVertexPrints(DLFLVertexPtr *vertices, int n, Print& print) {
	for ( int i = 0; i < n; i++ ) print.add(vertices[i]->coords);
}

inline void addVertices(DLFLVertexPtr *vertices, int n, std::vector<Dot>& dots) {
	for ( int i = 0; i < n; i++ ) {
		Dot dot;
		put(dot.place, vertices[i]->coords);
		dots.push_back(dot);
	}
}

inline Vector3d middleOf(DLFLFacePtr face) {
	Vector3d sum;
	int n = 0;
	const DLFLFaceVertexPtr first = face->front();
	if ( !first ) return sum;
	DLFLFaceVertexPtr corner = first;
	do {
		if ( corner->vertex ) { sum += corner->vertex->coords; n++; }
		corner = corner->next();
	} while ( corner != first );
	if ( n ) sum /= n;
	return sum;
}

template <class T> std::vector<T> joined(const std::vector<std::vector<T>>& parts) {
	std::vector<T> all;
	size_t size = 0;
	for ( const auto& part : parts ) size += part.size();
	all.reserve(size);
	for ( const auto& part : parts ) all.insert(all.end(), part.begin(), part.end());
	return all;
}

inline std::vector<DLFLFacePtr> facesInOrder(DLFLObjectPtr object) {
	std::vector<DLFLFacePtr> faces;
	for ( auto m = object->beginMaterial(); m != object->endMaterial(); ++m ) {
		const std::vector<DLFLFacePtr> more = itemsOf((*m)->faces);
		faces.insert(faces.end(), more.begin(), more.end());
	}
	return faces;
}

}

#endif /* _DRAWING_DATA_HH_ */
