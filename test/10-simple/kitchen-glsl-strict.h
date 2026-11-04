#version 100
#define SQUARE(x) ((x) * (x))
#define PASTE(a, b) a ## b

void main( void)
{
   float f = SQUARE( 2.0);
   int g = PASTE( foo, bar);
}
