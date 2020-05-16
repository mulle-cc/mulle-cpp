#include "lexer-filecomposer.h"

#include "lexer-filetoken.h"
#include "lexer-filerange.h"
#include "lexer-file.h"
#include "lexer.h"

#include "include-private.h"

#include <errno.h>

/*
 *
 */
void  _lexer_filecomposer_init( struct lexer_filecomposer *file,
                                uint64_t source_length,
                                int type,
                                struct mulle_allocator *allocator)
{
   switch( type)
   {
   case 16 : _lexer_filecomposer_init16( file, source_length, allocator); break;
   case 32 : _lexer_filecomposer_init32( file, source_length, allocator); break;
   case 64 : _lexer_filecomposer_init64( file, source_length, allocator); break;
   default : abort();
   }
}

//
// this produces a lexer16_file from the lexer
//
static void   _loop16( struct lexer_filecomposer *composer, struct lexer *l)
{
   int                                 rval;
   enum lexer_state                    next_state;
   struct lexer_range                  *r;
   struct lexer_filetoken16            *token16;
   struct lexer_filerange16            *range16;
   struct lexer_rangearrayenumerator   rover;
   unsigned int                        i, n;
   ptrdiff_t                           start;
   ptrdiff_t                           end;

   next_state   = unknown;

   for(;;)
   {
      l->token.state = next_state;
      if( next_state == eof)
      {
         token16           = _lexer_filecomposer_allocate_token( composer);
         token16->opcode   = l->token.opcode;
         token16->line     = (uint16_t) l->token.line;
         token16->n_ranges = 0;
         return;
      }

      _lexer_token_start( &l->token, l->s_curr, l->line);
      assert( l->token.state >= unknown && l->token.state <= fatal);
      next_state     = (*l->functions[ l->token.state])( l);
      if( ! _lexer_token_end( &l->token, l->s_curr))
         continue;

      token16           = _lexer_filecomposer_allocate_token( composer);
      token16->opcode   = l->token.opcode;
      token16->line     = (uint16_t) l->token.line;
      token16->n_ranges = 0;

      rover = lexer_rangearray_enumerate( &l->token.ranges);
      while( (r = _lexer_rangearrayenumerator_next( &rover)))
      {
         range16 = _lexer_filecomposer_allocate_range( composer);

         start = r->start - l->file_start;
         end   = r->end   - l->file_start;
         assert( start <= 0x10000);
         assert( end <= 0x10000);

         range16->start = (uint16_t) start;
         range16->end   = (uint16_t) end;

         token16->n_ranges++;
      }
      lexer_rangearrayenumerator_done( &rover);
   }
}


//
// this produces a lexer32_file from the lexer
//
static void   _loop32( struct lexer_filecomposer *composer, struct lexer *l)
{
   int                                 rval;
   enum lexer_state                    next_state;
   struct lexer_range                  *r;
   struct lexer_filetoken32            *token32;
   struct lexer_filerange32            *range32;
   struct lexer_rangearrayenumerator   rover;
   unsigned int                        i, n;
   ptrdiff_t                           start;
   ptrdiff_t                           end;

   next_state = unknown;
   for(;;)
   {
      l->token.state = next_state;
      if( next_state == eof)
      {
         token32           = _lexer_filecomposer_allocate_token( composer);
         token32->opcode   = eof;
         token32->line     = (uint32_t) l->token.line;
         token32->n_ranges = 0;
         return;
      }

      _lexer_token_start( &l->token, l->s_curr, l->line);
      assert( l->token.state >= unknown && l->token.state <= fatal);
      next_state     = (*l->functions[ l->token.state])( l);
      if( ! _lexer_token_end( &l->token, l->s_curr))
         continue;

      token32           = _lexer_filecomposer_allocate_token( composer);
      token32->opcode   = l->token.opcode;
      token32->line     = (uint32_t) l->token.line;
      token32->n_ranges = 0;

      rover = lexer_rangearray_enumerate( &l->token.ranges);
      while( (r = _lexer_rangearrayenumerator_next( &rover)))
      {
         range32 = _lexer_filecomposer_allocate_range( composer);

         start = r->start - l->file_start;
         end   = r->end   - l->file_start;

         assert( start <= 0x100000000L);
         assert( end <= 0x100000000L);

         range32->start = (uint32_t) start;
         range32->end   = (uint32_t) end;

         token32->n_ranges++;
      }
      lexer_rangearrayenumerator_done( &rover);
   }
}


