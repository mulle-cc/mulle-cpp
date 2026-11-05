//
//  main.c
//  mulle-cpp
//
//  Copyright (c) 2020 Nat! - Mulle kybernetiK.
//  Copyright (c) 2020 Codeon GmbH.
//  All rights reserved.
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//
//  Redistributions of source code must retain the above copyright notice, this
//  list of conditions and the following disclaimer.
//
//  Redistributions in binary form must reproduce the above copyright notice,
//  this list of conditions and the following disclaimer in the documentation
//  and/or other materials provided with the distribution.
//
//  Neither the name of Mulle kybernetiK nor the names of its contributors
//  may be used to endorse or promote products derived from this software
//  without specific prior written permission.
//
//  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
//  AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
//  IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
//  ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
//  LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
//  CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
//  SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
//  INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
//  CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
//  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
//  POSSIBILITY OF SUCH DAMAGE.
//
/*
 * Tokens are almost always small; keep the print scratch buffer on the
 * stack for anything up to this size to avoid per-token heap traffic.
 */
#define MULLE_ALLOCA_STACKSIZE  512

#include <mulle-cpp-engine/mulle-cpp-engine.h>
#include <mulle-core/mulle-core.h>
#include <mulle-mmap/mulle-mmap.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>


/*
 * A file the lexer scans in place. Tokens and diagnostics keep pointing into
 * these bytes, so a mapping lives until the process exits.
 */
struct mapped_file
{
   struct mulle_mmap   map;
   char                *bytes;
   size_t              length;
   int                 is_mapped;
};


struct include_cache_entry
{
   struct include_cache_entry   *next;
   char                         *path;
   struct mapped_file           file;
};


static struct include_cache_entry   *include_cache;


static void   usage( void)
{
   mulle_fprintf( stderr,
            "Usage: mulle-cpp [options] [<sourcefile>]\n"
            "\n"
            "   Preprocess C source and write the result to stdout.\n"
            "   With no sourcefile (or '-') stdin is read.\n"
            "\n"
            "Options:\n"
            "   -D<name>[=<value>]  define a macro\n"
            "   -U<name>            undefine a macro\n"
            "   -I<dir>         add <dir> to the include search path\n"
            "   --glsl          use the GLSL ES 1.00 dialect\n"
            "   --glsl-strict   use the strict GLSL ES 1.00 dialect\n"
            "\n");
}


static char   *read_file( const char *path, size_t *length)
{
   FILE   *fp;
   char   *buf;
   long   size;
   size_t n;

   fp = fopen( path, "rb");
   if( ! fp)
      return( NULL);

   if( fseek( fp, 0, SEEK_END))
      goto fail;
   size = ftell( fp);
   if( size < 0)
      goto fail;
   if( fseek( fp, 0, SEEK_SET))
      goto fail;

   buf = mulle_malloc( (size_t) size + 1);

   n = fread( buf, 1, (size_t) size, fp);
   if( n != (size_t) size)
   {
      mulle_free( buf);
      goto fail;
   }
   buf[ n] = 0;
   *length = n;
   fclose( fp);
   return( buf);

fail:
   fclose( fp);
   return( NULL);
}


static char   *read_stdin( size_t *length)
{
   char   *buf;
   size_t capacity;
   size_t n;
   size_t r;

   capacity = 4096;
   n        = 0;
   buf      = mulle_malloc( capacity);

   for( ;;)
   {
      if( n == capacity)
      {
         capacity *= 2;
         buf       = mulle_realloc( buf, capacity);
      }

      r = fread( &buf[ n], 1, capacity - n, stdin);
      n += r;
      if( r == 0)
         break;
   }
   buf[ n] = 0;
   *length = n;
   return( buf);
}


/*
 * The lexer scans the source buffer in place, so there is no reason to copy it
 * through a stdio buffer first. Empty files and filesystems that refuse a
 * mapping fall back to the read path.
 */
