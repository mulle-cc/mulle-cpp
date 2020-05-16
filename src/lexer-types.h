#ifndef lexer_types_h__
#define lexer_types_h__

#include <stdint.h>


// PLAN: Parse a complete file into a `lexer_file` the lexer file
//       contains: NSData to the file contents
//                 tokens for the

//   0 - 31   : lexer state
// 32  - 127  : ASCII/UTF8 >= 32 && ASCII <= 127
// 128 - 255  : UTF8 (pedantic) >= 128 && ASCII <= 255
// 256 - 288  : ASCII < 32
// 288 - 511  : extended opcode
//
// a parser opcode is either one of lexer_state (<= 32)
// any character < 32 is encoded as +256
// a stray ' ' can not happen
// Certain multichar operators are parsed by convenience into
// the following enums and encoded > 288, if there is no single
// ASCII representation character. It all fits into 16 bit
//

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
   cpp,           // Means a '#'' identified as being on a line start
   eof,
   fatal
};

typedef uint16_t   lexer_state_t;


enum lexer_extended_opcode
{
   lexer_ampersand_ampersand = 288,
   lexer_ampersand_eq,
   lexer_bar_bar,
   lexer_bar_eq,
   lexer_circonflex_eq,
   lexer_eq_eq,
   lexer_gt_eq,
   lexer_gt_gt,
   lexer_gt_gt_eq,
   lexer_hash_hash,
   lexer_lt_eq,
   lexer_lt_lt,
   lexer_lt_lt_eq,
   lexer_minus_eq,
   lexer_minus_gt,
   lexer_minus_minus,
   lexer_exclamation_eq,
   lexer_percent_eq,
   lexer_plus_eq,
   lexer_plus_plus,
   lexer_slash_eq,
   lexer_star_eq
};

typedef uint16_t   lexer_opcode_t;

#define n_lexer_states  (fatal + 1)

char  *lexer_state_c_string_description( enum lexer_state state);

#endif
