#version 440
#extension GL_GOOGLE_include_directive : enable
// A curved patch as a grid of 12 by 12: as patchVertex in ShaderDrawing.cc

#include "values.glsl"
#include "patches.glsl"
layout(binding = 6) uniform sampler2D patchColors;
layout(location = 0) out vec4 shade;

vec4 colorOnPatch(int patch_, vec2 at) {
	vec4 u = weights(at.x), v = weights(at.y), sum = vec4(0.0);
	for ( int row = 0; row < 4; row++ )
		for ( int i = 0; i < 4; i++ ) sum += u[i]*v[row]*texelFetch(patchColors, texelOf(patch_, 4*row + i, textureSize(patchColors, 0).x/16), 0);
	return sum;
}

void main() {
	vec2 at = vec2(gl_VertexIndex % 13, gl_VertexIndex/13)/12.0;
	shade = clamp(colorOnPatch(gl_InstanceIndex, at), 0.0, 1.0);
	gl_Position = matrix*vec4(onPatch(gl_InstanceIndex, at), 1.0);
}
