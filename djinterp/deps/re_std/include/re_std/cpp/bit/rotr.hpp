/*******************************************************************************
* re_std [bit]                                                          rotr.hpp
*
* rotr header:
*   Rotates the bits of the value right by _s positions. Bits shifted
* off one end reappear at the other.
*
*   THE SHIFT COUNT IS AN int, AND MAY BE ANYTHING:
*   It is not reduced by the caller and it is not required to be
* positive. The standard defines the whole range:
*
*     r == 0   ->  the value unchanged
*     r  > 0   ->  rotate right by r
*     r  < 0   ->  rotl(v, -r)
*
*   where r is s % N. Reducing first is not an optimisation - a
* raw shift by N or more is undefined behaviour, so a count of
* exactly N would be UB without it, and the r == 0 case must then be
* split out because it would otherwise shift by N in the other
* direction.
*
*   EVERY SUB-EXPRESSION IS CAST BACK TO T:
*   For a type narrower than int, both operands promote before the
* shift, so the bits rotated off the top survive in the promoted
* value instead of wrapping. Casting each half back to T truncates
* them away before the OR. Without those casts rotl(uint8_t(0x80), 1)
* gives 0x101, not 0x01.
*
*   PORTABILITY:
*   C++20 in std, back-ported to C++11 and constexpr from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::rotr, part of re_std's <bit>; it needs C++11
* or later.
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
* path:      /include/re_std/cpp/bit/rotr.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ROTR
    ----
*/

#ifndef RE_STD_BIT_ROTR_HPP
#define RE_STD_BIT_ROTR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./bit_internal.hpp"  // bit_enable, bit_digits


namespace re_std
{


//==============================================================================
// 1.  ROTR
//==============================================================================

namespace internal
{

    /**
     * @brief Rotates _v right by a count already reduced modulo its width.
     *
     * @note    Split out because a C++11 constexpr function may hold only one
     *          return statement; binding the width to a local would push it to
     *          C++14 for no benefit.
     *
     * @param[in] _v      the unsigned value.
     * @param[in] _r      the rotation, in (-_width, _width); negative rotates
     *                    left.
     * @param[in] _width  the width of T in bits.
     * @return _v rotated right by _r bits.
     */
    template<typename T>
    RE_STD_CONSTEXPR
    T
    rotr_reduced(
        T   _v,
        int _r,
        int _width
    )
    {
        return (_r == 0)
            ? _v
            : ( (_r > 0)
                ? static_cast<T>( static_cast<T>(_v >> _r)
                                 | static_cast<T>(_v << (_width - _r)) )
                : static_cast<T>( static_cast<T>(_v << -_r)
                                 | static_cast<T>(_v >> (_width + _r)) ) );
    }

}  // internal

/**
 * @brief Rotates the bits of _v right by _s.
 *
 * @note    The count is reduced modulo the width first: a raw shift by the
 *          width or more is undefined, so this is correctness, not economy.
 *
 * @param[in] _v  the unsigned value.
 * @param[in] _s  the rotation; negative rotates left.
 * @return _v rotated right by _s bits.
 */
template<typename T>
RE_STD_CONSTEXPR
typename internal::bit_enable<T>::type
rotr(
    T   _v,
    int _s
) RE_STD_NOEXCEPT
{
    return internal::rotr_reduced<T>(_v,
                                     _s % internal::bit_digits<T>::value,
                                     internal::bit_digits<T>::value);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_BIT_ROTR_HPP
