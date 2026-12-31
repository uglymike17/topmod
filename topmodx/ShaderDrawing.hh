/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#ifndef _SHADER_DRAWING_HH_
#define _SHADER_DRAWING_HH_

#include <memory>

#include "CalculatedPicking.hh"

/*!
	\file ShaderDrawing.hh
	\brief Draws with vertex buffers and shaders, in the core profile of OpenGL 3.3

	It draws what FixedDrawing draws, but for faces with corners that point inwards
	or with holes: these are only filled where they are.

	The graphics card keeps the model. draw() compares the model with what was sent,
	by a number that is calculated from all that is visible of it, and sends it again
	when it is another one. When only the camera has moved (ViewScene), the model
	isn't even looked at.

	Lines and points are drawn as rectangles and discs made of triangles: a core
	profile doesn't have to draw lines that are wider than one pixel.

	The mouse finds things as before: CalculatedPicking doesn't use OpenGL.
*/

class ShaderDrawing : public CalculatedPicking {
public :
	ShaderDrawing();
	~ShaderDrawing() override;

	//! Whether the current OpenGL context has what this needs
	static bool isPossible();

	void initialize(const ViewScene& scene) override;
	void draw(const ViewScene& scene) override;
	void drawAxisIndicator(const ViewScene& scene) override;
	bool isCurrent(const ViewScene& scene) override;
	void release() override;

	//! What went to the graphics card since the start: how often, and how many bytes
	//! And how often it had to look for changes
	struct Sent { int models = 0, selections = 0, looks = 0; long long modelBytes = 0, selectionBytes = 0; };
	const Sent& sent() const { return count; }

	//! The width that thinner lines get, for a comparison with a driver whose old
	//! OpenGL has another one. 0: as initialize() finds it. Set it before the first picture.
	void setLeastWidth(double width) { leastWidth = width; }

	//! Draws upside down, for a comparison with a graphics API that counts y downwards: the
	//! places in each pixel where it takes its samples are mirrored
	void setUpsideDown(bool on) { upsideDown = on; }

	//! Takes the smaller sizes of the next texture from Texture::smallerSizes(), as RhiDrawing
	//! does, and not from OpenGL: for a comparison, as each driver makes them in its own way
	//! where the width or height isn't a power of two
	void setSmallerSizes(bool on) { smallerSizes = on; }

	//! Takes each pixel of a texture from its full size, also where it is shown smaller: for a
	//! comparison on software renderers, which choose among the sizes in different ways
	void setOnlyFullSize(bool on) { onlyFullSize = on; }

private :
	struct Graphics;
	std::unique_ptr<Graphics> g; //!< NULL without a context
	Sent count;
	double leastWidth = 0;
	bool upsideDown = false, smallerSizes = false, onlyFullSize = false;
};

#endif /* _SHADER_DRAWING_HH_ */
