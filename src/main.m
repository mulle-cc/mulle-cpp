#import "import-private.h"

#include <stdio.h>

#include "version.h"

#import "MulleCpp.h"
#import "MulleCppSourceFile.h"
#import "MulleCppTokenFile.h"
#import "MulleCpp+Lexer.h"
#import "MulleCppTokenPrinter.h"
#import "MulleCppTokenScanner.h"

#include <stdarg.h>


// it's C
static void  usage( char *format, ...)
{
   va_list  args;

   if( format)
   {
      va_start( args, format);
      vfprintf( stderr, format, args);
      va_end( args);
      fputc( '\n', stderr);
   }

   fprintf( stderr, "usage: mulle-cpp [options] <-|filename>\n"
"Options:\n"
"--write <file> : write token stream to disk\n"
"\n");
   exit( 1);
}


@implementation MulleCpp( ArgumentParsing)

static char  *_get_identifier_from_rest_or_next_argument( char *s,
                                                          int *i,
                                                          int argc,
                                                          char **argv)
{
   if( *s)
      return( s);

   if( ++*i >= argc)
   {
      fprintf( stderr, "missing argument to \"%s\"\n", argv[ *i - 1]);
      exit( 1);
   }

   s = argv[ *i];
   if( ! *s)
   {
      fprintf( stderr, "empty argument to \"%s\"\n", argv[ *i - 1]);
      exit( 1);
   }
   return( s);
}


static NSString  *get_identifier_from_rest_or_next_argument( char *s,
                                                             int *i,
                                                             int argc,
                                                             char **argv)
{
   s = _get_identifier_from_rest_or_next_argument( s, i, argc, argv);
   return( [NSString stringWithCString:s]);
}



- (int) handleDOptionWithIndex:(int) i
                          argc:(int) argc
                          argv:(char **) argv
{
   char       *s;
   char       *value;
   NSString   *definition;
   NSString   *identifier;
   size_t     s_len;

   s     = &argv[ i][ 2];  // skip -D
   s     = _get_identifier_from_rest_or_next_argument( s, &i, argc, argv);
   value = strchr( s, '=');
   if( value)
   {
      s_len = (size_t) (value - s);
      value = value + 1;
   }
   else
      s_len = strlen( s);

   if( ! s_len)
   {
      fprintf( stderr, "empty -D\n");
      exit( 1);
   }

   identifier = [[[NSString alloc] initWithCString:s
                                            length:s_len] autorelease];
   definition = value ? [NSString stringWithCString:value] : @"1";
   [self define:identifier
         value:definition];
   return( i);
}


- (int) handleIOptionWithIndex:(int) i
                          argc:(int) argc
                          argv:(char **) argv
{
   char       *s;
   NSString   *path;

   s    = &argv[ i][ 2];  // skip -I
   path = get_identifier_from_rest_or_next_argument( s,
                                                     &i,
                                                     argc,
                                                     argv);
   [self addToIncludes:path];
   return( i);
}


NSUInteger  parse_debug_options( char *s)
{
   if( ! strcmp( s, "debug-tokens"))
      return( MulleCppDebugTokens);
   if( ! strcmp( s, "debug-tokenstream"))
      return( MulleCppDebugTokenstream);
   return( 0);
}


NSUInteger  parse_dump_options( char *s)
{
   if( ! strcmp( s, "dump-titled"))
      return( MulleCppDumpTitled);
   if( ! strcmp( s, "dump-definitions"))
      return( MulleCppDumpDefinitions);
   if( ! strcmp( s, "dump-builtin-includes"))
      return( MulleCppDumpBuiltinIncludes);
   if( ! strcmp( s, "dump-quote-includes"))
      return( MulleCppDumpQuoteIncludes);
   if( ! strcmp( s, "dump-system-includes"))
      return( MulleCppDumpSystemIncludes);
   if( ! strcmp( s, "dump-includes"))
      return( MulleCppDumpIncludes);
   if( ! strcmp( s, "dump-sysroot"))
      return( MulleCppDumpSysroot);
   if( ! strcmp( s, "dump-flags"))
      return( MulleCppDumpFlags);
   if( ! strcmp( s, "dump-all"))
      return( ~0);
   return( 0);
}


- (int) handleIncludeOptionsWithIndex:(int) i
                                 argc:(int) argc
                                 argv:(char **) argv
{
   char       *s;
   NSString   *path;

   s = &argv[ i][ 2];  // skip -i
   if( ! strncmp( s, "system", 6))
   {
      path = get_identifier_from_rest_or_next_argument( s + 6,
                                                        &i,
                                                        argc,
                                                        argv);
      [self addToSystemIncludes:path];
      return( i);
   }

   if( ! strncmp( s, "quote", 5))
   {
      path = get_identifier_from_rest_or_next_argument( s + 5,
                                                        &i,
                                                        argc,
                                                        argv);
      [self addToQuoteIncludes:path];
      return( i);
   }

   if( ! strncmp( s, "sysroot", 7))
   {
      path = get_identifier_from_rest_or_next_argument( s + 7,
                                                        &i,
                                                        argc,
                                                        argv);
      [self setSysroot:path];
      return( i);
   }

   return( -1);
}


