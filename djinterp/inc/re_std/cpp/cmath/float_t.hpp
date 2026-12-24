/*******************************************************************************
* djinterp [re_std]                                                  float_t.hpp
*
* <cmath>'s types and macros:
*   float_t and double_t are the types a float and a double are computed in:
* themselves, unless the target keeps excess precision, as x87 code does.
* __FLT_EVAL_METHOD__ says which, and at C++98, where std has neither name,
* re_std reads them from it as the C library does.
*
*   THE MACROS HAVE NO re_std:: SPELLING. <cmath> supplies them, and including
* this header makes them available:
*
*     HUGE_VAL, HUGE_VALF, HUGE_VALL       overflow results
*     INFINITY, NAN                        a float infinity and quiet NaN
*     FP_INFINITE, FP_NAN, FP_NORMAL,
*     FP_SUBNORMAL, FP_ZERO                what fpclassify returns
*     FP_ILOGB0, FP_ILOGBNAN               what ilogb returns for 0 and NaN
*     FP_FAST_FMA, FP_FAST_FMAF, _FMAL     defined where fma is as fast
*     MATH_ERRNO, MATH_ERREXCEPT,
*     math_errhandling                     how errors are reported
*
*   numeric_limits<Type>::infinity() and quiet_NaN() say the same with a type.
*
* HOW TO USE
* ----------
*   Include this header for re_std::float_t and re_std::double_t, and for the
* macros, part of re_std's <cmath>.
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
* path:      /inc/re_std/cpp/cmath/float_t.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_CMATH_FLOAT_T_HPP
#define RE_STD_CMATH_FLOAT_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// std
#include <cmath>  // float_t, double_t and the macros


namespace re_std
{

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // float_t / double_t
    //   type: the type float and double expressions are evaluated in, at least
    // as wide as each.
    using ::std::float_t;
    using ::std::double_t;

#elif ( defined(__FLT_EVAL_METHOD__) &&                                        \
        (__FLT_EVAL_METHOD__ == 2) )

    // float_t / double_t
    //   type: long double, where everything is evaluated in it.
    typedef long double float_t;
    typedef long double double_t;

#elif ( defined(__FLT_EVAL_METHOD__) &&                                        \
        (__FLT_EVAL_METHOD__ == 1) )

    // float_t / double_t
    //   type: double, where a float is evaluated in it.
    typedef double float_t;
    typedef double double_t;

#else

    // float_t / double_t
    //   type: each type itself.
    typedef float  float_t;
    typedef double double_t;

#endif

}  // re_std


#endif  // RE_STD_CMATH_FLOAT_T_HPP
