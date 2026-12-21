/*******************************************************************************
* djinterp [utility]                                               color_hsl.hpp
*
* C++ ergonomic layer for the HSL color model.
*   `DHsl` derives from the shared-kernel POD (color_hsl.h) without adding
* state, providing constexpr construction, comparison, validation, and
* canonicalizing clamp that forward to the C kernel. Conversions are supplied by
* the color_convert facade.
*
* HOW TO USE
* ----------
*   Construct one from its channels, compare, validate and clamp it, and convert
* it with color_cast (color_convert.hpp):
*
*     DHsl h(210.0f, 0.5f, 0.4f);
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
* path:      /inc/djinterp/cpp/util/color/color_hsl.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_UTIL_COLOR_HSL_HPP
#define DJINTERP_UTIL_COLOR_HSL_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                 // framework root
#include "../../../c/util/color/color_hsl.h"  // struct dj_color_hsl
#include "./color_common.hpp"                 // channel_t, model tags


NS_DJINTERP

// DHsl
//   struct: HSL color model. Wraps dj_color_hsl with constexpr
// construction and self-operations.
struct DHsl : dj_color_hsl
{
    using model_tag  = hsl_tag;
    using value_type = channel_t;

    /**
     * @brief Constructs the colour zeroed: black.
     */
    D_CONSTEXPR
    DHsl()
        : dj_color_hsl{ value_type(0), value_type(0), value_type(0) }
    {}

    /**
     * @brief Constructs a colour from its channels.
     *
     * @param[in] _h  hue, in degrees, [0, 360).
     * @param[in] _s  saturation, 0 to 1.
     * @param[in] _l  lightness, 0 to 1.
     */
    D_CONSTEXPR
    DHsl(
         value_type _h,
         value_type _s,
         value_type _l
    )
        : dj_color_hsl{ _h, _s, _l }
    {}

    /**
     * @brief Wraps a dj_color_hsl the C kernel produced.
     *
     * @param[in] _pod  the C colour.
     */
    D_CONSTEXPR
    DHsl(
         const dj_color_hsl& _pod
    )
        : dj_color_hsl(_pod)
    {}

    /**
     * @brief Compares two colours channel by channel, exactly.
     *
     * @note A hidden friend, not a member, so either operand may be the C
     *       struct, converted, at every language level; found only when one
     *       operand is a DHsl.
     *
     * @param[in] _lhs  the left colour.
     * @param[in] _rhs  the right colour.
     * @return true if every channel is equal.
     */
    friend D_CONSTEXPR
    bool
    operator==(
        const DHsl& _lhs,
        const DHsl& _rhs
    )
    {
        return ( (_lhs.h == _rhs.h)  &&
                 (_lhs.s == _rhs.s)  &&
                 (_lhs.l == _rhs.l) );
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
        const DHsl& _lhs,
        const DHsl& _rhs
    )
    {
        return !(_lhs == _rhs);
    }

    /**
     * @brief Tells whether the colour is in range.
     *
     * @return true if the hue lies in [0, 360) and saturation and lightness in
     *         [0, 1].
     */
    D_CONSTEXPR_INLINE
    bool is_valid() const
    {
        return d_color_hsl_is_valid(*this);
    }

    /**
     * @brief Brings the colour into range.
     *
     * @return the colour with the hue wrapped into [0, 360), saturation and
     *         lightness clamped to [0, 1].
     */
    D_CONSTEXPR_INLINE
    DHsl clamp() const
    {
        return d_color_hsl_clamp(*this);
    }
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_COLOR_HSL_HPP
