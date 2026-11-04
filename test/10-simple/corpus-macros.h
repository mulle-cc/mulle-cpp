#define A 1
#define B A + A
#define CAT(a,b) a##b
#define STR(x) #x
#define XSTR(x) STR(x)
#define EMPTY
#define F(x) (x)
int v = B;
int w = CAT(foo, bar);
const char *s = STR(hello world);
const char *t = XSTR(B);
int e = F( EMPTY 1);
