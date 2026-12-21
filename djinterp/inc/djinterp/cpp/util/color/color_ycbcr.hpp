/*******************************************************************************
* djinterp [utility]                                             color_ycbcr.hpp
*
* C++ ergonomic layer for the YCbCr color model (full-range BT.601).
*   `DYcbcr` derives from the shared-kernel POD (color_ycbcr.h) without adding
* state, providing constexpr construction, comparison, validation, and clamping
* that forward to the C kernel. Conversions are supplied by the color_convert
* facade.
*
* HOW TO USE
* ----------
*   Construct one from its channels, compare, validate and clamp it, and convert
* it with color_cast (color_convert.hpp):
*
*     DYcbcr y(0.5f, 0.0f, 0.0f);
*     DRgb   r = color_cast<DRgb>(y);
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
* path:      /inc/djinterp/cpp/util/color/color_ycbcr.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_UTIL_COLOR_YCBCR_HPP
#define DJINTERP_UTIL_COLOR_YCBCR_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                   // framework root
#include "../../../c/util/color/color_ycbcr.h"  // struct dj_color_ycbcr
#include "./color_common.hpp"                   // channel_t, model tags


NS_DJINTERP

// DYcbcr
//   struct: YCbCr color model. Wraps dj_color_ycbcr with constexpr
// construction and self-operations.
struct DYcbcr : dj_color_ycbcr
{
    using model_tag  = ycbcr_tag;
    using value_type = channel_t;

    /**
     * @brief Constructs the colour zeroed.
     */
    D_CONSTEXPR
    DYcbcr()
        : dj_color_ycbcr{ value_type(0), value_type(0), value_type(0) }
    {}

    /**
     * @brief Constructs a colour from its channels.
     *
     * @param[in] _y   luma, 0 to 1.
     * @param[in] _cb  blue-difference chroma, -0.5 to 0.5.
     * @param[in] _cr  red-difference chroma, -0.5 to 0.5.
     */
    D_CONSTEXPR
    DYcbcr(
        value_type _y,
        value_type _cb,
        value_type _cr
    )
        : dj_color_ycbcr{ _y, _cb, _cr }
    {}

    /**
     * @brief Wraps a dj_color_ycbcr the C kernel produced.
     *
     * @param[in] _pod  the C colour.
     */
    D_CONSTEXPR
    DYcbcr(
        const dj_color_ycbcr& _pod
    )
        : dj_color_ycbcr(_pod)
    {}

    /**
     * @brief Compares two colours channel by channel, exactly.
     *
     * @note A hidden friend, not a member, so either operand may be the C
     *       struct, converted, at every language level; found only when one
     *       operand is a DYcbcr.
     *
     * @param[in] _lhs  the left colour.
     * @param[in] _rhs  the right colour.
     * @return true if every channel is equal.
     */
    friend D_CONSTEXPR
    bool
    operator==(
        const DYcbcr& _lhs,
        const DYcbcr& _rhs
    )
    {
        return ( (_lhs.y  == _rhs.y)   &&
                 (_lhs.cb == _rhs.cb)  &&
                 (_lhs.cr == _rhs.cr) );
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
        const DYcbcr& _lhs,
        const DYcbcr& _rhs
    )
    {
        return !(_lhs == _rhs);
    }

    /**
     * @brief Tells whether the colour is in range.
     *
     * @return true if Y lies in [0, 1] and Cb and Cr in [-0.5, 0.5].
     */
    D_CONSTEXPR_INLINE
    bool is_valid() const
    {
        return d_color_ycbcr_is_valid(*this);
    }

    /**
     * @brief Brings the colour into range.
     *
     * @return the colour with Y clamped to [0, 1], Cb and Cr to [-0.5, 0.5].
     */
    D_CONSTEXPR_INLINE
    DYcbcr clamp() const
    {
        return d_color_ycbcr_clamp(*this);
    }
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_COLOR_YCBCR_HPP
