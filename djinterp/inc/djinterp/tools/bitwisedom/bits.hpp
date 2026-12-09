/*******************************************************************************
* djinterp [cpp][tools]                                                 bits.hpp
*
* Bits within a width: masks, runs, rotations, encodings and integer text.
*   Most of what is here works on a value held in the low _width bits of a
* 64-bit unsigned integer, the widest a C or C++ integer literal can spell.
* Bits above the width are ignored on the way in and zero on the way out.
*   A sheet may be wider than any integer - a bitmap of features, a set of
* hundreds of flags - up to MAX_WIDTH bits, and its values are `wide`: as
* many 64-bit words as the highest set bit needs. The same movements,
* arithmetic and text work on them, and C holds them as arrays of words.
*   ENCODINGS are how a field holds a signed number: plain unsigned, two's
* complement, ones' complement, sign and magnitude, or offset binary with a
* bias. Each has a range, and encode() says whether a value fits it while
* still producing the bits the value wraps to.
*   LEVELS. The floor is C++17, as it is for uxoxo, which the application
* stands on: below it the file is empty rather than an error.
*
* HOW TO USE
* ----------
*   Give each call a value and the width it lives in: range_mask and range_of
* for masks, shift_left, rotate_left, reverse_bits and their kin to move bits,
* encode and decode for a signed field, format_hex and its kin and parse_integer
* for text. A sheet wider than 64 bits holds its values as `wide`, whose calls
* and parse_wide do the same.
*
* OPTIONS
* -------
*   The width, the encoding and its bias, the radix, and the digit grouping of
* each call's text, all given at the call; nothing is kept between calls.
*
* CONFIGURATION
* -------------
*   None of its own: MAX_WIDTH is how wide a sheet may be. None of its own.
* Below C++17 the file is empty rather than an error
* (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of bitwisedom's is.
*
*
* path:      /inc/djinterp/tools/bitwisedom/bits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.10.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WIDTHS AND MASKS
    ----------------
    1.  Types and limits
         1.  DU64 / DI64
         2.  INTEGER_WIDTH / MAX_WIDTH
    2.  Masks and runs
    3.  Movement within a width
    4.  Values wider than an integer
         1.  DWide
2.  ENCODINGS
    ---------
    1.  encoding
         1.  DEncoding
         2.  ENCODING_COUNT
    2.  Range, encode, decode
         1.  DValueRange
3.  INTEGER TEXT
    ------------
    1.  Formatting
    2.  Parsing
         1.  DParsedInteger
         2.  DParsedWide
*/

#ifndef DJINTERP_TOOLS_BITWISEDOM_BITS_HPP
#define DJINTERP_TOOLS_BITWISEDOM_BITS_HPP 1

// FLOOR: below C++17 this file is empty, rather than an error.
#include "djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>       // std::string
#include <string_view>  // std::string_view
#include <vector>       // std::vector
// djinterp
#include "djinterp/cpp/djinterp.hpp"  // framework root
// re_std
#include "re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t, re_std::int64_t


