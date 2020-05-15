#import "import.h"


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


enum MulleCppInputType
{
   MulleCppInputIsData,
   MulleCppInputIsFileHandle
};

// The root object representing a preprocessor run.
// Each preprocessed file is represented by MulleCppSourceFile though.
//
@interface MulleCpp : NSObject
{
   NSMutableDictionary      *_definitions;
   id                       _input;
   enum MulleCppInputType   _inputType;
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

/* parse */


@end
