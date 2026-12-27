/*******************************************************************************
* djinterp [render]                                        scene2d_svg_options.h
*
* How a scene is written as SVG: the options of scene2d_svg.h, in a header of
* their own.
*
* HOW TO USE
* ----------
*     struct dj_scene2d_svg_options options;
*
*     d_scene2d_svg_options_init(&options);
*     options.themable = true;
*     d_scene2d_write_svg(&scene, &options, sink);
*
* OPTIONS
* -------
*   dj_scene2d_svg_options:
*     themable       colours that have a token are written as CSS variables,
*                    with the colour to fall back on, so that a page can change
*                    them without drawing again; false by default
*     data           items say what they show, in data attributes; true
*     standalone     a file of its own, and not a part of a page; true
*     places         the most decimals a number has; 2 by default
*     prefix         what the ids of gradients and the rest begin with, so that
*                    two pictures on a page do not share them; "dj"
*     variables      what the name of a CSS variable begins with, after "--";
*                    "" by default
*     picture_scale  how many pixels of a picture there are to a unit; 2
*     name, names    what the scene's numbers are called, for what is written
*                    by name: ids, classes, what items show, and tokens. It is
*                    asked with names, which is the program's own. NULL by
*                    default: a number's name is then "n" and the number
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/scene2d_svg_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How a scene is written
         1.  dj_scene2d_svg_names_fn
         2.  dj_scene2d_svg_options
         3.  d_scene2d_svg_options_init
*/

#ifndef DJINTERP_C_RENDER_SCENE2D_SVG_OPTIONS_H
#define DJINTERP_C_RENDER_SCENE2D_SVG_OPTIONS_H 1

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

// 1.1    How a scene is written
//------------------------------------------------------------------------------
// 1.1.1
// dj_scene2d_svg_names_fn
//   type: what one of a scene's numbers, never 0, is called: a text that is
// good until the next is asked for; NULL for one that is not to be written.
typedef const char* (*dj_scene2d_svg_names_fn)(const void* _names,
                                               uint32_t    _number);

// 1.1.2
// dj_scene2d_svg_options
//   struct: how a scene is written; what each does is under OPTIONS above.
struct dj_scene2d_svg_options
{
    bool                    themable;
    bool                    data;
    bool                    standalone;
    int                     places;
    const char*             prefix;
    const char*             variables;
    double                  picture_scale;
    dj_scene2d_svg_names_fn name;
    const void*             names;
};

// 1.1.3
/**
 * @brief Sets the options to their defaults.
 *
 * @param[out] _options  the options.
 */
void
d_scene2d_svg_options_init(
    struct dj_scene2d_svg_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_SCENE2D_SVG_OPTIONS_H
