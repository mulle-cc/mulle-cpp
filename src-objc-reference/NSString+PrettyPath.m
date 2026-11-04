//
//  NSString+PrettyPath.m
//  MulleCPreprocessor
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
#import "NSString+PrettyPath.h"

#import "import-private.h"



@implementation NSString ( NSString)

- (NSString *) prettyPathWithOptions:(NSUInteger) options
{
   NSMutableArray   *array;
   NSString         *s;
   NSString         *PWD;
   NSString         *HOME;
   NSUInteger       HOME_len;
   NSUInteger       PWD_len;

   if( ! (options & PrettyPathDontShortenPWD))
   {
      PWD      = [[NSFileManager defaultManager] currentDirectoryPath];
      PWD_len  = [PWD length];

      if( [self hasPrefix:PWD])
      {
         s = [self substringFromIndex:PWD_len];
         if( ! (options & PrettyPathDontPrefixPWD))
            s = [@"${PWD}" stringByAppendingPathComponent:s];
         else
            if( [s hasPrefix:NSFilePathComponentSeparator])
               s = [s substringFromIndex:[NSFilePathComponentSeparator length]];

         return( s);
      }
   }

   if( ! (options & PrettyPathDontPrefixHOME))
   {
      HOME     = NSHomeDirectory();
      HOME_len = [HOME length];

      if( [self hasPrefix:HOME])
      {
         s = [self substringFromIndex:HOME_len];
         s = [@"${HOME}" stringByAppendingPathComponent:s];
         return( s);
      }
   }

   return( self);
}


- (NSString *) prettyPath
{
   return( [self prettyPathWithOptions:PrettyPathDontPrefixPWD]);
}

@end


@implementation NSArray ( PrettyPathArray)

- (NSArray *) prettyPathArrayWithOptions:(NSUInteger) options
{
   NSMutableArray   *array;
   NSString         *path;
   NSString         *s;

   array = [NSMutableArray array];
   for( path in self)
   {
      s = [path prettyPathWithOptions:options];
      [array addObject:s];
   }
   return( array);
}

- (NSArray *) prettyPathArray
{
   return( [self prettyPathArrayWithOptions:PrettyPathDontPrefixPWD]);
}


@end

