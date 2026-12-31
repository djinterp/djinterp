/*******************************************************************************
* re_std [bit]                                                      popcount.hpp
*
* popcount header:
*   Number of 1 bits in the value.
*
*     popcount(uint8_t(0))    -> 0
*     popcount(uint8_t(0xFF)) -> 8
*
*   PORTABILITY:
*   C++20 in std, back-ported to C++11 and constexpr from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::popcount, part of re_std's <bit>; it needs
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
* path:      /include/re_std/cpp/bit/popcount.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  POPCOUNT
    --------
*/

#ifndef RE_STD_BIT_POPCOUNT_HPP
#define RE_STD_BIT_POPCOUNT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./bit_internal.hpp"  // bit_enable, bit_popcount_rec


namespace re_std
{


//==============================================================================
// 1.  POPCOUNT
//==============================================================================

/**
 * @brief Counts the set bits of _v.
 *
 * @param[in] _v  the unsigned value.
 * @return the number of one bits in _v.
 */
template<typename T>
RE_STD_CONSTEXPR
typename internal::bit_enable<T, int>::type
popcount(
    T _v
) RE_STD_NOEXCEPT
{
    return internal::bit_popcount_rec<T>(_v,
                                         0);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_BIT_POPCOUNT_HPP
