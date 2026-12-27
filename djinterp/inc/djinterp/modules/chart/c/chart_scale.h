/*******************************************************************************
* djinterp [chart]                                                 chart_scale.h
*
* Where a number is along an axis, how large a dot is for it, how dark a cell: a
* scale takes what is in a column to a part of the way from one end to the
* other, from 0 to 1.
*   How it does that is its measure: as far as the number is, by its logarithm,
* by a power of it, by the calendar, or with a room for each of some names. A
* measure is a handful of functions, and a program's own is one that it fills
* in, of which two are enough: where on a straight line a number is, and what
* number is there.
*   A program says what it wants of a scale, and the rest is found: the scale is
* shown every number there is to be on it, and is then settled, to begin and end
* where a person would.
*
* HOW TO USE
* ----------
*     struct dj_chart_scale scale;
*
*     d_chart_scale_init(&scale);
*     scale.measure = d_chart_log();
*
*     for (uint32_t row = 0u; row < rows; ++row)
*     {
*         d_chart_scale_take(&scale, numbers[row]);
*     }
*
*     d_chart_scale_settle(&scale, 6.0);
*
*     double part = d_chart_scale_share(&scale, numbers[0]);
*
* OPTIONS
* -------
*   A dj_chart_scale's first fields, up to how: d_chart_scale_init sets each as
* it is unless a program says otherwise.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/chart/c/chart_scale.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SCALES
    ------
    1.  The types
         1.  D_CHART_WORD
         2.  dj_chart_bend_fn
         3.  dj_chart_holds_fn
         4.  dj_chart_round_fn
         5.  dj_chart_ticks_fn
         6.  dj_chart_write_fn
         7.  dj_chart_measure
         8.  dj_chart_scale
    2.  Measures
         1.  d_chart_linear
         2.  d_chart_log
         3.  d_chart_power
         4.  d_chart_calendar
         5.  d_chart_named
    3.  Making one
         1.  d_chart_scale_init
         2.  d_chart_scale_measure
         3.  d_chart_scale_bend
         4.  d_chart_scale_unbend
         5.  d_chart_scale_holds
         6.  d_chart_scale_take
         7.  d_chart_scale_settle
    4.  Asking one
         1.  d_chart_scale_share
         2.  d_chart_scale_value
         3.  d_chart_scale_room
         4.  d_chart_scale_ground
         5.  d_chart_scale_side
         6.  d_chart_scale_ticks
         7.  d_chart_scale_write
*/

#ifndef DJINTERP_C_CHART_SCALE_H
#define DJINTERP_C_CHART_SCALE_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"                  // framework root
#include "../../../c/text/numeric/number_text.h"  // dj_number_text
#include "../../../c/text/text_intern.h"          // dj_text_intern
#include "./chart_frame.h"                        // dj_chart_type
#include "./chart_time.h"                         // dj_chart_period
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SCALES
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// D_CHART_WORD
//   constant: the room for what is written at a number, its end included.
#define D_CHART_WORD D_NUMBER_TEXT_MAX

// 1.1.2
struct dj_chart_scale;

// dj_chart_bend_fn
//   callback: where on a straight line a number is, further on for a greater
// one; or which number is at a place of that line.
typedef double (*dj_chart_bend_fn)(
    const struct dj_chart_scale* _scale,
    double                       _value
);

// 1.1.3
// dj_chart_holds_fn
//   callback: whether a number can be on a scale at all; one that can not is
// not shown.
typedef bool (*dj_chart_holds_fn)(
    const struct dj_chart_scale* _scale,
    double                       _value
);

// 1.1.4
// dj_chart_round_fn
//   callback: moves begin and end out, where they are found and not said, to
// where a person would have them for about so many ticks, and sets step.
typedef void (*dj_chart_round_fn)(
    struct dj_chart_scale* _scale,
    double                 _wanted
);

// 1.1.5
// dj_chart_ticks_fn
//   callback: a scale's ticks, the least first, as many as there is room for,
// and how many that is.
typedef uint32_t (*dj_chart_ticks_fn)(
    const struct dj_chart_scale* _scale,
    double*                      _out,
    uint32_t                     _room
);

// 1.1.6
// dj_chart_write_fn
//   callback: writes a number, terminated, and gives its length.
typedef size_t (*dj_chart_write_fn)(
    const struct dj_chart_scale* _scale,
    double                       _value,
    char                         _out[D_CHART_WORD]
);

