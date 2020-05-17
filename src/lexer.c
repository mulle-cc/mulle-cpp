#include "lexer.h"

#include "lexer-filecomposer.h"
#include "lexer-file.h"

#include "mulle-bitoperations.h"
#include "lexer-private.h"
#include "mulle-c-escapes.h"
#define XXH_STATIC_LINKING_ONLY
#include <xxhash/xxhash.h>


//
// l has parsed `c` and is now past it already
//
static inline void   lexer_cr_lf_slow( struct lexer *l, int c)
{
   assert( l->s_curr[ -1] == c);

   switch( c)
   {
   case '\r' :
      if( lexer_peek_slow( l) == '\n')
         ++l->s_curr;

   case '\n' :
      l->line++;
      break;
   }
}


#pragma mark - slow grabber support

enum parse_continuation_result
{
   did_parse_continuation = 0,   // \<EOL> "
   just_a_backslash = 1,         // \x or \<EOF>
   eof_continuation = 2       // \<EOL><EOF>
};


static enum parse_continuation_result
   parse_continuation_slow( struct lexer *l)
{
   uint8_t   *s;
   int       c;
   uint8_t   *s1;
   uint8_t   *s2;

   s1 = &l->s_curr[ -1];
   // assert that we are after a valid continuation character, as we expect
   assert( *s1 == '\\');

   for( s = l->s_curr; s < l->file_end;)
   {
      c = *s++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         l->s_curr = s;
         lexer_cr_lf_slow( l, c);

         if( l->s_curr == l->file_end)
            return( eof_continuation);

         _lexer_token_split( &l->token, s1, l->s_curr);
         return( did_parse_continuation);

      case '\v' :
      case '\t' :
      case '\0' :
      case ' '  :
         // ignore space, but could warn
         continue;
      }
      // not a continuation, so dial back to before
      l->s_curr = &s1[ 1];
      return( just_a_backslash);
   }

   //
   // reached EOF after \\ which we count as a single '\'
   //
   l->s_curr = s;
   return( just_a_backslash);
}


#pragma mark - fast grabbers

static enum lexer_state   grab_eol_comment( struct lexer *l)
{
   uintptr_t      v;
   uintptr_t      r;
   uint8_t        *s;
   uint8_t        c;
   unsigned int   i;
   uint8_t        *sentinel;

   assert( l->s_curr[ 0] == '/');
   assert( l->s_curr[ 1] == '/');

   l->s_curr += 2;
   sentinel   = l->s_curr;

   for(;;)
   {
slow:
      sentinel   = mulle_uintptr_next_aligned_pointer( sentinel);
      if( sentinel > l->file_end)
         sentinel = l->file_end;
      while( l->s_curr < sentinel)
      {
         c = *l->s_curr++;
         switch( c)
         {
         case '\r' :
         case '\n' :
            lexer_cr_lf_slow( l, c);
            return( unknown);
         }
      }

      if( l->s_curr == l->file_end)
         return( eof);

      lexer_go_fast( l, l->s_curr);

      i = 0;
      for( ; l->f_curr < l->f_sentinel; l->f_curr++)
      {
         r = _mulle_uintptr_contains_ascii_lt( *l->f_curr, '\r' + 1);
         if( r)
         {
            i = mulle_uintptr_firstnozeroindex_shift( r);
            break;
         }
      }

      // parse left over stuff
      l->s_curr  = &((uint8_t *) l->f_curr)[ i];
      sentinel   = l->s_curr + 1;
   }
}


static enum lexer_state   grab_multiline_comment( struct lexer *l)
{
   uintptr_t      v;
   uintptr_t      r;
   uint8_t        *s;
   uint8_t        c;
   unsigned int   i;
   uint8_t        *sentinel;

   assert( l->s_curr[ 0] == '/');
   assert( l->s_curr[ 1] == '*');

   l->s_curr += 2;
   sentinel   = l->s_curr;

