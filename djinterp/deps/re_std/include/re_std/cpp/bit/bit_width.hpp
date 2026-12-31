/*******************************************************************************
* re_std [bit]                                                     bit_width.hpp
*
* bit_width header:
*   The number of bits needed to represent the value: 0 for zero,
* otherwise one more than the index of the highest set bit.
*
*     bit_width(0u) -> 0    bit_width(1u) -> 1    bit_width(255u) -> 8
*
*   This is the primitive the rest of the module leans on - countl_zero
* is N minus this, bit_floor is one shift from it, and bit_ceil is one
* shift from it applied to v-1.
*
*   Constrained to the unsigned integer types; see bit_internal.hpp for
* why that is spelled out rather than derived from is_unsigned.
*
*   PORTABILITY:
*   std added it in C++20 as constexpr; re_std back-ports to C++11 and
* is constexpr from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::bit_width, part of re_std's <bit>; it needs
* C++11 or later.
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
* path:      /include/re_std/cpp/bit/bit_width.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BIT_WIDTH
    ---------
*/

#ifndef RE_STD_BIT_WIDTH_HPP
#define RE_STD_BIT_WIDTH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./bit_internal.hpp"  // bit_enable, bit_width_rec


namespace re_std
{


//==============================================================================
// 1.  BIT_WIDTH
//==============================================================================

/**
 * @brief Returns the number of bits needed to represent _v.
 *
 * @param[in] _v  the unsigned value.
 * @return one more than the position of the highest set bit; 0 when _v is 0.
 */
template<typename T>
RE_STD_CONSTEXPR
typename internal::bit_enable<T, int>::type
bit_width(
    T _v
) RE_STD_NOEXCEPT
{
    return internal::bit_width_rec<T>(_v);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_BIT_WIDTH_HPP
