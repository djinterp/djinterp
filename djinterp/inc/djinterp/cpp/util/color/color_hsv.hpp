/*******************************************************************************
* djinterp [utility]                                               color_hsv.hpp
*
* C++ ergonomic layer for the HSV color model.
*   `DHsv` derives from the shared-kernel POD (color_hsv.h) without adding
* state, providing constexpr construction, comparison, validation, and
* canonicalizing clamp that forward to the C kernel. Conversions are supplied by
* the color_convert facade.
*
* HOW TO USE
* ----------
*   Construct one from its channels, compare, validate and clamp it, and convert
* it with color_cast (color_convert.hpp):
*
*     DHsv h(210.0f, 0.5f, 0.6f);
*     DRgb r = color_cast<DRgb>(h);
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
* path:      /inc/djinterp/cpp/util/color/color_hsv.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_UTIL_COLOR_HSV_HPP
#define DJINTERP_UTIL_COLOR_HSV_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                 // framework root
#include "../../../c/util/color/color_hsv.h"  // struct dj_color_hsv
#include "./color_common.hpp"                 // channel_t, model tags


NS_DJINTERP

// DHsv
//   struct: HSV color model. Wraps dj_color_hsv with constexpr
// construction and self-operations.
struct DHsv : dj_color_hsv
{
    using model_tag  = hsv_tag;
    using value_type = channel_t;

    /**
     * @brief Constructs the colour zeroed: black.
     */
    D_CONSTEXPR
    DHsv()
        : dj_color_hsv{ value_type(0), value_type(0), value_type(0) }
    {}

    /**
     * @brief Constructs a colour from its channels.
     *
     * @param[in] _h  hue, in degrees, [0, 360).
     * @param[in] _s  saturation, 0 to 1.
     * @param[in] _v  value, 0 to 1.
     */
    D_CONSTEXPR
    DHsv(
         value_type _h,
         value_type _s,
         value_type _v
    )
        : dj_color_hsv{ _h, _s, _v }
    {}

    /**
     * @brief Wraps a dj_color_hsv the C kernel produced.
     *
     * @param[in] _pod  the C colour.
     */
    D_CONSTEXPR
    DHsv(
         const dj_color_hsv& _pod
    )
        : dj_color_hsv(_pod)
    {}

    /**
     * @brief Compares two colours channel by channel, exactly.
     *
     * @note A hidden friend, not a member, so either operand may be the C
     *       struct, converted, at every language level; found only when one
     *       operand is a DHsv.
     *
     * @param[in] _lhs  the left colour.
     * @param[in] _rhs  the right colour.
     * @return true if every channel is equal.
     */
    friend D_CONSTEXPR
    bool
    operator==(
        const DHsv& _lhs,
        const DHsv& _rhs
    )
    {
        return ( (_lhs.h == _rhs.h)  &&
                 (_lhs.s == _rhs.s)  &&
                 (_lhs.v == _rhs.v) );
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
        const DHsv& _lhs,
        const DHsv& _rhs
    )
    {
        return !(_lhs == _rhs);
    }

    /**
     * @brief Tells whether the colour is in range.
     *
     * @return true if the hue lies in [0, 360) and saturation and value in [0,
     *         1].
     */
    D_CONSTEXPR_INLINE
    bool is_valid() const
    {
        return d_color_hsv_is_valid(*this);
    }

    /**
     * @brief Brings the colour into range.
     *
     * @return the colour with the hue wrapped into [0, 360), saturation and
     *         value clamped to [0, 1].
     */
    D_CONSTEXPR_INLINE
    DHsv clamp() const
    {
        return d_color_hsv_clamp(*this);
    }
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_COLOR_HSV_HPP
