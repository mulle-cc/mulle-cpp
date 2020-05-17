#ifndef lexer_types_h__
#define lexer_types_h__

#include <stdint.h>

//
//   0 - 15    : lexer state
//  16 - 31    : lexer errors
//  32 - 127   : ASCII/UTF8 > 32 && ASCII <= 127
// 128 - 255   : UTF8 (pedantic) >= 128 && ASCII <= 255
// 256 - 288   : ASCII < 32
// 288 - 32639 : extended opcode
//
// The smallest extended opcode currently is '!=' 0x213D
// The hightest extended opcode is '>>' 0x3E3E
//
// The most significant bit is empty, so that everything can fit into
// 15 bits.
//
// A parser opcode is either one of lexer_state (<= 32)
// any character < 32 is encoded as +256 (as long as its not considered
// whitespace)
//
// Aa stray ' ' can not happen.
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
#define n_lexer_states  (fatal - unknown + 1)

typedef int16_t   lexer_state_t;

static inline int   lexer_state_has_range( enum lexer_state state)
{
   return( state >= multiline_comment && state <= whitespace);
}


enum lexer_error
{
   truncated_characters = 16,     // a '' constant preempted by <EOL> or <EOF>
   truncated_string,              // a "" constant preempted by <EOL> or <EOF>
   truncated_multiline_comment,   // a /**/  comment preempted by <EOF>
   misplaced_continuation,         // a \<EOL><EOF>
   zero_character                 // a \0 character anywhere
};
#define n_lexer_errors  (truncated_multiline_comment -  zero_character + 1)

static inline int   lexer_error_has_range( enum lexer_error error)
{
   return( error >= truncated_characters && error <= truncated_multiline_comment);
}

//
// Certain multichar operators are parsed by convenience into
// the following enums and encoded > 288, if there is no single
// ASCII representation character. It all fits into 16 bit
//
enum lexer_extended_opcode
{
   lexer_ampersand_ampersand = ('&' << 8) | '&',
   lexer_ampersand_eq        = ('&' << 8) | '=',
   lexer_bar_bar             = ('|' << 8) | '|',
   lexer_bar_eq              = ('|' << 8) | '=',
   lexer_circonflex_eq       = ('^' << 8) | '=',
   lexer_eq_eq               = ('=' << 8) | '=',
   lexer_gt_eq               = ('>' << 8) | '=',
   lexer_gt_gt               = ('>' << 8) | '>',
   lexer_gt_gt_eq            = ('>' << 8) | 'E',  // special!!
   lexer_hash_hash           = ('#' << 8) | '#',
   lexer_lt_eq               = ('<' << 8) | '=',
   lexer_lt_lt               = ('<' << 8) | '<',
   lexer_lt_lt_eq            = ('<' << 8) | 'E',  // special!!
   lexer_minus_eq            = ('-' << 8) | '=',
   lexer_minus_gt            = ('-' << 8) | '>',
   lexer_minus_minus         = ('-' << 8) | '-',
   lexer_exclamation_eq      = ('!' << 8) | '=',
   lexer_percent_eq          = ('%' << 8) | '=',
   lexer_plus_eq             = ('+' << 8) | '=',
   lexer_plus_plus           = ('+' << 8) | '+',
   lexer_slash_eq            = ('/' << 8) | '=',
   lexer_star_eq             = ('*' << 8) | '='
};


typedef int16_t   lexer_opcode_t;


static inline int   lexer_opcode_is_singlechar_opcode( lexer_opcode_t  opcode)
{
   return( opcode >= 32 && opcode <= 288);
}


char  *lexer_state_c_string_description( enum lexer_state state);
char  *lexer_error_c_string_description( enum lexer_error error);
char  *lexer_extended_opcode_c_string_description( enum lexer_extended_opcode error);

int   lexer_state_for_c_string( uint8_t *s);
int   lexer_error_for_c_string( uint8_t *s);
int   lexer_extended_opcode_for_c_string( uint8_t *s);

#endif
