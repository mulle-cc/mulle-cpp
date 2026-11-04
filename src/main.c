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
#include <mulle-cpp-engine/mulle-cpp-engine.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


static void   usage( void)
{
   fprintf( stderr,
            "Usage: mulle-cpp [options] [<sourcefile>]\n"
            "\n"
            "   Preprocess C source and write the result to stdout.\n"
            "   With no sourcefile (or '-') stdin is read.\n"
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

   buf = malloc( (size_t) size + 1);
   if( ! buf)
      goto fail;

   n = fread( buf, 1, (size_t) size, fp);
   if( n != (size_t) size)
   {
      free( buf);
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
   buf      = malloc( capacity);
   if( ! buf)
      return( NULL);

   for( ;;)
   {
      if( n == capacity)
      {
         char   *tmp;

         capacity *= 2;
         tmp       = realloc( buf, capacity);
         if( ! tmp)
         {
            free( buf);
            return( NULL);
         }
         buf = tmp;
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


static void   print_token( FILE *out, struct mulle_cpp_token *token)
{
   size_t   length;
   char     *buf;
   size_t   n;

   length = mulle_cpp_token_get_length( token);
   if( ! length)
      return;

   buf = malloc( length);
   if( ! buf)
      return;
   n = mulle_cpp_token_get_bytes( token, buf, length);
   if( n)
      fwrite( buf, 1, n, out);
   free( buf);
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

   path = NULL;
   for( i = 1; i < argc; i++)
   {
      if( ! strcmp( argv[ i], "--"))
      {
         ++i;
         break;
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
         fprintf( stderr, "mulle-cpp: can not read \"%s\"\n", path);
         return( 1);
      }
   }
   else
   {
      source = read_stdin( &length);
      name   = "<stdin>";
      if( ! source)
      {
         fprintf( stderr, "mulle-cpp: can not read stdin\n");
         return( 1);
      }
   }

   memset( &config, 0, sizeof( config));
   config.dialect.kind = mulle_cpp_dialect_c;

   cpp = mulle_cpp_create( config);
   if( ! cpp)
   {
      free( source);
      return( 1);
   }

   if( mulle_cpp_push_source( cpp, name, source, length) != mulle_cpp_ok)
   {
      mulle_cpp_destroy( cpp);
      free( source);
      return( 1);
   }

   printf( "# 1 \"%s\"\n", name);

   while( (rval = mulle_cpp_next_token( cpp, &token)) == mulle_cpp_ok)
      print_token( stdout, token);

   mulle_cpp_destroy( cpp);
   free( source);
   return( rval == mulle_cpp_eof ? 0 : 1);
}
