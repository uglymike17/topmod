#version 440
#extension GL_GOOGLE_include_directive : enable
// A line as a rectangle of two triangles: as lineVertex in ShaderDrawing.cc. With TEXTURED
// each end has its own color, and a place in the texture. With
// PATCHES they are those of the curved patches, and each has 6 corners.

#include "values.glsl"
#ifdef PATCHES
#include "patches.glsl"
layout(binding = 7) uniform sampler2D patchNormals;
#else
layout(location = 0) in vec3 from;
layout(location = 1) in vec3 to;
#endif
#ifdef TEXTURED
layout(location = 2) in vec4 fromColor;
layout(location = 3) in vec4 toColor;
layout(location = 4) in vec2 fromPicture;
layout(location = 5) in vec2 toPicture;
layout(location = 1) out vec2 spot;
layout(location = 2) flat out int inPicture;
#endif
layout(location = 0) out vec4 shade;
// In pixels: along the line, and beside its middle. Both times w, and then w itself: what
// "noperspective" would do, but Mesa's old software OpenGL loses that where it clips a line
// that is upright.
layout(location = 3) out vec3 at;
layout(location = 4) flat out float size;

// The border of the first pixel that a line of whole pixels has there, or of the one
// after its last: a pixel is drawn when the line leaves the diamond around its middle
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

#ifdef PATCHES
// As patchLineEnds in ShaderDrawing.cc
void endsOf(int line, out vec3 from, out vec3 to) {
	if ( lines == 3 ) {
		from = pointAt(gl_InstanceIndex, line).xyz;
		to = from + 0.25*texelFetch(patchNormals, texelOf(gl_InstanceIndex, line, textureSize(patchNormals, 0).x/16), 0).xyz;
		return;
	}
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
	from = onPatch(gl_InstanceIndex, p);
	to = onPatch(gl_InstanceIndex, q);
}
#endif

void main() {
	// Which corner this is: beside the begin (0 and 1) or the end (2 and 3). Every draw
	// begins at vertex 0: Direct3D doesn't count from another one.
#ifdef PATCHES
	int k = gl_VertexIndex % 6, corner = k < 3 ? k : k == 3 ? 2 : k == 4 ? 1 : 3;
	vec3 from, to;
	endsOf(gl_VertexIndex/6, from, to);
#else
	int corner = gl_VertexIndex;
#endif
	vec4 p = matrix*vec4(from, 1.0), q = matrix*vec4(to, 1.0);
#ifdef TEXTURED
	vec4 aColor = fromColor, bColor = toColor;
	vec2 aSpot = fromPicture, bSpot = toPicture;
	bool plain = aColor == bColor && textured == 0;
	spot = vec2(0.0); inPicture = within;
#else
	vec4 aColor = color, bColor = color;
	vec2 aSpot = vec2(0.0), bSpot = vec2(0.0);
	bool plain = true;
#endif
	shade = vec4(0.0); at = vec3(0.0, 0.0, 1.0); size = 0.0;
	gl_Position = vec4(0.0, 0.0, 2.0, 1.0);
	// Only what is in front of the near plane has a place on the screen
	float inP = p.z + nearPart*p.w, inQ = q.z + nearPart*q.w;
	if ( !(inP > 0.0 || inQ > 0.0) ) return;
	if ( inP < 0.0 ) {
		float t = inP/(inP - inQ);
		p = mix(p, q, t); aColor = mix(aColor, bColor, t); aSpot = mix(aSpot, bSpot, t);
	}
	else if ( inQ < 0.0 ) {
		float t = inQ/(inQ - inP);
		q = mix(q, p, t); bColor = mix(bColor, aColor, t); bSpot = mix(bSpot, aSpot, t);
	}
	// And only the part in the view, or a bit outside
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
	else if ( kind >= 2 ) { half_ += 1.0; longer = 1.0; }
	bool atEnd = corner >= 2;
	float side = corner % 2 == 0 ? -1.0 : 1.0;
	vec4 nearest = atEnd ? q : p;
	vec2 onScreen = (atEnd ? end + longer*direction : begin - longer*direction) + side*half_*beside;
	at = vec3(atEnd ? size + longer : -longer, side*half_, 1.0)*(plain ? 1.0 : nearest.w);
	shade = clamp(atEnd ? bColor : aColor, 0.0, 1.0);
#ifdef TEXTURED
	spot = atEnd ? bSpot : aSpot;
#endif
	// Divided by w, which changes nothing in a line of one color. Mesa's software OpenGL
	// loses one of the two triangles of some lines whose ends differ in w.
	gl_Position = plain ? vec4(onScreen/(area*0.5), nearest.z/nearest.w, 1.0) : vec4(onScreen/(area*0.5)*nearest.w, nearest.zw);
}
