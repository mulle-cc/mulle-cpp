#import "MulleCppFile.h"

//
// the input file and every header has it's own cpp container
//
@interface MulleCppSourceFile : MulleCppFile

@property( getter=isConservingComments) BOOL  conservingComments;

@end