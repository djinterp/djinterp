/*******************************************************************************
* djinterp [binary]                                                   decode.hpp
*
* The decoder: the read side of the serialization axis.
*   Where encode.hpp casts a value out to the flat medium B* (containers.tex,
* Serialization), this recovers a value from it. This header owns the reader
* over a bit string, the partial-result type a decode yields, the leaf element
* decoder dec_tau : B* -/-> tau, and the extension point through which a user
* type supplies its own dec_tau; the recursion that rebuilds a whole container
* lives in container_decode.hpp.
*   Partiality. A decoder is a partial function dec : B* -/-> F[tau]
* (containers.tex, Serialization) - "not every string need be a valid
* encoding". Partiality is made explicit two ways that agree: a DByteReader
* carries a good flag that a short read (underflow) clears, and every decode
* returns a DDecodeResult<T> whose `ok` says whether a value was recovered. A
* caller checks `ok`; a container decoder propagates the first failure outward.
*   The round trip, a copy through the medium. dec_tau here is the exact
* inverse of encode.hpp's enc_tau: a fixed-width big-endian field is read back
* most-significant byte first, a signed integer through its two's-complement
* unsigned pattern, a float through its same-width unsigned bit pattern. What
* the round trip does not restore - object identity, allocator, traversal
* machinery - is not this layer's concern; dec(enc(c)) is a value equal to c at
* the serialised level, its identity and realisation made anew (containers.tex,
* Serialization).
*   dec_tau requires a default value. DDecodeResult<T> holds a T by value, so a
* decodable T must be default-constructible - a failed result carries a
* default-constructed T, and a successful one is built into place. The
* built-in leaves and the standard containers satisfy this; a custom leaf
* supplies a default constructor alongside its decode (below).
*   The customization surface. A non-built-in leaf becomes decodable by
* exposing a static member `static DDecodeResult<T> decode(DByteReader&)` on T -
* the inverse of encode.hpp's member encode_into. A member so found takes
* precedence over every built-in leaf reader.
*   Stage. Decoding an externally supplied stream is a runtime act
* (containers.tex, Lifetime): the reader walks a buffer and the result is built
* at runtime. The leaf readers are ordinary function templates, not constexpr,
* matching the runtime nature of the act. The baseline is C++11; the _v
* companions degrade with the language as elsewhere.
*
* HOW TO USE
* ----------
*   Include it, and name the leaf's type: decode<int>(bytes) gives a
* DDecodeResult<int>, ok and its value or not ok; decode<T>(reader) reads the
* next leaf from a DByteReader, whose good() turns false at the first short
* read. is_leaf_decodable<T> says whether a T can be read at all.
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
* path:      /inc/djinterp/cpp/binary/decode.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.06
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE MEDIUM, READER SIDE
    -----------------------
    1.  Types
         1.  DByte
         2.  DByteString
         3.  DDecodeLengthType
2.  THE READER
    ----------
    1.  DByteReader
3.  THE DECODE RESULT
    -----------------
    1.  DDecodeResult
    2.  Constructors
         1.  decode_success
         2.  decode_failure
4.  THE CUSTOMIZATION SURFACE
    -------------------------
    1.  has_member_decode
5.  FIXED-WIDTH BYTE READERS
    ------------------------
    1.  internal::get_uint_be
    2.  internal::decode_integral_leaf
    3.  internal::decode_floating_leaf
    4.  internal::leaf_decoder
6.  THE LEAF DECODER
    ----------------
    1.  decode
         1.  from a reader
         2.  from a byte string
7.  LEAF DECODABILITY
    -----------------
    1.  internal::decode_builtin_leaf_ok
    2.  is_leaf_decodable
*/

#ifndef DJINTERP_BINARY_DECODE_HPP
#define DJINTERP_BINARY_DECODE_HPP 1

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
// 1.  THE MEDIUM, READER SIDE
//==============================================================================
//   DByte and DByteString are the same medium encode.hpp names; declared here
// too so this header stands alone. Identical using aliases are compatible, so
// the two coexist when both headers are included.

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// DByte
//   type: one octet of the binary medium.
using DByte = unsigned char;

