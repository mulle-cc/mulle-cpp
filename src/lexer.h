
#ifndef lexer_h__
#define lexer_h__

#include "lexer-token.h"

#include <stdint.h>
#include <setjmp.h>


typedef void   lexer_outputcallback( void *, uint32_t, struct lexer_token *);


struct lexer
{
  // the token as its being parsed (keep first)
   struct lexer_token     token;

   uintptr_t              line;

   // the buffer we are fast parsing
   uintptr_t              *f_curr;
   uintptr_t              *f_sentinel;

   // the buffer we are slow parsing
   mulle_utf8_t           *s_curr;
   // uint8_t              *s_sentinel;  // same as file_end

   // the complete buffer from start to end
   mulle_utf8_t           *file_start;
   mulle_utf8_t           *file_end;

   // callback for tokens
   lexer_outputcallback   *output;
   void                   *output_self;
   uint32_t               output_sel;

   // more internal lexer  state

   enum lexer_state       (*functions[ n_lexer_states])( struct lexer *);

   // get out of the lexer so
   jmp_buf                env;
};


void   lexer_init( struct lexer *l, mulle_utf8_t *s, uintptr_t length);
int    lexer_loop( struct lexer *l);
void   lexer_done( struct lexer *l);


static inline void   lexer_call_output( struct lexer *l)
{
   assert( l->token.state != unknown);
   (*l->output)( l->output_self, l->output_sel, &l->token);
}


static inline void   lexer_set_output( struct lexer *l,
                                       lexer_outputcallback *callback,
                                       void *self,
                                       uint32_t sel)
{
   l->output      = callback;
   l->output_self = self;
   l->output_sel  = sel;
}

int   lexer_read( struct lexer *l, char *filename);
int   lexer_write( struct lexer *l, char *filename);

#endif
