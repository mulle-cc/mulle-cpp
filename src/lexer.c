#include "lexer.h"

#include "lexer-filecomposer.h"
#include "lexer-file.h"

#include "mulle-bitoperations.h"
#include "lexer-private.h"
#include "mulle-c-escapes.h"
#define XXH_STATIC_LINKING_ONLY
#include <xxhash/xxhash.h>


//
// p has parsed `c` and is now past it already
//
static inline void   lexer_cr_lf_slow( struct lexer *p, int c)
{
   assert( p->s_curr[ -1] == c);

   switch( c)
   {
   case '\r' :
      if( lexer_peek_slow( p) == '\n')
         ++p->s_curr;

   case '\n' :
      p->token.line++;
      break;
   }
}


#pragma mark - slow grabber support

//
// 0: is valid continuation ( has parsed lf)
// 1: is not valid, nothing changed. we are still at '\\'
//
enum parse_continuation_result
{
   did_parse_continuation = 0,
   just_a_backslash = 1
};


static enum parse_continuation_result
   parse_continuation_slow( struct lexer *p)
{
   uint8_t   *s;
   int       c;
   uint8_t   *s1;
   uint8_t   *s2;

   s1 = &p->s_curr[ -1];
   // first check that it is a valid continuation, as we expect
   assert( *s1 == '\\');

   for( s = p->s_curr + 1; s < p->file_end;)
   {
      c = *s++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         p->s_curr = s;
         lexer_cr_lf_slow( p, c);
         _lexer_token_split( &p->token, s1, p->s_curr);
         return( did_parse_continuation);

      case '\v' :
      case '\t' :
      case '\0' :
      case ' '  :
         // ignore space, but could warn
         continue;
      }
      // not a continuation, so dial back to before
      p->s_curr = &s1[ 1];
      return( just_a_backslash);
   }

   // reached EOF after \\ which is ok
   p->s_curr = s;
   return( did_parse_continuation);
}


#pragma mark - fast grabbers

static enum lexer_state   grab_eol_comment( struct lexer *p)
{
   uintptr_t      v;
   uintptr_t      r;
   uint8_t        *s;
   uint8_t        c;
   unsigned int   i;
   uint8_t        *sentinel;

   assert( p->s_curr[ 0] == '/');
   assert( p->s_curr[ 1] == '/');

   p->s_curr += 2;
   sentinel   = mulle_uintptr_next_aligned_pointer( p->s_curr);
   if( sentinel > p->file_end)
      sentinel = p->file_end;

   for(;;)
   {
slow:
      while( p->s_curr < sentinel)
      {
         c = *p->s_curr++;
         switch( c)
         {
         case '\r' :
         case '\n' :
            lexer_cr_lf_slow( p, c);
            return( unknown);
         }
      }

      if( p->s_curr == p->file_end)
         return( eof);

      lexer_go_fast( p, p->s_curr);
      for( ; p->f_curr < p->f_sentinel; p->f_curr++)
      {
         r = _mulle_uintptr_contains_ascii_lt( *p->f_curr, '\r' + 1);
         if( ! r)
            continue;

         i          = mulle_uintptr_firstnozeroindex_shift( r);
         p->s_curr  = &((uint8_t *) p->f_curr)[ i];

         // ensure we go slow first and don't skip sentinel
         sentinel   = mulle_uintptr_next_aligned_pointer( p->s_curr + 1);
         if( sentinel > p->file_end)
            sentinel = p->file_end;
         goto slow;
      }

      // parse left over stuff
      p->s_curr = (uint8_t *) p->f_curr;
      sentinel  = p->file_end;
   }
}


static enum lexer_state   grab_multiline_comment( struct lexer *p)
{
   uintptr_t      v;
   uintptr_t      r;
   uint8_t        *s;
   uint8_t        c;
   unsigned int   i;
   uint8_t        *sentinel;

   assert( p->s_curr[ 0] == '/');
   assert( p->s_curr[ 1] == '*');

   p->s_curr += 2;
   sentinel   = mulle_uintptr_next_aligned_pointer( p->s_curr);
   if( sentinel > p->file_end)
      sentinel = p->file_end;