// 1.1.2
// DByteString
//   type: a finite run of bytes - the concrete realisation of B*.
using DByteString = std::vector<DByte>;

// 1.1.3
// DDecodeLengthType
//   type: the width-fixed unsigned integer a container decoder reads as the
// leading size (element count) - the inverse of encode's leading count.
using DDecodeLengthType = re_std::uint64_t;


//==============================================================================
// 2.  THE READER
//==============================================================================

// 2.1    DByteReader
//------------------------------------------------------------------------------
// DByteReader
//   class: a forward cursor over a run of bytes. It advances as fields are
// taken and clears its good flag on the first short read; once bad it stays
// bad, so a partial decode fails cleanly rather than reading past the end.
class DByteReader
{
public:
    using size_type = std::size_t;

    // --- construction ---

    // an empty reader: immediately exhausted, still good
    D_CONSTEXPR
    DByteReader()
        : m_cur(nullptr),
          m_end(nullptr),
          m_good(true)
    {}

    // over a raw DByte range [ _data, _data + _size )
    D_CONSTEXPR
    DByteReader(
        const DByte* _data,
        size_type   _size
    )
        : m_cur(_data),
          m_end(_data + _size),
          m_good(true)
    {}

    // over a byte string, which must outlive the reader
    explicit
    DByteReader(
        const DByteString& _bytes
    )
        : m_cur(_bytes.data()),
          m_end(_bytes.data() + _bytes.size()),
          m_good(true)
    {}

    // --- observation ---

    /**
     * @brief Whether every read so far has succeeded.
     *
     * @return the good flag.
     */
    D_CONSTEXPR
    bool good() const
    {
        return m_good;
    }

    /**
     * @brief The unread bytes left in the buffer.
     *
     * @return their count.
     */
    D_CONSTEXPR
    size_type remaining() const
    {
        return static_cast<size_type>(m_end - m_cur);
    }

    /**
     * @brief Whether the cursor has reached the end of the buffer.
     *
     * @return `true` when no byte is left.
     */
    D_CONSTEXPR
    bool exhausted() const
    {
        return ( m_cur == m_end );
    }

    // --- consumption ---

    /**
     * @brief Copies the next `_n` bytes into `_out` and advances.
     *
     * @param[out] _out  receives the bytes; room for `_n`.
     * @param[in]  _n    how many to take.
     * @return `true` on success; `false` if the reader is already bad or
     *         fewer than `_n` bytes remain, when it takes nothing.
     * @post On underflow the good flag is clear; this is the sole way it is
     *       cleared.
     */
    bool take(
        DByte*     _out,
        size_type _n
    )
    {
        // a prior failure is sticky - never read past a cleared flag
        if (!m_good)
        {
            return false;
        }

        // underflow - not enough bytes remain to satisfy the request
        if (remaining() < _n)
        {
            m_good = false;

            return false;
        }

        // copy and advance
        for (size_type i = 0; i < _n; ++i)
        {
            _out[i] = m_cur[i];
        }

        m_cur += _n;

        return true;
    }

private:
    const DByte* m_cur;
    const DByte* m_end;
    bool        m_good;
};


//==============================================================================
// 3.  THE DECODE RESULT
//==============================================================================

// 3.1    DDecodeResult
//------------------------------------------------------------------------------
// DDecodeResult
//   struct: the outcome of a decode - `ok` records whether a value was
// recovered, `value` holds it (a default-constructed `T` when `ok` is false).
// The explicit partiality the model's dec : B* -/-> F[tau] calls for.
template<typename Type>
struct DDecodeResult
{
    bool m_ok;
    Type m_value;
};

// 3.2    Constructors
//------------------------------------------------------------------------------
// 3.2.1
// decode_success
/**
 * @brief A successful result carrying `_value`.
 *
 * @param[in] _value  the value, forwarded.
 * @return the result, ok.
 */
