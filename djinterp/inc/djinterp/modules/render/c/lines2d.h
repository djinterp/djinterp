/*******************************************************************************
* djinterp [render]                                                    lines2d.h
*
* Lines and areas: numbers along something that has an order, joined because
* what is between two of them is there too. A line stops where a number is
* missing, and goes on over a place its run does not have. What an area is for
* is adding up: its runs can stand one on another.
*   A few lines that end apart have their names there, each with its last
* number; others have keys.
*
* HOW TO USE
* ----------
*     struct dj_lines2d lines;
*
*     chart.places = years;        // numbers; or names, for days
*
*     if (d_lines2d_lay(&lines, &chart, NULL))
*     {
*         d_lines2d_draw(&lines, &scene);
*     }
*
*     d_lines2d_release(&lines);
*
* OPTIONS
* -------
*   dj_lines2d_options, in lines2d_options.h; and the chart's own, in
* chart2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/lines2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LINES
    -----
    1.  The type
         1.  dj_lines2d
    2.  Laying them out
         1.  d_lines2d_lay
         2.  d_lines2d_release
2.  DRAWING THEM
    ------------
    1.  All of them
         1.  d_lines2d_draw
*/

#ifndef DJINTERP_C_RENDER_LINES2D_H
#define DJINTERP_C_RENDER_LINES2D_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./affine2d.h"           // dj_point2d
#include "./chart2d.h"            // dj_chart2d
#include "./lines2d_options.h"    // dj_lines2d_options
#include "./scene2d.h"            // dj_scene2d


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  LINES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// dj_lines2d
//   struct: the lines of a chart, laid out.
struct dj_lines2d
{
    struct dj_chart2d*        chart;
    struct dj_lines2d_options how;
    bool                      stacked;  // the areas stand on one another
    bool                      ended;    // each line has its name at its end
    bool                      cut;      // a number is past an end of the scale,
                                        // and the lines end at the plot
    bool                      keyed;    // the runs have keys
    struct dj_point2d*        tops;     // room for a part of a line, and
    struct dj_point2d*        lows;     // for what it stands on
};

// 1.2    Laying them out
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Lays the runs of a chart out as lines, its axes with them.
 *
 * @param[out]    _out      the lines, which d_lines2d_release frees.
 * @param[in,out] _chart    the chart, which outlives them.
 * @param[in]     _options  how they are drawn; NULL for the defaults.
 * @return true, or false without memory; released either way.
 */
bool
d_lines2d_lay(
    struct dj_lines2d*               _out,
    struct dj_chart2d*               _chart,
    const struct dj_lines2d_options* _options
);

// 1.2.2
/**
 * @brief Frees what lines hold.
 *
 * @param[in,out] _lines  the lines.
 */
void
d_lines2d_release(
    struct dj_lines2d* _lines
);


//==============================================================================
// 2.  DRAWING THEM
//==============================================================================

// 2.1    All of them
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Draws a chart of lines: its title and its keys, its axes, the areas
 *        for no line to be under one, the rules, and the lines, the first over
 *        the others.
 *
 * @param[in]     _lines  the lines.
 * @param[in,out] _scene  the scene.
 */
void
d_lines2d_draw(
    const struct dj_lines2d* _lines,
    struct dj_scene2d*       _scene
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_LINES2D_H
