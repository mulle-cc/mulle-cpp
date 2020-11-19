//
//  Preprocessor.m
//  mulle-cpp
//
//  Copyright (c) 2020 Nat! - Mulle kybernetiK.
//  Copyright (c) 2020 Codeon GmbH.
//  All rights reserved.
//
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//
//  Redistributions of source code must retain the above copyright notice, this
//  list of conditions and the following disclaimer.
//
//  Redistributions in binary form must reproduce the above copyright notice,
//  this list of conditions and the following disclaimer in the documentation
//  and/or other materials provided with the distribution.
//
//  Neither the name of Mulle kybernetiK nor the names of its contributors
//  may be used to endorse or promote products derived from this software
//  without specific prior written permission.
//
//  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
//  AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
//  IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
//  ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
//  LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
//  CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
//  SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
//  INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
//  CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
//  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
//  POSSIBILITY OF SUCH DAMAGE.
//
#import "Preprocessor.h"

#import "import-private.h"

#import "NSString+PrettyPath.h"
#import "NSString+OctalEscape.h"


static void   reportException( NSException *exception,
                               MulleCppSourceFile *sourceFile)
{
   NSArray       *infos;
   NSDictionary  *info;

   fprintf( stderr, "%s\n", [[exception description] UTF8String]);

   infos = [sourceFile stacktraceInfos];
   for( info in infos)
      fprintf( stderr, "%s\n", [[info description] UTF8String]);
}


@implementation MulleCppTranslationUnit( RoverHack)

- (void) setTokenRover:(NSEnumerator *) rover
{
   assert( ! rover || ! _tokenRover);
   _tokenRover = [rover retain];
}


- (NSString *) path
{
   return( [self filename]);
}

@end


enum include_type
{
   is_normal,
   is_import,
   is_next
};


static void   flatten_include_import_next( MulleCpp *cpp,
                                           MulleCppSourceFile *sourceFile,
                                           NSEnumerator *rover,
                                           enum include_type includetype)
{
   BOOL                      isLozenge;
   id                        filename;
   lexer_opcode_t            opcode;
   MulleCppHeaderFile        *file;
   MulleCppToken             *t;
   MulleCppTranslationUnit   *tu;

   // parse isLozengege string manually...
   while( t = [rover nextObject])
      if( ! [t isSpace])
         break;

   isLozenge = NO;
   opcode    =  [t opcode];
   filename  = nil;

   switch( opcode)
   {
   case lexer_string :
      filename  = [t object];
      break;

   case lexer_lt :
      isLozenge = YES;
      filename  = [NSMutableString string];

      while( t = [rover nextObject])
      {
         if( [t opcode] == lexer_gt)
            break;
         [filename appendString:[t description]];
      }

      if( ! t)
         [NSException raise:MulleCppSyntaxException
                     format:@"closing '>' expected"];
      break;
   }

   if( ! [filename length])
      [NSException raise:MulleCppSyntaxException
         format:@"filename expected after #%s",
               is_import ? "import" : "include"];

   while( t = [rover nextObject])
      if( ! [t isSpace])
         [NSException raise:MulleCppSyntaxException
                     format:@"unexpected input after filename of #%s",
                                 is_import ? "import" : "include"];

   tu = [cpp currentTranslationUnit];
   if( isLozenge)
   {
      switch( includetype)
      {
      case is_normal : file = [self includeLozengeFileNamed:filename]; break;
      case is_import : file = [self importLozengeFileNamed:filename]; break;
      case is_next   : file = [self includeNextLozengeFileNamed:filename]; break;
      }
   }
   else
   {
      switch( includetype)
      {
      case is_normal : file = [self includeQuoteFileNamed:filename]; break;
      case is_import : file = [self importQuoteFileNamed:filename]; break;
      case is_next   : file = [self includeNextQuoteFileNamed:filename]; break;
      }
   }

   if( file)
   {
      // push new translation unit!!
      // when the _tokenRover is popped will send didIncludeFile
      if( [tu isSystemHeader])
         [file setSystemHeader:YES];
      [cpp translationUnit:tu
           willIncludeFile:file];

      [tu setTokenRover:file];
      [cpp setCurrentTranslationUnit:tu];
      [file setTokenizesWhitespaceAndComments:[tu tokenizesWhitespaceAndComments]];
   }
}


@implementation Preprocessor

static void   sync_newlines( Preprocessor *self,
                             MulleCpp *cpp,
                             NSUInteger suppressedNewlines,
                             FILE *fp)
{
   if( suppressedNewlines <= 4)
   {
      fputs( &"\n\n\n\n"[ 4 - suppressedNewlines], fp);
      return;
   }

   fprintf( fp, "# %lu \"%s\"\n",
                (unsigned long) [[cpp currentTranslationUnit] line],
                [[self filename] UTF8String]);

}



