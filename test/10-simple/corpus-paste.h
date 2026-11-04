#define GLUE(a, b) a ## b
#define DECL(t, n) t GLUE(var_, n)
DECL(int, x);
int v = GLUE(1, 2);
