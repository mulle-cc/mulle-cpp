#define N 5
#if N > 3
int big;
#elif N > 1
int medium;
#else
int small;
#endif
#if defined(N) && !defined(MISSING)
int has_n;
#endif
#ifdef MISSING
int no;
#else
int yes;
#endif
