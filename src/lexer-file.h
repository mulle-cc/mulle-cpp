#ifndef lexer_file_h__
#define lexer_file_h__

#include "include.h"

#include "lexer-filetoken.h"
#include "lexer-filerange.h"
#include "lexer.h"

#include <stdint.h>


//
// The idea is, that we have an inexhaustible array of lexer_range
//
// A token can be composed of multiple ranges. The lexer will allocate ranges
// an inexhaustible array with increasing indexes. So if a token needs 5
// lexer_ranges , and 8 have already been allocated, we can store the
// mulle_range [ 8, 5] in the token. But for those we also would like to
//

struct lexer_fileheader
{
   uint32_t    magic;        // also endianness 'M_lexer_rangearrayenumerator_nextCPP' or 'PPCM'
   uint32_t    version;
   uint32_t    type;         // 16=lexer_token16,lexer_range16, 32=, 64=
   uint32_t    unused;

   uint64_t    range_size;    // memory to allocate
   uint64_t    range_offset;  // seek value from start of file

   uint64_t    tokens_size;   // memory to allocate
   uint64_t    tokens_offset; // seek value from start of file

   // all the n_ranges
   // all the n_tokens
};


/*
 *
 */
struct lexer_file
{
   struct mulle_structarray    ranges;
   struct mulle_structarray    tokens;
};


static inline struct lexer_file *
   lexer_file_create( struct mulle_allocator *allocator)
{
   return( mulle_allocator_malloc( allocator, sizeof( struct lexer_file)));
}


static inline struct mulle_allocator *
   _lexer_file_get_allocator( struct lexer_file *f)
{
   return( _mulle_structarray_get_allocator( &f->tokens));
}


static inline void   *_lexer_file_allocate_token( struct lexer_file *f)
{
   return( _mulle_structarray_reserve( &f->tokens));
}


static inline void   *_lexer_file_allocate_range( struct lexer_file *f)
{
   return( _mulle_structarray_reserve( &f->ranges));
}



static inline void   _lexer_file_size_to_fit( struct lexer_file *f)
{
   _mulle_structarray_size_to_fit( &f->ranges);
   _mulle_structarray_size_to_fit( &f->tokens);
}


static inline void   _lexer_file_done( struct lexer_file *f)
{
   _mulle_structarray_done( &f->ranges);
   _mulle_structarray_done( &f->tokens);
}


static inline void   lexer_file_destroy( struct lexer_file *f)
{
   struct mulle_allocator *allocator;

   if( ! f)
      return;

   allocator = _lexer_file_get_allocator( f);
   _lexer_file_done( f);
   mulle_allocator_free( allocator, f);
}


/*
 *
 */
struct lexer_file16
{
   struct lexer_file   f;
};


static inline void
   _lexer_file16_init( struct lexer_file16 *file,
                       size_t capacity,
                       struct mulle_allocator *allocator)
{
   _mulle_structarray_init( &file->f.ranges,
                            sizeof( struct lexer_filerange16),
                            alignof( struct lexer_filerange16),
                            capacity,
                            allocator);
   _mulle_structarray_init( &file->f.tokens,
                            sizeof( struct lexer_filetoken16),
                            alignof( struct lexer_filetoken16),
                            capacity,
                            allocator);
}


static inline struct lexer_filetoken16 *
   lexer_file16_allocate_token( struct lexer_file16 *file)
{
   return( _lexer_file_allocate_token( &file->f));
}


static inline struct lexer_filerange16 *
   lexer_file16_allocate_range( struct lexer_file16 *file)
{
   return( _lexer_file_allocate_range( &file->f));
}


/*
 *
 */
struct lexer_file32
{
   struct lexer_file   f;
};


static inline void
   _lexer_file32_init( struct lexer_file32 *file,
                       size_t capacity,
                       struct mulle_allocator *allocator)
{
   _mulle_structarray_init( &file->f.ranges,
                            sizeof( struct lexer_filerange32),
                            alignof( struct lexer_filerange32),
                            capacity,
                            allocator);
   _mulle_structarray_init( &file->f.tokens,
                            sizeof( struct lexer_filetoken32),
                            alignof( struct lexer_filetoken32),
                            capacity,
                            allocator);
}


static inline struct lexer_filetoken32 *
   lexer_file32_allocate_token( struct lexer_file32 *file)
{
   return( _lexer_file_allocate_token( &file->f));
}


static inline struct lexer_filerange32 *
   lexer_file32_allocate_range( struct lexer_file32 *file)
{
   return( _lexer_file_allocate_range( &file->f));
}


/*
 *
 */
struct lexer_file64
{
   struct lexer_file   f;
};


static inline void
   _lexer_file64_init( struct lexer_file64 *file,
                       size_t capacity,
                       struct mulle_allocator *allocator)
{
   _mulle_structarray_init( &file->f.ranges,
                            sizeof( struct lexer_filerange64),
                            alignof( struct lexer_filerange64),
                            capacity,
                            allocator);
   _mulle_structarray_init( &file->f.tokens,
                            sizeof( struct lexer_filetoken64),
                            alignof( struct lexer_filetoken64),
                            capacity,
                            allocator);
}


static inline struct lexer_filetoken64 *
   lexer_file64_allocate_token( struct lexer_file64 *file)
{
   return( _lexer_file_allocate_token( &file->f));
}


static inline struct lexer_filerange64 *
   lexer_file64_allocate_range( struct lexer_file64 *file)
{
   return( _lexer_file_allocate_range( &file->f));
}


int   lexer_file16_lexer_loop( struct lexer_file16 *file, struct lexer *p);
int   lexer_file32_lexer_loop( struct lexer_file32 *file, struct lexer *p);
int   lexer_file64_lexer_loop( struct lexer_file64 *file, struct lexer *p);

#endif
