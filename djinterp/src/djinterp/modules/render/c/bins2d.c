/*******************************************************************************
* djinterp [render]                                                     bins2d.c
*
*   A bin for each step of a scale (bins2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/bins2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/bins2d.h"  // its header
// std
#include <math.h>    // ceil, floor, fmax, fmin, isnan, log2
#include <string.h>  // memcpy


//==============================================================================
// 1.  BINS
//==============================================================================

// ASKED_MOST
//   constant: about how many there are at the most.
#define ASKED_MOST 200.0

/*
d_bins2d_of
  Where a person would begin and end them.
*/
struct dj_scale2d
d_bins2d_of(
    double _least,
    double _most,
    size_t _count,
    double _wanted,
    bool   _whole
)
{
    // the more numbers there are, the finer they can be told apart
    const double      worth = ceil(log2(fmax(1.0,
                                             (double)_count)) * 1.5) + 1.0;
    const double      about = fmin((_wanted >= 1.0) ? _wanted : worth,
                                   ASKED_MOST);
    struct dj_scale2d scale = d_scale2d_linear(_least,
                                               _most,
                                               (uint32_t)about,
                                               false);

    if ( (_whole) &&
         (_wanted < 1.0) )
    {
        d_scale2d_whole(&scale);
    }

    // the last number is in a bin, and not on the end of one
    if (_most >= scale.to)
    {
        scale.to += scale.step;
    }

    return scale;
}

/*
d_bins2d_count
  The steps from the one end to the other.
*/
uint32_t
d_bins2d_count(
    const struct dj_scale2d* _bins
)
{
    const double count = floor(((_bins->to - _bins->from) / _bins->step) + 0.5);

    return (count < (double)D_BINS2D_MOST) ? (uint32_t)count : D_BINS2D_MOST;
}

/*
d_bins2d_find
  A number between two is in the second of them.
*/
uint32_t
d_bins2d_find(
    const struct dj_scale2d* _bins,
    double                   _value
)
{
    const uint32_t count = d_bins2d_count(_bins);
    const double   at    = floor(((_value - _bins->from) / _bins->step) + 1e-9);

    return ( (!isnan(_value))  &&
             (at >= 0.0)       &&
             (at < (double)count) ) ? (uint32_t)at : count;
}

/*
d_bins2d_fill
  One after another.
*/
size_t
d_bins2d_fill(
    const struct dj_scale2d* _bins,
    const double*            _numbers,
    size_t                   _count,
    double*                  _out
)
{
    const uint32_t bins = d_bins2d_count(_bins);
    size_t         all  = 0u;

    for (uint32_t at = 0u; at < bins; ++at)
    {
        _out[at] = 0.0;
    }

    for (size_t each = 0u; each < _count; ++each)
    {
        const uint32_t at = d_bins2d_find(_bins,
                                          _numbers[each]);

        if (at < bins)
        {
            _out[at] += 1.0;
            all      += 1u;
        }
    }

    return all;
}

/*
d_bins2d_write
  With the decimals of the scale, and the unit once.
*/
size_t
d_bins2d_write(
    const struct dj_scale2d*     _bins,
    const struct dj_number_text* _format,
    uint32_t                     _at,
    char                         _out[D_BINS2D_TEXT_MAX]
)
{
    static const char     DASH[] = " \xE2\x80\x93 ";
    struct dj_number_text format = *_format;
    char                  to[D_NUMBER_TEXT_MAX];  // filled before it is read

    format.precision = _bins->precision;
    format.trim      = false;

    const size_t last = d_number_text_write(
                            &format,
                            _bins->from + (_bins->step * ((double)_at + 1.0)),
                            to);

    format.unit = "";

    const size_t first = d_number_text_write(
                             &format,
                             _bins->from + (_bins->step * (double)_at),
                             _out);

    memcpy(_out + first,
           DASH,
           sizeof(DASH) - 1u);
    memcpy(_out + first + (sizeof(DASH) - 1u),
           to,
           last + 1u);

    return first + (sizeof(DASH) - 1u) + last;
}