   for(;;)
   {
slow:
      while( p->s_curr < sentinel)
      {
         c = *p->s_curr++;
         switch( c)
         {
         case '\r' :
         case '\n' :
            lexer_cr_lf_slow( p, c);
            break;

         case '*' :
            if( p->s_curr < sentinel && *p->s_curr == '/')
            {
               ++p->s_curr;
               return( unknown);
            }
         }
      }

      if( p->s_curr == p->file_end)
      {
         // comment went out of scope!
         return( fatal);
      }

      lexer_go_fast( p, p->s_curr);
      for( ; p->f_curr < p->f_sentinel; p->f_curr++)
      {
         r  = _mulle_uintptr_contains_ascii_lt( *p->f_curr, '*' + 1);
//         r |= _mulle_uintptr_contains_uint8_eq( *p->f_curr, '*');
         if( ! r)
            continue;

         // could compare r1/r2 but its tricky
         i = mulle_uintptr_firstnozeroindex_shift( r);
         p->s_curr  = &((uint8_t *) p->f_curr)[ i];

         // ensure we go slow first and don't skip sentinel
         sentinel   = mulle_uintptr_next_aligned_pointer( p->s_curr + 1);
         if( sentinel > p->file_end)
            sentinel = p->file_end;
         goto slow;
      }

      // parse left over stuff
      p->s_curr = (uint8_t *) p->f_curr;
      sentinel  = p->file_end;
   }
}



#pragma mark - slow grabbers

#if 0 // keep around to gage slow/fast difference
static enum lexer_state   grab_multiline_comment_slow( struct lexer *p)
{
   int   c;

   assert( p->s_curr[ 0] == '/');
   assert( p->s_curr[ 1] == '*');

   p->s_curr += 2;
   while( p->s_curr < p->file_end)
   {
      c = *p->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         lexer_cr_lf_slow( p, c);
         break;

      case '*' :
         c = lexer_peek_slow( p);
         if( c == '/')
         {
            ++p->s_curr;
            return( unknown);
         }
      }
   }
   // if we reach here, the comment wasn't closed
   return( eof);
}
#endif


static enum lexer_state   grab_characters_slow( struct lexer *p)
{
   int   c;
   int   d;

   assert( p->s_curr[ 0] == '\'');
   p->s_curr += 1;

   while( p->s_curr < p->file_end)
   {
      c = *p->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         lexer_cr_lf_slow( p, c);
         goto unexpected_nl;

      case '\\' :
         d = lexer_peek_slow( p);
         if( mulle_get_escape_character_type( d) != escape_invalid)
         {
            // skip escaped char
            ++p->s_curr;
            break;
         }

         if( parse_continuation_slow( p) == just_a_backslash)
            goto missing_closing_quote;
         break;

      case '\'' :
         return( unknown);
      }
   }
   return( eof);

missing_closing_quote:

   // if we reach here, the comment wasn't closed
unexpected_nl:

unexpected_eof:
   return( fatal);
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
static enum lexer_state   grab_string_slow( struct lexer *p)
{
   int   c;
   int   d;

   assert( p->s_curr[ 0] == '"');
   p->s_curr += 1;

   while( p->s_curr < p->file_end)
   {
      c = *p->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         lexer_cr_lf_slow( p, c);
         goto unexpected_nl;

      case '\\' :
         d = lexer_peek_slow( p);
         if( mulle_get_escape_character_type( d) != escape_invalid)
         {
            // skip escaped char
            ++p->s_curr;
            break;
         }

         if( parse_continuation_slow( p) == just_a_backslash)
            goto missing_closing_quote;
         break;

      case '"' :
         return( unknown);
      }
   }
   return( eof);

missing_closing_quote:
   // if we reach here, the comment wasn't closed
unexpected_nl:
unexpected_eof:
   return( fatal);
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
static enum lexer_state   grab_identifier_slow( struct lexer *p)
{
   int   c;
   int   d;

   assert( p->s_curr[ 0] == '_' || p->s_curr[ 0] == '$' ||
           (p->s_curr[ 0] >= 'a' && p->s_curr[ 0] <= 'z') ||
           (p->s_curr[ 0] >= 'A' && p->s_curr[ 0] <= 'Z'));

   while( p->s_curr < p->file_end)
   {
      c = *p->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
      case ' '  :
      case '\t' :
      case '\v' :
         --p->s_curr;
         return( unknown);

      case '\\' :
         if( parse_continuation_slow( p) == just_a_backslash)
         {
            --p->s_curr;
            return( unknown);
         }
         continue;

      default :
         if( c >= '0' || c <= '9')
            continue;
         if( c >= 'a' || c <= 'z')
            continue;
         if( c >= 'A' || c <= 'Z')
            continue;
         if( c >= '_' || c <= '$')
            continue;

         --p->s_curr;
         return( unknown);
      }
   }
   return( eof);

