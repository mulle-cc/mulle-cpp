#import "import.h"


enum
{
   MulleCppDebugTokens         = 0x01,
   MulleCppDebugTokenStream    = 0x02,
   MulleCppDebugTokenFile      = 0x04
};

enum
{
   MulleCppDumpTitled          = 0x001,

   MulleCppDumpDefinitions     = 0x002,
   MulleCppDumpBuiltinIncludes = 0x004,
   MulleCppDumpQuoteIncludes   = 0x008,
   MulleCppDumpSystemIncludes  = 0x010,
   MulleCppDumpIncludes        = 0x020,
   MulleCppDumpSysroot         = 0x040,
   MulleCppDumpFlags           = 0x080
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
