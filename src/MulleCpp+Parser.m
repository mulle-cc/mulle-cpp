#import "MulleCpp.h"

#import "import-private.h"

#import "MulleCpp+Parser.h"
#import "MulleCpp+Parser-Private.h"

#include "mulle-c-escapes.h"


@implementation MulleCpp( Parser)


//
// p has parsed `c` and is now past it already
//
static inline void   parse_cr_lf_slow( struct parser *p, int c)
{
   assert( p->s_curr[ -1] == c);

   switch( c)
   {
   case '\r' :
      if( peek_slow( p) == '\n')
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
static int   parse_continuation_slow( struct parser *p)
{
   uint8_t   *s;
   int       c;

   // first check that is is a value continuation
   assert( p->s_curr[ 0] == '\\');

   for( s = p->s_curr + 1; s < p->token.file_end;)
   {
      c = *s++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         p->s_curr = s;
         parse_cr_lf_slow( p, c);
         return( 0);

      case '\v' :
      case '\t' :
      case '\0' :
      case ' '  :
         // ignore space, but could warn
         continue;
      }
      return( 1);
   }

   // reached EOF after \\ which is ok
   p->s_curr = s;
   return( 0);
}


#pragma mark - fast grabbers

static enum parser_state   grab_eol_comment( struct parser *p)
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
   if( sentinel > p->token.file_end)
      sentinel = p->token.file_end;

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
            parse_cr_lf_slow( p, c);
            return( unknown);
         }
      }

      if( p->s_curr == p->token.file_end)
         return( eof);

      parser_go_fast( p, p->s_curr);
      for( ; p->f_curr < p->f_sentinel; p->f_curr++)
      {
         r = _mulle_uintptr_contains_ascii_lt( *p->f_curr, '\r' + 1);
         if( ! r)
            continue;

         i          = mulle_uintptr_firstnozeroindex_shift( r);
         p->s_curr  = &((uint8_t *) p->f_curr)[ i];

         // ensure we go slow first and don't skip sentinel
         sentinel   = mulle_uintptr_next_aligned_pointer( p->s_curr + 1);
         if( sentinel > p->token.file_end)
            sentinel = p->token.file_end;
         goto slow;
      }

      // parse left over stuff
      p->s_curr = (uint8_t *) p->f_curr;
      sentinel  = p->token.file_end;
   }
}


static enum parser_state   grab_multiline_comment( struct parser *p)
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
   if( sentinel > p->token.file_end)
      sentinel = p->token.file_end;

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
            parse_cr_lf_slow( p, c);
            break;

         case '*' :
            if( p->s_curr < sentinel && *p->s_curr == '/')
            {
               ++p->s_curr;
               return( unknown);
            }
         }
      }

      if( p->s_curr == p->token.file_end)
      {
         // comment went out of scope!
         return( fatal);
      }

      parser_go_fast( p, p->s_curr);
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
         if( sentinel > p->token.file_end)
            sentinel = p->token.file_end;
         goto slow;
      }

      // parse left over stuff
      p->s_curr = (uint8_t *) p->f_curr;
      sentinel  = p->token.file_end;
   }
}



#pragma mark - slow grabbers

#if 0 // keep around to gage slow/fast difference
static enum parser_state   grab_multiline_comment_slow( struct parser *p)
{
   int   c;

   assert( p->s_curr[ 0] == '/');
   assert( p->s_curr[ 1] == '*');

