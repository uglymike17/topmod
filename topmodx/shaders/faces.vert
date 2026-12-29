#version 440
// As faceVertex in ShaderDrawing.cc, without textures

layout(std140, binding = 0) uniform Values {
	mat4 matrix;
	vec4 color;
	vec2 area;
	float width;
	float nearPart;
	int kind;
	int colors;         // 0: color, 1: color and light, 2: light, 3: that of the material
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
