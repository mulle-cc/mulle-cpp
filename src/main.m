#import "import-private.h"

#include <stdio.h>

#include "version.h"

#import "Preprocessor.h"
#import "NSString+PrettyPath.h"
#import "NSString+OctalEscape.h"

//#import <MulleCPreprocessor/MulleCPreprocessor.h>
//#include <mulle-lexer/mulle-lexer.h>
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

   fprintf( stderr, "Usage: mulle-cpp [options] <sourcefile> [tokenfile]\n"
"   Tokenizes C source\n"
"\n"
"   By default the token stream is consumed silently and nothing visible\n"
"   happens.\n"
"\n"
"Options:\n"
"   --debug-lexer             : print basic tokens during lexing\n"
"   --debug-token-stream      : scan <sourcefile> as a --debug-tokens stream\n"
"   --dump-titled             : embellish the dump with title strings\n"
"   --dump-definitions        : dump accumulated definitions\n"
"   --dump-builtin-includes   : dump builtin #include paths\n"
"   --dump-quote-includes     : dump #include \"\" paths\n"
"   --dump-system-includes    : dump #include <> paths\n"
"   --dump-includes           : dump all #include paths\n"
"   --dump-system-includes    : dump #include <> paths\n"
"   --dump-sysroot            : dump root used for #include searches\n"
"   --dump-flags              : dump flags\n"
"   --dump-all                : dump everything\n"
"   --flatten                 : only include and import, don't preprocess\n"
"   --flatten-continuations   : remove \\\n from flattened output\n"
"   --trace-include           : trace includes as they happen\n"
"   --trace-deduplication     : trace skipped includes (e.g. #import)\n"
"   --trace-search            : trace search of headers\n"
"   --write-token-file        : write token stream into [tokenfile]\n"

"\n");
   exit( 1);
}


@implementation MulleCpp( ArgumentParsing)

static char  *
   _get_identifier_from_rest_or_next_argument( char *s, int *i, int argc, char **argv)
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


static NSString  *
   get_identifier_from_rest_or_next_argument( char *s, int *i, int argc, char **argv)
{
   s = _get_identifier_from_rest_or_next_argument( s, i, argc, argv);
   return( [NSString stringWithCString:s]);
}



- (int) handleDOptionWithIndex:(int) i
                          argc:(int) argc
                          argv:(char **) argv
{
   MulleCppMacro   *macro;
   char            *s;
   char            *value;
   NSString        *definition;
   NSString        *identifier;
   size_t          s_len;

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
   macro = [MulleCppMacro object];
   [macro setName:identifier];
   if( ! value)
      value = "1";
   {
      MulleCppTranslationUnit   *tu;
      NSArray                   *tokens;

      tu     = [[[MulleCppTranslationUnit alloc] initWithCString:value] autorelease];
      tokens = [tu allObjects];
      [macro setTokens:tokens];
   }

   [self setMacro:macro
           forKey:identifier];
   return( i);
}


- (int) handleIOptionWithIndex:(int) i
                          argc:(int) argc
                          argv:(char **) argv
{
   char       *s;
   NSString   *path;

   s    = &argv[ i][ 2];  // skip -I
   path = get_identifier_from_rest_or_next_argument( s, &i, argc, argv);
   [self addToIncludes:path];
   return( i);
}


NSUInteger  parse_trace_options( char *s)
{
   if( ! strcmp( s, "trace-deduplication"))
      return( MulleCppTraceDeduplication);
   if( ! strcmp( s, "trace-include"))
      return( MulleCppTraceInclude);
   if( ! strcmp( s, "trace-search"))
      return( MulleCppTraceSearch);
   return( 0);
}


