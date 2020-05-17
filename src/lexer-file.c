#include "lexer-file.h"

#include "lexer-filetoken.h"
#include "lexer-filerange.h"
#include "lexer-filecomposer.h"

#include "include-private.h"

#include <errno.h>
#include <stdio.h>


void   _lexer_fileheader_init( struct lexer_fileheader *header,
                               struct lexer_filecomposer *composer)
{
   assert( composer->type == 16 || composer->type == 32 || composer->type == 64);

   header->magic         = LEXER_FILEHEADER_MAGIC;
   header->version       = LEXER_FILEHEADER_VERSION;
   header->type          = composer->type;
   header->unused        = 0;

   header->file_size     = composer->source_length;

   header->ranges_size   = _mulle_structarray_get_usedsize( &composer->ranges);
   header->ranges_offset = sizeof( struct lexer_fileheader);

   // at least an eof token must be in there
   assert( header->ranges_size);

   header->tokens_size   = _mulle_structarray_get_usedsize( &composer->tokens);
   header->tokens_offset = header->ranges_offset + header->ranges_size;
}


int   _lexer_fileheader_validate( struct lexer_fileheader *header,
                                  uint64_t length)
{
   if( length < sizeof( struct lexer_fileheader))
   {
      errno = ENOEXEC;
      return( -1);
   }

   if( header->magic != LEXER_FILEHEADER_MAGIC)
   {
      errno = ENOEXEC;
      if( header->magic == LEXER_FILEHEADER_MAGIC_WRONGENDIAN)
         errno = EFAULT;
      return( -1);
   }

   if( header->version != LEXER_FILEHEADER_VERSION)
   {
      errno = EPROTO;
      return( -1);
   }
   return( 0);
}

//
// this produces a lexer16_file from the lexer
//
static void   _loop16( struct lexer *l,
                       struct mulle_data *token_data,
                       struct mulle_data *range_data)
{
   struct lexer_filetoken16   *tokens;
   struct lexer_filetoken16   *tokens_sentinel;
   struct lexer_filetoken16   *t;
   struct lexer_filerange16   *ranges;
   struct lexer_filerange16   *ranges_sentinel;
   struct lexer_filerange16   *r;
   struct lexer_filerange16   *token_ranges_sentinel;
   struct lexer_range         *curr;

   tokens          = (struct lexer_filetoken16 *) token_data->bytes;
   tokens_sentinel = (struct lexer_filetoken16 *) &((char *) token_data->bytes)[ token_data->length];

   ranges          = (struct lexer_filerange16 *) range_data->bytes;
   ranges_sentinel = (struct lexer_filerange16 *) &((char *) range_data->bytes)[ range_data->length];

   t = tokens;
   r = ranges;

   while( t < tokens_sentinel)
   {
      token_ranges_sentinel = &r[ t->n_ranges];
      assert( token_ranges_sentinel <=  ranges_sentinel);

      _lexer_rangearray_reset( &l->token.ranges);
      while( r < token_ranges_sentinel)
      {
         curr        = _lexer_rangearray_reserve( &l->token.ranges);
         curr->start = &l->file_start[ r->start];
         curr->end   = &l->file_start[ r->end];

         ++r;
      }

      l->token.opcode = t->opcode;
      l->token.line   = t->line;

      lexer_call_output( l);
      ++t;
   }
}


static void   _loop32( struct lexer *l,
                       struct mulle_data *token_data,
                       struct mulle_data *range_data)
{
   struct lexer_filetoken32   *tokens;
   struct lexer_filetoken32   *tokens_sentinel;
   struct lexer_filetoken32   *t;
   struct lexer_filerange32   *ranges;
   struct lexer_filerange32   *ranges_sentinel;
   struct lexer_filerange32   *r;
   struct lexer_filerange32   *token_ranges_sentinel;
   struct lexer_range         *curr;

   tokens          = (struct lexer_filetoken32 *) token_data->bytes;
   tokens_sentinel = (struct lexer_filetoken32 *) &((char *) token_data->bytes)[ token_data->length];

   ranges          = (struct lexer_filerange32 *) range_data->bytes;
   ranges_sentinel = (struct lexer_filerange32 *) &((char *) range_data->bytes)[ range_data->length];

   t = tokens;
   r = ranges;

