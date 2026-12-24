/*******************************************************************************
* djinterp [binary]                                           decode_options.hpp
*
* The configurable face of the leaf decoder - the exact inverse of
* encode_options.hpp.
*   decode.hpp fixes one decoding (big-endian scalars, an 8-byte length
* prefix); this reads the two open degrees of freedom back under the same
* compile-time parameters (containers.tex, Serialization). The first is byte
* order (DSerialEndian): a multi-byte scalar or length is reassembled most- or
* least-significant byte first, matching the order it was written in. The
* second is length encoding (DSerialLength): the leading size is read as a
* fixed 2/4/8-byte field or as a variable-length (LEB128) varint - whichever the
* encoder chose. The two ends must agree; a length read under the wrong
* parameter is a different number, and the decode fails or misparses (which is
* exactly the partiality the model admits).
*   Both ends of a round trip must share the same (endian, length) parameters:
* the stream carries no self-description of them (that would be a container
* format, not the bare bit string B*). DSerialFidelity is a decode-side level
* declaration only; see the note in encode_options.hpp.
*   This header owns the parameterised leaf decoder dec_tau<endian>. It reuses
* decode.hpp's reader, partial-result type, member surface, and
* leaf-decodability trait verbatim, and encode_options.hpp's serial parameter
* enums - re-parameterising only the byte-order and length logic. The baseline
* is C++11, as decode.hpp's; it includes encode_options.hpp solely for the
* shared serial parameter enums, and takes nothing else from the encode side.
*
* HOW TO USE
* ----------
*   Include it, and read with the byte order the bytes were written in:
* decode_leaf<DSerialEndian::little, int>(bytes) gives a DDecodeResult<int>,
* ok and its value or not ok; decode_leaf<E, Type>(reader) reads the next leaf
* from a DByteReader.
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
* path:      /inc/djinterp/cpp/binary/decode_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.06
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PARAMETERISED BYTE READERS
    --------------------------
    1.  internal::get_uint
    2.  internal::get_varint
    3.  internal::get_length
    4.  internal::decode_integral_leaf_e
    5.  internal::decode_floating_leaf_e
2.  THE PARAMETERISED LEAF DECODER
    ------------------------------
    1.  decode_leaf from a reader
         1.  the member surface
         2.  bool
         3.  integral, non-bool
         4.  enum
         5.  floating, 4- or 8-byte
3.  CONVENIENCE
    -----------
    1.  decode_leaf from a byte string
*/

#ifndef DJINTERP_BINARY_DECODE_OPTIONS_HPP
#define DJINTERP_BINARY_DECODE_OPTIONS_HPP 1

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
#include "./decode.hpp"              // DByteReader, DDecodeResult, the member
                                     // surface
#include "./encode_options.hpp"      // DSerialEndian, DSerialLength
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // uint32_t, uint64_t


NS_DJINTERP


//==============================================================================
// 1.  PARAMETERISED BYTE READERS
//==============================================================================

