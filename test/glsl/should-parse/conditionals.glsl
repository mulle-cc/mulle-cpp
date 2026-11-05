// expect: the #if A == 1 branch is selected and the others are skipped
#define A 1

#if A == 1
int x = 1;
#elif A == 2
int x = 2;
#else
int x = 3;
#endif
