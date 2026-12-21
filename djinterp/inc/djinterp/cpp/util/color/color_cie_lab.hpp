/*******************************************************************************
* djinterp [utility]                                           color_cie_lab.hpp
*
* C++ ergonomic layer for the CIE XYZ and CIE L*a*b* color models.
*   Both wrappers derive from their shared-kernel PODs (color_lab.h) without
* adding state. XYZ is the device-independent hub through which L*a*b* converts,
* so the two types are grouped together here. Construction, comparison,
* validation, and clamping forward to the C kernel; conversions are supplied by
* the color_convert facade.
*
* HOW TO USE
* ----------
*   Construct one from its channels, compare, validate and clamp it, and convert
* it with color_cast (color_convert.hpp):
*
*     DCieLab lab = color_cast<DCieLab>(DRgb(1.0f, 0.0f, 0.0f));
*     DCieXyz xyz = color_cast<DCieXyz>(lab);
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
* path:      /inc/djinterp/cpp/util/color/color_cie_lab.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE XYZ MODEL (DCieXyz)
    -----------------------
2.  THE LAB MODEL (DCieLab)
    -----------------------
*/

#ifndef DJINTERP_UTIL_COLOR_CIE_LAB_HPP
#define DJINTERP_UTIL_COLOR_CIE_LAB_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                 // framework root
#include "../../../c/util/color/color_lab.h"  // dj_color_xyz, dj_color_lab
#include "./color_common.hpp"                 // channel_t, model tags


NS_DJINTERP


//==============================================================================
// 1.  THE XYZ MODEL (DCieXyz)
//==============================================================================

// DCieXyz
//   struct: CIE 1931 XYZ color model. Wraps dj_color_xyz with
// constexpr construction and self-operations.
struct DCieXyz : dj_color_xyz
{
    using model_tag  = cie_xyz_tag;
    using value_type = channel_t;

    /**
     * @brief Constructs the colour zeroed.
     */
    D_CONSTEXPR
    DCieXyz()
        : dj_color_xyz{ value_type(0), value_type(0), value_type(0) }
    {}

    /**
     * @brief Constructs a colour from its channels.
     *
     * @param[in] _x  X.
     * @param[in] _y  Y.
     * @param[in] _z  Z.
     */
    D_CONSTEXPR
    DCieXyz(
        value_type _x,
        value_type _y,
        value_type _z
    )
        : dj_color_xyz{ _x, _y, _z }
    {}

    /**
     * @brief Wraps a dj_color_xyz the C kernel produced.
     *
     * @param[in] _pod  the C colour.
     */
    D_CONSTEXPR
    DCieXyz(
        const dj_color_xyz& _pod
    )
        : dj_color_xyz(_pod)
    {}

    /**
     * @brief Compares two colours channel by channel, exactly.
     *
     * @note A hidden friend, not a member, so either operand may be the C
     *       struct, converted, at every language level; found only when one
     *       operand is a DCieXyz.
     *
     * @param[in] _lhs  the left colour.
     * @param[in] _rhs  the right colour.
     * @return true if every channel is equal.
     */
    friend D_CONSTEXPR
    bool
    operator==(
        const DCieXyz& _lhs,
        const DCieXyz& _rhs
    )
    {
        return ( (_lhs.x == _rhs.x)  &&
                 (_lhs.y == _rhs.y)  &&
                 (_lhs.z == _rhs.z) );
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
        const DCieXyz& _lhs,
        const DCieXyz& _rhs
    )
    {
        return !(_lhs == _rhs);
    }

    /**
     * @brief Tells whether the colour is in range.
     *
     * @return true if every tristimulus value is non-negative.
     */
    D_CONSTEXPR_INLINE
    bool is_valid() const
    {
        return d_color_xyz_is_valid(*this);
    }

    /**
     * @brief Brings the colour into range.
     *
     * @return the colour with each tristimulus value made non-negative.
     */
    D_CONSTEXPR_INLINE
    DCieXyz clamp() const
    {
        return d_color_xyz_clamp(*this);
    }
};


//==============================================================================
// 2.  THE LAB MODEL (DCieLab)
//==============================================================================

// DCieLab
//   struct: CIE L*a*b* color model. Wraps dj_color_lab with
// constexpr construction and self-operations.
struct DCieLab : dj_color_lab
{
    using model_tag  = cie_lab_tag;
    using value_type = channel_t;

    /**
     * @brief Constructs the colour zeroed: black.
     */
    D_CONSTEXPR
    DCieLab()
        : dj_color_lab{ value_type(0), value_type(0), value_type(0) }
    {}

    /**
     * @brief Constructs a colour from its channels.
     *
     * @param[in] _l  L*, lightness, 0 to 100.
     * @param[in] _a  a*, green to red.
     * @param[in] _b  b*, blue to yellow.
     */
    D_CONSTEXPR
    DCieLab(
        value_type _l,
        value_type _a,
        value_type _b
    )
        : dj_color_lab{ _l, _a, _b }
    {}

    /**
     * @brief Wraps a dj_color_lab the C kernel produced.
     *
     * @param[in] _pod  the C colour.
     */
    D_CONSTEXPR
    DCieLab(
        const dj_color_lab& _pod
    )
        : dj_color_lab(_pod)
    {}

    /**
     * @brief Compares two colours channel by channel, exactly.
     *
     * @note A hidden friend, not a member, so either operand may be the C
     *       struct, converted, at every language level; found only when one
     *       operand is a DCieLab.
     *
     * @param[in] _lhs  the left colour.
     * @param[in] _rhs  the right colour.
     * @return true if every channel is equal.
     */
    friend D_CONSTEXPR
    bool
    operator==(
        const DCieLab& _lhs,
        const DCieLab& _rhs
    )
    {
        return ( (_lhs.l == _rhs.l)  &&
                 (_lhs.a == _rhs.a)  &&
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
        const DCieLab& _lhs,
        const DCieLab& _rhs
    )
    {
        return !(_lhs == _rhs);
    }

    /**
     * @brief Tells whether the colour is in range.
     *
     * @return true if L* lies in [0, 100].
     */
    D_CONSTEXPR_INLINE
    bool is_valid() const
    {
        return d_color_lab_is_valid(*this);
    }

    /**
     * @brief Brings the colour into range.
     *
     * @return the colour with L* clamped to [0, 100], a* and b* to [-128, 127].
     */
    D_CONSTEXPR_INLINE
    DCieLab clamp() const
    {
        return d_color_lab_clamp(*this);
    }
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_COLOR_CIE_LAB_HPP
