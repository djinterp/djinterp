/*******************************************************************************
* djinterp [utility]                                                 color_mix.c
*
*   Colors worked out from others (color_mix.h): through CIELAB, or light, and
* back.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/color/color_mix.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // corresponding header
// std
#include <math.h>  // cos, lround, sin, sqrt
// djinterp
#include "../../../../../inc/djinterp/c/util/color/color_convert.h"  // d_color_convert_rgb_to_lab
#include "../../../../../inc/djinterp/c/util/color/color_lab.h"  // dj_color_lab


//==============================================================================
// 1.  MAKING ONE
//==============================================================================

/**
 * @brief A color of CIELAB.
 *
 * @param[in] _lab    it.
 * @param[in] _alpha  the alpha it is to have.
 * @return the nearest there is.
 */
static
struct dj_color_rgba_u8
d_internal_color_mix_from_lab(
    struct dj_color_lab _lab,
    uint8_t             _alpha
)
{
    const struct dj_color_rgb made  = d_color_convert_lab_to_rgb(_lab);
    struct dj_color_rgba_u8   color =
        d_color_rgba_to_u8(d_color_rgba_from_rgb(made,
                                                 1.0f));

    color.a = _alpha;

    return color;
}

/**
 * @brief A color in CIELAB.
 *
 * @param[in] _color  the color.
 * @return it.
 */
static
struct dj_color_lab
d_internal_color_mix_to_lab(
    struct dj_color_rgba_u8 _color
)
{
    return d_color_convert_rgb_to_lab(d_color_rgb_from_rgba(
                                          d_color_rgba_from_u8(_color)));
}

/*
d_color_rgba_u8_from_lch
  CIELAB's, the hue an angle round it.
*/
struct dj_color_rgba_u8
d_color_rgba_u8_from_lch(
    double _lightness,
    double _chroma,
    double _hue,
    double _alpha
)
{
    const double                  turn  =
        (_hue * 3.14159265358979323846) / 180.0;
    const struct dj_color_rgba_u8 color = d_internal_color_mix_from_lab(
                                              d_color_lab_make(
                                                  (float)_lightness,
                                                  (float)(_chroma * cos(turn)),
                                                  (float)(_chroma * sin(turn))),
                                              255u);

    return d_color_rgba_u8_with_alpha(color,
                                      _alpha);
}

/*
d_color_rgba_u8_from_linear
  sRGB's curve, and each channel to its nearest byte; the alpha is no light.
*/
struct dj_color_rgba_u8
d_color_rgba_u8_from_linear(
    struct dj_color_rgba _light
)
{
    const struct dj_color_rgb color =
        d_color_rgb_to_srgb(d_color_rgb_from_rgba(_light));

    return d_color_rgba_to_u8(d_color_rgba_from_rgb(color,
                                                    _light.a));
}


//==============================================================================
// 2.  OF ONE
//==============================================================================

/*
d_color_rgba_u8_lighten
  Its lightness moved, held to what there is.
*/
struct dj_color_rgba_u8
d_color_rgba_u8_lighten(
    struct dj_color_rgba_u8 _color,
    double                  _by
)
{
    struct dj_color_lab lab   = d_internal_color_mix_to_lab(_color);
    const float         light = lab.l + (float)_by;

    lab.l = (light < 0.0f) ? 0.0f : (light > 100.0f) ? 100.0f : light;

    return d_internal_color_mix_from_lab(lab,
                                         _color.a);
}

/*
d_color_rgba_u8_to_linear
  sRGB's curve the other way.
*/
struct dj_color_rgba
d_color_rgba_u8_to_linear(
    struct dj_color_rgba_u8 _color
)
{
    const struct dj_color_rgba color = d_color_rgba_from_u8(_color);

    return d_color_rgba_from_rgb(
        d_color_rgb_from_srgb(d_color_rgb_from_rgba(color)),
        color.a);
}


//==============================================================================
// 3.  OF TWO
//==============================================================================

/*
d_color_rgba_u8_mix
  Straight through CIELAB; the alpha along with it.
*/
struct dj_color_rgba_u8
d_color_rgba_u8_mix(
    struct dj_color_rgba_u8 _a,
    struct dj_color_rgba_u8 _b,
    double                  _t
)
{
    const struct dj_color_lab a     = d_internal_color_mix_to_lab(_a);
    const struct dj_color_lab b     = d_internal_color_mix_to_lab(_b);
    const float               t     = (float)_t;
    const double              alpha =
        (double)_a.a + (((double)_b.a - (double)_a.a) * _t);
    const double              held  =
        (alpha > 0.0) ? ((alpha < 255.0) ? alpha : 255.0) : 0.0;

    return d_internal_color_mix_from_lab(d_color_lab_make(
                                             a.l + ((b.l - a.l) * t),
                                             a.a + ((b.a - a.a) * t),
                                             a.b + ((b.b - a.b) * t)),
                                         (uint8_t)lround(held));
}

/*
d_color_rgba_u8_distance
  CIE 1976.
*/
double
d_color_rgba_u8_distance(
    struct dj_color_rgba_u8 _a,
    struct dj_color_rgba_u8 _b
)
{
    const struct dj_color_lab a      = d_internal_color_mix_to_lab(_a);
    const struct dj_color_lab b      = d_internal_color_mix_to_lab(_b);
    const double              l      = (double)(a.l - b.l);
    const double              across = (double)(a.a - b.a);
    const double              down   = (double)(a.b - b.b);

    return sqrt((l * l) + (across * across) + (down * down));
}

/*
d_color_rgba_u8_contrast
  color_rgb.h's.
*/
double
d_color_rgba_u8_contrast(
    struct dj_color_rgba_u8 _a,
    struct dj_color_rgba_u8 _b
)
{
    return (double)d_color_rgb_contrast_ratio(
        d_color_rgb_from_rgba(d_color_rgba_from_u8(_a)),
        d_color_rgb_from_rgba(d_color_rgba_from_u8(_b)));
}

/*
d_color_rgba_u8_readable_on
  By their contrast.
*/
struct dj_color_rgba_u8
d_color_rgba_u8_readable_on(
    struct dj_color_rgba_u8 _background,
    struct dj_color_rgba_u8 _light,
    struct dj_color_rgba_u8 _dark
)
{
    return (d_color_rgba_u8_contrast(_background,
                                     _light) >= d_color_rgba_u8_contrast(
                                                    _background,
                                                    _dark)) ? _light : _dark;
}
