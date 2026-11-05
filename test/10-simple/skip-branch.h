/* A skipped group is inert: only the nesting matters. #define, #include,
 * #error and #pragma inside one must not run, and an #else or #elif whose
 * frame had an active parent and no branch taken yet must still turn output
 * back on. Every token outside the taken branches has to stay missing.
 */

#if 1
#  if 0
SKIPPED_THEN
#  else
ELSE_OK
#  endif

#  if 0
#    define SKIPPED_MACRO 1
#    include <stdio.h>
#    error must not fire even with a # in the text
#    pragma once
#  elif 1
ELIF_OK
#  endif

#  if 0
#    if 1
#    endif
NESTED_SKIPPED
#  endif

#  if 0
#    define SKIPPED_MULTILINE(x) \
        ((x) + 1)
#  endif

/* the #define above was skipped, so this must not be taken */
#  ifdef SKIPPED_MACRO
SKIPPED_MACRO_LEAKED
#  endif
#endif

AFTER_OK
