#define SQUARE(x) ((x) * (x))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define STR(x) #x
#define CAT(a, b) a ## b
#define LOG(fmt, ...) log_call( fmt, __VA_ARGS__)
#define VALUE 42

#if defined(VALUE) && VALUE > 40
int big = VALUE;
#else
int small;
#endif

#ifndef MISSING
int not_missing;
#endif

int main( void)
{
   CAT( my, func)( SQUARE( MAX( 1, 2)));
   LOG( "%d", VALUE);
   return( 0);
}
