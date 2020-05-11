#ifndef lexer_filetoken_h__
#define lexer_filetoken_h__

#include "include.h"

#include "lexer-types.h"
#include "lexer-filerange.h"

#include <stdint.h>


//
// The currently parsed token, together with opcode this is what you
// want to inspect on callback. This is an experiment to store the
// lexer_fileranges as offsets for file_start. This has the advantage, that
// one save the lexer_fileranges or resume parsing with a changed file_start
//
struct lexer_filetoken64
{
   union
   {
      lexer_opcode_t          opcode;
      uint64_t                spacer;
   };
   uint64_t                   line;
   struct lexer_filerange64   ranges;  // ns_range into
};


struct lexer_filetoken32
{
   union
   {
      lexer_opcode_t          opcode;
      uint32_t                spacer;
   };
   uint32_t                   line;
   struct lexer_filerange32   ranges;  // ns_range into
};


struct lexer_filetoken16
{
   union
   {
      lexer_opcode_t          opcode;
      uint16_t                spacer;
   };

   uint16_t                   line;
   struct lexer_filerange16   ranges;  // ns_range into
};



static inline void
   lexer_filetoken16_set_line( struct lexer_filetoken16 *t, uint64_t line)
{
   t->line = (uint16_t) line;
}

static inline void
   lexer_filetoken32_set_line( struct lexer_filetoken32 *t, uint64_t line)
{
   t->line = (uint32_t) line;
}


static inline void
   lexer_filetoken64_set_line( struct lexer_filetoken64 *t, uint64_t line)
{
   t->line = (uint64_t) line;
}

#endif
