#import "MulleCpp.h"

@class MulleCppSourceFile;
@class MulleCppTokenFile;


@interface MulleCpp( Lexer)

- (int) lexSourceFile:(MulleCppSourceFile *) file
            tokenFile:(MulleCppTokenFile *) tokenFile;
- (int) lexSourceFile:(MulleCppSourceFile *) file;

- (int) lexSourceFile:(MulleCppSourceFile *) file
  outputTokenFilePath:(NSString *) path;

 @end
