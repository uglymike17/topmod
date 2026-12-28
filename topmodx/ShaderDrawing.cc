/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#include "ShaderDrawing.hh"
#include "FaceTriangles.hh"
#include "ModelReading.hh"
#include "PicturePlaces.hh"
#include "include/TexturedRenderer.hh"

#include <QMatrix4x4>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLVersionFunctionsFactory>

#include <cmath>
#include <cstddef>
#include <cstring>
#include <map>
#include <string>

namespace {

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

Corner cornerData(DLFLFaceVertexPtr corner, const Vector2d& picture) {
	Corner c;
	put(c.place, corner->vertex->coords);
	put(c.light, corner->color.color);
	for ( int k = 0; k < 2; k++ ) c.picture[k] = float(picture[k]);
	return c;
}

// The corners of a face that are drawn
void cornersOf(DLFLFacePtr face, std::vector<DLFLFaceVertexPtr>& corners) {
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
void addFaces(DLFLFacePtr *faces, int n, FaceData& data, bool wholePictures) {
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

void addFacePrints(DLFLFacePtr *faces, int n, Print& print) {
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
bool endsOf(DLFLEdgePtr edge, DLFLVertexPtr& from, DLFLVertexPtr& to) {
	DLFLFaceVertexPtr a, b;
	edge->getFaceVertexPointers(a, b);
	if ( !a || !b || !a->vertex || !b->vertex ) return false;
	from = a->vertex; to = b->vertex;
	return true;
}

void addEdgePrints(DLFLEdgePtr *edges, int n, Print& print) {
	for ( int i = 0; i < n; i++ ) {
		DLFLVertexPtr from, to;
		if ( !endsOf(edges[i], from, to) ) { print.add(quint64(1)); continue; }
		print.add(from->coords);
		print.add(to->coords);
	}
}

void addEdges(DLFLEdgePtr *edges, int n, std::vector<Line>& lines) {
	for ( int i = 0; i < n; i++ ) {
		DLFLVertexPtr from, to;
		if ( !endsOf(edges[i], from, to) ) continue;
		Line line;
		put(line.from, from->coords);
		put(line.to, to->coords);
		lines.push_back(line);
	}
}

void addVertexPrints(DLFLVertexPtr *vertices, int n, Print& print) {
	for ( int i = 0; i < n; i++ ) print.add(vertices[i]->coords);
}

void addVertices(DLFLVertexPtr *vertices, int n, std::vector<Dot>& dots) {
	for ( int i = 0; i < n; i++ ) {
		Dot dot;
		put(dot.place, vertices[i]->coords);
		dots.push_back(dot);
	}
}

Vector3d middleOf(DLFLFacePtr face) {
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

// ---- Shaders

const char version[] = "#version 330 core\n";

const char faceVertex[] = R"(
uniform mat4 matrix;
uniform vec4 color;
uniform int colors;     // 0: color, 1: color and light, 2: light, 3: that of the material
layout(location = 0) in vec3 place;
layout(location = 1) in vec3 light;
layout(location = 2) in vec4 material;
layout(location = 3) in vec2 picturePlace;
out vec4 shade;
out vec2 spot;
flat out int within;
void main() {
	vec4 c = color;
	if ( colors == 1 ) c.rgb *= light;
	else if ( colors == 2 ) c = vec4(light, 1.0);
	else if ( colors == 3 ) c.rgb = material.rgb;
	shade = clamp(c, 0.0, 1.0);
	spot = picturePlace;
	within = int(material.a*255.0 + 0.5);
	gl_Position = matrix*vec4(place, 1.0);
}
)";

// For a whole face or shape, in which directions it is PictureWithin
const char withinOfFace[] = "flat in int within;\n";
const char withinOfShape[] = "uniform int within;\n";

// The picture four times: repeated in both directions, or not across, not down, or in
// neither, where the pixels at its border don't mix with those of the other edge
const char pictureAt[] = R"(
uniform sampler2D repeated, onceAcross, onceDown, once;
vec4 pictureAt(vec2 at) {
	vec2 x = dFdx(at), y = dFdy(at);
	if ( within == 3 ) return textureGrad(once, at, x, y);
	if ( within == 2 ) return textureGrad(onceDown, at, x, y);
	if ( within == 1 ) return textureGrad(onceAcross, at, x, y);
	return textureGrad(repeated, at, x, y);
}
)";

const char faceFragment[] = R"(
uniform bool textured;
in vec4 shade;
in vec2 spot;
layout(location = 0) out vec4 result;
void main() { result = textured ? shade*pictureAt(spot) : shade; }
)";

// The curved patches of three degrees. The textures have 16 texels for each patch.
const char patchPoints[] = R"(
uniform sampler2D points, pointColors, pointNormals;
vec4 control(sampler2D values, int i) {
	int across = textureSize(values, 0).x/16;
	return texelFetch(values, ivec2(gl_InstanceID % across*16 + i, gl_InstanceID/across), 0);
}
vec4 weights(float t) {
	float s = 1.0 - t;
	return vec4(s*s*s, 3.0*s*s*t, 3.0*s*t*t, t*t*t);
}
vec4 onPatch(sampler2D values, vec2 at) {
	vec4 u = weights(at.x), v = weights(at.y), sum = vec4(0.0);
	for ( int row = 0; row < 4; row++ )
		for ( int i = 0; i < 4; i++ ) sum += u[i]*v[row]*control(values, 4*row + i);
	return sum;
}
)";

const char patchVertex[] = R"(
uniform mat4 matrix;
out vec4 shade;
out vec2 spot;
void main() {
	vec2 at = vec2(gl_VertexID % 13, gl_VertexID/13)/12.0;
	shade = clamp(onPatch(pointColors, at), 0.0, 1.0);
	spot = vec2(0.0);
	gl_Position = matrix*vec4(onPatch(points, at).xyz, 1.0);
}
)";

// Where a line begins and ends, and which corner of its rectangle this is: beside
// its begin (0 and 1) or its end (2 and 3)
const char lineEnds[] = R"(
layout(location = 0) in vec3 from;
layout(location = 1) in vec3 to;
layout(location = 2) in vec4 fromColor;
layout(location = 3) in vec4 toColor;
layout(location = 4) in vec2 fromPicture;
layout(location = 5) in vec2 toPicture;
int ends(out vec3 a, out vec3 b, out vec4 aColor, out vec4 bColor, out vec2 aSpot, out vec2 bSpot) {
	a = from; b = to;
	aColor = fromColor; bColor = toColor;
	aSpot = fromPicture; bSpot = toPicture;
	return gl_VertexID;
}
)";

const char patchLineEnds[] = R"(
uniform int lines;      // 0: a grid, 1: the two borders at the outside, 2: only the first, 3: normals
uniform vec4 color;
int ends(out vec3 a, out vec3 b, out vec4 aColor, out vec4 bColor, out vec2 aSpot, out vec2 bSpot) {
	int line = gl_VertexID/6;
	aColor = bColor = color;
	aSpot = bSpot = vec2(0.0);
	if ( lines == 3 ) {
		a = control(points, line).xyz;
		b = a + 0.25*control(pointNormals, line).xyz;
	}
	else {
		vec2 p, q;
		if ( lines == 0 ) {
			int k = line % 42;
			p = vec2(k % 6, k/6)/6.0;
			q = p + vec2(1.0/6.0, 0.0);
			if ( line >= 42 ) { p = p.yx; q = q.yx; }
		}
		else {
			p = vec2(line % 12, 0)/12.0;
			q = p + vec2(1.0/12.0, 0.0);
			if ( line >= 12 ) { p = vec2(1.0, p.x); q = vec2(1.0, q.x); }
		}
		a = onPatch(points, p).xyz;
		b = onPatch(points, q).xyz;
	}
	int corners[6] = int[6](0, 1, 2, 2, 1, 3);
	return corners[gl_VertexID % 6];
}
)";

