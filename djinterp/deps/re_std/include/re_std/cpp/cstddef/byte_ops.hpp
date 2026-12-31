/*******************************************************************************
* re_std [cstddef]                                                  byte_ops.hpp
*
* the byte bit operations:
*   The eleven operators [cstddef.syn] gives byte - <<, >>, |, &, ^, ~ and
* their five compound-assignment forms. There is deliberately no +, -, *,
* /, no comparison beyond the implicit enum ones, and no stream inserter:
* byte is storage, not a number.
*
*   THE PROMOTION TRAP IS THE WHOLE IMPLEMENTATION:
*   `static_cast<unsigned char>(b) << shift` does NOT produce an
* 8-bit result. The operand promotes to int first, so bits shifted past
* position 7 survive in the promoted value, and casting the result
* straight back to byte would be an out-of-range enum conversion. Every
* expression below therefore lands in unsigned char explicitly before it
* becomes a byte again. This is the same trap recorded as hard-won rule 6
* (rotl(uint8_t(0x80), 1) yielding 0x101), reached from the other
* direction.
*
*   WHY THE COMPOUND FORMS ARE RE_STD_CONSTEXPR_CPP14:
*   They mutate their reference parameter, and mutation inside a constexpr
* function needs the relaxed C++14 rules. On C++11 they remain ordinary
* inline functions - usable, just not in a constant expression - rather
* than being omitted. The explicit `inline` matters on that tier: with
* RE_STD_CONSTEXPR_CPP14 expanding to nothing, constexpr is no longer there to
* imply it, and a header-defined non-template function without it is an
* ODR violation the moment two translation units include this file.
*
*   C++11 FLOOR: follows byte.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <cstddef> at once: it
* includes each header of its folder, cstddef/.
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
* path:      /include/re_std/cpp/cstddef/byte_ops.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SHIFTS
    ------
2.  BITWISE
    -------
*/

#ifndef RE_STD_CSTDDEF_BYTE_OPS_HPP
#define RE_STD_CSTDDEF_BYTE_OPS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./byte.hpp"                      // byte
#include "./to_integer.hpp"                // to_integer
#include "../type_traits/enable_if.hpp"    // enable_if
#include "../type_traits/is_integral.hpp"  // is_integral


namespace re_std
{


//==============================================================================
// 1.  SHIFTS
//==============================================================================

    /**
     * @brief Shifts the bits of _b left by _shift, truncated to 8 bits.
     *
     * @param[in] _b      the byte.
     * @param[in] _shift  the number of bit positions.
     * @pre    _shift is less than the width of unsigned int.
     * @return the shifted byte.
     */
    template<typename IntType>
    RE_STD_CONSTEXPR
    typename enable_if<is_integral<IntType>::value, byte>::type
    operator<<(
        byte    _b,
        IntType _shift
    ) RE_STD_NOEXCEPT
    {
        return static_cast<byte>(static_cast<unsigned char>(
            static_cast<unsigned int>(_b) << _shift));
    }

    /**
     * @brief Shifts the bits of _b right by _shift, truncated to 8 bits.
     *
     * @note    The cast to unsigned int keeps the shift logical: byte's
     *          underlying type is unsigned, so no sign bit can be replicated
     *          in.
     *
     * @param[in] _b      the byte.
     * @param[in] _shift  the number of bit positions.
     * @pre    _shift is less than the width of unsigned int.
     * @return the shifted byte.
     */
    template<typename IntType>
    RE_STD_CONSTEXPR
    typename enable_if<is_integral<IntType>::value, byte>::type
    operator>>(
        byte    _b,
        IntType _shift
    ) RE_STD_NOEXCEPT
    {
        return static_cast<byte>(static_cast<unsigned char>(
            static_cast<unsigned int>(_b) >> _shift));
    }

    /**
     * @brief Shifts the bits of _b left by _shift in place.
     *
     * @param[in,out] _b      the byte, which receives the result.
     * @param[in]     _shift  the number of bit positions.
     * @return _b, shifted.
     */
    template<typename IntType>
    RE_STD_CONSTEXPR_CPP14 inline
    typename enable_if<is_integral<IntType>::value, byte&>::type
    operator<<=(
        byte&   _b,
        IntType _shift
    ) RE_STD_NOEXCEPT
    {
        return _b = _b << _shift;
    }

