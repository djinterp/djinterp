/*******************************************************************************
* re_std [bit]                                                      byteswap.hpp
*
* byteswap header:
*   Reverses the order of the bytes in the object representation.
*
*     byteswap(uint32_t(0x11223344)) -> 0x44332211
*     byteswap(uint8_t(0x12))        -> 0x12   (nothing to reverse)
*
*   WIDER CONSTRAINT THAN THE REST OF THIS MODULE:
*   byteswap accepts any INTEGRAL type, not just the unsigned integer
* types - signed types and the character types included. It is the one
* function here that does not use bit_enable.
*
*   The work is done on the corresponding unsigned type and cast back.
* Shifting a signed value would be implementation-defined for negatives
* before C++20, and the round trip through make_unsigned is exact.
*
*   A byte is CHAR_BIT bits, taken from numeric_limits rather than
* assumed to be 8, so the loop is correct on a platform where it is not.
*
*   PORTABILITY:
*   std added byteswap in C++23; re_std back-ports it to C++11 and is
* constexpr from C++11, where std is constexpr from C++23.
*
* HOW TO USE
* ----------
*   Include this header for re_std::byteswap and re_std::U, part of re_std's
* <bit>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/bit/byteswap.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL
    --------
2.  BYTESWAP
    --------
*/

#ifndef RE_STD_BIT_BYTESWAP_HPP
#define RE_STD_BIT_BYTESWAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./bit_internal.hpp"                // bit_internal
#include "../type_traits/is_integral.hpp"    // is_integral
#include "../type_traits/make_unsigned.hpp"  // make_unsigned
#include "../type_traits/enable_if.hpp"      // enable_if
#include "../type_traits/remove_cv.hpp"      // remove_cv


namespace re_std
{


//==============================================================================
// 1.  INTERNAL
//==============================================================================

namespace internal
{

    // bit_byte_bits
    //   constant: a byte is CHAR_BIT bits, taken from numeric_limits
    // rather than assumed to be 8, so the walk is correct on a platform
    // where it is not.
    const int bit_byte_bits = numeric_limits<unsigned char>::digits;

    // bit_byte_mask
    //   trait: the low byte of a U, all ones: CHAR_BIT one bits.
    template<typename U>
    struct bit_byte_mask
    {
        static const U value =
            static_cast<U>( (static_cast<U>(1) << bit_byte_bits)
                             - static_cast<U>(1) );
    };

    /**
     * @brief Moves the low _n bytes of _v onto _acc in reverse order.
     *
     * @note    Each step pulls the low byte off _v and pushes it onto _acc, so
     *          the first byte out becomes the most significant byte in.
     *          Recursive rather than looped, to stay constexpr at C++11.
     *
     * @param[in] _v    the bytes still to move, low byte first.
     * @param[in] _acc  the bytes moved so far.
     * @param[in] _n    the number of bytes still to move.
     * @return _acc with the low _n bytes of _v appended in reverse order.
     */
    template<typename U>
    RE_STD_CONSTEXPR
    U
    byteswap_rec(
        U   _v,
        U   _acc,
        int _n
    )
    {
        return (_n == 0)
            ? _acc
            : byteswap_rec<U>(
                  static_cast<U>(_v >> bit_byte_bits),
                  static_cast<U>( static_cast<U>(_acc << bit_byte_bits)
                                 | static_cast<U>(_v & bit_byte_mask<U>::value) ),
                  _n - 1);
    }

}  // internal


//==============================================================================
// 2.  BYTESWAP
//==============================================================================

/**
 * @brief Reverses the bytes of an integral value.
 *
 * @note    Accepts signed and character types too, unlike the rest of this
 *          module.
 *
 * @param[in] _v  the integral value.
 * @return _v with its bytes in reverse order.
 */
template<typename T>
RE_STD_CONSTEXPR
typename enable_if<
is_integral<typename remove_cv<T>::type>::value, T >::type
byteswap(
    T _v
) RE_STD_NOEXCEPT
{
    typedef typename make_unsigned<typename remove_cv<T>::type>::type U;

    return static_cast<T>(
        internal::byteswap_rec<U>(static_cast<U>(_v),
                                   static_cast<U>(0),
                                   static_cast<int>(sizeof(T))));
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_BIT_BYTESWAP_HPP
