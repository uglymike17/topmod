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
#include "TMPatchObject.hh"
#include "ViewDrawing.hh"
#include "include/TexturedRenderer.hh"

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

// ---- Whether there is a model to draw

// The textured renderers draw nothing at all without a texture
inline bool drawsModel(const ViewScene& scene) {
	return scene.showObject && scene.renderer
		&& (scene.renderer->surface() != DLFLRenderer::Faces || !GeometryRenderer::instance()->useTexture || TexturedRenderer::texture.isValid());
}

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

// ---- The curved patches

inline std::vector<const TMPatch*> patchesOf(const ViewScene& scene) {
	std::vector<const TMPatch*> patches;
	for ( const TMPatchFace *face : scene.patchObject->list() ) for ( const TMPatch& patch : face->patches() ) if ( patch.size() == 4 ) patches.push_back(&patch);
	return patches;
}

inline Print printOfPatches(const std::vector<const TMPatch*>& patches, bool withNormals) {
	Print print;
	print.add(quint64(patches.size()));
	for ( const TMPatch *patch : patches ) {
		for ( int i = 0; i < 48; i++ ) print.add(double(patch->glPoints()[i]));
		for ( int i = 0; i < 64; i++ ) print.add(double(patch->glColors()[i]));
		if ( withNormals ) for ( int i = 0; i < 16; i++ ) print.add(patch->glNormal(i/4, i % 4));
	}
	return print;
}

// Some of the patches: as many as fit into one texture, with 16 texels of four numbers each
struct PatchTexels {
	int width, height, count;
	std::vector<float> points, colors, normals;
};

inline std::vector<PatchTexels> patchTexels(const std::vector<const TMPatch*>& patches, bool withNormals, int largestTexture) {
	std::vector<PatchTexels> parts;
	const size_t across = size_t(std::min(largestTexture, 2048)/16);
	for ( size_t first = 0; first < patches.size(); ) {
		const size_t some = std::min(patches.size() - first, across*size_t(largestTexture)), height = (some + across - 1)/across;
		PatchTexels part = { int(across*16), int(height), int(some), std::vector<float>(across*16*4*height), std::vector<float>(across*16*4*height),
			std::vector<float>(withNormals ? across*16*4*height : 0) };
		for ( size_t n = 0; n < some; n++ ) {
			const TMPatch& patch = *patches[first + n];
			for ( size_t i = 0; i < 16; i++ ) {
				const size_t at = (16*n + i)*4;
				for ( size_t k = 0; k < 3; k++ ) part.points[at + k] = float(patch.glPoints()[3*i + k]);
				for ( size_t k = 0; k < 4; k++ ) part.colors[at + k] = float(patch.glColors()[4*i + k]);
				if ( withNormals ) put(&part.normals[at], patch.glNormal(int(i/4), int(i % 4)));
			}
		}
		parts.push_back(std::move(part));
		first += some;
	}
	return parts;
}

// Each patch is filled as a grid of 12 by 12, whose corners are counted from 0 to 12 in both
// directions
inline std::vector<quint16> patchGrid() {
	std::vector<quint16> grid;
	for ( int row = 0; row < 12; row++ )
		for ( int i = 0; i < 12; i++ ) {
			const int a = 13*row + i, b = a + 13, c = b + 1, d = a + 1;
			for ( int corner : { a, b, d, d, b, c } ) grid.push_back(quint16(corner));
		}
	return grid;
}

// The lines on the patches that the Display menu asks for, as PatchRenderer::drawPatchOverlays
// has them: what the shader calls them, how many each patch has, and the part of the depth
struct PatchLines { int which, number; QColor color; double width, depthTo; };

inline std::vector<PatchLines> patchLines() {
	const GeometryRenderer& gr = *GeometryRenderer::instance();
	std::vector<PatchLines> lines;
	if ( gr.drawWireframe ) lines.push_back({ 0, 84, QColor::fromRgbF(0, 0, 0), 0.8, 1 - 0.0005 });
	if ( gr.drawSilhouette ) lines.push_back({ 1, 24, QColor::fromRgbF(0.4f, 0.6f, 0.4f), 3, 1 - 0.00055 });
	if ( gr.drawSilhouette || gr.drawVertices ) lines.push_back({ 2, 12, QColor::fromRgbF(0.2f, 0.2f, 0.3f), 3, 1 - 0.0006 });
	return lines;
}
// After those, the points, and then the normals
inline PatchLines patchNormals() { return { 3, 16, QColor::fromRgbF(0.2f, 0.8f, 0.2f), 1, 0 }; }
const double patchPointWidth = 5, patchPointDepth = 1 - 0.00075;
inline QColor patchPointColor() { return QColor::fromRgbF(0.5f, 1, 0); }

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

