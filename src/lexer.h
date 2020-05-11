
#ifndef lexer_h__
#define lexer_h__

#include "lexer-token.h"

#include <stdint.h>
#include <setjmp.h>


typedef void   lexer_outputcallback( void *, uint32_t, struct lexer_token *);


struct lexer
{
   // the buffer we are fast parsing
   uintptr_t              *f_curr;
   uintptr_t              *f_sentinel;

   // the buffer we are slow parsing
   uint8_t                *s_curr;
   // uint8_t              *s_sentinel;  // same as file_end

   // the complete buffer from start to end
   uint8_t                *file_start;
   uint8_t                *file_end;

   // callback for tokens
   lexer_outputcallback   *output;
   void                   *output_self;
   uint32_t               output_sel;

   // the token as its being parsed
   struct lexer_token     token;

   // more internal lexer  state

   enum lexer_state       (*functions[ n_lexer_states])( struct lexer *);

   // get out of the lexer so
   jmp_buf                env;
};


void   lexer_init( struct lexer *p, void *s, uintptr_t length);
int    lexer_loop( struct lexer *p);
void   lexer_done( struct lexer *p);


static inline void   lexer_call_output( struct lexer *p)
{
   (*p->output)( p->output_self, p->output_sel, &p->token);
}


static inline void   lexer_set_output( struct lexer *p,
                                       lexer_outputcallback *callback,
                                       void *self,
                                       uint32_t sel)
{
   p->output      = callback;
   p->output_self = self;
   p->output_sel  = sel;
}

#endif