   for(;;)
   {
slow:
      sentinel = mulle_uintptr_next_aligned_pointer( sentinel);
      if( sentinel > l->file_end)
         sentinel = l->file_end;

      assert( l->s_curr <= sentinel);

      while( l->s_curr < sentinel)
      {
         c = *l->s_curr++;
         switch( c)
         {
         case '\r' :
         case '\n' :
            lexer_cr_lf_slow( l, c); // this may advance s_curr past sentinel
            sentinel = l->s_curr;
            goto slow;

         case '*' :
            if( l->s_curr < l->file_end && *l->s_curr == '/')
            {
               ++l->s_curr;
               return( unknown);
            }
         }
      }

      if( l->s_curr == l->file_end)
      {
         l->token.opcode = truncated_multiline_comment;
         return( eof);
      }

      lexer_go_fast( l, l->s_curr);
      i = 0;
      for( ; l->f_curr < l->f_sentinel; l->f_curr++)
      {
         // anything <= '*' we slow parse, to find */ and \r \n
         r  = _mulle_uint64_contains_ascii_lt( *l->f_curr, '*' + 1);
         if( r)
         {
            i = mulle_uintptr_firstnozeroindex_shift( r);
            break;
         }
      }

      // Continue parse in slow mode for at least one character.
      // (Except if we are at the end)
      l->s_curr  = &((uint8_t *) l->f_curr)[ i];
      sentinel   = l->s_curr + 1;
   }
}


#pragma mark - slow grabbers

#if 0 // keep around to gage slow/fast difference
static enum lexer_state   grab_multiline_comment_slow( struct lexer *l)
{
   int   c;

   assert( l->s_curr[ 0] == '/');
   assert( l->s_curr[ 1] == '*');

   l->s_curr += 2;
   while( l->s_curr < l->file_end)
   {
      c = *l->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         lexer_cr_lf_slow( l, c);
         break;

      case '*' :
         c = lexer_peek_slow( l);
         if( c == '/')
         {
            ++l->s_curr;
            return( unknown);
         }
      }
   }
   // if we reach here, the comment wasn't closed
   return( eof);
}
#endif


static enum lexer_state   grab_characters_slow( struct lexer *l)
{
   int   c;
   int   d;

   assert( l->s_curr[ 0] == '\'');
   l->s_curr += 1;

   while( l->s_curr < l->file_end)
   {
      c = *l->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         lexer_cr_lf_slow( l, c);
         goto unexpected_nl;

      case '\\' :
         d = lexer_peek_slow( l);
         if( mulle_get_escape_character_type( d) != escape_invalid)
         {
            // skip escaped char
            ++l->s_curr;
            break;
         }

         switch( parse_continuation_slow( l))
         {
         case did_parse_continuation : break;
         default                     : goto missing_closing_quote;
         }
         break;

      case '\'' :
         return( unknown);
      }
   }

   l->token.opcode = truncated_characters;
   return( eof);

missing_closing_quote:
unexpected_nl:
   l->token.opcode = truncated_characters;
   return( unknown);
}


/*
   String literals are string constants, character constants, and header
   file names (the argument of ‘#include’). String constants and character
   constants are straightforward: "…" or '…'. In either case embedded quotes
   should be escaped with a backslash: '\'' is the character constant for ‘'’.
   There is no limit on the length of a character constant, but the value of
   a character constant that contains more than one character is
   implementation-defined. See Implementation Details.
*/
static enum lexer_state   grab_string_slow( struct lexer *l)
{
   int   c;
   int   d;

   assert( l->s_curr[ 0] == '"');
   l->s_curr += 1;

   while( l->s_curr < l->file_end)
   {
      c = *l->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         lexer_cr_lf_slow( l, c);
         goto unexpected_nl;

      case '\\' :
         d = lexer_peek_slow( l);
         if( mulle_get_escape_character_type( d) != escape_invalid)
         {
            // skip escaped char
            ++l->s_curr;
            break;
         }

         switch( parse_continuation_slow( l))
         {
         case did_parse_continuation : break;
         default                     : goto missing_closing_quote;
         }
         break;

      case '"' :
         return( unknown);
      }
   }

   l->token.opcode = truncated_string;
   return( eof);

missing_closing_quote:
unexpected_nl:
   l->token.opcode = truncated_string;
   return( unknown);
}


