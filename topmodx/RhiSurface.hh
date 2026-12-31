/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#ifndef _RHI_SURFACE_HH_
#define _RHI_SURFACE_HH_

#include <vector>

#include <QCoreApplication>
#include <QRhiWidget>

#include "RhiDrawing.hh"
#include "ViewSurface.hh"

class GLWidget;
class RhiTests;
class QLabel;
class QRhiTexture;

/*!
	\file RhiSurface.hh
	\brief What the view draws on with QRhi: always on macOS unless the user asks for OpenGL,
	and elsewhere with --qrhi

	What QPainter draws on top of the model is painted into a picture, which the graphics
	card puts over the model in the same frame: so it can't flicker, and it is in the
	screenshots too.
*/

class RhiSurface : public QRhiWidget, public ViewSurface {
	// Not Q_OBJECT, so it needs this for its texts
	Q_DECLARE_TR_FUNCTIONS(RhiSurface)
	friend class ::RhiTests;
public :
	RhiSurface(GLWidget& view, Api api);
	~RhiSurface() override;

	//! Metal on macOS, Direct3D 11 on Windows and OpenGL on Linux
	static Api usualApi();
	//! Tries it. If it is possible, says on which graphics device (qInfo), otherwise why not.
	static bool isPossible(Api api, QString *why);

	RhiDrawing& drawing() { return mDrawing; }

	QWidget *widget() override { return this; }
	bool isValid() const override { return mDrawn; }
	QImage grab() override { return grabFramebuffer(); }

protected :
	void initialize(QRhiCommandBuffer *commands) override;
	void render(QRhiCommandBuffer *commands) override;
	void releaseResources() override;
	void resizeEvent(QResizeEvent *event) override;
	void changeEvent(QEvent *event) override;

private :
	GLWidget& mView;
	RhiDrawing mDrawing;
	QLabel *mFailure = nullptr; //!< over the view, if it can't be drawn
	QString mWhy;
	bool mDrawn = false;
	void fail(const QString& why);
	void retranslateFailure();

	// For tests/rhi_tests.cc: how long each picture takes until the graphics device is
	// done with it
	bool mMeasures = false;
	std::vector<double> mMilliseconds;
	int mFrames = 0;
	QRhiTexture *mOnePixel = nullptr;
	void waitForGraphics(QRhiCommandBuffer *commands);
};

#endif /* _RHI_SURFACE_HH_ */
