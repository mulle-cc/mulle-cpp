#import "import.h"


enum
{
   MulleCppProduceCommentTokens = 0x01
};


enum
{
   MulleCppDebugTokens         = 0x01,
   MulleCppDebugTokenstream    = 0x02
};

enum
{
   MulleCppDumpTitled          = 0x01,

   MulleCppDumpDefinitions     = 0x02,
   MulleCppDumpBuiltinIncludes = 0x04,
   MulleCppDumpQuoteIncludes   = 0x08,
   MulleCppDumpSystemIncludes  = 0x10,
   MulleCppDumpIncludes        = 0x20,
   MulleCppDumpSysroot         = 0x40,
   MulleCppDumpFlags           = 0x80
};


@class MulleCppFile;

//
// What desired is:
//    Parse a source file. Get all the included files to grab needed
//    types, inline functions, definitions etc.
//    Create AST for include files
//    Create a source AST.
//    Traverse the source AST only (??) for rewriting code.
//    Traverse the complete AST for producing C code.
//    Output C code into stdout or a file, and pipe it into cc (or tcc)
//
@interface MulleCpp : NSObject
{
   NSMutableDictionary   *_definitions;
   NSMutableDictionary   *_includedFiles;
   NSMutableDictionary   *_importedFiles;   // also #pragma once
   MulleCppFile          *_sourceFile;
}

@property( retain, container) NSMutableArray    *includes;
@property( retain, container) NSMutableArray    *quoteIncludes;
@property( retain, container) NSMutableArray    *systemIncludes;
@property( retain, container) NSMutableArray    *builtinIncludes;

@property( copy) NSString                       *sysroot;

@property( assign) id                           target;
@property( assign) SEL                          action;

@property( assign, getter=isDumpingHeaderPaths) BOOL  dumpingHeaderPaths;

/* setup */
- (void) define:(NSString *) identifier
          value:(NSString *) value;

- (void) undefine:(NSString *) identifier;

- (void) dump;
- (void) dumpToFILE:(FILE *) fp
            options:(NSUInteger) options;

- (void) setSourceFile:(MulleCppFile *) file;
- (MulleCppFile *) includeFileAtPath:(NSString *) filepath;

// may return nil, if already imported (or marked as pragma)
- (MulleCppFile *) importFileAtPath:(NSString *) filepath;

- (void) pragmaOnceFile:(MulleCppFile *) file;

/* parse */

@end
