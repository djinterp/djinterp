/*******************************************************************************
* djinterp [re_std]                                              error_gamma.hpp
*
* the error and gamma functions:
*   erf, erfc, lgamma and tgamma.
*
*   THE C LIBRARY'S, RE-EXPORTED from C++11. std asks constexpr of them from
* C++26. They have it where the compiler folds the call, which GCC does and
* Clang does not: djinterp's math module, where the elementary functions'
* kernels come from, has none for these.
*
*   BACK-PORT: std has them from C++11, and re_std from C++98, through the
* compiler's builtins.
*
*   lgamma MAY WRITE A GLOBAL. On a POSIX system it leaves the sign of the gamma
* function in signgam, so two threads that call it race for that variable,
* though not for the result.
*
* HOW TO USE
* ----------
*   Include this header for re_std::erf, erfc, lgamma and tgamma, part of
* re_std's <cmath>.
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
* path:      /inc/re_std/cpp/cmath/error_gamma.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STD'S FUNCTIONS
    ---------------
2.  BACK-PORTS TO C++98
    -------------------
3.  THE C SPELLINGS
    ---------------
*/

#ifndef RE_STD_CMATH_ERROR_GAMMA_HPP
#define RE_STD_CMATH_ERROR_GAMMA_HPP 1

// re_std
#include "../../config.hpp"     // RE_STD_* configuration
#include "./cmath_internal.hpp"  // promoted, libm

// std
#include <cmath>  // erf, erfc, lgamma, tgamma


namespace re_std
{


//==============================================================================
// 1.  STD'S FUNCTIONS
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // erf / erfc / lgamma / tgamma
    //   function: std's own, from the C library.
    using ::std::erf;
    using ::std::erfc;
    using ::std::lgamma;
    using ::std::tgamma;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 2.  BACK-PORTS TO C++98
//==============================================================================

#if ( (!RE_STD_LANG_IS_CPP11_OR_HIGHER) &&                                     \
      (RE_STD_HAS_C99_MATH) )

/**
 * @brief Gives the error function.
 *
 * @param[in] _value  the value.
 * @return the result, from -1 to 1.
 */
template<typename Number>
RE_STD_NODISCARD
typename internal::promoted<Number>::type
erf(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return internal::libm::erf(static_cast<float_type>(_value));
}

/**
 * @brief Gives 1 minus the error function, without losing a small result.
 *
 * @param[in] _value  the value.
 * @return the result, from 2 down to 0.
 */
template<typename Number>
RE_STD_NODISCARD
typename internal::promoted<Number>::type
erfc(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return internal::libm::erfc(static_cast<float_type>(_value));
}

/**
 * @brief Gives the natural logarithm of the gamma function's magnitude.
 *
 * @param[in] _value  the value.
 * @return the logarithm.
 */
template<typename Number>
RE_STD_NODISCARD
typename internal::promoted<Number>::type
lgamma(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return internal::libm::lgamma(static_cast<float_type>(_value));
}

/**
 * @brief Gives the gamma function.
 *
 * @param[in] _value  the value; no negative integer.
 * @return the result: (n - 1)! for a positive integer n.
 */
template<typename Number>
RE_STD_NODISCARD
typename internal::promoted<Number>::type
tgamma(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return internal::libm::tgamma(static_cast<float_type>(_value));
}

#endif


//==============================================================================
// 3.  THE C SPELLINGS
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // erff / erfl / erfcf / erfcl / lgammaf / lgammal / tgammaf / tgammal
    //   function: the C spellings, float's with an f and long double's with an
    // l. They are <math.h>'s own, declared by it from C++11.
    using ::erff;
    using ::erfl;
    using ::erfcf;
    using ::erfcl;
    using ::lgammaf;
    using ::lgammal;
    using ::tgammaf;
    using ::tgammal;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_CMATH_ERROR_GAMMA_HPP
