/*******************************************************************************
* djinterp [tools]                                                      bits.cpp
*
* Bits within a width: the definitions behind bits.hpp.
*   All arithmetic is unsigned, so a 64-bit width never shifts by 64 or
* overflows a signed integer; a signed result is formed only at the end, from
* a value already known to fit.
*   A wide value keeps its words without a zero word at the top, so two equal
* sets of bits are equal vectors, and a narrow value is one word or none.
* Its arithmetic goes a word at a time with the carry beside it; its product
* with an integer builds each 128-bit partial product from 32-bit halves,
* which every compiler has.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/tools/bitwisedom/bits.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/bitwisedom/bits.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>    // std::max, std::min
#include <cctype>       // std::isspace, std::tolower
#include <cstddef>      // std::size_t
#include <string>       // std::string
#include <string_view>  // std::string_view
#include <vector>       // std::vector
// re_std
#include "../../../../inc/re_std/cpp/bit/countl_zero.hpp"  // re_std::countl_zero
#include "../../../../inc/re_std/cpp/bit/countr_zero.hpp"  // re_std::countr_zero
#include "../../../../inc/re_std/cpp/bit/popcount.hpp"  // re_std::popcount


namespace bitwisedom
{

namespace
{


//==============================================================================
// 1.  HELPERS
//==============================================================================

/**
 * @brief Holds a width to [0, INTEGER_WIDTH], for the functions on u64.
 *
 * @param[in] _width  the width.
 * @return the width.
 *
 * a width held to [0, INTEGER_WIDTH]: the functions on u64.
 */
int
clamp_width(
    int _width
)
{
    // below 0: none
    if (_width < 0)
    {
        return 0;
    }

    return (_width > INTEGER_WIDTH) ? INTEGER_WIDTH
                                    : _width;
}

/**
 * @brief Holds a width to [0, MAX_WIDTH], for the functions on wide values.
 *
 * @param[in] _width  the width.
 * @return the width.
 *
 * a width held to [0, MAX_WIDTH]: the functions on wide values.
 */
int
clamp_wide(
    int _width
)
{
    return std::max(0,
                    std::min(_width,
                             MAX_WIDTH));
}

// WORD
//   constant: the bits in one of a wide value's words.
const int WORD = 64;

/**
 * @brief Multiplies two words into a 128-bit product.
 *
 * @param[in]  _a     one word.
 * @param[in]  _b     the other.
 * @param[out] _high  receives the product's high word.
 * @param[out] _low   receives its low word.
 *
 * The 128-bit product of two words, as a high and a low word, from 32-bit
 * halves: a * b = (ah * 2^32 + al) * (bh * 2^32 + bl).
 */
void
multiply_word(
    DU64  _a,
    DU64  _b,
    DU64& _high,
    DU64& _low
)
{
    const DU64 al = _a & 0xFFFFFFFFu;
    const DU64 ah = _a >> 32;
    const DU64 bl = _b & 0xFFFFFFFFu;
    const DU64 bh = _b >> 32;

    const DU64 ll = al * bl;
    const DU64 lh = al * bh;
    const DU64 hl = ah * bl;
    const DU64 hh = ah * bh;

    // the middle terms, with what carries out of the low word
    const DU64 middle = (ll >> 32) + (lh & 0xFFFFFFFFu) + (hl & 0xFFFFFFFFu);

    _low  = (middle << 32) | (ll & 0xFFFFFFFFu);
    _high = hh + (lh >> 32) + (hl >> 32) + (middle >> 32);

    return;
}

/**
 * @brief Says the value of one digit character in any base up to 16.
 *
 * @param[in] _character  the character.
 * @return the value, or -1.
 *
 * the value of one digit character in any base up to 16, or -1.
 */
int
digit_value(
    char _character
)
{
    // a decimal digit
    if ( (_character >= '0') &&
         (_character <= '9') )
    {
        return _character - '0';
    }

    const char lower =
        static_cast<char>(std::tolower(static_cast<unsigned char>(_character)));

    // a hex letter, in either case
    if ( (lower >= 'a') &&
         (lower <= 'f') )
    {
        return lower - 'a' + 10;
    }

    return -1;
}

/**
 * @brief Whether a text is a C integer suffix this reader accepts and passes
 *        over.
 *
 * @param[in] _text  the text after a number's digits, to its end.
 * @return `true` for u, l, ul, lu, ll, ull or llu, in any case.
 */
bool
is_suffix(
    std::string_view _text
)
{
    std::string lower;

    // each character, in lower case
    for (char each : _text)
    {
        lower += static_cast<char>(
            std::tolower(static_cast<unsigned char>(each)));
    }

    return ( (lower == "u")    ||
             (lower == "l")    ||
             (lower == "ul")   ||
             (lower == "lu")   ||
             (lower == "ll")   ||
             (lower == "ull")  ||
             (lower == "llu") );
}

}  // anonymous namespace


//==============================================================================
// 2.  MASKS AND RUNS
//==============================================================================

/*
width_mask
  A shift of a full width would be undefined, so 64 is all ones by itself.
*/
DU64
width_mask(
    int _width
)
{
    const int width = clamp_width(_width);

    return (width >= INTEGER_WIDTH) ? ~DU64(0)
                                    : ((DU64(1) << width) - 1u);
}

/*
range_mask
  width_mask shifted up to the low bit. The ranges that hold nothing return
before the shift, which past the top would be undefined.
*/
DU64
range_mask(
    int _lsb,
    int _width
)
{
    // a range starting past the top holds no bits
    if ( (_lsb < 0)               ||
         (_lsb >= INTEGER_WIDTH)  ||
         (_width <= 0) )
    {
        return 0;
    }

    return width_mask(_width) << _lsb;
}

/*
bit_count
  The standard's popcount, through re_std.
*/
int
bit_count(
    DU64 _value
)
{
    return re_std::popcount(_value);
}

/*
lowest_set
  The trailing zeros, through re_std; zero has none set.
*/
int
lowest_set(
    DU64 _value
)
{
    return (_value == 0) ? -1
                         : re_std::countr_zero(_value);
}

