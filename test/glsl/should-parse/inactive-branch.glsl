// expect: skipped #if 0 content cannot trigger errors
#if 0
#define S(x) #x
#define CAT(a, b) a ## b
#define FIRST(a, ...) a
#include "not-there.glsl"
#foo
#elif 1
#endif

void main(void)
{
}
