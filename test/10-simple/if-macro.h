#define ADD(a,b) ((a) + (b))
#define CAT(a,b) a ## b
#define ID(x) x
#define WRAP(x) ID(x)
#define VARIADIC(...) __VA_ARGS__
#define OBJECT_CALL ADD(2, 2)

#if ADD(1, 2) == 3
ADD_OK
#else
ADD_BAD
#endif

#if CAT(1, 2) == 12
CAT_OK
#else
CAT_BAD
#endif

#if WRAP( ADD(2, 3)) == 5
NESTED_OK
#else
NESTED_BAD
#endif

#if VARIADIC(1) == 1
VARIADIC_OK
#else
VARIADIC_BAD
#endif

#if OBJECT_CALL == 4
OBJECT_OK
#else
OBJECT_BAD
#endif

#if 0
NEVER
#elif ADD(2, 2) == 4
ELIF_OK
#else
ELIF_BAD
#endif

/* a self-referential macro must terminate instead of recursing forever */
#define SELF(x) SELF(x)
#if SELF(1)
RECURSION_TRUE
#else
RECURSION_FALSE
#endif