/*
highest_set
  From the leading zeros, through re_std; zero has none set.
*/
int
highest_set(
    DU64 _value
)
{
    return (_value == 0) ? -1
                         : (INTEGER_WIDTH - 1 - re_std::countl_zero(_value));
}

/*
is_run
  A run of ones shifted down to bit zero is one less than a power of two, so
adding one to it leaves a single bit; anything else leaves more.
*/
bool
is_run(
    DU64 _value,
    int& _lsb,
    int& _width
)
{
    // zero: no run
    if (_value == 0)
    {
        return false;
    }

    const int  low     = lowest_set(_value);
    const DU64 shifted = _value >> low;

    // all ones to the top is a run that the +1 test would overflow
    if (shifted == ~DU64(0) >> low)
    {
        _lsb   = low;
        _width = INTEGER_WIDTH - low;

        return true;
    }

    // a gap among the bits
    if ((shifted & (shifted + 1u)) != 0)
    {
        return false;
    }

    _lsb   = low;
    _width = bit_count(_value);

    return true;
}


//==============================================================================
// 3.  MOVEMENT
//==============================================================================

/*
rotate_left
  The value held to the width and the count brought into [0, width), either
sign; then the two shifted parts, held to the width again.
*/
DU64
rotate_left(
    DU64 _value,
    int  _count,
    int  _width
)
{
    const int width = clamp_width(_width);

    // nothing to rotate in a width of nothing
    if (width == 0)
    {
        return 0;
    }

    const DU64 value = _value & width_mask(width);
    const int  count = ((_count % width) + width) % width;

    // a whole turn
    if (count == 0)
    {
        return value;
    }

    return ( (value << count) |
             (value >> (width - count)) ) & width_mask(width);
}

/*
rotate_right
  A rotation left by the rest of the width.
*/
DU64
rotate_right(
    DU64 _value,
    int  _count,
    int  _width
)
{
    const int width = clamp_width(_width);

    // nothing to rotate in a width of nothing
    if (width == 0)
    {
        return 0;
    }

    return rotate_left(_value,
                       width - (((_count % width) + width) % width),
                       width);
}

/*
reverse_bits
  Bit by bit: each set bit i moves to width - 1 - i.
*/
DU64
reverse_bits(
    DU64 _value,
    int  _width
)
{
    const int width  = clamp_width(_width);
    DU64      result = 0;

    // bit i moves to bit width-1-i
    for (int i = 0; i < width; ++i)
    {
        // a set bit
        if (((_value >> i) & 1u) != 0)
        {
            result |= DU64(1) << (width - 1 - i);
        }
    }

    return result;
}

/*
reverse_bytes
  The value masked to the width; each byte of the bytes that cover it moved to
its mirror place; and the result masked again.
*/
DU64
reverse_bytes(
    DU64 _value,
    int  _width
)
{
    const int  width  = clamp_width(_width);
    const int  bytes  = (width + 7) / 8;
    const DU64 value  = _value & width_mask(width);
    DU64       result = 0;

    // each byte, last first
    for (int i = 0; i < bytes; ++i)
    {
        const DU64 byte = (value >> (8 * i)) & 0xFFu;

        result |= byte << (8 * (bytes - 1 - i));
    }

    return result & width_mask(width);
}

/*
sign_extend
  The value held to the width; with its top bit set, it is that less 2^width,
worked out as a magnitude so nothing overflows. The most negative 64-bit number
has no positive magnitude, and is given whole.
*/
DI64
sign_extend(
    DU64 _value,
    int  _width
)
{
    const int width = clamp_width(_width);

    // a width of nothing holds zero
    if (width == 0)
    {
        return 0;
    }

    const DU64 value = _value & width_mask(width);
    const DU64 sign  = DU64(1) << (width - 1);

    // the sign bit set: the value less 2^width, done without overflow
    if ((value & sign) != 0)
    {
        const DU64 magnitude = (~value & width_mask(width)) + 1u;

        return (magnitude == (DU64(1) << 63))
                   ? static_cast<DI64>(-9223372036854775807LL - 1)
                   : -static_cast<DI64>(magnitude);
    }

    return static_cast<DI64>(value);
}


//==============================================================================
// 4.  WIDE VALUES
//==============================================================================

/*
DWide::DWide
  No words for zero, so equal values have equal words.
*/
DWide::DWide(
    DU64 _low
)
{
    // zero: no words
    if (_low != 0)
    {
        m_words.push_back(_low);
    }
}

/*
DWide::bit
  set on an empty value.
*/
DWide DWide::bit(
    int _index
)
{
    DWide out;
    out.set(_index,
            true);

    return out;
}

/*
DWide::run
  Whole words at once, and the ends a bit at a time; the run is held to the
widest sheet.
*/
DWide DWide::run(
    int _lsb,
    int _width
)
{
    DWide     out;
    const int low  = std::max(0,
                              _lsb);
    const int high = clamp_wide(_lsb + _width);

    // a run with no bits
    if (high <= low)
    {
        return out;
    }

    out.m_words.assign(static_cast<std::size_t>((high + WORD - 1) / WORD),
                       0);

    // whole words at once, and the ends a bit at a time
    for (int i = low; i < high; )
    {
        // a word wholly in the run
        if ( ((i % WORD) == 0) &&
             (i + WORD <= high) )
        {
            out.m_words[static_cast<std::size_t>(i / WORD)] = ~DU64(0);

            i += WORD;
        }
        else
        {
            out.m_words[static_cast<std::size_t>(i / WORD)] |=
                DU64(1) << (i % WORD);
            ++i;
        }
    }

    out.m_normalize();

    return out;
}

/*
DWide::test
  The bit's word and its place in it; a bit past the words is clear.
*/
bool DWide::test(
    int _index
) const
{
    // a negative index
    if (_index < 0)
    {
        return false;
    }

    return ((word(_index / WORD) >> (_index % WORD)) & 1u) != 0;
}

