#import "MulleCppFile.h"

#include "lexer-range.h"

#include "mulle-bitoperations.h"
#include <setjmp.h>


// should rename this to lexer


//
// a parser opcode is either one of lexer_state (<= 32)
// any character < 32 is encoded as +256
// a stray ' ' can not happen
// Certain multichar operators are parsed by convenience into
// the following enums and encoded > 512, if there is no single
// ASCII representation character
//

enum lexer_extended_opcode
{
   lexer_ampersand_ampersand = ('&' << 8)  | '&',
   lexer_ampersand_eq        = ('&' << 8)  | '=',
   lexer_bar_bar             = ('|' << 8)  | '|',
   lexer_bar_eq              = ('|' << 8)  | '=',
   lexer_circonflex_eq       = ('^' << 8)  | '=',
   lexer_eq_eq               = ('=' << 8)  | '=',
   lexer_gt_eq               = ('>' << 8)  | '=',
   lexer_gt_gt               = ('>' << 8)  | '>',
   lexer_gt_gt_eq            = ('>' << 16) | ('>' << 8) | '=',
   lexer_hash_hash           = ('#' << 8)  | '#',
   lexer_lt_eq               = ('<' << 8)  | '=',
   lexer_lt_lt               = ('<' << 8)  | '<',
   lexer_lt_lt_eq            = ('<' << 16) | ('<' << 8) | '=',
   lexer_minus_eq            = ('-' << 8)  | '=',
   lexer_minus_gt            = ('-' << 8)  | '>',
   lexer_minus_minus         = ('-' << 8)  | '-',
   lexer_exclamation_eq      = ('!' << 8)  | '=',
   lexer_percent_eq          = ('%' << 8)  | '=',
   lexer_plus_eq             = ('+' << 8)  | '=',
   lexer_plus_plus           = ('+' << 8)  | '+',
   lexer_slash_eq            = ('/' << 8)  | '=',
   lexer_star_eq             = ('*' << 8)  | '='
};

typedef unsigned int   lexer_opcode_t;


enum lexer_state
{
   unknown = 0,

   multiline_comment,
   eol_comment,
   identifier,
   characters,
   string,
   number,
   whitespace,
   cpp,           // # identified as being on a line start
   eof,
   fatal
};

#define n_lexer_states  (fatal + 1)

//
// The currently parsed token, together with opcode this is what you
// want to inspect on callback
//
struct lexer_token
{
   struct lexer_rangearray  ranges;
   union
   {
      enum lexer_state      state;
      lexer_opcode_t        opcode;
   };
   uintptr_t                line;

   // the complete buffer from start to end
   uint8_t                  *file_start;
   uint8_t                  *file_end;

   // get out of the parser so
   jmp_buf                  env;
};


static inline void   lexer_token_init( struct lexer_token *t,
                                       struct mulle_allocator *allocator,
                                       uint8_t *s,
                                       uintptr_t length)
{
   lexer_rangearray_init( &t->ranges, 256, allocator);

   t->line       = 1;
   t->state      = unknown;
   t->file_start = s;
   t->file_end   = &t->file_start[ length];
}


static inline void   lexer_token_done( struct lexer_token *t)
{
   lexer_rangearray_done( &t->ranges);
}


static inline void   lexer_token_start( struct lexer_token *t,
                                         void *s)
{
   struct lexer_range   *range;

   lexer_rangearray_reset( &t->ranges);
   range        = lexer_rangearray_reserve( &t->ranges);
   range->start = s;
}


// used for continuation lines
static inline void   lexer_token_split( struct lexer_token *t,
                                        void *s1,
                                        void *s2)
{
   struct lexer_range   *range;

   assert( s1 < s2);

   range = lexer_rangearray_get_last( &t->ranges);

   //
   // If the first range would be empty, then reuse it ?
   // This would probably suck for reconstitution of original source though
   //
   assert( range->start < (uint8_t *) s1);
   range->end   = s1;

   range        = lexer_rangearray_reserve( &t->ranges);
   range->start = s2;
}


static inline uintptr_t   lexer_token_end( struct lexer_token *t,
                                           void *s)
{
   struct lexer_range   *range;

   range = lexer_rangearray_get_last( &t->ranges);
   if( (uint8_t *) s > range->start)
   {
      range->end = s;
      return( 1);
   }

   return( lexer_rangearray_get_count( &t->ranges) > 1);
}


uint64_t   lexer_token_hash( struct lexer_token *);


typedef void   lexer_callback( void *, uint32_t, struct lexer_token *);


struct lexer
{
   // the buffer we are fast parsing
   uintptr_t            *f_curr;
   uintptr_t            *f_sentinel;

   // the buffer we are slow parsing
   uint8_t              *s_curr;
   // uint8_t              *s_sentinel;  // same as token.file_end

   // callback for tokens
   lexer_callback      *output;
   void                *output_self;
   uint32_t            output_sel;

   struct lexer_token  token;

   // more internal parser  state

   enum lexer_state    (*functions[ n_lexer_states])( struct lexer *);
};


void   lexer_init( struct lexer *p, void *s, uintptr_t length);
int    lexer_loop( struct lexer *p);
void   lexer_done( struct lexer *p);


static inline void   lexer_call_output( struct lexer *p)
{
   (*p->output)( p->output_self, p->output_sel, &p->token);
}


static inline void   lexer_set_output( struct lexer *p,
                                       lexer_callback *callback,
                                       void *self,
                                       uint32_t sel)
{
   p->output      = callback;
   p->output_self = self;
   p->output_sel  = sel;
}


@interface MulleCppFile( Parser)

- (int) lexData;

@end
