

#ifndef mulle_bitoperations_h__
# error "#include mulle_bitoperations.h before lexer-private.h"
#endif
/*
 *
 */
// 0x0D  00001101  // CR
// 0x0A  00001010  // LF
// 0x09  00001001  // TAB
// 0x20  00100000  // ' '
// 0x22  00100010  // '"'
// 0x27  00100111  // '\''
// 0x2F  00101111  // '/'
// ideas:
// if 0xD0 matches anything it isn't interesting except '\\'

// 0x5C  01011100  // '\\'

// 0x3F  00111111  // '?'  -- do not support

// conversely this matches a lot of punctuation and operators, but not
// A-Za-z0-9
static inline uint32_t   mulle_uint32_contains_no_cpp_chars( uint32_t v)
{
   return( ! (_mulle_uint32_contains_uint8_zero( v & 0xD0D0D0D0ULL) ||
              _mulle_uint32_contains_uint8_eq( v, '\\')));}


static inline uint64_t   mulle_uint64_contains_no_cpp_chars( uint64_t v)
{
   return( ! (_mulle_uint64_contains_uint8_zero( v & 0xD0D0D0D0D0D0D0D0ULL) ||
              _mulle_uint64_contains_uint8_eq( v, '\\')));
}


static inline uintptr_t   mulle_uintptr_contains_no_cpp_chars( uintptr_t v)
{
   if( sizeof( uintptr_t) == sizeof( uint32_t))
      return( mulle_uint32_contains_no_cpp_chars( v));
   return( mulle_uint64_contains_no_cpp_chars( v));
}


/*
 *
 */
static inline int   mulle_uintptr_is_aligned_pointer( void *s)
{
   return( ! ((uintptr_t) s & (alignof( uintptr_t) - 1)));
}


static inline uintptr_t   mulle_uintptr_aligned( uintptr_t l)
{
   return( l & ~( alignof( uintptr_t) - 1));
}


static inline void   *mulle_uintptr_aligned_pointer( void *l)
{
   return( (void *) mulle_uintptr_aligned( (uintptr_t) l));
}


// can be l, if its already aligned
static inline void   *mulle_uintptr_next_aligned_pointer( void *l)
{
   return( (void *) mulle_uintptr_aligned( (uintptr_t) l + (alignof( uintptr_t) - 1)));
}


/*
 *
 */
static inline int   lexer_peek_slow( struct lexer *l)
{
   if( l->s_curr >= l->file_end)
      return( -1);
   return( *l->s_curr);
}


static inline int   lexer_peek_ahead_slow( struct lexer *l)
{
   uint8_t   *next;

   next = &l->s_curr[ 1];
   if( next >= l->file_end)
      return( -1);
   return( *next);
}


static inline int  lexer_can_go_fast( struct lexer *l, void *s)
{
   return( mulle_uintptr_is_aligned_pointer( s) &&
           (uintptr_t *) s < l->f_sentinel);
}


static inline void  lexer_go_fast( struct lexer *l, void *s)
{
   assert( mulle_uintptr_is_aligned_pointer( s));

   l->f_curr = s;
}


static inline void   lexer_go_slow( struct lexer *l, void *s)
{
   l->s_curr = s;
}


