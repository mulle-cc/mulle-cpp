//
//  NSString+OctalEscape.m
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
#import "NSString+OctalEscape.h"

#import "import-private.h"

#include <ctype.h>


@implementation NSString ( OctalEscape)

// this will explode up to * 4 length -> \\277
mulle_utf8_t   *MulleUTF8OctalEscape( struct mulle_utf8data src,
                                      mulle_utf8_t *dst)
{
   mulle_utf8_t   c;
   mulle_utf8_t   *s;
   mulle_utf8_t   *p_tmp;
   mulle_utf8_t   *sentinel;
   unsigned int   value;
   mulle_utf8_t   tmp[ 4];

   s        = src.characters;
   sentinel = &s[ src.length];
   while( s < sentinel)
   {
      c = *s++;

      if( isprint( c) && c != '"')
      {
         *dst++ = c;
         continue;
      }

      value = c;
      p_tmp = tmp;
      while( value)
      {
         *p_tmp++ = '0' + (value & 0x7);
         value  >>= 3;
      }

      *dst++ = '\\';
//      *dst++ = '0';  // not true for C string
      while( p_tmp > tmp)
         *dst++ = *--p_tmp;
   }
   return( dst);
}


- (NSString *) octalEscapedString
{
   struct mulle_allocator   *allocator;
   NSUInteger               dst_length;
   NSUInteger               length;
   mulle_utf8_t             *buf;
   mulle_utf8_t             *dst;
   mulle_utf8_t             *s;
   mulle_utf8_t             c;

   length = [self mulleUTF8StringLength];
   if( ! length)
      return( @"");

   allocator = MulleObjCInstanceGetAllocator( self);
   buf       = (mulle_utf8_t *) mulle_allocator_malloc( allocator, length * (4 + 1) + 1);

   // place source in the back of our buffer
   // then quote from the start
   s   = &buf[ length * 4 + 1];
   dst = buf;

   [self mulleGetUTF8Characters:s
                      maxLength:length];
   dst    = MulleUTF8OctalEscape( mulle_utf8data_make( s, length), dst);
   *dst++ = 0;

   dst_length = dst - buf;
   buf        = mulle_allocator_realloc( allocator, buf, dst_length);
   return( [NSString mulleStringWithUTF8CharactersNoCopy:buf
                                                  length:dst_length
                                               allocator:allocator]);
}

@end