   while( t < tokens_sentinel)
   {
      token_ranges_sentinel = &r[ t->n_ranges];
      assert( token_ranges_sentinel <=  ranges_sentinel);

      _lexer_rangearray_reset( &l->token.ranges);
      while( r < token_ranges_sentinel)
      {
         curr        = _lexer_rangearray_reserve( &l->token.ranges);
         curr->start = &l->file_start[ r->start];
         curr->end   = &l->file_start[ r->end];

         ++r;
      }

      l->token.opcode = t->opcode;
      l->token.line   = t->line;

      lexer_call_output( l);
      ++t;
   }
}


static void   _loop64( struct lexer *l,
                       struct mulle_data *token_data,
                       struct mulle_data *range_data)
{
   struct lexer_filetoken64   *tokens;
   struct lexer_filetoken64   *tokens_sentinel;
   struct lexer_filetoken64   *t;
   struct lexer_filerange64   *ranges;
   struct lexer_filerange64   *ranges_sentinel;
   struct lexer_filerange64   *r;
   struct lexer_filerange64   *token_ranges_sentinel;
   struct lexer_range         *curr;

   tokens          = (struct lexer_filetoken64 *) token_data->bytes;
   tokens_sentinel = (struct lexer_filetoken64 *) &((char *) token_data->bytes)[ token_data->length];

   ranges          = (struct lexer_filerange64 *) range_data->bytes;
   ranges_sentinel = (struct lexer_filerange64 *) &((char *) range_data->bytes)[ range_data->length];

   t = tokens;
   r = ranges;

   while( t < tokens_sentinel)
   {
      token_ranges_sentinel = &r[ t->n_ranges];
      assert( token_ranges_sentinel <=  ranges_sentinel);

      _lexer_rangearray_reset( &l->token.ranges);
      while( r < token_ranges_sentinel)
      {
         curr        = _lexer_rangearray_reserve( &l->token.ranges);
         curr->start = &l->file_start[ r->start];
         curr->end   = &l->file_start[ r->end];

         ++r;
      }

      l->token.opcode = t->opcode;
      l->token.line   = t->line;

      lexer_call_output( l);
      ++t;
   }
}


//
// this feeds the lexer with tokens, bypassing the usual parsing
// and then calls the callback
//
int   lexer_file_readloop( struct lexer_file *f, struct lexer *l)
{
   int                 rval;
   enum lexer_state    next_state;
   struct mulle_data   tokens;
   struct mulle_data   ranges;

   if( ! f || ! l)
   {
      errno = EINVAL;
      return( -1);
   }

   // it's assumes that the file is already known to be valid
   // small sanity check here
   if( f->header.file_size)
   {
      if( l->file_end - l->file_start != f->header.file_size)
      {
         errno = EFAULT;
         return( -1);
      }
   }

   ranges.bytes  = &f->data[ f->header.ranges_offset];
   ranges.length = f->header.ranges_size;

   tokens.bytes  = &f->data[ f->header.tokens_offset];
   tokens.length = f->header.tokens_size;

   switch( f->header.type)
   {
   case 16 : _loop16( l, &tokens, &ranges); break;
   case 32 : _loop32( l, &tokens, &ranges); break;
   case 64 : _loop64( l, &tokens, &ranges); break;
   }
   return( 0);
}


// probably only useful for tests
struct lexer_file   *read_lexer_file( char *filename,
                                      struct mulle_allocator *allocator)
{
   struct lexer_file   *file;
   FILE                *fp;
   long                length;
   long                ingested;
   long                remaining;
   int                 rval;
   char                *buf;

   fp = fopen( filename, "r");
   if( ! fp)
      return( NULL);

   if( ! fseek( fp, 0, SEEK_END))
   {
      fclose( fp);
      return( NULL);
   }

   length = ftell( fp);
   fseek( fp, 0, SEEK_SET);

   file      = mulle_allocator_malloc( allocator, length);
   buf       = (char *) file;
   remaining = length;
   for(;;)
   {
      ingested = fread( buf, 1, remaining, fp);
      if( ingested != length)
      {
         if( ferror( fp))
         {
            fclose( fp);
            mulle_allocator_free( allocator, file);
            return( NULL);
         }
      }
      remaining -= ingested;
      buf        = &buf[ ingested];
   }
   fclose( fp);

   if( _lexer_fileheader_validate( &file->header, length))
   {
      mulle_allocator_free( allocator, file);
      return( NULL);
   }

   return( file);
}


static inline void   *pointer_offset( void *p, intptr_t size)
{
   return( &((char *) p)[ size]);
}

#pragma mark - dump support

