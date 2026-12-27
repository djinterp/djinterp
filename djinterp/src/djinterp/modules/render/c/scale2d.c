/*******************************************************************************
* djinterp [render]                                                    scale2d.c
*
*   Scales and their ticks (scale2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/scale2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/scale2d.h"  // its header
// std
#include <math.h>  // HUGE_VAL, ceil, fabs, floor, fmax, fmin, log10, pow


//==============================================================================
// 1.  SCALES
//==============================================================================

/**
 * @brief The step a person would count by, about so large.
 *
 * @param[in] _about  how large.
 * @return 1, 2 or 5 times a power of ten.
 */
static
double
d_internal_scale2d_step(
    double _about
)
{
    const double power = pow(10.0,
                             floor(log10(_about)));
    const double part  = _about / power;

    // a hair of grace, for a part that is a rounding over
    return power * ((part < 1.5)
                    ? 1.0
                    : (part < 3.5)
                    ? 2.0
                    : (part < 7.5)
                    ? 5.0
                    : 10.0);
}

/*
d_scale2d_linear
  Steps of 1, 2 or 5, and out to the next of them.
*/
struct dj_scale2d
d_scale2d_linear(
    double   _least,
    double   _most,
    uint32_t _ticks,
    bool     _zero
)
{
    struct dj_scale2d scale =
        { D_SCALE2D_LINEAR, 0.0, 1.0, 0.0, 1.0, 1.0, 0, 0u };
    const bool        some  = ( (_least <= _most) &&
                                ((_most - _least) < HUGE_VAL) );
    double            least = (some) ? _least : 0.0;
    double            most  = (some) ? _most : 1.0;

    least = (_zero) ? fmin(least,
                           0.0) : least;
    most  = (_zero) ? fmax(most,
                           0.0) : most;

    if (least == most)
    {
        // one number alone stands in the middle of a little room
        const double room = (least == 0.0) ? 1.0 : (fabs(least) * 0.1);

        least -= ( (_zero) &&
                   (least >= 0.0) ) ? 0.0 : room;
        most  += room;
    }

    scale.step      =
        d_internal_scale2d_step((most - least) / (double)((_ticks > 1u)
                                                          ? _ticks
                                                          : 1u));
    scale.from      = floor((least / scale.step) + 1e-9) * scale.step;
    scale.to        = ceil((most / scale.step) - 1e-9) * scale.step;
    scale.precision = (int)fmax(0.0,
                                -floor(log10(scale.step) + 1e-9));

    return scale;
}

/*
d_scale2d_whole
  A step of one, where it was less.
*/
void
d_scale2d_whole(
    struct dj_scale2d* _scale
)
{
    if ( (_scale->kind == D_SCALE2D_LINEAR) &&
         (_scale->step < 1.0) )
    {
        _scale->from      = floor(_scale->from + 1e-9);
        _scale->to        = ceil(_scale->to - 1e-9);
        _scale->step      = 1.0;
        _scale->precision = 0;
    }

    return;
}

/*
d_scale2d_log
  Whole powers.
*/
struct dj_scale2d
d_scale2d_log(
    double _least,
    double _most
)
{
    struct dj_scale2d scale =
        { D_SCALE2D_LOG, 1.0, 10.0, 0.0, 1.0, 1.0, 0, 0u };

    if ( (_least > 0.0)     &&
         (_least <= _most)  &&
         (_most < HUGE_VAL) )
    {
        scale.from = pow(10.0,
                         floor(log10(_least) + 1e-9));
        scale.to   = pow(10.0,
                         ceil(log10(_most) - 1e-9));
        scale.to   = (scale.to <= scale.from) ? (scale.from * 10.0) : scale.to;
    }

    // no more than eight powers are named
    scale.step      = ceil(log10(scale.to / scale.from) / 8.0);
    scale.precision = (int)fmax(0.0,
                                -floor(log10(scale.from) + 1e-9));

    return scale;
}

/*
d_scale2d_band
  Each as wide as another.
*/
struct dj_scale2d
d_scale2d_band(
    uint32_t _count
)
{
    struct dj_scale2d scale =
        { D_SCALE2D_BAND, 0.0, 1.0, 0.0, 1.0, 1.0, 0, 0u };

    scale.count = _count;
    scale.to    = (double)((_count > 0u) ? _count : 1u);

    return scale;
}

/*
d_scale2d_place
  The part of the way it is, by its kind.
*/
double
d_scale2d_place(
    const struct dj_scale2d* _scale,
    double                   _value
)
{
    double part = 0.0;

    switch (_scale->kind)
    {
        case D_SCALE2D_LINEAR:
            part = (_value - _scale->from) / (_scale->to - _scale->from);

            break;

        case D_SCALE2D_LOG:
            part =
                (_value > 0.0)
                ? (log10(_value / _scale->from) /
                   log10(_scale->to / _scale->from))
                : 0.0;

            break;

        case D_SCALE2D_BAND:
            part = (_value + 0.5) / _scale->to;

            break;
    }

    return _scale->start + (part * (_scale->end - _scale->start));
}

/*
d_scale2d_value
  d_scale2d_place the other way.
*/
double
d_scale2d_value(
    const struct dj_scale2d* _scale,
    double                   _place
)
{
    const double way  = _scale->end - _scale->start;
    const double part = (way != 0.0) ? ((_place - _scale->start) / way) : 0.0;

    switch (_scale->kind)
    {
        case D_SCALE2D_LINEAR:
            return _scale->from + (part * (_scale->to - _scale->from));

        case D_SCALE2D_LOG:
            return _scale->from * pow(_scale->to / _scale->from,
                                      part);

        case D_SCALE2D_BAND:
            break;
    }

    return fmin(_scale->to - 1.0,
                fmax(0.0,
                     floor(part * _scale->to)));
}

/*
d_scale2d_tick_count
  The whole steps from its start to its end.
*/
uint32_t
d_scale2d_tick_count(
    const struct dj_scale2d* _scale
)
{
    if (_scale->kind == D_SCALE2D_BAND)
    {
        return _scale->count;
    }

    if (_scale->kind == D_SCALE2D_LOG)
    {
        return (uint32_t)floor((log10(_scale->to / _scale->from) /
                                _scale->step) + 1.0 + 1e-6);
    }

    const double steps =
        floor((_scale->to / _scale->step) + 1e-6) -
        ceil((_scale->from / _scale->step) - 1e-6);

    if (steps >= (double)(D_SCALE2D_TICKS_MOST - 1u))
    {
        return D_SCALE2D_TICKS_MOST;
    }

    return (steps >= 0.0) ? ((uint32_t)steps + 1u) : 0u;
}

/*
d_scale2d_tick
  A step for each.
*/
double
d_scale2d_tick(
    const struct dj_scale2d* _scale,
    uint32_t                 _at
)
{
    if (_scale->kind == D_SCALE2D_BAND)
    {
        return (double)_at;
    }

    if (_scale->kind == D_SCALE2D_LOG)
    {
        return _scale->from * pow(10.0,
                                  _scale->step * (double)_at);
    }

    // by whole steps from 0, so that 0 is 0
    return (ceil((_scale->from / _scale->step) - 1e-6) + (double)_at) *
           _scale->step;
}
