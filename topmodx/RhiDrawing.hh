/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#ifndef _RHI_DRAWING_HH_
#define _RHI_DRAWING_HH_

#include <memory>

#include <QImage>

#include "CalculatedPicking.hh"

class QRhi;
class QRhiCommandBuffer;
class QRhiRenderTarget;

/*!
	\file RhiDrawing.hh
	\brief Draws with QRhi of Qt: with Metal, as usual on macOS, and with --qrhi elsewhere
	with Direct3D 11 (Windows) or OpenGL (Linux), which is a trial

	It draws all that ShaderDrawing does, and in the same way: what the lines, points and
	patches are comes from DrawingShapes.hh for both, and the shaders in shaders/ do what
	those in ShaderDrawing.cc do.

	RhiSurface calls start() and frame(). The mouse finds things as before:
	CalculatedPicking uses no graphics at all.
*/

class RhiDrawing : public CalculatedPicking {
public :
	RhiDrawing();
	~RhiDrawing() override;

	//! Before the first picture, and when what is drawn on may be of another kind
	void start(QRhi *rhi, QRhiRenderTarget *target);
	//! A whole picture, with the other one on top of it if there is one: as large, and
	//! in the format RGBA8888_Premultiplied. Returns false if something can't be made.
	bool frame(const ViewScene& scene, QRhiCommandBuffer *commands, QRhiRenderTarget *target, const QImage& overlay);

	bool isCurrent(const ViewScene& scene) override;
	void release() override;
	// Without a QRhiCommandBuffer there is nothing to draw with
	void initialize(const ViewScene&) override {}
	void draw(const ViewScene&) override {}
	void drawAxisIndicator(const ViewScene&) override {}

	//! The smallest width of a line, and the steps of the widths: ShaderDrawing asks
	//! OpenGL for them, and the other graphics APIs have none.
	void setLineWidths(double least, double step) { leastWidth = least; widthStep = step; }
	//! As if the graphics device allowed no larger textures, for what is sent from now on, or 0 for
	//! what it does allow. For a test, as is the number of parts that the patches are sent in.
	void setLargestTexture(int size) { largestTexture = size; }
	int texturesOfPatches() const;
	//! As ShaderDrawing::setOnlyFullSize
	void setOnlyFullSize(bool on) { onlyFullSize = on; }

private :
	struct Graphics;
	std::unique_ptr<Graphics> g;
	double leastWidth = 0.5, widthStep = 0.125;
	int largestTexture = 0;
	bool onlyFullSize = false;
};

#endif /* _RHI_DRAWING_HH_ */