//
// this produces a lexer64_file from the lexer
//
static void   _loop64( struct lexer_filecomposer *composer, struct lexer *l)
{
   int                                 rval;
   enum lexer_state                    next_state;
   struct lexer_range                  *r;
   struct lexer_filetoken64            *token64;
   struct lexer_filerange64            *range64;
   struct lexer_rangearrayenumerator   rover;
   unsigned int                        i, n;
   ptrdiff_t                           start;
   ptrdiff_t                           end;

   next_state = unknown;
   for(;;)
   {
      l->token.state = next_state;
      if( next_state == eof)
      {
         token64           = _lexer_filecomposer_allocate_token( composer);
         token64->opcode   = eof;
         token64->line     = (uint64_t) l->token.line;
         token64->n_ranges = 0;
         return;
      }
      _lexer_token_start( &l->token, l->s_curr, l->line);
      assert( l->token.state >= unknown && l->token.state <= fatal);
      next_state     = (*l->functions[ l->token.state])( l);
      if( ! _lexer_token_end( &l->token, l->s_curr))
         continue;

      token64           = _lexer_filecomposer_allocate_token( composer);
      token64->opcode   = l->token.opcode;
      token64->line     = l->token.line;
      token64->n_ranges = 0;

      rover = lexer_rangearray_enumerate( &l->token.ranges);
      while( (r = _lexer_rangearrayenumerator_next( &rover)))
      {
         range64 = _lexer_filecomposer_allocate_range( composer);

         start = r->start - l->file_start;
         end   = r->end   - l->file_start;

         assert( start <= end);

         range64->start = (uint64_t) start;
         range64->end   = (uint64_t) end;

         token64->n_ranges++;
      }
      lexer_rangearrayenumerator_done( &rover);
   }
}


int   lexer_filecomposer_loop( struct lexer_filecomposer *composer, struct lexer *l)
{
   int                 rval;
   enum lexer_state    next_state;
   struct mulle_data   tokens;
   struct mulle_data   ranges;
   ptrdiff_t           source_size;

   if( ! composer || ! l)
   {
      errno = EINVAL;
      return( -1);
   }

   // run until we hit eof or fatal
   rval = setjmp( l->env);
   if( rval)
      return( rval - 2);

   source_size = l->file_end - l->file_start;
   if( source_size < 0x10000)
      _loop16( composer, l);
   else
      if( source_size >= 0x100000000L)
         _loop64( composer, l);
      else
         _loop32( composer, l);

   return( 0);
}


int   lexer_filecomposer_write( struct lexer_filecomposer *composer,
                                char *filename)
{
   FILE     *fp;
   size_t   total;
   size_t   written;
   size_t   length;
   struct lexer_fileheader   header;

   if( ! composer || ! filename || ! filename[ 0])
   {
      errno = EINVAL;
      return( -1);
   }

   fp = fopen( filename, "w");
   if( ! fp)
      return( -1);

   _lexer_fileheader_init( &header, composer);

   length   = sizeof( struct lexer_fileheader);
   total    = length;
   written  = fwrite( &header, 1, length, fp);

   lexer_fileheader_done( &header);

   length   = _mulle_structarray_get_usedsize( &composer->ranges);
   total   += length;
   written += fwrite( _mulle_structarray_get( &composer->ranges, 0), 1, length, fp);

   length   = _mulle_structarray_get_usedsize( &composer->tokens);
   total   += length;
   written += fwrite( _mulle_structarray_get( &composer->tokens, 0), 1, length, fp);


   if( fclose( fp))
      return( -1);

   return( written == total ? 0 : -1);
}
