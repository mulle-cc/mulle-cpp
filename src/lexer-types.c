#include "lexer-types.h"

#include <string.h>

//
// All of these functions are only used for dumping and debugging
//
char  *lexer_state_c_string_description( enum lexer_state state)
{
   switch( state)
   {
   case unknown                      : return( "UNKNOWN");
   case multiline_comment            : return( "C_COMMENT");
   case identifier                   : return( "IDENTIFIER");
   case eol_comment                  : return( "CPP_COMMENT");
   case string                       : return( "STRING");
   case characters                   : return( "CHARACTERS");
   case number                       : return( "NUMBER");
   case whitespace                   : return( "WHITESPACE");
   case cpp                          : return( "PREPROCESS");
   case eof                          : return( "EOF");
   case fatal                        : return( "FATAL");
   }
   return( 0);
}


char  *lexer_error_c_string_description( enum lexer_error state)
{
   switch( state)
   {
   case truncated_characters         : return( "TRUNCATED_CHARACTERS");
   case truncated_string             : return( "TRUNCATED_STRING");
   case truncated_multiline_comment  : return( "TRUNCATED_C_COMMENT");
   case misplaced_continuation       : return( "MISPLACED_CONTINUATION");
   case zero_character               : return( "ZERO_CHARACTER");
   }
   return( 0);
}


char  *lexer_extended_opcode_c_string_description( enum lexer_extended_opcode state)
{
   switch( state)
   {
   case lexer_ampersand_ampersand  : return( "&&");
   case lexer_ampersand_eq         : return( "&=");
   case lexer_bar_bar              : return( "||");
   case lexer_bar_eq               : return( "|=");
   case lexer_circonflex_eq        : return( "^=");
   case lexer_eq_eq                : return( "==");
   case lexer_gt_eq                : return( ">=");
   case lexer_gt_gt                : return( ">>");
   case lexer_gt_gt_eq             : return( ">>=");
   case lexer_hash_hash            : return( "##");
   case lexer_lt_eq                : return( "<=");
   case lexer_lt_lt                : return( "<<");
   case lexer_lt_lt_eq             : return( "<<=");
   case lexer_minus_eq             : return( "-=");
   case lexer_minus_gt             : return( "->");
   case lexer_minus_minus          : return( "--");
   case lexer_exclamation_eq       : return( "!=");
   case lexer_percent_eq           : return( "%=");
   case lexer_plus_eq              : return( "+=");
   case lexer_plus_plus            : return( "++");
   case lexer_slash_eq             : return( "/=");
   case lexer_star_eq              : return( "*=");
   }
   return( 0);
}


int   lexer_state_for_c_string( uint8_t *s)
{
   if( ! *s || ! s[1])
      return( -1);

   switch( s[ 1])
   {
   case '_' : return( ! strncmp( (char *) s, "C_COMMENT", 9)    ? multiline_comment : -1);
   case 'A' : return( ! strncmp( (char *) s, "FATAL", 5)        ? fatal : -1);
   case 'D' : return( ! strncmp( (char *) s, "IDENTIFIER", 10)  ? identifier : -1);
   case 'H' :
      switch( s[ 0])
      {
      case 'C' :
         return( ! strncmp( (char *) s, "CHARACTERS", 10)  ? characters : -1);
      case 'W' :
         return( ! strncmp( (char *) s, "WHITESPACE", 10)  ? whitespace : -1);
      }
      break;
   case 'N' : return( ! strncmp( (char *) s, "UNKNOWN", 7)      ? unknown : -1);
   case 'O' : return( ! strncmp( (char *) s, "EOF", 3)          ? eof     : -1);
   case 'R' : return( ! strncmp( (char *) s, "PREPROCESS", 10)  ? cpp     : -1);
   case 'P' : return( ! strncmp( (char *) s, "CPP_COMMENT", 11) ? eol_comment : -1);
   case 'T' : return( ! strncmp( (char *) s, "STRING", 6)       ? string  : -1);
   case 'U' : return( ! strncmp( (char *) s, "NUMBER", 6)       ? number  : -1);
   }
   return( -1);
}


int   lexer_error_for_c_string( uint8_t *s)
{
   if( strlen( (char *) s) < 14)
      return( -1);

   switch( s[ 12])
   {
   case 'N' : return( ! strncmp( (char *) s, "MISPLACED_CONTINUATION", 22)  ? misplaced_continuation : -1);
   case 'A' : return( ! strncmp( (char *) s, "TRUNCATED_CHARACTERS", 20)    ? truncated_characters : -1);
   case 'R' : return( ! strncmp( (char *) s, "TRUNCATED_STRING", 16)        ? truncated_string     : -1);
   case 'C' : return( ! strncmp( (char *) s, "TRUNCATED_C_COMMENT", 19)     ? truncated_multiline_comment : -1);
   case 'E' : return( ! strncmp( (char *) s, "ZERO_CHARACTER", 14)          ? zero_character : -1);
   }
   return( -1);
}


int   lexer_extende_opcode_for_c_string( uint8_t *s)
{
   if( ! *s || ! s[1])
      return( -1);

   switch( *s)
   {
   case '&':
      switch( s[ 1])
      {
      case '&' : return( lexer_ampersand_ampersand);
      case '=' : return( lexer_ampersand_eq);
      }
      break;

   case '|' :
      switch( s[ 1])
      {
      case '&' : return( lexer_bar_bar);
      case '=' : return( lexer_bar_eq);
      }
      break;

   case '^' :
      switch( s[ 1])
      {
      case '=' : return( lexer_circonflex_eq);
      }
      break;

   case '=' :
      switch( s[ 1])
      {
      case '=' : return( lexer_eq_eq);
      }
      break;

   case '>' :
      switch( s[ 1])
      {
      case '>' :
         switch( s[ 2])
         {
            case '=' : return( lexer_gt_gt_eq);
            default  : return( lexer_gt_gt);
         }
         break;

      case '=' : return( lexer_gt_eq);
      }
      break;

   case '#' :
      switch( s[ 1])
      {
      case '#' : return( lexer_hash_hash);
      }
      break;

   case '<' :
      switch( s[ 1])
      {
      case '<' :
         switch( s[ 2])
         {
            case '=' : return( lexer_lt_lt_eq);
            default  : return( lexer_lt_lt);
         }
         case '=' : return( lexer_lt_eq);
      }
      break;

   case '-' :
      switch( s[ 1])
      {
      case '=' : return( lexer_minus_eq);
      case '>' : return( lexer_minus_gt);
      case '-' : return( lexer_minus_minus);
      }
      break;

   case '!' :
      switch( s[ 1])
      {
      case '=' : return( lexer_exclamation_eq);
      }
      break;

   case '%' :
      switch( s[ 1])
      {
      case '=' : return( lexer_percent_eq);
      }
      break;

   case '+' :
      switch( s[ 1])
      {
      case '=' : return( lexer_plus_eq);
      case '+' : return( lexer_plus_plus);
      }
      break;

   case '/' :
      switch( s[ 1])
      {
      case '=' : return( lexer_slash_eq);
      }
      break;

   case '*' :
      switch( s[ 1])
      {
      case '=' : return( lexer_star_eq);
      }
      break;
   }
   return( -1);
}