/*******************************************************************************
* re_std [bit]                                                has_single_bit.hpp
*
* has_single_bit header:
*   True iff exactly one bit is set - i.e. the value is an integral
* power of two. False for zero.
*
*   Uses the v & (v-1) identity rather than popcount(v) == 1: clearing
* the lowest set bit yields zero exactly when there was only one. It is
* a single operation instead of a width-long walk, and it is what makes
* this usable in a constant expression at C++11 without recursion.
*
*   PORTABILITY:
*   C++20 in std, back-ported to C++11 and constexpr from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::has_single_bit, part of re_std's <bit>; it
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
* path:      /include/re_std/cpp/bit/has_single_bit.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HAS_SINGLE_BIT
    --------------
*/

#ifndef RE_STD_BIT_HAS_SINGLE_BIT_HPP
#define RE_STD_BIT_HAS_SINGLE_BIT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./bit_internal.hpp"  // bit_enable


namespace re_std
{


//==============================================================================
// 1.  HAS_SINGLE_BIT
//==============================================================================

/**
 * @brief Tells whether _v is an integral power of two.
 *
 * @param[in] _v  the unsigned value.
 * @return true when exactly one bit of _v is set; false for 0.
 */
template<typename T>
RE_STD_CONSTEXPR
typename internal::bit_enable<T, bool>::type
has_single_bit(
    T _v
) RE_STD_NOEXCEPT
{
    // clearing the lowest set bit empties the value only when there was
    // exactly one set bit to clear
    return (_v != 0) && ( (_v & static_cast<T>(_v - 1)) == 0 );
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_BIT_HAS_SINGLE_BIT_HPP