template<typename Type>
DDecodeResult<clean_t<Type>>
decode_success(
    Type&& _value
)
{
    return DDecodeResult<clean_t<Type>>{
        true, static_cast<Type&&>(_value)};
}

// 3.2.2
// decode_failure
/**
 * @brief A failed result of element type `Type`.
 *
 * @return a default-constructed value with ok `false`.
 */
template<typename Type>
DDecodeResult<Type>
decode_failure()
{
    return DDecodeResult<Type>{false, Type()};
}


//==============================================================================
// 4.  THE CUSTOMIZATION SURFACE
//==============================================================================

// 4.1    has_member_decode
//------------------------------------------------------------------------------
// has_member_decode
//   trait: true iff `Type` exposes a static `decode(DByteReader&)` yielding a
// `DDecodeResult<Type>` - the extension point by which a non-built-in leaf
// supplies its own dec_tau. A member so found takes precedence over the
// built-in leaf readers.
template<typename Type,
         typename = void>
struct has_member_decode : std::false_type
{};

// has_member_decode (detected)
//   trait: the specialization chosen when Type::decode(reader) is
// well-formed; true when it yields DDecodeResult<Type>.
template<typename Type>
struct has_member_decode<Type,
    D_VOID_T<decltype(clean_t<Type>::decode(std::declval<DByteReader&>()))>>
    : std::is_same<
          decltype(clean_t<Type>::decode(std::declval<DByteReader&>())),
          DDecodeResult<clean_t<Type>>>
{};


//==============================================================================
// 5.  FIXED-WIDTH BYTE READERS
//==============================================================================

