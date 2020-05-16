#import "MulleCppTokenPrinter.h"

#include "lexer-types.h"
#include "lexer-range.h"
#include "lexer-token.h"

#include <ctype.h>


@implementation MulleCppTokenPrinter


static void   print_as_cstring( uint8_t *s, int len)
{
   uint8_t   *sentinel;

   putchar( '\"');
   for( sentinel = &s[ len]; s < sentinel; ++s)
   {
      switch( *s)
      {
      case '\a' : putchar( '\\'); putchar( 'a');  break;
      case '\b' : putchar( '\\'); putchar( 'b');  break;
      case '\f' : putchar( '\\'); putchar( 'f');  break;
      case '\n' : putchar( '\\'); putchar( 'n');  break;
      case '\r' : putchar( '\\'); putchar( 'r');  break;
      case '\t' : putchar( '\\'); putchar( 't');  break;
      case '\v' : putchar( '\\'); putchar( 'v');  break;
      case '\'' : putchar( '\\'); putchar( '\''); break;
      case '?'  : putchar( '\\'); putchar( '?');  break;
      case '"'  : putchar( '\\'); putchar( '"');  break;
      case '\\' : putchar( '\\'); putchar( '\\'); break;
      default   :
         if( isprint( *s))
         {
            putchar( *s);
            break;
         }
         putchar( '\\');
         putchar( ((*s >> 6) & 007) + '0');
         putchar( ((*s >> 3) & 007) + '0');
         putchar( (*s & 007)        + '0');
         break;
      }
   }
   putchar( '\"');
}


+ (void) printToken:(struct lexer_token *) t
{
   struct lexer_range                  *range;
   struct lexer_rangearrayenumerator   rover;

   printf( "%s:", lexer_state_c_string_description( t->state));
   rover = lexer_rangearray_enumerate( &t->ranges);
   while( (range = _lexer_rangearrayenumerator_next( &rover)))
   {
      switch( t->state)
      {
      case characters :
      case string     :
         print_as_cstring( &range->start[ 1], (int) (range->end - range->start) - 2);
         break;

      default :
         print_as_cstring( range->start, (int) (range->end - range->start));
      }
   }
   lexer_rangearrayenumerator_done( &rover);

   printf( "\n");
}


@end
