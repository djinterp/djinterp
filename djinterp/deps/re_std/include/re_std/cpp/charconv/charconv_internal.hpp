/*******************************************************************************
* re_std [charconv]                                        charconv_internal.hpp
*
* What the headers of <charconv> share:
*   The integer types they compute in, the digits of a base, and a
* floating-point value taken apart into an integer and a power of two, and put
* together again.
*
*   NO 128-BIT TYPE AND NO INTRINSIC IS USED, so that every compiler computes
* the same and a constant expression may do all of it. A build with no 64-bit
* integer - ISO strict C++98 on a 32-bit system - goes without the fast paths,
* and gives the same characters.
*
* HOW TO USE
* ----------
*   Not included directly: the headers of re_std's <charconv> include it.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/charconv/charconv_internal.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTEGERS
    --------
2.  CHARACTERS
    ----------
3.  FORMATS
    -------
4.  TAKING APART, AND PUTTING TOGETHER
    ----------------------------------
*/

#ifndef RE_STD_CHARCONV_INTERNAL_HPP
#define RE_STD_CHARCONV_INTERNAL_HPP 1

// std
#include <climits>  // ULONG_MAX
#include <cstddef>  // size_t
#include <cstring>  // memcpy
// re_std
#include "../../config.hpp"                           // RE_STD_* configuration
#include "../cmath/classification.hpp"                // signbit
#include "../cmath/representation.hpp"                // frexp, ldexp
#include "../cstdint/cstdint.hpp"                     // uint_least32_t
#include "../limits/numeric_limits.hpp"               // numeric_limits
#include "../type_traits/is_constant_evaluated.hpp"   // is_constant_evaluated


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  INTEGERS
//==============================================================================

// RE_STD_INTERNAL_CHARCONV_IS_WIDE
//   constant: 1 where there is a 64-bit integer.
#if ( RE_STD_HAS_LONG_LONG ||                                                  \
      (ULONG_MAX > 0xFFFFFFFFUL) )
    #define RE_STD_INTERNAL_CHARCONV_IS_WIDE 1
#else
    #define RE_STD_INTERNAL_CHARCONV_IS_WIDE 0
#endif

    RE_STD_LONG_LONG_DIAG_PUSH

    // charconv_wide
    //   type: the widest unsigned integer; 64 bits where there are.
#if (ULONG_MAX > 0xFFFFFFFFUL)
    typedef unsigned long charconv_wide;
#elif RE_STD_INTERNAL_CHARCONV_IS_WIDE
    typedef unsigned long long charconv_wide;
#else
    typedef unsigned long charconv_wide;
#endif

    RE_STD_LONG_LONG_DIAG_POP

    // charconv_limb
    //   type: half as wide: a digit of a big number, whose products fit.
#if RE_STD_INTERNAL_CHARCONV_IS_WIDE
    typedef uint_least32_t charconv_limb;
#else
    typedef uint_least16_t charconv_limb;
#endif

    // charconv_limb_bits
    //   constant: how many bits of a limb are used.
    // charconv_limb_digits, charconv_limb_ten
    //   constant: how many decimal digits a limb holds, and ten to that.
    // charconv_limb_fives, charconv_limb_five
    //   constant: the most powers of five a limb holds, and five to that.
#if RE_STD_INTERNAL_CHARCONV_IS_WIDE
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR int charconv_limb_bits   = 32;
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR int charconv_limb_digits = 9;
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR
    charconv_limb charconv_limb_ten = 1000000000u;
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR int charconv_limb_fives  = 13;
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR
    charconv_limb charconv_limb_five = 1220703125u;
#else
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR int charconv_limb_bits   = 16;
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR int charconv_limb_digits = 4;
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR
    charconv_limb charconv_limb_ten = 10000u;
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR int charconv_limb_fives  = 6;
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR
    charconv_limb charconv_limb_five = 15625u;
