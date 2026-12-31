/*******************************************************************************
* re_std [charconv]                                           charconv_quick.hpp
*
* The fast paths of <charconv>, by one multiplication with a power of ten:
*   The shortest digits of a float or a double, up to 17 digits of any value of
* 64 bits or fewer, and the value nearest to a decimal number of 19 digits or
* fewer.
*
*   EACH IS RIGHT OR SAYS IT CANNOT TELL. A power is kept to 128 bits, cut, so a
* product is short of the true one by less than a unit in its 128th bit. Where
* that unit could change how the result is rounded the function returns false,
* and charconv_exact.hpp does the work. The shortest digits need no such way
* out: Giulietti's proof has it that 126 bits are enough for a double.
*
*   THE SHORTEST DIGITS ARE SCHUBFACH'S, Raffaello Giulietti's method: the value
* and its two bounds are brought to a power of ten where the interval holds one
* or a few integers, and one of them is the answer.
*
*   THEY ARE NOT HERE WITHOUT A 64-BIT INTEGER, in ISO strict C++98 on a 32-bit
* system, where the exact conversions do everything.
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
* path:      /include/re_std/cpp/charconv/charconv_quick.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PRODUCTS OF 128 BITS AND MORE
    -----------------------------
2.  THE SHORTEST DIGITS
    -------------------
3.  THE FIRST DIGITS
    ----------------
4.  THE NEAREST VALUE
    -----------------
*/

#ifndef RE_STD_CHARCONV_QUICK_HPP
#define RE_STD_CHARCONV_QUICK_HPP 1

// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "./charconv_internal.hpp"  // charconv_wide, charconv_parts
#include "./charconv_powers.hpp"    // charconv_powers

