/*******************************************************************************
* re_std [numeric]                                         midpoint_floating.hpp
*
* midpoint_floating algorithm header:
*   overflow-safe floating-point midpoint:
*   `midpoint(a, b)` for floating-point a and b returns the point half way
* between them, computed so that it is correct across the WHOLE range - not
* just where (a + b) happens not to overflow.
*
*   WHY (a + b) / 2 IS WRONG.
*   It overflows to infinity whenever a and b are both near the top of the
* range, even though the true midpoint is perfectly representable:
* midpoint(1e308, 1e308) must be 1e308, but (1e308 + 1e308) is inf and inf/2
* is inf.  The obvious repair, a/2 + b/2, fixes that but breaks the other end:
* halving a subnormal loses its low bit to underflow, so the result drifts.
*
*   THE THREE-CASE FORM.
*   Neither expression is right everywhere, so the implementation picks per
* call, on the magnitudes:
*
*     both |a|,|b| <= max/2   ->  (a + b) / 2   no overflow possible; exact
*     |a| < min*2             ->  a + b/2       a is tiny, halving it would
*                                               underflow, so halve only b
*     |b| < min*2             ->  a/2 + b       mirror image
*     otherwise               ->  a/2 + b/2     both large; halve first
*
*   This is the formulation from P0811R3 and matches what the major standard
* libraries ship.
*
*   STD IS C++20; re_std IS C++98 (constexpr from C++11).
*   Nothing here needs a language feature past C++98 - it is comparisons and
* arithmetic over numeric_limits constants.  RE_STD_CONSTEXPR lifts it to a
* constant expression from C++11, nine years ahead of std.  No <cmath>: the
* absolute value is taken by an internal helper so the module keeps re_std's
* no-standard-headers rule and stays constexpr on C++11, where std::fabs is
* not.
*
*   NaN propagates: every comparison against a NaN is false, so a NaN input
* falls to the a/2 + b/2 branch and yields NaN, matching std.
*
* HOW TO USE
* ----------
*   Include this header for re_std::midpoint_floating, part of re_std's
* <numeric>; it needs C++11 or later.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/numeric/midpoint_floating.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_NUMERIC_MIDPOINT_FLOATING_HPP
#define RE_STD_NUMERIC_MIDPOINT_FLOATING_HPP 1

// floor, for now: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../limits/limits"                 // numeric_limits
#include "../type_traits/type_traits.hpp"   // enable_if, is_floating_point


namespace re_std
{

namespace internal
{

    /**
     * @brief Returns the magnitude of a floating-point value, without <cmath>.
     *
     * @note    Not a general abs: it does not treat -0.0 apart, as its caller
     *          only compares the result.
     *
     * @param[in] _value  the value.
     * @return |_value|.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    Float
    abs_fp(
        Float _value
    ) RE_STD_NOEXCEPT
    {
        return (_value < static_cast<Float>(0)) ? -_value : _value;
    }

}  // internal

/**
 * @brief Returns the floating-point value half way between _a and _b, without
 *        overflow at the top of the range or underflow at the bottom.
 *
 * @param[in] _a  the first value.
 * @param[in] _b  the second value.
 * @return the midpoint.
 */
template<typename Float>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename enable_if<is_floating_point<Float>::value, Float>::type
midpoint(
    Float _a,
    Float _b
) RE_STD_NOEXCEPT
{
    return (   internal::abs_fp(_a) <= (numeric_limits<Float>::max)()
                                      / static_cast<Float>(2)
            && internal::abs_fp(_b) <= (numeric_limits<Float>::max)()
                                      / static_cast<Float>(2) )
               // neither is large: the direct form cannot overflow
               ? (_a + _b) / static_cast<Float>(2)
         : ( internal::abs_fp(_a) < (numeric_limits<Float>::min)()
                                   * static_cast<Float>(2) )
               // a is tiny; halving it would underflow, so halve only b
               ? _a + _b / static_cast<Float>(2)
         : ( internal::abs_fp(_b) < (numeric_limits<Float>::min)()
                                   * static_cast<Float>(2) )
               // mirror image
               ? _a / static_cast<Float>(2) + _b
               // both large: halve before adding
               : _a / static_cast<Float>(2) + _b / static_cast<Float>(2);
}

}  // re_std

#endif  // floor, for now


#endif  // RE_STD_NUMERIC_MIDPOINT_FLOATING_HPP