/*
DWide::set
  Words are added only to set a bit, and the top ones dropped once clear, so a
value stays as short as it can.
*/
void DWide::set(
    int  _index,
    bool _on
)
{
    // an index outside the widest sheet
    if ( (_index < 0) ||
         (_index >= MAX_WIDTH) )
    {
        return;
    }

    const std::size_t at  = static_cast<std::size_t>(_index / WORD);
    const DU64        one = DU64(1) << (_index % WORD);

    // a bit set: words added if it is past them
    if (_on)
    {
        // past the words
        if (at >= m_words.size())
        {
            m_words.resize(at + 1,
                           0);
        }

        m_words[at] |= one;
    }
    else if (at < m_words.size())
    {
        m_words[at] &= ~one;
        m_normalize();
    }

    return;
}

/*
DWide::word
  A word past the value's own is zero.
*/
DU64 DWide::word(
    int _index
) const
{
    return ( (_index >= 0) &&
             (static_cast<std::size_t>(_index) < m_words.size()) )
               ? m_words[static_cast<std::size_t>(_index)]
               : 0;
}

/*
DWide::low
  word(0), which reads 0 for a value with no words.
*/
DU64 DWide::low() const
{
    return word(0);
}

/*
DWide::words
  The words the value has: none for zero.
*/
int DWide::words() const
{
    return static_cast<int>(m_words.size());
}

/*
DWide::field
  The field from the word it starts in, and what runs on into the next, held to
its width.
*/
DU64 DWide::field(
    int _lsb,
    int _width
) const
{
    const int width = clamp_width(_width);

    // a negative place, or no width
    if ( (_lsb < 0) ||
         (width == 0) )
    {
        return 0;
    }

    const int at    = _lsb / WORD;
    const int shift = _lsb % WORD;
    DU64      bits  = word(at) >> shift;

    // the field runs on into the next word
    if ( (shift > 0) &&
         (width > WORD - shift) )
    {
        bits |= word(at + 1) << (WORD - shift);
    }

    return bits & width_mask(width);
}

/*
DWide::put
  Cleared and written a word at a time: the field's part in the word it starts
in, then what runs on into the next. A field reaching past the widest sheet is
not written; its part past the last word is dropped.
*/
void DWide::put(
    int  _lsb,
    int  _width,
    DU64 _bits
)
{
    const int width = clamp_width(_width);

    // a negative place, or no width
    if ( (_lsb < 0) ||
         (width == 0) )
    {
        return;
    }

    // the field, cleared and written a word at a time: its part in the
    // word it starts in, and what runs on into the next
    const int  at    = _lsb / WORD;
    const int  shift = _lsb % WORD;
    const DU64 mask  = width_mask(width);
    const DU64 bits  = _bits & mask;

    // a field starting in a word past the widest sheet
    if ((at + 1) * WORD > MAX_WIDTH)
    {
        return;
    }

    const std::size_t need = static_cast<std::size_t>(at) +
                             ( ( (shift > 0)             &&
                                 (width > WORD - shift)  &&
                                 ((at + 2) * WORD <= MAX_WIDTH) ) ? 2u : 1u );

    // not enough words
    if (m_words.size() < need)
    {
        m_words.resize(need,
                       0);
    }

    m_words[static_cast<std::size_t>(at)] =
        (m_words[static_cast<std::size_t>(at)] & ~(mask << shift)) |
        (bits << shift);

    // the field runs on into the next word
    if (need == static_cast<std::size_t>(at) + 2u)
    {
        const std::size_t next = static_cast<std::size_t>(at) + 1u;

        m_words[next] = (m_words[next] & ~(mask >> (WORD - shift))) |
                        (bits >> (WORD - shift));
    }

    m_normalize();

    return;
}

/*
DWide::slice
  A word at a time, each part put where it lands from bit 0.
*/
DWide DWide::slice(
    int _lsb,
    int _width
) const
{
    DWide out;

    // a word's worth at a time
    for (int i = 0; i < _width; i += WORD)
    {
        const int  part = std::min(WORD,
                                   _width - i);
        const DU64 bits = field(_lsb + i,
                                part);

        // a part with a bit set
        if (bits != 0)
        {
            out.put(i,
                    part,
                    bits);
        }
    }

    return out;
}

/*
DWide::any
  Zero has no words.
*/
bool DWide::any() const
{
    return !m_words.empty();
}

/*
DWide::count
  The popcount of every word.
*/
int DWide::count() const
{
    int total = 0;

    // each word
    for (DU64 each : m_words)
    {
        total += re_std::popcount(each);
    }

    return total;
}

/*
DWide::lowest
  The first word with a bit set, and its trailing zeros.
*/
int DWide::lowest() const
{
    // each word, from the lowest
    for (std::size_t i = 0; i < m_words.size(); ++i)
    {
        // the first with a bit set
        if (m_words[i] != 0)
        {
            return static_cast<int>(i) * WORD +
                   re_std::countr_zero(m_words[i]);
        }
    }

    return -1;
}

/*
DWide::highest
  The last word always has a bit set, so its highest is the value's.
*/
int DWide::highest() const
{
    // zero: none
    if (m_words.empty())
    {
        return -1;
    }

    return (static_cast<int>(m_words.size()) - 1) * WORD +
           highest_set(m_words.back());
}

/*
DWide::next
  The rest of each word above the bit, from the bit's own word up; a word with
nothing set is passed over whole.
*/
int DWide::next(
    int _from
) const
{
    int at = std::max(0,
                      _from);

    // each word from the bit's own up
    while (at / WORD < static_cast<int>(m_words.size()))
    {
        const DU64 rest = word(at / WORD) >> (at % WORD);

        // a bit set at or above the place
        if (rest != 0)
        {
            return at + re_std::countr_zero(rest);
        }

        at = (at / WORD + 1) * WORD;
    }

    return -1;
}

/*
DWide::fits
  The highest bit set, below the width.
*/
bool DWide::fits(
    int _width
) const
{
    return (highest() < _width);
}

