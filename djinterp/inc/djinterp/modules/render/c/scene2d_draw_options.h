/*******************************************************************************
* djinterp [render]                                       scene2d_draw_options.h
*
* How a scene is drawn as pixels: the options of scene2d_draw.h, in a header of
* their own.
*
* HOW TO USE
* ----------
*     struct dj_scene2d_draw_options options;
*
*     d_scene2d_draw_options_init(&options);
*     options.scale = 2.0;
*     d_scene2d_write_png(&scene, &options, sink);
*
* OPTIONS
* -------
*   dj_scene2d_draw_options:
*     scale       how many pixels there are to one of the scene's units, where a
*                 surface is made for it; 1
*     font, bold  the letters, and those of a weight of 600 or more; NULL for
*                 djinterp's own (font2d.h), whose pen is as heavy as the weight
*                 asks
*     fit         a line of text is as wide as the scene was laid out for,
*                 whatever its letters are; true
*     background  the scene's own colour is painted under it; true
*     shadows     shapes cast theirs; true
*     limit       the most pixels a side of a surface may have: a larger picture
*                 is drawn that much smaller; 16384
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/scene2d_draw_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How a scene is drawn
         1.  dj_scene2d_draw_options
         2.  d_scene2d_draw_options_init
*/

#ifndef DJINTERP_C_RENDER_SCENE2D_DRAW_OPTIONS_H
#define DJINTERP_C_RENDER_SCENE2D_DRAW_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./font2d.h"             // dj_font2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How a scene is drawn
//------------------------------------------------------------------------------
// 1.1.1
// dj_scene2d_draw_options
//   struct: how a scene is drawn; what each does is under OPTIONS above.
struct dj_scene2d_draw_options
{
    double                  scale;
    const struct dj_font2d* font;
    const struct dj_font2d* bold;
    bool                    fit;
    bool                    background;
    bool                    shadows;
    uint32_t                limit;
};

// 1.1.2
/**
 * @brief Sets the options to their defaults.
 *
 * @param[out] _options  the options.
 */
void
d_scene2d_draw_options_init(
    struct dj_scene2d_draw_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_SCENE2D_DRAW_OPTIONS_H
