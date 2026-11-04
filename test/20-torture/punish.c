/*
 * punish.c - torture test for the mulle-cpp preprocessor.
 *
 * Every construct the preprocessor supports is exercised here. The file is
 * preprocessed with both `mulle-cpp` and `gcc -E -P`; the token streams are
 * compared after whitespace normalization (see compare-gcc.sh).
 */

/* --- object-like macros ------------------------------------------------ */
#define ZERO      0
#define ONE       1
#define TWO       (ONE + ONE)
#define STRING    "literal"
#define EMPTY
#define SELF      SELF

int obj_macros = ZERO + ONE + TWO;
const char *obj_string = STRING;
int obj_empty = 1 EMPTY 2;

/* --- function-like macros --------------------------------------------- */
#define ADD(a, b)      ((a) + (b))
#define SQUARE(x)      ((x) * (x))
#define MAX(a, b)      ((a) > (b) ? (a) : (b))
#define IDENT(x)       x
#define NOARGS()       42

int fn_macros = ADD( 1, 2) + SQUARE( 3) + MAX( 4, 5) + IDENT( 6) + NOARGS();

/* --- nested invocation and rescanning --------------------------------- */
#define ONE_PLUS      (ONE + 1)
#define TWICE(x)      ADD( x, x)

int nested = TWICE( SQUARE( 2)) + ONE_PLUS;

/* --- argument prescan (indirection) ----------------------------------- */
#define STR(x)        #x
#define XSTR(x)       STR( x)

const char *indirect = XSTR( ONE);

/* --- stringize -------------------------------------------------------- */
#define QUOTE(x)      #x

const char *q1 = QUOTE(hello);
const char *q2 = QUOTE(  spaced   out  );
const char *q3 = QUOTE(1 + 2);

/* --- token pasting ---------------------------------------------------- */
#define GLUE(a, b)    a ## b
#define DECL(type, n) type GLUE(var_, n)

DECL( int, alpha);
DECL( int, beta);
int pasted = GLUE( 12, 34);

/* --- variadic macros -------------------------------------------------- */
#define LOG(fmt, ...)        emit( fmt, __VA_ARGS__)
#define LOG_OPT(fmt, ...)    emit( fmt , ##__VA_ARGS__)
#define COUNT(...)           count_impl( __VA_ARGS__)

void use_variadic( void)
{
   LOG( "%d %d", 1, 2);
   LOG_OPT( "solo");
   LOG_OPT( "%d", 3);
   COUNT( a, b, c);
}

/* --- recursion guard -------------------------------------------------- */
#define RECURSIVE     RECURSIVE
#define MUTUAL_A      MUTUAL_B
#define MUTUAL_B      MUTUAL_A

int rec = RECURSIVE;
int mut = MUTUAL_A;

/* --- conditionals ----------------------------------------------------- */
#define LEVEL         3

#if LEVEL > 2
int cond_high = 1;
#elif LEVEL > 0
int cond_mid = 1;
#else
int cond_low = 1;
#endif

#if defined( LEVEL) && ! defined( UNDEFINED_THING)
int cond_defined = 1;
#endif

#ifndef UNDEFINED_THING
int cond_not_defined = 1;
#else
int cond_was_defined = 1;
#endif

#if (1 << 4) == 16 && (0x10 | 0x01) == 0x11 && (7 & 3) == 3
int cond_arithmetic = 1;
#endif

#if 0
int never_compiled = 1;
#elif 1
int elif_taken = 1;
#else
int never_compiled_2 = 1;
#endif

/* --- #undef and redefinition ------------------------------------------ */
#undef LEVEL
#define LEVEL 9

#if LEVEL == 9
int redefined = 1;
#endif

/* --- predefined macros ------------------------------------------------ */
int current_line = __LINE__;
const char *current_file = __FILE__;

/* --- include ---------------------------------------------------------- */
#include "punish-include.h"

int after_include = included_var + INCLUDED_CONST;

/* --- #line ------------------------------------------------------------ */
#line 200 "virtual.c"
int virtual_line = __LINE__;
#line 300
int virtual_line2 = __LINE__;

/* --- multi-line macro (continuation) ---------------------------------- */
#define LONG_SUM(a, b) \
   ((a) + \
    (b))

int long_sum = LONG_SUM( 10, 20);

