/*******************************************************************************
* re_std [bit]                                                      bit_ceil.hpp
*
* bit_ceil header:
*   The smallest power of two not less than the value. bit_ceil(0) and
* bit_ceil(1) are both 1.
*
*     bit_ceil(0u) -> 1    bit_ceil(5u) -> 8    bit_ceil(8u) -> 8
*
*   THIS ONE CAN OVERFLOW, AND THE STANDARD SAYS SO:
*   When the answer is not representable in T the behaviour is
* undefined - and, per [bit.pow.two], the call is then not a constant
* expression, so a compile-time use is diagnosed while a run-time use
* is not. bit_ceil(uint8_t(200)) would need 256. No check is added here
* beyond what the standard mandates: a silent clamp would be worse than
* the specified UB, because it would return a wrong answer instead of
* failing.
*
*   The computation is 1 << bit_width(v - 1) rather than a doubling
* loop, so it is a single shift at every width.
*
*   PORTABILITY:
*   C++20 in std, back-ported to C++11 and constexpr from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::bit_ceil, part of re_std's <bit>; it needs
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
* path:      /include/re_std/cpp/bit/bit_ceil.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BIT_CEIL
    --------
*/

#ifndef RE_STD_BIT_CEIL_HPP
#define RE_STD_BIT_CEIL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./bit_internal.hpp"  // bit_enable, bit_width_rec


namespace re_std
{


//==============================================================================
// 1.  BIT_CEIL
//==============================================================================

/**
 * @brief Returns the least power of two not less than _v.
 *
 * @param[in] _v  the unsigned value to round up.
 * @pre    the result is representable in T; it is undefined otherwise - see the
 *         header note.
 * @return the least power of two >= _v; 1 when _v is 0 or 1.
 */
template<typename T>
RE_STD_CONSTEXPR
typename internal::bit_enable<T>::type
bit_ceil(
    T _v
) RE_STD_NOEXCEPT
{
    return (_v <= 1)
        ? static_cast<T>(1)
        : static_cast<T>( static_cast<T>(1)
              << internal::bit_width_rec<T>(static_cast<T>(_v - 1)) );
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_BIT_CEIL_HPP