#endif

    /**
     * @brief Finds the low half of an integer.
     *
     * @param[in] _value  the integer.
     * @return its low half.
     */
    RE_STD_CONSTEXPR_INLINE
    charconv_limb
    charconv_low(
        charconv_wide _value
    ) RE_STD_NOEXCEPT
    {
        return static_cast<charconv_limb>(
                   _value & ( (static_cast<charconv_wide>(1u) <<
                               charconv_limb_bits) - 1u ));
    }

    /**
     * @brief Counts the bits an integer takes.
     *
     * @param[in] _value  the integer.
     * @return the place of its top bit, from 1; 0 for 0.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    int
    charconv_bit_length(
        charconv_wide _value
    ) RE_STD_NOEXCEPT
    {
        int length = 0;

        for (int step = charconv_limb_bits; step != 0; step /= 2)
        {
            if ((_value >> step) != 0u)
            {
                _value  >>= step;
                length  += step;
            }
        }

        return length + static_cast<int>(_value != 0u);
    }


//==============================================================================
// 2.  CHARACTERS
//==============================================================================

    // charconv_figures
    //   table: the digits of every base.
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR
    char charconv_figures[37] = "0123456789abcdefghijklmnopqrstuvwxyz";

    // charconv_pairs
    //   table: the numbers from 0 to 99, two digits each.
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR
    char charconv_pairs[201] =
        "00010203040506070809101112131415161718192021222324"
        "25262728293031323334353637383940414243444546474849"
        "50515253545556575859606162636465666768697071727374"
        "75767778798081828384858687888990919293949596979899";

    /**
     * @brief Reads a digit of any base.
     *
     * @param[in] _character  the character, a letter of either case.
     * @return the digit; 36 if it is none.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    int
    charconv_figure_of(
        char _character
    ) RE_STD_NOEXCEPT
    {
        if ( (_character >= '0') &&
             (_character <= '9') )
        {
            return _character - '0';
        }

        // the letters are in one run each, a to z and A to Z, in ASCII; where
        // they are not, the table is searched
        if ('z' - 'a' == 25)
        {
            if ( (_character >= 'a') &&
                 (_character <= 'z') )
            {
                return (_character - 'a') + 10;
            }

            if ( (_character >= 'A') &&
                 (_character <= 'Z') )
            {
                return (_character - 'A') + 10;
            }

            return 36;
        }

        const char capitals[27] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

        for (int i = 0; i < 26; ++i)
        {
            if ( (_character == charconv_figures[i + 10]) ||
                 (_character == capitals[i]) )
            {
                return i + 10;
            }
        }

        return 36;
    }

    /**
     * @brief Tells whether a character is a letter, of either case.
     *
     * @param[in] _character  the character.
     * @param[in] _letter     the letter, a small one.
     * @return true if it is.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    bool
    charconv_is_letter(
        char _character,
        char _letter
    ) RE_STD_NOEXCEPT
    {
        const int figure = charconv_figure_of(_character);

        return ( (figure != 36) &&
                 (figure == charconv_figure_of(_letter)) );
    }

    /**
     * @brief Counts the decimal digits of an integer.
     *
     * @param[in] _value  the integer.
     * @return how many; 1 for 0.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    int
    charconv_count_digits(
        charconv_wide _value
    ) RE_STD_NOEXCEPT
    {
        int count = 0;

        // eight at a time, and the rest by comparing
        while (_value > 99999999u)
        {
            _value  /= 100000000u;
            count   += 8;
        }

        const uint_least32_t rest = static_cast<uint_least32_t>(_value);

        if (rest < 10000u)
        {
            return count + ( (rest < 100u) ? ((rest < 10u) ? 1 : 2)
                                           : ((rest < 1000u) ? 3 : 4) );
        }

        return count + ( (rest < 1000000u) ? ((rest < 100000u) ? 5 : 6)
                                           : ((rest < 10000000u) ? 7 : 8) );
    }

    /**
     * @brief Writes an integer in decimal, in the place it takes.
     *
     * @param[out] _to     where; _count characters.
     * @param[in]  _value  the integer.
     * @param[in]  _count  how many digits; zeros go before a shorter one.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    void
    charconv_write_digits(
        char*         _to,
        charconv_wide _value,
        int           _count
    ) RE_STD_NOEXCEPT
    {
        // two at a time, from the last
        while ( (_count > 1) &&
                (_value > 0xFFFFFFFFu) )
        {
            const int pair = static_cast<int>(_value % 100u) * 2;

            _value         /= 100u;
            _count         -= 2;
            _to[_count]     = charconv_pairs[pair];
            _to[_count + 1] = charconv_pairs[pair + 1];
        }

        uint_least32_t rest = static_cast<uint_least32_t>(_value);

        while (_count > 1)
        {
            const int pair = static_cast<int>(rest % 100u) * 2;

            rest            /= 100u;
            _count          -= 2;
            _to[_count]     = charconv_pairs[pair];
            _to[_count + 1] = charconv_pairs[pair + 1];
        }

        if (_count == 1)
        {
            _to[0] = charconv_figures[rest % 10u];
        }

        return;
    }


//==============================================================================
// 3.  FORMATS
//==============================================================================

    // charconv_format
    //   trait: a floating-point type's measures, and those of the big numbers
    // its conversions need.
    template<typename Float>
    struct charconv_format
    {
        // digits
        //   constant: how many bits a value has.
        static const int digits = numeric_limits<Float>::digits;

        // least
        //   constant: the exponent of the least bit there is: a value is an
        // integer times two to an exponent no lower.
        static const int least =
            numeric_limits<Float>::min_exponent - numeric_limits<Float>::digits;

        // most
        //   constant: every value is less than two to this.
        static const int most = numeric_limits<Float>::max_exponent;

        // decimals
        //   constant: how many significant decimal digits a value may have, or
        // the middle between two; a few too many.
        static const int decimals = ((((1 - least) * 7) / 10) +
                                     ((digits * 31) / 100))   +
                                    4;

        // print_limbs
        //   constant: the limbs of the big numbers a value is written by.
        static const int print_limbs =
            ( ((((-least) * 7) / 10) + digits) + 160 ) /
            charconv_limb_bits;

        // read_limbs
        //   constant: the limbs of the big numbers a value is read by.
        static const int read_limbs =
            ( ((((decimals + (((-least) * 31) / 100)) + 40) * 7) / 3) + 160 ) /
            charconv_limb_bits;

        // is_quick
        //   constant: whether a 64-bit integer holds a value's bits, so that
        // the fast paths serve.
        static const bool is_quick = ( RE_STD_INTERNAL_CHARCONV_IS_WIDE &&
                                       (digits <= 64) );

        // is_double
        //   constant: whether the type is no wider than IEEE's double, which
        // the fast path to the shortest digits is for.
        static const bool is_double = ( is_quick        &&
                                        (digits <= 53)  &&
                                        (most <= 1024)  &&
                                        (least >= -1074) );
    };


//==============================================================================
// 4.  TAKING APART, AND PUTTING TOGETHER
//==============================================================================

    // charconv_parts
    //   struct: a finite value greater than 0, as an integer times a power of
    // two. The integer has all the type's bits, or for a subnormal value fewer
    // and the least exponent.
    struct charconv_parts
    {
        // the integer, and the power
        charconv_wide mantissa;
        int           exponent;
    };

    // charconv_bits
    //   struct: whether a type's own bits can be read as IEEE has them, in an
    // integer of Size bytes. Not for a type but the two below.
    template<int Digits,
             std::size_t Size>
    struct charconv_bits
    {
        // is_known
        //   constant: false: by arithmetic alone.
        static const bool is_known = false;

        /**
         * @brief Stands in for a type whose bits are not known.
         *
         * @return nothing of use.
         */
        template<typename Float>
        static
        charconv_parts
        split(
            Float
        ) RE_STD_NOEXCEPT
        {
            const charconv_parts parts = { 0u, 0 };

            return parts;
        }

        /**
         * @brief Stands in for a type whose bits are not known.
         *
         * @return nothing of use.
         */
        template<typename Float>
        static
        Float
        join(
            charconv_wide,
            int
        ) RE_STD_NOEXCEPT
        {
            return Float();
        }
    };

    // charconv_ieee_bits
    //   struct: reads and writes the bits of an IEEE type through an integer.
    template<typename Integer,
             int Digits,
             int Least>
    struct charconv_ieee_bits
    {
        // is_known
        //   constant: true.
        static const bool is_known = (sizeof(Integer) <= sizeof(charconv_wide));

        /**
         * @brief Takes a value apart by its bits.
         *
         * @param[in] _value  the value; finite and greater than 0.
         * @return its parts.
         */
        template<typename Float>
        static RE_STD_INLINE
        charconv_parts
        split(
            Float _value
        ) RE_STD_NOEXCEPT
        {
            const Integer  top   = static_cast<Integer>(1u) << (Digits - 1);
            Integer        bits  = 0u;
            charconv_parts parts = { 0u, Least };

            std::memcpy(&bits, &_value, sizeof(bits));
            parts.mantissa = static_cast<charconv_wide>(bits & (top - 1u));
            bits           >>= Digits - 1;

            if (bits != 0u)
            {
                parts.mantissa  |= top;
                parts.exponent  += static_cast<int>(bits) - 1;
            }

            return parts;
        }

        /**
         * @brief Puts a value together by its bits.
         *
         * @param[in] _mantissa  the integer; no more bits than the type has.
         * @param[in] _exponent  the power of two.
         * @return the value.
         */
        template<typename Float>
        static RE_STD_INLINE
        Float
        join(
            charconv_wide _mantissa,
            int           _exponent
        ) RE_STD_NOEXCEPT
        {
            const Integer top   = static_cast<Integer>(1u) << (Digits - 1);
            Integer       bits  = static_cast<Integer>(_mantissa);
            Float         value = Float();

            if (bits >= top)
            {
                bits = (bits - top) |
                       (static_cast<Integer>(_exponent - Least + 1) <<
                        (Digits - 1));
            }

            std::memcpy(&value, &bits, sizeof(value));

            return value;
        }
    };

    // charconv_bits<24, 4>
    //   struct: float's bits.
    template<>
    struct charconv_bits<24, sizeof(uint_least32_t)>
        : charconv_ieee_bits<uint_least32_t, 24, -149>
    {};