NS_INTERNAL

    // 5.1    internal::get_uint_be
    //--------------------------------------------------------------------------
    /**
     * @brief Reads `_width` bytes big-endian from `_reader`: the exact inverse
     *        of encode's put_uint_be.
     *
     * @param[in,out] _reader  the reader.
     * @param[in]     _width   how many bytes to read, at most 8.
     * @param[out]    _out     receives the value; untouched on failure.
     * @return `true` on success; `false` if `_width` is over 8, the reader
     *         untouched, or too few bytes are left, the reader then bad.
     */
    inline
    bool
    get_uint_be(
        DByteReader&       _reader,
        std::size_t        _width,
        DDecodeLengthType& _out
    )
    {
        // a width beyond the buffer of a DDecodeLengthType cannot be read
        if (_width > 8)
        {
            return false;
        }

        DByte tmp[8] = {0};

        // pull the raw field; underflow fails the whole decode
        if (!_reader.take(tmp,
                          _width))
        {
            return false;
        }

        // reassemble most-significant byte first
        DDecodeLengthType value = 0;

        for (std::size_t i = 0; i < _width; ++i)
        {
            value = ( value << 8 )
                  | static_cast<DDecodeLengthType>(tmp[i]);
        }

        _out = value;

        return true;
    }

    // 5.2    internal::decode_integral_leaf
    //--------------------------------------------------------------------------
    /**
     * @brief Reads an integral, non-bool value written at its natural width.
     *
     * @param[in,out] _reader  the reader.
     * @return the value, or a failure if the bytes run out.
     *
     * The unsigned pattern is reassembled, then cast back through the
     * same-width unsigned type to the target, reversing encode_integral_leaf
     * exactly.
     */
    template<typename Integral>
    DDecodeResult<Integral>
    decode_integral_leaf(
        DByteReader& _reader
    )
    {
        using unsigned_type = typename std::make_unsigned<Integral>::type;

        DDecodeLengthType raw = 0;

        // too few bytes left
        if (!get_uint_be(_reader,
                         sizeof(Integral),
                         raw))
        {
            return decode_failure<Integral>();
        }

        return decode_success(
            static_cast<Integral>(static_cast<unsigned_type>(raw)));
    }

    // 5.3    internal::decode_floating_leaf
    //--------------------------------------------------------------------------
    /**
     * @brief Reads a 4- or 8-byte floating value.
     *
     * @param[in,out] _reader  the reader.
     * @return the value, or a failure if the bytes run out.
     *
     * The same-width unsigned pattern is reassembled, then std::memcpy'd back
     * into the float, reversing encode_floating_leaf exactly.
     */
    template<typename Float>
    DDecodeResult<Float>
    decode_floating_leaf(
        DByteReader& _reader
    )
    {
        DDecodeLengthType raw = 0;

        // too few bytes left
        if (!get_uint_be(_reader,
                         sizeof(Float),
                         raw))
        {
            return decode_failure<Float>();
        }

        Float value = Float();

        // 4-byte <- uint32 pattern, 8-byte <- uint64 pattern; the enclosing
        // overload admits only these two widths.
        if (sizeof(Float) == 4)
        {
            re_std::uint32_t bits = static_cast<re_std::uint32_t>(raw);

            std::memcpy(&value,
                        &bits,
                        4);
        }
        else
        {
            re_std::uint64_t bits = static_cast<re_std::uint64_t>(raw);

            std::memcpy(&value,
                        &bits,
                        8);
        }

        return decode_success(value);
    }

    // 5.4    internal::leaf_decoder
    //--------------------------------------------------------------------------
    // leaf_decoder
    //   trait: dispatches a leaf `Type` to its dec_tau by category. The
    // primary is the "no dec_tau" case (a hard error if instantiated); the
    // four built-in specializations and the member surface cover every
    // decodable leaf. The category booleans are mutually exclusive, so at
    // most one specialization is viable.
    // forward declarations
    template<typename Type,
             bool     Member =
                 has_member_decode<Type>::value,
             bool     Bool =
                 std::is_same<Type, bool>::value,
             bool     Integral =
                 ( std::is_integral<Type>::value     &&
                   !std::is_same<Type, bool>::value  &&
                   ( sizeof(Type) <= 8 ) ),
             bool     Enum =
                 std::is_enum<Type>::value,
             bool     Float =
                 ( std::is_floating_point<Type>::value &&
                   ( ( sizeof(Type) == 4 ) ||
                     ( sizeof(Type) == 8 ) ) )>
    struct leaf_decoder;

    // leaf_decoder (the member surface)
    //   trait: the highest precedence: the type's own decode.
    template<typename Type,
             bool     B,
             bool     I,
             bool     E,
             bool     F>
    struct leaf_decoder<Type, true, B, I, E, F>
    {
        /**
         * @brief Reads the leaf with the type's own decode.
         *
         * @param[in,out] _reader  the reader.
         * @return what the type's decode returns.
         */
        static
        DDecodeResult<Type> read(
            DByteReader& _reader
        )
        {
            return clean_t<Type>::decode(_reader);
        }
    };

    // leaf_decoder (bool)
    //   trait: one byte, any nonzero byte `true`.
    template<typename Type,
             bool     I,
             bool     E,
             bool     F>
    struct leaf_decoder<Type, false, true, I, E, F>
    {
        /**
         * @brief Reads a bool from one byte.
         *
         * @param[in,out] _reader  the reader.
         * @return the value, or a failure if no byte is left.
         */
        static
        DDecodeResult<Type> read(
            DByteReader& _reader
        )
        {
            DByte b = 0;

            // no byte left
            if (!_reader.take(&b,
                              1))
            {
                return decode_failure<Type>();
            }

            return decode_success(static_cast<bool>(b != 0));
        }
    };

    // leaf_decoder (integral, non-bool)
    //   trait: the integral leaf at its natural width.
    template<typename Type,
             bool     E,
             bool     F>
    struct leaf_decoder<Type, false, false, true, E, F>
    {
        /**
         * @brief Reads an integral leaf.
         *
         * @param[in,out] _reader  the reader.
         * @return the value, or a failure if the bytes run out.
         */
        static
        DDecodeResult<Type> read(
            DByteReader& _reader
        )
        {
            return decode_integral_leaf<Type>(_reader);
        }
    };

    // leaf_decoder (enum)
    //   trait: an enumeration through its underlying type.
    template<typename Type,
             bool     F>
    struct leaf_decoder<Type, false, false, false, true, F>
    {
        /**
         * @brief Reads an enumeration through its underlying type.
         *
         * @param[in,out] _reader  the reader.
         * @return the value, or a failure if the bytes run out.
         */
        static
        DDecodeResult<Type> read(
            DByteReader& _reader
        )
        {
            using underlying_type =
                typename std::underlying_type<Type>::type;

            DDecodeResult<underlying_type> u =
                decode_integral_leaf<underlying_type>(_reader);

            // the underlying value did not read
            if (!u.m_ok)
            {
                return decode_failure<Type>();
            }

            return decode_success(static_cast<Type>(u.m_value));
        }
    };

    // leaf_decoder (floating, 4- or 8-byte)
    //   trait: a float or double from its bit pattern.
    template<typename Type>
    struct leaf_decoder<Type, false, false, false, false, true>
    {
        /**
         * @brief Reads a float or double.
         *
         * @param[in,out] _reader  the reader.
         * @return the value, or a failure if the bytes run out.
         */
        static
        DDecodeResult<Type> read(
            DByteReader& _reader
        )
        {
            return decode_floating_leaf<Type>(_reader);
        }
    };

