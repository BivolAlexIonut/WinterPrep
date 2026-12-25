/* Lets the FDLIBM sources (Sun Microsystems 1993, by way of uClibc and SDL's src/libm) build on their own.
   Every machine grows the valley from the same seed, so sine and friends must give the same bits everywhere. */
#ifndef FD_SHIM_H
#define FD_SHIM_H
#include <stdint.h>
#include <string.h>
#define SDL_BIG_ENDIAN 4321
#define SDL_LIL_ENDIAN 1234
#define SDL_FLOATWORDORDER SDL_LIL_ENDIAN
#define SDL_assert(x) ((void)0)
#define SDL_arraysize(a) (sizeof(a) / sizeof((a)[0]))
#define SDL_memset memset
#define SDL_zero(x) memset(&(x), 0, sizeof((x)))
double fd_sin(double), fd_cos(double), fd_atan(double), fd_atan2(double, double), fd_pow(double, double), fd_scalbn(double, int), fd_floor(double), fd_copysign(double, double), fd_fabs(double), fd_sqrt(double);
#endif
