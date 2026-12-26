/*******************************************************************************
* djinterp [utility]                                               color_rgb.hpp
*
* C++ ergonomic layer for the RGB color model.
*   `DRgb` derives from the shared-kernel POD (color_rgb.h) without adding
* state, providing constexpr construction, comparison, validation, and clamping
* that forward to the C kernel. `DRgba` is the straight-alpha transport type: it
* deliberately carries no model_tag, so it is not a conversion-graph model.
* Conversions are supplied by the color_convert facade.
*
* HOW TO USE
* ----------
*   Construct one from its channels, compare, validate and clamp it, and convert
* it with color_cast (color_convert.hpp):
*
*     DRgb  c(0.2f, 0.4f, 0.6f);
*     DRgba t(0.2f, 0.4f, 0.6f, 0.5f);
*
*     DRgb mid = lerp(c, DRgb(1.0f, 1.0f, 1.0f), 0.5f);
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
* path:      /inc/djinterp/cpp/util/color/color_rgb.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RGB
    ---
2.  RGBA
    ----
3.  INTERPOLATION
    -------------
*/

#ifndef DJINTERP_UTIL_COLOR_RGB_HPP
#define DJINTERP_UTIL_COLOR_RGB_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                 // framework root
#include "../../../c/util/color/color_rgb.h"  // dj_color_rgb, dj_color_rgba
#include "./color_common.hpp"                 // channel_t, model tags


NS_DJINTERP


//==============================================================================
// 1.  RGB
//==============================================================================

// DRgb
//   struct: RGB color model, sRGB-encoded as dj_color_rgb is. Wraps it with
// constexpr construction and self-operations.
struct DRgb : dj_color_rgb
{
    using model_tag  = rgb_tag;
    using value_type = channel_t;

    /**
     * @brief Constructs the colour zeroed: black.
     */
    D_CONSTEXPR
    DRgb()
        : dj_color_rgb{ value_type(0), value_type(0), value_type(0) }
    {}

    /**
     * @brief Constructs a colour from its channels.
     *
     * @param[in] _r  red, 0 to 1.
     * @param[in] _g  green, 0 to 1.
     * @param[in] _b  blue, 0 to 1.
     */
    D_CONSTEXPR
    DRgb(
         value_type _r,
         value_type _g,
         value_type _b
    )
        : dj_color_rgb{ _r, _g, _b }
    {}

    /**
     * @brief Wraps a dj_color_rgb the C kernel produced.
     *
     * @param[in] _pod  the C colour.
     */
    D_CONSTEXPR
    DRgb(
         const dj_color_rgb& _pod
    )
        : dj_color_rgb(_pod)
    {}

    /**
     * @brief Compares two colours channel by channel, exactly.
     *
     * @note A hidden friend, not a member, so either operand may be the C
     *       struct, converted, at every language level; found only when one
     *       operand is a DRgb.
     *
     * @param[in] _lhs  the left colour.
     * @param[in] _rhs  the right colour.
     * @return true if every channel is equal.
     */
    friend D_CONSTEXPR
    bool
    operator==(
        const DRgb& _lhs,
        const DRgb& _rhs
    )
    {
        return ( (_lhs.r == _rhs.r)  &&
                 (_lhs.g == _rhs.g)  &&
                 (_lhs.b == _rhs.b) );
    }

    /**
     * @brief Compares two colours for inequality: the negation of operator==.
     *
     * @note Declared, so it exists at every language level: C++20 would rewrite
     *       a != b from ==, and earlier levels would not compile it at all.
     *
     * @param[in] _lhs  the left colour.
     * @param[in] _rhs  the right colour.
     * @return true if any channel differs.
     */
    friend D_CONSTEXPR
    bool
    operator!=(
        const DRgb& _lhs,
        const DRgb& _rhs
    )
    {
        return !(_lhs == _rhs);
    }

    /**
     * @brief Tells whether the colour is in range.
     *
     * @return true if every channel lies in [0, 1].
     */
    D_CONSTEXPR_INLINE
    bool is_valid() const
    {
        return d_color_rgb_is_valid(*this);
    }

    /**
     * @brief Brings the colour into range.
     *
     * @return the colour with each channel clamped to [0, 1].
     */
    D_CONSTEXPR_INLINE
    DRgb clamp() const
    {
        return d_color_rgb_clamp(*this);
    }
};


//==============================================================================
// 2.  RGBA
//==============================================================================

// DRgba
//   struct: RGB with straight alpha. A TRANSPORT type - it exposes no
// model_tag, so is_color_model<DRgba>::value is false and it does not
// participate in the conversion graph.
struct DRgba : dj_color_rgba
{
    using value_type = channel_t;