void   _lexer_fileheader_dump( struct lexer_fileheader *header, FILE *fp)
{
   fprintf( fp, "magic         : %c%c%c%c\n", (header->magic >> 24) & 0xFF,
                                              (header->magic >> 16) & 0xFF,
                                              (header->magic >> 8)  & 0xFF,
                                              (header->magic >> 0)  & 0xFF);
   fprintf( fp, "version       : %u.%u.%u\n", (header->version >> 20),
                                              (header->version >> 8) & 0xFFF,
                                              header->version & 0xFF);
   fprintf( fp, "type          : %d\n", header->type);
   fprintf( fp, "file_size     : %lld\n", (unsigned long long) header->file_size);

   fprintf( fp, "ranges_size   : %lld\n", (unsigned long long) header->ranges_size);
   fprintf( fp, "ranges_offset : 0x%llx\n", (unsigned long long) header->ranges_offset);

   fprintf( fp, "tokens_size   : %lld\n", (unsigned long long) header->tokens_size);
   fprintf( fp, "tokens_offset : 0x%llx\n", (unsigned long long) header->tokens_offset);
}



void   _lexer_file_dump( struct lexer_file *f, FILE *fp)
{
   long long                  i;
   void                       *tokens_start;
   void                       *tokens_end;
   void                       *ranges_start;
   void                       *ranges_end;
   int                        opcode;
   long long                  line;
   long long                  n_ranges;
   struct lexer_filerange16   *range16;
   struct lexer_filerange32   *range32;
   struct lexer_filerange64   *range64;
   struct lexer_filetoken16   *token16;
   struct lexer_filetoken32   *token32;
   struct lexer_filetoken64   *token64;
   char                       *s;

   _lexer_fileheader_dump( &f->header, fp);

   fprintf( fp, "tokens        :\n");

   tokens_start = _lexer_file_get_tokens_start( f);
   tokens_end   = _lexer_file_get_tokens_end( f);
   ranges_start = _lexer_file_get_ranges_start( f);
   ranges_end   = _lexer_file_get_ranges_end( f);

   i = 0;
   while( (char *) tokens_start < (char *) tokens_end)
   {
      fprintf( fp, "% 13lld : ", i++);
      switch( f->header.type)
      {
      case 16 :  token16      = tokens_start;
                 tokens_start = pointer_offset( tokens_start, sizeof( struct lexer_filetoken16));

                 opcode       = token16->opcode;
                 line         = token16->line;
                 n_ranges     = token16->n_ranges;
                 break;

      case 32 :  token32      = tokens_start;
                 tokens_start = pointer_offset( tokens_start, sizeof( struct lexer_filetoken32));
                 opcode       = token32->opcode;
                 line         = token32->line;
                 n_ranges     = token32->n_ranges;
                 break;

      case 64 :  token64      = tokens_start;
                 tokens_start = pointer_offset( tokens_start, sizeof( struct lexer_filetoken64));
                 opcode       = token64->opcode;
                 line         = token64->line;
                 n_ranges     = token64->n_ranges;
                 break;

      default :  fprintf( stderr, "INVALID TYPE\n"); return;
      }

      s = lexer_state_c_string_description( (int) opcode);
      if( ! s)
         s = lexer_error_c_string_description( (int) opcode);
      if( s)
         fprintf( fp, "line=%lld opcode=%s", (long long) line, s);
      else
         fprintf( fp, "line=%lld opcode=%ld", (long long) line, (long) opcode);

      if( n_ranges)
      {
         fprintf( fp, " ranges=[");
         do
         {
            switch( f->header.type)
            {
            case 16 : range16      = ranges_start;
                      ranges_start = pointer_offset( ranges_start, sizeof( struct lexer_filerange16));
                      fprintf( fp, "%x-%x", range16->start,  range16->end);
                      break;

            case 32 : range32      = ranges_start;
                      ranges_start = pointer_offset( ranges_start, sizeof( struct lexer_filerange32));
                      fprintf( fp, "%lx-%lx", (unsigned long) range32->start, (unsigned long) range32->end);
                      break;

            case 64 : range64      = ranges_start;
                      ranges_start = pointer_offset( ranges_start, sizeof( struct lexer_filerange64));
                      fprintf( fp, "%llx-%llx", (unsigned long long) range64->start, (unsigned long long) range64->end);
                      break;
            }

            if( --n_ranges)
               fprintf( fp, ", ");

         }
         while( n_ranges);
         fprintf( fp, "]");
      }
      fprintf( fp, "\n");
   }
}