static int   mapped_file_open( struct mapped_file *f, const char *path,
                               mulle_mmap_file_t handle)
{
   memset( f, 0, sizeof( *f));

   /* The resolver already opened the file to find it: map that handle instead
    * of opening the winning candidate a second time. */
   if( handle != MULLE_MMAP_INVALID_HANDLE)
   {
      mulle_mmap_init( &f->map, mulle_mmap_read);
      if( ! _mulle_mmap_map( &f->map, handle))
      {
         f->bytes     = mulle_mmap_get_bytes( &f->map);
         f->length    = mulle_mmap_get_length( &f->map);
         f->is_mapped = 1;
         close( handle);
         return( 1);
      }
      close( handle);
   }

   f->bytes = read_file( path, &f->length);
   return( f->bytes != NULL);
}


static void   mapped_file_done( struct mapped_file *f)
{
   if( f->is_mapped)
      mulle_mmap_done( &f->map);
   else
      mulle_free( f->bytes);
}


/* All output goes through a flushable buffer: we append with plain
 * mulle-buffer operations and the buffer hands whole chunks to stdio (via a
 * fwrite flusher) when it fills, instead of one stdio call per token. */
#define OUTPUT_BUFFER_SIZE   (64 * 1024)


/* Emit `# <line> "<file>"\n` without the printf machinery. On directive
 * heavy sources line markers are a sizeable share of the output, and a
 * vsprintf costs well over a hundred instructions per marker. */
static void   print_line_marker( struct mulle_buffer *out,
                                 size_t line,
                                 const char *file)
{
   char     buf[ 24];
   size_t   i;

   i = sizeof( buf);
   do
   {
      buf[ --i] = (char) ('0' + (line % 10));
      line      /= 10;
   }
   while( line);

   mulle_buffer_add_char( out, '#');
   mulle_buffer_add_char( out, ' ');
   mulle_buffer_add_bytes( out, &buf[ i], sizeof( buf) - i);
   mulle_buffer_add_char( out, ' ');
   mulle_buffer_add_char( out, '"');
   mulle_buffer_add_string( out, file ? file : "(null)");
   mulle_buffer_add_char( out, '"');
   mulle_buffer_add_char( out, '\n');
}

static void   print_token( struct mulle_buffer *out, struct mulle_cpp_token *token)
{
   struct mulle_cpp_lexer_range   *range;
   size_t               i;
   size_t               nranges;

   /* comments become a single space, like `cc -E` */
   if( mulle_cpp_lexer_code_is_comment( token->code))
   {
      mulle_buffer_add_char( out, ' ');
      return;
   }

   /* write the referenced source ranges directly (usually a single range),
    * avoiding a scratch copy and a second pass over the ranges */
   nranges = mulle_cpp_token_get_nranges( token);
   if( nranges == 1)
   {
      /* single ranges are the norm: skip the loop and add_bytes, whose
       * memcpy setup costs more than the one byte most operators carry */
      range = mulle_cpp_token_get_range( token, 0);
      if( range->end == range->start)
         return;
      if( range->end - range->start == 1)
      {
         mulle_buffer_add_char( out, *range->start);
         return;
      }
      mulle_buffer_add_bytes( out, range->start,
                              (size_t) (range->end - range->start));
      return;
   }

   for( i = 0; i < nranges; i++)
   {
      range = mulle_cpp_token_get_range( token, i);
      if( range->end > range->start)
         mulle_buffer_add_bytes( out, range->start,
                                 (size_t) (range->end - range->start));
   }
}


static char   **include_paths;
static int    n_include_paths;
static char   **quote_paths;
static int    n_quote_paths;
static char   **system_paths;
static int    n_system_paths;
static char   *sysroot;
static int    trace_headers;
static char   *source_dir;


/*
 * Build "<dir>/<name>" in the path buffer and open it. The open is the test:
 * a separate access() would only add a second syscall for the candidate that
 * wins, and an unreadable file fails open() just the same. The handle is kept
 * so that mapping the winner does not open it again.
 */