// The long ones through the origin. Those to the negative side are dashed.
struct LongAxes { std::vector<ColoredLine> negative, positive; };
const double longAxisWidth = 3;

inline LongAxes longAxes() {
	LongAxes axes;
	for ( int axis : { 0, 2, 1 } ) {
		Vector3d end;
		end[axis] = 10;
		const auto shade = [axis](int k, double strong) { return k == axis ? strong : 0.25; };
		// The colors of y and z are swapped
		axes.negative.push_back(coloredLine(Vector3d(), -end, shade(0, 0.5), shade(2, 0.5), shade(1, 0.5)));
		axes.positive.push_back(coloredLine(Vector3d(), end, shade(0, 0.6), shade(2, 0.6), shade(1, 0.6)));
	}
	return axes;
}

// Two pixels left out, and then two drawn. The size is that of the view, in pixels; lines of
// whole pixels are counted by their columns or rows.
inline std::vector<ColoredLine> dashes(const std::vector<ColoredLine>& lines, const QMatrix4x4& matrix, int width, int height, bool wholePixels) {
	const double view[2] = { double(width), double(height) };
	std::vector<ColoredLine> all;
	for ( const ColoredLine& l : lines ) {
		// As the shader: from where the line is in front of the near plane
		double p[4], q[4], first = 0, last = 1;
		for ( int row = 0; row < 4; row++ ) {
			p[row] = q[row] = double(matrix(row, 3));
			for ( int k = 0; k < 3; k++ ) { p[row] += double(matrix(row, k))*double(l.from[k]); q[row] += double(matrix(row, k))*double(l.to[k]); }
		}
		const double inP = p[2] + p[3], inQ = q[2] + q[3];
		if ( !(inP > 0 || inQ > 0) ) continue;
		if ( inP < 0 ) first = inP/(inP - inQ);
		else if ( inQ < 0 ) last = inP/(inP - inQ);
		double at[2][2], depths[2]; // on the screen, and how far from the eye
		for ( int end = 0; end < 2; end++ ) {
			const double t = end ? last : first;
			depths[end] = p[3] + t*(q[3] - p[3]);
			for ( int k = 0; k < 2; k++ ) at[end][k] = (p[k] + t*(q[k] - p[k]))/depths[end]*view[k]*0.5;
		}
		const double dx = at[1][0] - at[0][0], dy = at[1][1] - at[0][1];
		const double length = wholePixels ? std::max(std::fabs(dx), std::fabs(dy)) : std::hypot(dx, dy);
		if ( !(length > 0) || !std::isfinite(length) ) continue;
		// The part that can be in the view
		double begin = 0, end = 1;
		for ( int k = 0; k < 2; k++ ) {
			const double way = at[1][k] - at[0][k], border = view[k]*0.5 + 10;
			if ( way == 0 ) continue;
			const double a = (-border - at[0][k])/way, b = (border - at[0][k])/way;
			begin = std::max(begin, std::min(a, b));
			end = std::min(end, std::max(a, b));
		}
		const auto place = [&](double pixels, float *to) {
			const double s = std::min(1.0, pixels/length), t = first + (last - first)*s*depths[0]/(depths[1] + s*(depths[0] - depths[1]));
			for ( int k = 0; k < 3; k++ ) to[k] = float(l.from[k] + t*(double(l.to[k]) - double(l.from[k])));
		};
		for ( double from = 4*std::floor(begin*length/4) + 2; from < end*length; from += 4 ) {
			ColoredLine dash = l;
			place(from, dash.from);
			place(from + 2, dash.to);
			all.push_back(dash);
		}
	}
	return all;
}

// The small ones at the bottom left: how far from the border and how large, in the units
// of Qt
const double indicatorCorner = 10, indicatorSize = 50, indicatorWidth = 1.5;

inline QMatrix4x4 indicatorMatrix(PerspCamera& camera) {
	const Vector3d eye = normalized(camera.getEye() - camera.getCenter())*10.0, up = camera.getUp();
	QMatrix4x4 matrix;
	matrix.perspective(10, 1, 1, 100);
	matrix.lookAt(QVector3D(float(eye[0]), float(eye[1]), float(eye[2])), QVector3D(), QVector3D(float(up[0]), float(up[1]), float(up[2])));
	return matrix;
}
inline std::vector<ColoredLine> indicatorAxes() {
	return { coloredLine(Vector3d(), Vector3d(1, 0, 0), 1, 0.25, 0.25), coloredLine(Vector3d(), Vector3d(0, 0, 1), 0.25, 1, 0.25),
		coloredLine(Vector3d(), Vector3d(0, 1, 0), 0.25, 0.25, 1) };
}

}

#endif /* _DRAWING_SHAPES_HH_ */
