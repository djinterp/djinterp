/*******************************************************************************
* djinterp [render]                                                    scale2d.h
*
* Scales: where a value is in a picture. A scale has what it shows, from one
* number to another, and where that is, from one place to another; and it knows
* which numbers a person would write along it.
*
* HOW TO USE
* ----------
*     struct dj_scale2d up = d_scale2d_linear(0.0, 137.0, 5u, true);  // to 150
*
*     up.start = 320.0;  // the picture's y grows downward
*     up.end = 20.0;
*
*     for (uint32_t at = 0u; at < d_scale2d_tick_count(&up); ++at)
*     {
*         const double number = d_scale2d_tick(&up, at);
*
*         draw(number, d_scale2d_place(&up, number));
*     }
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/scale2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SCALES
    ------
    1.  The type
         1.  dj_scale2d
         2.  D_SCALE2D_TICKS_MOST
    2.  Making one
         1.  d_scale2d_linear
         2.  d_scale2d_hold
         3.  d_scale2d_whole
         4.  d_scale2d_log
         5.  d_scale2d_band
    3.  Asking one
         1.  d_scale2d_place
         2.  d_scale2d_value
         3.  d_scale2d_room
         4.  d_scale2d_tick_count
         5.  d_scale2d_tick
*/

#ifndef DJINTERP_C_RENDER_SCALE2D_H
#define DJINTERP_C_RENDER_SCALE2D_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SCALES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// dj_scale2d_kind
//   enum: how a scale goes from a value to a place.
enum dj_scale2d_kind
{
    D_SCALE2D_LINEAR = 0,
    D_SCALE2D_LOG    = 1,  // the same distance for the same number of times
    D_SCALE2D_BAND   = 2   // a room for each of some things, by their numbers
};

// dj_scale2d
//   struct: a scale. start and end are where from and to are, start the greater
// for one that goes up a picture.
struct dj_scale2d
{
    enum dj_scale2d_kind kind;
    double               from;       // what it shows
    double               to;
    double               start;      // where that is
    double               end;
    double               step;       // from one tick to the next
    int                  precision;  // the decimals its ticks need
    uint32_t             count;      // how many things a band has
};

// 1.1.2
// D_SCALE2D_TICKS_MOST
//   constant: how many ticks a scale has at the most. One that is held to a
// range its step is nothing beside would have them without end.
#define D_SCALE2D_TICKS_MOST 4096u

// 1.2    Making one
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief A linear scale over some numbers, begun and ended where a person
 *        would.
 *
 * @param[in] _least  the least of them.
 * @param[in] _most   the most; less than the least for none.
 * @param[in] _ticks  about how many ticks it has room for.
 * @param[in] _zero   whether it has 0 in it whatever they are, as a bar's must.
 * @return it, its places from 0 to 1.
 */
struct dj_scale2d
d_scale2d_linear(
    double   _least,
    double   _most,
    uint32_t _ticks,
    bool     _zero
);

// 1.2.2
/**
 * @brief Holds a linear scale to a range of its own, its ticks where they were.
 *
 * @param[in,out] _scale  the scale.
 * @param[in]     _from   where it begins; not less than _to does nothing.
 * @param[in]     _to     where it ends.
 */
D_STATIC_INLINE
void
d_scale2d_hold(
    struct dj_scale2d* _scale,
    double             _from,
    double             _to
)
{
    if ( (_from < _to) &&
         (_scale->kind == D_SCALE2D_LINEAR) )
    {
        _scale->from = _from;
        _scale->to   = _to;
    }

    return;
}

// 1.2.3
/**
 * @brief Keeps a linear scale to whole numbers, for what has no halves: people,
 *        days, years.
 *
 * @param[in,out] _scale  the scale; one whose ticks are whole already stays as
 *                        it is.
 */
void
d_scale2d_whole(
    struct dj_scale2d* _scale
);

// 1.2.4
/**
 * @brief A logarithmic scale over some numbers, from a power of ten to one.
 *
 * @param[in] _least  the least of them, above 0.
 * @param[in] _most   the most.
 * @return it, its places from 0 to 1; one to ten where a number is not above 0.
 */
struct dj_scale2d
d_scale2d_log(
    double _least,
    double _most
);

// 1.2.5
/**
 * @brief A scale with a room for each of some things.
 *
 * @param[in] _count  how many.
 * @return it, its places from 0 to 1.
 */
struct dj_scale2d
d_scale2d_band(
    uint32_t _count
);

// 1.3    Asking one
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Where a value is. A thing of a band is in the middle of its room.
 *
 * @param[in] _scale  the scale.
 * @param[in] _value  the value; a number of a band's things, from 0.
 * @return the place, past an end for one that is.
 */
double
d_scale2d_place(
    const struct dj_scale2d* _scale,
    double                   _value
);

// 1.3.2
/**
 * @brief What value a place is.
 *
 * @param[in] _scale  the scale.
 * @param[in] _place  the place.
 * @return the value; of a band, the number of the thing whose room it is in.
 */
double
d_scale2d_value(
    const struct dj_scale2d* _scale,
    double                   _place
);

// 1.3.3
/**
 * @brief How wide the room of a thing of a band is.
 *
 * @param[in] _scale  the scale.
 * @return it.
 */
D_STATIC_INLINE
double
d_scale2d_room(
    const struct dj_scale2d* _scale
)
{
    return ((_scale->end > _scale->start)
            ? (_scale->end - _scale->start)
            : (_scale->start - _scale->end)) / _scale->to;
}

// 1.3.4
/**
 * @brief How many ticks a scale has; D_SCALE2D_TICKS_MOST at the most.
 *
 * @param[in] _scale  the scale.
 * @return how many.
 */
uint32_t
d_scale2d_tick_count(
    const struct dj_scale2d* _scale
);

// 1.3.5
/**
 * @brief The value of a tick.
 *
 * @param[in] _scale  the scale.
 * @param[in] _at     which, from 0.
 * @return the value.
 */
double
d_scale2d_tick(
    const struct dj_scale2d* _scale,
    uint32_t                 _at
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_SCALE2D_H
