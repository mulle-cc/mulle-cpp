#if __has_include("included.h")
FOUND_QUOTED
#else
MISSING_QUOTED
#endif

#if __has_include(<included.h>)
FOUND_ANGLE
#else
MISSING_ANGLE
#endif

#if __has_include("no-such-header.h")
OOPS
#else
MISSING_OK
#endif

#if defined( __has_include)
DEFINED_OK
#endif

#ifdef __has_include
IFDEF_OK
#endif
