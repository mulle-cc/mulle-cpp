#if ! defined( __has_attribute)
#error __has_attribute is not predefined
#endif

#if ! defined( __has_builtin)
#error __has_builtin is not predefined
#endif

#ifdef __has_attribute
HAS_ATTRIBUTE
#endif

#ifdef __has_builtin
HAS_BUILTIN
#endif

#if __has_attribute( __nothrow__)
NOTHROW
#else
NO_NOTHROW
#endif

#if __has_builtin( __builtin_expect)
EXPECT
#else
NO_EXPECT
#endif

#ifndef __has_c_attribute
#error __has_c_attribute is not predefined
#endif

#ifndef __has_feature
#error __has_feature is not predefined
#endif

#ifndef __has_extension
#error __has_extension is not predefined
#endif

#if __has_c_attribute( __deprecated__)
C_ATTRIBUTE_OK
#endif
