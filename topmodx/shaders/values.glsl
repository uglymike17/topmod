// What a call that draws has of its own: struct Values in RhiDrawing.cc
layout(std140, binding = 0) uniform Values {
	mat4 matrix;
	vec4 color;
	vec2 area;          // the size of the view, in pixels
	float width;
	float nearPart;     // a place is behind the near plane when z + nearPart*w < 0: 1 in OpenGL, 0 in the others
	int kind;           // of a line or point: 0 for several samples in a pixel, 1 for one sample, 2 smooth, 3 smooth without blending
	int colors;         // of the faces: 0 for color, 1 for color and light, 2 for light, 3 for that of the material
	int sides;          // of a point
	int textured;       // whether the colors are multiplied by those of the texture
	int within;         // of lines and points: in which directions they are PictureWithin
	int lines;          // of the patches: 0 for a grid, 1 for the two borders at the outside, 2 for the first, 3 for normals
};
