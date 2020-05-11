#import "MulleCppFile+Lexer.h"

#import "MulleCpp+Lexer.h"

#import "import-private.h"

@implementation MulleCppFile( Lexer)

- (int) lexData
{
   return( [_cpp lexData:_data]);
}

@end
