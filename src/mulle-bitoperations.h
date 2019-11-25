#ifndef mulle_bitoperations_h__
#define mulle_bitoperations_h__

#include <stdint.h>
#ifdef __APPLE__
# include <machine/endian.h>
#else
# include <endian.h>
#endif
#include <assert.h>


// https://graphics.stanford.edu/~seander/bithacks.html

static inline uint32_t   _mulle_uint32_contains_uint8_zero( uint32_t v)
{
   return( ((v - 0x01010101UL) & ~v & 0x80808080UL));
}


static inline int   mulle_uint32_contains_uint8_zero( uint32_t v)
{
   return( _mulle_uint32_contains_uint8_zero( v) != 0);
}


static inline uint64_t   _mulle_uint64_contains_uint8_zero( uint64_t v)
{
   return( ((v - 0x0101010101010101ULL) & ~v & 0x8080808080808080ULL));
}


static inline int   mulle_uint64_contains_uint8_zero( uint64_t v)
{
   return( _mulle_uint64_contains_uint8_zero( v) != 0);
}


static inline uintptr_t   _mulle_uintptr_contains_uint8_zero( uintptr_t v)
{
   if( sizeof( uintptr_t) == sizeof( uint32_t))
      return( _mulle_uint32_contains_uint8_zero( v));
   return( _mulle_uint64_contains_uint8_zero( v));
}


static inline int   mulle_uintptr_contains_uint8_zero( uintptr_t v)
{
   return( _mulle_uintptr_contains_uint8_zero( v) != 0);
}

/***/

static inline uint32_t  _mulle_uint32_contains_uint8_eq( uint32_t v, uint8_t byte)
{
   return( _mulle_uint32_contains_uint8_zero( v ^ (0x01010101UL * byte)));
}


static inline int    mulle_uint32_contains_uint8_eq( uint32_t v, uint8_t byte)
{
   return( _mulle_uint32_contains_uint8_eq( v, byte) != 0);
}


static inline uint64_t  _mulle_uint64_contains_uint8_eq( uint64_t v, uint8_t byte)
{
   return( _mulle_uint64_contains_uint8_zero( v ^ (0x0101010101010101ULL * byte)));
}


static inline int   mulle_uint64_contains_uint8_eq( uint64_t v, uint8_t byte)
{
   return( _mulle_uint64_contains_uint8_eq( v, byte) != 0);
}


static inline uintptr_t   _mulle_uintptr_contains_uint8_eq( uintptr_t v, uint8_t byte)
{
   if( sizeof( uintptr_t) == sizeof( uint32_t))
      return( _mulle_uint32_contains_uint8_eq( v, byte));
   return( _mulle_uint64_contains_uint8_eq( v, byte));
}


static inline int   nulle_uintptr_contains_uint8_eq( uintptr_t v, uint8_t byte)
{
   return( _mulle_uintptr_contains_uint8_eq( v, byte) != 0);
}

/***/

static inline uint32_t  _mulle_uint32_contains_ascii_lt( uint32_t v, uint8_t byte)
{
   assert( byte <= 127);

   return( (v - 0x01010101UL * byte) & ~v & 0x80808080UL);
}


static inline int   mulle_uint32_contains_ascii_lt( uint32_t v, uint8_t byte)
{
   return( _mulle_uint32_contains_ascii_lt( v, byte) != 0);
}


static inline uint64_t  _mulle_uint64_contains_ascii_lt( uint64_t v, uint8_t byte)
{
   // uint64 can be 8 bit though
   assert( byte <= 127);

   return( (v - 0x0101010101010101ULL * byte) & ~v & 0x8080808080808080ULL);
}


static inline int   mulle_uint64_contains_ascii_lt( uint64_t v, uint8_t byte)
{
   return( _mulle_uint64_contains_ascii_lt( v, byte) != 0);
}


