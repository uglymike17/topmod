#version 440
// A point as a disc, or as a square where a pixel has one sample: as dotVertex in
// ShaderDrawing.cc. With COLORED each has its own color.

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
layout(location = 0) in vec3 place;
#ifdef COLORED
layout(location = 1) in vec4 dotColor;
#endif
layout(location = 0) out vec4 shade;

void main() {
#ifdef COLORED
	shade = clamp(dotColor, 0.0, 1.0);
#else
	shade = clamp(color, 0.0, 1.0);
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
