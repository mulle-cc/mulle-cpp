#import "MulleCpp+Lexer.h"

#import "MulleCppTokenFile.h"

#import "import-private.h"

#include "lexer.h"
#include "lexer-filecomposer.h"
#include "lexer-file.h"


@implementation MulleCpp( Lexer)

void  *nop( void *self, uint32_t _cmd, void *_param)
{
   return( 0);
}


- (void) setupLexer:(struct lexer *) lexer
           withData:(NSData *) data
{
   IMP   imp;
   SEL   action;
   id    target;

   lexer_init( lexer, [data bytes], [data length]);

   target = [self target];
   action = [self action];
   imp    = [target methodForSelector:action];
   if( ! imp)
      imp = (IMP) nop;

   lexer_set_output( lexer, (lexer_outputcallback *) imp, target, action);
}


- (void) teardownLexer:(struct lexer *) lexer
{
   lexer_done( lexer);
}


- (int) lexSourceFile:(MulleCppSourceFile *) file
            tokenFile:(MulleCppTokenFile *) tokenFile
{
   struct lexer   lexer;
   int            rval;
   NSData         *data;

   if( ! tokenFile)
      return( [self lexSourceFile:file]);

   data = [file data];
   [self setupLexer:&lexer
           withData:data];
   rval = lexer_file_readloop( [tokenFile lexerFile], &lexer);
   [self teardownLexer:&lexer];
   return( rval);
}


- (int) lexSourceFile:(MulleCppSourceFile *) file
{
   struct lexer   lexer;
   int            rval;
   NSData         *data;

   data = [file data];
   [self setupLexer:&lexer
           withData:data];
   rval = lexer_loop( &lexer);;
   [self teardownLexer:&lexer];
   return( rval);
}


- (int) lexSourceFile:(MulleCppSourceFile *) file
  outputTokenFilePath:(NSString *) path
{
   struct lexer_filecomposer  composer;
   struct lexer_fileheader    header;
   ptrdiff_t                  source_size;
   int                        type;
   int                        rval;
   char                       *name;
   struct lexer               lexer;
   char                       *filename;
   NSData                     *data;

   data = [file data];
   [self setupLexer:&lexer
           withData:data];
   source_size = lexer.file_end - lexer.file_start;

   type= 32;
   if( source_size < 0x10000)
      type = 16;
   else
      if( source_size >= 0x100000000L)
         type = 64;

   _lexer_filecomposer_init( &composer, source_size / 4, type, NULL);
   _lexer_fileheader_init( &header, source_size, type, &composer);

   rval = lexer_filecomposer_loop( &composer, &lexer);
   if( ! rval)
   {
      filename = [[NSFileManager defaultManager] fileSystemRepresentationWithPath:path];

      rval = lexer_filecomposer_write( &composer, &header, filename);
   }

   lexer_fileheader_done( &header);
   lexer_filecomposer_done( &composer);

   [self teardownLexer:&lexer];

   return( rval);
}

@end
