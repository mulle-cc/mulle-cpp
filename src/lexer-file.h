#ifndef lexer_file_h__
#define lexer_file_h__

#include "include.h"

#include "lexer-filetoken.h"
#include "lexer-filerange.h"
#include "lexer.h"

#include <stdint.h>
#include <stdio.h>

struct lexer;
struct lexer_filecomposer;

//
// The lexer_filecomposer is used to accumulate tokens and ranges for the
// tokens. The is a 16 bit, a 32 bit and a 64 bit lexer_filecomposer.
// When accumulation is done, a lexer_file can be written. It consists
// of a lexer_fileheader and trailing data. It is usually memorymapped on
// read, so there is no reader.
//


// The idea is, that we have an inexhaustible array of lexer_range
//
// A token can be composed of multiple ranges. The lexer will allocate ranges
// in an inexhaustible array with increasing indexes. So if a token needs 5
// lexer_ranges , and 8 have already been allocated, we can store the
// mulle_range [ 8, 5] in the token.
//
#define LEXER_FILEHEADER_MAGIC_WRONGENDIAN   'PPCM'
#define LEXER_FILEHEADER_MAGIC               'MCPP'
#define LEXER_FILEHEADER_VERSION             ((0 << 20) | (0 << 8) | 1)


struct lexer_fileheader
{
   uint32_t    magic;            // also endianness 'MCPP' or 'PPCM'
   uint32_t    version;
   uint32_t    type;             // 16=lexer_token16, 32=lexer_token32, 64=...
   uint32_t    unused;

   uint64_t    file_size;        // remember size of header file for sanity check

   uint64_t    ranges_size;      // memory to allocate
   uint64_t    ranges_offset;    // seek value from start of file

   uint64_t    tokens_size;      // memory to allocate
   uint64_t    tokens_offset;    // seek value from start of file

   // all the ranges
   // all the tokens
};

void   _lexer_fileheader_init( struct lexer_fileheader *header,
                               uint64_t source_length,
                               int type,
                               struct lexer_filecomposer *composer);

static inline void   lexer_fileheader_done( struct lexer_fileheader *header)
{
}


int   _lexer_fileheader_validate( struct lexer_fileheader *header,
                                  uint64_t length);

//
// A lexer file is written with <stdio.h> and read memory mapped (via NSData)
//
struct lexer_file
{
   struct lexer_fileheader   header;
   char                      data[ 1];  // and more
};


//
// Feed tokens into a lexer, that has been setup with the correct
// sourcefile as input data already. Will call lexer_loop16_read
// or similar
//
int   lexer_file_readloop( struct lexer_file *f, struct lexer *l);

struct lexer_file   *read_lexer_file( char *filename,
                                      struct mulle_allocator *allocator);

void   _lexer_fileheader_print( struct lexer_fileheader *header, FILE *fp);
void   _lexer_file_print( struct lexer_file *f, FILE *fp);


static inline void   *_lexer_file_get_tokens_start( struct lexer_file *f)
{
   return( &((char *) f)[ f->header.tokens_offset]);
}


static inline void   *_lexer_file_get_tokens_end( struct lexer_file *f)
{
   return( &((char *) f)[ f->header.tokens_offset + f->header.tokens_size]);

}


static inline void   *_lexer_file_get_ranges_start( struct lexer_file *f)
{
   return( &((char *) f)[ f->header.ranges_offset]);
}


static inline void   *_lexer_file_get_ranges_end( struct lexer_file *f)
{
   return( &((char *) f)[ f->header.ranges_offset + f->header.ranges_size]);
}

#endif
