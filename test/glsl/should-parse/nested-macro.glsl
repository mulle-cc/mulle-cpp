// expect: A expands to B, then B expands to 1
#define A B
#define B 1

int x = A;
