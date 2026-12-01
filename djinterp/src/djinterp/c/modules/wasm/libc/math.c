/*******************************************************************************
* djinterp [c][wasm]                                                      math.c
*
* What IEEE 754 itself defines exactly, each lowered to its
* instruction, and fmod.
*
*
* path:      /src/djinterp/c/modules/wasm/libc/math.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.18
*******************************************************************************/

#include <math.h>  // corresponding header


double sqrt(double _x)  { return __builtin_sqrt(_x); }
double floor(double _x) { return __builtin_floor(_x); }
double ceil(double _x)  { return __builtin_ceil(_x); }
double trunc(double _x) { return __builtin_trunc(_x); }
double fabs(double _x)  { return __builtin_fabs(_x); }

double
fmod(double _x, double _y)
{
    if ( (_y == 0.0)          ||
         (__builtin_isinf(_x)) ||
         (__builtin_isnan(_x)) ||
         (__builtin_isnan(_y)) )
    {
        return __builtin_nan("");
    }

    if (__builtin_isinf(_y))
    {
        return _x;
    }

    // x - trunc(x / y) * y rounds twice: near C's fmod, which is exact, but
    // not always equal to it
    return _x - __builtin_trunc(_x / _y) * _y;
}
