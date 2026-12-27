/*******************************************************************************
* djinterp [utility]                                                 color_mix.h
*
* Colors of eight bits a channel (dj_color_rgba_u8), each worked out from others
* as the eye goes: mixed, made lighter or darker, told apart, and chosen to be
* read on something.
*   Colors are mixed and measured in CIELAB, where equal steps look equal, so
* that the middle of a blue and a yellow is no darker than either; the contrast
* is WCAG's. A color CIELAB has and sRGB has not is brought to the nearest there
* is.
*   What adds up is light, and a color is not written in it: twice the light is
* not twice the number. What is lit, or laid over something by light, is taken
* to light first (d_color_rgba_u8_to_linear) and brought back after.
*
* HOW TO USE
* ----------
*     struct dj_color_rgba_u8 blue = d_color_rgba_u8_from_rgb_hex(0x257DE0u);
*     struct dj_color_rgba_u8 pale = d_color_rgba_u8_lighten(blue, 30.0);
*     struct dj_color_rgba_u8 half = d_color_rgba_u8_mix(blue, pale, 0.5);
*
*     // white or black, whichever is easier to read on it
*     text = d_color_rgba_u8_readable_on(half, white, black);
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
* path:      /inc/djinterp/c/util/color/color_mix.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MAKING ONE
    ----------
    1.  By its number
         1.  d_color_rgba_u8_from_rgb_hex
    2.  By how it looks
         1.  d_color_rgba_u8_from_lch
    3.  From light
         1.  d_color_rgba_u8_from_linear
2.  OF ONE
    ------
    1.  Another like it
         1.  d_color_rgba_u8_lighten
         2.  d_color_rgba_u8_with_alpha
    2.  As light
         1.  d_color_rgba_u8_to_linear
3.  OF TWO
    ------
    1.  Between them
         1.  d_color_rgba_u8_mix
    2.  How they compare
         1.  d_color_rgba_u8_equal
         2.  d_color_rgba_u8_distance
         3.  d_color_rgba_u8_contrast
         4.  d_color_rgba_u8_readable_on
*/

#ifndef DJINTERP_C_UTIL_COLOR_MIX_H
#define DJINTERP_C_UTIL_COLOR_MIX_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../djinterp.h"  // framework root
#include "./color_rgb.h"     // dj_color_rgba_u8
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint8_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  MAKING ONE
//==============================================================================

// 1.1    By its number
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief A color by the number people write it as.
 *
 * @param[in] _rgb  it: 0x00RRGGBB.
 * @return the color, opaque.
 */
D_STATIC_INLINE
struct dj_color_rgba_u8
d_color_rgba_u8_from_rgb_hex(
    dj_color_rgb_hex _rgb
)
{
    return d_color_rgba_u8_make((uint8_t)((_rgb >> 16) & 0xFFu),
                                (uint8_t)((_rgb >> 8) & 0xFFu),
                                (uint8_t)(_rgb & 0xFFu),
                                255u);
}

// 1.2    By how it looks
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief A color by its lightness, its strength and its hue. Colors of one
 *        lightness and chroma look as bright as each other whatever the hue.
 *
 * @param[in] _lightness  0 for black to 100 for white.
 * @param[in] _chroma     0 for grey to about 130.
 * @param[in] _hue        in degrees: 0 is red, 90 yellow, 180 green, 270 blue.
 * @param[in] _alpha      the alpha, 0 to 1.
 * @return the nearest there is.
 */
struct dj_color_rgba_u8
d_color_rgba_u8_from_lch(
    double _lightness,
    double _chroma,
    double _hue,
    double _alpha
);

// 1.3    From light
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief The color light is seen as.
 *
 * @param[in] _light  how much there is of red, green and blue, each 0 to 1,
 *                    and the alpha, straight.
 * @return the color, each channel the nearest and held to its ends.
 */
