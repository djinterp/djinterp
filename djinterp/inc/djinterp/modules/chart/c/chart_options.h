/*******************************************************************************
* djinterp [chart]                                               chart_options.h
*
* How a chart is drawn that is not in its data: how large it is, what it looks
* like, in what space, and what its panels share.
*
* HOW TO USE
* ----------
*     chart.options.width     = 900.0;
*     chart.options.look      = d_look2d_of(&dark);
*     chart.options.space     = d_chart_round(D_CHART_WAY_Y);
*     chart.options.own_y     = true;
*
* OPTIONS
* -------
*   This header is them.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/chart/c/chart_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  Of a chart
         1.  dj_chart_options
    2.  As they are
         1.  d_chart_options_default
*/

#ifndef DJINTERP_C_CHART_OPTIONS_H
#define DJINTERP_C_CHART_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"    // framework root
#include "../../render/c/look2d.h"  // dj_look2d
#include "./chart_space.h"          // dj_chart_space
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    Of a chart
//------------------------------------------------------------------------------
// 1.1.1
// dj_chart_options
//   struct: how a chart is drawn.
struct dj_chart_options
{
    double                x;       // where its near corner is
    double                y;
    double                width;
    double                height;
    double                margin;  // the paper about it in a picture of its own
                                   // (d_chart_picture), as far as a twelfth of
                                   // the lesser side
    struct dj_look2d      look;    // its colours, its text, and what each part
                                   // of it is called
    struct dj_chart_space space;
    bool                  keys;    // what its colours, sizes and symbols are is
                                   // said over it, where that leaves it half of
                                   // the room or more
    const char*           others;  // what the names past those that have a
                                   // colour or a symbol of their own are called
                                   // in the one key for them, after how many
                                   // they are; NULL for "others"
    bool                  own_x;   // each panel has a scale of its own, and not
                                   // the one of all of them
    bool                  own_y;
    uint32_t              wrap;    // how many panels are side by side, where
                                   // they are by one column; 0 for as many as
                                   // leave each of them a good shape
    double                used;    // how much of a name's room is used by what
                                   // stands there, up to 1
    uint32_t              first;   // what the first thing drawn is called in
                                   // the scene, those after it by the numbers
                                   // after it; 0 for nothing
};

// 1.2    As they are
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief A chart's options as they are until a program sets them.
 *
 * @return them: 640 by 400 on white, 16 of it about the chart, flat, with keys.
 */
struct dj_chart_options
d_chart_options_default(void);

D_EXTERN_C_END


#endif  // DJINTERP_C_CHART_OPTIONS_H
