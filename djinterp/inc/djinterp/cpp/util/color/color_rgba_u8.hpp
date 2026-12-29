/*******************************************************************************
* djinterp [utility]                                           color_rgba_u8.hpp
*
* A colour of eight bits a channel, as it is written, as a value: what
* color_mix.h and color_text.h do with a dj_color_rgba_u8.
*   DRgbaU8 derives from the C struct without adding state, as DRgb does.
* linear() gives it as light, for what adds up, and from_linear() is the way
* back.
*
* HOW TO USE
* ----------
*     const DRgbaU8 blue = DRgbaU8::hex(0x257DE0u);
*     const DRgbaU8 pale = blue.lighten(30.0);
*     const DRgbaU8 ink  = pale.readable(DRgbaU8(255u, 255u, 255u), DRgbaU8());
*     std::string   text = blue.mix(pale, 0.5).text();
*
* OPTIONS
* -------
*   The channel values, at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++14 <--> C++26
* path:      /inc/djinterp/cpp/util/color/color_rgba_u8.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RGBA, EIGHT BITS A CHANNEL
    --------------------------
*/

#ifndef DJINTERP_UTIL_COLOR_RGBA_U8_HPP
#define DJINTERP_UTIL_COLOR_RGBA_U8_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule), as color_rgb.hpp is.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                  // framework root
#include "../../../c/util/color/color_mix.h"   // d_color_rgba_u8_mix
#include "../../../c/util/color/color_rgb.h"   // dj_color_rgba_u8
#include "../../../c/util/color/color_text.h"  // d_color_rgba_u8_write_text
#include "./color_rgb.hpp"                     // DRgba
// re_std
#include "../../../../re_std/cpp/string_view/string_view_typedefs.hpp"  // re_std::string_view
// std
#include <cstddef>  // std::size_t
#include <string>   // std::string


NS_DJINTERP


//==============================================================================
// 1.  RGBA, EIGHT BITS A CHANNEL
//==============================================================================

// DRgbaU8
//   struct: a colour as it is written: sRGB, eight bits a channel, its alpha
// apart from it. A transport type, as DRgba is: it has no model_tag.
struct DRgbaU8 : dj_color_rgba_u8
{
    /**
     * @brief Constructs opaque black.
     */
    D_CONSTEXPR
    DRgbaU8()
        : dj_color_rgba_u8{ 0u, 0u, 0u, 255u }
    {}

    /**
     * @brief Constructs a colour from its channels.
     *
     * @param[in] _r  red.
     * @param[in] _g  green.
     * @param[in] _b  blue.
     * @param[in] _a  alpha, straight.
     */
    D_CONSTEXPR
    DRgbaU8(
        ::uint8_t _r,
        ::uint8_t _g,
        ::uint8_t _b,
        ::uint8_t _a = 255u
    )
        : dj_color_rgba_u8{ _r, _g, _b, _a }
    {}

    /**
     * @brief Wraps a dj_color_rgba_u8.
     *
     * @param[in] _pod  the C colour.
     */
    D_CONSTEXPR
    DRgbaU8(
        const dj_color_rgba_u8& _pod
    )
        : dj_color_rgba_u8(_pod)
    {}

    /**
     * @brief The colour of a number, as people write one.
     *
     * @param[in] _rgb  0x00RRGGBB.
     * @return the colour, opaque.
     */
    D_NODISCARD
    static D_CONSTEXPR DRgbaU8 hex(
        dj_color_rgb_hex _rgb
    )
    {
        return DRgbaU8(static_cast< ::uint8_t>((_rgb >> 16) & 0xFFu),
                       static_cast< ::uint8_t>((_rgb >> 8) & 0xFFu),
                       static_cast< ::uint8_t>(_rgb & 0xFFu));
    }

    /**
     * @brief The colour of a text: "#rrggbb" or "#rrggbbaa".
     *
     * @param[in]  _text  the text.
     * @param[out] _out   receives the colour.
     * @return true, or false where it is no such text, _out left as it was.
     */
    static bool from_text(
        re_std::string_view _text,
        DRgbaU8&            _out
    )
    {
        return d_color_rgba_u8_read_text(_text.data(),
                                         _text.size(),
                                         &_out);
    }

    /**
     * @brief A colour by its lightness, its strength and its hue. Colours of
     *        one lightness and chroma look as bright as each other whatever the
     *        hue.
     *
     * @param[in] _lightness  0 for black to 100 for white.
     * @param[in] _chroma     0 for grey to about 130.
     * @param[in] _hue        in degrees: 0 is red, 90 yellow, 180 green, 270
     *                        blue.
     * @param[in] _alpha      the alpha, 0 to 1.
     * @return the nearest there is.
     */
    D_NODISCARD
    static DRgbaU8 lch(
        double _lightness,
        double _chroma,
        double _hue,
        double _alpha     = 1.0
    )
    {
        return d_color_rgba_u8_from_lch(_lightness,
                                        _chroma,
                                        _hue,
                                        _alpha);
    }

