/*******************************************************************************
* djinterp [render]                                                    parts2d.h
*
* What a whole is made of: a ring with the whole in the middle of it, a pie, or
* one bar in parts. An eye tells few angles apart, so the parts are few: what is
* past the most there may be goes together as the rest; and each has its name,
* its number and its share in a list beside it, which is where they are read.
*   The chart has no runs and no axes here: only its title, its look, its room,
* and in out what the numbers are.
*
* HOW TO USE
* ----------
*     struct dj_parts2d_part parts[3];
*     struct dj_parts2d      whole;
*
*     parts[0] = d_parts2d_part_of("Rent", 1200.0);
*     parts[1] = d_parts2d_part_of("Food", 640.0);
*     parts[2] = d_parts2d_part_of("Travel", 210.0);
*     d_parts2d_lay(&whole, &chart, parts, 3u, NULL);
*     d_parts2d_draw(&whole, &scene);
*
* OPTIONS
* -------
*   dj_parts2d_options, in parts2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/parts2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PARTS
    -----
    1.  The types
         1.  dj_parts2d_part
         2.  dj_parts2d
         3.  d_parts2d_part_of
    2.  Laying them out
         1.  d_parts2d_lay
         2.  d_parts2d_write_share
2.  DRAWING THEM
    ------------
    1.  All of it
         1.  d_parts2d_draw
*/

#ifndef DJINTERP_C_RENDER_PARTS2D_H
#define DJINTERP_C_RENDER_PARTS2D_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"                  // framework root
#include "../../../c/text/numeric/number_text.h"  // D_NUMBER_TEXT_MAX
#include "./chart2d.h"                            // dj_chart2d
#include "./parts2d_options.h"                    // dj_parts2d_options
#include "./scene2d.h"                            // dj_scene2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PARTS
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// dj_parts2d_part
//   struct: a part of a whole. What is under "found" is written when they are
// laid out.
struct dj_parts2d_part
{
    const char*             label;  // terminated
    double                  value;  // one that is not above 0 is no part
    struct dj_scene2d_paint paint;  // its own; none for a hue of the look's
    uint32_t                ref;    // what it is called in a scene; 0 for
                                    // nothing
    uint32_t                at;     // found: which it was among those that were
                                    // given; the most there is for the rest
    uint32_t                many;   // found: how many went together in it
};

// 1.1.2
// dj_parts2d
//   struct: the parts of a whole, laid out.
struct dj_parts2d
{
    const struct dj_chart2d*  chart;
    struct dj_parts2d_options how;
    struct dj_parts2d_part*   parts;  // the program's
    uint32_t                  count;  // how many there are of them now
    double                    all;    // the whole
};

// 1.1.3
/**
 * @brief A part in a hue of the look's.
 *
 * @param[in] _label  what it is called, terminated.
 * @param[in] _value  how much it is.
 * @return it.
 */
D_STATIC_INLINE
struct dj_parts2d_part
d_parts2d_part_of(
    const char* _label,
    double      _value
)
{
    struct dj_parts2d_part part;  // filled before it is read

    part.label = _label;
    part.value = _value;
    part.paint = d_scene2d_paint_none();
    part.ref   = 0u;
    part.at    = 0u;
    part.many  = 1u;

    return part;
}

// 1.2    Laying them out
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Lays the parts of a whole out: leaves out what is none, puts the rest
 *        in their order, gives those a hue that have no colour, and puts the
 *        least of them together where there are many.
 *
 * @param[out]    _out      the whole, which holds no memory.
 * @param[in]     _chart    the chart, which outlives it.
 * @param[in,out] _parts    the parts, which do too; receives them in their
 *                          order.
 * @param[in]     _count    how many.
 * @param[in]     _options  how they are drawn; NULL for the defaults.
 */
void
d_parts2d_lay(
    struct dj_parts2d*               _out,
    const struct dj_chart2d*         _chart,
    struct dj_parts2d_part*          _parts,
    uint32_t                         _count,
    const struct dj_parts2d_options* _options
);

// 1.2.2
/**
 * @brief Writes how many of a hundred a part of the whole is.
 *
 * @param[in]  _parts  the parts.
 * @param[in]  _value  the part.
 * @param[out] _out    receives the text, terminated.
 * @return its length.
 */
size_t
d_parts2d_write_share(
    const struct dj_parts2d* _parts,
    double                   _value,
    char                     _out[D_NUMBER_TEXT_MAX]
);


//==============================================================================
// 2.  DRAWING THEM
//==============================================================================

// 2.1    All of it
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Draws a whole in its parts: the title, the whole, and the list of the
 *        parts beside it or under it.
 *
 * @param[in]     _parts  the parts.
 * @param[in,out] _scene  the scene.
 */
void
d_parts2d_draw(
    const struct dj_parts2d* _parts,
    struct dj_scene2d*       _scene
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_PARTS2D_H