   p->s_curr += 2;
   while( p->s_curr < p->token.file_end)
   {
      c = *p->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         parse_cr_lf_slow( p, c);
         break;

      case '*' :
         c = peek_slow( p);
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


static enum parser_state   grab_characters_slow( struct parser *p)
{
   int   c;
   int   d;

   assert( p->s_curr[ 0] == '\'');
   p->s_curr += 1;

   while( p->s_curr < p->token.file_end)
   {
      c = *p->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         parse_cr_lf_slow( p, c);
         goto unexpected_nl;

      case '\\' :
         d = peek_slow( p);
         switch( d)
         {
         case '\r' :
         case '\n' :
            p->s_curr++;
            parse_cr_lf_slow( p, d);
         case -1   :
            goto missing_closing_quote;
         }
         // skip escaped char
         ++p->s_curr;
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
static enum parser_state   grab_string_slow( struct parser *p)
{
   int   c;
   int   d;

   assert( p->s_curr[ 0] == '"');
   p->s_curr += 1;

   while( p->s_curr < p->token.file_end)
   {
      c = *p->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         parse_cr_lf_slow( p, c);
         goto unexpected_nl;

      case '\\' :
         d = peek_slow( p);
         switch( d)
         {
         case '\r' :
         case '\n' :
            parse_cr_lf_slow( p, c);

         default :
            if( mulle_get_escape_character_type( d) != escape_invalid)
               break;

            if( parse_continuation_slow( p))
            {
               goto missing_closing_quote;
            }
         }
         // skip escaped char
         ++p->s_curr;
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
static enum parser_state   grab_number_slow( struct parser *p)
{
   int   c;
   int   d;

   assert( p->s_curr[ 0] == '.' || (p->s_curr[ 0]  >= '0' && p->s_curr[ 0] <= '9'));

   while( p->s_curr < p->token.file_end)
   {
      c = *p->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         parse_cr_lf_slow( p, c);
         return( unknown);

      case 'e' :
      case 'E' :
      case 'p' :
      case 'P' :
         d = peek_slow( p);
         if( d == '-' || d == '+')
            ++p->s_curr;
         break;

      case '.' :
      case '_' :  // ????
         break;

      case '\\' :
         if( parse_continuation_slow( p))
            d = peek_slow( p);
         switch( d)
         {
         case '\r' :
         case '\n' :
            parse_cr_lf_slow( p, c);
         case -1   :
            // continuation to end of line
            return( unknown);
         }
         // skip escaped char
         if( mulle_get_escape_character_type( d) != escape_invalid)
            ++p->s_curr;
         break;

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


#pragma mark - always slow grabbers

//
// this will likely blow up to do more
// like #include handling and so on
//
static enum parser_state   grab_unknown( struct parser *p)
{
   int   c;

   while( p->s_curr < p->token.file_end)
   {
      c = *p->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         parse_cr_lf_slow( p, c);
         break;

      case '/'  :
         c = peek_slow( p);
         if( c == '/')
         {
            --p->s_curr;
            return( eol_comment);
         }

         if( c == '*')
         {
            --p->s_curr;
            return( multiline_comment);
         }
         break;

      case '.'  :
         c = peek_slow( p);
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
         parse_continuation_slow( p);  // useless but so what
      }
   }
   return( eof);
}


MULLE_C_NO_RETURN
static enum parser_state   reached_eof( struct parser *p)
{
   longjmp( p->token.env, 2); // -> 0
}


MULLE_C_NO_RETURN
static enum parser_state   reached_fatal( struct parser *p)
{
   longjmp( p->token.env, 1); // -> -1
}


#pragma mark - loop


int   parser_loop( struct parser *p)
{
   int                  rval;
   enum parser_state    next_state;

   // run until we hit eof or fatal
   rval = setjmp( p->token.env);
   if( rval)
   {
      parser_done( p);
      return( rval - 2);
   }

   // we parse "foo" // x\n like this:
   //          0123456789abc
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
      parser_token_start( &p->token, p->s_curr);
      next_state     = (*p->functions[ p->token.state])( p);
      if( parser_token_end( &p->token, p->s_curr))
         parser_call_output( p);
   }
}


#pragma mark - setup
/*
 *
 */
void   parser_init( struct parser *p, void *s, uintptr_t length)
{
   parser_token_init( &p->token, NULL, s, length);

   p->f_sentinel = (uintptr_t *) ((uintptr_t) &((uint8_t *) s)[ length] & ~(alignof( uintptr_t) - 1));
   p->s_curr     = s;

   p->functions[ unknown]           = grab_unknown;
   p->functions[ multiline_comment] = grab_multiline_comment;
   p->functions[ eol_comment]       = grab_eol_comment;
   p->functions[ characters]        = grab_characters_slow;
   p->functions[ string]            = grab_string_slow;
   p->functions[ number]            = grab_number_slow;
   p->functions[ eof]               = reached_eof;
   p->functions[ fatal]             = reached_fatal;
}


void   parser_done( struct parser *p)
{
   parser_token_done( &p->token);
}



#pragma mark - ObjC Interface

static void   nop( id self, SEL sel, void *data)
{
}


- (int) parseData:(NSData *) data
{
   struct parser    parser;
   IMP              imp;

   parser_init( &parser, [data bytes], [data length]);

   imp = [_target methodForSelector:_action];
   if( ! imp)
      imp = (IMP) nop;
   parser_set_output( &parser, (parser_callback *) imp, _target, _action);
   return( parser_loop( &parser));
}

@end
