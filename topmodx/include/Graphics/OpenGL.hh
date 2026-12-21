#ifndef _TOPMOD_OPENGL_HH_
#define _TOPMOD_OPENGL_HH_

// The one place that knows where each platform keeps its OpenGL headers

#ifdef _WIN32
// gl.h needs windows.h. Keep that as small as possible: without
// WIN32_LEAN_AND_MEAN it declares a global 'byte', which clashes with
// std::byte wherever 'using namespace std' is active.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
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