/* --- undefined identifiers in #if evaluate to 0 ----------------------- */
#if UNDEFINED_ID
int undef_is_true = 1;
#else
int undef_is_false = 1;
#endif

#if defined UNPAREN
int unparen_true = 1;
#elif defined( UNPAREN)
int unparen_true2 = 1;
#else
int unparen_false = 1;
#endif

/* --- #if operator precedence and parentheses -------------------------- */
#if 1 + 2 * 3 == 7 && (1 + 2) * 3 == 9 && -1 < 0 && ~0 == -1
int precedence_ok = 1;
#endif

#if (2 || 0) && !0 && (1 ? 1 : 0)
int logical_ok = 1;
#endif

/* --- empty arguments -------------------------------------------------- */
#define OPTIONAL(x) [ x]
int opt_empty = 0 OPTIONAL();
int opt_full  = 0 OPTIONAL( 5);

/* --- stringize of variadic ------------------------------------------- */
#define VSTR(...) #__VA_ARGS__
const char *vstr = VSTR( a, b, c);

/* --- comments inside macro invocations ------------------------------- */
int commented = ADD( 1 /* first */, 2 /* second */);

/* --- nested conditionals --------------------------------------------- */
#if 1
#  if 1
int nested_both = 1;
#  else
int nested_inner_else = 1;
#  endif
#else
#  if 1
int nested_outer_else = 1;
#  endif
#endif

/* --- redefinition via #undef ----------------------------------------- */
#define TOGGLE 1
#undef TOGGLE
#define TOGGLE 2
int toggled = TOGGLE;

/* --- paste with empty token ------------------------------------------ */
#define MAYBE(x) prefix ## x
int maybe = MAYBE( 1);

/* --- chained object macros ------------------------------------------- */
#define CHAIN_A CHAIN_B
#define CHAIN_B CHAIN_C
#define CHAIN_C 99
int chained = CHAIN_A;

/* --- line continuation inside arguments ------------------------------ */
int continued = ADD( 1, \
                     2);

/* --- #pragma (ignored) ----------------------------------------------- */
#pragma once
#pragma GCC diagnostic ignored "-Wunused"

int after_pragma = 1;

/* --- macro expanding to an operator ---------------------------------- */
#define PLUS +
int op_macro = 3 PLUS 4;

/* --- function macro used as identifier (not a call) ------------------ */
#define FN(x) ((x) + 1)
int (*fp)( int) = FN;
int fn_value = FN( 5);

/* --- empty body macro used with #ifdef ------------------------------- */
#define FLAG_ONLY
#ifdef FLAG_ONLY
int flag_is_set = 1;
#endif

/* --- self-referential function macro (recursion guard) --------------- */
#define SELF_FN(x) SELF_FN( x)
int self_fn = SELF_FN( 1);

/* --- ternary and shift in #if ---------------------------------------- */
#if (1 ? 2 : 3) == 2 && (1 << 2) == 4 && (16 >> 2) == 4
int ternary_shift = 1;
#endif

/* --- #line then include, to force return marker ---------------------- */
#line 500 "generated.c"
int in_generated = 1;
#include "punish-include2.h"
int after_line_include = second_included;

/* --- name... variadic parameter form --------------------------------- */
#define CALLN(fmt, args...) emit( fmt, args)
CALLN( "%d %d", 7, 8);

/* --- multi-argument ##__VA_ARGS__ (comma-joining path) --------------- */
#define JOIN(fmt, ...) join_all( fmt, ##__VA_ARGS__)
JOIN( "%d %d %d", 1, 2, 3);

/* --- character constants in #if -------------------------------------- */
#if 'A' == 65 && 'z' == 122
int char_const_ok = 1;
#endif

/* --- #import (include once) ------------------------------------------ */
#import "punish-fresh.h"
#import "punish-fresh.h"

int after_import = fresh_imported;

/* --- paste with a literal (non-parameter) right operand -------------- */
#define SUFFIX(x) x ## _suffix
int SUFFIX( name);

/* --- #undef of a defined macro, then verify it is gone --------------- */
#define TEMP 1
#undef TEMP
#ifndef TEMP
int temp_undefed = 1;
#endif

/* --- #warning goes to the diagnostic callback, does not abort -------- */
#warning this is only a warning
int after_warning = 1;

/* --- #include_next (treated like #include when no search path) ------- */
#include_next "punish-next.h"
int after_include_next = next_included;





