/*******************************************************************************
* re_std [bit]                                                     bit_floor.hpp
*
* bit_floor header:
*   The largest power of two not greater than the value; 0 for a zero
* operand.
*
*     bit_floor(0u) -> 0    bit_floor(5u) -> 4    bit_floor(8u) -> 8
*
*   Unlike bit_ceil this can never overflow: the answer is always <= the
* input, so it is representable whenever the input is.
*
*   PORTABILITY:
*   C++20 in std, back-ported to C++11 and constexpr from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::bit_floor, part of re_std's <bit>; it needs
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
* path:      /include/re_std/cpp/bit/bit_floor.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BIT_FLOOR
    ---------
*/

#ifndef RE_STD_BIT_FLOOR_HPP
#define RE_STD_BIT_FLOOR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./bit_internal.hpp"  // bit_enable, bit_width_rec


namespace re_std
{


//==============================================================================
// 1.  BIT_FLOOR
//==============================================================================

/**
 * @brief Returns the greatest power of two not greater than _v.
 *
 * @note    Cannot overflow: the result never exceeds the operand.
 *
 * @param[in] _v  the unsigned value to round down.
 * @return the greatest power of two <= _v; 0 when _v is 0.
 */
template<typename T>
RE_STD_CONSTEXPR
typename internal::bit_enable<T>::type
bit_floor(
    T _v
) RE_STD_NOEXCEPT
{
    return (_v == 0)
        ? static_cast<T>(0)
        : static_cast<T>( static_cast<T>(1)
              << (internal::bit_width_rec<T>(_v) - 1) );
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_BIT_FLOOR_HPP
