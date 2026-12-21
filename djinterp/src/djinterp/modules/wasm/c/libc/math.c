/*******************************************************************************
* djinterp [wasm]                                                         math.c
*
* What IEEE 754 itself defines exactly, each lowered to its instruction, and
* fmod, which is exact too.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/wasm/c/libc/math.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#include <math.h>    // corresponding header
#include <errno.h>   // errno, EDOM
#include <stdint.h>  // uint64_t


/*
sqrt
  As C's sqrt.
*/
double
sqrt(
    double _x
)
{
    return __builtin_sqrt(_x);
}

/*
floor
  As C's floor.
*/
double
floor(
    double _x
)
{
    return __builtin_floor(_x);
}

/*
ceil
  As C's ceil.
*/
double
ceil(
    double _x
)
{
    return __builtin_ceil(_x);
}

/*
trunc
  As C's trunc.
*/
double
trunc(
    double _x
)
{
    return __builtin_trunc(_x);
}

/*
fabs
  As C's fabs.
*/
double
fabs(
    double _x
)
{
    return __builtin_fabs(_x);
}

/*
sqrtf
  As C's sqrtf.
*/
float
sqrtf(
    float _x
)
{
    return __builtin_sqrtf(_x);
}

/*
floorf
  As C's floorf.
*/
float
floorf(
    float _x
)
{
    return __builtin_floorf(_x);
}

/*
ceilf
  As C's ceilf.
*/
float
ceilf(
    float _x
)
{
    return __builtin_ceilf(_x);
}

/*
truncf
  As C's truncf.
*/
float
truncf(
    float _x
)
{
    return __builtin_truncf(_x);
}

/*
fabsf
  As C's fabsf.
*/
float
fabsf(
    float _x
)
{
    return __builtin_fabsf(_x);
}

/**
 * @brief A double's bits.
 *
 * @param[in] _x  the double.
 * @return its bits.
 */
static
uint64_t
d_libc_math_bits(
    double _x
)
{
    uint64_t bits = 0u;

    __builtin_memcpy(&bits,
                     &_x,
                     sizeof(bits));

    return bits;
}

/**
 * @brief A double from its bits.
 *
 * @param[in] _bits  the bits.
 * @return the double.
 */
static
double
d_libc_math_from_bits(
    uint64_t _bits
)
{
    double x = 0.0;

    __builtin_memcpy(&x,
                     &_bits,
                     sizeof(x));

    return x;
}

/**
 * @brief Shifts a mantissa left until its implicit bit is set, lowering its
 *        exponent a step for each place.
 *
 * @param[in,out] _mant  the mantissa; not 0.
 * @param[in,out] _exp   its exponent.
 */
static
void
d_libc_math_normalize(
    uint64_t* _mant,
    int*      _exp
)
{
    const uint64_t one = (uint64_t)1 << 52;

    while ((*_mant & one) == 0u)
    {
        *_mant <<= 1;
        --*_exp;
    }

    return;
}

/*
fmod
  x - n*y, for the n that is x/y cut toward 0, exactly, as C asks: the
remainder found by long division on the two mantissas, a bit at a time
from x's exponent down to y's; a remainder is always a double, so nothing
rounds. A y of 0, or an x infinite, is a domain error: NaN, with EDOM, as
glibc gives them. A NaN in is a NaN out; an x smaller than y is x.
*/
double
fmod(
    double _x,
    double _y
)
{
    const uint64_t top  = (uint64_t)1 << 63;
    const uint64_t one  = (uint64_t)1 << 52;  // the implicit bit
    const uint64_t ux   = d_libc_math_bits(_x);
    const uint64_t sign = ux & top;
    const uint64_t ax   = ux & ~top;
    const uint64_t ay   = d_libc_math_bits(_y) & ~top;
    int            ex   = (int)(ax >> 52);
    int            ey   = (int)(ay >> 52);

    // a NaN gives a NaN
    if ( (__builtin_isnan(_x)) ||
         (__builtin_isnan(_y)) )
    {
        return _x + _y;
    }

    // an infinite x, or a y of 0: a domain error
    if ( (ex == 0x7ff) ||
         (ay == 0u) )
    {
        errno = EDOM;

        return __builtin_nan("");
    }

    // |x| no greater than |y|: x itself, or a zero of x's sign
    if (ax <= ay)
    {
        return (ax == ay) ? d_libc_math_from_bits(sign) : _x;
    }

    // the mantissas with their implicit bits; a subnormal's made normal
    uint64_t mx = (ex == 0) ? ax : ((ax & (one - 1u)) | one);
    uint64_t my = (ey == 0) ? ay : ((ay & (one - 1u)) | one);

    ex = (ex == 0) ? 1 : ex;
    ey = (ey == 0) ? 1 : ey;
    d_libc_math_normalize(&mx,
                          &ex);
    d_libc_math_normalize(&my,
                          &ey);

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

    // nothing left: a zero of x's sign
    if (mx == 0u)
    {
        return d_libc_math_from_bits(sign);
    }

    d_libc_math_normalize(&mx,
                          &ex);

    // normal, or subnormal, which loses no bit: the remainder is exact
    const uint64_t bits = (ex > 0) ? (((uint64_t)ex << 52) | (mx & (one - 1u)))
                                   : (mx >> (1 - ex));

    return d_libc_math_from_bits(bits | sign);
}