/*
DWide::trim
  The words past the width dropped, and the last word's bits past it cleared.
*/
void DWide::trim(
    int _width
)
{
    const int width = clamp_wide(_width);
    const int keep  = (width + WORD - 1) / WORD;

    // words past the width
    if (static_cast<int>(m_words.size()) > keep)
    {
        m_words.resize(static_cast<std::size_t>(keep));
    }

    // the last word runs past the width
    if ( ((width % WORD) != 0)                       &&
         (static_cast<int>(m_words.size()) == keep)  &&
         (keep > 0) )
    {
        m_words.back() &= width_mask(width % WORD);
    }

    m_normalize();

    return;
}

/*
DWide::operator|=
  The longer of the two in words, each word or-ed.
*/
DWide& DWide::operator|=(
    const DWide& _other
)
{
    // the other is longer
    if (_other.m_words.size() > m_words.size())
    {
        m_words.resize(_other.m_words.size(),
                       0);
    }

    // each of the other's words
    for (std::size_t i = 0; i < _other.m_words.size(); ++i)
    {
        m_words[i] |= _other.m_words[i];
    }

    return *this;
}

/*
DWide::operator&=
  The shorter of the two in words, each word and-ed; zero words dropped.
*/
DWide& DWide::operator&=(
    const DWide& _other
)
{
    // the other is shorter
    if (m_words.size() > _other.m_words.size())
    {
        m_words.resize(_other.m_words.size());
    }

    // each word both have
    for (std::size_t i = 0; i < m_words.size(); ++i)
    {
        m_words[i] &= _other.m_words[i];
    }

    m_normalize();

    return *this;
}

/*
DWide::operator^=
  The longer of the two in words, each word xor-ed; zero words dropped.
*/
DWide& DWide::operator^=(
    const DWide& _other
)
{
    // the other is longer
    if (_other.m_words.size() > m_words.size())
    {
        m_words.resize(_other.m_words.size(),
                       0);
    }

    // each of the other's words
    for (std::size_t i = 0; i < _other.m_words.size(); ++i)
    {
        m_words[i] ^= _other.m_words[i];
    }

    m_normalize();

    return *this;
}

/*
DWide::operator==
  Words compared: a value has one way to be written, with no zero words at the
top.
*/
bool DWide::operator==(
    const DWide& _other
) const
{
    return (m_words == _other.m_words);
}

/*
DWide::operator!=
  Not ==.
*/
bool DWide::operator!=(
    const DWide& _other
) const
{
    return !(*this == _other);
}

/*
DWide::m_normalize
  Zero words dropped from the top.
*/
void DWide::m_normalize()
{
    // a zero word at the top
    while ( (!m_words.empty()) &&
            (m_words.back() == 0) )
    {
        m_words.pop_back();
    }

    return;
}

/*
operator|
  |= on a copy.
*/
DWide
operator|(
    DWide        _a,
    const DWide& _b
)
{
    _a |= _b;

    return _a;
}

/*
operator&
  &= on a copy.
*/
DWide
operator&(
    DWide        _a,
    const DWide& _b
)
{
    _a &= _b;

    return _a;
}

/*
operator^
  ^= on a copy.
*/
DWide
operator^(
    DWide        _a,
    const DWide& _b
)
{
    _a ^= _b;

    return _a;
}

/*
complement
  Every bit of the width, xor the value.
*/
DWide
complement(
    const DWide& _value,
    int          _width
)
{
    return DWide::run(0,
                      _width) ^ _value;
}

/*
shift_left
  Each word moves up by the whole words in the count, and its bits by the
rest: the low part of it into the word it lands in, the high part into the
one above.
*/
DWide
shift_left(
    const DWide& _value,
    int          _count,
    int          _width
)
{
    // a negative count: a shift right
    if (_count < 0)
    {
        return shift_right(_value,
                           -_count);
    }

    DWide     out;
    const int whole = _count / WORD;
    const int bits  = _count % WORD;

    // each word
    for (int i = 0; i < _value.words(); ++i)
    {
        const DU64 each = _value.word(i);
        const int  to   = i + whole;

        // a word with nothing to move
        if (each == 0)
        {
            continue;
        }

        // the word it lands in, within the widest sheet
        if (to * WORD < MAX_WIDTH)
        {
            out.put(to * WORD,
                    WORD,
                    out.word(to) | ((bits == 0) ? each : (each << bits)));
        }

        // what runs on into the word above
        if ( (bits != 0) &&
             ((to + 1) * WORD < MAX_WIDTH) )
        {
            out.put((to + 1) * WORD,
                    WORD,
                    out.word(to + 1) | (each >> (WORD - bits)));
        }
    }

    out.trim(_width);

    return out;
}

/*
shift_right
  A field at a time, from the count up, put where it lands from bit 0; a count
of 0 or less is the value, or a shift left.
*/
DWide
shift_right(
    const DWide& _value,
    int          _count
)
{
    // a count of 0, or a negative one: a shift left
    if (_count <= 0)
    {
        return (_count == 0) ? _value
                             : shift_left(_value,
                                          -_count,
                                          MAX_WIDTH);
    }

    DWide     out;
    const int top = _value.highest();

    // a word's worth at a time, from the count up
    for (int i = _count; i <= top; i += WORD)
    {
        const int  part = std::min(WORD,
                                   top - i + 1);
        const DU64 bits = _value.field(i,
                                       part);

        // a part with a bit set
        if (bits != 0)
        {
            out.put(i - _count,
                    part,
                    bits);
        }
    }

    return out;
}

/*
rotate_left
  The value held to the width; the part shifted left and the part shifted right
make the rotation.
*/
DWide
rotate_left(
    const DWide& _value,
    int          _count,
    int          _width
)
{
    const int width = clamp_wide(_width);

    // nothing to rotate in a width of nothing
    if (width == 0)
    {
        return DWide();
    }

    // a count of either sign, brought into [0, width)
    const int turn  = ((_count % width) + width) % width;
    DWide     value = _value;

    value.trim(width);

    return shift_left(value,
                      turn,
                      width) |
           shift_right(value,
                       width - turn);
}

