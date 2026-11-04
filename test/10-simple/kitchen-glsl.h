#version 100
#extension GL_OES_standard_derivatives : enable
#define PI 3.14159
#define SQUARE(x) ((x) * (x))
precision highp float;

#if __VERSION__ >= 100
uniform float u_scale;
#else
uniform lowp float u_scale;
#endif

void main( void)
{
   gl_FragColor = vec4( SQUARE( PI) * u_scale, GL_ES);
}
