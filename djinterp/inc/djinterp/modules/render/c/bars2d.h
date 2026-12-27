/*******************************************************************************
* djinterp [render]                                                     bars2d.h
*
* Bars: how much there is of each thing, by a length, which is what an eye
* compares best; and so a bar begins at nothing, whatever the numbers are. The
* bars of one place stand side by side, or on one another; those of a histogram
* touch, for the sizes they count do.
*   Where each bar has its number at its end there is no scale beside them, and
* the longest has all the room there is.
*
* HOW TO USE
* ----------
*     struct dj_bars2d bars;
*
*     if (d_bars2d_lay(&bars, &chart, NULL))
*     {
*         d_bars2d_draw(&bars, &scene);
*     }
*
* OPTIONS
* -------
*   dj_bars2d_options, in bars2d_options.h; and the chart's own, in
* chart2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/bars2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BARS
    ----
    1.  The type
         1.  dj_bars2d
    2.  Laying them out
         1.  d_bars2d_along
         2.  d_bars2d_out
         3.  d_bars2d_lay
         4.  d_bars2d_box
2.  DRAWING THEM
    ------------
    1.  All of them
         1.  d_bars2d_draw
*/

#ifndef DJINTERP_C_RENDER_BARS2D_H
#define DJINTERP_C_RENDER_BARS2D_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./affine2d.h"           // dj_rect2d
#include "./bars2d_options.h"     // dj_bars2d_options
#include "./chart2d.h"            // dj_chart2d
#include "./scene2d.h"            // dj_scene2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  BARS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// dj_bars2d
//   struct: the bars of a chart, laid out. Out is the way their numbers go, and
// along the way their places do.
struct dj_bars2d
{
    struct dj_chart2d*       chart;
    struct dj_bars2d_options how;
    bool                     up;        // the numbers go up; if not, right
    bool                     stacked;   // the runs stand on one another
    bool                     labelled;  // each has its number
    bool                     keyed;     // the runs have keys
    double                   thick;     // how thick a bar is
    double                   apart;     // from one's near side to the next's
    double                   least;     // how far the numbers go
    double                   most;
};

// 1.2    Laying them out
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief The axis the places are along.
 *
 * @param[in] _bars  the bars.
 * @return it.
 */
D_STATIC_INLINE
struct dj_axis2d*
d_bars2d_along(
    const struct dj_bars2d* _bars
)
{
    return (_bars->up) ? &_bars->chart->axes.x : &_bars->chart->axes.y;
}

// 1.2.2
/**
 * @brief The axis the numbers are along.
 *
 * @param[in] _bars  the bars.
 * @return it.
 */
D_STATIC_INLINE
struct dj_axis2d*
d_bars2d_out(
    const struct dj_bars2d* _bars
)
{
    return (_bars->up) ? &_bars->chart->axes.y : &_bars->chart->axes.x;
}

// 1.2.3
/**
 * @brief Lays the runs of a chart out as bars, its axes with them.
 *
 * @param[out]    _out      the bars, which hold no memory of their own.
 * @param[in,out] _chart    the chart, which outlives them.
 * @param[in]     _options  how they are drawn; NULL for the defaults.
 * @return true, or false without memory.
 */
bool
d_bars2d_lay(
    struct dj_bars2d*               _out,
    struct dj_chart2d*              _chart,
    const struct dj_bars2d_options* _options
);

// 1.2.4
/**
 * @brief The box of a bar.
 *
 * @param[in] _bars   the bars.
 * @param[in] _run    which run it is of.
 * @param[in] _place  where it stands.
 * @return it; of no length for nothing.
 */
struct dj_rect2d
d_bars2d_box(
    const struct dj_bars2d* _bars,
    uint32_t                _run,
    uint32_t                _place
);


//==============================================================================
// 2.  DRAWING THEM
//==============================================================================

// 2.1    All of them
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Draws a chart of bars: its title and its keys, its axes, the bars of
 *        each run in a group, the rules, and the numbers.
 *
 * @param[in]     _bars   the bars.
 * @param[in,out] _scene  the scene.
 */
void
d_bars2d_draw(
    const struct dj_bars2d* _bars,
    struct dj_scene2d*      _scene
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_BARS2D_H