#if RE_STD_INTERNAL_CHARCONV_IS_WIDE


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  PRODUCTS OF 128 BITS AND MORE
//==============================================================================

    // charconv_long
    //   struct: an integer of 192 bits, in three words of 64.
    struct charconv_long
    {
        // the words, the greatest first
        charconv_wide high;
        charconv_wide middle;
        charconv_wide low;
    };

    /**
     * @brief Multiplies two 64-bit integers.
     *
     * @param[out] _high   receives the product's high 64 bits.
     * @param[in]  _left   one.
     * @param[in]  _right  the other.
     * @return the product's low 64 bits.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    charconv_wide
    charconv_multiply(
        charconv_wide& _high,
        charconv_wide  _left,
        charconv_wide  _right
    ) RE_STD_NOEXCEPT
    {
        const charconv_wide left_low   = _left & 0xFFFFFFFFu;
        const charconv_wide left_high  = _left >> 32;
        const charconv_wide right_low  = _right & 0xFFFFFFFFu;
        const charconv_wide right_high = _right >> 32;
        const charconv_wide low        = left_low * right_low;
        const charconv_wide cross      = (left_high * right_low) + (low >> 32);
        const charconv_wide other      = (left_low * right_high) +
                                         (cross & 0xFFFFFFFFu);

        _high = ((left_high * right_high) + (cross >> 32)) + (other >> 32);

        return (other << 32) | (low & 0xFFFFFFFFu);
    }

    /**
     * @brief Finds a power of ten, as an integer of 128 bits.
     *
     * @param[in] _power  which; in the table.
     * @return the integer in high and middle, its top bit set, cut.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    charconv_long
    charconv_power(
        int _power
    ) RE_STD_NOEXCEPT
    {
        const uint_least32_t* const row =
            charconv_powers[_power - charconv_least_power];
        const charconv_long         power =
        {
            (static_cast<charconv_wide>(row[0]) << 32) | row[1],
            (static_cast<charconv_wide>(row[2]) << 32) | row[3],
            0u
        };

        return power;
    }

    /**
     * @brief Finds the exponent of two that goes with a power of ten.
     *
     * @param[in] _power  the power of ten; from -1200 to 1200.
     * @return the greatest power of two no greater than it.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    int
    charconv_binary_exponent(
        int _power
    ) RE_STD_NOEXCEPT
    {
        // log2(10) is 1741647 / 2^19 to seven digits
        const long scaled = static_cast<long>(_power) * 1741647L;

        return static_cast<int>( (scaled >= 0L)
                                     ? (scaled / 524288L)
                                     : -((524287L - scaled) / 524288L) );
    }

    /**
     * @brief Tells whether the table has a power of ten without cutting it.
     *
     * @param[in] _power  the power.
     * @return true if it has.
     */
    RE_STD_CONSTEXPR_INLINE
    bool
    charconv_is_whole_power(
        int _power
    ) RE_STD_NOEXCEPT
    {
        return ( (_power >= 0) &&
                 (_power <= 55) );
    }

    /**
     * @brief Multiplies an integer by a power of ten.
     *
     * @param[in] _value  the integer.
     * @param[in] _power  which power; in the table.
     * @return the product with the table's integer, all of it.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    charconv_long
    charconv_times_power(
        charconv_wide _value,
        int           _power
    ) RE_STD_NOEXCEPT
    {
        const charconv_long power   = charconv_power(_power);
        charconv_wide       carry   = 0u;
        charconv_long       product = { 0u, 0u, 0u };

        product.low    = charconv_multiply(carry, _value, power.middle);
        product.middle = charconv_multiply(product.high, _value, power.high) +
                         carry;

        if (product.middle < carry)
        {
            ++product.high;
        }

        return product;
    }


//==============================================================================
// 2.  THE SHORTEST DIGITS
//==============================================================================

    /**
     * @brief Multiplies by a power of ten rounded up, and rounds to odd: the
     *        last bit is set if anything was cut off.
     *
     * @param[in] _power  the power of ten, 128 bits.
     * @param[in] _value  the integer.
     * @return the product over 2^128.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    charconv_wide
    charconv_round_to_odd(
        const charconv_long& _power,
        charconv_wide        _value
    ) RE_STD_NOEXCEPT
    {
        charconv_wide       carry  = 0u;
        charconv_wide       high   = 0u;
        const charconv_wide middle =
            charconv_multiply(high, _value, _power.high);

        static_cast<void>(charconv_multiply(carry, _value, _power.middle));

        const charconv_wide sum = middle + carry;

        high += (sum < carry) ? 1u : 0u;

        return high | static_cast<charconv_wide>(sum > 1u);
    }

    /**
     * @brief Finds the fewest digits that read back as a double or a float, and
     *        of those the nearest to it.
     *
     * @param[out] _exponent   receives the power of ten the digits count.
     * @param[in]  _parts      the value, greater than 0.
     * @param[in]  _is_lone    whether the value is a power of two with a value
     *                         below it half as far away as the one above.
     * @return the digits, as an integer; there may be zeros at its end.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    charconv_wide
    charconv_shortest_quick(
        int*                  _exponent,
        const charconv_parts& _parts,
        bool                  _is_lone
    ) RE_STD_NOEXCEPT
    {
        const charconv_wide mantissa = _parts.mantissa;
        const int           two      = _parts.exponent;

        // an integer with no more digits than its bits hold: itself
        if ( (two <= 0)   &&
             (two > -53)  &&
             ((mantissa & ((static_cast<charconv_wide>(1u) << -two) - 1u)) ==
              0u) )
        {
            *_exponent = 0;

            return mantissa >> -two;
        }

        // the bounds and the value, times four
        const charconv_wide odd   = mantissa & 1u;
        const charconv_wide lower = ((mantissa * 4u) - 2u) +
                                    (_is_lone ? 1u : 0u);
        const charconv_wide value = mantissa * 4u;
        const charconv_wide upper = (mantissa * 4u) + 2u;

        // the power of ten no greater than the interval is long: floor of
        // log10(2^two), or of log10(3/4 * 2^two)
        const long scaled = (static_cast<long>(two) * 1262611L) -
                            (_is_lone ? 524031L : 0L);
        const int  ten    = static_cast<int>( (scaled >= 0L)
                                                  ? (scaled / 4194304L)
                                                  : -((4194303L - scaled) /
                                                      4194304L) );
        const int  shift  = (two + charconv_binary_exponent(-ten)) + 1;

        // the power, rounded up unless it is whole
        charconv_long power = charconv_power(-ten);

        if (!charconv_is_whole_power(-ten))
        {
            ++power.middle;
            power.high += (power.middle == 0u) ? 1u : 0u;
        }

        const charconv_wide below  =
            charconv_round_to_odd(power, lower << shift) + odd;
        const charconv_wide middle =
            charconv_round_to_odd(power, value << shift);
        const charconv_wide above  =
            charconv_round_to_odd(power, upper << shift) - odd;
        const charconv_wide whole  = middle / 4u;

        *_exponent = ten;

        // one digit fewer, if just one of the two such is in the interval
        if (whole >= 10u)
        {
            const charconv_wide shorter   = whole / 10u;
            const bool          low_fits  = (below <= (shorter * 40u));
            const bool          high_fits =
                (((shorter * 40u) + 40u) <= above);

            if (low_fits != high_fits)
            {
                *_exponent = ten + 1;

                return shorter + (high_fits ? 1u : 0u);
            }
        }

        // else this many, if just one is; and else the nearer
        const bool low_fits  = (below <= (whole * 4u));
        const bool high_fits = (((whole * 4u) + 4u) <= above);

        if (low_fits != high_fits)
        {
            return whole + (high_fits ? 1u : 0u);
        }

        const charconv_wide half = (whole * 4u) + 2u;
        const bool          rise = ( (middle > half) ||
                                     ( (middle == half) &&
                                       ((whole & 1u) != 0u) ) );

        return whole + (rise ? 1u : 0u);
    }


//==============================================================================
// 3.  THE FIRST DIGITS
//==============================================================================

    // charconv_quick
    //   class: a value whose first digits a single product gives.
    class charconv_quick
    {
    public:
        /**
         * @brief Takes a value.
         *
         * @param[in] _parts  the value, greater than 0.
         */
        explicit RE_STD_CONSTEXPR_CPP14
        charconv_quick(
            const charconv_parts& _parts
        ) RE_STD_NOEXCEPT
            : m_mantissa(_parts.mantissa),
              m_two(_parts.exponent),
              m_ten(0),
              m_is_known(false)
        {
            // the top bit up, so that a product has as many bits as it can
            const int length = charconv_bit_length(m_mantissa);

            m_mantissa <<= 64 - length;
            m_two      -= 64 - length;

            // floor of log10 of a power of two is the exponent, or one less
            const int  top    = m_two + 63;
            const long scaled = static_cast<long>(top) * 78913L;

            m_ten = static_cast<int>( (scaled >= 0L)
                                          ? (scaled / 262144L)
                                          : -((262143L - scaled) / 262144L) );

            if ( (m_ten <= -charconv_most_power)     ||
                 (m_ten >= charconv_most_power - 1)  ||
                 (top < -1080) )
            {
                return;
            }

            // the next power of ten is compared by its integer. The value has
            // zeros below its 64th bit and the integer is cut, so it is no
            // greater than the power just when it is no greater than that
            const int           next = m_ten + 1;
            const int           two  = charconv_binary_exponent(next);
            const charconv_long ten  = charconv_power(next);
            const bool          same = (m_mantissa == ten.high);

            if ( (top > two) ||
                 ( (top == two) &&
                   ( (m_mantissa > ten.high) ||
                     ( same                &&
                       (ten.middle == 0u)  &&
                       charconv_is_whole_power(next) ) ) ) )
            {
                ++m_ten;
            }

            m_is_known = true;
        }

        /**
         * @brief Tells whether the value is in the table's range.
         *
         * @return true if exponent() is right.
         */
        RE_STD_CONSTEXPR_CPP14
        bool
        is_known() const RE_STD_NOEXCEPT
        {
            return m_is_known;
        }

        /**
         * @brief Finds the value's decimal exponent.
         *
         * @return the greatest power of ten no greater than the value.
         */
        RE_STD_CONSTEXPR_CPP14
        int
        exponent() const RE_STD_NOEXCEPT
        {
            return m_ten;
        }

        /**
         * @brief Finds the first digits, the last of them rounded, a half to
         *        the even one.
         *
         * @param[out] _digits  receives them, as an integer; ten to _count if
         *                      they were rounded up so far.
         * @param[in]  _count   how many, from 0 to 17.
         * @return false if the product cannot tell.
         */
        RE_STD_CONSTEXPR_CPP14
        bool
        first_digits(
            charconv_wide* _digits,
            int            _count
        ) const RE_STD_NOEXCEPT
        {
            const int power = (_count - 1) - m_ten;

            if ( (power < charconv_least_power) ||
                 (power > charconv_most_power) )
            {
                return false;
            }

            const charconv_long product =
                charconv_times_power(m_mantissa, power);

            // the product's exponent of two: the digits are its bits above
            // that, at the top 64 but shift
            const int shift = -((m_two + charconv_binary_exponent(power)) +
                                1);

            if ( (shift < 1) ||
                 (shift > 64) )
            {
                return false;
            }

            const charconv_wide whole = (shift == 64)
                                            ? 0u
                                            : (product.high >> shift);
            const charconv_wide half  =
                static_cast<charconv_wide>(1u) << (shift - 1);
            const charconv_wide rest  = (shift == 64)
                ? product.high
                : (product.high & ((half << 1) - 1u));
            const bool          exact = charconv_is_whole_power(power);
            const bool          none  = ( (product.middle == 0u) &&
                                          (product.low == 0u) );

            if ( !exact               &&
                 (rest == half - 1u)  &&
                 ((product.middle + 1u) == 0u) )
            {
                // less than a half, by less than the power was cut by
                return false;
            }

            const bool is_half = ( exact && none && (rest == half) );

            *_digits = whole +
                       ( ( (rest >= half) &&
                           ( !is_half || ((whole & 1u) != 0u) ) )
                             ? 1u
                             : 0u );

            return true;
        }

    private:
        // the value's integer, its top bit set, and exponent of two
        charconv_wide m_mantissa;
        int           m_two;

        // its decimal exponent, and whether that could be found
        int           m_ten;
        bool          m_is_known;
    };


