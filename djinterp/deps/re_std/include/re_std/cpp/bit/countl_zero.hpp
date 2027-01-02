/*******************************************************************************
* re_std [bit]                                                   countl_zero.hpp
*
* countl_zero header:
*   Number of consecutive 0 bits starting from the most significant.
* countl_zero(T(0)) is N, the full width.
*
*     countl_zero(uint8_t(0))    -> 8
*     countl_zero(uint8_t(1))    -> 7
*     countl_zero(uint8_t(0x80)) -> 0
*
*   Computed as N - bit_width, which sidesteps the trap in the obvious
* intrinsic implementation: __builtin_clz is UNDEFINED for a zero
* argument, and zero is the case callers most often pass. Deriving it
* from bit_width has no such edge - bit_width(0) is 0, so the answer
* is N.
*
*   N is numeric_limits<T>::digits, so a narrow type gets its own width
* rather than the promoted one - countl_zero(uint8_t(1)) is 7, not 31.
*
*   PORTABILITY:
*   C++20 in std, back-ported to C++11 and constexpr from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::countl_zero, part of re_std's <bit>; it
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
* path:      /include/re_std/cpp/bit/countl_zero.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  COUNTL_ZERO
    -----------
*/

#ifndef RE_STD_BIT_COUNTL_ZERO_HPP
#define RE_STD_BIT_COUNTL_ZERO_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./bit_internal.hpp"  // bit_enable, bit_digits, bit_width_rec


namespace re_std
{


//==============================================================================
// 1.  COUNTL_ZERO
//==============================================================================

/**
 * @brief Counts the consecutive zero bits from the most significant bit of _v.
 *
 * @param[in] _v  the unsigned value.
 * @return the number of leading zero bits; the width of T when _v is 0.
 */
template<typename T>
RE_STD_CONSTEXPR
typename internal::bit_enable<T, int>::type
countl_zero(
    T _v
) RE_STD_NOEXCEPT
{
    return internal::bit_digits<T>::value - internal::bit_width_rec<T>(_v);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_BIT_COUNTL_ZERO_HPP