    /**
     * @brief Constructs the colour zeroed: transparent black.
     */
    D_CONSTEXPR
    DRgba()
        : dj_color_rgba{ value_type(0), value_type(0),
                        value_type(0), value_type(0) }
    {}

    /**
     * @brief Constructs a colour from its channels.
     *
     * @param[in] _r  red, 0 to 1.
     * @param[in] _g  green, 0 to 1.
     * @param[in] _b  blue, 0 to 1.
     * @param[in] _a  alpha, straight, 0 to 1.
     */
    D_CONSTEXPR
    DRgba(
        value_type _r,
        value_type _g,
        value_type _b,
        value_type _a
    )
        : dj_color_rgba{ _r, _g, _b, _a }
    {}

    /**
     * @brief Attaches straight alpha to an RGB colour.
     *
     * @param[in] _c  the colour.
     * @param[in] _a  alpha, 0 to 1.
     */
    D_CONSTEXPR
    DRgba(
        const DRgb& _c,
        value_type _a
    )
        : dj_color_rgba{ _c.r, _c.g, _c.b, _a }
    {}

    /**
     * @brief Wraps a dj_color_rgba the C kernel produced.
     *
     * @param[in] _pod  the C colour.
     */
    D_CONSTEXPR
    DRgba(
        const dj_color_rgba& _pod
    )
        : dj_color_rgba(_pod)
    {}

    /**
     * @brief Compares two colours channel by channel, exactly.
     *
     * @note A hidden friend, not a member, so either operand may be the C
     *       struct, converted, at every language level; found only when one
     *       operand is a DRgba.
     *
     * @param[in] _lhs  the left colour.
     * @param[in] _rhs  the right colour.
     * @return true if every channel is equal.
     */
    friend D_CONSTEXPR
    bool
    operator==(
        const DRgba& _lhs,
        const DRgba& _rhs
    )
    {
        return ( (_lhs.r == _rhs.r)  &&
                 (_lhs.g == _rhs.g)  &&
                 (_lhs.b == _rhs.b)  &&
                 (_lhs.a == _rhs.a) );
    }

    /**
     * @brief Compares two colours for inequality: the negation of operator==.
     *
     * @note Declared, so it exists at every language level: C++20 would rewrite
     *       a != b from ==, and earlier levels would not compile it at all.
     *
     * @param[in] _lhs  the left colour.
     * @param[in] _rhs  the right colour.
     * @return true if any channel differs.
     */
    friend D_CONSTEXPR
    bool
    operator!=(
        const DRgba& _lhs,
        const DRgba& _rhs
    )
    {
        return !(_lhs == _rhs);
    }

    /**
     * @brief Tells whether the colour is in range.
     *
     * @return true if every channel lies in [0, 1].
     */
    D_CONSTEXPR_INLINE
    bool is_valid() const
    {
        return d_color_rgba_is_valid(*this);
    }

    /**
     * @brief Brings the colour into range.
     *
     * @return the colour with each channel clamped to [0, 1].
     */
    D_CONSTEXPR_INLINE
    DRgba clamp() const
    {
        return d_color_rgba_clamp(*this);
    }

    /**
     * @brief Drops the alpha channel.
     *
     * @return the colour, as a DRgb.
     */
    D_CONSTEXPR_INLINE
    DRgb to_rgb() const
    {
        return DRgb(r,
                    g,
                    b);
    }
};


//==============================================================================
// 3.  INTERPOLATION
//==============================================================================

/**
 * @brief Interpolates linearly between two colours, channel by channel, through
 *        the C kernel.
 *
 * @param[in] _a  the colour at 0.
 * @param[in] _b  the colour at 1.
 * @param[in] _t  where between them, 0 to 1.
 * @return the colour at `_t`.
 */
D_NODISCARD D_CONSTEXPR_INLINE
DRgb
lerp(
    const DRgb& _a,
    const DRgb& _b,
    channel_t  _t
)
{
    return d_color_rgb_lerp(_a,
                            _b,
                            _t);
}

/**
 * @brief Interpolates linearly between two colours, channel by channel, alpha
 *        with them, through the C kernel.
 *
 * @param[in] _a  the colour at 0.
 * @param[in] _b  the colour at 1.
 * @param[in] _t  where between them, 0 to 1.
 * @return the colour at `_t`.
 */
D_NODISCARD D_CONSTEXPR_INLINE
DRgba
lerp(
    const DRgba& _a,
    const DRgba& _b,
    channel_t   _t
)
{
    return d_color_rgba_lerp(_a,
                             _b,
                             _t);
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_COLOR_RGB_HPP