const char lineVertex[] = R"(
uniform mat4 matrix;
uniform vec2 area;      // the size of the view, in pixels
uniform float width;
uniform int kind;       // of the shape: 0 for several samples in a pixel, 1 for one sample, 2 smooth
// The border of the first pixel that a line of whole pixels has there, or of the one
// after its last: as OpenGL has it, a pixel is drawn when the line leaves the diamond
// around its middle
vec2 firstPixel(vec2 place, vec2 along, bool atBegin) {
	bool level = abs(along.x) >= abs(along.y);
	float length_ = level ? along.x : along.y;
	if ( length_ == 0.0 ) return place;
	vec2 off = place - (floor(place) + 0.5);
	float past = (level ? off.x : off.y)*sign(length_);
	bool inside = abs(off.x) + abs(off.y) < 0.5;
	bool before = atBegin ? inside || past < 0.0 : inside || past <= 0.0;
	return place + along*(((before ? -0.5 : 0.5) - past)/abs(length_));
}

out vec4 shade;
out vec2 spot;
noperspective out vec2 at; // in pixels: along the line, and beside its middle
flat out float size;
void main() {
	vec3 a, b;
	vec4 aColor, bColor;
	vec2 aSpot, bSpot;
	int corner = ends(a, b, aColor, bColor, aSpot, bSpot);
	vec4 p = matrix*vec4(a, 1.0), q = matrix*vec4(b, 1.0);
	shade = vec4(0.0); spot = vec2(0.0); at = vec2(0.0); size = 0.0;
	gl_Position = vec4(0.0, 0.0, 2.0, 1.0);
	// Only what is in front of the near plane has a place on the screen
	float inP = p.z + p.w, inQ = q.z + q.w;
	if ( !(inP > 0.0 || inQ > 0.0) ) return;
	if ( inP < 0.0 ) {
		float t = inP/(inP - inQ);
		p = mix(p, q, t); aColor = mix(aColor, bColor, t); aSpot = mix(aSpot, bSpot, t);
	}
	else if ( inQ < 0.0 ) {
		float t = inQ/(inQ - inP);
		q = mix(q, p, t); bColor = mix(bColor, aColor, t); bSpot = mix(bSpot, aSpot, t);
	}
	// And only the part in the view, or a bit outside: some software OpenGL loses one
	// of the two triangles of a line that goes on far outside, and it becomes a wedge
	vec2 border = 1.0 + (width + 6.0)/(area*0.5);
	vec4 insideP = vec4(border*p.w - p.xy, border*p.w + p.xy), insideQ = vec4(border*q.w - q.xy, border*q.w + q.xy);
	float first = 0.0, last = 1.0;
	for ( int i = 0; i < 4; i++ ) {
		if ( insideP[i] < 0.0 && insideQ[i] < 0.0 ) return;
		if ( insideP[i] < 0.0 ) first = max(first, insideP[i]/(insideP[i] - insideQ[i]));
		else if ( insideQ[i] < 0.0 ) last = min(last, insideP[i]/(insideP[i] - insideQ[i]));
	}
	if ( first > last ) return;
	vec4 wholeP = p, wholeColor = aColor;
	vec2 wholeSpot = aSpot;
	if ( first > 0.0 ) { p = mix(wholeP, q, first); aColor = mix(wholeColor, bColor, first); aSpot = mix(wholeSpot, bSpot, first); }
	if ( last < 1.0 ) { q = mix(wholeP, q, last); bColor = mix(wholeColor, bColor, last); bSpot = mix(wholeSpot, bSpot, last); }
	vec2 begin = p.xy/p.w*area*0.5, end = q.xy/q.w*area*0.5, along = end - begin;
	size = length(along);
	vec2 direction = size > 0.0 ? along/size : vec2(1.0, 0.0);
	vec2 beside = vec2(-direction.y, direction.x);
	float half_ = 0.5*width, longer = 0.0;
	if ( kind == 1 ) {
		// The same number of pixels in each column, or in each row if it is steep
		beside = abs(along.x) >= abs(along.y) ? vec2(0.0, 1.0) : vec2(1.0, 0.0);
		half_ = 0.5*max(1.0, floor(width + 0.5));
		vec2 middle = area*0.5; // which can be half a pixel
		begin = firstPixel(begin + middle, along, true) - middle;
		end = firstPixel(end + middle, along, false) - middle;
	}
	else if ( kind == 2 ) { half_ += 1.0; longer = 1.0; }
	bool atEnd = corner >= 2;
	float side = corner % 2 == 0 ? -1.0 : 1.0;
	vec4 near = atEnd ? q : p;
	vec2 screen = (atEnd ? end + longer*direction : begin - longer*direction) + side*half_*beside;
	at = vec2(atEnd ? size + longer : -longer, side*half_);
	shade = clamp(atEnd ? bColor : aColor, 0.0, 1.0);
	spot = atEnd ? bSpot : aSpot;
	gl_Position = vec4(screen/(area*0.5)*near.w, near.zw);
}
)";

const char lineFragment[] = R"(
uniform float width;
uniform int kind;
uniform bool textured;
in vec4 shade;
in vec2 spot;
noperspective in vec2 at;
flat in float size;
layout(location = 0) out vec4 result;
// How much of the pixel around x is from low to high
float part(float x, float low, float high) { return clamp(min(x + 0.5, high) - max(x - 0.5, low), 0.0, 1.0); }
void main() {
	result = textured ? shade*pictureAt(spot) : shade;
	if ( kind == 2 ) {
		float covered = floor(part(at.y, -0.5*width, 0.5*width)*part(at.x, -0.1, size + 0.1)*16.0 + 0.5)/16.0;
		if ( covered <= 0.0 ) discard;
		result.a *= covered;
	}
}
)";

const char dotPlace[] = R"(
layout(location = 0) in vec3 place;
layout(location = 1) in vec4 dotColor;
layout(location = 2) in vec2 picturePlace;
vec3 middle(out vec4 c, out vec2 s) { c = dotColor; s = picturePlace; return place; }
)";

const char patchDotPlace[] = R"(
uniform int which;
uniform vec4 color;
vec3 middle(out vec4 c, out vec2 s) { c = color; s = vec2(0.0); return control(points, which).xyz; }
)";

// A disc, or a square where a pixel has one sample
const char dotVertex[] = R"(
uniform mat4 matrix;
uniform vec2 area;
uniform float width;
uniform int kind;
uniform int sides;
out vec4 shade;
out vec2 spot;
void main() {
	vec4 p = matrix*vec4(middle(shade, spot), 1.0);
	shade = clamp(shade, 0.0, 1.0);
	gl_Position = vec4(0.0, 0.0, 2.0, 1.0);
	// All of it is drawn or nothing
	if ( !(all(lessThanEqual(abs(p.xyz), vec3(p.w))) && p.w > 0.0) ) return;
	int k = gl_VertexID % 2 == 0 ? gl_VertexID/2 : sides - (gl_VertexID + 1)/2;
	float turn = 6.28318530718/float(sides);
	vec2 beside;
	float wide = max(1.0, floor(width + 0.5));
	if ( kind == 0 ) beside = 0.5*width*vec2(cos(turn*float(k)), sin(turn*float(k)));
	else {
		// Whole pixels, with the middle where OpenGL puts it
		vec2 at = (p.xy/p.w + 1.0)*area*0.5;
		at = mod(wide, 2.0) == 0.0 ? floor(at + 0.5) : floor(at) + 0.5;
		p.xy = (at/(area*0.5) - 1.0)*p.w;
		beside = 0.5*wide*vec2(k == 0 || k == 3 ? 1.0 : -1.0, k < 2 ? 1.0 : -1.0);
	}
	gl_Position = vec4(p.xy + beside/(area*0.5)*p.w, p.zw);
}
)";

