/*******************************************************************************
* djinterp [render]                                                  surface2d.h
*
* What is drawn on, and what it is drawn with: pictures in memory, masks, and
* paints.
*   A surface is rows of pixels from the top, four bytes each: red, green and
* blue as sRGB has them, and alpha, the colour multiplied by it. That is how
* pixels are laid over each other without a division, and in the space every
* browser lays them in, so that a picture drawn here looks as its SVG does. A
* PNG file, a texture and render3d's DImage want the colour whole:
* d_surface2d_read_straight gives it so.
*   A mask is how much of each pixel something covers, a byte each, over a part
* of the plane. A path's shadow is its mask, blurred.
*   A paint is one colour, a gradient along a line or out from a point, or
* another surface.
*
* HOW TO USE
* ----------
*     struct dj_surface2d page;
*
*     if (d_surface2d_init(&page, 640, 400))
*     {
*         d_surface2d_clear(&page, d_paint2d_white());
*         ...  // raster2d.h draws on it, png.h writes it
*         d_surface2d_release(&page);
*     }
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
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/surface2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SURFACES
    --------
    1.  The type
         1.  dj_surface2d
    2.  Its life
         1.  d_surface2d_init
         2.  d_surface2d_wrap
         3.  d_surface2d_release
    3.  Its pixels
         1.  d_surface2d_clear
         2.  d_surface2d_pixel
         3.  d_surface2d_read_straight
         4.  d_surface2d_write_straight
2.  MASKS
    -----
    1.  The type
         1.  dj_mask2d
    2.  Its life
         1.  d_mask2d_init
         2.  d_mask2d_release
    3.  Changing one
         1.  d_mask2d_meet
         2.  d_mask2d_blur
3.  PAINTS
    ------
    1.  The types
         1.  dj_paint2d_kind
         2.  dj_paint2d_spread
         3.  dj_paint2d_stop
         4.  dj_paint2d
    2.  Making one
         1.  d_paint2d_color
         2.  d_paint2d_white
         3.  d_paint2d_solid
         4.  d_paint2d_linear
         5.  d_paint2d_radial
         6.  d_paint2d_surface
*/

#ifndef DJINTERP_C_RENDER_SURFACE2D_H
#define DJINTERP_C_RENDER_SURFACE2D_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"              // framework root
#include "../../../c/util/color/color_rgb.h"  // dj_color_rgba_u8
#include "./affine2d.h"                       // dj_point2d, dj_affine2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint8_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SURFACES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// dj_surface2d
//   struct: a picture in memory. Its pixel at column x of row y is the four
// bytes at pixels + y * stride + 4 * x.
struct dj_surface2d
{
    uint8_t* pixels;  // red, green, blue and alpha, the colour multiplied by
                      // the alpha
    size_t   width;
    size_t   height;
    size_t   stride;  // bytes from one row to the next
    bool     owned;   // the pixels are the surface's to free
};

// 1.2    Its life
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Makes a surface, every pixel clear.
 *
 * @param[out] _surface  the surface; empty on a failure.
 * @param[in]  _width    its width in pixels.
 * @param[in]  _height   its height.
 * @return true, or false without memory.
 */
bool
d_surface2d_init(
    struct dj_surface2d* _surface,
    size_t               _width,
    size_t               _height
);

// 1.2.2
/**
 * @brief Makes a surface of pixels the caller owns.
 *
 * @param[out] _surface  the surface; releasing it leaves the pixels alone.
 * @param[in]  _pixels   the pixels, which outlive it.
 * @param[in]  _width    its width in pixels.
 * @param[in]  _height   its height.
 * @param[in]  _stride   bytes from one row to the next, at least 4 a pixel.
 */
void
d_surface2d_wrap(
    struct dj_surface2d* _surface,
    uint8_t*             _pixels,
    size_t               _width,
    size_t               _height,
    size_t               _stride
);

// 1.2.3
/**
 * @brief Frees a surface's own pixels, and leaves it empty.
 *
 * @param[in,out] _surface  the surface; NULL does nothing.
 */
void
d_surface2d_release(
    struct dj_surface2d* _surface
);

