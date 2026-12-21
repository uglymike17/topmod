#ifndef _TOPMOD_PORTABILITY_HH_
#define _TOPMOD_PORTABILITY_HH_

// Small differences between compilers and platforms, kept in one place

#include <string.h>

#ifdef _MSC_VER
#define strcasecmp _stricmp
#else
#include <strings.h>
#endif

#endif // _TOPMOD_PORTABILITY_HH_