/*
   An identifier is the same as an identifier in C: any sequence of letters,
   digits, or underscores, which begins with a letter or underscore. Keywords
   of C have no significance to the preprocessor; they are ordinary
   identifiers. You can define a macro whose name is a keyword, for instance.
   The only identifier which can be considered a preprocessing keyword is
   "defined".
   In the 1999 C standard, identifiers may contain letters which are not part
   of the “basic source character set”, at the implementation’s discretion
   (such as accented Latin letters, Greek letters, or Chinese ideograms). This
   may be done with an extended character set, or the ‘\u’ and ‘\U’ escape
   sequences.

   As an extension, GCC treats ‘$’ as a letter. This is for compatibility with
   some systems, such as VMS, where ‘$’ is commonly used in system-defined
   function and object names. ‘$’ is not a letter in strictly conforming mode,
   or if you specify the -$ option
*/
static enum lexer_state   grab_identifier_slow( struct lexer *l)
{
   int   c;
   int   d;

   assert( l->s_curr[ 0] == '_' || l->s_curr[ 0] == '$' ||
           (l->s_curr[ 0] >= 'a' && l->s_curr[ 0] <= 'z') ||
           (l->s_curr[ 0] >= 'A' && l->s_curr[ 0] <= 'Z'));

   while( l->s_curr < l->file_end)
   {
      c = *l->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
      case ' '  :
      case '\t' :
      case '\v' :
         --l->s_curr;
         return( whitespace);

      case '\\' :
         if( parse_continuation_slow( l) == did_parse_continuation)
            continue;
         --l->s_curr;
         return( unknown);

      default :
         if( c >= '0' && c <= '9')
            continue;
         if( c >= 'a' && c <= 'z')
            continue;
         if( c >= 'A' && c <= 'Z')
            continue;
         if( c >= '_' && c <= '$')
            continue;

         --l->s_curr;
         return( unknown);
      }
   }
   return( eof);
}


/*
   A preprocessing number has a rather bizarre definition. The category
   includes all the normal integer and floating point constants one expects
   of C, but also a number of other things one might not initially recognize
   as a number. Formally, preprocessing numbers begin with an optional period,
   a required decimal digit, and then continue with any sequence of letters,
   digits, underscores, periods, and exponents. Exponents are the two-character
   sequences ‘e+’, ‘e-’, ‘E+’, ‘E-’, ‘p+’, ‘p-’, ‘P+’, and ‘P-’. (The
   exponents that begin with ‘p’ or ‘P’ are used for hexadecimal
   floating-point constants.)
*/
static enum lexer_state   grab_number_slow( struct lexer *l)
{
   int   c;
   int   d;

   assert( l->s_curr[ 0] == '.' || (l->s_curr[ 0]  >= '0' && l->s_curr[ 0] <= '9'));

   while( l->s_curr < l->file_end)
   {
      c = *l->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         lexer_cr_lf_slow( l, c);
         --l->s_curr;
         return( unknown);

      case 'e' :
      case 'E' :
      case 'l' :
      case 'p' :
         d = lexer_peek_slow( l);
         if( d == '-' || d == '+')
            ++l->s_curr;
         break;

      case '.' :
      case '_' :  // ????
         break;

      case '\\' :
         if( parse_continuation_slow( l) == did_parse_continuation)
            continue;
         --l->s_curr;
         return( unknown);

      default :
         if( c >= '0' && c <= '9')
            break;
         if( c >= 'a' && c <= 'z')
            break;
         if( c >= 'A' && c <= 'Z')
            break;
         --l->s_curr;
         return( unknown);
      }
   }
   return( eof);
}


static enum lexer_state   grab_whitespace_slow( struct lexer *l)
{
   int   c;

   while( l->s_curr < l->file_end)
   {
      c = *l->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         lexer_cr_lf_slow( l, c);
         continue;

      case ' '  :
      case '\t' :
      case '\v' :
         continue;

      case '\\' :
         if( parse_continuation_slow( l) == did_parse_continuation)
            continue;
      }
      --l->s_curr;
      return( unknown);
   }
   return( eof);
}


#pragma mark - always slow grabbers

//
//
//
static enum lexer_state   grab_unknown( struct lexer *l)
{
   int      c;
   int      d;
   uint8_t  *preceeding;

