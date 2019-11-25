#import "MulleCpp.h"

#include "parser-range.h"

#include "mulle-bitoperations.h"
#include <setjmp.h>


enum parser_state
{
   unknown = 0,

   multiline_comment,
   eol_comment,
   characters,
   string,
   number,
   eof,
   fatal
};

#define n_parser_states  (fatal + 1)


// the currently parsed token, together with state this is what you
// want to inspect on callback
struct parser_token
{
   struct parser_rangearray  ranges;
   uintptr_t                 line;
   enum parser_state         state;

   // the complete buffer from start to end
   uint8_t                   *file_start;
   uint8_t                   *file_end;

   // get out of the parser so
   jmp_buf                   env;
};


static inline void   parser_token_init( struct parser_token *t,
                                        struct mulle_allocator *allocator,
                                        uint8_t *s,
                                        uintptr_t length)
{
   parser_rangearray_init( &t->ranges, 256, allocator);

   t->line       = 1;
   t->state      = unknown;
   t->file_start = s;
   t->file_end   = &t->file_start[ length];
}


static inline void   parser_token_done( struct parser_token *t)
{
   parser_rangearray_done( &t->ranges);
}


static inline void   parser_token_start( struct parser_token *t,
                                         void *s)
{
   struct parser_range   *range;

   parser_rangearray_reset( &t->ranges);
   range        = parser_rangearray_reserve( &t->ranges);
   range->start = s;
}


// used for continuation lines
static inline void   parser_token_split( struct parser_token *t,
                                         void *s1,
                                         void *s2)
{
   struct parser_range   *range;

   assert( s1 < s2);

   range        = parser_rangearray_get_last( &t->ranges);
   assert( range->start < (uint8_t *) s1);
   range->end   = s1;

   range        = parser_rangearray_reserve( &t->ranges);
   range->start = s2;
}


static inline uintptr_t   parser_token_end( struct parser_token *t,
                                            void *s)
{
   struct parser_range   *range;

   range = parser_rangearray_get_last( &t->ranges);
   if( (uint8_t *) s > range->start)
   {
      range->end = s;
      return( 1);
   }

   return( parser_rangearray_get_count( &t->ranges) > 1);
}


typedef void   parser_callback( void *, uint32_t, struct parser_token *);


struct parser
{
   // the buffer we are fast parsing
   uintptr_t            *f_curr;
   uintptr_t            *f_sentinel;

   // the buffer we are slow parsing
   uint8_t              *s_curr;
   // uint8_t              *s_sentinel;  // same as token.file_end

   // callback for tokens
   parser_callback      *output;
   void                 *output_self;
   uint32_t             output_sel;

   struct parser_token  token;

   // more internal parser  state

   enum parser_state    (*functions[ n_parser_states])( struct parser *);
};


void   parser_init( struct parser *p, void *s, uintptr_t length);
int    parser_loop( struct parser *p);
void   parser_done( struct parser *p);


static inline void   parser_call_output( struct parser *p)
{
   (*p->output)( p->output_self, p->output_sel, &p->token);
}


static inline void   parser_set_output( struct parser *p,
                                        parser_callback *callback,
                                        void *self,
                                        uint32_t sel)
{
   p->output      = callback;
   p->output_self = self;
   p->output_sel  = sel;
}


@interface MulleCpp( Parser)

- (int) parseData:(NSData *) data;

@end