//
// Collect count of all identifiers account, output sorted by frequency
//
struct key_value
{
   NSString   *key;
   NSNumber   *value;
};


static int    key_value_compare(const void *p_a, const void *p_b)
{
   struct key_value     *a = (void *) p_a;
   struct key_value     *b = (void *) p_b;
   NSComparisonResult   result;

   result = -[a->value compare:b->value];
   if( result == NSOrderedSame)
      result = [a->key compare:b->key];
   return( result);
}


static void   output_statistics( NSDictionary *stats, FILE *fp)
{
   NSUInteger          n;
   struct key_value   *p;
   struct key_value   *sentinel;
   struct key_value   *space;
   NSString           *key;

   n     = [stats count];
   space = [[NSMutableData dataWithLength:sizeof( struct key_value) * n] mutableBytes];
   p     = space;

   for( key in stats)
   {
      p->key   = key;
      p->value = [stats :key];
      ++p;
   }

   qsort( space, n, sizeof( struct key_value), key_value_compare);

   p        = space;
   sentinel = &space[ n];
   while( p < sentinel)
   {
      printf( "%ld : %s\n", [p->value longValue], [p->key UTF8String]);
      ++p;
   }
}


+ (int) collectIdentifiers:(MulleCppSourceFile *) sourceFile
              outputToFILE:(FILE *) fp
{
   int                   rval;
   MulleCpp              *cpp;
   MulleCppToken         *token;
   NSUInteger            errors;
   NSMutableDictionary   *stats;
   NSNumber              *count;
   NSNumber              *one;
   NSString              *key;
   NSString              *name;
   NSInteger             runsToGC;
   NSAutoreleasePool     *pool;

   cpp   = [sourceFile cpp];

   [cpp setTokenizesWhitespaceAndComments:NO];
   [sourceFile setTokenizesWhitespaceAndComments:NO];

   stats     = [NSMutableDictionary dictionary];
   one      = @1;
   runsToGC = 256;

   pool = [NSAutoreleasePool new];
   {
recover:
      @try
      {
         while( token = [sourceFile nextObject])
         {
            if( ! --runsToGC)
            {
               runsToGC = 256;
               [pool mulleReleaseAllObjects];
            }

            if( ! [token isIdentifier])
               continue;

            key   = [token object];
            count = [stats :key];
            if( ! count)
               count = one;
            else
               count = @( [count integerValue] + 1);
            [stats setObject:count
                        forKey:key];
         }
      }

      @catch( NSException *exception)
      {
         //reportException( exception, sourceFile);
         errors++;

         name = [exception name];
         // ignore file not found too
         if( [name isEqualToString:MulleCppSyntaxException] ||
             [name isEqualToString:MulleCppDivisionByZeroException] ||
             [name isEqualToString:MulleCppFileNotFoundException] ||
             [name isEqualToString:MulleCppErrorDirectiveException])
         {
            // do some clever stuff
            goto recover;
         }

         //  MulleCppErrorDirectiveException is fatal as well

         [exception raise];  // rethrow for now
      }
   }

   [pool release];

   output_statistics( stats, fp);

   [MulleCppFile printStatisticsToFILE:stderr];
   return( errors ? 1 : 0);
}


