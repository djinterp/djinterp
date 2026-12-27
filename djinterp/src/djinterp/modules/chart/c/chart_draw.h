/*******************************************************************************
* djinterp [chart]                                                  chart_draw.h
*
* How a chart that is found is drawn: its title and its keys over it, its panels
* in a grid with the axes about them, and in each the marks of every layer.
*   Not the program's: chart.h is.
*
* HOW TO USE
* ----------
*   Include it.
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
* path:      /src/djinterp/modules/chart/c/chart_draw.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE CHART
    ---------
    1.  All of it
         1.  d_internal_chart_draw
*/

#ifndef DJINTERP_C_CHART_DRAW_H
#define DJINTERP_C_CHART_DRAW_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/chart/c/chart.h"  // dj_chart
#include "../../../../../inc/djinterp/modules/render/c/scene2d.h"  // dj_scene2d
#include "./chart_lay.h"  // dj_chart_laid


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE CHART
//==============================================================================

// 1.1    All of it
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Draws a chart, the group that is open in the scene being where it
 *        goes.
 *
 * @param[in]     _chart  the chart.
 * @param[in,out] _laid   what is found.
 * @param[in,out] _scene  the scene.
 * @return true, or false without memory, and the scene as it was.
 */
bool
d_internal_chart_draw(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid,
    struct dj_scene2d*     _scene
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CHART_DRAW_H
