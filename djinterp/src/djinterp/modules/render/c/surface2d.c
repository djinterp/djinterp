/*******************************************************************************
* djinterp [render]                                                  surface2d.c
*
*   Surfaces' and masks' memory, the way between a colour whole and one
* multiplied by its alpha, and the blur (surface2d.h).
*   The blur works a line at a time, across and then down, in floats, so that
* three boxes one after another lose nothing to rounding between them.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/surface2d.c
* link(s):   https://www.w3.org/TR/filter-effects-1/#feGaussianBlurElement
*            https://doi.org/10.5201/ipol.2013.87
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/surface2d.h"  // corresponding header
// std
#include <math.h>     // ceil, exp, floor, sqrt
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // calloc, malloc, free
#include <string.h>   // memcpy
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_mul
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/render/c/affine2d.h"  // identity
#include "./surface2d_internal.h"  // d_surface2d_internal_scale
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// KERNEL_MOST
//   constant: how far a narrow blur's weights reach on each side of a pixel.
#define KERNEL_MOST 6

// SPREAD_LEAST
//   constant: how far a blur must spread to change a pixel. One that spreads
// less leaves its neighbours nothing that a byte can hold.
static const double SPREAD_LEAST = 0.1;

/**
 * @brief A colour multiplied by its alpha.
 *
 * @param[in]  _color  the colour.
 * @param[out] _out    receives its four bytes.
 */
static
void
d_internal_surface2d_multiply(
    struct dj_color_rgba_u8 _color,
    uint8_t                 _out[4]
)
{
    _out[0] = d_surface2d_internal_scale(_color.r,
                                         _color.a);
    _out[1] = d_surface2d_internal_scale(_color.g,
                                         _color.a);
    _out[2] = d_surface2d_internal_scale(_color.b,
                                         _color.a);
    _out[3] = _color.a;

    return;
}

/**
 * @brief A colour from its bytes multiplied by its alpha.
 *
 * @param[in] _in  the four bytes.
 * @return the colour; clear black where the alpha is 0.
 */
static
struct dj_color_rgba_u8
d_internal_surface2d_divide(
    const uint8_t _in[4]
)
{
    const uint32_t          alpha = _in[3];
    struct dj_color_rgba_u8 color = { 0u, 0u, 0u, 0u };

    if (alpha > 0u)
    {
        // to the nearest; a colour is never more than its alpha
        color.r = (uint8_t)((((uint32_t)_in[0] * 255u) + (alpha / 2u)) / alpha);
        color.g = (uint8_t)((((uint32_t)_in[1] * 255u) + (alpha / 2u)) / alpha);
        color.b = (uint8_t)((((uint32_t)_in[2] * 255u) + (alpha / 2u)) / alpha);
        color.a = (uint8_t)alpha;
    }

    return color;
}

/**
 * @brief Blurs a line by a Gaussian's own weights.
 *
 * @param[in,out] _line     the line; receives the blur.
 * @param[in,out] _spare    room for as much again.
 * @param[in]     _count    its length.
 * @param[in]     _weights  the weights, from the pixel itself outward, one
 *                          side's.
 * @param[in]     _reach    how many there are past the first.
 */
static
void
d_internal_mask2d_narrow(
    float*       _line,
    float*       _spare,
    long         _count,
    const float* _weights,
    long         _reach
)
{
    memcpy(_spare,
           _line,
           (size_t)_count * sizeof(float));

    for (long at = 0; at < _count; ++at)
    {
        float sum = _spare[at] * _weights[0];

        for (long each = 1; each <= _reach; ++each)
        {
            sum +=
                ((at - each) >= 0)
                ? (_spare[at - each] * _weights[each])
                : 0.0f;
            sum +=
                ((at + each) < _count)
                ? (_spare[at + each] * _weights[each])
                : 0.0f;
        }

        _line[at] = sum;
    }

    return;
}

/**
 * @brief Gives each pixel of a line the mean of a box about it, whose last
 *        pixel each way counts in part.
 *
 * @param[in,out] _line   the line; receives the means.
 * @param[in,out] _spare  room for as much again.
 * @param[in]     _count  its length.
 * @param[in]     _reach  how many whole pixels the box takes each way.
 * @param[in]     _part   how much of the next one, 0 to 1.
 */