    /**
     * @brief The colour light is seen as.
     *
     * @param[in] _light  how much there is of red, green and blue, each 0 to 1,
     *                    and the alpha, straight.
     * @return it, each channel to the nearest and held to its ends.
     */
    D_NODISCARD
    static DRgbaU8 from_linear(
        const dj_color_rgba& _light
    )
    {
        return d_color_rgba_u8_from_linear(_light);
    }

    /**
     * @brief The colour as light, which is what adds up where two are together.
     *
     * @return how much there is of red, green and blue, each 0 to 1, and the
     *         alpha, straight: for arithmetic, and no colour to be shown.
     */
    D_NODISCARD
    DRgba linear() const
    {
        return DRgba(d_color_rgba_u8_to_linear(*this));
    }

    /**
     * @brief The colour as "#rrggbb", or "#rrggbbaa" where it is not opaque.
     *
     * @return the text.
     */
    D_NODISCARD
    std::string text() const
    {
        char              digits[D_COLOR_TEXT_MAX];  // filled before it is read
        const std::size_t size = d_color_rgba_u8_write_text(*this,
                                                            digits);

        return std::string(digits,
                           size);
    }

    /**
     * @brief A colour a way from this one to another, as the eye goes.
     *
     * @param[in] _other  the other.
     * @param[in] _t      how far along: 0 is this one, 1 the other.
     * @return it.
     */
    D_NODISCARD
    DRgbaU8 mix(
        const dj_color_rgba_u8& _other,
        double                  _t
    ) const
    {
        return d_color_rgba_u8_mix(*this,
                                   _other,
                                   _t);
    }

    /**
     * @brief The colour lighter or darker, its hue kept.
     *
     * @param[in] _by  by how much of the hundred from black to white; below 0
     *                 for darker.
     * @return it.
     */
    D_NODISCARD
    DRgbaU8 lighten(
        double _by
    ) const
    {
        return d_color_rgba_u8_lighten(*this,
                                       _by);
    }

    /**
     * @brief The colour with another alpha.
     *
     * @param[in] _alpha  the alpha, 0 to 1.
     * @return it.
     */
    D_NODISCARD
    DRgbaU8 with_alpha(
        double _alpha
    ) const
    {
        return d_color_rgba_u8_with_alpha(*this,
                                          _alpha);
    }

    /**
     * @brief How far the colour stands out from another, as WCAG measures it.
     *
     * @param[in] _other  the other.
     * @return the ratio, 1 to 21; text wants 4.5.
     */
    D_NODISCARD
    double contrast(
        const dj_color_rgba_u8& _other
    ) const
    {
        return d_color_rgba_u8_contrast(*this,
                                        _other);
    }

    /**
     * @brief How different the two look.
     *
     * @param[in] _other  the other.
     * @return the distance in CIELAB: 2 is just seen, 100 is black from white.
     */
    D_NODISCARD
    double distance(
        const dj_color_rgba_u8& _other
    ) const
    {
        return d_color_rgba_u8_distance(*this,
                                        _other);
    }

    /**
     * @brief Whichever of two colours is easier to read on this one.
     *
     * @param[in] _light  the one that is tried first.
     * @param[in] _dark   the other.
     * @return it.
     */
    D_NODISCARD
    DRgbaU8 readable(
        const dj_color_rgba_u8& _light,
        const dj_color_rgba_u8& _dark
    ) const
    {
        return d_color_rgba_u8_readable_on(*this,
                                           _light,
                                           _dark);
    }

    /**
     * @brief Compares two colours channel by channel.
     *
     * @note A hidden friend, not a member, so either operand may be the C
     *       struct, converted.
     *
     * @param[in] _lhs  the left colour.
     * @param[in] _rhs  the right colour.
     * @return true if every channel is equal.
     */
    friend D_CONSTEXPR
    bool
    operator==(
        const DRgbaU8& _lhs,
        const DRgbaU8& _rhs
    )
    {
        return ( (_lhs.r == _rhs.r)  &&
                 (_lhs.g == _rhs.g)  &&
                 (_lhs.b == _rhs.b)  &&
                 (_lhs.a == _rhs.a) );
    }

    /**
     * @brief Compares two colours for inequality.
     *
     * @note A hidden friend, not a member, so either operand may be the C
     *       struct, converted.
     *
     * @param[in] _lhs  the left colour.
     * @param[in] _rhs  the right colour.
     * @return true if any channel differs.
     */
    friend D_CONSTEXPR
    bool
    operator!=(
        const DRgbaU8& _lhs,
        const DRgbaU8& _rhs
    )
    {
        return !(_lhs == _rhs);
    }
};

D_STATIC_ASSERT((sizeof(DRgbaU8) == sizeof(dj_color_rgba_u8)),
                "a DRgbaU8 is the C struct and adds nothing to it");

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_COLOR_RGBA_U8_HPP