static const char   *try_dir( const char *dir, const char *name,
                              struct mulle_buffer *path,
                              mulle_mmap_file_t *handle)
{
   char   *s;

   if( ! dir)
      return( NULL);

   mulle_buffer_reset( path);
   mulle_buffer_add_string( path, dir);
   mulle_buffer_add_char( path, '/');
   mulle_buffer_add_string( path, name);
   mulle_buffer_add_char( path, 0);          /* open() wants a C string */

   s       = mulle_buffer_get_bytes( path);
   *handle = open( s, O_RDONLY);
   if( *handle < 0)
      return( NULL);
   return( s);
}


static const char   *find_in( char **dirs, int n,
                              const char *name, struct mulle_buffer *path,
                              mulle_mmap_file_t *handle)
{
   int          i;
   const char   *found;

   for( i = 0; i < n; i++)
   {
      found = try_dir( dirs[ i], name, path, handle);
      if( found)
         return( found);
   }
   return( NULL);
}


/*
 * #include_next continues the search after the directory the including file
 * was found in. gcc's own stdint.h and limits.h are wrapper headers that rely
 * on this: without it they find themselves again and recurse away.
 */
static const char   *find_include_after( const char *name, const char *dir,
                                         int system, int *saw_dir,
                                         struct mulle_buffer *path,
                                         mulle_mmap_file_t *handle)
{
   char *const            *lists[ 3];
   size_t                counts[ 3];
   size_t                nlists;
   size_t                l;
   size_t                i;
   const char            *found;
   int                   skipping;

   nlists = 0;
   if( ! system)
   {
      lists[ nlists]  = quote_paths;
      counts[ nlists] = n_quote_paths;
      nlists++;
   }
   lists[ nlists]  = include_paths;
   counts[ nlists] = n_include_paths;
   nlists++;
   lists[ nlists]  = system_paths;
   counts[ nlists] = n_system_paths;
   nlists++;

   *saw_dir = 0;
   skipping = 1;
   for( l = 0; l < nlists; l++)
   {
      for( i = 0; i < counts[ l]; i++)
      {
         if( skipping)
         {
            if( ! strcmp( lists[ l][ i], dir))
            {
               *saw_dir = 1;
               skipping = 0;
            }
            continue;
         }
         found = try_dir( lists[ l][ i], name, path, handle);
         if( found)
            return( found);
      }
   }
   return( NULL);
}


/*
 * A quoted include is searched relative to the file that contains it first,
 * like a C compiler does. Without this a header that includes a sibling from
 * its own directory (every mulle-*.h does) silently loses it, because the
 * search only knew about the top level source directory.
 */
static int   dir_of_include( const char *including_path, char *dir,
                             size_t dir_size)
{
   const char   *slash;
   size_t       len;

   if( ! including_path)
      return( 0);
   slash = strrchr( including_path, '/');
   if( ! slash)
      return( 0);
   len = (size_t) (slash - including_path);
   if( ! len || len >= dir_size)
      return( 0);
   memcpy( dir, including_path, len);
   dir[ len] = 0;
   return( 1);
}


static const char   *find_include( const char *name, int system, int is_next,
                                   const char *including_path,
                                   struct mulle_buffer *path,
                                   mulle_mmap_file_t *handle)
{
   const char   *found;
   char         dir[ 4096];
   int          have_dir;
   int          saw_dir;

   have_dir = dir_of_include( including_path, dir, sizeof( dir));

   if( is_next && have_dir)
   {
      found = find_include_after( name, dir, system, &saw_dir, path, handle);
      if( found)
         return( found);
      /* The including directory is not part of the search list at all (a
       * header next to the source, say): gcc starts the chain over. When it
       * was part of the list, the chain is exhausted and there is no answer. */
      if( saw_dir)
         return( NULL);
   }

   if( ! system)
   {
      if( have_dir)
      {
         found = try_dir( dir, name, path, handle);
         if( found)
            return( found);
      }

      found = try_dir( source_dir, name, path, handle);
      if( found)
         return( found);
      found = find_in( quote_paths, n_quote_paths, name, path, handle);
      if( found)
         return( found);
   }

   found = find_in( include_paths, n_include_paths, name, path, handle);
   if( found)
      return( found);

   found = find_in( system_paths, n_system_paths, name, path, handle);
   if( found)
      return( found);

   if( sysroot)
   {
      found = try_dir( sysroot, name, path, handle);
      if( found)
         return( found);
   }
   return( NULL);
}


