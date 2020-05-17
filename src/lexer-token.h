#ifndef lexer_token_h__
#define lexer_token_h__

#include "lexer-types.h"
#include "lexer-range.h"

#include <stdint.h>
#include <setjmp.h>


struct lexer_token
{
   union
   {
      enum lexer_state       state;
      lexer_opcode_t         opcode;
      uintptr_t              spacer;
   };
   uintptr_t                 line;
   struct lexer_rangearray   ranges;
};


static inline void   _lexer_token_init( struct lexer_token *t,
                                        struct mulle_allocator *allocator)
{
   _lexer_rangearray_init( &t->ranges, 256, allocator);

   t->line  = 0;
   t->state = unknown;
}

static inline enum lexer_state   _lexer_token_get_state( struct lexer_token *t)
{
   assert( t->opcode < 32);
   return( t->state);
}


static inline lexer_opcode_t   _lexer_token_get_opcode( struct lexer_token *t)
{
   return( t->opcode);
}


static inline void   _lexer_token_done( struct lexer_token *t)
{
  _lexer_rangearray_done( &t->ranges);
}


static inline struct lexer_range *
   _lexer_token_start( struct lexer_token *t, mulle_utf8_t *s, uintptr_t line)
{
   struct lexer_range   *range;

   _lexer_rangearray_reset( &t->ranges);
   range        = _lexer_rangearray_reserve( &t->ranges);
   range->start = s;
   t->line      = line;
   return( range);
}


// used for continuation lines
static inline struct lexer_range *
   _lexer_token_split( struct lexer_token *t, mulle_utf8_t *s1, mulle_utf8_t *s2)
{
   struct lexer_range   *range;

   range = _lexer_rangearray_get_last( &t->ranges);
   if( range->start == s1)
   {
      range->start = s2;
      return( range);
   }

   //
   // If the first range would be empty, then reuse it ?
   // This would probably suck for reconstitution of original source though
   // We allow start == s1 for <EOL>\<EOL>
   //
   assert( range->start < s1);
   range->end   = s1;

   range        = _lexer_rangearray_reserve( &t->ranges);
   range->start = s2;
   return( range);
}


static inline struct lexer_range *
   _lexer_token_end( struct lexer_token *t,  mulle_utf8_t *s)
{
   struct lexer_range   *range;

   range = _lexer_rangearray_get_last( &t->ranges);
   if( s != range->start)
   {
      range->end = s;
      return( range);
   }

   _lexer_rangearray_remove_last( &t->ranges);
   return( lexer_rangearray_get_last( &t->ranges));
}


uint64_t   _lexer_token_hash( struct lexer_token *);

#endif
