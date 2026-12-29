/*******************************************************************************
* djinterp [render]                                             raster2d_brush.c
*
*   Paints on pixels (raster2d_brush.h): what colour each one gets, and how it
* goes over what is there.
*   A run of one colour with nothing to hold it in is the common case, and is
* laid down as fast as memory takes it. Anything else is worked out PIECE
* pixels at a time: their colours, how much of each goes on, and the laying.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/raster2d_brush.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./raster2d_brush.h"  // corresponding header
// std
#include <math.h>     // floor, fabs, sqrt
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <string.h>   // memcpy, memset
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/render/c/affine2d.h"  // affine
#include "./surface2d_internal.h"  // d_surface2d_internal_scale
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// PIECE
//   constant: how many pixels' colours are worked out at once.
#define PIECE 64

/**
 * @brief A number between 0 and 255 as a byte, to the nearest.
 *
 * @param[in] _value  the number; 0 for a NaN.
 * @return the byte.
 */
static
uint8_t
d_internal_raster2d_byte(
    double _value
)
{
    return (uint8_t)((!(_value > 0.0))
                     ? 0.0
                     : (_value >= 255.0)
                     ? 255.0
                     : (_value + 0.5));
}

/**
 * @brief The place a gradient has a number at, once its spread is taken into
 *        account.
 *
 * @param[in] _spread  the spread.
 * @param[in] _t       the number, 0 at its start and 1 at its end.
 * @return the place among a brush's shades.
 */
static
size_t
d_internal_raster2d_shade(
    enum dj_paint2d_spread _spread,
    double                 _t
)
{
    double t = _t;

    if (_spread == D_PAINT2D_REPEAT)
    {
        t -= floor(t);
    }
    else if (_spread == D_PAINT2D_REFLECT)
    {
        t = fabs(t - (2.0 * floor((t + 1.0) / 2.0)));
    }

    // NaN, as a line of no length gives, is the end
    if (t < 0.0)
    {
        t = 0.0;
    }

    return (t < 1.0)
           ? (size_t)(t * (double)(D_INTERNAL_RASTER2D_SHADES - 1) + 0.5)
           : (size_t)(D_INTERNAL_RASTER2D_SHADES - 1);
}

/**
 * @brief Works out a gradient's colours, from its start to its end.
 *
 * @param[in,out] _brush  the brush, its paint and opacity set.
 *
 * Between two stops each channel runs straight, the colour not multiplied by
 * its alpha, as SVG has it. Two stops at one place make an edge.
 */
static
void
d_internal_raster2d_shades(
    struct dj_raster2d_brush* _brush
)
{
    const struct dj_paint2d_stop* stops = _brush->paint->stops;
    const size_t                  count = _brush->paint->stop_count;
    size_t                        next  = 0u;

    for (size_t at = 0u; at < (size_t)D_INTERNAL_RASTER2D_SHADES; ++at)
    {
        const double t = (double)at / (double)(D_INTERNAL_RASTER2D_SHADES - 1);

        // the first stop past here
        while ( (next < count) &&
                (stops[next].offset <= t) )
        {
            next += 1u;
        }

        const struct dj_paint2d_stop* b     =
            &stops[(next < count) ? next : (count - 1u)];
        const struct dj_paint2d_stop* a     =
            &stops[(next > 0u) ? (next - 1u) : 0u];
        const double                  span  = b->offset - a->offset;
        const double                  part  =
            (span > 0.0) ? ((t - a->offset) / span) : 0.0;
        const double                  alpha =
            ((double)a->color.a +
             (((double)b->color.a - (double)a->color.a) * part)) *
            ((double)_brush->opacity / 255.0);
        const double                  r     =
            (double)a->color.r +
            (((double)b->color.r - (double)a->color.r) * part);
        const double                  g     =
            (double)a->color.g +
            (((double)b->color.g - (double)a->color.g) * part);
        const double                  blue  =
            (double)a->color.b +
            (((double)b->color.b - (double)a->color.b) * part);

        _brush->shades[at][0] = d_internal_raster2d_byte((r * alpha) / 255.0);
        _brush->shades[at][1] = d_internal_raster2d_byte((g * alpha) / 255.0);
        _brush->shades[at][2] =
            d_internal_raster2d_byte((blue * alpha) / 255.0);
        _brush->shades[at][3] = d_internal_raster2d_byte(alpha);
    }

    return;
}

/**
 * @brief The colours a gradient gives a run of pixels.
 *
 * @param[in]  _brush  the brush.
 * @param[in]  _x      the first one's column.
 * @param[in]  _y      its row.
 * @param[in]  _count  how many.
 * @param[out] _out    receives their four bytes each.
 *
 * Along a row a line's gradient runs evenly, so it is worked out once and
 * stepped.
 */
