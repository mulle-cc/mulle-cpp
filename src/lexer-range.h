#ifndef lexer_range_h__
#define lexer_range_h__

#include "include.h"

#include <stdint.h>
#include <stddef.h>
#include <assert.h>


#pragma mark - range


struct lexer_range
{
   mulle_utf8_t   *start;
   mulle_utf8_t   *end;       // end is exclusive: end - start == length
};


static inline struct lexer_range
   lexer_range_make( mulle_utf8_t *start, mulle_utf8_t *end)
{
   assert( end >= start);
   return( (struct lexer_range) { .start = start, .end = end });
}



#pragma mark - range array

struct lexer_rangearray
{
   struct mulle_structarray   _array;
};


static inline void   _lexer_rangearray_init( struct lexer_rangearray *array,
                                             uintptr_t capacity,
                                             struct mulle_allocator *allocator)
{
   assert( mulle_pow2round( sizeof( struct lexer_range)) == sizeof( struct lexer_range));

   _mulle_structarray_init( &array->_array,
                            sizeof( struct lexer_range),
                            alignof( struct lexer_range),
                            capacity,
                            allocator);
}


static inline void  _lexer_rangearray_done( struct lexer_rangearray *array)
{
   _mulle_structarray_done( &array->_array);
}


static inline void   _lexer_rangearray_reset( struct lexer_rangearray *array)
{
   _mulle_structarray_reset( &array->_array);
}


# pragma mark - petty accessors

static inline unsigned int
   _lexer_rangearray_get_count( struct lexer_rangearray *array)
{
   return( _mulle_structarray_get_usedsize( &array->_array) / sizeof( struct lexer_range));
}


# pragma mark - array operations

static inline void
   _lexer_rangearray_add( struct lexer_rangearray *array,
                          struct lexer_range range)
{
   _mulle_structarray_add( &array->_array, &range);
}

static inline struct lexer_range *
   _lexer_rangearray_reserve( struct lexer_rangearray *array)
{
   return( _mulle_structarray_reserve( &array->_array));
}


static inline struct lexer_range *
   _lexer_rangearray_get( struct lexer_rangearray *array, unsigned int i)
{
   return( _mulle_structarray_get( &array->_array, i));
}


static inline struct lexer_range *
   lexer_rangearray_get_last( struct lexer_rangearray *array)
{
   return( array ? mulle_structarray_get_last( &array->_array) : NULL);
}


static inline struct lexer_range *
   _lexer_rangearray_get_last( struct lexer_rangearray *array)
{
   return( _mulle_structarray_get_last( &array->_array));
}


static inline void
   _lexer_rangearray_remove_last( struct lexer_rangearray *array)
{
   _mulle_structarray_remove_last( &array->_array);
}


static inline size_t
   _lexer_rangearray_get_usedsize( struct lexer_rangearray *array)
{
   return( _mulle_structarray_get_usedsize( &array->_array));
}

static inline struct lexer_range *
   _lexer_rangearray_get_bytes( struct lexer_rangearray *array)
{
   return( _mulle_structarray_get( &array->_array, 0));
}


# pragma mark - parsing operations

static inline uintptr_t
   lexer_rangearray_get_bytelength( struct lexer_rangearray *array)
{
   struct lexer_range                   *p;
   uintptr_t                            total;
   struct mulle_structarrayenumerator   rover;

   total = 0;
   rover = mulle_structarray_enumerate( &array->_array);
   while( (p = _mulle_structarrayenumerator_next( &rover)))
      total += p->end - p->start;
   mulle_structarrayenumerator_done( &rover);

   return( total);
}


#pragma mark - rangearray enumerator

struct lexer_rangearrayenumerator
{
   struct mulle_structarrayenumerator   r;
};


static inline struct lexer_rangearrayenumerator
   lexer_rangearray_enumerate( struct lexer_rangearray *array)
{
   struct lexer_rangearrayenumerator   rover;

   rover.r = mulle_structarray_enumerate( &array->_array);
   return( rover);
}


static inline struct lexer_range *
   _lexer_rangearrayenumerator_next( struct lexer_rangearrayenumerator *rover)
{
   return( _mulle_structarrayenumerator_next( &rover->r));
}


static inline void
   lexer_rangearrayenumerator_done( struct lexer_rangearrayenumerator *rover)
{
   mulle_structarrayenumerator_done( &rover->r);
}

#endif