NS_END  // internal


//==============================================================================
// 6.  THE LEAF DECODER
//==============================================================================

// 6.1    decode
//------------------------------------------------------------------------------
// 6.1.1
// decode (from a reader)
/**
 * @brief dec_tau for a leaf `Type`: reads one value of `Type` from the reader.
 *
 * @param[in,out] _reader  the reader.
 * @return the value, or a failure if it could not be read.
 *
 * `Type` is explicit, since the return type depends on it and there is no
 * value argument to deduce from.
 */
template<typename Type>
DDecodeResult<clean_t<Type>>
decode(
    DByteReader& _reader
)
{
    return internal::leaf_decoder<clean_t<Type>>::read(_reader);
}

// 6.1.2
// decode (from a byte string)
/**
 * @brief Reads one leaf `Type` from the front of a whole byte string.
 *
 * @param[in] _bytes  the bytes.
 * @return the value, or a failure if it could not be read.
 */
template<typename Type>
DDecodeResult<clean_t<Type>>
decode(
    const DByteString& _bytes
)
{
    DByteReader reader(_bytes);

    return decode<Type>(reader);
}


//==============================================================================
// 7.  LEAF DECODABILITY
//==============================================================================

NS_INTERNAL

    // 7.1    internal::decode_builtin_leaf_ok
    //--------------------------------------------------------------------------
    // decode_builtin_leaf_ok
    //   trait: whether `Type` is a built-in leaf of a fixed decodable width.
    // Gated on arithmetic-or-enum so sizeof is only ever applied to an object
    // type - a non-object leaf (in particular void, the "no element" type of
    // a non-container) selects the primary and reports false without a
    // sizeof.
    template<typename Type,
             bool = ( std::is_integral<Type>::value        ||
                      std::is_floating_point<Type>::value  ||
                      std::is_enum<Type>::value )>
    struct decode_builtin_leaf_ok : std::false_type
    {};

    // decode_builtin_leaf_ok (arithmetic or enum)
    //   trait: the widths this header reads.
    template<typename Type>
    struct decode_builtin_leaf_ok<Type, true>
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

// 7.2    is_leaf_decodable
//------------------------------------------------------------------------------
// is_leaf_decodable
//   trait: true iff `Type` has a leaf dec_tau in this header - a static member
// `decode`, or one of the built-in leaf families (bool, an <=8-byte integral,
// an enum, or a 4-/8-byte floating type).
template<typename Type>
struct is_leaf_decodable
    : std::integral_constant<bool,
          ( has_member_decode<clean_t<Type>>::value ||
            internal::decode_builtin_leaf_ok<clean_t<Type>>::value )>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_leaf_decodable)

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_BINARY_DECODE_HPP
