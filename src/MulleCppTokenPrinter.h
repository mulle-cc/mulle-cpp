#import "import.h"

struct lexer_token;


//
// print tokens into a simple line-oriented format, that's readable
//
@interface MulleCppTokenPrinter : NSObject

+ (void) printToken:(struct lexer_token *) t;

@end