/*
rotate_right
  A rotation left by the rest of the width.
*/
DWide
rotate_right(
    const DWide& _value,
    int          _count,
    int          _width
)
{
    const int width = clamp_wide(_width);

    // nothing to rotate in a width of nothing
    if (width == 0)
    {
        return DWide();
    }

    return rotate_left(_value,
                       width - (((_count % width) + width) % width),
                       width);
}

/*
reverse_bits
  Each set bit below the width moves to width - 1 - i: set bits are found, not
every bit visited.
*/
DWide
reverse_bits(
    const DWide& _value,
    int          _width
)
{
    const int width = clamp_wide(_width);
    DWide     out;

    // each set bit below the width
    for (int i = _value.next(0);
         ( (i >= 0) &&
           (i < width) );
         i = _value.next(i + 1))
    {
        out.set(width - 1 - i,
                true);
    }

    return out;
}

/*
reverse_bytes
  The bytes of the width, last first, as the u64 version moves them: a
width that is no whole number of bytes is taken as the bytes that hold it,
and the result held to the width again.
*/
DWide
reverse_bytes(
    const DWide& _value,
    int          _width
)
{
    const int width = clamp_wide(_width);
    const int bytes = (width + 7) / 8;
    DWide     value = _value;
    DWide     out;

    value.trim(width);

    // each byte, last first
    for (int b = 0; b < bytes; ++b)
    {
        const DU64 byte = value.field(b * 8,
                                      8);

        // a byte with a bit set
        if (byte != 0)
        {
            out.put((bytes - 1 - b) * 8,
                    8,
                    byte);
        }
    }

    out.trim(width);

    return out;
}

/*
add
  Word by word, with a carry: a word plus a word wraps below either of them, and
the carry adds at most one. One word more than the longer one is added, for the
last carry; then the sum is held to the width.
*/
DWide
add(
    const DWide& _a,
    const DWide& _b,
    int          _width
)
{
    const int words = std::max(_a.words(),
                               _b.words()) + 1;
    DWide     out;
    DU64      carry = 0;

    // each word, with the carry from the one below
    for (int i = 0; i < words; ++i)
    {
        const DU64 a   = _a.word(i);
        const DU64 b   = _b.word(i);
        const DU64 sum = a + b;
        const DU64 all = sum + carry;

        carry = ( (sum < a) ||
                  (all < sum) ) ? 1u : 0u;

        // a word with a bit set, within the widest sheet
        if ( (all != 0) &&
             ((i + 1) * WORD <= MAX_WIDTH) )
        {
            out.put(i * WORD,
                    WORD,
                    all);
        }
    }

    out.trim(_width);

    return out;
}

/*
subtract
  a + ~b + 1, within the width: two's complement subtraction.
*/
DWide
subtract(
    const DWide& _a,
    const DWide& _b,
    int          _width
)
{
    // a - b is a + ~b + 1, within the width
    return add(add(_a,
                   complement(_b,
                              _width),
                   _width),
               DWide(1),
               _width);
}

/*
negate
  0 - value, within the width.
*/
DWide
negate(
    const DWide& _value,
    int          _width
)
{
    return subtract(DWide(),
                    _value,
                    _width);
}

/*
multiply
  Each word times the factor, through multiply_word, the high word carried into
the next; one word more for the last carry.
*/
DWide
multiply(
    const DWide& _value,
    DU64         _by,
    int          _width
)
{
    DWide out;
    DU64  carry = 0;

    // each word, with the carry from the one below
    for (int i = 0; i <= _value.words(); ++i)
    {
        DU64 high = 0;
        DU64 low  = 0;

        multiply_word(_value.word(i),
                      _by,
                      high,
                      low);

        const DU64 all = low + carry;

        carry = high + ((all < low) ? 1u : 0u);

        // a word with a bit set, within the widest sheet
        if ( (all != 0) &&
             ((i + 1) * WORD <= MAX_WIDTH) )
        {
            out.put(i * WORD,
                    WORD,
                    all);
        }
    }

    out.trim(_width);

    return out;
}

/*
widen_signed
  Not negative: the value, trimmed to the width. Negative: a run of the width's
bits, its low word then the value's own pattern, whose top bits are set, and
trimmed.
*/
DWide
widen_signed(
    DI64 _value,
    int  _width
)
{
    // not negative: as it is
    if (_value >= 0)
    {
        DWide out(static_cast<DU64>(_value));
        out.trim(_width);

        return out;
    }

    // the low word is the pattern; every bit above it, the sign
    DWide out = DWide::run(0,
                           _width);

    out.put(0,
            WORD,
            static_cast<DU64>(_value));
    out.trim(_width);

    return out;
}

/*
is_run
  Set bits that number one more than the span from the lowest to the highest are
a run.
*/
bool
is_run(
    const DWide& _value,
    int&         _lsb,
    int&         _width
)
{
    // zero: no run
    if (!_value.any())
    {
        return false;
    }

    const int low  = _value.lowest();
    const int high = _value.highest();

    // a gap among the bits
    if (_value.count() != high - low + 1)
    {
        return false;
    }

    _lsb   = low;
    _width = high - low + 1;

    return true;
}


//==============================================================================
// 5.  ENCODINGS
//==============================================================================

/*
encoding_name
  The name the window shows.
*/
const char*
encoding_name(
    DEncoding _encoding
)
{
    // each encoding's name
    switch (_encoding)
    {
        case DEncoding::unsigned_binary: return "unsigned";
        case DEncoding::twos_complement: return "two's complement";
        case DEncoding::ones_complement: return "ones' complement";
        case DEncoding::sign_magnitude:  return "sign-magnitude";
        case DEncoding::offset_binary:   return "offset binary";
    }

    return "unsigned";
}

/*
default_bias
  Excess-2^(n-1); a width of 0, or past 63, has none that fits.
*/
DI64
default_bias(
    int _width
)
{
    const int width = clamp_width(_width);

    // excess-2^(n-1), the bias offset binary usually means
    if ( (width == 0) ||
         (width > 63) )
    {
        return 0;
    }

    return static_cast<DI64>(DU64(1) << (width - 1));
}

