#version 440
// As faceVertex in ShaderDrawing.cc, without textures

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
layout(location = 1) in vec3 light;
layout(location = 2) in vec4 material;
layout(location = 0) out vec4 shade;

void main() {
	vec4 c = color;
	if ( colors == 1 ) c.rgb *= light;
	else if ( colors == 2 ) c = vec4(light, 1.0);
	else if ( colors == 3 ) c.rgb = material.rgb;
	shade = clamp(c, 0.0, 1.0);
	gl_Position = matrix*vec4(place, 1.0);
}
