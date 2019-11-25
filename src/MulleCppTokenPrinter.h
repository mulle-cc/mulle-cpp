#import "import.h"

struct parser_token;


@interface MulleCppTokenPrinter : NSObject

+ (void) printToken:(struct parser_token *) t;

@end