#if RE_STD_INTERNAL_CHARCONV_IS_WIDE

    // charconv_bits<53, 8>
    //   struct: double's bits.
    template<>
    struct charconv_bits<53, sizeof(charconv_wide)>
        : charconv_ieee_bits<charconv_wide, 53, -1074>
    {};

#endif  // RE_STD_INTERNAL_CHARCONV_IS_WIDE

    /**
     * @brief Takes a value apart.
     *
     * @param[in] _value  the value; finite and greater than 0, of a type a
     *                    64-bit integer holds the bits of.
     * @return its parts.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    charconv_parts
    charconv_split(
        Float _value
    ) RE_STD_NOEXCEPT
    {
        typedef charconv_format<Float>                       format;
        typedef charconv_bits<format::digits, sizeof(Float)> bits;

        if ( bits::is_known &&
             (!re_std::is_constant_evaluated()) )
        {
            return bits::split(_value);
        }

        int         exponent = 0;
        const Float fraction = re_std::frexp(_value, &exponent);
        int         count    = format::digits;

        if ((exponent - count) < format::least)
        {
            count = exponent - format::least;
        }

        const charconv_parts parts =
        {
            static_cast<charconv_wide>(re_std::ldexp(fraction, count)),
            exponent - count
        };

        return parts;
    }

    /**
     * @brief Puts a value together.
     *
     * @param[in] _mantissa  the integer; no more bits than the type has.
     * @param[in] _exponent  the power of two; no less than the least.
     * @return the value, exactly.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    charconv_join(
        charconv_wide _mantissa,
        int           _exponent
    ) RE_STD_NOEXCEPT
    {
        typedef charconv_format<Float>                       format;
        typedef charconv_bits<format::digits, sizeof(Float)> bits;

        if ( bits::is_known &&
             (!re_std::is_constant_evaluated()) )
        {
            return bits::template join<Float>(_mantissa, _exponent);
        }

        return static_cast<Float>(
                   re_std::ldexp(static_cast<Float>(_mantissa), _exponent));
    }

    /**
     * @brief Tells whether a value has a minus sign, a zero or a NaN too.
     *
     * @param[in] _value  the value.
     * @return true if it has.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    bool
    charconv_is_negative(
        Float _value
    ) RE_STD_NOEXCEPT
    {
#if RE_STD_HAS_C99_MATH
        return re_std::signbit(_value);
#else
        return constant_signbit(_value);
#endif
    }

}  // internal

}  // re_std


#endif  // RE_STD_CHARCONV_INTERNAL_HPP
