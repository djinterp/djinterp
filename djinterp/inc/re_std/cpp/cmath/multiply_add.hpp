/*******************************************************************************
* djinterp [re_std]                                             multiply_add.hpp
*
* fma, multiplication and addition with one rounding:
*   fma(x, y, z) IS x * y + z ROUNDED ONCE, as if the product were held in full.
* The machine's instruction where it has one, and the C library's emulation,
* many times slower, where it does not; FP_FAST_FMA is defined where the first
* is meant.
*
*   std's OWN from C++11, and at C++98 the compiler's builtin.
*
*   constexpr WHERE THE COMPILER FOLDS IT. std asks that from C++23. GCC does
* from C++11; Clang 18 does not, and re_std has no exact fallback for it.
*
* HOW TO USE
* ----------
*   Include this header for re_std::fma, part of re_std's <cmath>.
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
* path:      /inc/re_std/cpp/cmath/multiply_add.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_CMATH_MULTIPLY_ADD_HPP
#define RE_STD_CMATH_MULTIPLY_ADD_HPP 1

// re_std
#include "../../config.hpp"     // RE_STD_* configuration
#include "./cmath_internal.hpp"  // promoted, libm

// std
#include <cmath>  // fma, fmaf, fmal


namespace re_std
{

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // fma / fmaf / fmal
    //   function: _x * _y + _z, rounded once; std's own, and the C spellings.
    using ::std::fma;
    using ::fmaf;
    using ::fmal;

#elif RE_STD_HAS_C99_MATH

/**
 * @brief Multiplies and adds, rounding once.
 *
 * @param[in] _x  the first factor.
 * @param[in] _y  the second factor.
 * @param[in] _z  what to add.
 * @return _x * _y + _z, rounded once.
 */
template<typename First,
         typename Second,
         typename Third>
RE_STD_NODISCARD
typename internal::promoted<First, Second, Third>::type
fma(
    First  _x,
    Second _y,
    Third  _z
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<First, Second, Third>::type float_type;

    return internal::libm::fma(static_cast<float_type>(_x),
                               static_cast<float_type>(_y),
                               static_cast<float_type>(_z));
}

#endif

}  // re_std


#endif  // RE_STD_CMATH_MULTIPLY_ADD_HPP