NSUInteger  parse_debug_options( char *s)
{
   if( ! strcmp( s, "debug-lexer"))
      return( MulleCppDebugLexer);
   if( ! strcmp( s, "debug-token-stream"))
      return( MulleCppDebugTokenStream);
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
   identifier = get_identifier_from_rest_or_next_argument( s, &i, argc, argv);
   [self removeMacroForKey:identifier];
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


@implementation MulleCpp( Dump)

static void   dump_object( FILE *fp, id obj, char *title)
{
   NSArray    *paths;

   if( title)
      fputs( title, fp);
   fputs( [[obj description] UTF8String], fp);
   putc( '\n', fp);
}


static void   dump_bool( FILE *fp, BOOL flag, char *title)
{
   NSArray    *paths;

   if( title)
      fputs( title, fp);
   fputs( flag ? "YES" : "NO", fp);
   putc( '\n', fp);
}


static void   dump_patharray( FILE *fp, NSArray *array, char *title)
{
   NSArray    *paths;

   paths = [array prettyPathArray];
   dump_object( fp, paths, title);
}



- (void) dumpToFILE:(FILE *) fp
            options:(NSUInteger) options
{
   NSArray    *paths;

   @autoreleasepool
   {
      if( options & MulleCppDumpSystemIncludes)
      {
         dump_patharray( fp,
                         [self systemIncludes],
                         (options & MulleCppDumpTitled)
                           ? "systemIncludes     : "
                           : NULL);
      }
      if( options & MulleCppDumpIncludes)
      {
         dump_patharray( fp,
                         [self includes],
                         (options & MulleCppDumpTitled)
                           ? "includes           : "
                           : NULL);
      }
      if( options & MulleCppDumpQuoteIncludes)
      {
         dump_patharray( fp,
                         [self quoteIncludes],
                         (options & MulleCppDumpTitled)
                           ? "quoteIncludes      : "
                           : NULL);
      }
      if( options & MulleCppDumpDefinitions)
      {
         dump_object( fp,
                      _macros,
                      (options & MulleCppDumpTitled)
                        ? "definitions        : "
                        : NULL);
      }
      if( options & MulleCppDumpSysroot)
      {
         dump_object( fp,
                      _sysroot,
                     (options & MulleCppDumpTitled)
                        ? "sysroot            : "
                        : NULL);
      }

      if( options & MulleCppDumpFlags)
      {
         dump_bool( fp,
                    _dumpingHeaderPaths,
                    (options & MulleCppDumpTitled)
                        ? "dumpingHeaderPaths : "
                        : NULL);
      }
   }
}


- (void) dump
{
   [self dumpToFILE:stderr
            options:-1];
}

@end



int  main( int argc, char *argv[])
{
   BOOL                 outputTokenFile;
   BOOL                 flattenFiles;
   BOOL                 flattenContinuations;
   BOOL                 countIdentifiers;
   char                 *s;
   int                  i;
   int                  rval;
   MulleCpp             *cpp;
   MulleCppSourceFile   *sourceFile;
   MulleCppTokenFile    *tokenFile;
   NSData               *data;
   NSString             *input;
   NSString             *tokenFilePath;
   NSString             *name;
   NSUInteger           debugOptions;
   NSUInteger           dumpOptions;
   NSUInteger           traceOptions;
   NSUInteger           value;

   cpp = [MulleCpp object];

   dumpOptions          = 0;
   debugOptions         = 0;
   traceOptions         = 0;
   i                    = 0;
   outputTokenFile      = NO;
   flattenFiles         = NO;
   flattenContinuations = NO;
   countIdentifiers     = NO;
   tokenFilePath        = nil;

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

#ifdef MULLE_TEST
         case '$' :
            if( ! strcmp( s, "$pretty"))
            {
               printf( "%s\n", [[@"/home/foo.h" prettyPath] UTF8String]);
               return( 0);
            }
            if( ! strcmp( s, "$octal"))
            {
               printf( "%s\n", [[@"foo\007bar" octalEscapedString] UTF8String]);
               return( 0);
            }
#endif
         case 'c' :
            if( ! strcmp( argv[ i], "--count-identifiers"))
            {
               countIdentifiers = YES;
               continue;
            }
            break;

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

         case 'f' :
            if( ! strcmp( argv[ i], "--flatten"))
            {
               flattenFiles = YES;
               continue;
            }

            if( ! strcmp( argv[ i], "--flatten-continuations"))
            {
               flattenFiles         = YES;
               flattenContinuations = YES;
               continue;
            }
            break;

         case 't' :
            value = parse_trace_options( s);
            if( value)
            {
               traceOptions |= value;
               continue;
            }
            break;

         case 'w' :
            if( ! strcmp( argv[ i], "--write-token-file"))
            {
               outputTokenFile = YES;
               continue;
            }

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
      if( i == argc)
         return( 0);
   }


   // must be set now, otherwise its too late , when sourceFileNamed:
   // executes and copies the flag

   if( debugOptions & MulleCppDebugLexer)
      [cpp setDebugLexer:YES];

   [cpp setTraceFlags:traceOptions];

   //
   // We are not parsing stdin, since it can't be memory mapped.
   // Supporting stdin will also lead to the desire of wanting pipe behaviour.
   // We can keep the preprocessor much simpler by just looking at memory
   // mapped files. If we ever need stdin, we slurp it in unto EOF and then
   // start the lex. Or demand page somehow (LOL)
   //
   sourceFile = nil;
   if( i < argc)
   {
      s     = argv[ i];
      if( strcmp( s, "-"))
      {
         input = [[NSFileManager defaultManager] stringWithFileSystemRepresentation:s
                                                                             length:-1];
         sourceFile = [cpp sourceFileNamed:input];
         if( ! sourceFile)
         {
            fprintf( stderr, "file \"%s\" not found\n", s);
            exit( 1);
         }
      }
      ++i;
   }

   tokenFile = nil;
   if( i < argc)
   {
      s = argv[ i];
      tokenFilePath = [[NSFileManager defaultManager] stringWithFileSystemRepresentation:s
                                                                                  length:-1];
      if( ! outputTokenFile)
      {
         tokenFile = [MulleCppTokenFile objectWithPath:tokenFilePath];
         if( ! tokenFile)
         {
            fprintf( stderr, "file \"%s\" not found\n", s);
            exit( 1);
         }
      }
      ++i;
   }

   if( i != argc)
      usage( "Superflous parameter %s", argv[ i]);

   if( ! sourceFile)
   {
      sourceFile = [[[MulleCppSourceFile alloc] initWithStandardInput] autorelease];
      [sourceFile setCpp:cpp];
   }

   if( debugOptions & MulleCppDebugTokenStream)
      return( [MulleCppTokenScanner scanTokenStream:[sourceFile data]]);

   if( countIdentifiers)
      return( [Preprocessor collectIdentifiers:sourceFile
                                  outputToFILE:stdout]);
   if( flattenFiles)
      return( [Preprocessor flattenSourceFile:sourceFile
                         flattenContinuations:flattenContinuations
                                 outputToFILE:stdout]);
   return( [Preprocessor preprocessSourceFile:sourceFile
                                 outputToFILE:stdout]);
}