namespace bitwisedom
{


//==============================================================================
// 1.  WIDTHS AND MASKS
//==============================================================================


// 1.1    Types and limits
//------------------------------------------------------------------------------
// 1.1.1
// DU64 / DI64
//   type: the unsigned and signed carriers of every value bitwisedom handles.
using DU64 = re_std::uint64_t;
using DI64 = re_std::int64_t;

// 1.1.2
// INTEGER_WIDTH / MAX_WIDTH
//   constants: the widest C integer, in bits - the widest value the
// functions on DU64 take - and the widest sheet.
const int INTEGER_WIDTH = 64;
const int MAX_WIDTH     = 65536;

/**
 * @brief Whether a sheet of a width is wider than an integer.
 *
 * @param[in] _width  the width, in bits.
 * @return `true` if its values are sets of bits, which C holds as arrays.
 */
inline
bool
is_wide(
    int _width
)
{
    return (_width > INTEGER_WIDTH);
}

// 1.2    Masks and runs
//------------------------------------------------------------------------------
/**
 * @brief Makes a mask of the low bits of a width.
 *
 * @note Masks are pure, and none allocates; widths outside [0, 64] are clamped
 *       to it.
 *
 * @param[in] _width  the width, clamped to [0, 64].
 * @return the mask; 64 is all ones.
 */
D_NODISCARD
DU64
width_mask(
    int _width
);

/**
 * @brief Makes a mask of a range of bits.
 *
 * @param[in] _lsb    its lowest bit.
 * @param[in] _width  its width, clamped to [0, 64].
 * @return the mask; nothing for a range that starts below 0 or past the top, or
 *         has no width.
 */
D_NODISCARD
DU64
range_mask(
    int _lsb,
    int _width
);

/**
 * @brief Counts the bits set.
 *
 * @param[in] _value  the value.
 * @return how many are set.
 */
D_NODISCARD
int
bit_count(
    DU64 _value
);

/**
 * @brief Finds the lowest bit set.
 *
 * @param[in] _value  the value.
 * @return its index; -1 for zero.
 */
D_NODISCARD
int
lowest_set(
    DU64 _value
);

/**
 * @brief Finds the highest bit set.
 *
 * @param[in] _value  the value.
 * @return its index; -1 for zero.
 */
D_NODISCARD
int
highest_set(
    DU64 _value
);

/**
 * @brief Whether the set bits of a value form one unbroken run.
 *
 * @param[in]  _value  the value; zero is not a run.
 * @param[out] _lsb    the run's lowest bit, when it is one.
 * @param[out] _width  the run's length, when it is one.
 * @return `true` if _value is a single run of ones, `false` otherwise.
 */
D_NODISCARD
bool
is_run(
    DU64 _value,
    int& _lsb,
    int& _width
);

// 1.3    Movement within a width
//------------------------------------------------------------------------------
/**
 * @brief Rotates a value left within a width.
 *
 * @param[in] _value  the value.
 * @param[in] _count  how far, either sign.
 * @param[in] _width  the width.
 * @return a value in the low `_width` bits.
 */
D_NODISCARD
DU64
rotate_left(
    DU64 _value,
    int  _count,
    int  _width
);

/**
 * @brief Rotates a value right within a width.
 *
 * @param[in] _value  the value.
 * @param[in] _count  how far, either sign.
 * @param[in] _width  the width.
 * @return a value in the low `_width` bits.
 */
D_NODISCARD
DU64
rotate_right(
    DU64 _value,
    int  _count,
    int  _width
);

/**
 * @brief Reverses the bits of a width: bit i moves to width - 1 - i.
 *
 * @param[in] _value  the value.
 * @param[in] _width  the width.
 * @return a value in the low `_width` bits.
 */
D_NODISCARD
DU64
reverse_bits(
    DU64 _value,
    int  _width
);

/**
 * @brief Reverses the bytes of a width.
 *
 * @note A width that is not a whole number of bytes is treated as the bytes
 *       that cover it, the top byte's missing bits zeros; the result is cut
 *       back to the width, so the bits that were padding fall away.
 *
 * @param[in] _value  the value.
 * @param[in] _width  the width.
 * @return a value in the low `_width` bits.
 */
D_NODISCARD
DU64
reverse_bytes(
    DU64 _value,
    int  _width
);

/**
 * @brief Reads a value of a width as signed, its top bit the sign.
 *
 * @param[in] _value  the value.
 * @param[in] _width  the width.
 * @return the number: the value less 2^width where its top bit is set.
 */
D_NODISCARD
DI64
sign_extend(
    DU64 _value,
    int  _width
);

// 1.4    Values wider than an integer
//------------------------------------------------------------------------------
// 1.4.1
// DWide
//   class: a set of bits, as many 64-bit words as its highest bit needs -
// bit n is bit n % 64 of word n / 64. It has no width of its own: the
// functions that move or count within a width take one, as the DU64 ones
// do. A DU64 converts to a DWide implicitly, so a narrow value is a wide one.
class DWide
{
public:
    DWide() = default;

    /**
     * @brief Makes a wide value of a narrow one: the conversion is implicit.
     *
     * @param[in] _low  the narrow value.
     */
    DWide(
        DU64 _low
    );

    /**
     * @brief Makes a value of one bit.
     *
     * @param[in] _index  the bit.
     * @return the value; zero for a bit past the widest sheet.
     */
    D_NODISCARD
    static
    DWide bit(
        int _index
    );

