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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


struct include_cache_entry
{
   struct include_cache_entry   *next;
   char                         *name;
   char                         *bytes;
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
   struct lexer_range   *range;
   size_t               i;
   size_t               nranges;

   /* comments become a single space, like `cc -E` */
   if( lexer_code_is_comment( token->code))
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


static const char   *try_dir( const char *dir, const char *name,
                              char *buf, size_t bufsize)
{
   if( ! dir)
      return( NULL);
   snprintf( buf, bufsize, "%s/%s", dir, name);
   if( access( buf, R_OK) == 0)
      return( buf);
   return( NULL);
}


static const char   *find_in( char **dirs, int n,
                              const char *name, char *buf, size_t bufsize)
{
   int          i;
   const char   *found;

   for( i = 0; i < n; i++)
   {
      found = try_dir( dirs[ i], name, buf, bufsize);
      if( found)
         return( found);
   }
   return( NULL);
}


static const char   *find_include( const char *name, int system,
                                   char *buf, size_t bufsize)
{
   const char   *found;

   if( ! system)
   {
      found = try_dir( source_dir, name, buf, bufsize);
      if( found)
         return( found);
      found = find_in( quote_paths, n_quote_paths, name, buf, bufsize);
      if( found)
         return( found);
   }

   found = find_in( include_paths, n_include_paths, name, buf, bufsize);
   if( found)
      return( found);

   found = find_in( system_paths, n_system_paths, name, buf, bufsize);
   if( found)
      return( found);

   if( sysroot)
   {
      snprintf( buf, bufsize, "%s/%s", sysroot, name);
      if( access( buf, R_OK) == 0)
         return( buf);
   }
   return( NULL);
}


static char   *cache_lookup( const char *name)
{
   struct include_cache_entry   *p;

   for( p = include_cache; p; p = p->next)
      if( ! strcmp( p->name, name))
         return( p->bytes);
   return( NULL);
}


static void   cache_store( const char *name, char *bytes)
{
   struct include_cache_entry   *p;

   p        = mulle_malloc( sizeof( *p));
   p->name  = mulle_strdup( name);
   p->bytes = bytes;
   p->next  = include_cache;
   include_cache = p;
}


static int   include_callback( void *baton, const char *name, int system,
                               const void **bytes, size_t *length,
                               const char **resolved_name)
{
   char   path[ 4096];
   char   *buf;
   size_t len;
   char   *cached;
   char   *copy;
   const char   *found;

   (void) baton;
   (void) system;

   cached = cache_lookup( name);
   if( cached)
   {
      *bytes         = cached;
      *length        = strlen( cached);
      *resolved_name = name;
      return( 1);
   }

   found = find_include( name, system, path, sizeof( path));

   if( ! found)
      return( 0);

   if( trace_headers)
      mulle_fprintf( stderr, "%s\n", found);

   buf = read_file( found, &len);
   if( ! buf)
      return( 0);

   copy = mulle_malloc( len + 1);
   memcpy( copy, buf, len + 1);
   mulle_free( buf);

   cache_store( name, copy);

   *bytes         = copy;
   *length        = len;
   *resolved_name = name;
   return( 1);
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
   char                       *source;
   char                       *path;
   const char                 *name;
   size_t                     length;
   int                        i;
   int                        rval;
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
      source = read_file( path, &length);
      name   = path;
      if( ! source)
      {
         mulle_fprintf( stderr, "mulle-cpp: can not read \"%s\"\n", path);
         return( 1);
      }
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

   if( mulle_cpp_push_source( cpp, name, source, length) != mulle_cpp_ok)
   {
      mulle_cpp_destroy( cpp);
      mulle_free( source);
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

#ifdef MULLE_TEST
   mulle_cpp_destroy( cpp);
   mulle_free( source);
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
   return( rval == mulle_cpp_eof ? 0 : 1);
}
