/*******************************************************************************
* djinterp [render]                                            parts2d_options.h
*
* How the parts of a whole are drawn: the options of parts2d.h, in a header of
* their own.
*
* HOW TO USE
* ----------
*     struct dj_parts2d_options options;
*
*     d_parts2d_options_init(&options);
*     options.way = D_PARTS2D_WAY_BAR;
*
* OPTIONS
* -------
*   dj_parts2d_options:
*     way       D_PARTS2D_WAY_RING, with the whole in its middle; _PIE; or _BAR,
*               one bar in parts; a ring
*     sorted    whether the largest comes first; true
*     most      how many parts there are at the most, from 2 to 24: what is past
*               them goes together as the rest; 6
*     rest      what the rest is called; "Other"
*     rest_ref  what it is called in a scene; 0 for nothing
*     ref       what all the parts are, together; 0 for nothing
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/parts2d_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How parts are drawn
         1.  dj_parts2d_way
         2.  dj_parts2d_options
         3.  d_parts2d_options_init
*/

#ifndef DJINTERP_C_RENDER_PARTS2D_OPTIONS_H
#define DJINTERP_C_RENDER_PARTS2D_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How parts are drawn
//------------------------------------------------------------------------------
// 1.1.1
// dj_parts2d_way
//   enum: what a whole is drawn as.
enum dj_parts2d_way
{
    D_PARTS2D_WAY_RING = 0,
    D_PARTS2D_WAY_PIE  = 1,
    D_PARTS2D_WAY_BAR  = 2
};

// 1.1.2
// dj_parts2d_options
//   struct: how parts are drawn; what each does is under OPTIONS above.
struct dj_parts2d_options
{
    enum dj_parts2d_way way;
    bool                sorted;
    uint32_t            most;
    const char*         rest;
    uint32_t            rest_ref;
    uint32_t            ref;
};

// 1.1.3
/**
 * @brief Sets the options to their defaults.
 *
 * @param[out] _options  the options.
 */
void
d_parts2d_options_init(
    struct dj_parts2d_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_PARTS2D_OPTIONS_H