// Lines and points on the graphics card
struct Shapes {
	GLuint array = 0, buffer = 0;
	GLsizei count = 0;
	Print print;
	bool sent = false;
};

// Some of the patches: as many as fit into one texture
struct PatchPart { GLuint points = 0, colors = 0, normals = 0; GLsizei count = 0; };

struct Program {
	GLuint name = 0;
	std::map<std::string, GLint> places; // of the uniforms
};

const int patchFillIndices = 12*12*6;

}

struct ShaderDrawing::Graphics {
	QOpenGLContext *context;
	QOpenGLFunctions_3_3_Core *gl;
	Sent& count;

	Program faceProgram, lineProgram, dotProgram, patchProgram, patchLineProgram, patchDotProgram;
	bool works = true;

	GLuint faceArray = 0, faceCorners = 0, faceTriangles = 0;
	GLsizei triangleIndices = 0;
	std::vector<SmallFace> smallFaces;
	Print facePrint;
	bool facesSent = false;

	Shapes edges, vertices, middles, normals;
	Shapes chosenVertices, chosenEdges, chosenFaces, chosenLines, chosenDots, chosenCorners;
	Print chosenFacePrint;
	bool chosenFacesSent = false;

	GLuint coloredLineArray = 0, coloredLineBuffer = 0, coloredDotArray = 0, coloredDotBuffer = 0;

	std::vector<PatchPart> patchParts;
	GLuint patchArray = 0, patchTriangles = 0;
	Print patchPrint;
	bool patchesSent = false, patchNormalsSent = false;
	double leastWidth = 0.5, widthStep = 0.125; // of lines

	GLuint picture = 0;
	GLuint pictureSamplers[4] = { 0, 0, 0, 0 }; // for each PictureWithin
	int pictureNumber = -1;

	// Of the picture that is being drawn
	GLint view[4] = { 0, 0, 1, 1 };
	bool severalSamples = false;

	Graphics(QOpenGLContext *c, QOpenGLFunctions_3_3_Core *functions, Sent& sent) : context(c), gl(functions), count(sent) {
		faceProgram = program({ faceVertex }, { withinOfFace, pictureAt, faceFragment });
		lineProgram = program({ lineEnds, lineVertex }, { withinOfShape, pictureAt, lineFragment });
		dotProgram = program({ dotPlace, dotVertex }, { withinOfShape, pictureAt, faceFragment });
		patchProgram = program({ patchPoints, patchVertex }, { withinOfShape, pictureAt, faceFragment });
		patchLineProgram = program({ patchPoints, patchLineEnds, lineVertex }, { withinOfShape, pictureAt, lineFragment });
		patchDotProgram = program({ patchPoints, patchDotPlace, dotVertex }, { withinOfShape, pictureAt, faceFragment });

		// Smooth where the picture is shown smaller, and sharp pixels where larger
		gl->glGenSamplers(4, pictureSamplers);
		for ( int within = 0; within < 4; within++ ) {
			gl->glSamplerParameteri(pictureSamplers[within], GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			gl->glSamplerParameteri(pictureSamplers[within], GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
			gl->glSamplerParameteri(pictureSamplers[within], GL_TEXTURE_WRAP_S, within & WithinAcross ? GL_CLAMP_TO_EDGE : GL_REPEAT);
			gl->glSamplerParameteri(pictureSamplers[within], GL_TEXTURE_WRAP_T, within & WithinDown ? GL_CLAMP_TO_EDGE : GL_REPEAT);
		}

		// A core profile can say that it only draws lines of width 1. That says nothing
		// about those of FixedDrawing, so then they are as NVIDIA has them.
		GLfloat widths[2] = { 0, 0 }, step = 0;
		gl->glGetFloatv(GL_SMOOTH_LINE_WIDTH_RANGE, widths);
		gl->glGetFloatv(GL_SMOOTH_LINE_WIDTH_GRANULARITY, &step);
		if ( widths[0] > 0 && widths[1] > 1 ) leastWidth = widths[0];
		if ( step > 0 && step <= 0.5f ) widthStep = step;

		gl->glGenVertexArrays(1, &faceArray);
		gl->glGenBuffers(1, &faceCorners);
		gl->glGenBuffers(1, &faceTriangles);
		gl->glBindVertexArray(faceArray);
		gl->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, faceTriangles);
		gl->glBindBuffer(GL_ARRAY_BUFFER, faceCorners);
		attribute(0, 3, sizeof(Corner), offsetof(Corner, place), 0);
		attribute(1, 3, sizeof(Corner), offsetof(Corner, light), 0);
		gl->glEnableVertexAttribArray(2);
		gl->glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Corner), reinterpret_cast<const void*>(offsetof(Corner, material)));
		attribute(3, 2, sizeof(Corner), offsetof(Corner, picture), 0);

		for ( Shapes *s : { &edges, &normals, &chosenEdges, &chosenLines } ) {
			make(s->array, s->buffer);
			attribute(0, 3, sizeof(Line), offsetof(Line, from));
			attribute(1, 3, sizeof(Line), offsetof(Line, to));
		}
		for ( Shapes *s : { &vertices, &middles, &chosenVertices, &chosenDots, &chosenCorners } ) {
			make(s->array, s->buffer);
			attribute(0, 3, sizeof(Dot), 0);
		}
		make(chosenFaces.array, chosenFaces.buffer);
		attribute(0, 3, sizeof(Dot), 0, 0);
		make(coloredLineArray, coloredLineBuffer);
		attribute(0, 3, sizeof(ColoredLine), offsetof(ColoredLine, from));
		attribute(1, 3, sizeof(ColoredLine), offsetof(ColoredLine, to));
		attribute(2, 4, sizeof(ColoredLine), offsetof(ColoredLine, fromColor));
		attribute(3, 4, sizeof(ColoredLine), offsetof(ColoredLine, toColor));
		attribute(4, 2, sizeof(ColoredLine), offsetof(ColoredLine, fromPicture));
		attribute(5, 2, sizeof(ColoredLine), offsetof(ColoredLine, toPicture));
		make(coloredDotArray, coloredDotBuffer);
		attribute(0, 3, sizeof(ColoredDot), offsetof(ColoredDot, place));
		attribute(1, 4, sizeof(ColoredDot), offsetof(ColoredDot, color));
		attribute(2, 2, sizeof(ColoredDot), offsetof(ColoredDot, picture));