// 1.3    Its pixels
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Makes every pixel one colour, whatever was there.
 *
 * @param[in,out] _surface  the surface.
 * @param[in]     _color    the colour, not multiplied by its alpha.
 */
void
d_surface2d_clear(
    struct dj_surface2d*    _surface,
    struct dj_color_rgba_u8 _color
);

// 1.3.2
/**
 * @brief One pixel's colour, not multiplied by its alpha.
 *
 * @param[in] _surface  the surface.
 * @param[in] _x        the column.
 * @param[in] _y        the row.
 * @return the colour; clear black for a pixel that is not there.
 */
struct dj_color_rgba_u8
d_surface2d_pixel(
    const struct dj_surface2d* _surface,
    size_t                     _x,
    size_t                     _y
);

// 1.3.3
/**
 * @brief Copies a surface with its colours whole, as a PNG file, a texture and
 *        render3d's DImage hold them.
 *
 * @param[in]  _surface  the surface.
 * @param[out] _out      receives its rows, one after another, four bytes a
 *                       pixel, none between rows.
 */
void
d_surface2d_read_straight(
    const struct dj_surface2d* _surface,
    uint8_t*                   _out
);

// 1.3.4
/**
 * @brief Fills a surface from whole colours.
 *
 * @param[in,out] _surface  the surface.
 * @param[in]     _in       its rows, as d_surface2d_read_straight writes them.
 */
void
d_surface2d_write_straight(
    struct dj_surface2d* _surface,
    const uint8_t*       _in
);


//==============================================================================
// 2.  MASKS
//==============================================================================

// 2.1    The type
//------------------------------------------------------------------------------
// 2.1.1
// dj_mask2d
//   struct: how much of each pixel is covered, 0 to 255, over a box of pixels
// whose near corner is at (x, y) of a surface. What lies outside it is not
// covered.
struct dj_mask2d
{
    uint8_t* cover;  // rows from the top, none between them
    long     x;
    long     y;
    size_t   width;
    size_t   height;
};

// 2.2    Its life
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Makes a mask that covers nothing.
 *
 * @param[out] _mask    the mask; empty on a failure.
 * @param[in]  _x       its near corner's column.
 * @param[in]  _y       its near corner's row.
 * @param[in]  _width   its width in pixels.
 * @param[in]  _height  its height.
 * @return true, or false without memory.
 */
bool
d_mask2d_init(
    struct dj_mask2d* _mask,
    long              _x,
    long              _y,
    size_t            _width,
    size_t            _height
);

// 2.2.2
/**
 * @brief Frees a mask's memory, and leaves it empty.
 *
 * @param[in,out] _mask  the mask; NULL does nothing.
 */
void
d_mask2d_release(
    struct dj_mask2d* _mask
);

// 2.3    Changing one
//------------------------------------------------------------------------------
// 2.3.1
/**
 * @brief Leaves a mask only what another covers too: a clip inside a clip.
 *
 * @param[in,out] _mask   the mask.
 * @param[in]     _other  the other.
 */
void
d_mask2d_meet(
    struct dj_mask2d*       _mask,
    const struct dj_mask2d* _other
);

// 2.3.2
/**
 * @brief Blurs a mask, as SVG's feGaussianBlur does: a Gaussian where it is
 *        narrow, and three boxes that come within a hundredth of one where it
 *        is wide. What is blurred past the mask's sides is lost, so a mask to
 *        be blurred is made three deviations wider each way.
 *
 * @param[in,out] _mask       the mask.
 * @param[in]     _deviation  how far it spreads, in pixels; 0 or less changes
 *                            nothing.
 * @return true, or false without memory, the mask as it was.
 */
bool
d_mask2d_blur(
    struct dj_mask2d* _mask,
    double            _deviation
);


//==============================================================================
// 3.  PAINTS
//==============================================================================

// 3.1    The types
//------------------------------------------------------------------------------
// 3.1.1
// dj_paint2d_kind
//   enum: what a paint is.
enum dj_paint2d_kind
{
    D_PAINT2D_SOLID   = 0,
    D_PAINT2D_LINEAR  = 1,
    D_PAINT2D_RADIAL  = 2,
    D_PAINT2D_SURFACE = 3
};