struct dj_color_rgba_u8
d_color_rgba_u8_from_linear(
    struct dj_color_rgba _light
);


//==============================================================================
// 2.  OF ONE
//==============================================================================

// 2.1    Another like it
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief A color lighter or darker.
 *
 * @param[in] _color  the color.
 * @param[in] _by     by how much of the hundred from black to white; below 0
 *                    for darker.
 * @return it.
 */
struct dj_color_rgba_u8
d_color_rgba_u8_lighten(
    struct dj_color_rgba_u8 _color,
    double                  _by
);

// 2.1.2
/**
 * @brief A color with another alpha.
 *
 * @param[in] _color  the color.
 * @param[in] _alpha  the alpha, 0 to 1.
 * @return it.
 */
D_STATIC_INLINE
struct dj_color_rgba_u8
d_color_rgba_u8_with_alpha(
    struct dj_color_rgba_u8 _color,
    double                  _alpha
)
{
    const double            alpha =
        (_alpha < 0.0) ? 0.0 : (_alpha > 1.0) ? 1.0 : _alpha;
    struct dj_color_rgba_u8 color = _color;

    color.a = (uint8_t)((alpha * 255.0) + 0.5);

    return color;
}

// 2.2    As light
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief A color as light, which is what adds up where two are together.
 *
 * @param[in] _color  the color.
 * @return how much there is of red, green and blue, each 0 to 1, and the
 *         alpha, straight. It is for arithmetic: what takes a dj_color_rgba for
 *         a color would show it too dark.
 */
struct dj_color_rgba
d_color_rgba_u8_to_linear(
    struct dj_color_rgba_u8 _color
);


//==============================================================================
// 3.  OF TWO
//==============================================================================

// 3.1    Between them
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief A color a way from one to another, as the eye goes.
 *
 * @param[in] _a  where it starts.
 * @param[in] _b  where it ends.
 * @param[in] _t  how far along: 0 is the first, 1 the second.
 * @return it.
 */
struct dj_color_rgba_u8
d_color_rgba_u8_mix(
    struct dj_color_rgba_u8 _a,
    struct dj_color_rgba_u8 _b,
    double                  _t
);

// 3.2    How they compare
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief Whether two colors are one.
 *
 * @param[in] _a  one color.
 * @param[in] _b  the other.
 * @return true if so.
 */
D_STATIC_INLINE
bool
d_color_rgba_u8_equal(
    struct dj_color_rgba_u8 _a,
    struct dj_color_rgba_u8 _b
)
{
    return ( (_a.r == _b.r)  &&
             (_a.g == _b.g)  &&
             (_a.b == _b.b)  &&
             (_a.a == _b.a) );
}

// 3.2.2
/**
 * @brief How different two colors look.
 *
 * @param[in] _a  one color.
 * @param[in] _b  the other.
 * @return the distance in CIELAB: 2 is just seen, 100 is black from white.
 */
double
d_color_rgba_u8_distance(
    struct dj_color_rgba_u8 _a,
    struct dj_color_rgba_u8 _b
);

// 3.2.3
/**
 * @brief How far a color stands out from another, as WCAG measures it.
 *
 * @param[in] _a  one color.
 * @param[in] _b  the other.
 * @return the ratio, 1 to 21; text wants 4.5.
 */
double
d_color_rgba_u8_contrast(
    struct dj_color_rgba_u8 _a,
    struct dj_color_rgba_u8 _b
);

// 3.2.4
/**
 * @brief Whichever of two colors is easier to read on a third.
 *
 * @param[in] _background  what is behind.
 * @param[in] _light       the one that is tried first.
 * @param[in] _dark        the other.
 * @return it.
 */
struct dj_color_rgba_u8
d_color_rgba_u8_readable_on(
    struct dj_color_rgba_u8 _background,
    struct dj_color_rgba_u8 _light,
    struct dj_color_rgba_u8 _dark
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_COLOR_MIX_H