//
// Flattening means that all include and imports are resolved but no
// other preprocessing is done.
//
+ (int) flattenSourceFile:(MulleCppSourceFile *) sourceFile
     flattenContinuations:(BOOL) flattenContinuations
             outputToFILE:(FILE *) fp
{
   BOOL             handled;
   BOOL             outputTokenFile;
   int              i;
   int              rval;
   lexer_opcode_t   opcode;
   lexer_opcode_t   prev_opcode;
   MulleCpp         *cpp;
   MulleCppToken    *t;
   MulleCppToken    *token;
   NSEnumerator     *rover;
   NSMutableArray   *lineTokens;
   NSString         *name;
   NSUInteger       line;
   Preprocessor     *delegate;
   NSUInteger       n;

   cpp = [sourceFile cpp];
   assert( cpp);

   [cpp setTokenizesWhitespaceAndComments:YES];

   // delegate must be set before translationUnit:willIncludeFile: hitsq
   delegate = [Preprocessor object];
   [delegate setFile:fp];
   [cpp setDelegate:delegate];

   // superflous IMO
   [sourceFile setDebugLexer:[cpp debugLexer]];

   // key difference to preprocess!
   [sourceFile setHandlesDirectives:NO];
   [cpp translationUnit:nil
        willIncludeFile:sourceFile];

   delegate->_suppressedNewlines = 0;
   lineTokens                    = [NSMutableArray array];

   // TODO: move flattenContinuations into its own loop
   @try
   {
      while( token = [sourceFile nextObject])
      {
shortcut:
         opcode = [token opcode];
         if( opcode == lexer_cpp)
         {
            // if the directive is an #include or an #import do it
            @autoreleasepool
            {
               do
               {
                  [lineTokens mulleAddRetainedObject:[token copy]];
                  token = [sourceFile nextObject];
               }
               while( token && ! [token isNewline]);

               // parse # [space]* <directive>
               rover = [lineTokens objectEnumerator];
               [rover nextObject]; // '#'
               while( t = [rover nextObject])
                  if( ! [t isSpace])
                     break;

               // switch on <directive>
               handled = NO;
               if( [t isIdentifier])
               {
                  name = [t object];
                  if( [name isEqualToString:@"include"])
                  {
                     handled = YES;
                     flatten_include_import_next( cpp, sourceFile, rover, is_include);
                  }
                  else
                     if( [name isEqualToString:@"import"])
                     {
                        handled = YES;
                        flatten_include_import_next( cpp, sourceFile, rover, is_import);
                     }
                     else
                        if( [name isEqualToString:@"include"])
                        {
                           handled = YES;
                           flatten_include_import_next( cpp, sourceFile, rover, is_next);
                        }
               }

               if( handled)
               {
                  NSCParameterAssert( [token isNewline]);

                  // for a handled token, we want to not emit the linefeed
                  // but there could actually be multiple linefeeds in the
                  // token, in which case we up the suppressor and replace
                  // the token with a single linefeed
                  n = [token numberOfNewlines];
                  if( flattenContinuations && n > 1)
                  {
                     delegate->_suppressedNewlines += n - 1;
                     // reduce to single newline
                     token = [[MulleCppSingleNewlineToken new] autorelease];
                  }
                  else
                  {
                     while( --n)
                        fputc( '\n', fp);
                     token = nil;
                  }
               }
               else
               {
                  // unhandled directive, just print the whole line
                  // and keep the trailing token which is a linefeed (as is)
                  if( flattenContinuations)
                  {
                     for( t in lineTokens)
                     {
                        delegate->_suppressedNewlines += [t fputs:fp];
                        // can't happen as that's in "token"
                        assert( ! [t isNewline]);
                     }
                  }
                  else
                     for( t in lineTokens)
                        [t fputsRaw:fp];
               }

               [lineTokens removeAllObjects];
            }
         }
         //fprintf( stderr, "***%s***\n", [[token debugDescription] UTF8String]);

         if( flattenContinuations)
         {
            delegate->_suppressedNewlines += [token fputs:fp];
            if( delegate->_suppressedNewlines && [token isNewline])
            {
               // it's kinda sad to output linefeeds at the bottom, if
               // an EOF is coming up anyway, so check this
               token = [sourceFile nextObject];
               if( token)
               {
                  sync_newlines( delegate, cpp, delegate->_suppressedNewlines, fp);
                  delegate->_suppressedNewlines = 0;
               }
               goto shortcut;
            }
         }
         else
            [token fputsRaw:fp];
      }
   }
   @catch( NSException *exception)
   {
      reportException( exception, sourceFile);
      [exception raise];
   }
   [cpp setDelegate:nil];

   return( 0);
}


// TODO: split this up into a class and an instance method, as the
//       delegate stuff is clumsy

