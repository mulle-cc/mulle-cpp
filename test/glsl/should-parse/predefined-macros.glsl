// expect: GL_ES is 1 and __VERSION__ is 100, so both guards pass
#version 100

#if __VERSION__ != 100
#error wrong version
#endif

#ifdef GL_ES
void main(void)
{
}
#else
#error GL_ES is missing
#endif