		// The corners of a patch are counted from 0 to 12 in both directions
		std::vector<quint16> grid;
		for ( int row = 0; row < 12; row++ )
			for ( int i = 0; i < 12; i++ ) {
				const int a = 13*row + i, b = a + 13, c = b + 1, d = a + 1;
				for ( int corner : { a, b, d, d, b, c } ) grid.push_back(quint16(corner));
			}
		gl->glGenVertexArrays(1, &patchArray);
		gl->glGenBuffers(1, &patchTriangles);
		gl->glBindVertexArray(patchArray);
		gl->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, patchTriangles);
		gl->glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(grid.size()*sizeof(quint16)), grid.data(), GL_STATIC_DRAW);
		gl->glBindVertexArray(0);
	}

	~Graphics() {
		for ( Program *p : { &faceProgram, &lineProgram, &dotProgram, &patchProgram, &patchLineProgram, &patchDotProgram } ) gl->glDeleteProgram(p->name);
		for ( Shapes *s : { &edges, &vertices, &middles, &normals, &chosenVertices, &chosenEdges, &chosenFaces, &chosenLines, &chosenDots, &chosenCorners } ) {
			gl->glDeleteVertexArrays(1, &s->array);
			gl->glDeleteBuffers(1, &s->buffer);
		}
		for ( GLuint array : { faceArray, coloredLineArray, coloredDotArray, patchArray } ) gl->glDeleteVertexArrays(1, &array);
		for ( GLuint buffer : { faceCorners, faceTriangles, coloredLineBuffer, coloredDotBuffer, patchTriangles } ) gl->glDeleteBuffers(1, &buffer);
		removePatches();
		gl->glDeleteTextures(1, &picture);
		gl->glDeleteSamplers(4, pictureSamplers);
	}

	Program program(std::initializer_list<const char*> vertex, std::initializer_list<const char*> fragment) {
		Program p;
		p.name = gl->glCreateProgram();
		for ( GLenum type : { GL_VERTEX_SHADER, GL_FRAGMENT_SHADER } ) {
			std::string source = version;
			for ( const char *part : type == GL_VERTEX_SHADER ? vertex : fragment ) source += part;
			const char *text = source.c_str();
			const GLuint shader = gl->glCreateShader(type);
			gl->glShaderSource(shader, 1, &text, NULL);
			gl->glCompileShader(shader);
			GLint fine = 0;
			gl->glGetShaderiv(shader, GL_COMPILE_STATUS, &fine);
			if ( !fine ) {
				char log[2000] = "";
				gl->glGetShaderInfoLog(shader, sizeof log, NULL, log);
				qWarning("A shader can't be compiled: %s", log);
				works = false;
			}
			gl->glAttachShader(p.name, shader);
			gl->glDeleteShader(shader); // the program keeps it
		}
		gl->glLinkProgram(p.name);
		GLint fine = 0, uniforms = 0;
		gl->glGetProgramiv(p.name, GL_LINK_STATUS, &fine);
		if ( !fine ) {
			char log[2000] = "";
			gl->glGetProgramInfoLog(p.name, sizeof log, NULL, log);
			if ( works ) qWarning("Shaders can't be linked: %s", log);
			works = false;
		}
		gl->glGetProgramiv(p.name, GL_ACTIVE_UNIFORMS, &uniforms);
		for ( GLint i = 0; i < uniforms; i++ ) {
			char name[100];
			GLint size;
			GLenum type;
			gl->glGetActiveUniform(p.name, GLuint(i), sizeof name, NULL, &size, &type, name);
			p.places[name] = gl->glGetUniformLocation(p.name, name);
		}
		return p;
	}

	// The program must be in use. One that has no such uniform leaves it alone.
	static GLint place(const Program& p, const char *name) { const auto at = p.places.find(name); return at == p.places.end() ? -1 : at->second; }
	void set(const Program& p, const char *name, int v) { gl->glUniform1i(place(p, name), v); }
	void set(const Program& p, const char *name, double v) { gl->glUniform1f(place(p, name), GLfloat(v)); }
	void set(const Program& p, const char *name, const QColor& c) { gl->glUniform4f(place(p, name), c.redF(), c.greenF(), c.blueF(), c.alphaF()); }
	void set(const Program& p, const char *name, const QMatrix4x4& m) { gl->glUniformMatrix4fv(place(p, name), 1, GL_FALSE, m.constData()); }

	void make(GLuint& array, GLuint& buffer) {
		gl->glGenVertexArrays(1, &array);
		gl->glGenBuffers(1, &buffer);
		gl->glBindVertexArray(array);
		gl->glBindBuffer(GL_ARRAY_BUFFER, buffer);
	}
	// A new value for each corner (each is 0) or for each shape
	void attribute(GLuint place, int numbers, size_t size, size_t offset, GLuint each = 1) {
		gl->glEnableVertexAttribArray(place);
		gl->glVertexAttribPointer(place, numbers, GL_FLOAT, GL_FALSE, GLsizei(size), reinterpret_cast<const void*>(offset));
		gl->glVertexAttribDivisor(place, each);
	}

	// ---- Sending. Each function returns whether the graphics card has what is in
	// the model now. If not, and send is true, it gets it.

	template <class T> void send(Shapes& shapes, const std::vector<T>& data, long long& bytes) {
		gl->glBindBuffer(GL_ARRAY_BUFFER, shapes.buffer);
		gl->glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(data.size()*sizeof(T)), data.data(), GL_STATIC_DRAW);
		shapes.count = GLsizei(data.size());
		bytes += (long long)(data.size()*sizeof(T));
	}

	static std::vector<DLFLFacePtr> facesInOrder(DLFLObjectPtr object) {
		std::vector<DLFLFacePtr> faces;
		for ( auto m = object->beginMaterial(); m != object->endMaterial(); ++m ) {
			const std::vector<DLFLFacePtr> more = itemsOf((*m)->faces);
			faces.insert(faces.end(), more.begin(), more.end());
		}
		return faces;
	}

	bool updateFaces(const ViewScene& scene, bool send) {
		const std::vector<DLFLFacePtr> faces = facesInOrder(scene.object);
		const Print now = printOf(faces, addFacePrints);
		if ( facesSent && !(now != facePrint) ) return true;
		if ( !send ) return false;
		const bool wholePictures = !hasTextureCoordinates(*scene.object);
		std::vector<FaceData> parts = readInParts<FaceData>(faces, [wholePictures](DLFLFacePtr *some, int n, FaceData& data) { addFaces(some, n, data, wholePictures); });
		size_t corners = 0, indices = 0;
		smallFaces.clear();
		for ( const FaceData& part : parts ) {
			corners += part.corners.size();
			indices += part.triangles.size();
			smallFaces.insert(smallFaces.end(), part.few.begin(), part.few.end());
		}
		gl->glBindVertexArray(faceArray);
		gl->glBindBuffer(GL_ARRAY_BUFFER, faceCorners);
		gl->glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(corners*sizeof(Corner)), NULL, GL_STATIC_DRAW);
		gl->glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(indices*sizeof(quint32)), NULL, GL_STATIC_DRAW);
		size_t corner = 0, index = 0;
		for ( FaceData& part : parts ) {
			for ( quint32& i : part.triangles ) i += quint32(corner);
			gl->glBufferSubData(GL_ARRAY_BUFFER, GLintptr(corner*sizeof(Corner)), GLsizeiptr(part.corners.size()*sizeof(Corner)), part.corners.data());
			gl->glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, GLintptr(index*sizeof(quint32)), GLsizeiptr(part.triangles.size()*sizeof(quint32)), part.triangles.data());
			corner += part.corners.size();
			index += part.triangles.size();
		}
		triangleIndices = GLsizei(indices);
		count.models++;
		count.modelBytes += (long long)(corners*sizeof(Corner) + indices*sizeof(quint32));
		facePrint = now;
		facesSent = true;
		return false;
	}

	// Lines or points of the model or of the selection: how to calculate the number
	// of the items, and how to add them
	template <class Data, class T, class AddPrint, class Add>
	bool update(Shapes& shapes, const std::vector<T>& items, bool sending, bool ofModel, const AddPrint& addPrint, const Add& add) {
		const Print now = printOf(items, addPrint);
		if ( shapes.sent && !(now != shapes.print) ) return true;
		if ( !sending ) return false;
		send(shapes, joined(readInParts<std::vector<Data>>(items, add)), ofModel ? count.modelBytes : count.selectionBytes);
		(ofModel ? count.models : count.selections)++;
		shapes.print = now;
		shapes.sent = true;
		return false;
	}

	void removePatches() {
		for ( PatchPart& part : patchParts ) for ( GLuint texture : { part.points, part.colors, part.normals } ) if ( texture ) gl->glDeleteTextures(1, &texture);
		patchParts.clear();
	}

	GLuint patchTexture(GLint format, int width, int height, const std::vector<float>& values) {
		GLuint name;
		gl->glGenTextures(1, &name);
		gl->glBindTexture(GL_TEXTURE_2D, name);
		gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
		gl->glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, GL_RGBA, GL_FLOAT, values.data());
		return name;
	}

	bool updatePatches(const ViewScene& scene, bool withNormals, bool send) {
		std::vector<const TMPatch*> patches;
		for ( const TMPatchFace *face : scene.patchObject->list() ) for ( const TMPatch& patch : face->patches() ) if ( patch.size() == 4 ) patches.push_back(&patch);
		Print now;
		now.add(quint64(patches.size()));
		for ( const TMPatch *patch : patches ) {
			for ( int i = 0; i < 48; i++ ) now.add(double(patch->glPoints()[i]));
			for ( int i = 0; i < 64; i++ ) now.add(double(patch->glColors()[i]));
			if ( withNormals ) for ( int i = 0; i < 16; i++ ) now.add(patch->glNormal(i/4, i % 4));
		}
		if ( patchesSent && withNormals == patchNormalsSent && !(now != patchPrint) ) return true;
		if ( !send ) return false;
		removePatches();
		GLint most = 1024;
		gl->glGetIntegerv(GL_MAX_TEXTURE_SIZE, &most);
		const int across = std::min(most, 2048)/16;
		gl->glActiveTexture(GL_TEXTURE0);
		for ( size_t first = 0; first < patches.size(); ) {
			const size_t some = std::min(patches.size() - first, size_t(across)*size_t(most));
			const int height = int((some + size_t(across) - 1)/size_t(across));
			std::vector<float> points(size_t(across)*16*4*size_t(height)), colors(points.size()), directions(withNormals ? points.size() : 0);
			for ( size_t n = 0; n < some; n++ ) {
				const TMPatch& patch = *patches[first + n];
				for ( size_t i = 0; i < 16; i++ ) {
					const size_t at = (16*n + i)*4;
					for ( size_t k = 0; k < 3; k++ ) points[at + k] = float(patch.glPoints()[3*i + k]);
					for ( size_t k = 0; k < 4; k++ ) colors[at + k] = float(patch.glColors()[4*i + k]);
					if ( withNormals ) put(&directions[at], patch.glNormal(int(i/4), int(i % 4)));
				}
			}
			PatchPart part;
			part.count = GLsizei(some);
			part.points = patchTexture(GL_RGBA32F, across*16, height, points);
			part.colors = patchTexture(GL_RGBA16F, across*16, height, colors);
			if ( withNormals ) part.normals = patchTexture(GL_RGBA16F, across*16, height, directions);
			patchParts.push_back(part);
			count.modelBytes += (long long)((points.size() + colors.size() + directions.size())*sizeof(float));
			first += some;
		}
		gl->glBindTexture(GL_TEXTURE_2D, 0);
		count.models++;
		patchPrint = now;
		patchesSent = true;
		patchNormalsSent = withNormals;
		return false;
	}

	// The triangles of the selected faces
	bool updateChosenFaces(const std::vector<DLFLFacePtr>& faces, bool sending) {
		const Print now = printOf(faces, [](DLFLFacePtr *some, int n, Print& print) {
			std::vector<DLFLFaceVertexPtr> corners;
			for ( int i = 0; i < n; i++ ) {
				cornersOf(some[i], corners);
				print.add(quint64(corners.size()));
				for ( DLFLFaceVertexPtr corner : corners ) print.add(corner->vertex->coords);
			}
		});
		if ( chosenFacesSent && !(now != chosenFacePrint) ) return true;
		if ( !sending ) return false;
		std::vector<std::vector<Dot>> triangles, dots;
		std::vector<Line> lines;
		std::vector<Dot> single;
		for ( const FaceData& part : readInParts<FaceData>(faces, [](DLFLFacePtr *some, int n, FaceData& data) { addFaces(some, n, data, false); }) ) {
			std::vector<Dot> places;
			for ( quint32 i : part.triangles ) {
				Dot dot;
				std::copy(part.corners[i].place, part.corners[i].place + 3, dot.place);
				places.push_back(dot);
			}
			triangles.push_back(places);
			for ( const SmallFace& fewCorners : part.few ) {
				Line line;
				Dot dot;
				std::copy(fewCorners.corners[0].place, fewCorners.corners[0].place + 3, line.from);
				std::copy(fewCorners.corners[1].place, fewCorners.corners[1].place + 3, line.to);
				std::copy(line.from, line.from + 3, dot.place);
				if ( fewCorners.size == 2 ) lines.push_back(line);
				else single.push_back(dot);
			}
		}
		send(chosenFaces, joined(triangles), count.selectionBytes);
		send(chosenLines, lines, count.selectionBytes);
		send(chosenDots, single, count.selectionBytes);
		count.selections++;
		chosenFacePrint = now;
		chosenFacesSent = true;
		return false;
	}

	// The units after those of the patches
	static const int firstPictureUnit = 4;
	void bindPicture(bool on) {
		for ( int within = 0; within < 4; within++ ) {
			gl->glActiveTexture(GLenum(GL_TEXTURE0 + firstPictureUnit + within));
			gl->glBindTexture(GL_TEXTURE_2D, on ? picture : 0);
			gl->glBindSampler(GLuint(firstPictureUnit + within), on ? pictureSamplers[within] : 0);
		}
		gl->glActiveTexture(GL_TEXTURE0);
	}
	void useTexture(const Program& p, bool textured) {
		set(p, "textured", int(textured));
		const char *const names[4] = { "repeated", "onceAcross", "onceDown", "once" };
		for ( int within = 0; within < 4; within++ ) set(p, names[within], firstPictureUnit + within);
	}

	void updatePicture() {
		const Texture& texture = TexturedRenderer::texture;
		if ( !texture.isValid() || (picture && texture.number() == pictureNumber) ) return;
		GLint most = 0;
		gl->glGetIntegerv(GL_MAX_TEXTURE_SIZE, &most);
		const QImage image = texture.picture(most);
		if ( !picture ) gl->glGenTextures(1, &picture);
		gl->glActiveTexture(GL_TEXTURE0);
		gl->glBindTexture(GL_TEXTURE_2D, picture);
		gl->glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
		gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, image.width(), image.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, image.constBits());
		gl->glGenerateMipmap(GL_TEXTURE_2D);
		pictureNumber = texture.number();
	}

	// Whether the graphics card has all that the picture needs. With send it gets
	// what is missing. When only the camera has moved, only what wasn't needed
	// before can be missing.
	bool update(const ViewScene& scene, bool sending) {
		const GeometryRenderer& gr = *GeometryRenderer::instance();
		const bool look = !(sending && scene.onlyCameraMoved);
		if ( look ) count.looks++;
		bool same = true;
		if ( scene.showObject && scene.renderer && drawsModel(scene) ) {
			const DLFLRenderer::Surface surface = scene.renderer->surface();
			DLFLObjectPtr object = scene.object;
			const DLFLObject& model = *object;
			if ( surface == DLFLRenderer::Faces && (look || !facesSent) ) same &= updateFaces(scene, sending);
			if ( surface == DLFLRenderer::Patches && scene.patchObject && (look || !patchesSent || patchNormalsSent != gr.drawFaceNormals) )
				same &= updatePatches(scene, gr.drawFaceNormals, sending);
			if ( (gr.drawWireframe || gr.drawSilhouette) && (look || !edges.sent) )
				same &= update<Line>(edges, itemsOf(model.getEdgeList()), sending, true, addEdgePrints, addEdges);
			if ( gr.drawVertices && (look || !vertices.sent) )
				same &= update<Dot>(vertices, itemsOf(model.getVertexList()), sending, true, addVertexPrints, addVertices);
			if ( gr.drawFaceNormals && (look || !normals.sent) ) {
				const double length = DLFLRenderer::normalLength();
				same &= update<Line>(normals, itemsOf(model.getFaceList()), sending, true, [length](DLFLFacePtr *faces, int n, Print& print) {
					print.add(length);
					for ( int i = 0; i < n; i++ ) { print.add(middleOf(faces[i])); print.add(faces[i]->getNormal()); }
				}, [length](DLFLFacePtr *faces, int n, std::vector<Line>& lines) {
					for ( int i = 0; i < n; i++ ) {
						const Vector3d middle = middleOf(faces[i]);
						Line line;
						put(line.from, middle);
						put(line.to, middle + faces[i]->getNormal()*length);
						lines.push_back(line);
					}
				});
			}
			if ( gr.drawFaceCentroids && (look || !middles.sent) )
				same &= update<Dot>(middles, itemsOf(model.getFaceList()), sending, true, [](DLFLFacePtr *faces, int n, Print& print) {
					for ( int i = 0; i < n; i++ ) print.add(middleOf(faces[i]));
				}, [](DLFLFacePtr *faces, int n, std::vector<Dot>& dots) {
					for ( int i = 0; i < n; i++ ) { Dot dot; put(dot.place, middleOf(faces[i])); dots.push_back(dot); }
				});
		}
		if ( !look && chosenFacesSent ) return same;
		same &= update<Dot>(chosenVertices, scene.object->sel_vptr_array, sending, false, addVertexPrints, addVertices);
		same &= update<Line>(chosenEdges, scene.object->sel_eptr_array, sending, false, addEdgePrints, addEdges);
		same &= updateChosenFaces(scene.object->sel_fptr_array, sending);
		std::vector<DLFLVertexPtr> corners;
		for ( DLFLFaceVertexPtr corner : scene.object->sel_fvptr_array ) if ( corner->vertex ) corners.push_back(corner->vertex);
		same &= update<Dot>(chosenCorners, corners, sending, false, addVertexPrints, addVertices);
		return same;
	}

	// The textured renderers draw nothing at all without a texture
	static bool drawsModel(const ViewScene& scene) {
		return scene.renderer->surface() != DLFLRenderer::Faces || !GeometryRenderer::instance()->useTexture || TexturedRenderer::texture.isValid();
	}

	// ---- Drawing

	// Of a line or point: with several samples in each pixel, its exact shape.
	// Otherwise whole pixels, or a smooth border.
	int kindOf(bool smooth) const { return severalSamples ? 0 : smooth ? 2 : 1; }

	// As wide as OpenGL draws its own lines: not less than the smallest width, which
	// the usual 0.1 of edges and normals is, and in steps. Wider ones have no limit.
	double lineWidth(double width) const { return std::max(leastWidth, std::floor(width/widthStep + 0.5)*widthStep); }

	void useShape(const Program& p, const QMatrix4x4& matrix, double width, int kind) {
		gl->glUseProgram(p.name);
		set(p, "matrix", matrix);
		gl->glUniform2f(place(p, "area"), GLfloat(view[2]), GLfloat(view[3]));
		set(p, "width", width);
		set(p, "kind", kind);
		useTexture(p, false);
	}
	static int sidesFor(double width, int kind) { return kind == 0 ? std::min(64, std::max(32, int(std::ceil(3*width)))) : 4; }

	void drawLines(const Shapes& lines, const QMatrix4x4& matrix, const QColor& color, double width, bool smooth) {
		if ( !lines.count ) return;
		useShape(lineProgram, matrix, lineWidth(width), kindOf(smooth));
		gl->glBindVertexArray(lines.array);
		for ( GLuint i : { 2, 3 } ) context->functions()->glVertexAttrib4f(i, color.redF(), color.greenF(), color.blueF(), color.alphaF());
		gl->glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, lines.count);
	}
	void drawLines(const std::vector<ColoredLine>& lines, const QMatrix4x4& matrix, double width, bool smooth, bool textured = false, int within = 0) {
		if ( lines.empty() ) return;
		useShape(lineProgram, matrix, lineWidth(width), kindOf(smooth));
		useTexture(lineProgram, textured);
		set(lineProgram, "within", within);
		gl->glBindVertexArray(coloredLineArray);
		gl->glBindBuffer(GL_ARRAY_BUFFER, coloredLineBuffer);
		gl->glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(lines.size()*sizeof(ColoredLine)), lines.data(), GL_STREAM_DRAW);
		gl->glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, GLsizei(lines.size()));
	}
	void drawDots(const Shapes& dots, const QMatrix4x4& matrix, const QColor& color, double width) {
		if ( !dots.count ) return;
		const int kind = kindOf(false), sides = sidesFor(width, kind);
		useShape(dotProgram, matrix, width, kind);
		set(dotProgram, "sides", sides);
		gl->glBindVertexArray(dots.array);
		context->functions()->glVertexAttrib4f(1, color.redF(), color.greenF(), color.blueF(), color.alphaF());
		gl->glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, sides, dots.count);
	}
	void drawDots(const std::vector<ColoredDot>& dots, const QMatrix4x4& matrix, double width, bool textured, int within) {
		if ( dots.empty() ) return;
		const int kind = kindOf(false), sides = sidesFor(width, kind);
		useShape(dotProgram, matrix, width, kind);
		set(dotProgram, "sides", sides);
		useTexture(dotProgram, textured);
		set(dotProgram, "within", within);
		gl->glBindVertexArray(coloredDotArray);
		gl->glBindBuffer(GL_ARRAY_BUFFER, coloredDotBuffer);
		gl->glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(dots.size()*sizeof(ColoredDot)), dots.data(), GL_STREAM_DRAW);
		gl->glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, sides, GLsizei(dots.size()));
	}

	// Two pixels left out, and then two drawn
	std::vector<ColoredLine> dashes(const std::vector<ColoredLine>& lines, const QMatrix4x4& matrix, bool smooth) const {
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
				for ( int k = 0; k < 2; k++ ) at[end][k] = (p[k] + t*(q[k] - p[k]))/depths[end]*view[2 + k]*0.5;
			}
			const double dx = at[1][0] - at[0][0], dy = at[1][1] - at[0][1];
			const double length = kindOf(smooth) == 1 ? std::max(std::fabs(dx), std::fabs(dy)) : std::hypot(dx, dy);
			if ( !(length > 0) || !std::isfinite(length) ) continue;
			// The part that can be in the view
			double begin = 0, end = 1;
			for ( int k = 0; k < 2; k++ ) {
				const double way = at[1][k] - at[0][k], border = view[2 + k]*0.5 + 10;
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

	static ColoredLine line(const Vector3d& from, const Vector3d& to, double r, double g, double b) {
		ColoredLine l = {};
		put(l.from, from);
		put(l.to, to);
		for ( float *c : { l.fromColor, l.toColor } ) { c[0] = float(r); c[1] = float(g); c[2] = float(b); c[3] = 1; }
		return l;
	}

	void cullBack() {
		gl->glEnable(GL_CULL_FACE);
		gl->glCullFace(DLFLRenderer::isReversed() ? GL_FRONT : GL_BACK);
	}

	void drawFaces(const ViewScene& scene, const QMatrix4x4& matrix, bool smooth) {
		// What the color of a corner is made of, as GeometryRenderer has it
		const GeometryRenderer& gr = *GeometryRenderer::instance();
		QColor color(Qt::white);
		if ( gr.useMaterial || gr.useColorable ) color.setRgbF(gr.renderColor[0], gr.renderColor[1], gr.renderColor[2], gr.renderColor[3]);
		const int colors = gr.useLighting ? (gr.useMaterial ? 1 : 2) : gr.useColorable ? 3 : 0;
		if ( gr.useTexture ) {
			updatePicture();
			bindPicture(true);
		}
		if ( triangleIndices ) {
			cullBack();
			gl->glUseProgram(faceProgram.name);
			set(faceProgram, "matrix", matrix);
			set(faceProgram, "color", color);
			set(faceProgram, "colors", colors);
			useTexture(faceProgram, gr.useTexture);
			gl->glBindVertexArray(faceArray);
			gl->glDrawElements(GL_TRIANGLES, triangleIndices, GL_UNSIGNED_INT, NULL);
			gl->glDisable(GL_CULL_FACE);
		}
		std::vector<ColoredLine> lines[4]; // for each PictureWithin
		std::vector<ColoredDot> dots[4];
		for ( const SmallFace& face : smallFaces ) {
			const int within = face.corners[0].within;
			float shades[2][4];
			for ( int i = 0; i < 2; i++ ) {
				const Corner& c = face.corners[i];
				const float base[4] = { float(color.redF()), float(color.greenF()), float(color.blueF()), float(color.alphaF()) };
				for ( int k = 0; k < 3; k++ ) shades[i][k] = colors == 0 ? base[k] : colors == 1 ? base[k]*c.light[k] : colors == 2 ? c.light[k] : c.material[k]/255.f;
				shades[i][3] = colors == 2 ? 1 : base[3];
			}
			if ( face.size == 1 ) {
				ColoredDot dot;
				std::copy(face.corners[0].place, face.corners[0].place + 3, dot.place);
				std::copy(shades[0], shades[0] + 4, dot.color);
				std::copy(face.corners[0].picture, face.corners[0].picture + 2, dot.picture);
				dots[within].push_back(dot);
				continue;
			}
			ColoredLine l;
			std::copy(face.corners[0].place, face.corners[0].place + 3, l.from);
			std::copy(face.corners[1].place, face.corners[1].place + 3, l.to);
			std::copy(shades[0], shades[0] + 4, l.fromColor);
			std::copy(shades[1], shades[1] + 4, l.toColor);
			std::copy(face.corners[0].picture, face.corners[0].picture + 2, l.fromPicture);
			std::copy(face.corners[1].picture, face.corners[1].picture + 2, l.toPicture);
			lines[within].push_back(l);
		}
		// Lines are as wide as those of the long axes, if these are drawn
		for ( int within = 0; within < 4; within++ ) drawLines(lines[within], matrix, scene.showAxes ? 3 : 1, smooth, gr.useTexture, within);
		for ( int within = 0; within < 4; within++ ) drawDots(dots[within], matrix, 1, gr.useTexture, within);
		if ( gr.useTexture ) bindPicture(false);
	}

	void bindPatches(const PatchPart& part) {
		const GLuint names[3] = { part.points, part.colors, part.normals };
		for ( int i = 0; i < 3; i++ ) {
			gl->glActiveTexture(GLenum(GL_TEXTURE1 + i));
			gl->glBindTexture(GL_TEXTURE_2D, names[i]);
		}
		gl->glActiveTexture(GL_TEXTURE0);
	}
	void usePatches(const Program& p) { set(p, "points", 1); set(p, "pointColors", 2); set(p, "pointNormals", 3); }

	void drawPatches(const QMatrix4x4& matrix, bool smooth) {
		const GeometryRenderer& gr = *GeometryRenderer::instance();
		gl->glBindVertexArray(patchArray);
		gl->glUseProgram(patchProgram.name);
		usePatches(patchProgram);
		set(patchProgram, "matrix", matrix);
		useTexture(patchProgram, false);
		cullBack();
		for ( const PatchPart& part : patchParts ) {
			bindPatches(part);
			gl->glDrawElementsInstanced(GL_TRIANGLES, patchFillIndices, GL_UNSIGNED_SHORT, NULL, part.count);
		}
		gl->glDisable(GL_CULL_FACE);

		const auto lines = [&](int which, int number, const QColor& color, double width) {
			useShape(patchLineProgram, matrix, lineWidth(width), kindOf(smooth));
			usePatches(patchLineProgram);
			set(patchLineProgram, "lines", which);
			set(patchLineProgram, "color", color);
			for ( const PatchPart& part : patchParts ) {
				bindPatches(part);
				gl->glDrawArraysInstanced(GL_TRIANGLES, 0, 6*number, part.count);
			}
		};
		// As PatchRenderer::drawPatchOverlays
		if ( gr.drawWireframe ) {
			gl->glDepthRange(0, 1 - 0.0005);
			lines(0, 84, QColor::fromRgbF(0, 0, 0), 0.8);
		}
		if ( gr.drawSilhouette ) {
			gl->glDepthRange(0, 1 - 0.00055);
			lines(1, 24, QColor::fromRgbF(0.4f, 0.6f, 0.4f), 3);
		}
		if ( gr.drawSilhouette || gr.drawVertices ) {
			gl->glDepthRange(0, 1 - 0.0006);
			lines(2, 12, QColor::fromRgbF(0.2f, 0.2f, 0.3f), 3);
		}
		if ( gr.drawVertices ) {
			gl->glDepthRange(0, 1 - 0.00075);
			const int kind = kindOf(false), sides = sidesFor(5, kind);
			useShape(patchDotProgram, matrix, 5, kind);
			usePatches(patchDotProgram);
			set(patchDotProgram, "sides", sides);
			set(patchDotProgram, "color", QColor::fromRgbF(0.5f, 1, 0));
			for ( const PatchPart& part : patchParts ) {
				bindPatches(part);
				for ( int i = 0; i < 16; i++ ) {
					set(patchDotProgram, "which", i);
					gl->glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, sides, part.count);
				}
			}
		}
		if ( gr.drawFaceNormals ) lines(3, 16, QColor::fromRgbF(0.2f, 0.8f, 0.2f), 1);
	}

	// As DLFLRenderer::drawOverlays
	void drawOverlays(const QMatrix4x4& matrix, bool smooth) {
		const GeometryRenderer& gr = *GeometryRenderer::instance();
		if ( gr.drawWireframe ) {
			gl->glDepthRange(0, 1 - 0.0005);
			drawLines(edges, matrix, DLFLRenderer::wireframeColor(), DLFLRenderer::wireframeThickness(), smooth);
		}
		if ( gr.drawSilhouette ) {
			gl->glDepthRange(0.1, 1);
			drawLines(edges, matrix, DLFLRenderer::silhouetteColor(), DLFLRenderer::isReversed() ? DLFLRenderer::wireframeThickness() : DLFLRenderer::silhouetteThickness(), smooth);
		}
		gl->glDepthRange(0, 1 - 0.00075);
		if ( gr.drawVertices ) drawDots(vertices, matrix, DLFLRenderer::vertexColor(), DLFLRenderer::vertexThickness());
		if ( gr.drawFaceNormals ) drawLines(normals, matrix, DLFLRenderer::normalColor(), DLFLRenderer::normalThickness(), smooth);
		if ( gr.drawFaceCentroids ) drawDots(middles, matrix, DLFLRenderer::faceCentroidColor(), DLFLRenderer::faceCentroidThickness());
	}

	// Where the points of the model are, without the transformation of the object
	void drawSelected(const ViewScene& scene, const QMatrix4x4& matrix, bool smooth) {
		if ( scene.selectedLocator && scene.selectedLocator->vtx ) {
			DLFLLocatorPtr locator = scene.selectedLocator;
			locator->coords = locator->vtx->getCoords();
			std::vector<ColoredLine> axes;
			for ( int i = 0; i < 3; i++ ) {
				Vector3d end = locator->coords;
				end[i] += 2;
				const bool chosen = locator->getSelectedAxis() == i;
				axes.push_back(line(locator->coords, end, chosen || i == 0, chosen || i == 1, !chosen && i == 2));
			}
			gl->glDisable(GL_DEPTH_TEST);
			drawLines(axes, matrix, 2, smooth);
			gl->glEnable(GL_DEPTH_TEST);
		}
		drawDots(chosenVertices, matrix, scene.selectedVertexColor, scene.selectedVertexThickness);
		drawLines(chosenEdges, matrix, scene.selectedEdgeColor, scene.selectedEdgeThickness, smooth);
		if ( chosenFaces.count ) {
			gl->glUseProgram(faceProgram.name);
			set(faceProgram, "matrix", matrix);
			set(faceProgram, "color", scene.selectedFaceColor);
			set(faceProgram, "colors", 0);
			set(faceProgram, "textured", 0);
			gl->glBindVertexArray(chosenFaces.array);
			gl->glDrawArrays(GL_TRIANGLES, 0, chosenFaces.count);
		}
		drawLines(chosenLines, matrix, scene.selectedFaceColor, scene.selectedEdgeThickness, smooth);
		drawDots(chosenDots, matrix, scene.selectedFaceColor, 1);
		drawDots(chosenCorners, matrix, scene.selectedVertexColor, scene.selectedVertexThickness);
	}

	void begin() {
		gl->glGetIntegerv(GL_VIEWPORT, view);
		GLint samples = 0;
		gl->glGetIntegerv(GL_SAMPLES, &samples);
		severalSamples = samples > 1;
		// QPainter leaves its own settings
		gl->glDisable(GL_SCISSOR_TEST);
		gl->glDisable(GL_STENCIL_TEST);
		gl->glDisable(GL_CULL_FACE);
		gl->glEnable(GL_MULTISAMPLE);
		gl->glFrontFace(GL_CCW);
		gl->glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		gl->glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		gl->glDepthMask(GL_TRUE);
		gl->glDepthFunc(GL_LESS);
		gl->glDepthRange(0, 1);
		gl->glBlendEquation(GL_FUNC_ADD);
		gl->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	}

	// As OpenGL has them at the start, for QPainter
	void end() {
		gl->glDepthRange(0, 1);
		gl->glDisable(GL_DEPTH_TEST);
		for ( int i = 3; i >= 0; i-- ) {
			gl->glActiveTexture(GLenum(GL_TEXTURE0 + i));
			gl->glBindTexture(GL_TEXTURE_2D, 0);
		}
		gl->glBindVertexArray(0);
		gl->glBindBuffer(GL_ARRAY_BUFFER, 0);
		gl->glUseProgram(0);
	}
};

