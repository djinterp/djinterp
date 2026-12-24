/*******************************************************************************
* djinterp [re_std]                                          minimum_maximum.hpp
*
* the maximum, minimum and positive difference:
*   fmax, fmin and fdim.
*
*   A NaN IS A MISSING VALUE TO fmax AND fmin: the other argument is the answer,
* in either order. re_std::max_element and a plain comparison do otherwise,
* keeping whichever argument the comparison leaves.
*
*   WHICH ZERO fmax(-0.0, 0.0) GIVES is the C library's choice at run time. In a
* constant expression re_std gives the positive one to fmax and the negative one
* to fmin.
*
*   re_std's OWN, for constexpr: std has that from C++23 and re_std from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::fmax, fmin and fdim, part of re_std's
* <cmath>.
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
* path:      /inc/re_std/cpp/cmath/minimum_maximum.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IN A CONSTANT EXPRESSION
    ------------------------
2.  MAXIMUM, MINIMUM AND DIFFERENCE
    -------------------------------
3.  THE C SPELLINGS
    ---------------
*/

#ifndef RE_STD_CMATH_MINIMUM_MAXIMUM_HPP
#define RE_STD_CMATH_MINIMUM_MAXIMUM_HPP 1

// re_std
#include "../../config.hpp"     // RE_STD_* configuration
#include "./cmath_internal.hpp"  // promoted, libm, constant_signbit

#if RE_STD_HAS_C99_MATH


namespace re_std
{


//==============================================================================
// 1.  IN A CONSTANT EXPRESSION
//==============================================================================

namespace internal
{

    /**
     * @brief Subtracts, giving zero instead of a negative difference.
     *
     * @param[in] _first   the first value.
     * @param[in] _second  the second value.
     * @return the difference, or +0.0; a NaN where either is one.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    Float
    constant_fdim(
        Float _first,
        Float _second
    ) RE_STD_NOEXCEPT
    {
        return (_first != _first)
            ? _first
            : ( (_second != _second)
                  ? _second
                  : ( (_first > _second)
                        ? (_first - _second)
                        : static_cast<Float>(0) ) );
    }

    /**
     * @brief Returns the greater of two values, passing over a NaN.
     *
     * @param[in] _first   the first value.
     * @param[in] _second  the second value.
     * @return the greater; the other value where one is a NaN, and +0.0 of two
     *         zeros.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    Float
    constant_fmax(
        Float _first,
        Float _second
    ) RE_STD_NOEXCEPT
    {
        return ( (_first != _first)  ||
                 (_first < _second)  ||
                 ( (_first == _second) &&
                   (internal::constant_signbit(_first)) ) )
            ? _second
            : _first;
    }

    /**
     * @brief Returns the lesser of two values, passing over a NaN.
     *
     * @param[in] _first   the first value.
     * @param[in] _second  the second value.
     * @return the lesser; the other value where one is a NaN, and -0.0 of two
     *         zeros.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    Float
    constant_fmin(
        Float _first,
        Float _second
    ) RE_STD_NOEXCEPT
    {
        return ( (_first != _first)  ||
                 (_second < _first)  ||
                 ( (_first == _second) &&
                   (internal::constant_signbit(_second)) ) )
            ? _second
            : _first;
    }

}  // internal


//==============================================================================
// 2.  MAXIMUM, MINIMUM AND DIFFERENCE
//==============================================================================

/**
 * @brief Subtracts, giving zero instead of a negative difference.
 *
 * @param[in] _first   the first value.
 * @param[in] _second  the second value.
 * @return _first - _second where that is positive, or +0.0; a NaN where either
 *         is one.
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::promoted<First, Second>::type
fdim(
    First  _first,
    Second _second
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_fdim(static_cast<float_type>(_first),
                                  static_cast<float_type>(_second))
        : internal::libm::fdim(static_cast<float_type>(_first),
                               static_cast<float_type>(_second));
}

/**
 * @brief Returns the greater of two values, passing over a NaN.
 *
 * @param[in] _first   the first value.
 * @param[in] _second  the second value.
 * @return the greater, or the other value where one is a NaN.
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::promoted<First, Second>::type
fmax(
    First  _first,
    Second _second
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_fmax(static_cast<float_type>(_first),
                                  static_cast<float_type>(_second))
        : internal::libm::fmax(static_cast<float_type>(_first),
                               static_cast<float_type>(_second));
}

/**
 * @brief Returns the lesser of two values, passing over a NaN.
 *
 * @param[in] _first   the first value.
 * @param[in] _second  the second value.
 * @return the lesser, or the other value where one is a NaN.
 */
template<typename First,
         typename Second>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::promoted<First, Second>::type
fmin(
    First  _first,
    Second _second
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_fmin(static_cast<float_type>(_first),
                                  static_cast<float_type>(_second))
        : internal::libm::fmin(static_cast<float_type>(_first),
                               static_cast<float_type>(_second));
}


//==============================================================================
// 3.  THE C SPELLINGS
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // fdimf / fdiml / fmaxf / fmaxl / fminf / fminl
    //   function: the C spellings, float's with an f and long double's with an
    // l. They are <math.h>'s own, declared by it from C++11.
    using ::fdimf;
    using ::fdiml;
    using ::fmaxf;
    using ::fmaxl;
    using ::fminf;
    using ::fminl;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std

#endif  // RE_STD_HAS_C99_MATH


#endif  // RE_STD_CMATH_MINIMUM_MAXIMUM_HPP