/*
range_of
  A width of 64 cannot hold its unsigned maximum in an i64, so the unsigned
range there stops at the i64 maximum; every other case is exact.
*/
DValueRange
range_of(
    DEncoding _encoding,
    int       _width,
    DI64      _bias
)
{
    const int   width = clamp_width(_width);
    DValueRange range;

    // no width: no range
    if (width == 0)
    {
        return range;
    }

    const DU64 top  = (width >= 64) ? ~DU64(0) >> 1
                                    : width_mask(width);
    const DU64 half = (width >= 64) ? ~DU64(0) >> 1
                                    : width_mask(width - 1);

    // each encoding's range
    switch (_encoding)
    {
        case DEncoding::unsigned_binary:
            range.low  = 0;
            range.high = static_cast<DI64>(top);
            break;

        case DEncoding::twos_complement:
            range.low  = -static_cast<DI64>(half) - 1;
            range.high = static_cast<DI64>(half);
            break;

        case DEncoding::ones_complement:
        case DEncoding::sign_magnitude:
            range.low  = -static_cast<DI64>(half);
            range.high = static_cast<DI64>(half);
            break;

        case DEncoding::offset_binary:
            range.low  = -_bias;
            range.high = static_cast<DI64>(top) - _bias;
            break;
    }

    return range;
}

/*
encode
  The pattern is made whether or not it fits, held to the width; the result says
only whether the value is in the encoding's range. Ones' complement inverts the
magnitude, sign-magnitude sets the top bit over it, offset binary adds the bias.
*/
bool
encode(
    DEncoding _encoding,
    int       _width,
    DI64      _bias,
    DI64      _value,
    DU64&     _bits
)
{
    const int         width = clamp_width(_width);
    const DU64        mask  = width_mask(width);
    const DValueRange range = range_of(_encoding,
                                       width,
                                       _bias);
    const bool        fits  = ( (_value >= range.low) &&
                                (_value <= range.high) );
    const DU64        raw   = static_cast<DU64>(_value);
    const DU64        size  = (raw >> 63) ? (~raw + 1u)
                                          : raw;

    // each encoding's pattern
    switch (_encoding)
    {
        case DEncoding::unsigned_binary:
        case DEncoding::twos_complement:
            _bits = raw & mask;
            break;

        case DEncoding::ones_complement:
            _bits = ((raw >> 63) ? ~size : size) & mask;
            break;

        case DEncoding::sign_magnitude:
            _bits = (width == 0)
                        ? 0
                        : ( (size & width_mask(width - 1)) |
                            ((raw >> 63) ? (DU64(1) << (width - 1)) : 0) );
            break;

        case DEncoding::offset_binary:
            _bits = (raw + static_cast<DU64>(_bias)) & mask;
            break;
    }

    return fits;
}

/*
decode
  The bits held to the width, read as the encoding writes them.
*/
DI64
decode(
    DEncoding _encoding,
    int       _width,
    DI64      _bias,
    DU64      _bits
)
{
    const int  width = clamp_width(_width);
    const DU64 bits  = _bits & width_mask(width);

    // no width: zero
    if (width == 0)
    {
        return 0;
    }

    const DU64 sign = DU64(1) << (width - 1);

    // each encoding's reading
    switch (_encoding)
    {
        case DEncoding::unsigned_binary:
            return static_cast<DI64>(bits);

        case DEncoding::twos_complement:
            return sign_extend(bits,
                               width);

        case DEncoding::ones_complement:
            return ((bits & sign) != 0)
                       ? -static_cast<DI64>(~bits & width_mask(width))
                       : static_cast<DI64>(bits);

        case DEncoding::sign_magnitude:
            return ((bits & sign) != 0)
                       ? -static_cast<DI64>(bits & width_mask(width - 1))
                       : static_cast<DI64>(bits);

        case DEncoding::offset_binary:
            return static_cast<DI64>(bits - static_cast<DU64>(_bias));
    }

    return static_cast<DI64>(bits);
}


//==============================================================================
// 6.  FORMATTING
//==============================================================================

/*
format_hex
  Least significant digit first, put in front; at least one digit, then zeros in
front up to the count asked for.
*/
std::string
format_hex(
    DU64 _value,
    int  _digits,
    bool _upper
)
{
    const char* const table = _upper ? "0123456789ABCDEF"
                                     : "0123456789abcdef";
    std::string       out;
    DU64              value = _value;

    // at least one digit, and as many as asked
    do
    {
        out.insert(out.begin(),
                   table[value & 0xFu]);
        value >>= 4;
    }
    while (value != 0);

    // zeros in front, to the count asked for
    while (static_cast<int>(out.size()) < _digits)
    {
        out.insert(out.begin(),
                   '0');
    }

    return out;
}

/*
format_oct
  Least significant digit first, put in front; at least one digit.
*/
std::string
format_oct(
    DU64 _value
)
{
    std::string out;
    DU64        value = _value;

    // at least one digit
    do
    {
        out.insert(out.begin(),
                   static_cast<char>('0' + (value & 7u)));
        value >>= 3;
    }
    while (value != 0);

    return out;
}

/*
format_dec
  Least significant digit first, put in front; at least one digit.
*/
std::string
format_dec(
    DU64 _value
)
{
    std::string out;
    DU64        value = _value;

    // at least one digit
    do
    {
        out.insert(out.begin(),
                   static_cast<char>('0' + (value % 10u)));
        value /= 10u;
    }
    while (value != 0);

    return out;
}

/*
format_signed
  The magnitude taken unsigned, so the most negative value has one.
*/
std::string
format_signed(
    DI64 _value
)
{
    // the magnitude is taken unsigned, so the most negative value works
    if (_value < 0)
    {
        return "-" + format_dec(~static_cast<DU64>(_value) + 1u);
    }

    return format_dec(static_cast<DU64>(_value));
}