ShaderDrawing::ShaderDrawing() {}
ShaderDrawing::~ShaderDrawing() {
	// Without release() before, the context is gone, and with it what is in it
	if ( g && QOpenGLContext::currentContext() != g->context ) g.release();
}

bool ShaderDrawing::isPossible() {
	QOpenGLContext *context = QOpenGLContext::currentContext();
	return context && !context->isOpenGLES() && context->format().version() >= qMakePair(3, 3)
		&& QOpenGLVersionFunctionsFactory::get<QOpenGLFunctions_3_3_Core>(context);
}

void ShaderDrawing::initialize(const ViewScene&) {
	QOpenGLContext *context = QOpenGLContext::currentContext();
	if ( g && g->context == context ) return;
	(void)g.release(); // what it kept went away with its context
	if ( isPossible() ) g.reset(new Graphics(context, QOpenGLVersionFunctionsFactory::get<QOpenGLFunctions_3_3_Core>(context), count));
	if ( g && leastWidth > 0 ) g->leastWidth = leastWidth;
}

void ShaderDrawing::release() { g.reset(); }

bool ShaderDrawing::isCurrent(const ViewScene& scene) { return !g || !g->works || g->update(scene, false); }

void ShaderDrawing::draw(const ViewScene& scene) {
	if ( !g || !g->works ) return;
	QOpenGLFunctions_3_3_Core *gl = g->gl;
	g->begin();
	gl->glEnable(GL_BLEND);
	gl->glEnable(GL_DEPTH_TEST);
	gl->glClearColor(scene.background.redF(), scene.background.greenF(), scene.background.blueF(), scene.background.alphaF());
	gl->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	g->update(scene, true);

	double view[4][4], projection[4][4], object[16];
	scene.camera->getMatrices(scene.width, scene.height, view, projection);
	scene.object->tr.fillArrayColumnMajor(object);
	QMatrix4x4 all, model;
	for ( int row = 0; row < 4; row++ )
		for ( int c = 0; c < 4; c++ ) {
			double sum = 0, whole = 0;
			for ( int k = 0; k < 4; k++ ) {
				sum += projection[row][k]*view[k][c];
				for ( int m = 0; m < 4; m++ ) whole += projection[row][k]*view[k][m]*object[4*c + m];
			}
			all(row, c) = float(sum);
			model(row, c) = float(whole);
		}

	if ( scene.showAxes ) {
		std::vector<ColoredLine> dashed, solid;
		for ( int axis : { 0, 2, 1 } ) {
			Vector3d end;
			end[axis] = 10;
			const auto shade = [axis](int k, double strong) { return k == axis ? strong : 0.25; };
			dashed.push_back(Graphics::line(Vector3d(), -end, shade(0, 0.5), shade(1, 0.5), shade(2, 0.5)));
			solid.push_back(Graphics::line(Vector3d(), end, shade(0, 0.6), shade(1, 0.6), shade(2, 0.6)));
		}
		// The colors of y and z are swapped
		for ( auto *lines : { &dashed, &solid } )
			for ( ColoredLine& l : *lines ) for ( float *c : { l.fromColor, l.toColor } ) std::swap(c[1], c[2]);
		g->drawLines(g->dashes(dashed, all, scene.smoothLines), all, 3, scene.smoothLines);
		g->drawLines(solid, all, 3, scene.smoothLines);
	}

	bool smooth = scene.smoothLines;
	if ( scene.renderer && scene.showObject && Graphics::drawsModel(scene) ) {
		smooth = DLFLRenderer::isAntialiasing();
		const DLFLRenderer::Surface surface = scene.renderer->surface();
		if ( surface == DLFLRenderer::Patches && scene.patchObject ) g->drawPatches(model, smooth);
		else if ( surface == DLFLRenderer::Faces ) g->drawFaces(scene, model, smooth);
		g->drawOverlays(model, smooth);
	}
	// In front of the faces, edges and vertices at the same place
	gl->glDepthRange(0, 1 - 0.0005 - 0.0005);
	g->drawSelected(scene, all, smooth);
	g->end();
}

