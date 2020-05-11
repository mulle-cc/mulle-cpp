#import "import.h"

struct lexer_token;


@interface MulleCppTokenPrinter : NSObject

+ (void) printToken:(struct lexer_token *) t;

@end