- (int) handleUOptionWithIndex:(int) i
                          argc:(int) argc
                          argv:(char **) argv
{
   NSString   *identifier;
   char       *s;

   s          = &argv[ i][ 2];  // skip -U
   identifier = get_identifier_from_rest_or_next_argument( s,
                                                           &i,
                                                           argc,
                                                           argv);
   [self undefine:identifier];
   return( i);
}


- (int) handleHOptionWithIndex:(int) i
                          argc:(int) argc
                          argv:(char **) argv
{
   [self setDumpingHeaderPaths:YES];
   return( i);
}

@end


int  main( int argc, char *argv[])
{
   MulleCpp             *cpp;
   MulleCppSourceFile   *sourceFile;
   MulleCppTokenFile    *tokenFile;
   NSData               *data;
   int                  i;
   NSUInteger           dumpOptions;
   NSUInteger           debugOptions;
   NSUInteger           value;
   char                 *s;
   NSString             *input;
   NSString             *tokenOutputFile;
   int                  rval;

   cpp             = [MulleCpp object];
   dumpOptions     = 0;
   debugOptions    = 0;
   i               = 0;
   tokenOutputFile = nil;

   while( ++i < argc)
   {
      s = argv[ i];
      if( *s != '-')
         break;

      switch( *++s)
      {
      case '-' :
         switch( *++s)
         {
         case '\0' :
            goto done;

         case 'd' :
            if( s[ 1] == 'u')
            {
               value = parse_dump_options( s);
               if( value)
               {
                  dumpOptions |= value;
                  continue;
               }
            }

            if( s[ 1] == 'e')
            {
               value = parse_debug_options( s);
               if( value)
               {
                  debugOptions |= value;
                  continue;
               }
            }
            break;

         case 'w' :
            if( ++i == argc)
               usage( "Missing argument to -w");
            tokenOutputFile = [NSString stringWithCString:argv[ i]];
            continue;
         }
         break;
      // end of -- options

      case 'i' :
         i = [cpp handleIncludeOptionsWithIndex:i
                                           argc:argc
                                           argv:argv];
         if( i >= 0)
            continue;
         break;

      case 'I' :
         i = [cpp handleIOptionWithIndex:i
                                    argc:argc
                                    argv:argv];
         if( i >= 0)
            continue;
         break;

      case 'D' :
         i = [cpp handleDOptionWithIndex:i
                                    argc:argc
                                    argv:argv];
         if( i >= 0)
            continue;
         break;

      case 'U' :
         i = [cpp handleUOptionWithIndex:i
                                    argc:argc
                                    argv:argv];
         if( i >= 0)
            continue;
         break;

      case 'H' :
         i = [cpp handleHOptionWithIndex:i
                                    argc:argc
                                    argv:argv];
         if( i >= 0)
            continue;
         break;
      }
      usage( "unknown option '%s'", s);
   }

done:
   // nice for testing
   if( dumpOptions)
   {
      [cpp dumpToFILE:stdout
              options:dumpOptions];
      return( 0);
   }

   //
   // We are not parsing stdin, since it can't be memory mapped.
   // Supporting stdin will also lead to the desire of wanting pipe behaviour.
   // We can keep the preprocessor much simpler by just looking at memory
   // mapped files
   //
   sourceFile = nil;
   if( i < argc)
   {
      input = [[NSFileManager defaultManager] stringWithFileSystemRepresentation:argv[ i]
                                                                          length:strlen( argv[ i])];

      sourceFile = [MulleCppSourceFile objectWithPath:input];
      if( ! sourceFile)
      {
         fprintf( stderr, "file \"%s\" not found\n", argv[ i]);
         exit( 1);
      }
      ++i;
   }

   tokenFile = nil;
   if( i < argc)
   {
      input = [[NSFileManager defaultManager] stringWithFileSystemRepresentation:argv[ i]
                                                                          length:strlen( argv[ i])];

      tokenFile = [MulleCppTokenFile objectWithPath:input];
      if( ! tokenFile)
      {
         fprintf( stderr, "file \"%s\" not found\n", argv[ i]);
         exit( 1);
      }
      ++i;
   }

   if( i != argc)
      usage( "Superflous parameter %s", argv[ i]);

   if( debugOptions & MulleCppDebugTokens)
   {
      [cpp setTarget:[MulleCppTokenPrinter class]];
      [cpp setAction:@selector( printToken:)];
   }

   if( debugOptions & MulleCppDebugTokenstream)
      return( [MulleCppTokenScanner scanTokenStream:[sourceFile data]]);

   if( tokenOutputFile)
   {
      if( tokenFile)
         usage( "Tokenfile input is not valid with -w option");

      rval = [cpp lexSourceFile:sourceFile
            outputTokenFilePath:tokenOutputFile];
   }
   else
      rval = [cpp lexSourceFile:sourceFile
                      tokenFile:tokenFile];

   return( rval);
}
