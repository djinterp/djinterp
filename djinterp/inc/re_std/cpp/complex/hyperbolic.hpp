/*******************************************************************************
* djinterp [re_std]                                               hyperbolic.hpp
*
* The hyperbolic functions of a complex number, and their inverses:
*   sinh, cosh and tanh; asinh, acosh and atanh. The inverses are C++11's in std
* and here at every level. asinh is cut along the imaginary axis outside [-i,
* i], acosh along the real axis below 1, and atanh along the real axis outside
* [-1, 1].
*
*   THE BRANCH CUTS AND THE VALUES at the zeros, the infinities and the NaNs are
* those of C's Annex G, which std refers to: a -0 names the side of a cut it
* stands on.
*
*   TWO HALVES, ONE ALGORITHM. At run time the real functions inside are the C
* library's; in a constant expression, from C++14, they are <cmath>'s own
* kernels in long double, so that the result is right to the last place or
* nearly. std asks constexpr of these from C++26. Where finite parts give an
* infinity or a NaN, a pole or an overflow, the call is no constant expression.
*
* HOW TO USE
* ----------
*   Include this header for re_std::sinh, cosh, tanh, asinh, acosh and atanh,
* part of re_std's <complex>.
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
* path:      /inc/re_std/cpp/complex/hyperbolic.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE FUNCTIONS
    -------------
2.  THEIR INVERSES
    --------------
*/

#ifndef RE_STD_COMPLEX_HYPERBOLIC_HPP
#define RE_STD_COMPLEX_HYPERBOLIC_HPP 1

// re_std
#include "../../config.hpp"                          // RE_STD_* configuration
#include "./complex.hpp"                             // complex
#include "./complex_internal.hpp"                    // parts_of, complex_of,
                                                     // constant_complex
#include "./real_functions.hpp"                      // library_real,
                                                     // constant_real
#include "./kernel_hyperbolic.hpp"                   // complex_kernel::sinh,
                                                     // cosh, tanh
#include "../type_traits/is_constant_evaluated.hpp"  // is_constant_evaluated


namespace re_std
{


//==============================================================================
// 1.  THE FUNCTIONS
//==============================================================================

/**
 * @brief Returns the hyperbolic sine.
 *
 * @param[in] _z  the number.
 * @return the hyperbolic sine of _z.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
sinh(
    const complex<Type>& _z
)
{
    return re_std::is_constant_evaluated()
        ? internal::constant_complex<Type>(
              internal::complex_kernel::sinh<internal::constant_real>(
                  internal::long_parts_of(_z)),
              internal::is_finite_complex(_z))
        : internal::complex_of(
              internal::complex_kernel::sinh<internal::library_real>(
                  internal::parts_of(_z)));
}

/**
 * @brief Returns the hyperbolic cosine.
 *
 * @param[in] _z  the number.
 * @return the hyperbolic cosine of _z.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
cosh(
    const complex<Type>& _z
)
{
    return re_std::is_constant_evaluated()
        ? internal::constant_complex<Type>(
              internal::complex_kernel::cosh<internal::constant_real>(
                  internal::long_parts_of(_z)),
              internal::is_finite_complex(_z))
        : internal::complex_of(
              internal::complex_kernel::cosh<internal::library_real>(
                  internal::parts_of(_z)));
}

/**
 * @brief Returns the hyperbolic tangent.
 *
 * @param[in] _z  the number.
 * @return the hyperbolic tangent of _z.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
tanh(
    const complex<Type>& _z
)
{
    return re_std::is_constant_evaluated()
        ? internal::constant_complex<Type>(
              internal::complex_kernel::tanh<internal::constant_real>(
                  internal::long_parts_of(_z)),
              internal::is_finite_complex(_z))
        : internal::complex_of(
              internal::complex_kernel::tanh<internal::library_real>(
                  internal::parts_of(_z)));
}


//==============================================================================
// 2.  THEIR INVERSES
//==============================================================================

/**
 * @brief Returns the inverse hyperbolic sine.
 *
 * @param[in] _z  the number.
 * @return the inverse, its imaginary part in [-pi/2, pi/2].
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
asinh(
    const complex<Type>& _z
)
{
    return re_std::is_constant_evaluated()
        ? internal::constant_complex<Type>(
              internal::complex_kernel::asinh<internal::constant_real>(
                  internal::long_parts_of(_z)),
              internal::is_finite_complex(_z))
        : internal::complex_of(
              internal::complex_kernel::asinh<internal::library_real>(
                  internal::parts_of(_z)));
}

/**
 * @brief Returns the inverse hyperbolic cosine.
 *
 * @param[in] _z  the number.
 * @return the inverse, its real part not negative and its imaginary part in
 *         [-pi, pi].
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
acosh(
    const complex<Type>& _z
)
{
    return re_std::is_constant_evaluated()
        ? internal::constant_complex<Type>(
              internal::complex_kernel::acosh<internal::constant_real>(
                  internal::long_parts_of(_z)),
              internal::is_finite_complex(_z))
        : internal::complex_of(
              internal::complex_kernel::acosh<internal::library_real>(
                  internal::parts_of(_z)));
}

/**
 * @brief Returns the inverse hyperbolic tangent.
 *
 * @param[in] _z  the number.
 * @return the inverse, its imaginary part in [-pi/2, pi/2].
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
atanh(
    const complex<Type>& _z
)
{
    return re_std::is_constant_evaluated()
        ? internal::constant_complex<Type>(
              internal::complex_kernel::atanh<internal::constant_real>(
                  internal::long_parts_of(_z)),
              internal::is_finite_complex(_z))
        : internal::complex_of(
              internal::complex_kernel::atanh<internal::library_real>(
                  internal::parts_of(_z)));
}

}  // re_std


#endif  // RE_STD_COMPLEX_HYPERBOLIC_HPP
