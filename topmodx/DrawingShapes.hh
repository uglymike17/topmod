/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#ifndef _DRAWING_SHAPES_HH_
#define _DRAWING_SHAPES_HH_

#include <QColor>
#include <QMatrix4x4>

#include "DrawingData.hh"
#include "GeometryRenderer.hh"
#include "ViewDrawing.hh"

/*!
	\file DrawingShapes.hh
	\brief Which lines and points a picture has, and how wide they are: for ShaderDrawing
	and RhiDrawing, so that both draw the same
*/

namespace drawing_data {

// ---- Where things are on the screen, with the depth of OpenGL, from -1 to 1

struct Matrices {
	QMatrix4x4 all;   // of a place in the scene
	QMatrix4x4 model; // of a place in the object, which has its own transformation
};

inline Matrices matricesOf(const ViewScene& scene) {
	double view[4][4], projection[4][4], object[16];
	scene.camera->getMatrices(scene.width, scene.height, view, projection);
	scene.object->tr.fillArrayColumnMajor(object);
	Matrices m;
	for ( int row = 0; row < 4; row++ )
		for ( int c = 0; c < 4; c++ ) {
			double sum = 0, whole = 0;
			for ( int k = 0; k < 4; k++ ) {
				sum += projection[row][k]*view[k][c];
				for ( int i = 0; i < 4; i++ ) whole += projection[row][k]*view[k][i]*object[4*c + i];
			}
			m.all(row, c) = float(sum);
			m.model(row, c) = float(whole);
		}
	return m;
}

// ---- How lines and points are drawn

// With several samples in each pixel, their exact shape (0). Otherwise whole pixels (1),
// or a smooth border (2).
inline int shapeKind(bool severalSamples, bool smooth) { return severalSamples ? 0 : smooth ? 2 : 1; }

// As wide as OpenGL draws its own lines: not less than the smallest width, which the
// usual 0.1 of edges and normals is, and in steps. Wider ones have no limit.
inline double lineWidth(double width, double least, double step) { return std::max(least, std::floor(width/step + 0.5)*step); }

// The corners of a point: a disc, or a square where a pixel has one sample
inline int dotSides(double width, int kind) { return kind == 0 ? std::min(64, std::max(32, int(std::ceil(3*width)))) : 4; }

// ---- The color of the faces, as GeometryRenderer has it

struct FaceColors {
	QColor color = Qt::white;
	int kind;                 // 0: color, 1: color and light, 2: light, 3: that of the material
};

inline FaceColors faceColors() {
	const GeometryRenderer& gr = *GeometryRenderer::instance();
	FaceColors c;
	if ( gr.useMaterial || gr.useColorable ) c.color.setRgbF(gr.renderColor[0], gr.renderColor[1], gr.renderColor[2], gr.renderColor[3]);
	c.kind = gr.useLighting ? (gr.useMaterial ? 1 : 2) : gr.useColorable ? 3 : 0;
	return c;
}

// ---- Faces of one or two corners

struct SmallShapes {
	std::vector<ColoredLine> lines[4]; // for each PictureWithin
	std::vector<ColoredDot> dots[4];
};

inline SmallShapes smallShapes(const std::vector<SmallFace>& faces, const FaceColors& colors) {
	SmallShapes shapes;
	const float base[4] = { float(colors.color.redF()), float(colors.color.greenF()), float(colors.color.blueF()), float(colors.color.alphaF()) };
	for ( const SmallFace& face : faces ) {
		const int within = face.corners[0].within;
		float shades[2][4];
		for ( int i = 0; i < 2; i++ ) {
			const Corner& c = face.corners[i];
			for ( int k = 0; k < 3; k++ ) shades[i][k] = colors.kind == 0 ? base[k] : colors.kind == 1 ? base[k]*c.light[k] : colors.kind == 2 ? c.light[k] : c.material[k]/255.f;
			shades[i][3] = colors.kind == 2 ? 1 : base[3];
		}
		if ( face.size == 1 ) {
			ColoredDot dot;
			std::copy(face.corners[0].place, face.corners[0].place + 3, dot.place);
			std::copy(shades[0], shades[0] + 4, dot.color);
			std::copy(face.corners[0].picture, face.corners[0].picture + 2, dot.picture);
			shapes.dots[within].push_back(dot);
			continue;
		}
		ColoredLine l;
		std::copy(face.corners[0].place, face.corners[0].place + 3, l.from);
		std::copy(face.corners[1].place, face.corners[1].place + 3, l.to);
		std::copy(shades[0], shades[0] + 4, l.fromColor);
		std::copy(shades[1], shades[1] + 4, l.toColor);
		std::copy(face.corners[0].picture, face.corners[0].picture + 2, l.fromPicture);
		std::copy(face.corners[1].picture, face.corners[1].picture + 2, l.toPicture);
		shapes.lines[within].push_back(l);
	}
	return shapes;
}
// Lines are as wide as those of the long axes, if these are drawn
inline double smallFaceWidth(const ViewScene& scene) { return scene.showAxes ? 3 : 1; }

// ---- The normals of the faces, and their middles

struct NormalPrints {
	double length;
	void operator()(DLFLFacePtr *faces, int n, Print& print) const {
		print.add(length);
		for ( int i = 0; i < n; i++ ) { print.add(middleOf(faces[i])); print.add(faces[i]->getNormal()); }
	}
};
struct NormalLines {
	double length;
	void operator()(DLFLFacePtr *faces, int n, std::vector<Line>& lines) const {
		for ( int i = 0; i < n; i++ ) {
			const Vector3d middle = middleOf(faces[i]);
			Line line;
			put(line.from, middle);
			put(line.to, middle + faces[i]->getNormal()*length);
			lines.push_back(line);
		}
	}
};

inline void addMiddlePrints(DLFLFacePtr *faces, int n, Print& print) {
	for ( int i = 0; i < n; i++ ) print.add(middleOf(faces[i]));
}
inline void addMiddles(DLFLFacePtr *faces, int n, std::vector<Dot>& dots) {
	for ( int i = 0; i < n; i++ ) {
		Dot dot;
		put(dot.place, middleOf(faces[i]));
		dots.push_back(dot);
	}
}

// ---- What is selected

inline void addOutlinePrints(DLFLFacePtr *faces, int n, Print& print) {
	std::vector<DLFLFaceVertexPtr> corners;
	for ( int i = 0; i < n; i++ ) {
		cornersOf(faces[i], corners);
		print.add(quint64(corners.size()));
		for ( DLFLFaceVertexPtr corner : corners ) print.add(corner->vertex->coords);
	}
}

// Of the selected faces, the triangles, and the lines and points of those with two corners
// and one
struct ChosenFaces {
	std::vector<Dot> triangles; // three each
	std::vector<Line> lines;
	std::vector<Dot> dots;
};

inline ChosenFaces chosenFaces(const std::vector<DLFLFacePtr>& faces) {
	ChosenFaces chosen;
	for ( const FaceData& part : readInParts<FaceData>(faces, [](DLFLFacePtr *some, int n, FaceData& data) { addFaces(some, n, data, false); }) ) {
		for ( quint32 i : part.triangles ) {
			Dot dot;
			std::copy(part.corners[i].place, part.corners[i].place + 3, dot.place);
			chosen.triangles.push_back(dot);
		}
		for ( const SmallFace& fewCorners : part.few ) {
			Line line;
			Dot dot;
			std::copy(fewCorners.corners[0].place, fewCorners.corners[0].place + 3, line.from);
			std::copy(fewCorners.corners[1].place, fewCorners.corners[1].place + 3, line.to);
			std::copy(line.from, line.from + 3, dot.place);
			if ( fewCorners.size == 2 ) chosen.lines.push_back(line);
			else chosen.dots.push_back(dot);
		}
	}
	return chosen;
}

inline std::vector<DLFLVertexPtr> verticesOfChosenCorners(const DLFLObject& object) {
	std::vector<DLFLVertexPtr> vertices;
	for ( DLFLFaceVertexPtr corner : object.sel_fvptr_array ) if ( corner->vertex ) vertices.push_back(corner->vertex);
	return vertices;
}

// ---- Axes

inline ColoredLine coloredLine(const Vector3d& from, const Vector3d& to, double r, double g, double b) {
	ColoredLine l = {};
	put(l.from, from);
	put(l.to, to);
	for ( float *c : { l.fromColor, l.toColor } ) { c[0] = float(r); c[1] = float(g); c[2] = float(b); c[3] = 1; }
	return l;
}

// At a vertex that is being moved. None without one.
inline std::vector<ColoredLine> locatorAxes(DLFLLocatorPtr locator) {
	std::vector<ColoredLine> axes;
	if ( !locator || !locator->vtx ) return axes;
	locator->coords = locator->vtx->getCoords();
	for ( int i = 0; i < 3; i++ ) {
		Vector3d end = locator->coords;
		end[i] += 2;
		const bool chosen = locator->getSelectedAxis() == i;
		axes.push_back(coloredLine(locator->coords, end, chosen || i == 0, chosen || i == 1, !chosen && i == 2));
	}
	return axes;
}

}

#endif /* _DRAWING_SHAPES_HH_ */
