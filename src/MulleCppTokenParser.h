#import "import.h"

struct parser_token;


@interface MulleCppTokenParser : NSObject

// reconstitute source file from token stream,
// useful for testing

+ (BOOL) parseTokenStream:(NSData *) data;

@end
