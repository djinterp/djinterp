/*******************************************************************************
* djinterp [render]                                                scene2d_svg.h
*
* A scene as an SVG document: for a file, a page, or a program that draws one.
*   Items keep what they show as data attributes, so that a page can find them,
* and colours that have a name can stay the page's to change
* (scene2d_svg_options.h). What several items share, gradients, shadows and the
* boxes groups are held to, is written once, first.
*
* HOW TO USE
* ----------
*     d_scene2d_write_svg(&scene, NULL, sink);
*
* OPTIONS
* -------
*   dj_scene2d_svg_options, in scene2d_svg_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/scene2d_svg.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WRITING
    -------
    1.  Items
         1.  d_scene2d_write_svg
         2.  d_scene2d_write_svg_variable
*/

#ifndef DJINTERP_C_RENDER_SCENE2D_SVG_H
#define DJINTERP_C_RENDER_SCENE2D_SVG_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"          // framework root
#include "../../../c/util/sink_common.h"  // dj_pack_sink
#include "./scene2d.h"                    // dj_scene2d
#include "./scene2d_svg_options.h"        // dj_scene2d_svg_options
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  WRITING
//==============================================================================

// 1.1    Items
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Writes a scene as an SVG document.
 *
 * @param[in] _scene    the scene, finished.
 * @param[in] _options  how it is written; NULL for the defaults.
 * @param[in] _sink     where the text goes.
 * @return true, or false where the sink did not take all of it, or without
 *         memory.
 */
bool
d_scene2d_write_svg(
    const struct dj_scene2d*             _scene,
    const struct dj_scene2d_svg_options* _options,
    struct dj_pack_sink                  _sink
);

// 1.1.2
/**
 * @brief Writes the CSS variable that a token is written as: "node.body" is
 *        "--node-body", with what the options begin one with between.
 *
 * @param[in] _token    the token.
 * @param[in] _options  what names there are; NULL for the defaults.
 * @param[in] _sink     where the text goes.
 * @return true if the sink took all of it.
 */
bool
d_scene2d_write_svg_variable(
    uint32_t                             _token,
    const struct dj_scene2d_svg_options* _options,
    struct dj_pack_sink                  _sink
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_SCENE2D_SVG_H