void ShaderDrawing::drawAxisIndicator(const ViewScene& scene) {
	if ( !g || !g->works ) return;
	QOpenGLFunctions_3_3_Core *gl = g->gl;
	g->begin();
	GLint before[4];
	std::copy(g->view, g->view + 4, before);
	const GLint corner = GLint(10*scene.pixelRatio), size = GLint(50*scene.pixelRatio);
	gl->glViewport(corner, corner, size, size);
	g->view[2] = g->view[3] = size;
	gl->glDisable(GL_DEPTH_TEST);
	gl->glDisable(GL_BLEND);
	const Vector3d eye = normalized(scene.camera->getEye() - scene.camera->getCenter())*10.0, up = scene.camera->getUp();
	QMatrix4x4 matrix;
	matrix.perspective(10, 1, 1, 100);
	matrix.lookAt(QVector3D(float(eye[0]), float(eye[1]), float(eye[2])), QVector3D(), QVector3D(float(up[0]), float(up[1]), float(up[2])));
	g->drawLines({ Graphics::line(Vector3d(), Vector3d(1, 0, 0), 1, 0.25, 0.25), Graphics::line(Vector3d(), Vector3d(0, 0, 1), 0.25, 1, 0.25),
		Graphics::line(Vector3d(), Vector3d(0, 1, 0), 0.25, 0.25, 1) }, matrix, 1.5, scene.smoothLines);
	gl->glEnable(GL_BLEND);
	gl->glViewport(before[0], before[1], before[2], before[3]);
	g->end();
}