   while( l->s_curr < l->file_end)
   {
      c = *l->s_curr++;
      switch( c)
      {
      case ' '  :
      case '\t' :
      case '\v' :
      case '\r' :
      case '\n' :
         --l->s_curr;
         return( whitespace);

      case '/' :  // and for /*   /=
         d = lexer_peek_slow( l);
         if( d == '=')
         {
            l->token.opcode = lexer_slash_eq;
            ++l->s_curr;
            return( unknown);
         }

         if( d == '/')
         {
            --l->s_curr;
            return( eol_comment);
         }

         if( d == '*')
         {
            --l->s_curr;
            return( multiline_comment);
         }
         break;

      case '.'  :
         d = lexer_peek_slow( l);
         if( d < '0' || d > '9')
            break;
         // fall thru
      case '0'  :
      case '1'  :
      case '2'  :
      case '3'  :
      case '4'  :
      case '5'  :
      case '6'  :
      case '7'  :
      case '8'  :
      case '9'  :
         --l->s_curr;
         return( number);

      case '\'' :
         --l->s_curr;
         return( characters);

      case '\"' :
         --l->s_curr;
         return( string);

      case '\\'  :
         switch( parse_continuation_slow( l))
         {
         case eof_continuation :
            l->token.opcode = misplaced_continuation;
            return( eof);
         case just_a_backslash :
            break;
         case did_parse_continuation :
            continue;
         }
         break;

      case '-' :  // and for --, -=, ->
         d = lexer_peek_slow( l);
         if( d == c || d == '=' || d == '>')
         {
            l->token.opcode = (c << 8) | d;
            ++l->s_curr;
            return( unknown);
         }
         break;

      // combine various operator tokens together
      case '+' :  // and for ++, +=
      case '&' :  // and for &&, &=
      case '|' :  // and for ||, |=
         d = lexer_peek_slow( l);
         if( d == c || d == '=')
         {
            l->token.opcode = (c << 8) | d;
            ++l->s_curr;
            return( unknown);
         }
         break;

      case '*' :  // and for     *=
      case '%' :  // and for     %=
      case '^' :  // and for     ^=
      case '!' :  // and for     !=
      case '=' :  // and for     ==
         d = lexer_peek_slow( l);
         if( d == '=')
         {
            l->token.opcode = (c << 8) | d;
            ++l->s_curr;
            return( unknown);
         }
         break;

      case '<' :  // and for >=, >>, >>=
      case '>' :  // and for <=, <<, <<=
         d = lexer_peek_slow( l);
         if( d == '=')
         {
            l->token.opcode = (c << 8) | d;
            ++l->s_curr;
            return( unknown);
         }

         if( d == c)
         {
            ++l->s_curr;
            d = lexer_peek_slow( l);
            if( d == '=')
            {
               l->token.opcode = (c == '<')  ? lexer_lt_lt_eq : lexer_gt_gt_eq;
               ++l->s_curr;
               return( unknown);
            }
         }
         break;

      case '#' :  // and for ##
         d = lexer_peek_slow( l);
         if( d == c)
         {
            l->token.opcode = lexer_hash_hash;
            ++l->s_curr;
            return( unknown);
         }

         preceeding = &l->s_curr[ -2];
         if( preceeding < l->file_start || *preceeding == '\r' || *preceeding == '\n')
         {
            /* special line for cpp */
            l->token.opcode = cpp;
            return( unknown);
         }
         break;

      default :
         if( (c >= 'a' && c <= 'z') ||
             (c >= 'A' && c <= 'Z') ||
             (c >= '_' && c <= '$'))
         {
            --l->s_curr;
            return( identifier);
         }

         // promote "junk" to 256+ so we have room for state values

         if( c < 0x20)
         {
            if( c == 0)
               c = zero_character;
            else
               c += 0x100;
         }
      }

      //
      // its a random token single byte token or a single operator
      //
      l->token.opcode = c;
      return( unknown);
   }
   return( eof);
}


MULLE_C_NO_RETURN
static enum lexer_state   reached_eof( struct lexer *l)
{
   _lexer_rangearray_reset( &l->token.ranges);
   l->token.opcode = eof;
   l->token.line   = l->line;
   lexer_call_output( l);

   longjmp( l->env, 2); // -> 0
}


MULLE_C_NO_RETURN
static enum lexer_state   reached_fatal( struct lexer *l)
{
   longjmp( l->env, 1); // -> -1
}


