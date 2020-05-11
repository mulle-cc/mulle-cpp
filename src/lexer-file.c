#include "lexer-file.h"

#include "lexer-filetoken.h"
#include "lexer-filerange.h"

#include "include-private.h"


int   lexer_file16_lexer_loop( struct lexer_file16 *file, struct lexer *p)
{
   int                                 rval;
   enum lexer_state                    next_state;
   struct lexer_range                  *range;
   struct lexer_filetoken16            *token16;
   struct lexer_filerange16            *range16;
   struct lexer_rangearrayenumerator   rover;
   uint16_t                            accumulator;
   unsigned int                        i, n;
   ptrdiff_t                           start;
   ptrdiff_t                           end;

   // run until we hit eof or fatal
   rval = setjmp( p->env);
   if( rval)
   {
      lexer_done( p);
      return( rval - 2);
   }

   // we parse "foo" // x\n like this:
   //          0123456789abc
   // unknown -> string
   // 0-0 (ignored) (as its empty)
   // string -> unknown
   // 0-4
   // unknown -> eol_comment
   // 5-6
   // eol_comment -> unknown
   // 6-9
   //

   next_state   = unknown;
   accumulator = 0;

   for(;;)
   {
      p->token.state = next_state;

      _lexer_token_start( &p->token, p->s_curr);
      assert( p->token.state >= unknown && p->token.state <= fatal);
      next_state     = (*p->functions[ p->token.state])( p);
      if( ! _lexer_token_end( &p->token, p->s_curr))
         continue;

      token16               = lexer_file16_allocate_token( file);
      token16->opcode       = p->token.opcode;
      token16->ranges.start = accumulator;

      rover = lexer_rangearray_enumerate( &p->token.ranges);
      while ((range = _lexer_rangearrayenumerator_next( &rover)))
      {
         range16 = lexer_file16_allocate_range( file);

         start = range->start - p->file_start;
         end   = range->end   - p->file_start;
         assert( start <= 0x10000);
         assert( end <= 0x10000);

         range16->start = (uint16_t) start;
         range16->end   = (uint16_t) end;

         accumulator++;
      }
      lexer_rangearrayenumerator_done( &rover);

      token16->ranges.end = accumulator;
   }
}