static
void
d_internal_raster2d_gradient(
    const struct dj_raster2d_brush* _brush,
    long                            _x,
    long                            _y,
    size_t                          _count,
    uint8_t*                        _out
)
{
    const struct dj_paint2d* paint = _brush->paint;
    const struct dj_point2d  at    = d_affine2d_apply(&_brush->back,
                                                      (double)_x + 0.5,
                                                      (double)_y + 0.5);
    const double             x     = at.x - paint->from.x;
    const double             y     = at.y - paint->from.y;

    if (paint->kind == D_PAINT2D_LINEAR)
    {
        const double dx     = paint->to.x - paint->from.x;
        const double dy     = paint->to.y - paint->from.y;
        const double square = (dx * dx) + (dy * dy);
        const double first  = ((x * dx) + (y * dy)) / square;
        const double step   =
            ((_brush->back.a * dx) + (_brush->back.b * dy)) / square;

        for (size_t each = 0u; each < _count; ++each)
        {
            const size_t shade = d_internal_raster2d_shade(
                                     paint->spread,
                                     first + (step * (double)each));

            memcpy(_out + (4u * each),
                   _brush->shades[shade],
                   4u);
        }

        return;
    }

    for (size_t each = 0u; each < _count; ++each)
    {
        const double px    = x + (_brush->back.a * (double)each);
        const double py    = y + (_brush->back.b * (double)each);
        const size_t shade = d_internal_raster2d_shade(
                                 paint->spread,
                                 sqrt((px * px) + (py * py)) / paint->radius);

        memcpy(_out + (4u * each),
               _brush->shades[shade],
               4u);
    }

    return;
}

/**
 * @brief A surface's colour between its pixels.
 *
 * @param[in]  _surface  the surface.
 * @param[in]  _x        the place, within it.
 * @param[in]  _y        the place, within it.
 * @param[in]  _smooth   whether the four pixels about it are blended.
 * @param[out] _out      receives the four bytes.
 */
static
void
d_internal_raster2d_sample(
    const struct dj_surface2d* _surface,
    double                     _x,
    double                     _y,
    bool                       _smooth,
    uint8_t                    _out[4]
)
{
    const long last_x = (long)_surface->width - 1;
    const long last_y = (long)_surface->height - 1;

    if (!_smooth)
    {
        const size_t x = (size_t)floor(_x);
        const size_t y = (size_t)floor(_y);

        memcpy(_out,
               _surface->pixels + (y * _surface->stride) + (4u * x),
               4u);

        return;
    }

    // the pixel whose middle is just before it, each way; the edge's pixels
    // stand for those past them
    const double   left  = floor(_x - 0.5);
    const double   top   = floor(_y - 0.5);
    const long     x0    = (left < 0.0) ? 0 : (long)left;
    const long     y0    = (top < 0.0) ? 0 : (long)top;
    const long     x1    =
        (((long)left + 1) > last_x) ? last_x : ((long)left + 1);
    const long     y1    =
        (((long)top + 1) > last_y) ? last_y : ((long)top + 1);
    const float    fx    = (float)((_x - 0.5) - left);
    const float    fy    = (float)((_y - 0.5) - top);
    const uint8_t* above = _surface->pixels + ((size_t)y0 * _surface->stride);
    const uint8_t* below = _surface->pixels + ((size_t)y1 * _surface->stride);

    for (long each = 0; each < 4; ++each)
    {
        const float a    = (float)above[(4 * x0) + each];
        const float b    = (float)above[(4 * x1) + each];
        const float c    = (float)below[(4 * x0) + each];
        const float d    = (float)below[(4 * x1) + each];
        const float up   = a + ((b - a) * fx);
        const float down = c + ((d - c) * fx);

        _out[each] = (uint8_t)(up + ((down - up) * fy) + 0.5f);
    }

    return;
}

/**
 * @brief The colours another surface gives a run of pixels.
 *
 * @param[in]  _brush  the brush.
 * @param[in]  _x      the first one's column.
 * @param[in]  _y      its row.
 * @param[in]  _count  how many.
 * @param[out] _out    receives their four bytes each: clear past its edges.
 */
static
void
d_internal_raster2d_picture(
    const struct dj_raster2d_brush* _brush,
    long                            _x,
    long                            _y,
    size_t                          _count,
    uint8_t*                        _out
)
{
    const struct dj_surface2d* from = _brush->paint->surface;

    for (size_t each = 0u; each < _count; ++each)
    {
        const struct dj_point2d at     = d_affine2d_apply(
                                             &_brush->back,
                                             (double)_x + (double)each + 0.5,
                                             (double)_y + 0.5);
        uint8_t*                out    = _out + (4u * each);
        const bool              inside = ( (at.x >= 0.0)                 &&
                                           (at.y >= 0.0)                 &&
                                           (at.x < (double)from->width)  &&
                                           (at.y < (double)from->height) );

        if (!inside)
        {
            memset(out,
                   0,
                   4u);

            continue;
        }

        d_internal_raster2d_sample(from,
                                   at.x,
                                   at.y,
                                   _brush->paint->smooth,
                                   out);

        for (size_t channel = 0u; ( (_brush->opacity < 255u) &&
                                    (channel < 4u) ); ++channel)
        {
            out[channel] = d_surface2d_internal_scale(out[channel],
                                                      _brush->opacity);
        }
    }

    return;
}