#pragma mark - loop

// alternative ideas:
// 1) Create a fast "grab line" parser returning a range
//    it would just need to look for '\r' '\n'. Then operate on this, which
//    simplifies the scanning code. Read data should be in cache.
//
// 2)
//    Always scan "fast" but use masks to snip of non-required parts
//     -> (*l & mask) >> shift
//
int   lexer_loop( struct lexer *l)
{
   int                 rval;
   enum lexer_state   next_state;

   // run until we hit eof or fatal
   rval = setjmp( l->env);
   if( rval)
      return( rval - 2);

   // we parse:
   //
   // 0123456789abc
   // ----------------
   // "foo" // x\n
   // ---
   // like this:
   //
   // unknown -> string
   // 0-0 (ignored) (as its empty)
   // string -> unknown
   // 0-4
   // unknown -> eol_comment
   // 5-6
   // eol_comment -> unknown
   // 6-9
   //

   next_state = unknown;

   for(;;)
   {
      l->token.state = next_state;
      _lexer_token_start( &l->token, l->s_curr, l->line);
      assert( l->token.state >= unknown && l->token.state <= fatal);
      next_state = (*l->functions[ l->token.state])( l);
      if( _lexer_token_end( &l->token, l->s_curr))
         lexer_call_output( l);
   }
}


#pragma mark - setup
/*
 *
 */
void   lexer_init( struct lexer *l, mulle_utf8_t *s, uintptr_t length)
{
   _lexer_token_init( &l->token, NULL);

   l->file_start = s;
   l->file_end   = &((mulle_utf8_t *) s)[ length];
   l->f_sentinel = (uintptr_t *) ((uintptr_t) l->file_end & ~(alignof( uintptr_t) - 1));
   l->s_curr     = s;

   if( length)
      l->line = 1;

   l->functions[ unknown]           = grab_unknown;
   l->functions[ multiline_comment] = grab_multiline_comment;
   l->functions[ eol_comment]       = grab_eol_comment;
   l->functions[ identifier]        = grab_identifier_slow;
   l->functions[ characters]        = grab_characters_slow;
   l->functions[ string]            = grab_string_slow;
   l->functions[ number]            = grab_number_slow;
   l->functions[ whitespace]        = grab_whitespace_slow;
   l->functions[ cpp]               = grab_unknown;
   l->functions[ eof]               = reached_eof;
   l->functions[ fatal]             = reached_fatal;
}


void   lexer_done( struct lexer *l)
{
   _lexer_token_done( &l->token);
}


#pragma mark - XX3 hash

uint64_t   _lexer_token_hash( struct lexer_token *t)
{
   struct lexer_rangearrayenumerator   rover;
   struct lexer_range                  *range;
   XXH3_state_t                        state;

   XXH3_64bits_reset( &state);
   rover = lexer_rangearray_enumerate( &t->ranges);
   while( (range = _lexer_rangearrayenumerator_next( &rover)))
      XXH3_64bits_update( &state, range->start, range->end - range->start);
   lexer_rangearrayenumerator_done( &rover);
   return( XXH3_64bits_digest( &state));
}


#pragma mark - persistance

int   lexer_write( struct lexer *l, char *filename)
{
   struct lexer_filecomposer   composer;
   ptrdiff_t                   source_size;
   int                         type;
   int                         rval;

   source_size = l->file_end - l->file_start;
   type = 32;
   if( source_size < 0x10000)
      type = 16;
   else
      if( source_size >= 0x100000000L)
         type = 64;

   _lexer_filecomposer_init( &composer, source_size, type, NULL);

   rval = lexer_filecomposer_loop( &composer, l);
   if( ! rval)
      rval = lexer_filecomposer_write( &composer, filename);

   lexer_filecomposer_done( &composer);

   return( rval);
}


int   lexer_read( struct lexer *l, char *filename)
{
   struct lexer_file   *file;
   int                 rval;

   file = read_lexer_file( filename, NULL);
   if( ! file)
      return( -1);

   // run until we hit eof or fatal
   // fatal doesn't happen anymore though.
   rval = setjmp( l->env);
   if( rval)
      return( rval - 2);

   return( lexer_file_readloop( file, l));
}
