#version 440
#extension GL_GOOGLE_include_directive : enable
// As lineFragment in ShaderDrawing.cc, with a texture if TEXTURED

#include "values.glsl"
#ifdef TEXTURED
#include "picture.glsl"
#endif
layout(location = 0) in vec4 shade;
layout(location = 3) in vec3 at; // times w, and w
layout(location = 4) flat in float size;
layout(location = 0) out vec4 result;

// How much of the pixel around x is from low to high
float part(float x, float low, float high) { return clamp(min(x + 0.5, high) - max(x - 0.5, low), 0.0, 1.0); }

void main() {
	result = shade;
#ifdef TEXTURED
	if ( textured != 0 ) result *= pictureHere();
#endif
	if ( kind >= 2 ) {
		vec2 here = at.xy/at.z;
		float covered = floor(part(here.y, -0.5*width, 0.5*width)*part(here.x, -0.1, size + 0.1)*16.0 + 0.5)/16.0;
		if ( covered <= 0.0 ) discard;
		if ( kind == 2 ) result.a *= covered;
	}
}
