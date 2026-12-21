/*******************************************************************************
* djinterp [utility]                                              color_cmyk.hpp
*
* C++ ergonomic layer for the CMYK color model.
*   `DCmyk` derives from the shared-kernel POD (color_cmyk.h) without adding
* state, providing constexpr construction, comparison, validation, and clamping
* that forward to the C kernel. Conversions are supplied by the color_convert
* facade.
*
* HOW TO USE
* ----------
*   Construct one from its channels, compare, validate and clamp it, and convert
* it with color_cast (color_convert.hpp):
*
*     DCmyk c(0.0f, 0.5f, 1.0f, 0.1f);
*     DRgb  r = color_cast<DRgb>(c);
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
* path:      /inc/djinterp/cpp/util/color/color_cmyk.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_UTIL_COLOR_CMYK_HPP
#define DJINTERP_UTIL_COLOR_CMYK_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                  // framework root
#include "../../../c/util/color/color_cmyk.h"  // struct dj_color_cmyk
#include "./color_common.hpp"                  // channel_t, model tags


NS_DJINTERP

// DCmyk
//   struct: CMYK color model. Wraps dj_color_cmyk with constexpr
// construction and self-operations.
struct DCmyk : dj_color_cmyk
{
    using model_tag  = cmyk_tag;
    using value_type = channel_t;

    /**
     * @brief Constructs the colour zeroed: no ink, white.
     */
    D_CONSTEXPR
    DCmyk()
        : dj_color_cmyk{ value_type(0), value_type(0),
                        value_type(0), value_type(0) }
    {}

    /**
     * @brief Constructs a colour from its channels.
     *
     * @param[in] _c  cyan, 0 to 1.
     * @param[in] _m  magenta, 0 to 1.
     * @param[in] _y  yellow, 0 to 1.
     * @param[in] _k  key (black), 0 to 1.
     */
    D_CONSTEXPR
    DCmyk(
        value_type _c,
        value_type _m,
        value_type _y,
        value_type _k
    )
        : dj_color_cmyk{ _c, _m, _y, _k }
    {}

    /**
     * @brief Wraps a dj_color_cmyk the C kernel produced.
     *
     * @param[in] _pod  the C colour.
     */
    D_CONSTEXPR
    DCmyk(
        const dj_color_cmyk& _pod
    )
        : dj_color_cmyk(_pod)
    {}

    /**
     * @brief Compares two colours channel by channel, exactly.
     *
     * @note A hidden friend, not a member, so either operand may be the C
     *       struct, converted, at every language level; found only when one
     *       operand is a DCmyk.
     *
     * @param[in] _lhs  the left colour.
     * @param[in] _rhs  the right colour.
     * @return true if every channel is equal.
     */
    friend D_CONSTEXPR
    bool
    operator==(
        const DCmyk& _lhs,
        const DCmyk& _rhs
    )
    {
        return ( (_lhs.c == _rhs.c)  &&
                 (_lhs.m == _rhs.m)  &&
                 (_lhs.y == _rhs.y)  &&
                 (_lhs.k == _rhs.k) );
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
        const DCmyk& _lhs,
        const DCmyk& _rhs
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
        return d_color_cmyk_is_valid(*this);
    }

    /**
     * @brief Brings the colour into range.
     *
     * @return the colour with each channel clamped to [0, 1].
     */
    D_CONSTEXPR_INLINE
    DCmyk clamp() const
    {
        return d_color_cmyk_clamp(*this);
    }
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_COLOR_CMYK_HPP
