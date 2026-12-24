/*******************************************************************************
* djinterp [binary]                                                   encode.hpp
*
* The encoder: the write side of the serialization axis.
*   The formal model (containers.tex, Serialization) casts a container's value
* out of memory as a flat run of bits, the medium being the set B* of finite
* bit strings over {0,1}, grouped into bytes as convenient. This header owns
* the medium, the leaf element encoder enc_tau : tau -> B*, and the extension
* point through which a user type supplies its own enc_tau; the recursion that
* lifts enc_tau to a whole container lives in container_encode.hpp.
*   The element encoder enc_tau. The model builds every container encoder "upon
* a serialiser for what it holds" - a leaf is written by enc_tau, a node by the
* encoder of its own type, recursively. This header is that enc_tau for the
* built-in leaves (the integral family incl. bool and the character types,
* enumerations via their underlying type, and the 4- and 8-byte floating-point
* types) and the customization surface (a member `encode_into(sink)`) by which
* any other leaf becomes encodable.
*   Uniquely decodable by construction. Encodability asks only for a function
* to B*; decodability asks that the image be unambiguously parseable
* (containers.tex, Serialization). Every leaf here is written at a fixed width
* (sizeof for the integral/floating leaves), so field boundaries are
* recoverable without delimiters - the fixed-width strategy the model names.
* Integers are written big-endian (most-significant byte first), a fixed byte
* order so the stream is portable across host endianness; a signed integer is
* written through its two's-complement unsigned pattern, a float through the
* same-width unsigned bit pattern, each reversed exactly on decode.
*   The sink. enc_tau is expressed as `encode_into(sink, value)` writing into a
* byte sink - any type exposing `push_back(byte)` (the default DByteString is
* one) - so a container encoder may concatenate component bits into one buffer
* without a temporary per leaf. `encode(value)` is the convenience that
* allocates a fresh DByteString, encodes into it, and returns it - the total
* function enc_tau of the model, realised.
*   Stage. Encoding occurs at a stage (containers.tex, Lifetime): the model
* admits a compile-time-expressible value being encoded at compile time. In
* practice the writers here are runtime function templates - they fill a byte
* sink, and the default sink (a DByteString, a std::vector) is not a
* constant-expression buffer before C++20 - so, like content_equality.hpp and
* byte_size.hpp, they are not marked constexpr; the stage distinction remains a
* property of the value, not of these functions. The baseline is C++11; the _v
* companions degrade with the language as elsewhere.
*
* HOW TO USE
* ----------
*   Include it: encode(value) gives a leaf's bytes as a DByteString, and
* encode_into(sink, value) appends them to any byte sink. A type of your own
* becomes encodable with a member encode_into(sink); is_leaf_encodable<T> says
* whether a T can be written.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/binary/encode.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.06
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE MEDIUM
    ----------
    1.  Types
         1.  DByte
         2.  DByteString
         3.  DEncodeLengthType
2.  BYTE-SINK DETECTION
    -------------------
    1.  has_push_back_byte
3.  THE CUSTOMIZATION SURFACE
    -------------------------
    1.  has_member_encode_into
4.  FIXED-WIDTH BYTE WRITERS
    ------------------------
    1.  internal::put_uint_be
    2.  internal::encode_integral_leaf
    3.  internal::encode_floating_leaf
5.  THE LEAF ENCODER
    ----------------
    1.  encode_into
         1.  the member surface
         2.  bool
         3.  integral, non-bool
         4.  enum
         5.  floating, 4- or 8-byte
6.  CONVENIENCE
    -----------
    1.  encode
7.  LEAF ENCODABILITY
    -----------------
    1.  internal::encode_builtin_leaf_ok
    2.  is_leaf_encodable
*/

#ifndef DJINTERP_BINARY_ENCODE_HPP
#define DJINTERP_BINARY_ENCODE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <cstring>      // std::memcpy
#include <type_traits>  // std::enable_if, std::is_integral, std::make_unsigned
#include <utility>      // std::declval
#include <vector>       // std::vector
// djinterp
#include "../djinterp.hpp"           // framework root
#include "../meta/type_utility.hpp"  // clean_t
#include "../meta/trait_detect.hpp"  // D_VOID_T, D_TYPE_TRAIT_VALUE_BOOL
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // uint32_t, uint64_t


