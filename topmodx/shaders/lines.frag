#version 440
// As lineFragment in ShaderDrawing.cc, without textures

layout(std140, binding = 0) uniform Values {
	mat4 matrix;
	vec4 color;
	vec2 area;          // the size of the view, in pixels
	float width;
	float nearPart;     // a place is behind the near plane when z + nearPart*w < 0: 1 in OpenGL, 0 in the others
	int kind;           // of a line or point: 0 for several samples in a pixel, 1 for one sample, 2 smooth, 3 smooth without blending
	int colors;         // of the faces: 0 for color, 1 for color and light, 2 for light, 3 for that of the material
	int sides;          // of a point
};
layout(location = 0) in vec4 shade;
layout(location = 1) noperspective in vec2 at;
layout(location = 2) flat in float size;
layout(location = 0) out vec4 result;

// How much of the pixel around x is from low to high
float part(float x, float low, float high) { return clamp(min(x + 0.5, high) - max(x - 0.5, low), 0.0, 1.0); }

void main() {
	result = shade;
	if ( kind >= 2 ) {
		float covered = floor(part(at.y, -0.5*width, 0.5*width)*part(at.x, -0.1, size + 0.1)*16.0 + 0.5)/16.0;
		if ( covered <= 0.0 ) discard;
		if ( kind == 2 ) result.a *= covered;
	}
}
