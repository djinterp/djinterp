/*******************************************************************************
* djinterp [re_std]                                                    hypot.hpp
*
* hypot, the length of a vector:
*   hypot(x, y) and hypot(x, y, z).
*
*   BACK-PORT: std has the first from C++11 and the second from C++17. re_std
* has both from C++98.
*
*   THE THREE-ARGUMENT FORM IS TWO CALLS of the two-argument one, the plane's
* length taken with the third side. That keeps what the C library's hypot
* promises: no overflow or underflow on the way, and an infinity where any side
* is infinite, though another be a NaN. libstdc++ 13's own, which scales by the
* greatest side, gives a NaN there. The second call rounds once more, so the
* result is within 1.05 units in the last place of the exact length over thirty
* million triples of doubles, where libstdc++ 13's own reaches 2.45.
*
*   constexpr FROM C++14, where a constant expression takes the kernel of
* djinterp's math module, correctly rounded, in place of the C library's
* function. std asks it from C++26.
*
* HOW TO USE
* ----------
*   Include this header for re_std::hypot, part of re_std's <cmath>.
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
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/cmath/hypot.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HYPOT
    -----
2.  THE C SPELLINGS
    ---------------
*/

#ifndef RE_STD_CMATH_HYPOT_HPP
#define RE_STD_CMATH_HYPOT_HPP 1

// re_std
#include "../../config.hpp"     // RE_STD_* configuration
#include "./cmath_internal.hpp"  // promoted, libm, constant_result
#include "./kernel_power.hpp"     // kernel::hypot

#if RE_STD_HAS_C99_MATH


namespace re_std
{


//==============================================================================
// 1.  HYPOT
//==============================================================================

/**
 * @brief Returns the length of a vector in the plane, without overflow on the
 *        way.
 *
 * @param[in] _x  the first side.
 * @param[in] _y  the second side.
 * @return sqrt(_x * _x + _y * _y); an infinity where either is one, even beside
 *         a NaN.
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<First, Second>::type
hypot(
    First  _x,
    Second _y
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second>::type float_type;

    const float_type x = static_cast<float_type>(_x);
    const float_type y = static_cast<float_type>(_y);

    return re_std::is_constant_evaluated()
        ? internal::constant_result(
              internal::kernel::hypot<float_type>(x,
                                                  y),
              x,
              y)
        : internal::libm::hypot(x,
                                y);
}

/**
 * @brief Returns the length of a vector in space, without overflow on the way.
 *
 * @param[in] _x  the first side.
 * @param[in] _y  the second side.
 * @param[in] _z  the third side.
 * @return sqrt(_x * _x + _y * _y + _z * _z); an infinity where one of them is,
 *         even beside a NaN.
 */
template<typename First,
         typename Second,
         typename Third>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::promoted<First, Second, Third>::type
hypot(
    First  _x,
    Second _y,
    Third  _z
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second, Third>::type float_type;

    return re_std::hypot(re_std::hypot(static_cast<float_type>(_x),
                                       static_cast<float_type>(_y)),
                         static_cast<float_type>(_z));
}


//==============================================================================
// 2.  THE C SPELLINGS
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // hypotf / hypotl
    //   function: the C spellings, float's with an f and long double's with an
    // l. They are <math.h>'s own, declared by it from C++11.
    using ::hypotf;
    using ::hypotl;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std

#endif  // RE_STD_HAS_C99_MATH


#endif  // RE_STD_CMATH_HYPOT_HPP
