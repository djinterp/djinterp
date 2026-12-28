/*******************************************************************************
* djinterp [utility]                                                 color_rgb.h
*
* RGB family shared kernel for the djinterp color module.
*   Defines the RGB POD and its companions (straight-alpha RGBA, premultiplied
* RGBA, 8-bit integer forms, and packed hex forms) together with every routine
* that operates purely within the RGB family: construction, validation,
* clamping, sRGB gamma transfer, alpha (pre/un-multiply, compositing), 8-bit and
* hex (de)serialization, luminance, contrast, grayscale, inversion,
* interpolation, and blackbody temperature.
*
*   Convention: `dj_color_rgb` holds a color as files, style sheets and screens
* have it: sRGB-encoded, each channel in [0, 1], which is its byte over 255. So
* (0.2, 0.4, 0.6) is #336699. What is defined on light (luminance, contrast,
* gray, and XYZ in color_convert.h) goes to linear light by itself. Routines
* that touch only arithmetic are constexpr in C++14 (D_CONSTEXPR_CPP14_INLINE);
* routines that call <math.h> transcendentals are runtime-only (D_INLINE).
*
* HOW TO USE
* ----------
*   Make an RGB color with d_color_rgb_make, or read one from 8-bit channels or
* hex text. Alpha comes straight (dj_color_rgba) or premultiplied, and
* compositing takes either. Mixing and compositing work on the channels as they
* stand, as CSS and PDF do. To mix light, take the colors to linear light with
* d_color_rgb_from_srgb, mix, and bring the result back with
* d_color_rgb_to_srgb.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Every function takes its
* color and its operands by value and returns the result.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/color/color_rgb.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  POD TYPES
    ---------
2.  CONSTRUCTION
    ------------
3.  VALIDATION & CLAMPING
    ---------------------
4.  SRGB GAMMA TRANSFER
    -------------------
5.  ALPHA
    -----
6.  8-BIT (DE)SERIALIZATION
    -----------------------
7.  HEX (DE)SERIALIZATION
    ---------------------
8.  OPERATIONS
    ----------
*/

#ifndef DJINTERP_C_UTIL_COLOR_RGB_H
#define DJINTERP_C_UTIL_COLOR_RGB_H 1

// std
#include <math.h>    // fabs
#include <string.h>  // strlen
// djinterp
#include "../../djinterp.h"  // framework root
#include "./color_common.h"  // D_CONSTEXPR_CPP14_INLINE, d_color_clamp_01
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


//   C linkage for everything below, so that C and C++ see one set of names.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  POD TYPES
//==============================================================================

// dj_color_rgb
//   POD: RGB color, sRGB-encoded, channels in [0, 1].
struct dj_color_rgb
{
    float r;
    float g;
    float b;
};

// dj_color_rgba
//   POD: RGB with straight (non-premultiplied) alpha.
struct dj_color_rgba
{
    float r;
    float g;
    float b;
    float a;
};

// dj_color_rgba_premul
//   POD: RGB with premultiplied alpha.
struct dj_color_rgba_premul
{
    float r;
    float g;
    float b;
    float a;
};

