/*******************************************************************************
* djinterp [re_std]                                                 byte_ops.hpp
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
* path:      /inc/re_std/cpp/cstddef/byte_ops.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.15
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

    // operator<<
    //   function: b shifted left by _shift bits, truncated to 8 bits.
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

    // operator>>
    //   function: b shifted right by _shift bits. The cast to unsigned int
    // keeps the shift logical - byte's underlying type is unsigned, so no
    // sign bit can be replicated in.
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

    // operator<<=
    //   function: shift-left in place. Returns the modified byte.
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

    // operator>>=
    //   function: shift-right in place. Returns the modified byte.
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

    // operator|
    //   function: bitwise or.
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

    // operator&
    //   function: bitwise and.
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

    // operator^
    //   function: bitwise exclusive or.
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

    // operator~
    //   function: bitwise complement. The mask to unsigned char is what
    // discards the promoted high bits ~ produced above bit 7.
    RE_STD_CONSTEXPR_INLINE
    byte
    operator~(
        byte _b
    ) RE_STD_NOEXCEPT
    {
        return static_cast<byte>(static_cast<unsigned char>(
            ~static_cast<unsigned int>(_b)));
    }

    // operator|=
    //   function: bitwise or in place.
    RE_STD_CONSTEXPR_CPP14 inline
    byte&
    operator|=(
        byte& _l,
        byte  _r
    ) RE_STD_NOEXCEPT
    {
        return _l = _l | _r;
    }

    // operator&=
    //   function: bitwise and in place.
    RE_STD_CONSTEXPR_CPP14 inline
    byte&
    operator&=(
        byte& _l,
        byte  _r
    ) RE_STD_NOEXCEPT
    {
        return _l = _l & _r;
    }

    // operator^=
    //   function: bitwise exclusive or in place.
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