static
void
d_internal_mask2d_box(
    float* _line,
    float* _spare,
    long   _count,
    long   _reach,
    double _part
)
{
    const double size = (double)((2 * _reach) + 1) + (2.0 * _part);
    double       sum  = 0.0;

    memcpy(_spare,
           _line,
           (size_t)_count * sizeof(float));

    for (long at = 0; ( (at < _reach) &&
                        (at < _count) ); ++at)
    {
        sum += _spare[at];
    }

    // the one that comes in, the mean, and the one that goes out
    for (long at = 0; at < _count; ++at)
    {
        const long   left  = (at - _reach) - 1;
        const long   right = (at + _reach) + 1;
        const double ends  =
            ((left >= 0)
             ? (double)_spare[left]
             : 0.0) + ((right < _count)
             ? (double)_spare[right]
             : 0.0);

        sum      += ((at + _reach) < _count) ? _spare[at + _reach] : 0.0f;
        _line[at] = (float)((sum + (ends * _part)) / size);
        sum      -= ((at - _reach) >= 0) ? _spare[at - _reach] : 0.0f;
    }

    return;
}

// dj_internal_mask2d_blur
//   struct: how a blur is done: by weights where it is narrow, by three boxes
// where it is wide.
struct dj_internal_mask2d_blur
{
    bool   boxes;
    long   reach;  // the weights', or a box's whole pixels each way
    double part;   // how much of the next pixel a box takes
    float  weights[KERNEL_MOST + 1];
};

/**
 * @brief Works out how to blur by a deviation.
 *
 * @param[in] _deviation  the deviation, above 0.
 * @return how.
 *
 * Three boxes spread as far as a Gaussian whose variance is theirs together,
 * so each is given a third of it: the longest box of whole pixels that has no
 * more, and as much of a pixel at each end as makes up the rest.
 */
static
struct dj_internal_mask2d_blur
d_internal_mask2d_blur_make(
    double _deviation
)
{
    const double                   square = _deviation * _deviation;
    struct dj_internal_mask2d_blur blur   = { false, 0, 0.0, { 0.0f } };
    double                         sum    = 0.0;

    if (_deviation >= 2.0)
    {
        // past this no line is long enough to tell
        const double held  = (_deviation < 1e6) ? square : 1e12;
        const double reach = floor((sqrt((4.0 * held) + 1.0) - 1.0) / 2.0);
        const double next  = reach + 1.0;

        blur.boxes = true;
        blur.reach = (long)reach;
        blur.part  =
            (((2.0 * reach) + 1.0) * (held - (reach * next))) /
            (6.0 * ((next * next) - (held / 3.0)));

        return blur;
    }

    blur.reach = (long)ceil(3.0 * _deviation);

    for (long at = -blur.reach; at <= blur.reach; ++at)
    {
        sum += exp(-((double)(at * at)) / (2.0 * square));
    }

    for (long at = 0; at <= blur.reach; ++at)
    {
        blur.weights[at] =
            (float)(exp(-((double)(at * at)) / (2.0 * square)) / sum);
    }

    return blur;
}

/**
 * @brief Blurs a line.
 *
 * @param[in]     _blur   how.
 * @param[in,out] _line   the line.
 * @param[in,out] _spare  room for as much again.
 * @param[in]     _count  its length.
 */
static
void
d_internal_mask2d_blur_line(
    const struct dj_internal_mask2d_blur* _blur,
    float*                                _line,
    float*                                _spare,
    long                                  _count
)
{
    if (!_blur->boxes)
    {
        d_internal_mask2d_narrow(_line,
                                 _spare,
                                 _count,
                                 _blur->weights,
                                 _blur->reach);

        return;
    }

    for (int each = 0; each < 3; ++each)
    {
        d_internal_mask2d_box(_line,
                              _spare,
                              _count,
                              _blur->reach,
                              _blur->part);
    }

    return;
}


//==============================================================================
// 2.  SURFACES
//==============================================================================

/*
d_surface2d_init
  Zeroed pixels are clear ones.
*/
bool
d_surface2d_init(
    struct dj_surface2d* _surface,
    size_t               _width,
    size_t               _height
)
{
    size_t stride;  // filled before it is read
    size_t bytes;   // filled before it is read

    d_surface2d_wrap(_surface,
                     NULL,
                     0u,
                     0u,
                     0u);

    if ( (d_ckd_mul(&stride,
                    _width,
                    4u)) ||
         (d_ckd_mul(&bytes,
                    stride,
                    _height)) )
    {
        return false;
    }

    // one of no pixels has nothing to allocate
    if (bytes > 0u)
    {
        _surface->pixels = (uint8_t*)calloc(bytes,
                                            1u);

        if (!_surface->pixels)
        {
            return false;
        }
    }

    _surface->width  = _width;
    _surface->height = _height;
    _surface->stride = stride;
    _surface->owned  = true;

    return true;
}