NS_DJINTERP


//==============================================================================
// 1.  THE MEDIUM
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// DByte
//   type: one octet of the binary medium - the unit into which B* is grouped.
using DByte = unsigned char;

// 1.1.2
// DByteString
//   type: a finite run of bytes - the concrete realisation of the model's B*,
// the flat structureless form a value is folded into.
using DByteString = std::vector<DByte>;

// 1.1.3
// DEncodeLengthType
//   type: the width-fixed unsigned integer a container encoder writes as its
// leading size (element count). Exposed here since the count is itself
// encoded as a leaf; container_encode.hpp writes one before a container's
// components.
using DEncodeLengthType = re_std::uint64_t;


//==============================================================================
// 2.  BYTE-SINK DETECTION
//==============================================================================

// 2.1    has_push_back_byte
//------------------------------------------------------------------------------
// has_push_back_byte
//   trait: true iff `Sink` accepts a byte through `push_back` - the sole
// requirement this module places on a sink. DByteString satisfies it, as does
// any growable byte buffer.
template<typename Sink,
         typename = void>
struct has_push_back_byte : std::false_type
{};

// has_push_back_byte (detected)
//   trait: the specialization chosen when sink.push_back(byte) is
// well-formed.
template<typename Sink>
struct has_push_back_byte<Sink,
    D_VOID_T<decltype(std::declval<Sink&>().push_back(std::declval<DByte>()))>>
    : std::true_type
{};

D_TYPE_TRAIT_VALUE_BOOL(has_push_back_byte)


//==============================================================================
// 3.  THE CUSTOMIZATION SURFACE
//==============================================================================

// 3.1    has_member_encode_into
//------------------------------------------------------------------------------
// has_member_encode_into
//   trait: true iff a value of `Type` can write itself into a `Sink` through a
// member `encode_into(sink)` - the extension point by which a non-built-in
// leaf supplies its own enc_tau. A member so found takes precedence over
// every built-in leaf writer below.
template<typename Type,
         typename Sink,
         typename = void>
struct has_member_encode_into : std::false_type
{};

// has_member_encode_into (detected)
//   trait: the specialization chosen when value.encode_into(sink) is
// well-formed.
template<typename Type,
         typename Sink>
struct has_member_encode_into<Type, Sink,
    D_VOID_T<decltype(std::declval<const clean_t<Type>&>().encode_into(
        std::declval<Sink&>()))>>
    : std::true_type
{};


//==============================================================================
// 4.  FIXED-WIDTH BYTE WRITERS
//==============================================================================

NS_INTERNAL

    // 4.1    internal::put_uint_be
    //--------------------------------------------------------------------------
    /**
     * @brief Appends the low `_width` bytes of `_value` to `_sink`,
     *        most-significant first.
     *
     * @param[in,out] _sink   the byte sink.
     * @param[in]     _value  the value.
     * @param[in]     _width  how many of its low bytes to write, at most 8.
     *
     * The fixed byte order is what makes the field boundary recoverable and
     * the stream host-independent.
     */
    template<typename Sink>
    void
    put_uint_be(
        Sink&             _sink,
        DEncodeLengthType _value,
        std::size_t       _width
    )
    {
        // write most-significant byte first, so a wider decode reading the same
        // width recovers the value irrespective of the host's own byte order
        for (std::size_t i = 0; i < _width; ++i)
        {
            const std::size_t shift = ((_width - 1) - i) * 8;

            _sink.push_back(
                static_cast<DByte>(
                    (_value >> shift) & static_cast<DByte>(0xFF)));
        }

        return;
    }

    // 4.2    internal::encode_integral_leaf
    //--------------------------------------------------------------------------
    /**
     * @brief Writes an integral, non-bool value at its natural width through
     *        its unsigned pattern.
     *
     * @param[in,out] _sink   the byte sink.
     * @param[in]     _value  the value.
     *
     * static_cast to the same-width unsigned type is the two's-complement bit
     * pattern, reversed exactly on decode; only sizeof bytes are emitted, so
     * the widening to DEncodeLengthType loses nothing.
     */
    template<typename Sink,
             typename Integral>
    void
    encode_integral_leaf(
        Sink&    _sink,
        Integral _value
    )
    {
        using unsigned_type = typename std::make_unsigned<Integral>::type;

        put_uint_be(_sink,
                    static_cast<DEncodeLengthType>(
                        static_cast<unsigned_type>(_value)),
                    sizeof(Integral));

        return;
    }

    // 4.3    internal::encode_floating_leaf
    //--------------------------------------------------------------------------
    /**
     * @brief Writes a 4- or 8-byte floating value through its same-width
     *        unsigned bit pattern, big-endian.
     *
     * @param[in,out] _sink   the byte sink.
     * @param[in]     _value  the value.
     *
     * The pattern is taken with std::memcpy, the well-defined type-pun, and
     * is reproduced exactly on decode.
     */
    template<typename Sink,
             typename Float>
    void
    encode_floating_leaf(
        Sink& _sink,
        Float _value
    )
    {
        // 4-byte -> uint32 pattern, 8-byte -> uint64 pattern; the enclosing
        // overload admits only these two widths.
        if (sizeof(Float) == 4)
        {
            re_std::uint32_t bits = 0;

            std::memcpy(&bits,
                        &_value,
                        4);
            put_uint_be(_sink,
                        static_cast<DEncodeLengthType>(bits),
                        4);
        }
        else
        {
            re_std::uint64_t bits = 0;

            std::memcpy(&bits,
                        &_value,
                        8);
            put_uint_be(_sink,
                        static_cast<DEncodeLengthType>(bits),
                        8);
        }

        return;
    }

