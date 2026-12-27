/*******************************************************************************
* djinterp [render]                                                   raster2d.h
*
* Drawing paths on a surface, smooth at their edges.
*   Each pixel is painted by how much of it the path covers, worked out exactly
* from the path's lines rather than by asking at points in it, so that an edge
* at any slope is as smooth as eight bits allow, and two shapes that share an
* edge that runs between pixels leave no seam but the one every painter leaves.
*   A path is drawn through a transform, so one path serves at every scale: its
* curves are walked as finely as the pixels need and no finer. What is painted
* goes over what is there; a clip, a box or a mask or both, holds it in.
*   What a path covers twice within one pixel is counted twice there, up to the
* whole pixel, and what it goes round both ways is taken from itself: the edge
* of a path drawn twice over is hard, and the one pixel where two of its lines
* cross may be lighter than it should. Everywhere else the cover is the path's.
*
* HOW TO USE
* ----------
*     struct dj_raster2d raster;
*     struct dj_paint2d  white = d_paint2d_solid(d_paint2d_white());
*
*     d_raster2d_init(&raster, &page);
*     d_raster2d_fill(&raster, &path, NULL, D_PATH2D_NONZERO, &white, 1.0);
*     d_raster2d_release(&raster);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A stroke is asked for
* by path2d_options.h's dj_path2d_stroke.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/raster2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RASTERS
    -------
    1.  The type
         1.  dj_raster2d
    2.  Its life
         1.  d_raster2d_init
         2.  d_raster2d_release
         3.  d_raster2d_is_whole
    3.  Its clip
         1.  d_raster2d_clip
2.  DRAWING
    -------
    1.  Paths
         1.  d_raster2d_fill
         2.  d_raster2d_stroke
    2.  Masks and surfaces
         1.  d_raster2d_cover
         2.  d_raster2d_paint_mask
         3.  d_raster2d_draw_surface
*/

#ifndef DJINTERP_C_RENDER_RASTER2D_H
#define DJINTERP_C_RENDER_RASTER2D_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./affine2d.h"           // dj_rect2d, dj_affine2d
#include "./path2d.h"             // dj_path2d, dj_path2d_stroke
#include "./surface2d.h"          // dj_surface2d, dj_mask2d, dj_paint2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  RASTERS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// forward declarations
struct dj_raster2d_edge;

// 1.1.1
// dj_raster2d
//   struct: a surface being drawn on, its clip, and the memory drawing needs,
// kept from one shape to the next.
struct dj_raster2d
{
    struct dj_surface2d*    surface;
    long                    x0;    // the clip's box, in whole pixels
    long                    y0;
    long                    x1;
    long                    y1;
    const struct dj_mask2d* mask;  // the clip's mask; NULL for none

    // the shape under way
    struct dj_raster2d_edge* edges;
    size_t                   edge_count;
    size_t                   edge_capacity;
    uint32_t*                order;    // the edges by the row each begins in
    uint32_t*                live;     // those that cross the row
    size_t                   order_capacity;
    uint32_t*                rows;     // where each row's edges begin
    size_t                   row_capacity;
    float*                   sums;     // what each column adds to the cover
    size_t                   sum_capacity;
    struct dj_path2d         outline;  // a stroke's shape
    bool                     lost;     // memory ran out for a shape
};

// 1.2    Its life
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Readies a surface to be drawn on, clipped to itself.
 *
 * @param[out] _raster   the raster.
 * @param[in]  _surface  the surface, which outlives it.
 */
void
d_raster2d_init(
    struct dj_raster2d*  _raster,
    struct dj_surface2d* _surface
);

// 1.2.2
/**
 * @brief Frees a raster's memory. The surface keeps what was drawn.
 *
 * @param[in,out] _raster  the raster; NULL does nothing.
 */
void
d_raster2d_release(
    struct dj_raster2d* _raster
);

// 1.2.3
/**
 * @brief Whether everything asked of a raster was drawn.
 *
 * @param[in] _raster  the raster.
 * @return true if so; false where memory ran out for a shape, which was then
 *         left out.
 */
bool
d_raster2d_is_whole(
    const struct dj_raster2d* _raster
);

