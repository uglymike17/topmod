#version 440
#extension GL_GOOGLE_include_directive : enable
// As faceFragment in ShaderDrawing.cc: of faces and points

#ifdef TEXTURED
#include "values.glsl"
#include "picture.glsl"
#endif
layout(location = 0) in vec4 shade;
layout(location = 0) out vec4 result;

void main() {
	result = shade;
#ifdef TEXTURED
	if ( textured != 0 ) result *= pictureHere();
#endif
}
