/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#include "RhiSurface.hh"
#include "GLWidget.hh"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QLabel>
#include <QOffscreenSurface>
#include <QPainter>
#include <rhi/qrhi.h>

namespace {

int samplesToUse = 4;

QString nameOf(QRhiWidget::Api api) {
	switch ( api ) {
	case QRhiWidget::Api::OpenGL: return "OpenGL";
	case QRhiWidget::Api::Metal: return "Metal";
	case QRhiWidget::Api::Direct3D11: return "Direct3D 11";
	case QRhiWidget::Api::Direct3D12: return "Direct3D 12";
	case QRhiWidget::Api::Vulkan: return "Vulkan";
	default: return "no graphics";
	}
}

}

QRhiWidget::Api RhiSurface::usualApi() {
	// To compare them on one computer
	if ( qEnvironmentVariable("TOPMOD_QRHI_API") == "opengl" ) return Api::OpenGL;
#if defined(Q_OS_MACOS)
	return Api::Metal;
#elif defined(Q_OS_WIN)
	return Api::Direct3D11;
#else
	return Api::OpenGL;
#endif
}

bool RhiSurface::isPossible(Api api, QString *why) {
	// To try what TopMod27 does on a computer that can't
	if ( qEnvironmentVariable("TOPMOD_QRHI_API") == "none" ) {
		*why = nameOf(api) + " can't be used on this computer";
		return false;
	}
	std::unique_ptr<QOffscreenSurface> surface;
	std::unique_ptr<QRhi> rhi;
#if QT_CONFIG(opengl)
	if ( api == Api::OpenGL ) {
		// The shaders are for the core profile of OpenGL 3.3, see GLWidget::settleFormat()
		if ( QSurfaceFormat::defaultFormat().profile() != QSurfaceFormat::CoreProfile ) {
			*why = "OpenGL has no core profile of version 3.3 here";
			return false;
		}
		surface.reset(QRhiGles2InitParams::newFallbackSurface());
		QRhiGles2InitParams params;
		params.format = QSurfaceFormat::defaultFormat();
		params.fallbackSurface = surface.get();
		rhi.reset(QRhi::create(QRhi::OpenGLES2, &params));
	}
#endif
#ifdef Q_OS_WIN
	if ( api == Api::Direct3D11 ) {
		QRhiD3D11InitParams params;
		rhi.reset(QRhi::create(QRhi::D3D11, &params));
	}
#endif
#if defined(Q_OS_MACOS)
	if ( api == Api::Metal ) {
		QRhiMetalInitParams params;
		rhi.reset(QRhi::create(QRhi::Metal, &params));
	}
#endif
	if ( !rhi ) {
		*why = nameOf(api) + " can't be used on this computer";
		return false;
	}
	samplesToUse = rhi->supportedSampleCounts().contains(4) ? 4 : 1;
	const QRhiDriverInfo info = rhi->driverInfo();
	qInfo("QRhi: %s on %s, %d samples for each pixel", qPrintable(nameOf(api)), info.deviceName.constData(), samplesToUse);
	return true;
}

RhiSurface::RhiSurface(GLWidget& view, Api api) : QRhiWidget(&view), mView(view) {
	setApi(api);
	setSampleCount(samplesToUse);
	// It comes while Qt paints
	connect(this, &QRhiWidget::renderFailed, this, [this, api]() { fail(nameOf(api) + " doesn't work on this computer."); }, Qt::QueuedConnection);
}

RhiSurface::~RhiSurface() { releaseResources(); }

void RhiSurface::initialize(QRhiCommandBuffer *) { mDrawing.start(rhi(), renderTarget()); }

void RhiSurface::releaseResources() {
	mDrawing.release();
	delete mOnePixel;
	mOnePixel = nullptr;
}

void RhiSurface::render(QRhiCommandBuffer *commands) {
	QElapsedTimer timer;
	timer.start();
	QImage overlay;
	if ( mView.hasOverlays() ) {
		const QSize size = renderTarget()->pixelSize();
		overlay = QImage(size, QImage::Format_RGBA8888_Premultiplied);
		overlay.fill(Qt::transparent);
		QPainter painter(&overlay);
		painter.scale(double(size.width())/width(), double(size.height())/height());
		mView.drawOverlays(&painter);
	}
	mView.makePatchesToDraw();
	if ( !mDrawing.frame(mView.scene(), commands, renderTarget(), overlay) ) {
		QMetaObject::invokeMethod(this, [this]() { fail("The graphics device can't draw the model."); }, Qt::QueuedConnection);
		return;
	}
	mView.mOnlyCameraMoved = mView.mLookNeeded = false;
	if ( !mDrawn ) qInfo("QRhi: the first picture is drawn");
	mDrawn = true;
	mFrames++;
	if ( mMeasures ) {
		waitForGraphics(commands);
		mMilliseconds.push_back(timer.nsecsElapsed()/1e6);
	}
}

// Reads one pixel of the picture back, which can't be done before it is finished
void RhiSurface::waitForGraphics(QRhiCommandBuffer *commands) {
	if ( !mOnePixel ) {
		mOnePixel = rhi()->newTexture(QRhiTexture::RGBA8, QSize(1, 1), 1, QRhiTexture::UsedAsTransferSource);
		if ( !mOnePixel->create() ) return;
	}
	QRhiTextureCopyDescription one;
	one.setPixelSize(QSize(1, 1));
	QRhiResourceUpdateBatch *updates = rhi()->nextResourceUpdateBatch();
	updates->copyTexture(mOnePixel, resolveTexture() ? resolveTexture() : colorTexture(), one);
	QRhiReadbackResult result;
	updates->readBackTexture(QRhiReadbackDescription(mOnePixel), &result);
	commands->resourceUpdate(updates);
	rhi()->finish();
}

void RhiSurface::resizeEvent(QResizeEvent *event) {
	QRhiWidget::resizeEvent(event);
	if ( mFailure ) mFailure->setGeometry(rect());
}

void RhiSurface::changeEvent(QEvent *event) {
	if ( mFailure && event->type() == QEvent::LanguageChange ) retranslateFailure();
	QRhiWidget::changeEvent(event);
}

void RhiSurface::retranslateFailure() {
#ifdef Q_OS_MACOS
	const QString instead = tr("Start it with --opengl.");
#else
	const QString instead = tr("Start it without --qrhi.");
#endif
	mFailure->setText(tr("TopMod27 can't show the model.") + "\n\n" + mWhy + "\n\n" + instead);
}

// Instead of an empty view
void RhiSurface::fail(const QString& why) {
	if ( mFailure ) return;
	qWarning("QRhi: %s", qPrintable(why));
	mWhy = why;
	mFailure = new QLabel(this);
	retranslateFailure();
	mFailure->setObjectName("rhiFailure");
	mFailure->setAlignment(Qt::AlignCenter);
	mFailure->setWordWrap(true);
	mFailure->setAutoFillBackground(true);
	mFailure->setGeometry(rect());
	mFailure->show();
}
