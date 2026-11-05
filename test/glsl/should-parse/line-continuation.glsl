// expect: the macro body continues across the backslash-newline
#define ADD(a, b) \
   ((a) + (b))

int x = ADD(1, 2);
