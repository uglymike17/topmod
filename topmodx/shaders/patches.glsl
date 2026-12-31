// The curved patches of three degrees: as patchPoints in ShaderDrawing.cc. The textures have
// 16 texels for each patch. Colors and normals are in the shaders that use them.
layout(binding = 5) uniform sampler2D points;

ivec2 texelOf(int patch_, int i, int across) { return ivec2(patch_ % across*16 + i, patch_/across); }
vec4 pointAt(int patch_, int i) { return texelFetch(points, texelOf(patch_, i, textureSize(points, 0).x/16), 0); }
vec4 weights(float t) {
	float s = 1.0 - t;
	return vec4(s*s*s, 3.0*s*s*t, 3.0*s*t*t, t*t*t);
}
vec3 onPatch(int patch_, vec2 at) {
	vec4 u = weights(at.x), v = weights(at.y), sum = vec4(0.0);
	for ( int row = 0; row < 4; row++ )
		for ( int i = 0; i < 4; i++ ) sum += u[i]*v[row]*pointAt(patch_, 4*row + i);
	return sum.xyz;
}
