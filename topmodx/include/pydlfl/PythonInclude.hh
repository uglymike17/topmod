/*
 * Include this instead of <Python.h>, and before any other header: Python asks
 * to come first, because on Linux it sets macros that the system headers read.
 */

#ifndef _PYTHON_INCLUDE_HH_
#define _PYTHON_INCLUDE_HH_

#define PY_SSIZE_T_CLEAN

// Qt defines "slots" as a macro, and Python uses it as a name in object.h.
#pragma push_macro("slots")
#undef slots

#if defined(_MSC_VER) && defined(_DEBUG)
// In a debug build pyconfig.h asks the linker for python3xx_d.lib, the debug
// build of Python, which a normal install doesn't have. Python is used without
// _DEBUG instead. The system headers Python reads come first, still with
// _DEBUG, so that they are the same as in every other file.
#  include <assert.h>
#  include <basetsd.h>
#  include <ctype.h>
#  include <errno.h>
#  include <float.h>
#  include <intrin.h>
#  include <io.h>
#  include <limits.h>
#  include <locale.h>
#  include <math.h>
#  include <signal.h>
#  include <stdarg.h>
#  include <stddef.h>
#  include <stdint.h>
#  include <stdio.h>
#  include <stdlib.h>
#  include <string.h>
#  include <sys/stat.h>
#  include <sys/types.h>
#  include <time.h>
#  include <wchar.h>
#  undef _DEBUG
#  include <Python.h>
#  define _DEBUG
#else
#  include <Python.h>
#endif

#pragma pop_macro("slots")

#endif // _PYTHON_INCLUDE_HH_