NS_INTERNAL

    // 1.1    internal::get_uint
    //--------------------------------------------------------------------------
    /**
     * @brief Reads `_width` bytes from `_reader` in the order `E` names: the
     *        inverse of encode_options.hpp's put_uint<E>.
     *
     * @param[in,out] _reader  the reader.
     * @param[in]     _width   how many bytes to read, at most 8.
     * @param[out]    _out     receives the value; untouched on failure.
     * @return `true` on success; `false` if `_width` is over 8, the reader
     *         untouched, or too few bytes are left, the reader then bad.
     */
    template<DSerialEndian E>
    bool
    get_uint(
        DByteReader&      _reader,
        std::size_t       _width,
        re_std::uint64_t& _out
    )
    {
        // parameter validation
        if (_width > 8)
        {
            return false;
        }

        DByte tmp[8] = {0};

        // too few bytes left
        if (!_reader.take(tmp,
                          _width))
        {
            return false;
        }

        re_std::uint64_t value = 0;

        for (std::size_t i = 0; i < _width; ++i)
        {
            // the byte's place: from the top, or from the bottom
            if (E == DSerialEndian::big)
            {
                // most-significant byte first
                value = ( value << 8 )
                      | static_cast<re_std::uint64_t>(tmp[i]);
            }
            else
            {
                // least-significant byte first
                value |= ( static_cast<re_std::uint64_t>(tmp[i])
                           << (i * 8) );
            }
        }

        _out = value;

        return true;
    }

    // 1.2    internal::get_varint
    //--------------------------------------------------------------------------
    /**
     * @brief Reads an unsigned LEB128 varint: the inverse of put_varint.
     *
     * @param[in,out] _reader  the reader.
     * @param[out]    _out     receives the value; untouched on failure.
     * @return `true` on success; `false` if the bytes run out, or the
     *         encoding is overlong, more groups than a 64-bit value holds.
     *
     * Seven bits a byte, the low group first, continuing while the high bit is
     * set.
     */
    inline
    bool
    get_varint(
        DByteReader&      _reader,
        re_std::uint64_t& _out
    )
    {
        re_std::uint64_t result = 0;
        std::size_t      shift  = 0;

        for (;;)
        {
            DByte b = 0;

            // the bytes ran out
            if (!_reader.take(&b,
                              1))
            {
                return false;
            }

            result |= ( static_cast<re_std::uint64_t>(b & 0x7Fu) << shift );

            // the last group
            if ((b & 0x80u) == 0)
            {
                break;
            }

            shift += 7;

            // a well-formed 64-bit varint is at most ten groups; past 63 bits
            // the encoding is malformed
            if (shift >= 64)
            {
                return false;
            }
        }

        _out = result;

        return true;
    }

    // 1.3    internal::get_length
    //--------------------------------------------------------------------------
    /**
     * @brief Reads a container's element count as `L` says, in byte order `E`
     *        for the fixed widths: the inverse of put_length.
     *
     * @param[in,out] _reader  the reader.
     * @param[out]    _out     receives the count; untouched on failure.
     * @return `true` on success; `false` if the bytes run out or a varint is
     *         overlong.
     */
    template<DSerialLength L,
             DSerialEndian E>
    bool
    get_length(
        DByteReader&      _reader,
        re_std::uint64_t& _out
    )
    {
        // a fixed 2-, 4- or 8-byte count, or a varint
        if (L == DSerialLength::u16)
        {
            return get_uint<E>(_reader,
                               2,
                               _out);
        }
        else if (L == DSerialLength::u32)
        {
            return get_uint<E>(_reader,
                               4,
                               _out);
        }
        else if (L == DSerialLength::u64)
        {
            return get_uint<E>(_reader,
                               8,
                               _out);
        }
        else  // DSerialLength::varint
        {
            return get_varint(_reader,
                              _out);
        }
    }

    // 1.4    internal::decode_integral_leaf_e
    //--------------------------------------------------------------------------
    /**
     * @brief Reads an integral, non-bool value written at its natural width in
     *        `E` order, reversing encode_leaf_into's integral path exactly.
     *
     * @param[in,out] _reader  the reader.
     * @return the value, or a failure if the bytes run out.
     */
    template<DSerialEndian E,
             typename      Integral>
    DDecodeResult<Integral>
    decode_integral_leaf_e(
        DByteReader& _reader
    )
    {
        using unsigned_type = typename std::make_unsigned<Integral>::type;

        re_std::uint64_t raw = 0;

        // too few bytes left
        if (!get_uint<E>(_reader,
                         sizeof(Integral),
                         raw))
        {
            return decode_failure<Integral>();
        }

        return decode_success(
            static_cast<Integral>(static_cast<unsigned_type>(raw)));
    }

    // 1.5    internal::decode_floating_leaf_e
    //--------------------------------------------------------------------------
    /**
     * @brief Reads a 4- or 8-byte floating value's same-width unsigned pattern
     *        in `E` order, reversing the floating path exactly.
     *
     * @param[in,out] _reader  the reader.
     * @return the value, or a failure if the bytes run out.
     *
     * The pattern is put back with std::memcpy.
     */
    template<DSerialEndian E,
             typename      Float>
    DDecodeResult<Float>
    decode_floating_leaf_e(
        DByteReader& _reader
    )
    {
        re_std::uint64_t raw = 0;

        // too few bytes left
        if (!get_uint<E>(_reader,
                         sizeof(Float),
                         raw))
        {
            return decode_failure<Float>();
        }

        Float value = Float();

        // a float's 4 bytes, or a double's 8
        if (sizeof(Float) == 4)
        {
            re_std::uint32_t bits = static_cast<re_std::uint32_t>(raw);

            std::memcpy(&value,
                        &bits,
                        4);
        }
        else
        {
            re_std::uint64_t bits = raw;

            std::memcpy(&value,
                        &bits,
                        8);
        }

        return decode_success(value);
    }

NS_END  // internal


//==============================================================================
// 2.  THE PARAMETERISED LEAF DECODER
//==============================================================================
//   dec_tau<E>: the endian-aware counterpart to decode.hpp's `decode`. Same
// five families and the same precedence (the static member surface first).
// `Type` and `E` are both explicit: the return type depends on `Type`, and `E`
// cannot be deduced from a value argument (there is none). A member decoder
// owns its own byte layout, so `E` does not reach it.

