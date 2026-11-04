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
