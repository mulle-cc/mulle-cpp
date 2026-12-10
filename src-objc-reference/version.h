#ifndef mulle_cpp_version_h__
#define mulle_cpp_version_h__

/*
 *  version:  major, minor, patch
 */
#define MULLE__CPP_VERSION  ((0 << 20) | (7 << 8) | 56)


static inline unsigned int   mulle_cpp_get_version_major( void)
{
   return( MULLE__CPP_VERSION >> 20);
}


static inline unsigned int   mulle_cpp_get_version_minor( void)
{
   return( (MULLE__CPP_VERSION >> 8) & 0xFFF);
}


static inline unsigned int   mulle_cpp_get_version_patch( void)
{
   return( MULLE__CPP_VERSION & 0xFF);
}

#endif