/*
d_surface2d_wrap
  The caller's pixels, and nothing to free.
*/
void
d_surface2d_wrap(
    struct dj_surface2d* _surface,
    uint8_t*             _pixels,
    size_t               _width,
    size_t               _height,
    size_t               _stride
)
{
    _surface->pixels = _pixels;
    _surface->width  = _width;
    _surface->height = _height;
    _surface->stride = _stride;
    _surface->owned  = false;

    return;
}

/*
d_surface2d_release
  Accepts NULL, as free does.
*/
void
d_surface2d_release(
    struct dj_surface2d* _surface
)
{
    if (!_surface)
    {
        return;
    }

    if (_surface->owned)
    {
        free(_surface->pixels);
    }

    d_surface2d_wrap(_surface,
                     NULL,
                     0u,
                     0u,
                     0u);

    return;
}

/*
d_surface2d_clear
  The colour's four bytes, pixel by pixel.
*/
void
d_surface2d_clear(
    struct dj_surface2d*    _surface,
    struct dj_color_rgba_u8 _color
)
{
    uint8_t bytes[4];  // filled before it is read

    d_internal_surface2d_multiply(_color,
                                  bytes);

    for (size_t y = 0u; y < _surface->height; ++y)
    {
        uint8_t* row = _surface->pixels + (y * _surface->stride);

        for (size_t x = 0u; x < _surface->width; ++x)
        {
            memcpy(row + (4u * x),
                   bytes,
                   4u);
        }
    }

    return;
}

/*
d_surface2d_pixel
  The colour divided by its alpha.
*/
struct dj_color_rgba_u8
d_surface2d_pixel(
    const struct dj_surface2d* _surface,
    size_t                     _x,
    size_t                     _y
)
{
    const uint8_t clear[4] = { 0u, 0u, 0u, 0u };
    const bool    there    = ( (_x < _surface->width) &&
                               (_y < _surface->height) );

    return d_internal_surface2d_divide((there)
                                       ? (_surface->pixels +
                                          (_y * _surface->stride) + (4u * _x))
                                       : clear);
}

/*
d_surface2d_read_straight
  Row by row, the gaps between them left out.
*/
void
d_surface2d_read_straight(
    const struct dj_surface2d* _surface,
    uint8_t*                   _out
)
{
    for (size_t y = 0u; y < _surface->height; ++y)
    {
        const uint8_t* row = _surface->pixels + (y * _surface->stride);

        for (size_t x = 0u; x < _surface->width; ++x)
        {
            const struct dj_color_rgba_u8 color =
                d_internal_surface2d_divide(row + (4u * x));

            *_out++ = color.r;
            *_out++ = color.g;
            *_out++ = color.b;
            *_out++ = color.a;
        }
    }

    return;
}

/*
d_surface2d_write_straight
  Each colour multiplied by its alpha.
*/
void
d_surface2d_write_straight(
    struct dj_surface2d* _surface,
    const uint8_t*       _in
)
{
    for (size_t y = 0u; y < _surface->height; ++y)
    {
        uint8_t* row = _surface->pixels + (y * _surface->stride);

        for (size_t x = 0u; x < _surface->width; ++x)
        {
            d_internal_surface2d_multiply(d_paint2d_color(_in[0],
                                                          _in[1],
                                                          _in[2],
                                                          _in[3]),
                                          row + (4u * x));
            _in += 4;
        }
    }

    return;
}


//==============================================================================
// 3.  MASKS
//==============================================================================

/*
d_mask2d_init
  Zeroed bytes cover nothing.
*/
bool
d_mask2d_init(
    struct dj_mask2d* _mask,
    long              _x,
    long              _y,
    size_t            _width,
    size_t            _height
)
{
    const struct dj_mask2d empty = { NULL, 0, 0, 0u, 0u };
    size_t                 bytes;  // filled before it is read

    *_mask = empty;

    if (d_ckd_mul(&bytes,
                  _width,
                  _height))
    {
        return false;
    }

    if (bytes > 0u)
    {
        _mask->cover = (uint8_t*)calloc(bytes,
                                        1u);

        if (!_mask->cover)
        {
            return false;
        }
    }

    _mask->x      = _x;
    _mask->y      = _y;
    _mask->width  = _width;
    _mask->height = _height;

    return true;
}

/*
d_mask2d_release
  Accepts NULL, as free does.
*/
void
d_mask2d_release(
    struct dj_mask2d* _mask
)
{
    const struct dj_mask2d empty = { NULL, 0, 0, 0u, 0u };

    if (!_mask)
    {
        return;
    }

    free(_mask->cover);
    *_mask = empty;

    return;
}