    /**
     * @brief Makes a value of a run of bits.
     *
     * @param[in] _lsb    the run's lowest bit.
     * @param[in] _width  its width.
     * @return the value, the run held to the widest sheet.
     */
    D_NODISCARD
    static
    DWide run(
        int _lsb,
        int _width
    );

    /**
     * @brief Reads a bit.
     *
     * @param[in] _index  the bit.
     * @return whether it is set; an index out of range reads as clear.
     */
    D_NODISCARD
    bool test(
        int _index
    ) const;

    /**
     * @brief Sets or clears a bit.
     *
     * @note Words are added only to set a bit, and the top ones dropped once
     *       clear, so a value stays as short as it can.
     *
     * @param[in] _index  the bit; one out of range is not set.
     * @param[in] _on     whether it is set.
     */
    void set(
        int  _index,
        bool _on = true
    );

    /**
     * @brief Reads a word: word 0 holds bits 0..63.
     *
     * @param[in] _index  the word.
     * @return the word; zero past the last.
     */
    D_NODISCARD
    DU64 word(
        int _index
    ) const;

    /**
     * @brief Reads the first word, bits 0..63.
     *
     * @return the word.
     */
    D_NODISCARD
    DU64 low() const;

    /**
     * @brief Says how many words the value has.
     *
     * @return how many: none for zero.
     */
    D_NODISCARD
    int words() const;

    /**
     * @brief Reads a field of up to 64 bits as an integer.
     *
     * @param[in] _lsb    its lowest bit.
     * @param[in] _width  its width, up to 64.
     * @return the field.
     */
    D_NODISCARD
    DU64 field(
        int _lsb,
        int _width
    ) const;

    /**
     * @brief Writes a field of up to 64 bits from an integer.
     *
     * @note A field reaching past the widest sheet is not written; its part
     *       past the last word is dropped.
     *
     * @param[in] _lsb    its lowest bit.
     * @param[in] _width  its width, up to 64.
     * @param[in] _bits   the field.
     */
    void put(
        int  _lsb,
        int  _width,
        DU64 _bits
    );

    /**
     * @brief Reads any run of bits, moved down to bit 0.
     *
     * @param[in] _lsb    its lowest bit.
     * @param[in] _width  its width.
     * @return the run, as a wide value.
     */
    D_NODISCARD
    DWide slice(
        int _lsb,
        int _width
    ) const;

    /**
     * @brief Says whether any bit is set.
     *
     * @return whether one is.
     */
    D_NODISCARD
    bool any() const;

    /**
     * @brief Counts the bits set.
     *
     * @return how many are set.
     */
    D_NODISCARD
    int count() const;

    /**
     * @brief Finds the lowest bit set.
     *
     * @return its index; -1 when none is.
     */
    D_NODISCARD
    int lowest() const;

    /**
     * @brief Finds the highest bit set.
     *
     * @return its index; -1 when none is.
     */
    D_NODISCARD
    int highest() const;

    /**
     * @brief Finds the next bit set, from a bit on.
     *
     * @param[in] _from  the first bit looked at.
     * @return its index; -1 past the last.
     */
    D_NODISCARD
    int next(
        int _from
    ) const;

    /**
     * @brief Says whether every set bit lies below a width.
     *
     * @param[in] _width  the width.
     * @return whether it does.
     */
    D_NODISCARD
    bool fits(
        int _width
    ) const;

    /**
     * @brief Clears the bits at and above a width.
     *
     * @param[in] _width  the width.
     */
    void trim(
        int _width
    );

    /**
     * @brief Ors another value in.
     *
     * @param[in] _other  the other value.
     * @return *this.
     */
    DWide& operator|=(
        const DWide& _other
    );

    /**
     * @brief Ands another value in.
     *
     * @param[in] _other  the other value.
     * @return *this.
     */
    DWide& operator&=(
        const DWide& _other
    );

    /**
     * @brief Xors another value in.
     *
     * @param[in] _other  the other value.
     * @return *this.
     */
    DWide& operator^=(
        const DWide& _other
    );

    /**
     * @brief Says whether two values are equal.
     *
     * @param[in] _other  the other value.
     * @return whether they are.
     */
    D_NODISCARD
    bool operator==(
        const DWide& _other
    ) const;

    /**
     * @brief Says whether two values differ.
     *
     * @param[in] _other  the other value.
     * @return whether they do.
     */
    D_NODISCARD
    bool operator!=(
        const DWide& _other
    ) const;

private:
    /**
     * @brief Drops zero words from the top, so a value has one way to be
     *        written.
     */
    void m_normalize();

