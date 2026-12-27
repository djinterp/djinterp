/*******************************************************************************
* djinterp [render]                                             bars2d_options.h
*
* How bars are drawn: the options of bars2d.h, in a header of their own.
*
* HOW TO USE
* ----------
*     struct dj_bars2d_options options;
*
*     d_bars2d_options_init(&options);
*     options.stack = D_CHART2D_STACK_SHARE;
*
* OPTIONS
* -------
*   dj_bars2d_options:
*     way        D_BARS2D_WAY_UP or _RIGHT; or _FITTING, which is up unless the
*                names would not fit under them
*     stack      whether the bars of one place stand on one another
*                (chart2d_options.h), and not side by side; D_CHART2D_STACK_NONE
*     words      whether each bar has its number: D_CHART2D_WORDS_FITTING for
*                the few of a single run, _ALL or _NONE. Bars that stand on
*                others have theirs in them, where they are asked for
*     thickness  how thick a bar may be; 24
*     bins       what the bars of a histogram stand on (bins2d.h), which touch
*                and go up; NULL for bars that stand over names
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/bars2d_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How bars are drawn
         1.  dj_bars2d_way
         2.  dj_bars2d_options
         3.  d_bars2d_options_init
*/

#ifndef DJINTERP_C_RENDER_BARS2D_OPTIONS_H
#define DJINTERP_C_RENDER_BARS2D_OPTIONS_H 1

// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./chart2d_options.h"    // dj_chart2d_stack
#include "./scale2d.h"            // dj_scale2d


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How bars are drawn
//------------------------------------------------------------------------------
// 1.1.1
// dj_bars2d_way
//   enum: which way bars go.
enum dj_bars2d_way
{
    D_BARS2D_WAY_FITTING = 0,
    D_BARS2D_WAY_UP      = 1,
    D_BARS2D_WAY_RIGHT   = 2
};

// 1.1.2
// dj_bars2d_options
//   struct: how bars are drawn; what each does is under OPTIONS above.
struct dj_bars2d_options
{
    enum dj_bars2d_way       way;
    enum dj_chart2d_stack    stack;
    enum dj_chart2d_words    words;
    double                   thickness;
    const struct dj_scale2d* bins;
};

// 1.1.3
/**
 * @brief Sets the options to their defaults.
 *
 * @param[out] _options  the options.
 */
void
d_bars2d_options_init(
    struct dj_bars2d_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_BARS2D_OPTIONS_H
