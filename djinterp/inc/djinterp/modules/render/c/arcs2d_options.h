/*******************************************************************************
* djinterp [render]                                             arcs2d_options.h
*
* How a row of things and its arcs are drawn: the options of arcs2d.h, in a
* header of their own.
*
* HOW TO USE
* ----------
*     struct dj_arcs2d_options options;
*
*     d_arcs2d_options_init(&options);
*     options.across = true;
*
* OPTIONS
* -------
*   dj_arcs2d_options:
*     across  whether the row goes to the right, its arcs over it and its names
*             aslant under it; if not, down, its arcs to the right; false
*     arrows  whether an arc says which way it goes; false
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/arcs2d_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How a row is drawn
         1.  dj_arcs2d_options
         2.  d_arcs2d_options_init
*/

#ifndef DJINTERP_C_RENDER_ARCS2D_OPTIONS_H
#define DJINTERP_C_RENDER_ARCS2D_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How a row is drawn
//------------------------------------------------------------------------------
// 1.1.1
// dj_arcs2d_options
//   struct: how a row is drawn; what each does is under OPTIONS above.
struct dj_arcs2d_options
{
    bool across;
    bool arrows;
};

// 1.1.2
/**
 * @brief Sets the options to their defaults.
 *
 * @param[out] _options  the options.
 */
void
d_arcs2d_options_init(
    struct dj_arcs2d_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_ARCS2D_OPTIONS_H