// 1.3    Its clip
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Holds what is drawn from here on to a box and a mask, in place of the
 *        clip before.
 *
 * @param[in,out] _raster  the raster.
 * @param[in]     _box     the box, in the surface's pixels; its sides go to
 *                         the nearest whole ones. NULL for the whole surface.
 * @param[in]     _mask    the mask, which outlives its use; NULL for none.
 */
void
d_raster2d_clip(
    struct dj_raster2d*     _raster,
    const struct dj_rect2d* _box,
    const struct dj_mask2d* _mask
);


//==============================================================================
// 2.  DRAWING
//==============================================================================

// 2.1    Paths
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Fills a path.
 *
 * @param[in,out] _raster   the raster; lost where memory runs out.
 * @param[in]     _path     the path; its open parts are closed.
 * @param[in]     _by       from the path's space to the surface's pixels; NULL
 *                          where they are one.
 * @param[in]     _rule     what a path that crosses itself encloses.
 * @param[in]     _paint    what to fill it with, in the path's space.
 * @param[in]     _opacity  how much of the paint goes on, 0 to 1.
 */
void
d_raster2d_fill(
    struct dj_raster2d*       _raster,
    const struct dj_path2d*   _path,
    const struct dj_affine2d* _by,
    enum dj_path2d_rule       _rule,
    const struct dj_paint2d*  _paint,
    double                    _opacity
);

// 2.1.2
/**
 * @brief Strokes a path.
 *
 * @param[in,out] _raster   the raster; lost where memory runs out.
 * @param[in]     _path     the path.
 * @param[in]     _by       from the path's space to the surface's pixels; NULL
 *                          where they are one. The pen is transformed too.
 * @param[in]     _stroke   the pen, in the path's space.
 * @param[in]     _paint    what to stroke it with, in the path's space.
 * @param[in]     _opacity  how much of the paint goes on, 0 to 1.
 */
void
d_raster2d_stroke(
    struct dj_raster2d*            _raster,
    const struct dj_path2d*        _path,
    const struct dj_affine2d*      _by,
    const struct dj_path2d_stroke* _stroke,
    const struct dj_paint2d*       _paint,
    double                         _opacity
);

// 2.2    Masks and surfaces
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Makes the mask of what a path covers, within the raster's clip and a
 *        margin about it.
 *
 * @param[in,out] _raster  the raster; its surface is not drawn on.
 * @param[in]     _path    the path; its open parts are closed.
 * @param[in]     _by      from the path's space to the surface's pixels; NULL
 *                         where they are one.
 * @param[in]     _rule    what a path that crosses itself encloses.
 * @param[in]     _margin  how many pixels more the mask has on each side of
 *                         what it covers, past the clip too: for a blur, three
 *                         deviations.
 * @param[out]    _out     receives the mask, which d_mask2d_release frees.
 * @return true, or false without memory, with _out empty.
 */
bool
d_raster2d_cover(
    struct dj_raster2d*       _raster,
    const struct dj_path2d*   _path,
    const struct dj_affine2d* _by,
    enum dj_path2d_rule       _rule,
    size_t                    _margin,
    struct dj_mask2d*         _out
);

// 2.2.2
/**
 * @brief Paints through a mask.
 *
 * @param[in,out] _raster   the raster.
 * @param[in]     _mask     the mask.
 * @param[in]     _dx       how many pixels to the right it goes.
 * @param[in]     _dy       how many down.
 * @param[in]     _paint    what to paint, in the surface's pixels.
 * @param[in]     _opacity  how much of the paint goes on, 0 to 1.
 */
void
d_raster2d_paint_mask(
    struct dj_raster2d*      _raster,
    const struct dj_mask2d*  _mask,
    long                     _dx,
    long                     _dy,
    const struct dj_paint2d* _paint,
    double                   _opacity
);

// 2.2.3
/**
 * @brief Draws another surface: a picture, or a group drawn apart to be laid
 *        down as one.
 *
 * @param[in,out] _raster   the raster.
 * @param[in]     _other    the other surface; not the raster's own.
 * @param[in]     _place    from its pixels to this surface's; NULL where they
 *                          are one.
 * @param[in]     _opacity  how much of it goes on, 0 to 1.
 */
void
d_raster2d_draw_surface(
    struct dj_raster2d*        _raster,
    const struct dj_surface2d* _other,
    const struct dj_affine2d*  _place,
    double                     _opacity
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_RASTER2D_H
