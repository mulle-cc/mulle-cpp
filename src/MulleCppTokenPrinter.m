#import "MulleCppTokenPrinter.h"

#import "MulleCpp+Parser.h"

#include <ctype.h>


@implementation MulleCppTokenPrinter

static char  *c_string_for_parser_state( enum parser_state   state)
{
   switch( state)
   {
   case unknown           : return( "UNKNOWN");
   case multiline_comment : return( "C_COMMENT");
   case eol_comment       : return( "CPP_COMMENT");
   case string            : return( "STRING");
   case characters        : return( "CHARACTERS");
   case number            : return( "NUMBER");
   case eof               : return( "EOF");
   case fatal             : return( "FATAL");
   }
   return( "???");
}


static void  print_as_cstring( uint8_t *s, int len)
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


+ (void) printToken:(struct parser_token *) t
{
   struct parser_range                  *range;
   struct parser_rangearrayenumerator   rover;

   printf( "%s:", c_string_for_parser_state( t->state));
   rover = parser_rangearray_enumerate( &t->ranges);
   while( (range = parser_rangearrayenumerator_next( &rover)))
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
   printf( "\n");
}


@end
