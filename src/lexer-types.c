#include "lexer-types.h"


char  *lexer_state_c_string_description( enum lexer_state state)
{
   switch( state)
   {
   case unknown           : return( "UNKNOWN");
   case multiline_comment : return( "C_COMMENT");
   case identifier        : return( "IDENTIFIER");
   case eol_comment       : return( "CPP_COMMENT");
   case string            : return( "STRING");
   case characters        : return( "CHARACTERS");
   case number            : return( "NUMBER");
   case whitespace        : return( "WHITESPACE");
   case cpp               : return( "PREPROCESS");
   case eof               : return( "EOF");
   case fatal             : return( "FATAL");
   }
   return( "???");
}
