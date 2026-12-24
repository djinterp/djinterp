/*******************************************************************************
* djinterp [re_std]                                            trigonometric.hpp
*
* The circular functions of a complex number, and their inverses:
*   sin, cos and tan; asin, acos and atan. The inverses are C++11's in std and
* here at every level. asin and acos are cut along the real axis outside [-1,
* 1], and atan along the imaginary axis outside [-i, i].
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
*   Include this header for re_std::sin, cos, tan, asin, acos and atan, part of
* re_std's <complex>.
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
* path:      /inc/re_std/cpp/complex/trigonometric.hpp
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

#ifndef RE_STD_COMPLEX_TRIGONOMETRIC_HPP
#define RE_STD_COMPLEX_TRIGONOMETRIC_HPP 1

// re_std
#include "../../config.hpp"                          // RE_STD_* configuration
#include "./complex.hpp"                             // complex
#include "./complex_internal.hpp"                    // parts_of, complex_of,
                                                     // constant_complex
#include "./real_functions.hpp"                      // library_real,
                                                     // constant_real
#include "./kernel_hyperbolic.hpp"                   // complex_kernel::sin,
                                                     // cos, tan
#include "../type_traits/is_constant_evaluated.hpp"  // is_constant_evaluated


namespace re_std
{


//==============================================================================
// 1.  THE FUNCTIONS
//==============================================================================

/**
 * @brief Returns the sine.
 *
 * @param[in] _z  the number.
 * @return the sine of _z.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
sin(
    const complex<Type>& _z
)
{
    return re_std::is_constant_evaluated()
        ? internal::constant_complex<Type>(
              internal::complex_kernel::sin<internal::constant_real>(
                  internal::long_parts_of(_z)),
              internal::is_finite_complex(_z))
        : internal::complex_of(
              internal::complex_kernel::sin<internal::library_real>(
                  internal::parts_of(_z)));
}

/**
 * @brief Returns the cosine.
 *
 * @param[in] _z  the number.
 * @return the cosine of _z.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
cos(
    const complex<Type>& _z
)
{
    return re_std::is_constant_evaluated()
        ? internal::constant_complex<Type>(
              internal::complex_kernel::cos<internal::constant_real>(
                  internal::long_parts_of(_z)),
              internal::is_finite_complex(_z))
        : internal::complex_of(
              internal::complex_kernel::cos<internal::library_real>(
                  internal::parts_of(_z)));
}

/**
 * @brief Returns the tangent.
 *
 * @param[in] _z  the number.
 * @return the tangent of _z.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
tan(
    const complex<Type>& _z
)
{
    return re_std::is_constant_evaluated()
        ? internal::constant_complex<Type>(
              internal::complex_kernel::tan<internal::constant_real>(
                  internal::long_parts_of(_z)),
              internal::is_finite_complex(_z))
        : internal::complex_of(
              internal::complex_kernel::tan<internal::library_real>(
                  internal::parts_of(_z)));
}


//==============================================================================
// 2.  THEIR INVERSES
//==============================================================================

/**
 * @brief Returns the arc sine.
 *
 * @param[in] _z  the number.
 * @return the arc sine, its real part in [-pi/2, pi/2].
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
asin(
    const complex<Type>& _z
)
{
    return re_std::is_constant_evaluated()
        ? internal::constant_complex<Type>(
              internal::complex_kernel::asin<internal::constant_real>(
                  internal::long_parts_of(_z)),
              internal::is_finite_complex(_z))
        : internal::complex_of(
              internal::complex_kernel::asin<internal::library_real>(
                  internal::parts_of(_z)));
}

/**
 * @brief Returns the arc cosine.
 *
 * @param[in] _z  the number.
 * @return the arc cosine, its real part in [0, pi].
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
acos(
    const complex<Type>& _z
)
{
    return re_std::is_constant_evaluated()
        ? internal::constant_complex<Type>(
              internal::complex_kernel::acos<internal::constant_real>(
                  internal::long_parts_of(_z)),
              internal::is_finite_complex(_z))
        : internal::complex_of(
              internal::complex_kernel::acos<internal::library_real>(
                  internal::parts_of(_z)));
}

/**
 * @brief Returns the arc tangent.
 *
 * @param[in] _z  the number.
 * @return the arc tangent, its real part in [-pi/2, pi/2].
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
atan(
    const complex<Type>& _z
)
{
    return re_std::is_constant_evaluated()
        ? internal::constant_complex<Type>(
              internal::complex_kernel::atan<internal::constant_real>(
                  internal::long_parts_of(_z)),
              internal::is_finite_complex(_z))
        : internal::complex_of(
              internal::complex_kernel::atan<internal::library_real>(
                  internal::parts_of(_z)));
}

}  // re_std


#endif  // RE_STD_COMPLEX_TRIGONOMETRIC_HPP
