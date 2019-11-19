#import "import.h"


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

@interface MulleCpp : NSObject
{
   NSMutableDictionary   *_definitions;
}

@property( retain, container) NSArray    *includes;
@property( retain, container) NSArray    *quoteIncludes;
@property( retain, container) NSArray    *systemIncludes;
@property( retain, container) NSArray    *builtinIncludes;

@property( copy) NSString                *sysroot;

@property( assign, getter=isDumpingHeaderPaths) BOOL  dumpingHeaderPaths;

- (void) define:(NSString *) identifier
          value:(NSString *) value;

- (void) undefine:(NSString *) identifier;

- (void) dump;
- (void) dumpToFILE:(FILE *) fp
            options:(NSUInteger) options;

@end
