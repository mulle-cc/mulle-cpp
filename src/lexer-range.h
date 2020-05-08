#ifndef lexer_range_h__
#define lexer_range_h__

#include <mulle-allocator/mulle-allocator.h>

#include <stdint.h>
#include <stddef.h>
#include <assert.h>


#pragma mark - range


struct lexer_range
{
   uintptr_t   start;
   uintptr_t   end;
};


static inline struct lexer_range
   lexer_range_make( uintptr_t   start,
                     uintptr_t   end)
{
   assert( end >= start);
   return( (struct lexer_range) { .start = start, .end = end });
}


#pragma mark - range enumerator

struct lexer_rangeenumerator
{
   uintptr_t   curr;
   uintptr_t   sentinel;
};


static inline struct lexer_rangeenumerator
   lexer_range_enumerate( struct lexer_range *range)
{
   struct lexer_rangeenumerator   rover;

   rover.curr     = range->start;
   rover.sentinel = range->end;

   assert( rover.curr >= rover.sentinel);

   return( rover);
}


static inline int
   lexer_rangeenumerator_next( struct lexer_rangeenumerator *rover)
{
   while( rover->curr < rover->sentinel)
      return( *rover->curr++);
   return( -1);
}


static inline void
   lexer_rangeenumerator_done( struct lexer_rangeenumerator *rover)
{
}


#pragma mark - range array

struct lexer_rangearray
{
   struct lexer_range       *_ranges;
   uintptr_t                _count;
   uintptr_t                _size;
   struct mulle_allocator   *_allocator;
};


static inline void   lexer_rangearray_init( struct lexer_rangearray *array,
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
                                               sizeof( struct lexer_range));
      array->_size   = capacity;
   }
}


static inline void  lexer_rangearray_done( struct lexer_rangearray *array)
{
   mulle_allocator_free( array->_allocator, array->_ranges);
}



static inline void   lexer_rangearray_reset( struct lexer_rangearray *array)
{
   array->_count = 0;
}


# pragma mark - petty accessors

static inline unsigned int
   lexer_rangearray_get_count( struct lexer_rangearray *array)
{
   return( array->_count);
}


# pragma mark - array operations

static inline void
   lexer_rangearray_add( struct lexer_rangearray *array,
                         struct lexer_range range)
{
   void   lexer_rangearray_grow( struct lexer_rangearray *array);

   if( array->_count == array->_size)
      lexer_rangearray_grow( array);

   array->_ranges[ array->_count++] = range;
}

static inline struct lexer_range *
   lexer_rangearray_reserve( struct lexer_rangearray *array)
{
   void   lexer_rangearray_grow( struct lexer_rangearray *array);

   if( array->_count == array->_size)
      lexer_rangearray_grow( array);

   return( &array->_ranges[ array->_count++]);
}



static inline struct lexer_range *
   lexer_rangearray_get( struct lexer_rangearray *array, uintptr_t i)
{
   assert( array);
   assert( i < array->_count);

   return( &array->_ranges[ i]);
}


static inline struct lexer_range *
   lexer_rangearray_get_last( struct lexer_rangearray *array)
{
   assert( array);
   assert( array->_count);

   return( &array->_ranges[ array->_count - 1]);
}



# pragma mark - parsing operations

static inline uintptr_t
   lexer_rangearray_get_bytelength( struct lexer_rangearray *array)
{
   struct lexer_range   *p;
   struct lexer_range   *sentinel;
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

struct lexer_rangearrayenumerator
{
   struct lexer_range   *curr;
   struct lexer_range   *sentinel;
};


static inline struct lexer_rangearrayenumerator
   lexer_rangearray_enumerate( struct lexer_rangearray *array)
{
   struct lexer_rangearrayenumerator   rover;

   rover.curr     = &array->_ranges[ 0];
   rover.sentinel = &rover.curr[ array ? array->_count : 0];

   assert( rover.sentinel >= rover.curr);

   return( rover);
}


static inline struct lexer_range *
   lexer_rangearrayenumerator_next( struct lexer_rangearrayenumerator *rover)
{
   if( rover->curr < rover->sentinel)
      return( rover->curr++);
   return( NULL);
}


static inline void
   lexer_rangearrayenumerator_done( struct lexer_rangearrayenumerator *rover)
{
}


#pragma mark - byte rangeenumerator

//
// this can be used to "conveniently" scan what the parser gives you
//
struct lexer_rangearraybyteenumerator
{
   struct lexer_rangeenumerator        miniRover;
   struct lexer_rangearrayenumerator   rangeRover;
};


static inline struct lexer_rangearraybyteenumerator
   lexer_rangearraybyteenumerator_enumerate( struct lexer_rangearray *array)
{
   struct lexer_rangearraybyteenumerator   rover;

   rover.rangeRover = lexer_rangearray_enumerate( array);
   memset( &rover.miniRover, 0, sizeof( rover.miniRover));

   return( rover);
}


static inline int
   lexer_rangearraybyteenumerator_next( struct lexer_rangearraybyteenumerator *rover)
{
   int                       c;
   struct lexer_range   *range;

   for(;;)
   {
      c = lexer_rangeenumerator_next( &rover->miniRover);
      if( c >= 0)
         return( c);

      range = lexer_rangearrayenumerator_next( &rover->rangeRover);
      if( ! range)
         return( -1);
      lexer_rangeenumerator_done( &rover->miniRover);
      rover->miniRover = lexer_range_enumerate( range);
   }
}


static inline void
   lexer_rangearraybyteenumerator_done( struct lexer_rangearraybyteenumerator *rover)
{
   lexer_rangeenumerator_done( &rover->miniRover);
   lexer_rangearrayenumerator_done( &rover->rangeRover);
}

#endif
