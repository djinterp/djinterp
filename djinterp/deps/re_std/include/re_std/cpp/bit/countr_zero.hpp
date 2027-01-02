/*******************************************************************************
* re_std [bit]                                                   countr_zero.hpp
*
* countr_zero header:
*   Number of consecutive 0 bits starting from the least significant.
* countr_zero(T(0)) is N.
*
*     countr_zero(uint8_t(1))    -> 0
*     countr_zero(uint8_t(8))    -> 3
*     countr_zero(uint8_t(0))    -> 8
*
*   The zero case is tested before the walk rather than inside it: the
* recursive helper terminates on finding a set bit, so a zero operand
* would never terminate. Same hazard as __builtin_ctz, which is also
* undefined at zero, handled here rather than inherited.
*
*   PORTABILITY:
*   C++20 in std, back-ported to C++11 and constexpr from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::countr_zero, part of re_std's <bit>; it
* needs C++11 or later.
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
* path:      /include/re_std/cpp/bit/countr_zero.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  COUNTR_ZERO
    -----------
*/

#ifndef RE_STD_BIT_COUNTR_ZERO_HPP
#define RE_STD_BIT_COUNTR_ZERO_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./bit_internal.hpp"  // bit_enable, bit_digits, bit_ctz_rec


namespace re_std
{


//==============================================================================
// 1.  COUNTR_ZERO
//==============================================================================

/**
 * @brief Counts the consecutive zero bits from the least significant bit of _v.
 *
 * @note    A zero operand is checked here, because the helper cannot terminate
 *          on it.
 *
 * @param[in] _v  the unsigned value.
 * @return the number of trailing zero bits; the width of T when _v is 0.
 */
template<typename T>
RE_STD_CONSTEXPR
typename internal::bit_enable<T, int>::type
countr_zero(
    T _v
) RE_STD_NOEXCEPT
{
    return (_v == 0)
        ? internal::bit_digits<T>::value
        : internal::bit_ctz_rec<T>(_v, 0);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_BIT_COUNTR_ZERO_HPP