/*
group_digits
  A space before each digit but the first whose count from the end is a multiple
of the group; the room for the spaces reserved first.
*/
std::string
group_digits(
    std::string_view _digits,
    int              _group
)
{
    // no grouping, or no more digits than a group
    if ( (_group <= 0) ||
         (_digits.size() <= static_cast<std::size_t>(_group)) )
    {
        return std::string(_digits);
    }

    const std::size_t group = static_cast<std::size_t>(_group);
    const std::size_t gaps  = (_digits.size() - 1) / group;
    std::string       result;

    result.reserve(_digits.size() + gaps);

    // each digit
    for (std::size_t i = 0; i < _digits.size(); ++i)
    {
        // a group's end, counted from the right
        if ( (i > 0) &&
             ((_digits.size() - i) % group == 0) )
        {
            result += ' ';
        }

        result += _digits[i];
    }

    return result;
}

/*
format_bin
  Every bit of the width, the most significant first; a width of 0 is one digit.
A separator every _group digits, counted from the least significant end, and
none at either end.
*/
std::string
format_bin(
    DU64 _value,
    int  _width,
    int  _group,
    char _separator
)
{
    const int   width = (clamp_width(_width) == 0) ? 1
                                                   : clamp_width(_width);
    std::string out;

    // most significant digit first; a separator every _group digits
    for (int i = width - 1; i >= 0; --i)
    {
        out += (((_value >> i) & 1u) != 0) ? '1' : '0';

        // a group's end, not the last digit, when there is a separator
        if ( (_group > 0)         &&
             (i > 0)              &&
             ((i % _group) == 0)  &&
             (_separator != '\0') )
        {
            out += _separator;
        }
    }

    return out;
}

/*
format_hex
  Four bits a digit, from the most significant: as many as the value needs, at
least one, and at least the count asked for.
*/
std::string
format_hex(
    const DWide& _value,
    int          _digits,
    bool         _upper
)
{
    const char* const digits = _upper ? "0123456789ABCDEF"
                                      : "0123456789abcdef";
    const int         needed = (_value.highest() / 4) + 1;
    const int         count  = std::max({ 1, needed, _digits });
    std::string       out;

    out.reserve(static_cast<std::size_t>(count));

    // the most significant digit first
    for (int i = count - 1; i >= 0; --i)
    {
        out += digits[_value.field(i * 4,
                                   4)];
    }

    return out;
}

/*
runs_text
  The set bits, lowest first, as runs: a run of one is "5", a longer one
"4..7"; the runs are listed with commas and a last "and", and past _most of
them the rest are counted.
*/
std::string
runs_text(
    const DWide& _value,
    int          _most
)
{
    std::vector<std::string> runs;
    int                      total = 0;

    // each run, from the lowest
    for (int i = _value.next(0); i >= 0; )
    {
        int end = i;

        // to the run's last bit
        while (_value.test(end + 1))
        {
            ++end;
        }

        ++total;

        // within the runs to list
        if (static_cast<int>(runs.size()) < std::max(1,
                                                     _most))
        {
            runs.push_back( (end == i)
                                ? format_dec(static_cast<DU64>(i))
                                : format_dec(static_cast<DU64>(i)) + ".." +
                                      format_dec(static_cast<DU64>(end)) );
        }

        i = _value.next(end + 1);
    }

    // none set
    if (total == 0)
    {
        return "no bits";
    }

    const bool  single = ( (total == 1) &&
                           (runs.front().find("..") == std::string::npos) );
    std::string out    = single ? "bit " : "bits ";

    // each run listed
    for (std::size_t i = 0; i < runs.size(); ++i)
    {
        // after the first: a comma, or the last and
        if (i > 0)
        {
            out += ( (i + 1 == runs.size()) &&
                     (static_cast<int>(runs.size()) == total) ) ? " and "
                                                                : ", ";
        }

        out += runs[i];
    }

    // runs past those listed: counted
    if (total > static_cast<int>(runs.size()))
    {
        const int more = total - static_cast<int>(runs.size());

        out += " and " + format_dec(static_cast<DU64>(more)) +
               ((more == 1) ? " more run" : " more runs");
    }

    return out;
}


//==============================================================================
// 7.  PARSING
//==============================================================================