NS_END  // internal


//==============================================================================
// 5.  THE LEAF ENCODER
//==============================================================================
//   enc_tau: five mutually-exclusive overloads of `encode_into`: the member
// surface first (highest precedence, guarded away from the built-ins below),
// then the four built-in leaf families. A leaf that is none of these has no
// enc_tau and is (correctly) not encodable - is_leaf_encodable reports as
// much.

// 5.1    encode_into
//------------------------------------------------------------------------------
// 5.1.1
// encode_into (the member surface)
/**
 * @brief Has a value that carries its own `encode_into(sink)` write itself.
 *
 * @param[in,out] _sink   the byte sink.
 * @param[in]     _value  the value.
 */
template<typename Sink,
         typename Type,
         typename std::enable_if<
             has_member_encode_into<clean_t<Type>, Sink>::value,
             int>::type = 0>
void
encode_into(
    Sink&       _sink,
    const Type& _value
)
{
    _value.encode_into(_sink);

    return;
}

// 5.1.2
// encode_into (bool)
/**
 * @brief Writes a bool as one byte, 0 or 1.
 *
 * @param[in,out] _sink   the byte sink.
 * @param[in]     _value  the value.
 */
template<typename Sink,
         typename Type,
         typename std::enable_if<
             ( std::is_same<clean_t<Type>, bool>::value &&
               !has_member_encode_into<clean_t<Type>, Sink>::value ),
             int>::type = 0>
void
encode_into(
    Sink&       _sink,
    const Type& _value
)
{
    _sink.push_back(_value ? static_cast<DByte>(1) : static_cast<DByte>(0));

    return;
}

// 5.1.3
// encode_into (integral, non-bool)
/**
 * @brief Writes an integral leaf at its natural width, big-endian, through
 *        its unsigned pattern.
 *
 * @param[in,out] _sink   the byte sink.
 * @param[in]     _value  the value.
 *
 * The character types (char, wchar_t, char16_t, ...) are integral and travel
 * this path.
 */
template<typename Sink,
         typename Type,
         typename std::enable_if<
             ( std::is_integral<clean_t<Type>>::value     &&
               !std::is_same<clean_t<Type>, bool>::value  &&
               ( sizeof(clean_t<Type>) <= 8 )             &&
               !has_member_encode_into<clean_t<Type>, Sink>::value ),
             int>::type = 0>
void
encode_into(
    Sink&       _sink,
    const Type& _value
)
{
    internal::encode_integral_leaf(_sink,
                                   static_cast<clean_t<Type>>(_value));

    return;
}

// 5.1.4
// encode_into (enum)
/**
 * @brief Writes an enumeration through its underlying integral type, so a
 *        scoped or unscoped enum encodes exactly as the integer it names.
 *
 * @param[in,out] _sink   the byte sink.
 * @param[in]     _value  the value.
 */
