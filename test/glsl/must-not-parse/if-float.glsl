// expect: error because #if needs an integer constant expression
#if 1.0
int x = 1;
#endif