static inline uintptr_t   _mulle_uintptr_contains_ascii_lt( uintptr_t v, uint8_t byte)
{
   if( sizeof( uintptr_t) == sizeof( uint32_t))
      return( _mulle_uint32_contains_ascii_lt( v, byte));
   return( _mulle_uint64_contains_ascii_lt( v, byte));
}


static inline int   mulle_uintptr_contains_ascii_lt( uintptr_t v, uint8_t byte)
{
   return( _mulle_uintptr_contains_ascii_lt( v, byte) != 0);
}

/***/


static inline uint32_t  _mulle_uint32_contains_ascii_gt( uint32_t v, uint8_t byte)
{
   assert( v & 0x7F7F7F7FUL);
   assert( byte <= 127);

   return( ((v + 0x01010101UL * (127 - byte)) | v) & 0x80808080UL);
}


static inline int   mulle_uint32_contains_ascii_gt( uint32_t v, uint8_t byte)
{
   return( _mulle_uint32_contains_ascii_gt( v, byte) != 0);
}


static inline uint64_t  _mulle_uint64_contains_ascii_gt( uint64_t v, uint8_t byte)
{
   assert( v & 0x7F7F7F7F7F7F7F7FUL);
   assert( byte <= 127);

   return( ((v + 0x0101010101010101ULL * (127 - byte)) | v) & 0x8080808080808080ULL);
}


static inline int   mulle_uint64_contains_ascii_gt( uint64_t v, uint8_t byte)
{
   return( _mulle_uint64_contains_ascii_gt( v, byte) != 0);
}


static inline uintptr_t   _mulle_uintptr_contains_ascii_gt( uintptr_t v, uint8_t byte)
{
   if( sizeof( uintptr_t) == sizeof( uint32_t))
      return( _mulle_uint32_contains_ascii_gt( v, byte));
   return( _mulle_uint64_contains_ascii_gt( v, byte));
}


static inline int   mulle_uintptr_contains_ascii_gt( uintptr_t v, uint8_t byte)
{
   return( _mulle_uintptr_contains_ascii_gt( v, byte) != 0);
}

/***/


static inline int  mulle_uint32_index80nozero_branch( uint32_t v)
{
   assert( v);

    // intel little endian
#if __BYTE_ORDER == __LITTLE_ENDIAN
    switch( v)
    {
    case 0x80000000ULL : return( 3);
    case   0x800000ULL : return( 2);
    case     0x8000ULL : return( 1);
    case       0x80ULL : return( 0);
    }
#else
    switch( v)
    {
    case 0x80000000ULL : return( 4);
    case   0x800000ULL : return( 5);
    case     0x8000ULL : return( 6);
    case       0x80ULL : return( 7);
    }
#endif

   assert( 0);
}


static inline int  mulle_uint64_index80nozero_branch( uint64_t v)
{
    // intel little endian
#if __BYTE_ORDER == __LITTLE_ENDIAN
    switch( v)
    {
    case 0x8000000000000000ULL : return( 7);
    case   0x80000000000000ULL : return( 6);
    case     0x800000000000ULL : return( 5);
    case       0x8000000000ULL : return( 4);

    case         0x80000000ULL : return( 3);
    case           0x800000ULL : return( 2);
    case             0x8000ULL : return( 1);
    case               0x80ULL : return( 0);
    }
#else
    switch( v)
    {
    case 0x8000000000000000ULL : return( 0);
    case   0x80000000000000ULL : return( 1);
    case     0x800000000000ULL : return( 2);
    case       0x8000000000ULL : return( 3);

    case         0x80000000ULL : return( 4);
    case           0x800000ULL : return( 5);
    case             0x8000ULL : return( 6);
    case               0x80ULL : return( 7);
    }
#endif

    assert( 0);
}


static inline uintptr_t   mulle_uintptr_index80nozero_branch( uintptr_t v)
{
   if( sizeof( uintptr_t) == sizeof( uint32_t))
      return( mulle_uint32_index80nozero_branch( v));
   return( mulle_uint64_index80nozero_branch( v));
}

/***/


