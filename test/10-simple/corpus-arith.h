#if (2 + 3) * 4 == 20 && (1 << 3) == 8
int ok;
#endif
#if 0x10 == 16 && 010 == 8
int octal;
#endif
#if !defined(X) || (3 > 2)
int or_test;
#endif