// 1.1.7
// dj_chart_measure
//   struct: how a scale goes from a number to a part of the way. A function
// that is NULL is the one of a plain scale; bend and unbend are both there, or
// neither.
struct dj_chart_measure
{
    const char*       name;
    dj_chart_bend_fn  bend;    // to the straight line
    dj_chart_bend_fn  unbend;  // and back
    dj_chart_holds_fn holds;
    dj_chart_round_fn round;
    dj_chart_ticks_fn ticks;
    dj_chart_write_fn write;
};

// 1.1.8
// dj_chart_scale
//   struct: a scale: what a program says of it, and what is found.
struct dj_chart_scale
{
    const struct dj_chart_measure* measure;      // NULL for the one that goes
                                                 // with what is on it
    double                         from;         // where it begins; not a
                                                 // number for where what is on
                                                 // it does
    double                         to;           // where it ends, the same way
    bool                           zero;         // 0 is on it, whatever else is
    bool                           exact;        // it ends where what is on it
                                                 // does
    bool                           turned;       // it goes the other way
    bool                           shown;        // it has an axis, or a key
    bool                           ruled;        // a line goes across at each
                                                 // tick; one that has neither
                                                 // has no line at 0
    bool                           all;          // names that are in no row
                                                 // have a room too
    bool                           percent;      // its numbers are parts,
                                                 // written as so many of a
                                                 // hundred
    bool                           full;         // they are written in full, as
                                                 // years are, and not counted
                                                 // in thousands
    int                            places;       // their decimals; below 0 for
                                                 // as many as they need
    double                         pad;          // how much of it is left free
                                                 // at each end that is found
    double                         number;       // the measure's own: what a
                                                 // logarithm is of, or which
                                                 // power; 0 for 10, and 0.5
    double                         middle;       // colours go two ways from
                                                 // here; not a number for one
                                                 // way
    double                         least_drawn;  // what the least is drawn as:
                                                 // how large, how wide
    double                         most_drawn;   // and the most; both 0 for
                                                 // what is common
    uint32_t                       ticks;        // about how many; 0 for as
                                                 // many as fit
    struct dj_number_text          format;       // the marks in its numbers,
                                                 // and their unit
    struct dj_number_large         large;        // the words for large ones
    const char* const*             months;       // the twelve, as they are
                                                 // written; NULL for them in
                                                 // English
    const char*                    label;        // what it is called, "" for
                                                 // nothing; NULL for what its
                                                 // column is
    const void*                    how;          // a program's own measure's

    enum dj_chart_type           type;    // of what is on it
    const struct dj_text_intern* names;   // of names: all there are
    const uint32_t*              rooms;   // which room each has, from 0, or
                                          // D_CHART_NO_NAME for none; NULL
                                          // where each has its own
    const uint32_t*              order;   // which name is in each room; NULL
                                          // the same
    uint32_t                     count;   // how many rooms
    double                       least;   // of all that is on it
    double                       most;    // less than the least for nothing
    bool                         whole;   // none of it has a fraction
    double                       begin;   // where it begins and ends
    double                       end;
    double                       first;   // the same, bent
    double                       last;
    double                       step;    // from one tick to the next
    struct dj_chart_period       period;  // the same, of times
    double                       divide;  // what its numbers are counted in,
    const char*                  suffix;  // and what says so
};

// 1.2    Measures
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief A measure that is as far as the number is.
 *
 * @return it.
 */
const struct dj_chart_measure*
d_chart_linear(void);

// 1.2.2
/**
 * @brief A measure by the logarithm: as far for as many times as much.
 *
 * @return it.
 */
const struct dj_chart_measure*
d_chart_log(void);

// 1.2.3
/**
 * @brief A measure by a power of the number: its root, unless another is said.
 *
 * @return it.
 */
const struct dj_chart_measure*
d_chart_power(void);

// 1.2.4
/**
 * @brief A measure of times: its ticks are where hours, days, months and years
 *        begin.
 *
 * @return it.
 */
const struct dj_chart_measure*
d_chart_calendar(void);

// 1.2.5
/**
 * @brief A measure of names: a room for each, as wide as another's, one after
 *        another.
 *
 * @return it.
 */
const struct dj_chart_measure*
d_chart_named(void);

// 1.3    Making one
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Begins with nothing on it, and nothing said.
 *
 * @param[out] _scale  the scale.
 */
void
d_chart_scale_init(
    struct dj_chart_scale* _scale
);

