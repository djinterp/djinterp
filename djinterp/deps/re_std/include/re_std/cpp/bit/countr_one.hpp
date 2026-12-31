/*******************************************************************************
* re_std [bit]                                                    countr_one.hpp
*
* countr_one header:
*   Number of consecutive 1 bits starting from the least significant.
*
*   countr_zero of the complement, with the same narrow-type cast as
* countl_one - see that header.
*
*   PORTABILITY:
*   C++20 in std, back-ported to C++11 and constexpr from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::countr_one, part of re_std's <bit>; it needs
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
* path:      /include/re_std/cpp/bit/countr_one.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  COUNTR_ONE
    ----------
*/

#ifndef RE_STD_BIT_COUNTR_ONE_HPP
#define RE_STD_BIT_COUNTR_ONE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./bit_internal.hpp"  // bit_enable
#include "./countr_zero.hpp"   // countr_zero


namespace re_std
{


//==============================================================================
// 1.  COUNTR_ONE
//==============================================================================

/**
 * @brief Counts the consecutive one bits from the least significant bit of _v.
 *
 * @param[in] _v  the unsigned value.
 * @return the number of trailing one bits; the width of T when every bit is
 *         set.
 */
template<typename T>
RE_STD_CONSTEXPR
typename internal::bit_enable<T, int>::type
countr_one(
    T _v
) RE_STD_NOEXCEPT
{
    return re_std::countr_zero(static_cast<T>(~_v));
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_BIT_COUNTR_ONE_HPP
