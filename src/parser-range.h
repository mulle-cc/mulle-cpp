#ifndef parser_range_h__
#define parser_range_h__

#include <mulle-allocator/mulle-allocator.h>

#include <stdint.h>
#include <stddef.h>
#include <assert.h>


#pragma mark - range

struct parser_range
{
   uint8_t   *start;
   uint8_t   *end;
};


static inline struct parser_range
   parser_range_make( uint8_t *start,
                      uint8_t *end)
{
   assert( end >= start);
   return( (struct parser_range) { .start = start, .end = end });
}


#pragma mark - range enumerator

struct parser_rangeenumerator
{
   uint8_t   *curr;
   uint8_t   *sentinel;
};


static inline struct parser_rangeenumerator
   parser_range_enumerate( struct parser_range *range)
{
   struct parser_rangeenumerator   rover;

   rover.curr     = range->start;
   rover.sentinel = range->end;

   assert( rover.curr >= rover.sentinel);

   return( rover);
}


static inline int
   parser_rangeenumerator_next( struct parser_rangeenumerator *rover)
{
   while( rover->curr < rover->sentinel)
      return( *rover->curr++);
   return( -1);
}


static inline void
   parser_rangeenumerator_done( struct parser_rangeenumerator *rover)
{
}


#pragma mark - range array

struct parser_rangearray
{
   struct parser_range      *_ranges;
   uintptr_t                _count;
   uintptr_t                _size;
   struct mulle_allocator   *_allocator;
};


static inline void   parser_rangearray_init( struct parser_rangearray *array,
                                             uintptr_t capacity,
                                             struct mulle_allocator *allocator)
{
   array->_size      = 0;
   array->_count     = 0;
   array->_ranges    = NULL;
   array->_allocator = allocator;

   if( capacity)
   {
      array->_ranges = mulle_allocator_calloc( allocator,
                                               capacity,
                                               sizeof( struct parser_range));
      array->_size     = capacity;
   }
}


static inline void  parser_rangearray_done( struct parser_rangearray *array)
{
   mulle_allocator_free( array->_allocator, array->_ranges);
}



static inline void   parser_rangearray_reset( struct parser_rangearray *array)
{
   array->_count = 0;
}


# pragma mark - petty accessors

static inline unsigned int
   parser_rangearray_get_count( struct parser_rangearray *array)
{
   return( array->_count);
}


# pragma mark - array operations

static inline void
   parser_rangearray_add( struct parser_rangearray *array,
                          struct parser_range range)
{
   void   parser_rangearray_grow( struct parser_rangearray *array);

   if( array->_count == array->_size)
      parser_rangearray_grow( array);

   array->_ranges[ array->_count++] = range;
}

static inline struct parser_range *
   parser_rangearray_reserve( struct parser_rangearray *array)
{
   void   parser_rangearray_grow( struct parser_rangearray *array);

   if( array->_count == array->_size)
      parser_rangearray_grow( array);

   return( &array->_ranges[ array->_count++]);
}



static inline struct parser_range *
   parser_rangearray_get( struct parser_rangearray *array, uintptr_t i)
{
   assert( array);
   assert( i < array->_count);

   return( &array->_ranges[ i]);
}


static inline struct parser_range *
   parser_rangearray_get_last( struct parser_rangearray *array)
{
   assert( array);
   assert( array->_count);

   return( &array->_ranges[ array->_count - 1]);
}



# pragma mark - parsing operations

static inline uintptr_t
   parser_rangearray_get_bytelength( struct parser_rangearray *array)
{
   struct parser_range   *p;
   struct parser_range   *sentinel;
   uintptr_t             total;

   p        = &array->_ranges[ 0];
   sentinel = &array->_ranges[ array->_count];
   total    = 0;
   while( p < sentinel)
   {
      total += p->end - p->start;
      ++p;
   }
   return( total);
}


#pragma mark - rangearray enumerator

struct parser_rangearrayenumerator
{
   struct parser_range   *curr;
   struct parser_range   *sentinel;
};


static inline struct parser_rangearrayenumerator
   parser_rangearray_enumerate( struct parser_rangearray *array)
{
   struct parser_rangearrayenumerator   rover;

   rover.curr     = &array->_ranges[ 0];
   rover.sentinel = &rover.curr[ array ? array->_count : 0];

   assert( rover.sentinel >= rover.curr);

   return( rover);
}


static inline struct parser_range *
   parser_rangearrayenumerator_next( struct parser_rangearrayenumerator *rover)
{
   if( rover->curr < rover->sentinel)
      return( rover->curr++);
   return( NULL);
}


static inline void
   parser_rangearrayenumerator_done( struct parser_rangearrayenumerator *rover)
{
}


#pragma mark - byte rangeenumerator

//
// this can be used to "conveniently" scan what the parser gives you
//
struct parser_rangearraybyteenumerator
{
   struct parser_rangeenumerator        miniRover;
   struct parser_rangearrayenumerator   rangeRover;
};


static inline struct parser_rangearraybyteenumerator
   parser_rangearraybyteenumerator_enumerate( struct parser_rangearray *array)
{
   struct parser_rangearraybyteenumerator   rover;

   rover.rangeRover = parser_rangearray_enumerate( array);
   memset( &rover.miniRover, 0, sizeof( rover.miniRover));

   return( rover);
}


static inline int
   parser_rangearraybyteenumerator_next( struct parser_rangearraybyteenumerator *rover)
{
   int                       c;
   struct parser_range   *range;

   for(;;)
   {
      c = parser_rangeenumerator_next( &rover->miniRover);
      if( c >= 0)
         return( c);

      range = parser_rangearrayenumerator_next( &rover->rangeRover);
      if( ! range)
         return( -1);
      parser_rangeenumerator_done( &rover->miniRover);
      rover->miniRover = parser_range_enumerate( range);
   }
}


static inline void
   parser_rangearraybyteenumerator_done( struct parser_rangearraybyteenumerator *rover)
{
   parser_rangeenumerator_done( &rover->miniRover);
   parser_rangearrayenumerator_done( &rover->rangeRover);
}

#endif