    /**
     * @brief Shifts the bits of _b right by _shift in place.
     *
     * @param[in,out] _b      the byte, which receives the result.
     * @param[in]     _shift  the number of bit positions.
     * @return _b, shifted.
     */
    template<typename IntType>
    RE_STD_CONSTEXPR_CPP14 inline
    typename enable_if<is_integral<IntType>::value, byte&>::type
    operator>>=(
        byte&   _b,
        IntType _shift
    ) RE_STD_NOEXCEPT
    {
        return _b = _b >> _shift;
    }


//==============================================================================
// 2.  BITWISE
//==============================================================================

    /**
     * @brief Combines _l and _r with bitwise or.
     *
     * @param[in] _l  the left byte.
     * @param[in] _r  the right byte.
     * @return the byte whose bits are _l | _r.
     */
    RE_STD_CONSTEXPR_INLINE
    byte
    operator|(
        byte _l,
        byte _r
    ) RE_STD_NOEXCEPT
    {
        return static_cast<byte>(static_cast<unsigned char>(
            static_cast<unsigned int>(_l) | static_cast<unsigned int>(_r)));
    }

    /**
     * @brief Combines _l and _r with bitwise and.
     *
     * @param[in] _l  the left byte.
     * @param[in] _r  the right byte.
     * @return the byte whose bits are _l & _r.
     */
    RE_STD_CONSTEXPR_INLINE
    byte
    operator&(
        byte _l,
        byte _r
    ) RE_STD_NOEXCEPT
    {
        return static_cast<byte>(static_cast<unsigned char>(
            static_cast<unsigned int>(_l) & static_cast<unsigned int>(_r)));
    }

    /**
     * @brief Combines _l and _r with bitwise exclusive or.
     *
     * @param[in] _l  the left byte.
     * @param[in] _r  the right byte.
     * @return the byte whose bits are _l ^ _r.
     */
    RE_STD_CONSTEXPR_INLINE
    byte
    operator^(
        byte _l,
        byte _r
    ) RE_STD_NOEXCEPT
    {
        return static_cast<byte>(static_cast<unsigned char>(
            static_cast<unsigned int>(_l) ^ static_cast<unsigned int>(_r)));
    }

    /**
     * @brief Complements the bits of _b.
     *
     * @note    The mask to unsigned char is what discards the high bits ~
     *          produces above bit 7 after promotion.
     *
     * @param[in] _b  the byte.
     * @return the byte with every bit of _b inverted.
     */
    RE_STD_CONSTEXPR_INLINE
    byte
    operator~(
        byte _b
    ) RE_STD_NOEXCEPT
    {
        return static_cast<byte>(static_cast<unsigned char>(
            ~static_cast<unsigned int>(_b)));
    }

    /**
     * @brief Combines _l with _r by bitwise or, in place.
     *
     * @param[in,out] _l  the left byte, which receives the result.
     * @param[in]     _r  the right byte.
     * @return _l, now _l | _r.
     */
    RE_STD_CONSTEXPR_CPP14 inline
    byte&
    operator|=(
        byte& _l,
        byte  _r
    ) RE_STD_NOEXCEPT
    {
        return _l = _l | _r;
    }

    /**
     * @brief Combines _l with _r by bitwise and, in place.
     *
     * @param[in,out] _l  the left byte, which receives the result.
     * @param[in]     _r  the right byte.
     * @return _l, now _l & _r.
     */
    RE_STD_CONSTEXPR_CPP14 inline
    byte&
    operator&=(
        byte& _l,
        byte  _r
    ) RE_STD_NOEXCEPT
    {
        return _l = _l & _r;
    }

    /**
     * @brief Combines _l with _r by bitwise exclusive or, in place.
     *
     * @param[in,out] _l  the left byte, which receives the result.
     * @param[in]     _r  the right byte.
     * @return _l, now _l ^ _r.
     */
    RE_STD_CONSTEXPR_CPP14 inline
    byte&
    operator^=(
        byte& _l,
        byte  _r
    ) RE_STD_NOEXCEPT
    {
        return _l = _l ^ _r;
    }

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CSTDDEF_BYTE_OPS_HPP
