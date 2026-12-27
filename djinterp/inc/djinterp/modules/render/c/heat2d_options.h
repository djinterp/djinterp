/*******************************************************************************
* djinterp [render]                                             heat2d_options.h
*
* How a heat map is drawn: the options of heat2d.h, in a header of their own.
*
* HOW TO USE
* ----------
*     struct dj_heat2d_options options;
*
*     d_heat2d_options_init(&options);
*     options.middle = 20.0;
*
* OPTIONS
* -------
*   dj_heat2d_options:
*     words   whether a cell has its number, where it fits:
*             D_CHART2D_WORDS_NONE for not, or else so; D_CHART2D_WORDS_FITTING
*     middle  the number that two hues go out from; not a number, for 0 where
*             the numbers go below it and above it, and for one hue where they
*             do not
*   How far the colours go is the chart's from and to, and whether it says what
* they are its keys (chart2d_options.h).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/heat2d_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How a heat map is drawn
         1.  dj_heat2d_options
         2.  d_heat2d_options_init
*/

#ifndef DJINTERP_C_RENDER_HEAT2D_OPTIONS_H
#define DJINTERP_C_RENDER_HEAT2D_OPTIONS_H 1

// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./chart2d_options.h"    // dj_chart2d_words


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How a heat map is drawn
//------------------------------------------------------------------------------
// 1.1.1
// dj_heat2d_options
//   struct: how a heat map is drawn; what each does is under OPTIONS above.
struct dj_heat2d_options
{
    enum dj_chart2d_words words;
    double                middle;
};

// 1.1.2
/**
 * @brief Sets the options to their defaults.
 *
 * @param[out] _options  the options.
 */
void
d_heat2d_options_init(
    struct dj_heat2d_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_HEAT2D_OPTIONS_H
