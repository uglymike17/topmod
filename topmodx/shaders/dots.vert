#version 440
#extension GL_GOOGLE_include_directive : enable
// A point as a disc, or as a square where a pixel has one sample: as dotVertex in
// ShaderDrawing.cc. With TEXTURED each has its own color, and a place in the texture.
// With PATCHES they are the 16 points of each patch.

#include "values.glsl"
#ifdef PATCHES
#include "patches.glsl"
#else
layout(location = 0) in vec3 place;
#endif
#ifdef TEXTURED
layout(location = 1) in vec4 dotColor;
layout(location = 2) in vec2 picturePlace;
layout(location = 1) out vec2 spot;
layout(location = 2) flat out int inPicture;
#endif
layout(location = 0) out vec4 shade;

void main() {
#ifdef TEXTURED
	shade = clamp(dotColor, 0.0, 1.0);
	spot = picturePlace;
	inPicture = within;
#else
	shade = clamp(color, 0.0, 1.0);
#endif
#ifdef PATCHES
	vec3 place = pointAt(gl_InstanceIndex/16, gl_InstanceIndex % 16).xyz;
#endif
	vec4 p = matrix*vec4(place, 1.0);
	gl_Position = vec4(0.0, 0.0, 2.0, 1.0);
	// All of it is drawn or nothing
	if ( !(abs(p.x) <= p.w && abs(p.y) <= p.w && p.z + nearPart*p.w >= 0.0 && p.z <= p.w && p.w > 0.0) ) return;
	int k = gl_VertexIndex % 2 == 0 ? gl_VertexIndex/2 : sides - (gl_VertexIndex + 1)/2;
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
