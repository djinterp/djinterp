/*******************************************************************************
* djinterp [binary]                                           encode_options.hpp
*
* The configurable face of the leaf encoder.
*   encode.hpp fixes one encoding (big-endian scalars, an 8-byte length prefix)
* - the sensible default. This header parameterises the two degrees of freedom
* the formal model leaves open (containers.tex, Serialization) and drives them
* from compile-time options. The first is byte order: the medium B* is a run of
* bits "grouped into bytes as convenient" - the grouping order is latitude, not
* law - and DSerialEndian selects big- or little-endian for every multi-byte
* scalar and length. The second is length encoding: unique decodability may
* rest "by fixed widths, by length prefixes ..., or by a self-delimiting
* (prefix-free) element code"; and "a bounded type admits a fixed-width count
* ... an unbounded one a variable length." DSerialLength selects the width of
* the leading size - a fixed 2/4/8-byte field, or a variable-length (LEB128)
* varint.
*   A third axis, DSerialFidelity, names the level L at which a round trip is
* faithful (containers.tex, "Fidelity"). It is carried and documented rather
* than driving a distinct byte layout here: a native-faithful encoding is a
* fortiori faithful at every coarser level (=_str => =_seq => =_bag => =_set),
* so declaring a coarser target is always sound; it merely forgoes the
* compaction an order-blind encoding could take. The knob is exposed so a
* caller may state the intended level, and so a later canonicalising encoder
* can honour it.
*   This header owns the serial parameter enums and the parameterised leaf
* encoder enc_tau<endian>. The recursion that lifts it to a container, the
* option vocabulary (option<> keys), and the fluent / procedural front ends live
* in container_options.hpp. The trait and dispatch machinery (the sink probe,
* the member surface, is_leaf_encodable) is reused verbatim from encode.hpp -
* only the byte-order and length logic is re-parameterised here. The baseline
* is C++11, as encode.hpp's; nothing here depends on option<> (that layer, and
* its C++17 requirement, is confined to container_options.hpp).
*
* HOW TO USE
* ----------
*   Include it, and name the byte order as a template argument:
* encode_leaf<DSerialEndian::little>(value) gives a DByteString, and
* encode_leaf_into<E>(sink, value) appends to any byte sink. A container's
* lengths, in the order and width chosen, come from container_options.hpp.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The byte order and the
* length width are chosen at compile time, as template arguments.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/binary/encode_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.06
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SERIAL PARAMETER ENUMS
    ----------------------
    1.  The axes
         1.  DSerialEndian
         2.  DSerialLength
         3.  DSerialFidelity
    2.  The defaults
         1.  default_endian
             default_length
             default_fidelity
2.  PARAMETERISED BYTE WRITERS
    --------------------------
    1.  internal::put_uint
    2.  internal::put_varint
    3.  internal::put_length
3.  THE PARAMETERISED LEAF ENCODER
    ------------------------------
    1.  encode_leaf_into
         1.  the member surface
         2.  bool
         3.  integral, non-bool
         4.  enum
         5.  floating, 4- or 8-byte
4.  CONVENIENCE
    -----------
    1.  encode_leaf
*/

#ifndef DJINTERP_BINARY_ENCODE_OPTIONS_HPP
#define DJINTERP_BINARY_ENCODE_OPTIONS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <cstring>      // std::memcpy
#include <type_traits>  // std::enable_if, std::is_integral, std::make_unsigned
// djinterp
#include "../djinterp.hpp"           // framework root
#include "../meta/type_utility.hpp"  // clean_t
#include "./encode.hpp"              // DByte, DByteString, the member surface
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // uint32_t, uint64_t


NS_DJINTERP


//==============================================================================
// 1.  SERIAL PARAMETER ENUMS
//==============================================================================

// 1.1    The axes
//------------------------------------------------------------------------------
// 1.1.1
// DSerialEndian
//   enum: byte order for multi-byte scalars and length fields. The medium's
// grouping of bits into bytes is "as convenient" (containers.tex,
// Serialization), so either order is a faithful realisation; the choice fixes
// portability, and both ends of a round trip must agree.
enum class DSerialEndian
{
    big,        // most-significant byte first (network order); the default
    little      // least-significant byte first (native x86/ARM order)
};

// 1.1.2
// DSerialLength
//   enum: how a container's leading size (its element count) is encoded. A
// bounded container admits a fixed-width count; an unbounded one a variable
// length (containers.tex, "What the encoding must carry"). The fixed widths
// each assert the count fits; varint is self-delimiting and unbounded.
enum class DSerialLength
{
    u16,        // fixed 2-byte count  (count < 2^16)
    u32,        // fixed 4-byte count  (count < 2^32)
    u64,        // fixed 8-byte count  (count < 2^64); the default
    varint      // LEB128 variable-length count (unbounded, self-delimiting)
};

// 1.1.3
// DSerialFidelity
//   enum: the level L at which the round trip is faithful (containers.tex,
// "Fidelity"). native keeps everything the container's own level
// distinguishes; the coarser levels name a weaker target (order-, then
// multiplicity-blind). Carried and documented; native-faithful subsumes all.
enum class DSerialFidelity
{
    native,     // the container's own level - lossless
    sequence,   // =_seq : element order, not the finer string level
    bag,        // =_bag : multiplicity, not order
    set         // =_set : membership only
};

