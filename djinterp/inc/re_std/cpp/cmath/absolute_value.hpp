/*******************************************************************************
* djinterp [re_std]                                           absolute_value.hpp
*
* the absolute value, abs and fabs:
*   abs IS std's, AS IT IS IN <cstdlib>. Its overloads for integers and for
* floating-point types are one set, and which of them a call sees must not
* depend on which header came first: with the integer ones alone, abs(-3.5) is
* 3. This header includes <cmath>, which declares the floating-point overloads,
* so abs(-3.5) is 3.5 here whatever else is included.
*
*   fabs IS re_std's OWN, for constexpr: std has that from C++23 and re_std from
* C++11. abs is constexpr where the library's is: GCC's library from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::abs over the floating-point types, and
* re_std::fabs, part of re_std's <cmath>.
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
* path:      /inc/re_std/cpp/cmath/absolute_value.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FABS
    ----
2.  ABS AND THE C SPELLINGS
    -----------------------
*/

#ifndef RE_STD_CMATH_ABSOLUTE_VALUE_HPP
#define RE_STD_CMATH_ABSOLUTE_VALUE_HPP 1

// re_std
#include "../../config.hpp"     // RE_STD_* configuration
#include "./cmath_internal.hpp"  // promoted, libm, constant_signbit

// std
#include <cmath>  // abs, fabsf, fabsl


namespace re_std
{


//==============================================================================
// 1.  FABS
//==============================================================================

namespace internal
{

    /**
     * @brief Clears the sign of a value.
     *
     * @param[in] _value  the value.
     * @return the value's magnitude; a zero or a NaN comes back with its sign
     *         clear.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    Float
    constant_fabs(
        Float _value
    ) RE_STD_NOEXCEPT
    {
        return internal::constant_signbit(_value) ? -_value : _value;
    }

}  // internal

/**
 * @brief Returns the magnitude of a value.
 *
 * @param[in] _value  the value.
 * @return _value with its sign clear, as a floating-point type: a double for an
 *         integer.
 */
template<typename Number>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::promoted<Number>::type
fabs(
    Number _value
) RE_STD_NOEXCEPT
{
    typedef typename internal::promoted<Number>::type float_type;

    return re_std::is_constant_evaluated()
        ? internal::constant_fabs(static_cast<float_type>(_value))
        : internal::libm::fabs(static_cast<float_type>(_value));
}


//==============================================================================
// 2.  ABS AND THE C SPELLINGS
//==============================================================================

    // abs
    //   function: the magnitude of a floating-point value, in its own type.
    using ::std::abs;

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // fabsf / fabsl
    //   function: the C spellings, float's with an f and long double's with an
    // l. They are <math.h>'s own, declared by it from C++11.
    using ::fabsf;
    using ::fabsl;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_CMATH_ABSOLUTE_VALUE_HPP