// 3.1.2
// dj_paint2d_spread
//   enum: what a gradient is past its ends.
enum dj_paint2d_spread
{
    D_PAINT2D_PAD     = 0,  // the end's own colour
    D_PAINT2D_REPEAT  = 1,  // the gradient again from its start
    D_PAINT2D_REFLECT = 2   // the gradient back again
};

// 3.1.3
// dj_paint2d_stop
//   struct: a colour a gradient has at one place along it.
struct dj_paint2d_stop
{
    double                  offset;  // 0 at its start, 1 at its end
    struct dj_color_rgba_u8 color;   // not multiplied by its alpha
};

// 3.1.4
// dj_paint2d
//   struct: what a shape is filled with. A gradient's places, and a surface's
// pixels, are in the paint's own space, which `place` puts in the shape's.
struct dj_paint2d
{
    enum dj_paint2d_kind          kind;
    struct dj_color_rgba_u8       color;    // a solid's, not multiplied by its
                                            // alpha
    struct dj_point2d             from;     // where a line's gradient starts,
                                            // or a point's middle
    struct dj_point2d             to;       // where a line's ends
    double                        radius;   // where a point's ends
    enum dj_paint2d_spread        spread;
    const struct dj_paint2d_stop* stops;    // in order; the caller's, which
                                            // outlive the paint
    size_t                        stop_count;
    const struct dj_surface2d*    surface;  // likewise
    bool                          smooth;   // a surface's pixels are blended
                                            // where they fall between
    struct dj_affine2d            place;
};

// 3.2    Making one
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief A colour by its four bytes.
 *
 * @param[in] _r  red.
 * @param[in] _g  green.
 * @param[in] _b  blue.
 * @param[in] _a  alpha.
 * @return the colour.
 */
D_STATIC_INLINE
struct dj_color_rgba_u8
d_paint2d_color(
    uint8_t _r,
    uint8_t _g,
    uint8_t _b,
    uint8_t _a
)
{
    struct dj_color_rgba_u8 color;  // filled before it is read

    color.r = _r;
    color.g = _g;
    color.b = _b;
    color.a = _a;

    return color;
}

// 3.2.2
/**
 * @brief White, opaque: a page.
 *
 * @return the colour.
 */
D_STATIC_INLINE
struct dj_color_rgba_u8
d_paint2d_white(void)
{
    return d_paint2d_color(255u,
                           255u,
                           255u,
                           255u);
}

// 3.2.3
/**
 * @brief A paint of one colour.
 *
 * @param[in] _color  the colour, not multiplied by its alpha.
 * @return the paint.
 */
struct dj_paint2d
d_paint2d_solid(
    struct dj_color_rgba_u8 _color
);

// 3.2.4
/**
 * @brief A gradient along a line, padded past its ends.
 *
 * @param[in] _from   where it starts.
 * @param[in] _to     where it ends.
 * @param[in] _stops  its colours, in the order of their offsets; they outlive
 *                    the paint. With none it paints nothing.
 * @param[in] _count  how many.
 * @return the paint.
 */
struct dj_paint2d
d_paint2d_linear(
    struct dj_point2d             _from,
    struct dj_point2d             _to,
    const struct dj_paint2d_stop* _stops,
    size_t                        _count
);

// 3.2.5
/**
 * @brief A gradient out from a point, padded past its circle.
 *
 * @param[in] _middle  the point.
 * @param[in] _radius  how far out it ends.
 * @param[in] _stops   its colours, in the order of their offsets; they outlive
 *                     the paint. With none it paints nothing.
 * @param[in] _count   how many.
 * @return the paint.
 */
struct dj_paint2d
d_paint2d_radial(
    struct dj_point2d             _middle,
    double                        _radius,
    const struct dj_paint2d_stop* _stops,
    size_t                        _count
);

// 3.2.6
/**
 * @brief Another surface as a paint, blended between its pixels, and clear
 *        past its edges.
 *
 * @param[in] _surface  the surface, which outlives the paint.
 * @param[in] _place    where it goes: from its pixels to the shape's space.
 * @return the paint.
 */
struct dj_paint2d
d_paint2d_surface(
    const struct dj_surface2d* _surface,
    struct dj_affine2d         _place
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_SURFACE2D_H
