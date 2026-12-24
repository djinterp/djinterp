/*******************************************************************************
* djinterp [re_std]                                              exponential.hpp
*
* The exponential and the logarithms:
*   exp(z), log(z) and log10(z). A logarithm's imaginary part is the angle, from
* -pi to pi, so log is cut along the negative real axis.
*
*   NEAR |z| = 1 the logarithm's real part is taken from |z| squared less 1,
* summed exactly, so it keeps its digits where the logarithm of a rounded
* modulus would lose them.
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
*   Include this header for re_std::exp, log and log10, part of re_std's
* <complex>.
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
* path:      /inc/re_std/cpp/complex/exponential.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE DECIMAL LOGARITHM
    ---------------------
2.  THE FUNCTIONS
    -------------
*/

#ifndef RE_STD_COMPLEX_EXPONENTIAL_HPP
#define RE_STD_COMPLEX_EXPONENTIAL_HPP 1

// re_std
#include "../../config.hpp"                          // RE_STD_* configuration
#include "./complex.hpp"                             // complex
#include "./complex_internal.hpp"                    // parts_of, complex_of,
                                                     // constant_complex
#include "./real_functions.hpp"                      // library_real,
                                                     // constant_real
#include "./kernel_exponential.hpp"                  // complex_kernel::exp, log
#include "./kernel_constant.hpp"                     // complex_kernel::log10
#include "../type_traits/is_constant_evaluated.hpp"  // is_constant_evaluated


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  THE DECIMAL LOGARITHM
//==============================================================================

    /**
     * @brief Finds the decimal logarithm at run time.
     *
     * @param[in] _z  the number.
     * @return the natural logarithm over that of 10, as std defines it.
     */
    template<typename Float>
    complex_kernel::complex_parts<Float>
    library_log10(
        complex_kernel::complex_parts<Float> _z
    )
    {
        return complex_kernel::mul_real<Float>(
            complex_kernel::log<library_real>(_z),
            static_cast<Float>(0.434294481903251827651128918916605082L));
    }

}  // internal


//==============================================================================
// 2.  THE FUNCTIONS
//==============================================================================

/**
 * @brief Returns the exponential.
 *
 * @param[in] _z  the number.
 * @return e to the _z.
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
exp(
    const complex<Type>& _z
)
{
    return re_std::is_constant_evaluated()
        ? internal::constant_complex<Type>(
              internal::complex_kernel::exp<internal::constant_real>(
                  internal::long_parts_of(_z)),
              internal::is_finite_complex(_z))
        : internal::complex_of(
              internal::complex_kernel::exp<internal::library_real>(
                  internal::parts_of(_z)));
}

/**
 * @brief Returns the natural logarithm.
 *
 * @param[in] _z  the number.
 * @return the logarithm whose imaginary part is in [-pi, pi].
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
log(
    const complex<Type>& _z
)
{
    return re_std::is_constant_evaluated()
        ? internal::constant_complex<Type>(
              internal::complex_kernel::log<internal::constant_real>(
                  internal::long_parts_of(_z)),
              internal::is_finite_complex(_z))
        : internal::complex_of(
              internal::complex_kernel::log<internal::library_real>(
                  internal::parts_of(_z)));
}

/**
 * @brief Returns the decimal logarithm.
 *
 * @param[in] _z  the number.
 * @return log(_z) / log(10).
 */
template<typename Type>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
complex<Type>
log10(
    const complex<Type>& _z
)
{
    return re_std::is_constant_evaluated()
        ? internal::constant_complex<Type>(
              internal::complex_kernel::log10(
                  internal::long_parts_of(_z)),
              internal::is_finite_complex(_z))
        : internal::complex_of(
              internal::library_log10(
                  internal::parts_of(_z)));
}

}  // re_std


#endif  // RE_STD_COMPLEX_EXPONENTIAL_HPP