    std::vector<DU64> m_words;   // never a zero word at the top
};

/**
 * @brief Ors two values.
 *
 * @param[in] _a  one, copied.
 * @param[in] _b  the other.
 * @return the result.
 */
D_NODISCARD
DWide
operator|(
    DWide        _a,
    const DWide& _b
);

/**
 * @brief Ands two values.
 *
 * @param[in] _a  one, copied.
 * @param[in] _b  the other.
 * @return the result.
 */
D_NODISCARD
DWide
operator&(
    DWide        _a,
    const DWide& _b
);

/**
 * @brief Xors two values.
 *
 * @param[in] _a  one, copied.
 * @param[in] _b  the other.
 * @return the result.
 */
D_NODISCARD
DWide
operator^(
    DWide        _a,
    const DWide& _b
);

/**
 * @brief Complements a value within a width.
 *
 * @note Each of these takes and returns a value whose set bits lie below
 *       `_width`.
 *
 * @param[in] _value  the value.
 * @param[in] _width  the width; set bits lie below it.
 * @return the complement, below the width.
 */
D_NODISCARD
DWide
complement(
    const DWide& _value,
    int          _width
);

/**
 * @brief Shifts a value left within a width.
 *
 * @param[in] _value  the value.
 * @param[in] _count  how far.
 * @param[in] _width  the width; set bits lie below it.
 * @return the result, below the width.
 */
D_NODISCARD
DWide
shift_left(
    const DWide& _value,
    int          _count,
    int          _width
);

/**
 * @brief Shifts a value right.
 *
 * @param[in] _value  the value.
 * @param[in] _count  how far; 0 or less is the value, or a shift left.
 * @return the result.
 */
D_NODISCARD
DWide
shift_right(
    const DWide& _value,
    int          _count
);

/**
 * @brief Rotates a value left within a width.
 *
 * @param[in] _value  the value.
 * @param[in] _count  how far.
 * @param[in] _width  the width; set bits lie below it.
 * @return the result, below the width.
 */
D_NODISCARD
DWide
rotate_left(
    const DWide& _value,
    int          _count,
    int          _width
);

/**
 * @brief Rotates a value right within a width.
 *
 * @param[in] _value  the value.
 * @param[in] _count  how far.
 * @param[in] _width  the width; set bits lie below it.
 * @return the result, below the width.
 */
D_NODISCARD
DWide
rotate_right(
    const DWide& _value,
    int          _count,
    int          _width
);

/**
 * @brief Reverses the bits of a width: bit i moves to width - 1 - i.
 *
 * @param[in] _value  the value.
 * @param[in] _width  the width; set bits lie below it.
 * @return the result, below the width.
 */
D_NODISCARD
DWide
reverse_bits(
    const DWide& _value,
    int          _width
);

/**
 * @brief Reverses the bytes of a width, last first, as the u64 version moves
 *        them.
 *
 * @param[in] _value  the value.
 * @param[in] _width  the width; set bits lie below it.
 * @return the result, below the width.
 */
D_NODISCARD
DWide
reverse_bytes(
    const DWide& _value,
    int          _width
);

/**
 * @brief Adds two values within a width.
 *
 * @param[in] _a      one.
 * @param[in] _b      the other.
 * @param[in] _width  the width; set bits lie below it.
 * @return the sum, held to the width.
 */
D_NODISCARD
DWide
add(
    const DWide& _a,
    const DWide& _b,
    int          _width
);

/**
 * @brief Subtracts one value from another within a width: two's complement
 *        subtraction.
 *
 * @param[in] _a      the value.
 * @param[in] _b      what is taken from it.
 * @param[in] _width  the width; set bits lie below it.
 * @return the difference, held to the width.
 */
D_NODISCARD
DWide
subtract(
    const DWide& _a,
    const DWide& _b,
    int          _width
);

/**
 * @brief Negates a value within a width: 0 - value.
 *
 * @param[in] _value  the value.
 * @param[in] _width  the width; set bits lie below it.
 * @return the result, held to the width.
 */
D_NODISCARD
DWide
negate(
    const DWide& _value,
    int          _width
);

/**
 * @brief Multiplies a value by a 64-bit factor within a width.
 *
 * @param[in] _value  the value.
 * @param[in] _by     the factor.
 * @param[in] _width  the width; set bits lie below it.
 * @return the product, held to the width.
 */
D_NODISCARD
DWide
multiply(
    const DWide& _value,
    DU64         _by,
    int          _width
);

/**
 * @brief Takes a signed number as the bits of its two's complement in a width.
 *
 * @param[in] _value  the number.
 * @param[in] _width  the width.
 * @return the bits: a non-negative value as it is; a negative one with every
 *         bit of the width above it set, as the sign extends.
 */
D_NODISCARD
DWide
widen_signed(
    DI64 _value,
    int  _width
);

/**
 * @brief Whether the set bits of a wide value form one unbroken run.
 *
 * @param[in]  _value  the value; zero is not a run.
 * @param[out] _lsb    the run's lowest bit, when it is one.
 * @param[out] _width  the run's length, when it is one.
 * @return `true` if _value is a single run of ones, `false` otherwise.
 */
D_NODISCARD
bool
is_run(
    const DWide& _value,
    int&         _lsb,
    int&         _width
);


//==============================================================================
// 2.  ENCODINGS
//==============================================================================


// 2.1    encoding
//------------------------------------------------------------------------------
// 2.1.1
// DEncoding
//   enum: how a field's bits hold a number.
enum class DEncoding : int
{
    unsigned_binary = 0,
    twos_complement,
    ones_complement,
    sign_magnitude,
    offset_binary
};

// 2.1.2
// ENCODING_COUNT
//   constant: how many encodings there are.
const int ENCODING_COUNT = 5;

// 2.2    Range, encode, decode
//------------------------------------------------------------------------------
// 2.2.1
// DValueRange
//   struct: the smallest and largest number an encoding holds in a width.
struct DValueRange
{
    DI64 low  = 0;
    DI64 high = 0;
};

/**
 * @brief Names an encoding, as the window shows it.
 *
 * @param[in] _encoding  the encoding.
 * @return the name.
 */
D_NODISCARD
const char*
encoding_name(
    DEncoding _encoding
);

/**
 * @brief Says the default bias of offset binary in a width: excess-2^(n-1).
 *
 * @param[in] _width  the width.
 * @return the bias; 0 for a width of 0, or past 63, which has none that fits.
 */
D_NODISCARD
DI64
default_bias(
    int _width
);

/**
 * @brief Says the smallest and largest number an encoding holds in a width.
 *
 * @param[in] _encoding  the encoding.
 * @param[in] _width     the width.
 * @param[in] _bias      the bias, for offset binary.
 * @return the range; at a width of 64, unsigned stops at the i64 maximum.
 */
D_NODISCARD
DValueRange
range_of(
    DEncoding _encoding,
    int       _width,
    DI64      _bias
);

/**
 * @brief Encodes a number into a field's bits.
 *
 * @param[in]  _encoding  how the field holds numbers.
 * @param[in]  _width     the field's width in bits.
 * @param[in]  _bias      the bias, for offset binary; ignored otherwise.
 * @param[in]  _value     the number to encode.
 * @param[out] _bits      the field's bits: _value's encoding when it fits,
 *                        and the bits it wraps to when it does not.
 * @return `true` if _value lies in the encoding's range, `false` otherwise.
 */
D_NODISCARD
bool
encode(
    DEncoding _encoding,
    int       _width,
    DI64      _bias,
    DI64      _value,
    DU64&     _bits
);

/**
 * @brief Reads bits as an encoding writes a number.
 *
 * @param[in] _encoding  the encoding.
 * @param[in] _width     the width.
 * @param[in] _bias      the bias, for offset binary.
 * @param[in] _bits      the bits, held to the width.
 * @return the number; 0 for no width.
 */
D_NODISCARD
DI64
decode(
    DEncoding _encoding,
    int       _width,
    DI64      _bias,
    DU64      _bits
);


//==============================================================================
// 3.  INTEGER TEXT
//==============================================================================


// 3.1    Formatting
//------------------------------------------------------------------------------
/**
 * @brief Writes a value's hexadecimal digits, with no prefix or suffix.
 *
 * @param[in] _value   the value.
 * @param[in] _digits  the least count of digits, padded with zeros.
 * @param[in] _upper   whether the letters are upper case.
 * @return the digits: at least one.
 */
D_NODISCARD
std::string
format_hex(
    DU64 _value,
    int  _digits,
    bool _upper
);

/**
 * @brief Writes a value's octal digits, with no prefix or suffix.
 *
 * @param[in] _value  the value.
 * @return the digits: at least one.
 */
D_NODISCARD
std::string
format_oct(
    DU64 _value
);

/**
 * @brief Writes a value's decimal digits.
 *
 * @param[in] _value  the value.
 * @return the digits: at least one.
 */
D_NODISCARD
std::string
format_dec(
    DU64 _value
);

/**
 * @brief Writes a signed number in decimal.
 *
 * @param[in] _value  the number.
 * @return the text; the most negative value too.
 */
D_NODISCARD
std::string
format_signed(
    DI64 _value
);

/**
 * @brief Groups digits with spaces from the right, for display only.
 *
 * @note The caller passes digits only, without a base prefix, so these spaces
 *       never enter a C literal or a number a file keeps.
 *
 * @param[in] _digits  the digits, with no prefix.
 * @param[in] _group   how many in a group.
 * @return the digits grouped, a short group first.
 */
D_NODISCARD
std::string
group_digits(
    std::string_view _digits,
    int              _group
);

/**
 * @brief Writes every bit of a width, the most significant first.
 *
 * @param[in] _value      the value.
 * @param[in] _width      the width; 0 is one digit.
 * @param[in] _group      how many digits a separator follows, counted from the
 *                        least significant end; 0 for none.
 * @param[in] _separator  the separator; '\\0' for none.
 * @return the digits, with no separator at either end.
 */
D_NODISCARD
std::string
format_bin(
    DU64 _value,
    int  _width,
    int  _group,
    char _separator
);

/**
 * @brief Writes a wide value's hexadecimal digits, with no prefix or suffix.
 *
 * @param[in] _value   the value.
 * @param[in] _digits  the least count of digits, padded with zeros.
 * @param[in] _upper   whether the letters are upper case.
 * @return the digits: as many as the value needs, at least one.
 */
D_NODISCARD
std::string
format_hex(
    const DWide& _value,
    int          _digits,
    bool         _upper
);

/**
 * @brief A set of bits as its runs, for a person to read.
 *
 * @param[in] _value  the bits.
 * @param[in] _most   how many runs to name before saying how many more.
 * @return "no bits", "bit 5", or "bits 4..7, 12 and 30..31", lowest first;
 *         past _most runs, "and 3 more runs".
 */
D_NODISCARD
std::string
runs_text(
    const DWide& _value,
    int          _most
);

// 3.2    Parsing
//------------------------------------------------------------------------------
// 3.2.1
// DParsedInteger
//   struct: what came of reading an integer from text. `value` is the
// number's 64-bit pattern: a negative number is held as two's complement.
struct DParsedInteger
{
    bool        ok       = false;
    DU64        value    = 0;
    bool        negative = false;
    std::string error;
};

/**
 * @brief Reads an integer as C spells one, more forgivingly.
 *
 * @note Accepts an optional sign; `0x`, `0b`, `0o` and a leading `0`
 *       (octal, as in C); `'` and `_` between digits; and the suffixes `u`,
 *       `l`, `ul`, `ll` and `ull` in either case, which it ignores.
 *
 * @param[in] _text  the text, with surrounding blanks allowed.
 * @return the value, or `ok == false` and why: no digits, a digit the base
 *         lacks, or a value beyond 64 bits.
 */
D_NODISCARD
DParsedInteger
parse_integer(
    std::string_view _text
);

// 3.2.2
// DParsedWide
//   struct: what came of reading a number of any width from text. A
// negative number is held as its 64-bit two's complement, and so is no
// wider than 64 bits.
struct DParsedWide
{
    bool        ok       = false;
    DWide       value;
    bool        negative = false;
    std::string error;
};

/**
 * @brief Reads a number as parse_integer does, of any width up to
 *        MAX_WIDTH bits.
 *
 * @param[in] _text  the text, with surrounding blanks allowed.
 * @return the value, or `ok == false` and why.
 */
D_NODISCARD
DParsedWide
parse_wide(
    std::string_view _text
);


}  // namespace bitwisedom


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // DJINTERP_TOOLS_BITWISEDOM_BITS_HPP
