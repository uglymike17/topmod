// The texture four times: repeated in both directions, or not across, not down, or in
// neither, where the pixels at its border don't mix with those of the other edge
layout(binding = 1) uniform sampler2D repeated;
layout(binding = 2) uniform sampler2D onceAcross;
layout(binding = 3) uniform sampler2D onceDown;
layout(binding = 4) uniform sampler2D once;
layout(location = 1) in vec2 spot;
layout(location = 2) flat in int inPicture; // the PictureWithin

vec4 pictureHere() {
	vec2 x = dFdx(spot), y = dFdy(spot);
	if ( inPicture == 3 ) return textureGrad(once, spot, x, y);
	if ( inPicture == 2 ) return textureGrad(onceDown, spot, x, y);
	if ( inPicture == 1 ) return textureGrad(onceAcross, spot, x, y);
	return textureGrad(repeated, spot, x, y);
}