namespace
{

// DNumberHead
//   struct: what comes before a number's digits: where its digits start and
// end, its sign, its base, and a digit's bits in a power-of-two base.
struct DNumberHead
{
    std::size_t at       = 0;
    std::size_t end      = 0;
    bool        negative = false;
    int         base     = 10;
    int         bits     = 0;
};

/**
 * @brief Reads a number's head: its sign, and a prefix that chooses the base.
 *
 * @param[in] _text  the number, as written.
 * @return the head.
 *
 * The blanks around a number are not part of it; then a sign, and a prefix that
 * chooses the base: 0x, 0b or 0o, or a lone leading zero for octal, as in C.
 */
DNumberHead
number_head(
    std::string_view _text
)
{
    DNumberHead head;

    head.end = _text.size();

    // leading blanks
    while ( (head.at < head.end) &&
            (std::isspace(static_cast<unsigned char>(_text[head.at]))) )
    {
        ++head.at;
    }

    // trailing blanks
    while ( (head.end > head.at) &&
            (std::isspace(static_cast<unsigned char>(_text[head.end - 1]))) )
    {
        --head.end;
    }

    // a sign
    if ( (head.at < head.end) &&
         ( (_text[head.at] == '-') ||
           (_text[head.at] == '+') ) )
    {
        head.negative = (_text[head.at] == '-');
        ++head.at;
    }

    // a prefix, or a lone leading zero
    if ( (head.end - head.at >= 2) &&
         (_text[head.at] == '0') )
    {
        const char second = static_cast<char>(
            std::tolower(static_cast<unsigned char>(_text[head.at + 1])));

        // the prefix's base, and its digits' bits
        if (second == 'x')
        {
            head.base = 16;
            head.bits = 4;
            head.at   += 2;
        }
        else if (second == 'b')
        {
            head.base = 2;
            head.bits = 1;
            head.at   += 2;
        }
        else if (second == 'o')
        {
            head.base = 8;
            head.bits = 3;
            head.at   += 2;
        }
        else if (digit_value(second) >= 0)
        {
            head.base = 8;
            head.bits = 3;
            head.at   += 1;
        }
    }

    return head;
}

/**
 * @brief Says what a character that is no digit of the base is: no digit at
 *        all, or a digit too big for the base.
 *
 * @param[in] _each   the character.
 * @param[in] _digit  its value as a digit; -1 for none.
 * @param[in] _base   the base.
 * @return the words.
 */
std::string
digit_error(
    char _each,
    int  _digit,
    int  _base
)
{
    return (_digit < 0)
        ? std::string("unexpected character '") + _each + "'"
        : std::string("digit '") + _each + "' is not valid in base " +
              format_dec(static_cast<DU64>(_base));
}

/**
 * @brief Places each digit's bits, read in a power-of-two base.
 *
 * @param[in]  _digits  the digits, most significant first.
 * @param[in]  _bits    a digit's bits: 1, 3 or 4.
 * @param[out] _value   the value.
 * @return `true` if every digit's bits are within the widest sheet; `false`
 *         if one would pass it.
 *
 * The least significant digit first, each at its place, so a value of any
 * width takes time in proportion to its length.
 */
bool
place_digits(
    const std::vector<int>& _digits,
    int                     _bits,
    DWide&                  _value
)
{
    int place = 0;

    // each digit, the least significant first
    for (std::size_t i = _digits.size(); i-- > 0; )
    {
        // a digit with a bit set
        if (_digits[i] != 0)
        {
            // its bits would pass the widest sheet
            if (place + highest_set(static_cast<DU64>(_digits[i])) >=
                MAX_WIDTH)
            {
                return false;
            }

            _value.put(place,
                       _bits,
                       static_cast<DU64>(_digits[i]));
        }

        place += _bits;
    }

    return true;
}

/**
 * @brief Reads decimal digits into a value of any width.
 *
 * @param[in]  _digits  the digits, most significant first.
 * @param[out] _value   the value.
 * @return `true` if it is within the widest sheet; `false` if it is not.
 *
 * Multiplied by ten and added to, a digit at a time.
 */
bool
decimal_digits(
    const std::vector<int>& _digits,
    DWide&                  _value
)
{
    // each digit, the most significant first
    for (int digit : _digits)
    {
        // ten times a value below 2^(MAX_WIDTH - 4), and a digit, is
        // below 2^MAX_WIDTH
        if (_value.highest() >= MAX_WIDTH - 4)
        {
            return false;
        }

        _value = add(multiply(_value,
                              10u,
                              MAX_WIDTH),
                     DWide(static_cast<DU64>(digit)),
                     MAX_WIDTH);
    }

    return true;
}

}  // anonymous namespace

/*
parse_integer
  Overflow is caught before it happens: a digit is added only if the value
times the base, plus the digit, stays within 64 bits.
*/
DParsedInteger
parse_integer(
    std::string_view _text
)
{
    DParsedInteger    result;
    const DNumberHead head   = number_head(_text);
    const DU64        base   = static_cast<DU64>(head.base);
    DU64              value  = 0;
    bool              digits = false;

    // each character
    for (std::size_t at = head.at; at < head.end; ++at)
    {
        const char each = _text[at];

        // separators between digits are skipped
        if ( (each == '\'') ||
             (each == '_') )
        {
            continue;
        }

        const int digit = digit_value(each);

        // the first non-digit must begin a suffix that runs to the end
        if ( (digit < 0) ||
             (static_cast<DU64>(digit) >= base) )
        {
            // a suffix after the digits: the number's end
            if ( (digits) &&
                 (is_suffix(_text.substr(at,
                                         head.end - at))) )
            {
                break;
            }

            result.error = digit_error(each,
                                       digit,
                                       head.base);

            return result;
        }

        // a digit more would pass 64 bits
        if (value > (~DU64(0) - static_cast<DU64>(digit)) / base)
        {
            result.error = "the value does not fit in 64 bits";

            return result;
        }

        value  = value * base + static_cast<DU64>(digit);
        digits = true;
    }

    // no digit read
    if (!digits)
    {
        result.error = "no digits";

        return result;
    }

    result.ok       = true;
    result.negative = ( (head.negative) &&
                        (value != 0) );
    result.value    = head.negative ? (~value + 1u)
                                    : value;

    return result;
}

/*
parse_wide
  The text is read as parse_integer reads it, its digits kept, then made a
value: by place in a power-of-two base, by multiplying and adding in
decimal. A negative number is the two's complement of a magnitude no wider
than 64 bits, since nothing wider has a sign here.
*/
DParsedWide
parse_wide(
    std::string_view _text
)
{
    DParsedWide       result;
    const DNumberHead head = number_head(_text);
    std::vector<int>  digits;
    DWide             value;

    // each character
    for (std::size_t at = head.at; at < head.end; ++at)
    {
        const char each = _text[at];

        // a separator between digits
        if ( (each == '\'') ||
             (each == '_') )
        {
            continue;
        }

        const int digit = digit_value(each);

        // not a digit of the base
        if ( (digit < 0) ||
             (digit >= head.base) )
        {
            // a suffix after the digits: the number's end
            if ( (!digits.empty()) &&
                 (is_suffix(_text.substr(at,
                                         head.end - at))) )
            {
                break;
            }

            result.error = digit_error(each,
                                       digit,
                                       head.base);

            return result;
        }

        digits.push_back(digit);
    }

    // no digit read
    if (digits.empty())
    {
        result.error = "no digits";

        return result;
    }

    const bool fits = (head.bits > 0) ? place_digits(digits,
                                                     head.bits,
                                                     value)
                                      : decimal_digits(digits,
                                                       value);

    // wider than the widest sheet
    if (!fits)
    {
        result.error = "the value does not fit in " +
                       format_dec(static_cast<DU64>(MAX_WIDTH)) + " bits";

        return result;
    }

    // negative, and not zero
    if ( (head.negative) &&
         (value.any()) )
    {
        // wider than 64 bits
        if (value.highest() >= INTEGER_WIDTH)
        {
            result.error = "a negative number must fit in 64 bits";

            return result;
        }

        result.value    = DWide(~value.low() + 1u);
        result.negative = true;
    }
    else
    {
        result.value = value;
    }

    result.ok = true;

    return result;
}

}  // namespace bitwisedom


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