// 1.2    The defaults
//------------------------------------------------------------------------------
// 1.2.1
// default_endian, default_length, default_fidelity
//   constant: the positions encode.hpp and container_encode.hpp realise, so
// the options layer and the unconfigured foundational layer agree by
// construction.
D_STATIC_CONSTEXPR DSerialEndian   default_endian   = DSerialEndian::big;
D_STATIC_CONSTEXPR DSerialLength   default_length   = DSerialLength::u64;
D_STATIC_CONSTEXPR DSerialFidelity default_fidelity = DSerialFidelity::native;


//==============================================================================
// 2.  PARAMETERISED BYTE WRITERS
//==============================================================================

NS_INTERNAL

    // 2.1    internal::put_uint
    //--------------------------------------------------------------------------
    /**
     * @brief Appends the low `_width` bytes of `_value` to `_sink` in the
     *        order `E` names.
     *
     * @param[in,out] _sink   the byte sink.
     * @param[in]     _value  the value.
     * @param[in]     _width  how many of its low bytes to write, at most 8.
     *
     * Big-endian writes the most-significant byte first, as encode.hpp's
     * put_uint_be does; little-endian the least-significant first.
     */
    template<DSerialEndian E,
             typename      Sink>
    void
    put_uint(
        Sink&            _sink,
        re_std::uint64_t _value,
        std::size_t      _width
    )
    {
        for (std::size_t i = 0; i < _width; ++i)
        {
            const std::size_t shift =
                ( E == DSerialEndian::big )
                    ? ( ( ( _width - 1 ) - i ) * 8 )
                    : ( i * 8 );

            _sink.push_back(
                static_cast<DByte>(
                    (_value >> shift) & static_cast<DByte>(0xFF)));
        }

        return;
    }

    // 2.2    internal::put_varint
    //--------------------------------------------------------------------------
    /**
     * @brief Appends `_value` to `_sink` as an unsigned LEB128 varint.
     *
     * @param[in,out] _sink   the byte sink.
     * @param[in]     _value  the value.
     *
     * Seven bits a byte, the low group first, the high bit set on every byte
     * but the last. Self-delimiting, so it needs no companion width and is
     * byte-order-independent.
     */
    template<typename Sink>
    void
    put_varint(
        Sink&            _sink,
        re_std::uint64_t _value
    )
    {
        // every group but the last carries the continuation bit
        while (_value >= 0x80u)
        {
            _sink.push_back(
                static_cast<DByte>((_value & 0x7Fu) | 0x80u));
            _value >>= 7;
        }

        _sink.push_back(static_cast<DByte>(_value & 0x7Fu));

        return;
    }

    // 2.3    internal::put_length
    //--------------------------------------------------------------------------
    /**
     * @brief Writes a container's element count as `L` says, in byte order
     *        `E` for the fixed widths.
     *
     * @param[in,out] _sink   the byte sink.
     * @param[in]     _count  the element count.
     *
     * A fixed width does not check that the count fits: a wider count wraps,
     * exactly as choosing a bounded encoding for an over-large container
     * would. varint carries its own order.
     */
    template<DSerialLength L,
             DSerialEndian E,
             typename      Sink>
    void
    put_length(
        Sink&            _sink,
        re_std::uint64_t _count
    )
    {
        // a fixed 2-, 4- or 8-byte count, or a varint
        if (L == DSerialLength::u16)
        {
            put_uint<E>(_sink,
                        _count,
                        2);
        }
        else if (L == DSerialLength::u32)
        {
            put_uint<E>(_sink,
                        _count,
                        4);
        }
        else if (L == DSerialLength::u64)
        {
            put_uint<E>(_sink,
                        _count,
                        8);
        }
        else  // DSerialLength::varint
        {
            put_varint(_sink,
                       _count);
        }

        return;
    }

NS_END  // internal


//==============================================================================
// 3.  THE PARAMETERISED LEAF ENCODER
//==============================================================================
//   enc_tau<E>: the endian-aware counterpart to encode.hpp's `encode_into`.
// Same five mutually-exclusive families and the same precedence (the member
// surface first), differing only in that multi-byte scalars are written
// through internal::put_uint<E>. A member encoder owns its own byte layout and
// is therefore endian-agnostic - the option governs the built-in scalars,
// which is where byte order is observable.

// 3.1    encode_leaf_into
//------------------------------------------------------------------------------
// 3.1.1
// encode_leaf_into (the member surface)
/**
 * @brief Has a value that carries its own `encode_into(sink)` write itself.
 *
 * @param[in,out] _sink   the byte sink.
 * @param[in]     _value  the value; its format is its own, so `E` does not
 *                        reach it.
 */
template<DSerialEndian E,
         typename      Sink,
         typename      Type,
         typename std::enable_if<
             has_member_encode_into<clean_t<Type>, Sink>::value,
             int>::type = 0>
