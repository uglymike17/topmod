// Which drawing a test program uses, as main.cc of TopMod27 decides it from the
// command line. To call before the application object is made, and then
// settleDrawing() after it, as TopMod.cc does.
//
// TOPMOD_DRAWING=old is --old-drawing. TOPMOD_DRAWING=nocore is a computer without
// the core profile that the new drawing needs: it asks for a version of OpenGL that
// no computer has, so the view must turn to the old drawing. TOPMOD_DRAWING=mesa21 is
// the same with the usual version, on a computer that really has no core profile.
// TOPMOD_DRAWING=qrhi is --qrhi.

#ifndef DRAWING_CHOICE_HH
#define DRAWING_CHOICE_HH

#include <QSurfaceFormat>

#include "GLWidget.hh"

inline QByteArray drawingChoice() { return qgetenv("TOPMOD_DRAWING"); }

inline void wantDrawing() {
  QSurfaceFormat format = GLWidget::surfaceFormat(drawingChoice() != "old");
  if ( drawingChoice() == "nocore" ) format.setVersion(9, 9);
  QSurfaceFormat::setDefaultFormat(format);
}

// As TopMod.cc does it, after the application object is made
inline void settleDrawing() {
  if ( drawingChoice() != "qrhi" ) { GLWidget::settleFormat(); return; }
  QString why;
  if ( !GLWidget::useRhi(&why) ) qFatal("--qrhi isn't possible: %s", qPrintable(why));
}

#endif
