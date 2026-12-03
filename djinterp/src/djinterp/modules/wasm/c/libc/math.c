/*******************************************************************************
* djinterp [c][wasm]                                                      math.c
*
* What IEEE 754 itself defines exactly, each lowered to its instruction, and
* fmod, which is exact too.
*
*
* path:      /src/djinterp/modules/wasm/c/libc/math.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.18
*******************************************************************************/

#include <math.h>    // corresponding header
#include <errno.h>   // errno, EDOM
#include <stdint.h>  // uint64_t


double sqrt(double _x)  { return __builtin_sqrt(_x); }
double floor(double _x) { return __builtin_floor(_x); }
double ceil(double _x)  { return __builtin_ceil(_x); }
double trunc(double _x) { return __builtin_trunc(_x); }
double fabs(double _x)  { return __builtin_fabs(_x); }

float sqrtf(float _x)   { return __builtin_sqrtf(_x); }
float floorf(float _x)  { return __builtin_floorf(_x); }
float ceilf(float _x)   { return __builtin_ceilf(_x); }
float truncf(float _x)  { return __builtin_truncf(_x); }
float fabsf(float _x)   { return __builtin_fabsf(_x); }

/*
fmod
  x - n*y, for the n that is x/y cut toward 0, exactly, as C asks: the
remainder found by long division on the two mantissas, a bit at a time
from x's exponent down to y's; a remainder is always a double, so nothing
rounds. A y of 0, or an x infinite, is a domain error: NaN, with EDOM, as
glibc gives them. A NaN in is a NaN out; an x smaller than y is x.
*/
double
fmod(double _x, double _y)
{
    const uint64_t top  = (uint64_t)1 << 63;
    const uint64_t one  = (uint64_t)1 << 52;  // the implicit bit
    uint64_t       ux   = 0u;
    uint64_t       uy   = 0u;

    __builtin_memcpy(&ux, &_x, sizeof(ux));
    __builtin_memcpy(&uy, &_y, sizeof(uy));

    const uint64_t sign = ux & top;
    const uint64_t ax   = ux & ~top;
    const uint64_t ay   = uy & ~top;
    int            ex   = (int)(ax >> 52);
    int            ey   = (int)(ay >> 52);
    double         out  = 0.0;

    if ( __builtin_isnan(_x) ||
         __builtin_isnan(_y) )
    {
        return _x + _y;
    }

    if ( (ex == 0x7ff) ||
         (ay == 0u) )
    {
        errno = EDOM;

        return __builtin_nan("");
    }

    if (ax <= ay)
    {
        out = (ax == ay) ? 0.0 : _x;
        __builtin_memcpy(&ux, &out, sizeof(ux));
        ux |= (ax == ay) ? sign : 0u;
        __builtin_memcpy(&out, &ux, sizeof(out));

        return out;
    }

    // the mantissas with their implicit bits; a subnormal's made normal
    uint64_t mx = (ex == 0) ? ax : ((ax & (one - 1u)) | one);
    uint64_t my = (ey == 0) ? ay : ((ay & (one - 1u)) | one);

    ex = (ex == 0) ? 1 : ex;
    ey = (ey == 0) ? 1 : ey;

    for (; (mx & one) == 0u; mx <<= 1)
    {
        --ex;
    }

    for (; (my & one) == 0u; my <<= 1)
    {
        --ey;
    }

    // long division: x's mantissa less y's where it can be, a bit at a time
    for (; ex > ey; --ex)
    {
        mx -= (mx >= my) ? my : 0u;

        if (mx == 0u)
        {
            break;
        }

        mx <<= 1;
    }

    mx -= ( (ex == ey) &&
            (mx >= my) ) ? my : 0u;

    if (mx == 0u)
    {
        ux = sign;
        __builtin_memcpy(&out, &ux, sizeof(out));

        return out;
    }

    for (; (mx & one) == 0u; mx <<= 1)
    {
        --ex;
    }

    // normal, or subnormal, which loses no bit: the remainder is exact
    ux = (ex > 0) ? (((uint64_t)ex << 52) | (mx & (one - 1u)))
                  : (mx >> (1 - ex));
    ux |= sign;
    __builtin_memcpy(&out, &ux, sizeof(out));

    return out;
}
