// expect: function-like macro SQUARE expands with its argument
#define SQUARE(x) ((x) * (x))

void main(void)
{
   float x = SQUARE(2.0);
}
