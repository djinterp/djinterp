/*******************************************************************************
* djinterp [render]                                               scene2d_draw.h
*
* A scene as pixels: a PNG file, a picture in a window, or one item for a target
* that cannot draw it itself.
*   It is drawn by raster2d.h, with no window and no font but the letters
* djinterp has, so a picture is the same on every machine. What it means is what
* the scene's SVG means (scene2d_svg.h): a group's clearness is laid over all
* that is in it at once, a shadow is cast by a shape and its line together, and
* a gradient runs over the shape's own box or over the space it is in.
*
* HOW TO USE
* ----------
*     struct dj_surface2d pixels;
*
*     if (d_scene2d_to_surface(&scene, NULL, &pixels))
*     {
*         ...
*         d_surface2d_release(&pixels);
*     }
*   d_scene2d_write_png does that and writes the file. d_scene2d_draw draws over
* a surface there is already, through any transform: a camera's, for a window.
*
* OPTIONS
* -------
*   dj_scene2d_draw_options, in scene2d_draw_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/scene2d_draw.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DRAWING
    -------
    1.  A scene
         1.  d_scene2d_draw
         2.  d_scene2d_draw_item
         3.  d_scene2d_extent
2.  PICTURES
    --------
    1.  Made whole
         1.  d_scene2d_to_surface
         2.  d_scene2d_write_png
*/

#ifndef DJINTERP_C_RENDER_SCENE2D_DRAW_H
#define DJINTERP_C_RENDER_SCENE2D_DRAW_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"          // framework root
#include "../../../c/util/sink_common.h"  // dj_pack_sink
#include "./affine2d.h"                   // dj_affine2d
#include "./scene2d.h"                    // dj_scene2d
#include "./scene2d_draw_options.h"       // dj_scene2d_draw_options
#include "./surface2d.h"                  // dj_surface2d


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  DRAWING
//==============================================================================

// 1.1    A scene
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Draws a scene over a surface.
 *
 * @param[in]     _scene    the scene, finished.
 * @param[in]     _by       from the scene's space to the surface's pixels, as a
 *                          camera gives it; NULL for one to one, the near
 *                          corner of what the scene shows at the surface's.
 * @param[in]     _options  how; NULL for the defaults.
 * @param[in,out] _out      the surface, what is on it left where nothing is
 *                          drawn.
 * @return true, or false for a scene that is not finished, or where memory ran
 *         out for something, which was left out.
 */
bool
d_scene2d_draw(
    const struct dj_scene2d*              _scene,
    const struct dj_affine2d*             _by,
    const struct dj_scene2d_draw_options* _options,
    struct dj_surface2d*                  _out
);

// 1.1.2
/**
 * @brief Draws one item over a surface, with all that is in it, and nothing
 *        else: for a target that draws the rest itself.
 *
 * @param[in]     _scene    the scene, finished.
 * @param[in]     _item     the item.
 * @param[in]     _by       from the space the item is in to the surface's
 *                          pixels.
 * @param[in]     _options  how; NULL for the defaults.
 * @param[in,out] _out      the surface.
 * @return true, or false for a scene that is not finished, or where memory ran
 *         out.
 */
bool
d_scene2d_draw_item(
    const struct dj_scene2d*              _scene,
    const struct dj_scene2d_item*         _item,
    struct dj_affine2d                    _by,
    const struct dj_scene2d_draw_options* _options,
    struct dj_surface2d*                  _out
);

// 1.1.3
/**
 * @brief Which pixels an item may be painted on: its line, its shadow and all
 *        that is in it counted.
 *
 * @param[in] _scene    the scene, finished.
 * @param[in] _item     the item.
 * @param[in] _by       from the space the item is in to pixels.
 * @param[in] _options  how; NULL for the defaults.
 * @return the box; one that holds nothing where nothing is painted.
 */
struct dj_rect2d
d_scene2d_extent(
    const struct dj_scene2d*              _scene,
    const struct dj_scene2d_item*         _item,
    struct dj_affine2d                    _by,
    const struct dj_scene2d_draw_options* _options
);


//==============================================================================
// 2.  PICTURES
//==============================================================================

// 2.1    Made whole
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Makes a surface as large as what a scene shows, and draws it there.
 *
 * @param[in]  _scene    the scene, finished.
 * @param[in]  _options  how; NULL for the defaults.
 * @param[out] _out      receives the surface, which d_surface2d_release frees.
 * @return true, or false for a scene that shows nothing or is not finished, or
 *         without memory, the surface empty.
 */
bool
d_scene2d_to_surface(
    const struct dj_scene2d*              _scene,
    const struct dj_scene2d_draw_options* _options,
    struct dj_surface2d*                  _out
);

// 2.1.2
/**
 * @brief Writes a scene as a PNG file.
 *
 * @param[in] _scene    the scene, finished.
 * @param[in] _options  how; NULL for the defaults.
 * @param[in] _sink     where the bytes go.
 * @return true, or false where d_scene2d_to_surface is, or the sink did not
 *         take it all.
 */
bool
d_scene2d_write_png(
    const struct dj_scene2d*              _scene,
    const struct dj_scene2d_draw_options* _options,
    struct dj_pack_sink                   _sink
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_SCENE2D_DRAW_H