//==============================================================================
// 4.  THE NEAREST VALUE
//==============================================================================

    /**
     * @brief Finds the value nearest to an integer times a power of ten, a half
     *        to the even one.
     *
     * @param[out] _parts   receives the value; a mantissa of 0 for 0, and an
     *                      exponent of _most for what is too great.
     * @param[in]  _value   the integer, not 0.
     * @param[in]  _power   the power of ten.
     * @param[in]  _digits  how many bits the type's values have, 64 at most.
     * @param[in]  _least   the exponent of its least bit.
     * @param[in]  _most    its values are less than two to this.
     * @return false if the product cannot tell.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    bool
    charconv_nearest_quick(
        charconv_parts* _parts,
        charconv_wide   _value,
        long            _power,
        int             _digits,
        int             _least,
        int             _most
    ) RE_STD_NOEXCEPT
    {
        if ( (_power < charconv_least_power) ||
             (_power > charconv_most_power) )
        {
            return false;
        }

        const int     power   = static_cast<int>(_power);
        const int     length  = charconv_bit_length(_value);
        charconv_long product =
            charconv_times_power(_value << (64 - length), power);
        int           top     = (length + charconv_binary_exponent(power));

        // the top bit up: it was there or one below
        if ((product.high >> 63) == 0u)
        {
            product.high   = (product.high << 1) | (product.middle >> 63);
            product.middle = (product.middle << 1) | (product.low >> 63);
            product.low    <<= 1;
            --top;
        }

        // top is the exponent of the value's top bit; how many bits it keeps
        // follows
        int bits = _digits;

        if ((top - (_digits - 1)) < _least)
        {
            bits = (top - _least) + 1;
        }

        if (bits < 0)
        {
            _parts->mantissa = 0u;
            _parts->exponent = _least;

            return true;
        }

        const bool    exact = charconv_is_whole_power(power);
        charconv_wide whole = 0u;
        charconv_wide rest  = product.middle;
        charconv_wide more  = product.low;

        // the bits kept in whole, and those cut in rest from its top down
        if (bits == 64)
        {
            whole = product.high;
        }
        else if (bits == 0)
        {
            rest = product.high;
            more |= product.middle;
        }
        else
        {
            whole = product.high >> (64 - bits);
            rest  = (product.high << bits) | (product.middle >> (64 - bits));
            more  |= product.middle << bits;
        }

        const charconv_wide half = static_cast<charconv_wide>(1u) << 63;

        // the true product is above this one by less than two of the middle
        // word's units; with bits to spare that is less than one of rest's
        if ( !exact         &&
             (rest < half)  &&
             (rest >= (half - 2u)) )
        {
            return false;
        }

        const bool is_half = ( exact && (rest == half) && (more == 0u) );

        if ( (rest >= half) &&
             ( !is_half || ((whole & 1u) != 0u) ) )
        {
            ++whole;

            if ( (whole == 0u) ||
                 ( (_digits < 64) && ((whole >> _digits) != 0u) ) )
            {
                // rounded up to the next power of two
                whole = static_cast<charconv_wide>(1u) << (_digits - 1);
                ++top;
            }
        }

        _parts->mantissa = whole;
        _parts->exponent = (bits < _digits) ? _least : (top - (_digits - 1));

        if (top >= _most)
        {
            _parts->exponent = _most;
        }

        return true;
    }

}  // internal

}  // re_std

#endif  // RE_STD_INTERNAL_CHARCONV_IS_WIDE


#endif  // RE_STD_CHARCONV_QUICK_HPP
