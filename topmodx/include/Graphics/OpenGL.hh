#ifndef _TOPMOD_OPENGL_HH_
#define _TOPMOD_OPENGL_HH_

// The one place that knows where each platform keeps its OpenGL headers

#ifdef _WIN32
// gl.h needs windows.h. NOMINMAX keeps windows.h from defining min and
// max as macros, which would break std::min and std::max.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#ifdef __APPLE__
#include <OpenGL/gl.h>
#include <OpenGL/glu.h>
#else
#include <GL/gl.h>
#include <GL/glu.h>
#endif

#endif // _TOPMOD_OPENGL_HH_
