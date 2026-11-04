#define ADD(a, b) \
   ((a) + (b))
#define LONG(x) \
   do { \
      x; \
   } while(0)
int r = ADD(1, 2);
void f(void) { LONG(g()); }