// dj_color_rgb_u8
//   POD: 8-bit-per-channel sRGB-encoded RGB.
struct dj_color_rgb_u8
{
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

// dj_color_rgba_u8
//   POD: 8-bit-per-channel sRGB-encoded RGBA.
struct dj_color_rgba_u8
{
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
};

// dj_color_rgb_hex
//   type: 0x00RRGGBB packed sRGB color.
typedef uint32_t dj_color_rgb_hex;

// dj_color_rgba_hex
//   type: 0xRRGGBBAA packed sRGB color.
typedef uint32_t dj_color_rgba_hex;


//==============================================================================
// 2.  CONSTRUCTION
//==============================================================================

/**
 * @brief Constructs an RGB color from raw channel values (no clamping).
 *
 * @param[in] _r  red channel.
 * @param[in] _g  green channel.
 * @param[in] _b  blue channel.
 * @return a dj_color_rgb with the given channels.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgb
d_color_rgb_make(
    float _r,
    float _g,
    float _b
)
{
    struct dj_color_rgb color = { _r, _g, _b };

    return color;
}

/**
 * @brief Constructs a straight-alpha RGBA color from raw channel values.
 *
 * @param[in] _r  red channel.
 * @param[in] _g  green channel.
 * @param[in] _b  blue channel.
 * @param[in] _a  alpha channel.
 * @return a dj_color_rgba with the given channels.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgba
d_color_rgba_make(
    float _r,
    float _g,
    float _b,
    float _a
)
{
    struct dj_color_rgba color = { _r, _g, _b, _a };

    return color;
}

/**
 * @brief Constructs a premultiplied-alpha RGBA color from raw channel values.
 *
 * @param[in] _r  premultiplied red channel.
 * @param[in] _g  premultiplied green channel.
 * @param[in] _b  premultiplied blue channel.
 * @param[in] _a  alpha channel.
 * @return a dj_color_rgba_premul with the given channels.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgba_premul
d_color_rgba_premul_make(
    float _r,
    float _g,
    float _b,
    float _a
)
{
    struct dj_color_rgba_premul color = { _r, _g, _b, _a };

    return color;
}

/**
 * @brief Constructs an 8-bit RGB color from integer channel values.
 *
 * @param[in] _r  red channel [0, 255].
 * @param[in] _g  green channel [0, 255].
 * @param[in] _b  blue channel [0, 255].
 * @return a dj_color_rgb_u8 with the given channels.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgb_u8
d_color_rgb_u8_make(
    uint8_t _r,
    uint8_t _g,
    uint8_t _b
)
{
    struct dj_color_rgb_u8 color = { _r, _g, _b };

    return color;
}

/**
 * @brief Constructs an 8-bit RGBA color from integer channel values.
 *
 * @param[in] _r  red channel [0, 255].
 * @param[in] _g  green channel [0, 255].
 * @param[in] _b  blue channel [0, 255].
 * @param[in] _a  alpha channel [0, 255].
 * @return a dj_color_rgba_u8 with the given channels.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgba_u8
d_color_rgba_u8_make(
    uint8_t _r,
    uint8_t _g,
    uint8_t _b,
    uint8_t _a
)
{
    struct dj_color_rgba_u8 color = { _r, _g, _b, _a };

    return color;
}


//==============================================================================
// 3.  VALIDATION & CLAMPING
//==============================================================================

/**
 * @brief Tests whether all channels lie within [0, 1].
 *
 * @param[in] _rgb  color to test.
 * @return true if every channel is in range, false otherwise.
 */
D_CONSTEXPR_CPP14_INLINE
bool
d_color_rgb_is_valid(
    struct dj_color_rgb _rgb
)
{
    return ( (_rgb.r >= 0.0f)  &&
             (_rgb.r <= 1.0f)  &&
             (_rgb.g >= 0.0f)  &&
             (_rgb.g <= 1.0f)  &&
             (_rgb.b >= 0.0f)  &&
             (_rgb.b <= 1.0f) );
}

/**
 * @brief Tests whether all channels (including alpha) lie within [0, 1].
 *
 * @param[in] _rgba  color to test.
 * @return true if every channel is in range, false otherwise.
 */
D_CONSTEXPR_CPP14_INLINE
bool
d_color_rgba_is_valid(
    struct dj_color_rgba _rgba
)
{
    return ( (_rgba.r >= 0.0f)  &&
             (_rgba.r <= 1.0f)  &&
             (_rgba.g >= 0.0f)  &&
             (_rgba.g <= 1.0f)  &&
             (_rgba.b >= 0.0f)  &&
             (_rgba.b <= 1.0f)  &&
             (_rgba.a >= 0.0f)  &&
             (_rgba.a <= 1.0f) );
}

/**
 * @brief Clamps each channel to [0, 1].
 *
 * @param[in] _rgb  color to clamp.
 * @return a dj_color_rgb with channels constrained to [0, 1].
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgb
d_color_rgb_clamp(
    struct dj_color_rgb _rgb
)
{
    return d_color_rgb_make(d_color_clamp_01(_rgb.r),
                            d_color_clamp_01(_rgb.g),
                            d_color_clamp_01(_rgb.b));
}

/**
 * @brief Clamps each channel (including alpha) to [0, 1].
 *
 * @param[in] _rgba  color to clamp.
 * @return a dj_color_rgba with channels constrained to [0, 1].
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgba
d_color_rgba_clamp(
    struct dj_color_rgba _rgba
)
{
    return d_color_rgba_make(d_color_clamp_01(_rgba.r),
                             d_color_clamp_01(_rgba.g),
                             d_color_clamp_01(_rgba.b),
                             d_color_clamp_01(_rgba.a));
}


//==============================================================================
// 4.  SRGB GAMMA TRANSFER
//==============================================================================

/**
 * @brief Applies the sRGB-to-linear transfer function to one component.
 *
 * @param[in] _component  sRGB component in [0, 1].
 * @return the corresponding linear component in [0, 1].
 */
D_INLINE
float
d_color_srgb_to_linear_component(
    float _component
)
{
    if (_component <= 0.04045f)
    {
        return _component / 12.92f;
    }

    return powf((_component + 0.055f) / 1.055f,
                2.4f);
}

/**
 * @brief Applies the linear-to-sRGB transfer function to one component.
 *
 * @param[in] _component  linear component in [0, 1].
 * @return the corresponding sRGB component in [0, 1].
 */
D_INLINE
float
d_color_linear_to_srgb_component(
    float _component
)
{
    if (_component <= 0.0031308f)
    {
        return _component * 12.92f;
    }

    return 1.055f * powf(_component,
                         1.0f / 2.4f) - 0.055f;
}

/**
 * @brief Takes a color to linear light.
 *
 * @param[in] _srgb  the color.
 * @return its red, green and blue light, each in [0, 1].
 *
 * The result is for arithmetic on light. Nothing else in the module takes it
 * for a color but d_color_rgb_to_srgb, which brings it back.
 */
D_INLINE
struct dj_color_rgb
d_color_rgb_from_srgb(
    struct dj_color_rgb _srgb
)
{
    return d_color_rgb_make(d_color_srgb_to_linear_component(_srgb.r),
                            d_color_srgb_to_linear_component(_srgb.g),
                            d_color_srgb_to_linear_component(_srgb.b));
}

/**
 * @brief Brings linear light back to a color.
 *
 * @param[in] _linear  red, green and blue light, each in [0, 1].
 * @return the color.
 */
D_INLINE
struct dj_color_rgb
d_color_rgb_to_srgb(
    struct dj_color_rgb _linear
)
{
    return d_color_rgb_make(d_color_linear_to_srgb_component(_linear.r),
                            d_color_linear_to_srgb_component(_linear.g),
                            d_color_linear_to_srgb_component(_linear.b));
}


//==============================================================================
// 5.  ALPHA
//==============================================================================

/**
 * @brief Attaches a straight alpha to an RGB color.
 *
 * @param[in] _rgb    source color.
 * @param[in] _alpha  alpha value in [0, 1].
 * @return a dj_color_rgba combining _rgb and _alpha.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgba
d_color_rgba_from_rgb(
    struct dj_color_rgb _rgb,
    float               _alpha
)
{
    return d_color_rgba_make(_rgb.r,
                             _rgb.g,
                             _rgb.b,
                             _alpha);
}

/**
 * @brief Drops the alpha channel from an RGBA color.
 *
 * @param[in] _rgba  source color.
 * @return a dj_color_rgb with _rgba's color channels.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgb
d_color_rgb_from_rgba(
    struct dj_color_rgba _rgba
)
{
    return d_color_rgb_make(_rgba.r,
                            _rgba.g,
                            _rgba.b);
}

/**
 * @brief Converts straight alpha to premultiplied alpha.
 *
 * @param[in] _rgba  straight-alpha color.
 * @return a dj_color_rgba_premul with color channels scaled by alpha.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgba_premul
d_color_rgba_premultiply(
    struct dj_color_rgba _rgba
)
{
    return d_color_rgba_premul_make(_rgba.r * _rgba.a,
                                    _rgba.g * _rgba.a,
                                    _rgba.b * _rgba.a,
                                    _rgba.a);
}

/**
 * @brief Converts premultiplied alpha back to straight alpha.
 *
 * @param[in] _premul  premultiplied-alpha color.
 * @return a straight-alpha dj_color_rgba.
 *
 * Returns fully transparent black when alpha is (near) zero.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgba
d_color_rgba_unpremultiply(
    struct dj_color_rgba_premul _premul
)
{
    if (_premul.a < D_COLOR_EPSILON)
    {
        return d_color_rgba_make(0.0f,
                                 0.0f,
                                 0.0f,
                                 0.0f);
    }

    return d_color_rgba_make(_premul.r / _premul.a,
                             _premul.g / _premul.a,
                             _premul.b / _premul.a,
                             _premul.a);
}

/**
 * @brief Porter-Duff "over" composite of premultiplied source onto
 *        premultiplied destination.
 *
 * @param[in] _src  source color (premultiplied).
 * @param[in] _dst  destination color (premultiplied).
 * @return the composited dj_color_rgba_premul.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgba_premul
d_color_rgba_blend_over(
    struct dj_color_rgba_premul _src,
    struct dj_color_rgba_premul _dst
)
{
    float one_minus_src_a = 1.0f - _src.a;

    return d_color_rgba_premul_make(_src.r + _dst.r * one_minus_src_a,
                                    _src.g + _dst.g * one_minus_src_a,
                                    _src.b + _dst.b * one_minus_src_a,
                                    _src.a + _dst.a * one_minus_src_a);
}

/**
 * @brief Porter-Duff "over" composite using straight-alpha inputs and output.
 *
 * @param[in] _src  source color (straight alpha).
 * @param[in] _dst  destination color (straight alpha).
 * @return the composited straight-alpha dj_color_rgba.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgba
d_color_rgba_blend_over_straight(
    struct dj_color_rgba _src,
    struct dj_color_rgba _dst
)
{
    struct dj_color_rgba_premul src_premul = d_color_rgba_premultiply(_src);
    struct dj_color_rgba_premul dst_premul = d_color_rgba_premultiply(_dst);

    return d_color_rgba_unpremultiply(
        d_color_rgba_blend_over(src_premul,
                                dst_premul)
    );
}


//==============================================================================
// 6.  8-BIT (DE)SERIALIZATION
//==============================================================================

/**
 * @brief A component in eight bits: clamped to [0, 1], then the nearest of 256
 *        steps.
 *
 * @param[in] _value  the component.
 * @return the byte; 0 for NaN, which clamping lets through and no byte can
 *         hold.
 */
D_CONSTEXPR_CPP14_INLINE
uint8_t
d_internal_color_unit_to_u8(
    float _value
)
{
    // NaN alone is not itself
    if (_value != _value)
    {
        return 0u;
    }

    return (uint8_t)(d_color_clamp_01(_value) * 255.0f + 0.5f);
}

/**
 * @brief Reads an RGB color from 8-bit channels: each byte over 255.
 *
 * @param[in] _u8  the 8-bit color.
 * @return the color.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgb
d_color_rgb_from_u8(
    struct dj_color_rgb_u8 _u8
)
{
    return d_color_rgb_make(_u8.r / 255.0f,
                            _u8.g / 255.0f,
                            _u8.b / 255.0f);
}

/**
 * @brief Writes an RGB color in 8-bit channels: each clamped to [0, 1], then
 *        the nearest byte.
 *
 * @param[in] _rgb  source color.
 * @return the 8-bit color.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgb_u8
d_color_rgb_to_u8(
    struct dj_color_rgb _rgb
)
{
    return d_color_rgb_u8_make(
               d_internal_color_unit_to_u8(_rgb.r),
               d_internal_color_unit_to_u8(_rgb.g),
               d_internal_color_unit_to_u8(_rgb.b));
}

/**
 * @brief Reads a straight-alpha RGBA color from 8-bit channels.
 *
 * @param[in] _u8  the 8-bit color.
 * @return the color.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgba
d_color_rgba_from_u8(
    struct dj_color_rgba_u8 _u8
)
{
    struct dj_color_rgb_u8 rgb_u8 = d_color_rgb_u8_make(_u8.r,
                                                        _u8.g,
                                                        _u8.b);
    struct dj_color_rgb    rgb    = d_color_rgb_from_u8(rgb_u8);

    return d_color_rgba_from_rgb(rgb,
                                 _u8.a / 255.0f);
}

/**
 * @brief Writes a straight-alpha RGBA color in 8-bit channels.
 *
 * @param[in] _rgba  source color.
 * @return the 8-bit color.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgba_u8
d_color_rgba_to_u8(
    struct dj_color_rgba _rgba
)
{
    struct dj_color_rgb    rgb    = d_color_rgb_make(_rgba.r,
                                                     _rgba.g,
                                                     _rgba.b);
    struct dj_color_rgb_u8 rgb_u8 = d_color_rgb_to_u8(rgb);

    return d_color_rgba_u8_make(
               rgb_u8.r,
               rgb_u8.g,
               rgb_u8.b,
               d_internal_color_unit_to_u8(_rgba.a));
}


//==============================================================================
// 7.  HEX (DE)SERIALIZATION
//==============================================================================

/**
 * @brief Reads an RGB color from a packed 0x00RRGGBB value.
 *
 * @param[in] _hex  the packed color.
 * @return the color.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgb
d_color_rgb_from_hex(
    dj_color_rgb_hex _hex
)
{
    struct dj_color_rgb_u8 rgb_u8 =
        d_color_rgb_u8_make((uint8_t)((_hex >> 16) & 0xFFu),
                            (uint8_t)((_hex >>  8) & 0xFFu),
                            (uint8_t)( _hex        & 0xFFu));

    return d_color_rgb_from_u8(rgb_u8);
}

/**
 * @brief Writes an RGB color as a packed 0x00RRGGBB value.
 *
 * @param[in] _rgb  source color.
 * @return the packed color.
 */
D_CONSTEXPR_CPP14_INLINE
dj_color_rgb_hex
d_color_rgb_to_hex(
    struct dj_color_rgb _rgb
)
{
    struct dj_color_rgb_u8 rgb_u8 = d_color_rgb_to_u8(_rgb);

    return ( ((dj_color_rgb_hex)rgb_u8.r << 16) |
             ((dj_color_rgb_hex)rgb_u8.g <<  8) |
              (dj_color_rgb_hex)rgb_u8.b );
}

/**
 * @brief Reads a straight-alpha RGBA color from a packed 0xRRGGBBAA value.
 *
 * @param[in] _hex  the packed color.
 * @return the color.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgba
d_color_rgba_from_hex(
    dj_color_rgba_hex _hex
)
{
    struct dj_color_rgba_u8 rgba_u8 =
        d_color_rgba_u8_make((uint8_t)((_hex >> 24) & 0xFFu),
                             (uint8_t)((_hex >> 16) & 0xFFu),
                             (uint8_t)((_hex >>  8) & 0xFFu),
                             (uint8_t)( _hex        & 0xFFu));

    return d_color_rgba_from_u8(rgba_u8);
}

/**
 * @brief Writes a straight-alpha RGBA color as a packed 0xRRGGBBAA value.
 *
 * @param[in] _rgba  source color.
 * @return the packed color.
 */
D_CONSTEXPR_CPP14_INLINE
dj_color_rgba_hex
d_color_rgba_to_hex(
    struct dj_color_rgba _rgba
)
{
    struct dj_color_rgba_u8 rgba_u8 = d_color_rgba_to_u8(_rgba);

    return ( ((dj_color_rgba_hex)rgba_u8.r << 24) |
             ((dj_color_rgba_hex)rgba_u8.g << 16) |
             ((dj_color_rgba_hex)rgba_u8.b <<  8) |
              (dj_color_rgba_hex)rgba_u8.a );
}

/**
 * @brief Parses a "#RRGGBB" string into an RGB color.
 *
 * @param[in]  _str      NUL-terminated candidate string.
 * @param[out] _out_rgb  destination color (written only on success).
 * @return true on a valid "#RRGGBB" string, false otherwise.
 */
D_INLINE
bool
d_color_rgb_from_hex_string(
    const char*          _str,
    struct dj_color_rgb* _out_rgb
)
{
    dj_color_rgb_hex hex = 0;
    int              i   = 0;

    if ( (_str == NULL) ||
         (_out_rgb == NULL) )
    {
        return false;
    }

    if (_str[0] != '#')
    {
        return false;
    }

    if (strlen(_str) != 7)
    {
        return false;
    }

    for (i = 1; i < 7; ++i)
    {
        char c     = _str[i];
        int  digit = 0;

        if ( (c >= '0') &&
             (c <= '9') )
        {
            digit = c - '0';
        }
        else if ( (c >= 'a') &&
                  (c <= 'f') )
        {
            digit = c - 'a' + 10;
        }
        else if ( (c >= 'A') &&
                  (c <= 'F') )
        {
            digit = c - 'A' + 10;
        }
        else
        {
            return false;
        }

        hex = (hex << 4) | (dj_color_rgb_hex)digit;
    }

    *_out_rgb = d_color_rgb_from_hex(hex);

    return true;
}

/**
 * @brief Parses a "#RRGGBBAA" string into a straight-alpha RGBA color.
 *
 * @param[in]  _str       NUL-terminated candidate string.
 * @param[out] _out_rgba  destination color (written only on success).
 * @return true on a valid "#RRGGBBAA" string, false otherwise.
 */
D_INLINE
bool
d_color_rgba_from_hex_string(
    const char*           _str,
    struct dj_color_rgba* _out_rgba
)
{
    dj_color_rgba_hex hex = 0;
    int               i   = 0;

    if ( (_str == NULL) ||
         (_out_rgba == NULL) )
    {
        return false;
    }

    if (_str[0] != '#')
    {
        return false;
    }

    if (strlen(_str) != 9)
    {
        return false;
    }

    for (i = 1; i < 9; ++i)
    {
        char c     = _str[i];
        int  digit = 0;

        if ( (c >= '0') &&
             (c <= '9') )
        {
            digit = c - '0';
        }
        else if ( (c >= 'a') &&
                  (c <= 'f') )
        {
            digit = c - 'a' + 10;
        }
        else if ( (c >= 'A') &&
                  (c <= 'F') )
        {
            digit = c - 'A' + 10;
        }
        else
        {
            return false;
        }

        hex = (hex << 4) | (dj_color_rgba_hex)digit;
    }

    *_out_rgba = d_color_rgba_from_hex(hex);

    return true;
}

/**
 * @brief Parses a "#RRGGBB" string directly to a packed hex value, returning 0
 *        on failure.
 *
 * @param[in] _str  NUL-terminated candidate string.
 * @return the packed color, or 0 if the string is invalid.
 */
D_INLINE
dj_color_rgb_hex
d_color_rgb_hex_from_string(
    const char* _str
)
{
    struct dj_color_rgb rgb = d_color_rgb_make(0.0f,
                                               0.0f,
                                               0.0f);

    if (d_color_rgb_from_hex_string(_str,
                                    &rgb))
    {
        return d_color_rgb_to_hex(rgb);
    }

    return 0;
}


//==============================================================================
// 8.  OPERATIONS
//==============================================================================

/**
 * @brief Relative luminance (Rec. 709 coefficients) of an RGB color, from its
 *        linear light. Runtime-only.
 *
 * @param[in] _rgb  source color.
 * @return luminance in [0, 1].
 */
D_INLINE
float
d_color_rgb_luminance(
    struct dj_color_rgb _rgb
)
{
    struct dj_color_rgb light = d_color_rgb_from_srgb(_rgb);

    return ( 0.2126729f * light.r +
             0.7151522f * light.g +
             0.0721750f * light.b );
}

/**
 * @brief Relative luminance of an RGBA color (alpha ignored). Runtime-only.
 *
 * @param[in] _rgba  source color.
 * @return luminance in [0, 1].
 */
D_INLINE
float
d_color_rgba_luminance(
    struct dj_color_rgba _rgba
)
{
    return d_color_rgb_luminance(d_color_rgb_from_rgba(_rgba));
}

/**
 * @brief WCAG contrast ratio between two RGB colors. Runtime-only.
 *
 * @param[in] _a  first color.
 * @param[in] _b  second color.
 * @return contrast ratio in [1, 21].
 */
D_INLINE
float
d_color_rgb_contrast_ratio(
    struct dj_color_rgb _a,
    struct dj_color_rgb _b
)
{
    float l1 = d_color_rgb_luminance(_a) + 0.05f;
    float l2 = d_color_rgb_luminance(_b) + 0.05f;

    return (l1 > l2) ? (l1 / l2) : (l2 / l1);
}

/**
 * @brief Gives the neutral gray that has the color's luminance. Runtime-only.
 *
 * @param[in] _rgb  source color.
 * @return the gray.
 */
D_INLINE
struct dj_color_rgb
d_color_rgb_to_grayscale(
    struct dj_color_rgb _rgb
)
{
    float gray = d_color_linear_to_srgb_component(d_color_rgb_luminance(_rgb));

    return d_color_rgb_make(gray,
                            gray,
                            gray);
}

/**
 * @brief Inverts each channel about 1.0.
 *
 * @param[in] _rgb  source color.
 * @return the inverted dj_color_rgb.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgb
d_color_rgb_invert(
    struct dj_color_rgb _rgb
)
{
    return d_color_rgb_make(1.0f - _rgb.r,
                            1.0f - _rgb.g,
                            1.0f - _rgb.b);
}

/**
 * @brief Linearly interpolates between two RGB colors.
 *
 * @param[in] _a  start color (returned at _t = 0).
 * @param[in] _b  end color (returned at _t = 1).
 * @param[in] _t  interpolation factor.
 * @return the interpolated dj_color_rgb.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgb
d_color_rgb_lerp(
    struct dj_color_rgb _a,
    struct dj_color_rgb _b,
    float               _t
)
{
    float u = 1.0f - _t;

    return d_color_rgb_make(_a.r * u + _b.r * _t,
                            _a.g * u + _b.g * _t,
                            _a.b * u + _b.b * _t);
}

/**
 * @brief Linearly interpolates between two straight-alpha RGBA colors.
 *
 * @param[in] _a  start color (returned at _t = 0).
 * @param[in] _b  end color (returned at _t = 1).
 * @param[in] _t  interpolation factor.
 * @return the interpolated dj_color_rgba.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_color_rgba
d_color_rgba_lerp(
    struct dj_color_rgba _a,
    struct dj_color_rgba _b,
    float                _t
)
{
    float u = 1.0f - _t;

    return d_color_rgba_make(_a.r * u + _b.r * _t,
                             _a.g * u + _b.g * _t,
                             _a.b * u + _b.b * _t,
                             _a.a * u + _b.a * _t);
}

/**
 * @brief Approximates the color of a blackbody radiator at a given color
 *        temperature (Tanner Helland approximation).
 *
 * @param[in] _kelvin  color temperature in kelvin (roughly 1000-40000).
 * @return the approximate dj_color_rgb.
 */
D_INLINE
struct dj_color_rgb
d_color_rgb_from_temperature(
    float _kelvin
)
{
    float temp = _kelvin / 100.0f;
    float r    = 0.0f;
    float g    = 0.0f;
    float b    = 0.0f;

    if (temp <= 66.0f)
    {
        r = 1.0f;
    }
    else
    {
        float rr = temp - 60.0f;
        rr = 329.698727446f * powf(rr,
                                   -0.1332047592f);
        r  = d_color_clamp_01(rr / 255.0f);
    }

    if (temp <= 66.0f)
    {
        float gg = temp;
        gg = 99.4708025861f * logf(gg) - 161.1195681661f;
        g  = d_color_clamp_01(gg / 255.0f);
    }
    else
    {
        float gg = temp - 60.0f;
        gg = 288.1221695283f * powf(gg,
                                    -0.0755148492f);
        g  = d_color_clamp_01(gg / 255.0f);
    }

    if (temp >= 66.0f)
    {
        b = 1.0f;
    }
    else if (temp <= 19.0f)
    {
        b = 0.0f;
    }
    else
    {
        float bb = temp - 10.0f;
        bb = 138.5177312231f * logf(bb) - 305.0447927307f;
        b  = d_color_clamp_01(bb / 255.0f);
    }

    return d_color_rgb_make(r,
                            g,
                            b);
}

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_COLOR_RGB_H