static struct include_cache_entry   *cache_lookup( const char *path)
{
   struct include_cache_entry   *p;

   for( p = include_cache; p; p = p->next)
      if( ! strcmp( p->path, path))
         return( p);
   return( NULL);
}


/* keyed by the resolved path: the same relative include name resolves to
 * different files when it comes from different directories */
static struct include_cache_entry   *cache_store( const char *path,
                                                 struct mapped_file *file)
{
   struct include_cache_entry   *p;

   p        = mulle_malloc( sizeof( *p));
   p->path  = mulle_strdup( path);
   p->file  = *file;
   p->next  = include_cache;
   include_cache = p;
   return( p);
}


/*
 * Resolution memo. The search path does not change while we run, so the same
 * include spelled the same way resolves to the same file, or to nothing, every
 * time. Without this every re-include walks the search path again: <stdint.h>
 * is included 89 times in the mulle-core.h row and probes the file system 89
 * times, then throws most of those away in the engine's wrapper check.
 *
 * A plain <> include does not depend on the including file at all, so its key
 * is the name alone. Quoted includes and #include_next do depend on the
 * directory of the including file, which is part of their key.
 */
struct include_memo
{
   struct include_memo   *next;
   uint32_t              hash;
   size_t                length;
   const char            *path;      /* NULL: known to not resolve */
   char                  key[ 1];    /* flags, directory, '/', name */
};

#define INCLUDE_MEMO_BUCKETS  1024

static struct include_memo   *include_memo[ INCLUDE_MEMO_BUCKETS];


static uint32_t   include_memo_hash( const char *key, size_t length)
{
   uint32_t   hash;
   size_t     i;

   hash = 2166136261U;
   for( i = 0; i < length; i++)
   {
      hash ^= (uint8_t) key[ i];
      hash *= 16777619U;
   }
   return( hash);
}


static size_t   include_memo_key( char *key, size_t size, const char *dir,
                                  const char *name, int system, int is_next)
{
   size_t   dlen;
   size_t   nlen;

   dlen = dir ? strlen( dir) : 0;
   nlen = strlen( name);
   if( 4 + dlen + nlen > size)
      return( 0);

   key[ 0] = (char) ('0' + !! system);
   key[ 1] = (char) ('0' + !! is_next);
   memcpy( &key[ 2], dir ? dir : "", dlen);
   key[ 2 + dlen] = '/';          /* a directory can not contain a NUL */
   memcpy( &key[ 3 + dlen], name, nlen + 1);
   return( 3 + dlen + nlen);
}


static struct include_memo   *include_memo_lookup( const char *key,
                                                   size_t length,
                                                   uint32_t hash)
{
   struct include_memo   *memo;

   for( memo = include_memo[ hash % INCLUDE_MEMO_BUCKETS];
        memo;
        memo = memo->next)
      if( memo->hash == hash &&
          memo->length == length &&
          ! memcmp( memo->key, key, length))
         return( memo);
   return( NULL);
}


static void   include_memo_store( const char *key, size_t length,
                                  uint32_t hash, const char *path)
{
   struct include_memo   *memo;
   struct include_memo  **bucket;

   memo         = mulle_malloc( sizeof( *memo) + length);
   memo->hash   = hash;
   memo->length = length;
   memo->path   = path;
   memcpy( memo->key, key, length);

   bucket   = &include_memo[ hash % INCLUDE_MEMO_BUCKETS];
   memo->next = *bucket;
   *bucket    = memo;
}


static void   trace_include( int depth, const char *path)
{
   char     dots[ 256];
   size_t   n;

   n = ( depth > 0 && depth < (int) sizeof( dots)) ? (size_t) depth : 0;
   memset( dots, '.', n);
   dots[ n] = 0;
   mulle_fprintf( stderr, "%s %s\n", dots, path);
}