void
encode_leaf_into(
    Sink&       _sink,
    const Type& _value
)
{
    _value.encode_into(_sink);

    return;
}

// 3.1.2
// encode_leaf_into (bool)
/**
 * @brief Writes a bool as one byte, 0 or 1; byte order is immaterial to a
 *        single byte.
 *
 * @param[in,out] _sink   the byte sink.
 * @param[in]     _value  the value.
 */
template<DSerialEndian E,
         typename      Sink,
         typename      Type,
         typename std::enable_if<
             ( std::is_same<clean_t<Type>, bool>::value &&
               !has_member_encode_into<clean_t<Type>, Sink>::value ),
             int>::type = 0>
void
encode_leaf_into(
    Sink&       _sink,
    const Type& _value
)
{
    _sink.push_back(_value ? static_cast<DByte>(1) : static_cast<DByte>(0));

    return;
}

// 3.1.3
// encode_leaf_into (integral, non-bool)
/**
 * @brief Writes an integral leaf at its natural width, in `E` order, through
 *        its two's-complement unsigned pattern.
 *
 * @param[in,out] _sink   the byte sink.
 * @param[in]     _value  the value.
 */
template<DSerialEndian E,
         typename      Sink,
         typename      Type,
         typename std::enable_if<
             ( std::is_integral<clean_t<Type>>::value     &&
               !std::is_same<clean_t<Type>, bool>::value  &&
               ( sizeof(clean_t<Type>) <= 8 )             &&
               !has_member_encode_into<clean_t<Type>, Sink>::value ),
             int>::type = 0>
void
encode_leaf_into(
    Sink&       _sink,
    const Type& _value
)
{
    using clean_type    = clean_t<Type>;
    using unsigned_type = typename std::make_unsigned<clean_type>::type;

    internal::put_uint<E>(
        _sink,
        static_cast<re_std::uint64_t>(
            static_cast<unsigned_type>(static_cast<clean_type>(_value))),
        sizeof(clean_type));

    return;
}

// 3.1.4
// encode_leaf_into (enum)
/**
 * @brief Writes an enumeration through its underlying integral type, in `E`
 *        order.
 *
 * @param[in,out] _sink   the byte sink.
 * @param[in]     _value  the value.
 */
template<DSerialEndian E,
         typename      Sink,
         typename      Type,
         typename std::enable_if<
             ( std::is_enum<clean_t<Type>>::value &&
               !has_member_encode_into<clean_t<Type>, Sink>::value ),
             int>::type = 0>
void
encode_leaf_into(
    Sink&       _sink,
    const Type& _value
)
{
    using underlying_type =
        typename std::underlying_type<clean_t<Type>>::type;
    using unsigned_type =
        typename std::make_unsigned<underlying_type>::type;

    internal::put_uint<E>(
        _sink,
        static_cast<re_std::uint64_t>(
            static_cast<unsigned_type>(
                static_cast<underlying_type>(_value))),
        sizeof(underlying_type));

    return;
}

// 3.1.5
// encode_leaf_into (floating, 4- or 8-byte)
/**
 * @brief Writes a float or double through its same-width unsigned bit
 *        pattern, in `E` order.
 *
 * @param[in,out] _sink   the byte sink.
 * @param[in]     _value  the value.
 *
 * The pattern is taken with std::memcpy.
 */
template<DSerialEndian E,
         typename      Sink,
         typename      Type,
         typename std::enable_if<
             ( std::is_floating_point<clean_t<Type>>::value  &&
               ( ( sizeof(clean_t<Type>) == 4 ) ||
                 ( sizeof(clean_t<Type>) == 8 ) )            &&
               !has_member_encode_into<clean_t<Type>, Sink>::value ),
             int>::type = 0>
void
encode_leaf_into(
    Sink&       _sink,
    const Type& _value
)
{
    using clean_type = clean_t<Type>;

    const clean_type v = static_cast<clean_type>(_value);

    // a float's 4 bytes, or a double's 8
    if (sizeof(clean_type) == 4)
    {
        re_std::uint32_t bits = 0;

        std::memcpy(&bits,
                    &v,
                    4);
        internal::put_uint<E>(_sink,
                              static_cast<re_std::uint64_t>(bits),
                              4);
    }
    else
    {
        re_std::uint64_t bits = 0;

        std::memcpy(&bits,
                    &v,
                    8);
        internal::put_uint<E>(_sink,
                              bits,
                              8);
    }

    return;
}


//==============================================================================
// 4.  CONVENIENCE
//==============================================================================

// 4.1    encode_leaf
//------------------------------------------------------------------------------
/**
 * @brief enc_tau<E> as a total map to a fresh byte string: the
 *        endian-parameterised counterpart to encode.hpp's `encode(value)`.
 *
 * @param[in] _value  the value.
 * @return its bytes.
 */
template<DSerialEndian E,
         typename      Type>
DByteString
encode_leaf(
    const Type& _value
)
{
    DByteString out;

    encode_leaf_into<E>(out,
                        _value);

    return out;
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_BINARY_ENCODE_OPTIONS_HPP
