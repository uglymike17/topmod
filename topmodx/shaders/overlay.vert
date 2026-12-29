#version 440
// A picture over the whole view. Its first row is at the top, where y is 1 in all graphics
// APIs that TopMod27 uses.
layout(location = 0) out vec2 spot;
void main() {
	spot = vec2(gl_VertexIndex/2, gl_VertexIndex % 2);
	gl_Position = vec4(spot.x*2.0 - 1.0, 1.0 - spot.y*2.0, 0.0, 1.0);
}
