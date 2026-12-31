#version 440
#extension GL_GOOGLE_include_directive : enable
// As faceVertex in ShaderDrawing.cc, with a texture if TEXTURED

#include "values.glsl"
layout(location = 0) in vec3 place;
layout(location = 1) in vec3 light;
layout(location = 2) in vec4 material;
layout(location = 0) out vec4 shade;
#ifdef TEXTURED
layout(location = 3) in vec2 picturePlace;
layout(location = 1) out vec2 spot;
layout(location = 2) flat out int inPicture;
#endif

void main() {
	vec4 c = color;
	if ( colors == 1 ) c.rgb *= light;
	else if ( colors == 2 ) c = vec4(light, 1.0);
	else if ( colors == 3 ) c.rgb = material.rgb;
	shade = clamp(c, 0.0, 1.0);
#ifdef TEXTURED
	spot = picturePlace;
	inPicture = int(material.a*255.0 + 0.5);
#endif
	gl_Position = matrix*vec4(place, 1.0);
}
