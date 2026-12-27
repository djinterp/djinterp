/*******************************************************************************
* djinterp [render]                                             dots2d_options.h
*
* How dots are drawn: the options of dots2d.h, in a header of their own.
*
* HOW TO USE
* ----------
*     struct dj_dots2d_options options;
*
*     d_dots2d_options_init(&options);
*     options.trend = true;
*
* OPTIONS
* -------
*   dj_dots2d_options:
*     words  whether dots have their names beside them, where there is room:
*            D_CHART2D_WORDS_FITTING for a few dots, _ALL or _NONE
*     trend  whether the straight line that is least far from the dots of each
*            run is drawn, those that are past the ends of a scale among them;
*            false
*     sized  whether a dot is as large as it says there is much; false
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/dots2d_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How dots are drawn
         1.  dj_dots2d_options
         2.  d_dots2d_options_init
*/

#ifndef DJINTERP_C_RENDER_DOTS2D_OPTIONS_H
#define DJINTERP_C_RENDER_DOTS2D_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./chart2d_options.h"    // dj_chart2d_words


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How dots are drawn
//------------------------------------------------------------------------------
// 1.1.1
// dj_dots2d_options
//   struct: how dots are drawn; what each does is under OPTIONS above.
struct dj_dots2d_options
{
    enum dj_chart2d_words words;
    bool                  trend;
    bool                  sized;
};

// 1.1.2
/**
 * @brief Sets the options to their defaults.
 *
 * @param[out] _options  the options.
 */
void
d_dots2d_options_init(
    struct dj_dots2d_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_DOTS2D_OPTIONS_H