template<typename Sink,
         typename Type,
         typename std::enable_if<
             ( std::is_enum<clean_t<Type>>::value &&
               !has_member_encode_into<clean_t<Type>, Sink>::value ),
             int>::type = 0>
void
encode_into(
    Sink&       _sink,
    const Type& _value
)
{
    using underlying_type =
        typename std::underlying_type<clean_t<Type>>::type;

    internal::encode_integral_leaf(_sink,
                                   static_cast<underlying_type>(_value));

    return;
}

// 5.1.5
// encode_into (floating, 4- or 8-byte)
/**
 * @brief Writes a float or double through its same-width unsigned bit
 *        pattern, big-endian.
 *
 * @param[in,out] _sink   the byte sink.
 * @param[in]     _value  the value.
 *
 * A wider floating type (a 10-/12-/16-byte long double) has no fixed
 * same-width unsigned target and so is not a built-in leaf; a user may give
 * it a member encode_into.
 */
template<typename Sink,
         typename Type,
         typename std::enable_if<
             ( std::is_floating_point<clean_t<Type>>::value  &&
               ( ( sizeof(clean_t<Type>) == 4 ) ||
                 ( sizeof(clean_t<Type>) == 8 ) )            &&
               !has_member_encode_into<clean_t<Type>, Sink>::value ),
             int>::type = 0>
void
encode_into(
    Sink&       _sink,
    const Type& _value
)
{
    internal::encode_floating_leaf(_sink,
                                   static_cast<clean_t<Type>>(_value));

    return;
}


//==============================================================================
// 6.  CONVENIENCE
//==============================================================================

// 6.1    encode
//------------------------------------------------------------------------------
/**
 * @brief The leaf encoder as the model's total map enc_tau : tau -> B*.
 *
 * @param[in] _value  the value.
 * @return a fresh DByteString holding its bytes.
 */
template<typename Type>
DByteString
encode(
    const Type& _value
)
{
    DByteString out;

    encode_into(out,
                _value);

    return out;
}


//==============================================================================
// 7.  LEAF ENCODABILITY
//==============================================================================

NS_INTERNAL

    // 7.1    internal::encode_builtin_leaf_ok
    //--------------------------------------------------------------------------
    // encode_builtin_leaf_ok
    //   trait: whether `Type` is a built-in leaf of a fixed encodable width.
    // Gated on arithmetic-or-enum so sizeof is only ever applied to an object
    // type - a non-object leaf (in particular void, the "no element" type of
    // a non-container) selects the primary and reports false without a
    // sizeof.
    template<typename Type,
             bool = ( std::is_integral<Type>::value        ||
                      std::is_floating_point<Type>::value  ||
                      std::is_enum<Type>::value )>
    struct encode_builtin_leaf_ok : std::false_type
    {};

    // encode_builtin_leaf_ok (arithmetic or enum)
    //   trait: the widths this header writes.
    template<typename Type>
    struct encode_builtin_leaf_ok<Type, true>
        : std::integral_constant<bool,
              ( std::is_enum<Type>::value        ||
                std::is_same<Type, bool>::value  ||
                ( std::is_integral<Type>::value &&
                  ( sizeof(Type) <= 8 ) )        ||
                ( std::is_floating_point<Type>::value &&
                  ( ( sizeof(Type) == 4 ) ||
                    ( sizeof(Type) == 8 ) ) ) )>
    {};

NS_END  // internal

// 7.2    is_leaf_encodable
//------------------------------------------------------------------------------
// is_leaf_encodable
//   trait: true iff `Type` has a leaf enc_tau in this header - a member
// `encode_into`, or one of the built-in leaf families (bool, an <=8-byte
// integral, an enum, or a 4-/8-byte floating type). The sink is taken as the
// default DByteString for the member probe.
template<typename Type>
struct is_leaf_encodable
    : std::integral_constant<bool,
          ( has_member_encode_into<clean_t<Type>, DByteString>::value ||
            internal::encode_builtin_leaf_ok<clean_t<Type>>::value )>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_leaf_encodable)

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_BINARY_ENCODE_HPP
