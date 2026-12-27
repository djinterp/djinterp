/*******************************************************************************
* djinterp [render]                                                     dots2d.h
*
* Dots: two numbers of each of many things, one across and the other up, which
* shows whether the two go together, and what does not go with the rest. A third
* number may say how large a dot is, and its run what colour.
*   The chart's runs say what the colours are; a dot has its numbers itself, and
* the runs none. Where there are very many, dots are small, one shows through
* another, and none is found by a pointer.
*
* HOW TO USE
* ----------
*     struct dj_dots2d_dot dots[3];
*     struct dj_dots2d     cloud;
*
*     dots[0] = d_dots2d_dot_of(120.0, 8.1, "Ada");
*     ...
*     chart.runs      = &run;     // d_chart2d_run_of(label, paint, NULL)
*     chart.run_count = 1u;
*     d_dots2d_lay(&cloud, &chart, dots, 3u, NULL);
*     d_dots2d_draw(&cloud, &scene);
*
* OPTIONS
* -------
*   dj_dots2d_options, in dots2d_options.h; and the chart's own, in
* chart2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/dots2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DOTS
    ----
    1.  The types
         1.  dj_dots2d_dot
         2.  dj_dots2d
         3.  D_DOTS2D_RING
         4.  d_dots2d_dot_of
    2.  Laying them out
         1.  d_dots2d_lay
         2.  d_dots2d_shows
         3.  d_dots2d_box
2.  DRAWING THEM
    ------------
    1.  All of them
         1.  d_dots2d_draw
*/

#ifndef DJINTERP_C_RENDER_DOTS2D_H
#define DJINTERP_C_RENDER_DOTS2D_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./affine2d.h"           // dj_rect2d
#include "./chart2d.h"            // dj_chart2d
#include "./dots2d_options.h"     // dj_dots2d_options
#include "./scene2d.h"            // dj_scene2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  DOTS
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// dj_dots2d_dot
//   struct: a dot. One with a number missing is not drawn, nor one that is past
// the ends of the scales.
struct dj_dots2d_dot
{
    double      x;
    double      y;
    double      much;    // how much there is of it, 0 or more
    const char* label;   // terminated; "" for nothing
    uint32_t    run;     // which of the chart's runs it is of
    uint32_t    ref;     // what it is called in a scene; 0 for nothing
    bool        picked;  // it is lined with ink, and not with paper
};

// 1.1.2
// dj_dots2d
//   struct: the dots of a chart, laid out.
struct dj_dots2d
{
    struct dj_chart2d*          chart;
    struct dj_dots2d_options    how;
    const struct dj_dots2d_dot* dots;   // the program's
    uint32_t                    dot_count;
    uint32_t                    count;  // how many have both their numbers
    double                      most;   // the most there is of one
    bool                        many;   // too many to be told apart
    bool                        keyed;  // the runs have keys
};

// 1.1.3
// D_DOTS2D_RING
//   constant: how wide the paper about a dot is, or its line where it is
// picked.
#define D_DOTS2D_RING 2.0

// 1.1.4
/**
 * @brief A dot of the first run, with no size of its own.
 *
 * @param[in] _x      its number across.
 * @param[in] _y      its number up.
 * @param[in] _label  what it is called, terminated.
 * @return it.
 */
D_STATIC_INLINE
struct dj_dots2d_dot
d_dots2d_dot_of(
    double      _x,
    double      _y,
    const char* _label
)
{
    struct dj_dots2d_dot dot;  // filled before it is read

    dot.x      = _x;
    dot.y      = _y;
    dot.much   = 0.0;
    dot.label  = _label;
    dot.run    = 0u;
    dot.ref    = 0u;
    dot.picked = false;

    return dot;
}

// 1.2    Laying them out
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Lays dots out, and the axes of their chart with them.
 *
 * @param[out]    _out      the dots, which hold no memory.
 * @param[in,out] _chart    the chart, which outlives them.
 * @param[in]     _dots     the dots, which do too.
 * @param[in]     _count    how many.
 * @param[in]     _options  how they are drawn; NULL for the defaults.
 */
void
d_dots2d_lay(
    struct dj_dots2d*               _out,
    struct dj_chart2d*              _chart,
    const struct dj_dots2d_dot*     _dots,
    uint32_t                        _count,
    const struct dj_dots2d_options* _options
);

// 1.2.2
/**
 * @brief Whether a dot is drawn: it has both its numbers, and they are on the
 *        scales.
 *
 * @param[in] _dots  the dots.
 * @param[in] _at    which dot, from 0.
 * @return true if so.
 */
bool
d_dots2d_shows(
    const struct dj_dots2d* _dots,
    uint32_t                _at
);

// 1.2.3
/**
 * @brief Where a dot is, and how large: as much paper for as much of what its
 *        size says.
 *
 * @param[in] _dots  the dots.
 * @param[in] _at    which dot, from 0.
 * @return its box.
 */
struct dj_rect2d
d_dots2d_box(
    const struct dj_dots2d* _dots,
    uint32_t                _at
);


//==============================================================================
// 2.  DRAWING THEM
//==============================================================================

// 2.1    All of them
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Draws a chart of dots: its title and its keys, its axes, the rules,
 *        the lines through the dots, the dots, and the names of those that have
 *        room.
 *
 * @param[in]     _dots   the dots.
 * @param[in,out] _scene  the scene.
 */
void
d_dots2d_draw(
    const struct dj_dots2d* _dots,
    struct dj_scene2d*      _scene
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_DOTS2D_H
