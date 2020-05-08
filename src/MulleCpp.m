#import "MulleCpp.h"

#import "import-private.h"

#import "MulleCppFile.h"

#include "mulle-bitoperations.h"

#include <stdalign.h>
#include <setjmp.h>


@implementation MulleCpp : NSObject

- (id) init
{
   _sysroot         = @"";

   _definitions     = [NSMutableDictionary new];
   _includedFiles   = [NSMutableDictionary new];
   _importedFiles   = [NSMutableDictionary new];

   _builtinIncludes = [NSMutableArray new];
   _includes        = [NSMutableArray new];
   _quoteIncludes   = [NSMutableArray new];
   _systemIncludes  = [NSMutableArray new];

   return( self);
}


- (void) dealloc
{
   [_sourceFile release];
   [_definitions release];
   [_includedFiles release];
   [_importedFiles release];
   [super dealloc];
}


- (void) define:(NSString *) identifier
          value:(NSString *) value
{
   // on the command line this is harmless
   [_definitions setObject:value
                    forKey:identifier];
}


- (void) undefine:(NSString *) identifier
{
   [_definitions removeObjectForKey:identifier];
}


- (void) setSourceFile:(MulleCppFile *) file
{
   assert( ! _sourceFile);
   _sourceFile = [file retain];
}


- (MulleCppFile *) includeFileAtPath:(NSString *) path
{
   MulleCppFile   *file;

   file = [_includedFiles objectForKey:path];
   if( ! file)
   {
      file = [[[MulleCppFile alloc] initWithPath:path] autorelease];
      [_includedFiles setObject:file
                        forKey:path];
   }
   return( file);
}


- (MulleCppFile *) importFileAtPath:(NSString *) path
{
   MulleCppFile   *file;

   file = [_importedFiles objectForKey:path];
   if( file)
      return( nil);

   file = [[[MulleCppFile alloc] initWithPath:path] autorelease];
   [_importedFiles setObject:file
                      forKey:path];
   return( file);
}


- (void) pragmaOnceFile:(MulleCppFile *) file
{
   NSString  *path;

   path = [file path];
   if( [_includedFiles objectForKey:path])
   {
      [_importedFiles setObject:file
                         forKey:path];
      [_includedFiles removeObjectForKey:path];
   }
}


- (void) dumpToFILE:(FILE *) fp
            options:(NSUInteger) options
{
   if( options & MulleCppDumpBuiltinIncludes)
   {
      if( options & MulleCppDumpTitled)
         fprintf( fp, "builtinIncludes    : ");
      fprintf( fp, "%s\n", [[_builtinIncludes description] UTF8String]);
   }
   if( options & MulleCppDumpSystemIncludes)
   {
      if( options & MulleCppDumpTitled)
         fprintf( fp, "systemIncludes     : ");
      fprintf( fp, "%s\n", [[_systemIncludes description] UTF8String]);
   }
   if( options & MulleCppDumpIncludes)
   {
      if( options & MulleCppDumpTitled)
         fprintf( fp, "includes           : ");
      fprintf( fp, "%s\n", [[_includes description] UTF8String]);
   }
   if( options & MulleCppDumpQuoteIncludes)
   {
      if( options & MulleCppDumpTitled)
         fprintf( fp, "quoteIncludes      : ");
      fprintf( fp, "%s\n", [[_quoteIncludes description] UTF8String]);
   }
   if( options & MulleCppDumpDefinitions)
   {
      if( options & MulleCppDumpTitled)
         fprintf( fp, "definitions        : ");
      fprintf( fp, "%s\n", [[_definitions description] UTF8String]);
   }
   if( options & MulleCppDumpSysroot)
   {
      if( options & MulleCppDumpTitled)
         fprintf( fp, "sysroot            : ");
      fprintf( fp, "\"%s\"\n", [[_sysroot description] UTF8String]);
   }
   if( options & MulleCppDumpFlags)
   {
      if( options & MulleCppDumpTitled)
         fprintf( fp, "dumpingHeaderPaths : ");
      fprintf( fp, "%s\n", _dumpingHeaderPaths ? "YES" : "NO");
   }
}


- (void) dump
{
   [self dumpToFILE:stderr
            options:-1];
}


@end