/*
d_mask2d_meet
  Each pixel by how much the other covers it: nothing, outside the other.
*/
void
d_mask2d_meet(
    struct dj_mask2d*       _mask,
    const struct dj_mask2d* _other
)
{
    for (size_t y = 0u; y < _mask->height; ++y)
    {
        for (size_t x = 0u; x < _mask->width; ++x)
        {
            uint8_t* cover = &_mask->cover[(y * _mask->width) + x];

            *cover = d_surface2d_internal_scale(*cover,
                                                d_surface2d_internal_cover(
                                                    _other,
                                                    _mask->x + (long)x,
                                                    _mask->y + (long)y));
        }
    }

    return;
}

/*
d_mask2d_blur
  Every row, then every column, each through one line of floats.
*/
bool
d_mask2d_blur(
    struct dj_mask2d* _mask,
    double            _deviation
)
{
    const size_t longest =
        (_mask->width > _mask->height) ? _mask->width : _mask->height;

    if ( (!(_deviation > SPREAD_LEAST)) ||
         (longest == 0u) )
    {
        return true;
    }

    const struct dj_internal_mask2d_blur blur =
        d_internal_mask2d_blur_make(_deviation);
    size_t                               bytes;  // filled before it is read
    float*                               line =
        (d_ckd_mul(&bytes,
                   longest,
                   2u * sizeof(float))) ? NULL : (float*)malloc(bytes);

    if (!line)
    {
        return false;
    }

    for (int down = 0; down < 2; ++down)
    {
        const size_t lines  = (down) ? _mask->width : _mask->height;
        const size_t length = (down) ? _mask->height : _mask->width;
        const size_t step   = (down) ? _mask->width : 1u;
        const size_t next   = (down) ? 1u : _mask->width;

        for (size_t each = 0u; each < lines; ++each)
        {
            uint8_t* first = _mask->cover + (each * next);

            for (size_t at = 0u; at < length; ++at)
            {
                line[at] = (float)first[at * step];
            }

            d_internal_mask2d_blur_line(&blur,
                                        line,
                                        line + longest,
                                        (long)length);

            for (size_t at = 0u; at < length; ++at)
            {
                first[at * step] = (uint8_t)(line[at] + 0.5f);
            }
        }
    }

    free(line);

    return true;
}


//==============================================================================
// 4.  PAINTS
//==============================================================================

/*
d_paint2d_solid
  A solid's fields, and the rest as a gradient of nothing.
*/
struct dj_paint2d
d_paint2d_solid(
    struct dj_color_rgba_u8 _color
)
{
    const struct dj_point2d corner = { 0.0, 0.0 };
    struct dj_paint2d       paint;  // filled before it is read

    paint.kind       = D_PAINT2D_SOLID;
    paint.color      = _color;
    paint.from       = corner;
    paint.to         = corner;
    paint.radius     = 0.0;
    paint.spread     = D_PAINT2D_PAD;
    paint.stops      = NULL;
    paint.stop_count = 0u;
    paint.surface    = NULL;
    paint.smooth     = true;
    paint.place      = d_affine2d_identity();

    return paint;
}

/*
d_paint2d_linear
  A line's two ends and its stops.
*/
struct dj_paint2d
d_paint2d_linear(
    struct dj_point2d             _from,
    struct dj_point2d             _to,
    const struct dj_paint2d_stop* _stops,
    size_t                        _count
)
{
    struct dj_paint2d paint = d_paint2d_solid(d_paint2d_color(0u,
                                                              0u,
                                                              0u,
                                                              0u));

    paint.kind       = D_PAINT2D_LINEAR;
    paint.from       = _from;
    paint.to         = _to;
    paint.stops      = _stops;
    paint.stop_count = _count;

    return paint;
}

/*
d_paint2d_radial
  A point, its circle and its stops.
*/
struct dj_paint2d
d_paint2d_radial(
    struct dj_point2d             _middle,
    double                        _radius,
    const struct dj_paint2d_stop* _stops,
    size_t                        _count
)
{
    struct dj_paint2d paint = d_paint2d_linear(_middle,
                                               _middle,
                                               _stops,
                                               _count);

    paint.kind   = D_PAINT2D_RADIAL;
    paint.radius = _radius;

    return paint;
}

/*
d_paint2d_surface
  A surface and its place.
*/
struct dj_paint2d
d_paint2d_surface(
    const struct dj_surface2d* _surface,
    struct dj_affine2d         _place
)
{
    struct dj_paint2d paint = d_paint2d_solid(d_paint2d_color(0u,
                                                              0u,
                                                              0u,
                                                              0u));

    paint.kind    = D_PAINT2D_SURFACE;
    paint.surface = _surface;
    paint.place   = _place;

    return paint;
}
