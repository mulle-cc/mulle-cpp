#import "MulleCpp+Lexer.h"

#import "import-private.h"

#include "lexer.h"


@implementation MulleCpp( Lexer)

void  *nop( void *self, uint32_t _cmd, void *_param)
{
   return( 0);
}


- (int) lexData:(NSData *) data
{
   struct lexer   lexer;
   IMP            imp;
   SEL            action;
   id             target;

   lexer_init( &lexer, [data bytes], [data length]);

   target = [self target];
   action = [self action];
   imp    = [target methodForSelector:action];
   if( ! imp)
      imp = (IMP) nop;
   lexer_set_output( &lexer, (lexer_outputcallback *) imp, target, action);
   return( lexer_loop( &lexer));
}

@end