// 2.1    decode_leaf from a reader
//------------------------------------------------------------------------------
// 2.1.1
// decode_leaf (the member surface)
/**
 * @brief Has a type that carries its own static `decode(reader)` read itself.
 *
 * @param[in,out] _reader  the reader.
 * @return what the type's decode returns.
 */
template<DSerialEndian E,
         typename      Type,
         typename std::enable_if<
             has_member_decode<clean_t<Type>>::value,
             int>::type = 0>
DDecodeResult<clean_t<Type>>
decode_leaf(
    DByteReader& _reader
)
{
    return clean_t<Type>::decode(_reader);
}

// 2.1.2
// decode_leaf (bool)
/**
 * @brief Reads a bool from one byte: any nonzero byte is `true`.
 *
 * @param[in,out] _reader  the reader.
 * @return the value, or a failure if no byte is left.
 */
template<DSerialEndian E,
         typename      Type,
         typename std::enable_if<
             ( std::is_same<clean_t<Type>, bool>::value &&
               !has_member_decode<clean_t<Type>>::value ),
             int>::type = 0>
DDecodeResult<clean_t<Type>>
decode_leaf(
    DByteReader& _reader
)
{
    DByte b = 0;

    // no byte left
    if (!_reader.take(&b,
                      1))
    {
        return decode_failure<bool>();
    }

    return decode_success(static_cast<bool>(b != 0));
}

// 2.1.3
// decode_leaf (integral, non-bool)
/**
 * @brief Reads an integral leaf at its natural width, in `E` order.
 *
 * @param[in,out] _reader  the reader.
 * @return the value, or a failure if the bytes run out.
 */
template<DSerialEndian E,
         typename      Type,
         typename std::enable_if<
             ( std::is_integral<clean_t<Type>>::value     &&
               !std::is_same<clean_t<Type>, bool>::value  &&
               ( sizeof(clean_t<Type>) <= 8 )             &&
               !has_member_decode<clean_t<Type>>::value ),
             int>::type = 0>
DDecodeResult<clean_t<Type>>
decode_leaf(
    DByteReader& _reader
)
{
    return internal::decode_integral_leaf_e<E, clean_t<Type>>(_reader);
}

// 2.1.4
// decode_leaf (enum)
/**
 * @brief Reads an enumeration through its underlying integral type, in `E`
 *        order.
 *
 * @param[in,out] _reader  the reader.
 * @return the value, or a failure if the bytes run out.
 */
template<DSerialEndian E,
         typename      Type,
         typename std::enable_if<
             ( std::is_enum<clean_t<Type>>::value &&
               !has_member_decode<clean_t<Type>>::value ),
             int>::type = 0>
DDecodeResult<clean_t<Type>>
decode_leaf(
    DByteReader& _reader
)
{
    using clean_type      = clean_t<Type>;
    using underlying_type = typename std::underlying_type<clean_type>::type;

    DDecodeResult<underlying_type> u =
        internal::decode_integral_leaf_e<E, underlying_type>(_reader);

    // the underlying value did not read
    if (!u.m_ok)
    {
        return decode_failure<clean_type>();
    }

    return decode_success(static_cast<clean_type>(u.m_value));
}

// 2.1.5
// decode_leaf (floating, 4- or 8-byte)
/**
 * @brief Reads a float or double from its same-width unsigned bit pattern, in
 *        `E` order.
 *
 * @param[in,out] _reader  the reader.
 * @return the value, or a failure if the bytes run out.
 */
template<DSerialEndian E,
         typename      Type,
         typename std::enable_if<
             ( std::is_floating_point<clean_t<Type>>::value  &&
               ( ( sizeof(clean_t<Type>) == 4 ) ||
                 ( sizeof(clean_t<Type>) == 8 ) )            &&
               !has_member_decode<clean_t<Type>>::value ),
             int>::type = 0>
DDecodeResult<clean_t<Type>>
decode_leaf(
    DByteReader& _reader
)
{
    return internal::decode_floating_leaf_e<E, clean_t<Type>>(_reader);
}


//==============================================================================
// 3.  CONVENIENCE
//==============================================================================

// 3.1    decode_leaf from a byte string
//------------------------------------------------------------------------------
/**
 * @brief dec_tau<E> over a whole byte string: reads one leaf `Type` from its
 *        front. The endian-parameterised counterpart to decode.hpp's
 *        `decode(DByteString)`.
 *
 * @param[in] _bytes  the bytes.
 * @return the value, or a failure if the bytes run out.
 */
template<DSerialEndian E,
         typename      Type>
DDecodeResult<clean_t<Type>>
decode_leaf(
    const DByteString& _bytes
)
{
    DByteReader reader(_bytes);

    return decode_leaf<E, Type>(reader);
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_BINARY_DECODE_OPTIONS_HPP