missing_closing_quote:
   // if we reach here, the comment wasn't closed
unexpected_nl:
unexpected_eof:
   return( fatal);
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
static enum lexer_state   grab_number_slow( struct lexer *p)
{
   int   c;
   int   d;

   assert( p->s_curr[ 0] == '.' || (p->s_curr[ 0]  >= '0' && p->s_curr[ 0] <= '9'));

   while( p->s_curr < p->file_end)
   {
      c = *p->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         lexer_cr_lf_slow( p, c);
         return( unknown);

      case 'e' :
      case 'E' :
      case 'p' :
      case 'P' :
         d = lexer_peek_slow( p);
         if( d == '-' || d == '+')
            ++p->s_curr;
         break;

      case '.' :
      case '_' :  // ????
         break;

      case '\\' :
         if( parse_continuation_slow( p) == just_a_backslash)
            return( unknown);
         continue;

      default :
         if( c >= '0' || c <= '9')
            break;
         if( c >= 'a' || c <= 'z')
            break;
         if( c >= 'A' || c <= 'Z')
            break;
         return( unknown);
      }
   }
   return( eof);

missing_closing_quote:
   // if we reach here, the comment wasn't closed
unexpected_nl:
unexpected_eof:
   return( fatal);
}



static enum lexer_state   grab_whitespace_slow( struct lexer *p)
{
   int   c;

   while( p->s_curr < p->file_end)
   {
      c = *p->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         lexer_cr_lf_slow( p, c);

      case ' '  :
      case '\t' :
      case '\v' :
         continue;

      case '\\' :
         if( parse_continuation_slow( p) == did_parse_continuation)
            continue;
         return( unknown);
      }
      return( unknown);
   }
   return( eof);
}


#pragma mark - always slow grabbers

//
// this will likely blow up to do more
// like #include handling and so on
//
static enum lexer_state   grab_unknown( struct lexer *p)
{
   int      c;
   int      d;
   uint8_t  *preceeding;

   while( p->s_curr < p->file_end)
   {
      c = *p->s_curr++;
      switch( c)
      {
      case ' '  :
      case '\t' :
      case '\v' :
      case '\r' :
      case '\n' :
         --p->s_curr;
         return( whitespace);

      case '/' :  // and for /*   /=
         d = lexer_peek_slow( p);
         if( d == '=')
         {
            p->token.opcode = lexer_slash_eq;
            ++p->s_curr;
            return( unknown);
         }

         if( d == '/')
         {
            --p->s_curr;
            return( eol_comment);
         }

         if( d == '*')
         {
            --p->s_curr;
            return( multiline_comment);
         }
         break;

      case '.'  :
         c = lexer_peek_slow( p);
         if( c < '0' || c > '9')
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
         --p->s_curr;
         return( number);

      case '\'' :
         --p->s_curr;
         return( characters);

      case '\"' :
         --p->s_curr;
         return( string);

      case '\\'  :
         if( parse_continuation_slow( p) == did_parse_continuation)  // useless but so what
            continue;

      case '-' :  // and for --, -=, ->
         d = lexer_peek_slow( p);
         if( d == c || d == '=' || d == '>')
         {
            p->token.opcode = (c << 8) | d;
            ++p->s_curr;
            return( unknown);
         }
         break;

      // combine various operator tokens together
      case '+' :  // and for ++, +=
      case '&' :  // and for &&, &=
      case '|' :  // and for ||, |=
         d = lexer_peek_slow( p);
         if( d == c || d == '=')
         {
            p->token.opcode = (c << 8) | d;
            ++p->s_curr;
            return( unknown);
         }
         break;

      case '*' :  // and for     *=
      case '%' :  // and for     %=
      case '^' :  // and for     ^=
      case '!' :  // and for     !=
      case '=' :  // and for     ==
         d = lexer_peek_slow( p);
         if( d == '=')
         {
            p->token.opcode = (c << 8) | d;
            ++p->s_curr;
            return( unknown);
         }
         break;

      case '<' :  // and for >=, >>, >>=
      case '>' :  // and for <=, <<, <<=
         d = lexer_peek_slow( p);
         if( d == '=')
         {
            p->token.opcode = (c << 8) | d;
            ++p->s_curr;
            return( unknown);
         }

         if( d == c)
         {
            ++p->s_curr;
            d = lexer_peek_slow( p);
            if( d == '=')
            {
               p->token.opcode = (c << 16) | (c << 8) | d;
               ++p->s_curr;
               return( unknown);
            }
         }
         break;

      case '#' :  // and for ##
         d = lexer_peek_slow( p);
         if( d == c)
         {
            p->token.opcode = lexer_hash_hash;
            ++p->s_curr;
            return( unknown);
         }

         preceeding = &p->s_curr[ -2];
         if( preceeding < p->file_start || *preceeding == '\r' || *preceeding == '\n')
         {
            /* special line for cpp */
            p->token.opcode = c;
            return( cpp);
         }
         break;

      default :
         if( (c >= 'a' && c <= 'z') ||
             (c >= 'A' && c <= 'Z') ||
             (c >= '_' && c <= '$'))
         {
            --p->s_curr;
            return( identifier);
         }

         // promote "junk" to 256+ so we have room for state values

         if( c < 0x20)
            c += 0x100;
      }

      //
      // its a random token single byte token or a single operator
      //
      p->token.opcode = c;
      return( unknown);
   }
   return( eof);
}