static inline int  mulle_uint32_lastnozeroindex_shift( uint32_t v)
{
    int   pos;

    assert( v);

#if __BYTE_ORDER == __LITTLE_ENDIAN
    pos  = 0;
    pos += (v >>= 8) != 0;
    pos += (v >>= 8) != 0;
    pos += (v >>= 8) != 0;
    pos += (v >>= 8) != 0;
#else
    pos  = 3;
    pos -= (v >>= 8) != 0;
    pos -= (v >>= 8) != 0;
    pos -= (v >>= 8) != 0;
    pos -= (v >>= 8) != 0;
#endif
    return( pos);
}


// find the last nonzero index
// if 0 and 6 match, will return 6 (can be inconvenient)
//
static inline int  mulle_uint64_lastnozeroindex_shift( uint64_t v)
{
    int   pos;

    assert( v);

#if __BYTE_ORDER == __LITTLE_ENDIAN
    pos  = 0;
    pos += (v >>= 8) != 0;
    pos += (v >>= 8) != 0;
    pos += (v >>= 8) != 0;
    pos += (v >>= 8) != 0;
    pos += (v >>= 8) != 0;
    pos += (v >>= 8) != 0;
    pos += (v >>= 8) != 0;
    pos += (v >>= 8) != 0;
#else
    pos  = 7;
    pos -= (v >>= 8) != 0;
    pos -= (v >>= 8) != 0;
    pos -= (v >>= 8) != 0;
    pos -= (v >>= 8) != 0;
    pos -= (v >>= 8) != 0;
    pos -= (v >>= 8) != 0;
    pos -= (v >>= 8) != 0;
    pos -= (v >>= 8) != 0;
#endif
    return( pos);
}


static inline uintptr_t   mulle_uintptr_lastnozeroindex_shift( uintptr_t v)
{
   if( sizeof( uintptr_t) == sizeof( uint32_t))
      return( mulle_uint32_lastnozeroindex_shift( v));
   return( mulle_uint64_lastnozeroindex_shift( v));
}

/***/


static inline int   mulle_uint32_firstnozeroindex_shift( uint32_t v)
{
    int   pos;

    assert( v);

#if __BYTE_ORDER == __LITTLE_ENDIAN
    pos  = 3;
    pos -= (v <<= 8) != 0;
    pos -= (v <<= 8) != 0;
    pos -= (v <<= 8) != 0;
    pos -= (v <<= 8) != 0;
#else
    pos  = 0;
    pos += (v <<= 8) != 0;
    pos += (v <<= 8) != 0;
    pos += (v <<= 8) != 0;
    pos += (v <<= 8) != 0;
#endif
    return( pos);
}


static inline int   mulle_uint64_firstnozeroindex_shift( uint64_t v)
{
    int   pos;

    assert( v);

#if __BYTE_ORDER == __LITTLE_ENDIAN
    pos  = 7;
    pos -= (v <<= 8) != 0;
    pos -= (v <<= 8) != 0;
    pos -= (v <<= 8) != 0;
    pos -= (v <<= 8) != 0;
    pos -= (v <<= 8) != 0;
    pos -= (v <<= 8) != 0;
    pos -= (v <<= 8) != 0;
    pos -= (v <<= 8) != 0;
#else
    pos  = 0;
    pos += (v <<= 8) != 0;
    pos += (v <<= 8) != 0;
    pos += (v <<= 8) != 0;
    pos += (v <<= 8) != 0;
    pos += (v <<= 8) != 0;
    pos += (v <<= 8) != 0;
    pos += (v <<= 8) != 0;
    pos += (v <<= 8) != 0;
#endif
    return( pos);
}


static inline uintptr_t   mulle_uintptr_firstnozeroindex_shift( uintptr_t v)
{
   if( sizeof( uintptr_t) == sizeof( uint32_t))
      return( mulle_uint32_firstnozeroindex_shift( v));
   return( mulle_uint64_firstnozeroindex_shift( v));
}

/***/

#endif