// the ususal cc -E preprocessing step. Because there are no
// builtin definitions, the result is not the same as what the
// system compiler produces. It should be the same semantically
// though not 100% identical due to spacing differences, if you
// feed it the values from cc -E -dM < -
//
// During preprocessing, tokens are removed from the input stream. These
// contain (necessarily) at least a newline and possibly more due to con
// tinuations:
// e.g.
//    #define FOO   \
//                foo
//
// As they don't appear in the token stream, the preprocessor needs to
// constantly compare the lexers (true) line information with the assumed line
// and if there is a difference call sync_newlines to emit missing newlines
// or #line information.
//
+ (int) preprocessSourceFile:(MulleCppSourceFile *) sourceFile
                outputToFILE:(FILE *) fp
{
   BOOL             outputTokenFile;
   int              i;
   int              rval;
   lexer_opcode_t   opcode;
   lexer_opcode_t   prev_opcode;
   MulleCpp         *cpp;
   MulleCppToken    *token;
   NSString         *name;
   NSUInteger       errors;
   Preprocessor     *delegate;

   errors = 0;

   cpp = [sourceFile cpp];
   assert( cpp);

   // delegate must be set before translationUnit:willIncludeFile: hitsq
   delegate = [Preprocessor object];
   [delegate setFile:fp];
   [cpp setDelegate:delegate];

   [sourceFile setDebugLexer:[cpp debugLexer]];
   [cpp translationUnit:nil
        willIncludeFile:sourceFile];


/*
 * https://gcc.gnu.org/onlinedocs/cpp/Preprocessor-Output.html#Preprocessor-Output
 * This is was is printed when you cc -E a x.c file containing #include "x.h"
 * Notice, that the included file is only shown being opened not
 * being closed. The file that one returns to is being shown
 * though.
 * MEMO: We don't have to support flag '4'
 *       I don't think we need built-in and command-line.
# 1 "x.c"
# 1 "<built-in>" 1
# 1 "<built-in>" 3
# 362 "<built-in>" 3
# 1 "<command line>" 1
# 1 "<built-in>" 2
# 1 "x.c" 2
# 1 "./x.h" 1
# 2 "x.c" 2

 * When we use a system include cc -E -isystem /tmp x.c containing #include <x.h>

# 1 "x.c"
# 1 "x.c" 2
# 1 "/tmp/x.h" 1 3
# 2 "x.c" 2
*/
   goto start;

recover:
   opcode = lexer_unknown;

   while( token = [sourceFile nextObject])
   {
      opcode = [token opcode];
      switch( opcode)
      {
      case lexer_newline           :
         sync_newlines( delegate, cpp, 1, fp);
         goto start;
      }
   }

start:
   delegate->_suppressedNewlines = 0;
   @try
   {
      while( token = [sourceFile nextObject])
      {
shortcut:
         prev_opcode = opcode;
         opcode      = [token opcode];
         switch( opcode)
         {
         case lexer_eol_comment       :
            delegate->_suppressedNewlines += [(MulleCppMultilineCommentToken *) token numberOfNewlines];
            continue;

         case lexer_multiline_comment :
            putchar( ' ');
            delegate->_suppressedNewlines += [(MulleCppMultilineCommentToken *) token numberOfExtraNewlines];
            continue;

         case lexer_whitespace :
            if( prev_opcode == lexer_newline)
               delegate->_suppressedNewlines += [token fputs:fp];
            else
            {
               putchar( ' ');
               delegate->_suppressedNewlines += [(MulleCppMultilineCommentToken *) token numberOfNewlines];
            }
            break;

         case lexer_newline :
            delegate->_suppressedNewlines += [token fputs:fp];
            if( delegate->_suppressedNewlines)
            {
               // it's kinda sad to output linefeeds at the bottom, if
               // an EOF is coming up anyway, so check this
               token = [sourceFile nextObject];
               if( token)
               {
                  sync_newlines( delegate, cpp, delegate->_suppressedNewlines, fp);
                  delegate->_suppressedNewlines = 0;
               }
               goto shortcut;
            }
            break;

         default :
            delegate->_suppressedNewlines += [token fputs:fp];
         }
      }
   }
   @catch( NSException *exception)
   {
      reportException( exception, sourceFile);
      errors++;

      name = [exception name];
      if( [name isEqualToString:MulleCppSyntaxException] ||
          [name isEqualToString:MulleCppDivisionByZeroException])
      {
         // do some clever stuff
         goto recover;
      }

      //  MulleCppErrorDirectiveException is fatal as well

      [exception raise];  // rethrow for now
   }
   [cpp setDelegate:nil];

   return( errors ? 1 : 0);
}

@end


@implementation Preprocessor ( MulleCppDelegate)

- (void)     cpp:(MulleCpp *) cpp
 translationUnit:(MulleCppTranslationUnit *) tu
 willIncludeFile:(MulleCppFile *) file
{
   NSString   *s;

   assert( _file);

   s = [[[file path] prettyPath] octalEscapedString];
   if( ! s)
      s = @"???";
   [self setFilename:s];

   fprintf( _file, "# %lu \"%s\"", (unsigned long) [file line],
                                   [s UTF8String]);
   if( tu)
      fputs( " 1", _file);
   if( [file isSystemHeader])
      fputs( " 3", _file);

   putc( '\n', _file);
}


- (void)     cpp:(MulleCpp *) cpp
 translationUnit:(MulleCppTranslationUnit *) tu
  didIncludeFile:(MulleCppFile *) file
{
   NSString   *s;


   s = [[[tu path] prettyPath] octalEscapedString];
   if( ! s)
      s = @"???";
   [self setFilename:s];

   fprintf( _file, "# %lu \"%s\"", (unsigned long) [tu line],
                                   [s UTF8String]);
   if( tu)
      fputs( " 2", _file);
   if( [tu isSystemHeader])
      fputs( " 3", _file);
   putc( '\n', _file);
}


- (void)     cpp:(MulleCpp *) cpp
translationUnitDidHandleDirective:(MulleCppTranslationUnit *) tu
{
   NSUInteger   start;
   NSUInteger   end;

   start = [tu lastDirectiveLine];
   assert( start);
   end   = [tu line];
   assert( end >= start); // == can happen when '#' <EOF> is encountered
   self->_suppressedNewlines += end - start;
}

@end