/**
 * @brief Lays one colour over a pixel.
 *
 * @param[in,out] _pixel   the pixel's four bytes.
 * @param[in]     _color   the colour's, multiplied by its alpha.
 * @param[in]     _amount  how much of the pixel it covers.
 */
static
void
d_internal_raster2d_lay(
    uint8_t*       _pixel,
    const uint8_t* _color,
    uint8_t        _amount
)
{
    const uint8_t rest = (uint8_t)(255u - d_surface2d_internal_scale(_color[3],
                                                                     _amount));

    for (size_t channel = 0u; channel < 4u; ++channel)
    {
        const uint8_t added = d_surface2d_internal_scale(_color[channel],
                                                         _amount);

        _pixel[channel] = (uint8_t)(added + d_surface2d_internal_scale(
                                                _pixel[channel],
                                                rest));
    }

    return;
}


//==============================================================================
// 2.  BRUSHES
//==============================================================================

/*
d_raster2d_internal_brush_make
  A paint that cannot be laid out, for want of stops, pixels, or a transform
that can be undone, paints nothing.
*/
void
d_raster2d_internal_brush_make(
    struct dj_raster2d_brush* _brush,
    struct dj_surface2d*      _surface,
    const struct dj_mask2d*   _mask,
    const struct dj_paint2d*  _paint,
    const struct dj_affine2d* _by,
    double                    _opacity
)
{
    const struct dj_affine2d by    = (_by) ? *_by : d_affine2d_identity();
    const uint8_t            alpha = d_internal_raster2d_byte(_opacity * 255.0);

    _brush->surface = _surface;
    _brush->mask    = _mask;
    _brush->paint   = _paint;
    _brush->opacity = alpha;
    _brush->none    = (alpha == 0u);

    if (_paint->kind == D_PAINT2D_SOLID)
    {
        const uint8_t whole = d_surface2d_internal_scale(_paint->color.a,
                                                         alpha);

        _brush->solid[0] = d_surface2d_internal_scale(_paint->color.r,
                                                      whole);
        _brush->solid[1] = d_surface2d_internal_scale(_paint->color.g,
                                                      whole);
        _brush->solid[2] = d_surface2d_internal_scale(_paint->color.b,
                                                      whole);
        _brush->solid[3] = whole;
        _brush->none     = (whole == 0u);

        return;
    }

    _brush->none = ( (_brush->none) ||
                     (!d_affine2d_invert(d_affine2d_after(by,
                                                          _paint->place),
                                         &_brush->back)) );

    if (_paint->kind == D_PAINT2D_SURFACE)
    {
        _brush->none = ( (_brush->none)      ||
                         (!_paint->surface)  ||
                         (!_paint->surface->pixels) );

        return;
    }

    _brush->none = ( (_brush->none) ||
                     (_paint->stop_count == 0u) );

    if (!_brush->none)
    {
        d_internal_raster2d_shades(_brush);
    }

    return;
}

/*
d_raster2d_internal_brush_run
  One colour that hides what is under it is copied; one that does not, or a
run held in or unevenly covered, is laid pixel by pixel.
*/
void
d_raster2d_internal_brush_run(
    const struct dj_raster2d_brush* _brush,
    long                            _x,
    long                            _y,
    size_t                          _count,
    const uint8_t*                  _cover,
    uint8_t                         _amount
)
{
    const bool solid = (_brush->paint->kind == D_PAINT2D_SOLID);
    uint8_t*   row   =
        _brush->surface->pixels + ((size_t)_y * _brush->surface->stride) +
        (4u * (size_t)_x);
    uint8_t    colors[4 * PIECE];  // filled before it is read

    if ( (solid)            &&
         (!_brush->mask)    &&
         (!_cover)          &&
         (_amount == 255u)  &&
         (_brush->solid[3] == 255u) )
    {
        for (size_t each = 0u; each < _count; ++each)
        {
            memcpy(row + (4u * each),
                   _brush->solid,
                   4u);
        }

        return;
    }

    for (size_t done = 0u; done < _count; done += PIECE)
    {
        const size_t piece =
            ((_count - done) < PIECE) ? (_count - done) : PIECE;
        const long   x     = _x + (long)done;

        if ( (_brush->paint->kind == D_PAINT2D_LINEAR) ||
             (_brush->paint->kind == D_PAINT2D_RADIAL) )
        {
            d_internal_raster2d_gradient(_brush,
                                         x,
                                         _y,
                                         piece,
                                         colors);
        }
        else if (!solid)
        {
            d_internal_raster2d_picture(_brush,
                                        x,
                                        _y,
                                        piece,
                                        colors);
        }

        for (size_t each = 0u; each < piece; ++each)
        {
            uint8_t amount = (_cover) ? _cover[done + each] : _amount;

            if (_brush->mask)
            {
                amount = d_surface2d_internal_scale(amount,
                                                    d_surface2d_internal_cover(
                                                        _brush->mask,
                                                        x + (long)each,
                                                        _y));
            }

            if (amount > 0u)
            {
                d_internal_raster2d_lay(
                    row + (4u * (done + each)),
                    (solid) ? _brush->solid : &colors[4u * each],
                    amount);
            }
        }
    }

    return;
}