static int   include_callback( void *baton, const char *name, int system,
                               int is_next, int depth,
                               const char *including_path,
                               const void **bytes, size_t *length,
                               const char **resolved_name,
                               const char **resolved_path)
{
   char                       dir[ 4096];
   char                       key[ 4096 + 1024 + 8];
   struct include_cache_entry *cached;
   struct include_memo        *memo;
   struct mapped_file         file;
   const char                 *found;
   mulle_mmap_file_t          handle;
   size_t                     keylen;
   uint32_t                   hash;
   int                        have_dir;
   int                        rval;

   (void) baton;

   /* A <> include resolves the same way from anywhere, so only quoted
    * includes and #include_next need the including directory in the key. */
   have_dir = (system && ! is_next) ? 0
                                    : dir_of_include( including_path, dir,
                                                      sizeof( dir));
   keylen   = include_memo_key( key, sizeof( key), have_dir ? dir : NULL,
                                name, system, is_next);
   hash     = 0;
   memo     = NULL;
   if( keylen)
   {
      hash = include_memo_hash( key, keylen);
      memo = include_memo_lookup( key, keylen, hash);
   }

   /* known not to resolve: do not ask the file system again */
   if( memo && ! memo->path)
      return( 0);

   handle = MULLE_MMAP_INVALID_HANDLE;
   rval   = 0;

   /* The candidate path is built in a buffer, so a long path is no longer
    * truncated and no format string runs per directory. */
   mulle_buffer_do( path)
   {
      if( memo)
         found = memo->path;
      else
      {
         found = find_include( name, system, is_next, including_path,
                               path, &handle);
         if( ! found)
         {
            if( keylen)
               include_memo_store( key, keylen, hash, NULL);
            break;
         }
      }

      /* gcc -H shape: one dot more than the including file, then the path.
       * A depth of 0 means __has_include probing, which does not open
       * anything */
      if( trace_headers && depth > 0)
         trace_include( depth, found);

      cached = cache_lookup( found);
      if( ! cached)
      {
         /* maps the handle the resolver opened, closing it in either case */
         if( ! mapped_file_open( &file, found, handle))
            break;
         handle = MULLE_MMAP_INVALID_HANDLE;
         cached = cache_store( found, &file);
      }
      else if( handle != MULLE_MMAP_INVALID_HANDLE)
      {
         close( handle);              /* mapped by an earlier include */
         handle = MULLE_MMAP_INVALID_HANDLE;
      }

      if( keylen && ! memo)
         include_memo_store( key, keylen, hash, cached->path);

      *bytes         = cached->file.bytes;
      *length        = cached->file.length;
      *resolved_name = name;
      *resolved_path = cached->path;
      rval           = 1;
      break;
   }

   /* a failed mapping leaves the resolver's handle open */
   if( handle != MULLE_MMAP_INVALID_HANDLE)
      close( handle);

   return( rval);
}


static void   diagnostic_callback( void *baton, const char *file, size_t line,
                                   size_t column, int severity,
                                   const char *message)
{
   (void) baton;
   mulle_fprintf( stderr, "%s:%zu:%zu: %s: %s\n",
            file ? file : "<input>", line, column,
            severity >= 2 ? "error" : "warning", message);
}