// 1.3.2
/**
 * @brief The measure of a scale: its own, or the one for what is on it.
 *
 * @param[in] _scale  the scale.
 * @return it.
 */
const struct dj_chart_measure*
d_chart_scale_measure(
    const struct dj_chart_scale* _scale
);

// 1.3.3
/**
 * @brief Where on its scale's straight line a number is.
 *
 * @param[in] _scale  the scale.
 * @param[in] _value  the number, one the scale holds.
 * @return it, further on for a greater one.
 */
double
d_chart_scale_bend(
    const struct dj_chart_scale* _scale,
    double                       _value
);

// 1.3.4
/**
 * @brief Which number is at a place of that line.
 *
 * @param[in] _scale  the scale.
 * @param[in] _place  the place.
 * @return it.
 */
double
d_chart_scale_unbend(
    const struct dj_chart_scale* _scale,
    double                       _place
);

// 1.3.5
/**
 * @brief Whether a number can be on a scale.
 *
 * @param[in] _scale  the scale.
 * @param[in] _value  the number.
 * @return false for one that is missing, or that its measure has no place for.
 */
bool
d_chart_scale_holds(
    const struct dj_chart_scale* _scale,
    double                       _value
);

// 1.3.6
/**
 * @brief Shows a scale a number that is to be on it.
 *
 * @param[in,out] _scale  the scale.
 * @param[in]     _value  the number; one it does not hold is passed over.
 */
void
d_chart_scale_take(
    struct dj_chart_scale* _scale,
    double                 _value
);

// 1.3.7
/**
 * @brief Finds where a scale begins and ends, for about so many ticks. May be
 *        asked again, for another number of them.
 *
 * @param[in,out] _scale   the scale.
 * @param[in]     _wanted  about how many ticks.
 */
void
d_chart_scale_settle(
    struct dj_chart_scale* _scale,
    double                 _wanted
);

// 1.4    Asking one
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Which part of the way a number is.
 *
 * @param[in] _scale  the scale, settled.
 * @param[in] _value  the number.
 * @return it, from 0 to 1, and past that for one that is past an end; not a
 *         number for one that has no place.
 */
double
d_chart_scale_share(
    const struct dj_chart_scale* _scale,
    double                       _value
);

// 1.4.2
/**
 * @brief Which number is at a part of the way.
 *
 * @param[in] _scale  the scale, settled.
 * @param[in] _share  the part.
 * @return it; of names, which of them has its room there.
 */
double
d_chart_scale_value(
    const struct dj_chart_scale* _scale,
    double                       _share
);

// 1.4.3
/**
 * @brief How much of a scale one of its names has.
 *
 * @param[in] _scale  the scale.
 * @return it; 0 for a scale that is not of names.
 */
D_STATIC_INLINE
double
d_chart_scale_room(
    const struct dj_chart_scale* _scale
)
{
    return ( (_scale->type == D_CHART_NAME) &&
             (_scale->count > 0u) ) ? (1.0 / (double)_scale->count) : 0.0;
}

// 1.4.4
/**
 * @brief Where on a scale marks stand: at 0, or where it begins if that is not
 *        on it.
 *
 * @param[in] _scale  the scale, settled.
 * @return which part of the way that is.
 */
double
d_chart_scale_ground(
    const struct dj_chart_scale* _scale
);

// 1.4.5
/**
 * @brief How far a number is from the middle of a scale, for a colour that goes
 *        two ways.
 *
 * @param[in] _scale  the scale, settled, with a middle.
 * @param[in] _value  the number.
 * @return it, from -1 to 1, as far one way as the other for as much.
 */
double
d_chart_scale_side(
    const struct dj_chart_scale* _scale,
    double                       _value
);

// 1.4.6
/**
 * @brief A scale's ticks.
 *
 * @param[in]  _scale  the scale, settled.
 * @param[out] _out    receives their numbers, the least first.
 * @param[in]  _room   how many there is room for.
 * @return how many.
 */
uint32_t
d_chart_scale_ticks(
    const struct dj_chart_scale* _scale,
    double*                      _out,
    uint32_t                     _room
);

// 1.4.7
/**
 * @brief Writes a number as it is at a scale's ticks.
 *
 * @param[in]  _scale  the scale, settled.
 * @param[in]  _value  the number.
 * @param[out] _out    receives it, terminated.
 * @return its length.
 */
size_t
d_chart_scale_write(
    const struct dj_chart_scale* _scale,
    double                       _value,
    char                         _out[D_CHART_WORD]
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CHART_SCALE_H
