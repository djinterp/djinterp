/*******************************************************************************
* djinterp [render]                                             raster2d_brush.h
*
*   A paint made ready to go on pixels, for raster2d.c, which says which ones
* and how much of each, and raster2d_brush.c, which puts it there. Nothing
* installs it.
*
* HOW TO USE
* ----------
*   Ready a brush with d_raster2d_internal_brush_make, for a surface, a mask and
* the way from the paint's space to the surface's pixels; then paint runs of a
* row with d_raster2d_internal_brush_run, whose pixels must all be on the
* surface.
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
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/raster2d_brush.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BRUSHES
    -------
    1.  The type
         1.  D_INTERNAL_RASTER2D_SHADES
         2.  dj_raster2d_brush
    2.  Using one
         1.  d_raster2d_internal_brush_make
         2.  d_raster2d_internal_brush_run
*/

#ifndef DJINTERP_C_RENDER_RASTER2D_BRUSH_H
#define DJINTERP_C_RENDER_RASTER2D_BRUSH_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/render/c/affine2d.h"  // affine
#include "../../../../../inc/djinterp/modules/render/c/surface2d.h"  // paints
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


//==============================================================================
// 1.  BRUSHES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// D_INTERNAL_RASTER2D_SHADES
//   constant: how many colours a gradient is worked out as before it is
// painted: enough that two beside each other differ by less than a byte over
// any gradient but one of close stops.
#define D_INTERNAL_RASTER2D_SHADES 1024

// 1.1.2
// dj_raster2d_brush
//   struct: a paint ready to go on: its colours multiplied by their alphas and
// by its opacity, and the way back from a pixel to the paint's own space.
struct dj_raster2d_brush
{
    struct dj_surface2d*     surface;  // what is painted on
    const struct dj_mask2d*  mask;     // what holds it in; NULL for nothing
    const struct dj_paint2d* paint;
    bool                     none;     // there is nothing to paint
    uint8_t                  opacity;
    uint8_t                  solid[4];
    struct dj_affine2d       back;
    uint8_t                  shades[D_INTERNAL_RASTER2D_SHADES][4];
};

// 1.2    Using one
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Makes a paint ready.
 *
 * @param[out] _brush    the brush.
 * @param[in]  _surface  what is painted on.
 * @param[in]  _mask     what holds it in, or NULL.
 * @param[in]  _paint    the paint.
 * @param[in]  _by       from the space the paint is given in to the surface's
 *                       pixels, or NULL.
 * @param[in]  _opacity  how much of it goes on, 0 to 1.
 */
void
d_raster2d_internal_brush_make(
    struct dj_raster2d_brush* _brush,
    struct dj_surface2d*      _surface,
    const struct dj_mask2d*   _mask,
    const struct dj_paint2d*  _paint,
    const struct dj_affine2d* _by,
    double                    _opacity
);

// 1.2.2
/**
 * @brief Paints a run of pixels of one row.
 *
 * @param[in] _brush   the brush.
 * @param[in] _x       the first column.
 * @param[in] _y       the row.
 * @param[in] _count   how many pixels.
 * @param[in] _cover   how much of each is covered, a byte each; NULL where it
 *                     is the same for all.
 * @param[in] _amount  how much of each is covered where _cover is NULL.
 */
void
d_raster2d_internal_brush_run(
    const struct dj_raster2d_brush* _brush,
    long                            _x,
    long                            _y,
    size_t                          _count,
    const uint8_t*                  _cover,
    uint8_t                         _amount
);


#endif  // DJINTERP_C_RENDER_RASTER2D_BRUSH_H