int   main( int argc, char *argv[])
{
   struct mulle_cpp           *cpp;
   struct mulle_cpp_config    config;
   struct mulle_cpp_token     *token;
   struct mapped_file         source_file;
   char                       *source;
   char                       *path;
   const char                 *name;
   size_t                     length;
   int                        i;
   int                        rval;
   int                        had_error;
   enum mulle_cpp_dialect_kind dialect_kind;
   char                       **defines;
   char                       **undefines;
   int                        n_defines;
   int                        n_undefines;

   dialect_kind    = mulle_cpp_dialect_c;
   path = NULL;
   include_paths   = mulle_malloc( sizeof( char *) * (size_t) argc);
   n_include_paths = 0;
   quote_paths     = mulle_malloc( sizeof( char *) * (size_t) argc);
   n_quote_paths   = 0;
   system_paths    = mulle_malloc( sizeof( char *) * (size_t) argc);
   n_system_paths  = 0;
   sysroot         = NULL;
   trace_headers   = 0;
   defines         = mulle_malloc( sizeof( char *) * (size_t) argc);
   undefines       = mulle_malloc( sizeof( char *) * (size_t) argc);
   n_defines       = 0;
   n_undefines     = 0;

   for( i = 1; i < argc; i++)
   {
      if( ! strcmp( argv[ i], "--"))
      {
         ++i;
         break;
      }
      if( ! strcmp( argv[ i], "--glsl"))
      {
         dialect_kind = mulle_cpp_dialect_glsl_es_100;
         continue;
      }
      if( ! strcmp( argv[ i], "--glsl-strict"))
      {
         dialect_kind = mulle_cpp_dialect_glsl_es_100_strict;
         continue;
      }
      if( ! strncmp( argv[ i], "-D", 2))
      {
         if( argv[ i][ 2])
            defines[ n_defines++] = &argv[ i][ 2];
         else if( i + 1 < argc)
            defines[ n_defines++] = argv[ ++i];
         else
         {
            usage();
            return( 1);
         }
         continue;
      }
      if( ! strncmp( argv[ i], "-U", 2))
      {
         if( argv[ i][ 2])
            undefines[ n_undefines++] = &argv[ i][ 2];
         else if( i + 1 < argc)
            undefines[ n_undefines++] = argv[ ++i];
         else
         {
            usage();
            return( 1);
         }
         continue;
      }
      if( ! strcmp( argv[ i], "-H"))
      {
         trace_headers = 1;
         continue;
      }
      if( ! strncmp( argv[ i], "-isystem", 8))
      {
         if( argv[ i][ 8])
            system_paths[ n_system_paths++] = &argv[ i][ 8];
         else if( i + 1 < argc)
            system_paths[ n_system_paths++] = argv[ ++i];
         else
         {
            usage();
            return( 1);
         }
         continue;
      }
      if( ! strncmp( argv[ i], "-iquote", 7))
      {
         if( argv[ i][ 7])
            quote_paths[ n_quote_paths++] = &argv[ i][ 7];
         else if( i + 1 < argc)
            quote_paths[ n_quote_paths++] = argv[ ++i];
         else
         {
            usage();
            return( 1);
         }
         continue;
      }
      if( ! strncmp( argv[ i], "-isysroot", 9))
      {
         if( argv[ i][ 9])
            sysroot = &argv[ i][ 9];
         else if( i + 1 < argc)
            sysroot = argv[ ++i];
         else
         {
            usage();
            return( 1);
         }
         continue;
      }
      if( ! strncmp( argv[ i], "-I", 2))
      {
         if( argv[ i][ 2])
            include_paths[ n_include_paths++] = &argv[ i][ 2];
         else if( i + 1 < argc)
            include_paths[ n_include_paths++] = argv[ ++i];
         else
         {
            usage();
            return( 1);
         }
         continue;
      }
      if( argv[ i][ 0] != '-')
      {
         path = argv[ i++];
         break;
      }
      if( ! strcmp( argv[ i], "-"))
      {
         path = argv[ i++];
         break;
      }
      usage();
      return( 1);
   }

   if( i != argc)
   {
      usage();
      return( 1);
   }

   if( path && strcmp( path, "-"))
   {
      if( ! mapped_file_open( &source_file, path,
                              MULLE_MMAP_INVALID_HANDLE))
      {
         mulle_fprintf( stderr, "mulle-cpp: can not read \"%s\"\n", path);
         return( 1);
      }
      source = source_file.bytes;
      length = source_file.length;
      name   = path;
   }
   else
   {
      source = read_stdin( &length);
      name   = "<stdin>";
      if( ! source)
      {
         mulle_fprintf( stderr, "mulle-cpp: can not read stdin\n");
         return( 1);
      }
      /* stdin is a pipe and can not be mapped */
      memset( &source_file, 0, sizeof( source_file));
      source_file.bytes  = source;
      source_file.length = length;
   }

   if( path && strcmp( path, "-"))
   {
      const char   *slash;

      source_dir = strdup( path);
      slash      = strrchr( source_dir, '/');
      if( slash)
         ((char *) slash)[ 0] = 0;
      else
         strcpy( source_dir, ".");
   }

   memset( &config, 0, sizeof( config));
   mulle_cpp_dialect_init( &config.dialect, dialect_kind);
   config.callbacks.include    = include_callback;
   config.callbacks.diagnostic = diagnostic_callback;
   /* streaming cpp -> stdout never retains tokens, so recycle the token
    * arena to keep memory (and page faults) bounded */
   config.reclaim_tokens       = 1;

   cpp = mulle_cpp_create( config);

   for( i = 0; i < n_defines; i++)
      mulle_cpp_define_macro( cpp, defines[ i]);
   for( i = 0; i < n_undefines; i++)
      mulle_cpp_undef_macro( cpp, undefines[ i]);

   if( mulle_cpp_push_source_with_path( cpp, name,
                                        (path && strcmp( path, "-")) ? path
                                                                     : NULL,
                                        source, length) != mulle_cpp_ok)
   {
      mulle_cpp_destroy( cpp);
      mapped_file_done( &source_file);
      return( 1);
   }

   {
      struct mulle_flushablebuffer   output;
      struct mulle_buffer            *out;
      char                           storage[ OUTPUT_BUFFER_SIZE];
      const char                     *current_file;
      size_t                         expected_line;
      int                            at_line_start;

      mulle_flushablebuffer_init_with_static_bytes( &output, storage,
                                                    sizeof( storage),
                                                    _mulle_flushablebuffer_fwrite,
                                                    stdout, NULL);
      out = mulle_flushablebuffer_as_buffer( &output);

      print_line_marker( out, 1, name);

      current_file  = mulle_cpp_get_source_name( cpp);
      expected_line = 1;
      at_line_start = 1;

      while( (rval = mulle_cpp_next_token( cpp, &token)) == mulle_cpp_ok)
      {
         if( token->kind == mulle_cpp_token_newline)
         {
            print_token( out, token);
            /* a newline token reports the line it terminates + 1 */
            expected_line = token->line;
            at_line_start = 1;
            continue;
         }

         /* tokens from the same source share the file pointer, so the common
          * case is a pointer compare; only strcmp across different pointers */
         if( token->file && token->file != current_file &&
             strcmp( token->file, current_file))
         {
            if( ! at_line_start)
               mulle_buffer_add_char( out, '\n');
            print_line_marker( out, (size_t) token->line, token->file);
            current_file  = token->file;
            expected_line = token->line;
            at_line_start = 1;
         }
         else if( token->line != expected_line)
         {
            /* only start a fresh marker line at a line boundary; a forward
             * jump in mid-line (a line continuation) is not a marker */
            if( at_line_start)
            {
               print_line_marker( out, (size_t) token->line, current_file);
               at_line_start = 1;
            }
            expected_line = token->line;
         }

         print_token( out, token);
         at_line_start = 0;
      }

      mulle_flushablebuffer_done( &output);
   }

   /* the error verdict belongs to the engine, not to this frontend: a
    * library consumer gets it from the same place */
   had_error = mulle_cpp_has_error( cpp);

#ifdef MULLE_TEST
   mulle_cpp_destroy( cpp);
   mapped_file_done( &source_file);
   mulle_free( include_paths);
   mulle_free( quote_paths);
   mulle_free( system_paths);
   mulle_free( defines);
   mulle_free( undefines);
#else
   /* process exits immediately; let the OS reclaim everything. Avoids the
    * teardown cost of walking arenas and freeing vectors */
   (void) cpp;
   (void) source;
   (void) include_paths;
   (void) quote_paths;
   (void) system_paths;
   (void) defines;
   (void) undefines;
#endif
   return( (rval == mulle_cpp_eof && ! had_error) ? 0 : 1);
}
