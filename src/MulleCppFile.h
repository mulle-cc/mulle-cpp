#import "import.h"


@class MulleCpp;

//
// the input file and every header has it's own cpp container
//
@interface MulleCppFile : NSObject
{
   NSData    *_data;
}

@property( getter=isConservingComments) BOOL  conservingComments;
@property( assign) MulleCpp *                 cpp;
@property( copy) NSString *                   path;


- (NSData *) data;

- (instancetype) initWithData:(NSData *) data
                         path:(NSString *) path;

- (instancetype) initWithPath:(NSString *) path;

@end