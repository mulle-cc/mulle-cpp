#import "import.h"

struct lexer_token;



//
// Reconstitute a source file from token stream printed by MulleCppTokenPrinter
// The resulting file must be identical to the original.
// Useful for testing
//
@interface MulleCppTokenScanner : NSObject

+ (BOOL) scanTokenStream:(NSData *) data;

@end