MULLE_C_NO_RETURN
static enum lexer_state   reached_eof( struct lexer *p)
{
   longjmp( p->env, 2); // -> 0
}


MULLE_C_NO_RETURN
static enum lexer_state   reached_fatal( struct lexer *p)
{
   longjmp( p->env, 1); // -> -1
}


#pragma mark - loop


// alternative ideas:
// 1) Create a fast "grab line" parser returning a range
//    it would just need to look for '\r' '\n'. Then operate on this, which
//    simplifies the scanning code. Read data should be in cache.
//
// 2)
//    Always scan "fast" but use masks to snip of non-required parts
//     -> (*p & mask) >> shift
//
int   lexer_loop( struct lexer *p)
{
   int                 rval;
   enum lexer_state   next_state;

   // run until we hit eof or fatal
   rval = setjmp( p->env);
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
      p->token.state = next_state;
      _lexer_token_start( &p->token, p->s_curr);
      assert( p->token.state >= unknown && p->token.state <= fatal);
      next_state = (*p->functions[ p->token.state])( p);
      if( _lexer_token_end( &p->token, p->s_curr))
         lexer_call_output( p);
   }
}


#pragma mark - setup
/*
 *
 */
void   lexer_init( struct lexer *p, mulle_utf8_t *s, uintptr_t length)
{
   _lexer_token_init( &p->token, NULL);

   p->file_start = s;
   p->file_end   = &((mulle_utf8_t *) s)[ length];
   p->f_sentinel = (uintptr_t *) ((uintptr_t) p->file_end & ~(alignof( uintptr_t) - 1));
   p->s_curr     = s;

   if( length)
      p->token.line = 1;

   p->functions[ unknown]           = grab_unknown;
   p->functions[ multiline_comment] = grab_multiline_comment;
   p->functions[ eol_comment]       = grab_eol_comment;
   p->functions[ identifier]        = grab_identifier_slow;
   p->functions[ characters]        = grab_characters_slow;
   p->functions[ string]            = grab_string_slow;
   p->functions[ number]            = grab_number_slow;
   p->functions[ whitespace]        = grab_whitespace_slow;
   p->functions[ cpp]               = grab_unknown;
   p->functions[ eof]               = reached_eof;
   p->functions[ fatal]             = reached_fatal;
}

void   lexer_done( struct lexer *p)
{
   _lexer_token_done( &p->token);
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
   struct lexer_filecomposer  composer;
   ptrdiff_t                  source_size;
   struct lexer_fileheader    header;
   int                        type;
   int                        rval;

   source_size = l->file_end - l->file_start;
   type = 32;
   if( source_size < 0x10000)
      type = 16;
   else
      if( source_size >= 0x100000000L)
         type = 64;

   _lexer_filecomposer_init( &composer, source_size / 4, type, NULL);
   _lexer_fileheader_init( &header, source_size, type, &composer);

   rval = lexer_filecomposer_loop( &composer, l);
   if( ! rval)
      rval = lexer_filecomposer_write( &composer, &header, filename);

   lexer_fileheader_done( &header);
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
   rval = setjmp( l->env);
   if( rval)
      return( rval - 2);

   return( lexer_file_readloop( file, l));
}