/*******************************************************************************
* re_std [charconv]                                           charconv_exact.hpp
*
* The exact conversions of <charconv>, by big numbers:
*   The first digits of a value, as many as are asked for and rounded once; its
* shortest digits that read back as the same value; and the value nearest to a
* decimal number of any length. Each is right for every value of every binary
* floating-point type, by arithmetic with no error to bound.
*
*   A VALUE IS A FRACTION OF TWO BIG NUMBERS here, of which the power of ten is
* a factor of one, and its digits come of dividing, a limb's worth at a time.
* The method for the shortest digits is Steele and White's, with Burger and
* Dybvig's bounds: a bound itself counts where the value's last bit is 0, as
* reading rounds halves to even.
*
*   THE FAST PATHS COME FIRST: charconv_quick.hpp has them, and gives up where
* it cannot be sure. What is left for this header is a long double, more than 17
* digits, and the few values too close to a half to tell with 128 bits.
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
* path:      /include/re_std/cpp/charconv/charconv_exact.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BIG NUMBERS
    -----------
2.  THE FIRST DIGITS
    ----------------
3.  THE SHORTEST DIGITS
    -------------------
4.  THE NEAREST VALUE
    -----------------
*/

#ifndef RE_STD_CHARCONV_EXACT_HPP
#define RE_STD_CHARCONV_EXACT_HPP 1

// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "../cmath/representation.hpp"  // frexp, ldexp
#include "./charconv_internal.hpp"  // charconv_wide, charconv_format


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  BIG NUMBERS
//==============================================================================

    // charconv_big
    //   class: an integer of up to Limbs limbs, 0 or greater. Nothing checks
    // that a result fits: charconv_format has the room each use needs.
    template<int Limbs>
    class charconv_big
    {
    public:
        /**
         * @brief Makes 0.
         */
        RE_STD_CONSTEXPR_CPP14
        charconv_big() RE_STD_NOEXCEPT
            : m_limb(),
              m_size(0)
        {}

        /**
         * @brief Tells whether the number is 0.
         *
         * @return true if it is.
         */
        RE_STD_CONSTEXPR_CPP14
        bool
        is_zero() const RE_STD_NOEXCEPT
        {
            return m_size == 0;
        }

        /**
         * @brief Finds whether the number is odd.
         *
         * @return true if it is.
         */
        RE_STD_CONSTEXPR_CPP14
        bool
        is_odd() const RE_STD_NOEXCEPT
        {
            return (m_limb[0] & 1u) != 0u;
        }

        /**
         * @brief Counts the bits the number takes.
         *
         * @return the place of its top bit, from 1; 0 for 0.
         */
        RE_STD_CONSTEXPR_CPP14
        int
        bit_length() const RE_STD_NOEXCEPT
        {
            return (m_size == 0)
                ? 0
                : (((m_size - 1) * charconv_limb_bits) +
                   charconv_bit_length(m_limb[m_size - 1]));
        }

        /**
         * @brief Multiplies by a limb and adds one.
         *
         * @param[in] _factor  the factor.
         * @param[in] _addend  what is added.
         */
        RE_STD_CONSTEXPR_CPP14
        void
        multiply_add(
            charconv_limb _factor,
            charconv_limb _addend
        ) RE_STD_NOEXCEPT
        {
            charconv_wide carry = _addend;

            for (int i = 0; i < m_size; ++i)
            {
                carry     += static_cast<charconv_wide>(m_limb[i]) * _factor;
                m_limb[i] = charconv_low(carry);
                carry     >>= charconv_limb_bits;
            }

            if (carry != 0u)
            {
                m_limb[m_size] = charconv_low(carry);
                ++m_size;
            }

            return;
        }

        /**
         * @brief Multiplies by a power of five.
         *
         * @param[in] _power  the power, 0 or greater.
         */
        RE_STD_CONSTEXPR_CPP14
        void
        multiply_five(
            int _power
        ) RE_STD_NOEXCEPT
        {
            while (_power >= charconv_limb_fives)
            {
                multiply_add(charconv_limb_five, 0u);
                _power -= charconv_limb_fives;
            }

            if (_power > 0)
            {
                charconv_limb factor = 1u;

                while (_power > 0)
                {
                    factor = static_cast<charconv_limb>(factor * 5u);
                    --_power;
                }

                multiply_add(factor, 0u);
            }

            return;
        }

        /**
         * @brief Multiplies by a power of two.
         *
         * @param[in] _count  the power, 0 or greater.
         */
        RE_STD_CONSTEXPR_CPP14
        void
        shift_left(
            int _count
        ) RE_STD_NOEXCEPT
        {
            const int limbs = _count / charconv_limb_bits;
            const int bits  = _count % charconv_limb_bits;

            if (m_size == 0)
            {
                return;
            }

            charconv_limb above = 0u;

            for (int i = m_size - 1; i >= 0; --i)
            {
                const charconv_wide moved =
                    static_cast<charconv_wide>(m_limb[i]) << bits;

                m_limb[i + limbs + 1] = static_cast<charconv_limb>(
                    charconv_low(moved >> charconv_limb_bits) | above);
                above                 = charconv_low(moved);
            }

            m_limb[limbs] = above;

            for (int i = 0; i < limbs; ++i)
            {
                m_limb[i] = 0u;
            }

            m_size += limbs + 1;
            trim();

            return;
        }

        /**
         * @brief Compares with another.
         *
         * @param[in] _other  the other.
         * @return less than 0, 0 or greater, as the number is to the other.
         */
        RE_STD_CONSTEXPR_CPP14
        int
        compare(
            const charconv_big& _other
        ) const RE_STD_NOEXCEPT
        {
            if (m_size != _other.m_size)
            {
                return (m_size < _other.m_size) ? -1 : 1;
            }

            for (int i = m_size - 1; i >= 0; --i)
            {
                if (m_limb[i] != _other.m_limb[i])
                {
                    return (m_limb[i] < _other.m_limb[i]) ? -1 : 1;
                }
            }

            return 0;
        }

        /**
         * @brief Adds another.
         *
         * @param[in] _other  the other.
         */
        RE_STD_CONSTEXPR_CPP14
        void
        add(
            const charconv_big& _other
        ) RE_STD_NOEXCEPT
        {
            charconv_wide carry = 0u;

            for (int i = 0; ( (i < _other.m_size) || (carry != 0u) ); ++i)
            {
                carry     += static_cast<charconv_wide>(m_limb[i]);
                carry     += (i < _other.m_size) ? _other.m_limb[i] : 0u;
                m_limb[i] = charconv_low(carry);
                carry     >>= charconv_limb_bits;
                m_size    = (i < m_size) ? m_size : (i + 1);
            }

            return;
        }

        /**
         * @brief Divides by another, and keeps the remainder.
         *
         * @param[in] _divisor  the other, whose top limb has its top bit set.
         * @return the quotient, which has to fit a limb.
         */
        RE_STD_CONSTEXPR_CPP14
        charconv_limb
        divide(
            const charconv_big& _divisor
        ) RE_STD_NOEXCEPT
        {
            const int size = _divisor.m_size;

            if (m_size < size)
            {
                return 0u;
            }

            // the top two limbs by the top one and one more: never too much,
            // and too little by a few at most
            const charconv_wide top =
                (static_cast<charconv_wide>(m_limb[size]) <<
                 charconv_limb_bits) |
                m_limb[size - 1];
            const charconv_wide by       =
                static_cast<charconv_wide>(_divisor.m_limb[size - 1]) + 1u;
            charconv_limb       quotient = static_cast<charconv_limb>(top / by);

            subtract(_divisor, quotient);

            while (compare(_divisor) >= 0)
            {
                subtract(_divisor, 1u);
                ++quotient;
            }

            return quotient;
        }

    private:
        // the limbs, the least first; those from m_size on are 0
        charconv_limb m_limb[Limbs + 2];
        int           m_size;

        /**
         * @brief Leaves out the limbs at the top that are 0.
         */
        RE_STD_CONSTEXPR_CPP14
        void
        trim() RE_STD_NOEXCEPT
        {
            while ( (m_size > 0) &&
                    (m_limb[m_size - 1] == 0u) )
            {
                --m_size;
            }

            return;
        }

        /**
         * @brief Subtracts another times a limb, which is no greater.
         *
         * @param[in] _other   the other.
         * @param[in] _factor  the factor.
         */
        RE_STD_CONSTEXPR_CPP14
        void
        subtract(
            const charconv_big& _other,
            charconv_limb       _factor
        ) RE_STD_NOEXCEPT
        {
            if (_factor == 0u)
            {
                return;
            }

            charconv_wide taken = 0u;

            for (int i = 0; i < m_size; ++i)
            {
                taken += static_cast<charconv_wide>(_other.m_limb[i]) * _factor;

                const charconv_limb low = charconv_low(taken);

                taken     >>= charconv_limb_bits;
                taken     += (m_limb[i] < low) ? 1u : 0u;
                m_limb[i] = static_cast<charconv_limb>(m_limb[i] - low);
            }

            trim();

            return;
        }
    };

    /**
     * @brief Takes a value apart into a big number and a power of two.
     *
     * @param[out] _mantissa  receives the integer; 0 before.
     * @param[in]  _value     the value; finite and greater than 0.
     * @return the power.
     */
    template<typename Float,
             int Limbs>
    RE_STD_CONSTEXPR_CPP14
    int
    charconv_split_big(
        charconv_big<Limbs>& _mantissa,
        Float                _value
    ) RE_STD_NOEXCEPT
    {
        typedef charconv_format<Float> format;

        int   exponent = 0;
        Float fraction = re_std::frexp(_value, &exponent);
        int   count    = format::digits;

        if ((exponent - count) < format::least)
        {
            count = exponent - format::least;
        }

        // a limb at a time from the top, the first one what is left over
        int step = count % charconv_limb_bits;

        for (int left = count; left > 0; left -= step)
        {
            step     = ( (step == 0) || (left != count) ) ? charconv_limb_bits
                                                          : step;
            fraction = re_std::ldexp(fraction, step);

            const charconv_limb limb = static_cast<charconv_limb>(fraction);

            fraction -= static_cast<Float>(limb);
            _mantissa.shift_left(step);
            _mantissa.multiply_add(1u, limb);
        }

        return exponent - count;
    }


//==============================================================================
// 2.  THE FIRST DIGITS
//==============================================================================

    /**
     * @brief Guesses the decimal exponent of a value.
     *
     * @param[in] _exponent  the value's exponent of two: the value is no less
     *                       than two to it, and less than twice that.
     * @return the greatest power of ten no greater than the value, or one off.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    int
    charconv_guess_decimal(
        int _exponent
    ) RE_STD_NOEXCEPT
    {
        // log10(2) is 78913 / 2^18 to seven digits
        const long scaled = static_cast<long>(_exponent) * 78913L;

        return static_cast<int>( (scaled >= 0L)
                                     ? (scaled / 262144L)
                                     : -((262143L - scaled) / 262144L) );
    }

    /**
     * @brief Adds one to the last of a row of decimal digits.
     *
     * @param[in,out] _digits  the digits. All nines become a 1 and zeros.
     * @param[in]     _count   how many.
     * @return true if they were all nines, so that the exponent grows by 1.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    bool
    charconv_round_up(
        char* _digits,
        int   _count
    ) RE_STD_NOEXCEPT
    {
        int last = _count - 1;

        while ( (last >= 0) &&
                (_digits[last] == '9') )
        {
            _digits[last] = '0';
            --last;
        }

        if (last >= 0)
        {
            ++_digits[last];

            return false;
        }

        if (_count > 0)
        {
            _digits[0] = '1';
        }

        return true;
    }

    // charconv_exact
    //   class: a value as a fraction, its power of ten taken out, whose digits
    // are read off once.
    template<typename Float>
    class charconv_exact
    {
        // number
        //   type: a big number with room for it.
        typedef charconv_big<charconv_format<Float>::print_limbs> number;

    public:
        /**
         * @brief Takes a value.
         *
         * @param[in] _value  the value; finite and greater than 0.
         */
        explicit RE_STD_CONSTEXPR_CPP14
        charconv_exact(
            Float _value
        ) RE_STD_NOEXCEPT
            : m_over(),
              m_under(),
              m_exponent(0)
        {
            const int power = charconv_split_big(m_over, _value);

            m_exponent = charconv_guess_decimal(
                             (power + m_over.bit_length()) - 1);
            m_under.multiply_add(1u, 1u);

            // over / under is the value / 10^exponent, the twos of the ten
            // counted with the value's
            if (m_exponent >= 0)
            {
                m_under.multiply_five(m_exponent);
            }
            else
            {
                m_over.multiply_five(-m_exponent);
            }

            if (power >= m_exponent)
            {
                m_over.shift_left(power - m_exponent);
            }
            else
            {
                m_under.shift_left(m_exponent - power);
            }

            // the guess may be one off
            if (m_over.compare(m_under) < 0)
            {
                m_over.multiply_add(10u, 0u);
                --m_exponent;
            }
            else
            {
                number ten = m_under;

                ten.multiply_add(10u, 0u);

                if (m_over.compare(ten) >= 0)
                {
                    m_under = ten;
                    ++m_exponent;
                }
            }

            const int spare = (charconv_limb_bits -
                               (m_under.bit_length() % charconv_limb_bits)) %
                              charconv_limb_bits;

            m_over.shift_left(spare);
            m_under.shift_left(spare);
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
            return m_exponent;
        }

        /**
         * @brief Writes the first digits, the last of them rounded, a half to
         *        the even one. Once only: nothing is left after.
         *
         * @param[out] _to     receives the digits.
         * @param[in]  _count  how many, 0 or more.
         * @return true if they were rounded up to the next power of ten, a 1
         *         and zeros; with a _count of 0 the 1 is not written.
         */
        RE_STD_CONSTEXPR_CPP14
        bool
        write(
            char* _to,
            int   _count
        ) RE_STD_NOEXCEPT
        {
            int written = 0;

            if (_count > 0)
            {
                _to[0]  = charconv_figures[m_over.divide(m_under)];
                written = 1;
            }
            else
            {
                // all of the value is what is left to round
                m_under.multiply_add(5u, 0u);

                return m_over.compare(m_under) > 0;
            }

            while ( (written < _count) &&
                    (!m_over.is_zero()) )
            {
                int           block = _count - written;
                charconv_limb ten   = 1u;

                if (block >= charconv_limb_digits)
                {
                    block = charconv_limb_digits;
                    ten   = charconv_limb_ten;
                }
                else
                {
                    for (int i = 0; i < block; ++i)
                    {
                        ten = static_cast<charconv_limb>(ten * 10u);
                    }
                }

                m_over.multiply_add(ten, 0u);
                charconv_write_digits(_to + written,
                                      m_over.divide(m_under),
                                      block);
                written += block;
            }

            while (written < _count)
            {
                _to[written] = '0';
                ++written;
            }

            m_over.shift_left(1);

            const int half = m_over.compare(m_under);

            if ( (half > 0) ||
                 ( (half == 0) &&
                   (((_to[_count - 1] - '0') % 2) != 0) ) )
            {
                return charconv_round_up(_to, _count);
            }

            return false;
        }

    private:
        number m_over;
        number m_under;
        int    m_exponent;
    };


//==============================================================================
// 3.  THE SHORTEST DIGITS
//==============================================================================

    /**
     * @brief Finds the fewest digits that read back as the value, and of those
     *        the nearest to it.
     *
     * @param[out] _to        receives the digits; no more than 40.
     * @param[out] _exponent  receives the first one's power of ten.
     * @param[in]  _value     the value; finite and greater than 0.
     * @return how many digits.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    int
    charconv_shortest_exact(
        char* _to,
        int*  _exponent,
        Float _value
    ) RE_STD_NOEXCEPT
    {
        typedef charconv_format<Float>            format;
        typedef charconv_big<format::print_limbs> number;

        number     over;
        number     under;
        number     below;
        number     above;
        int        power    = charconv_split_big(over, _value);
        const int  length   = over.bit_length();
        const bool even     = !over.is_odd();
        int        exponent = charconv_guess_decimal((power + length) - 1);

        // a power of two has the value below it only half as far away as the
        // one above, unless it is the least normal one
        int        lone     = 0;
        const int  digits   = format::digits;

        if ( (length == digits) &&
             (power > format::least) )
        {
            number only;

            only.multiply_add(1u, 1u);
            only.shift_left(length - 1);
            lone = (over.compare(only) == 0) ? 1 : 0;
        }

        // over / under is twice the value, or four times, over ten to the
        // exponent; below and above are the ways to the two bounds as such
        over.shift_left(1 + lone);
        under.multiply_add(1u, 1u);
        under.shift_left(1 + lone);
        below.multiply_add(1u, 1u);
        above.multiply_add(1u, 1u);
        above.shift_left(lone);

        if (exponent >= 0)
        {
            under.multiply_five(exponent);
        }
        else
        {
            over.multiply_five(-exponent);
            below.multiply_five(-exponent);
            above.multiply_five(-exponent);
        }

        power -= exponent;

        if (power >= 0)
        {
            over.shift_left(power);
            below.shift_left(power);
            above.shift_left(power);
        }
        else
        {
            under.shift_left(-power);
        }

        // the exponent is right if the upper bound is no less than one and less
        // than ten, which is itself in reach if the bound counts
        for (;;)
        {
            number high = over;

            high.add(above);

            const int least = high.compare(under);

            if ( (least < 0) ||
                 ( (least == 0) && !even ) )
            {
                over.multiply_add(10u, 0u);
                below.multiply_add(10u, 0u);
                above.multiply_add(10u, 0u);
                --exponent;

                continue;
            }

            number ten = under;

            ten.multiply_add(10u, 0u);

            const int most = high.compare(ten);

            if ( (most < 0) ||
                 ( (most == 0) && !even ) )
            {
                break;
            }

            under = ten;
            ++exponent;
        }

        const int spare = (charconv_limb_bits -
                           (under.bit_length() % charconv_limb_bits)) %
                          charconv_limb_bits;

        over.shift_left(spare);
        under.shift_left(spare);
        below.shift_left(spare);
        above.shift_left(spare);

        int count = 0;

        for (;;)
        {
            const int digit = static_cast<int>(over.divide(under));
            const int low   = over.compare(below);
            number    high  = over;

            high.add(above);

            const int  over_one = high.compare(under);
            const bool can_stop = ( (low < 0) ||
                                    ( (low == 0) && even ) );
            const bool can_rise = ( (over_one > 0) ||
                                    ( (over_one == 0) && even ) );

            if ( !can_stop &&
                 !can_rise )
            {
                _to[count] = charconv_figures[digit];
                ++count;
                over.multiply_add(10u, 0u);
                below.multiply_add(10u, 0u);
                above.multiply_add(10u, 0u);

                continue;
            }

            bool rise = can_rise;

            if ( can_stop &&
                 can_rise )
            {
                over.shift_left(1);

                const int half = over.compare(under);

                rise = ( (half > 0) ||
                         ( (half == 0) &&
                           ((digit % 2) != 0) ) );
            }

            _to[count] = charconv_figures[digit];
            ++count;

            if ( rise &&
                 charconv_round_up(_to, count) )
            {
                ++exponent;
            }

            break;
        }

        // rounding up may have left zeros
        while ( (count > 1) &&
                (_to[count - 1] == '0') )
        {
            --count;
        }

        *_exponent = exponent;

        return count;
    }


//==============================================================================
// 4.  THE NEAREST VALUE
//==============================================================================

    // charconv_decimal
    //   struct: a decimal number as it stands in a text.
    struct charconv_decimal
    {
        // where its digits start, the first that is not 0, and where they end;
        // there may be a point among them
        const char* first;
        const char* last;

        // how many digits there are, and the power of ten the last one counts
        long        count;
        long        exponent;
    };

    /**
     * @brief Finds the value nearest to a fraction times a power of two, a half
     *        to the even one.
     *
     * @param[in,out] _over   the numerator, not 0; nothing of use after.
     * @param[in,out] _under  the denominator; nothing of use after.
     * @param[in]     _power  the power of two.
     * @return the value; 0 if it is nearer to 0 than to the least, an infinity
     *         if there is none so great.
     */
    template<typename Float,
             int Limbs>
    RE_STD_CONSTEXPR_CPP14
    Float
    charconv_nearest_ratio(
        charconv_big<Limbs>& _over,
        charconv_big<Limbs>& _under,
        int                  _power
    ) RE_STD_NOEXCEPT
    {
        typedef charconv_format<Float> format;

        const Float infinity = numeric_limits<Float>::infinity();
        const int   digits   = format::digits;
        const int   least    = format::least;
        const int   most     = format::most;

        // the two are brought to one length, so that their quotient is from a
        // half to less than two; the value is it times two to _power
        const int ahead = _over.bit_length() - _under.bit_length();

        if (ahead >= 0)
        {
            _under.shift_left(ahead);
        }
        else
        {
            _over.shift_left(-ahead);
        }

        _power += ahead;

        const int spare = (charconv_limb_bits -
                           (_under.bit_length() % charconv_limb_bits)) %
                          charconv_limb_bits;

        _over.shift_left(spare);
        _under.shift_left(spare);

        if (_over.compare(_under) < 0)
        {
            _over.shift_left(1);
            --_power;
        }

        // now it is from one to less than two, and _power is the exponent of
        // the value's top bit: how many bits it keeps follows
        const int bits = ((_power - (digits - 1)) < least)
                             ? ((_power - least) + 1)
                             : digits;

        if ( (bits < 0) ||
             (_power >= most) )
        {
            return (bits < 0) ? Float() : infinity;
        }

        // the quotient's bits, a limb of them at a time; none if the value is
        // less than the least one, and then only a half of that is of interest
        Float result = Float();
        bool  is_odd = false;
        int   step   = 0;

        if (bits > 0)
        {
            result = static_cast<Float>(_over.divide(_under));
            is_odd = true;
        }
        else
        {
            _under.shift_left(1);
        }

        for (int left = bits - 1; left > 0; left -= step)
        {
            step = (left < charconv_limb_bits) ? left : charconv_limb_bits;
            _over.shift_left(step);

            const charconv_limb limb = _over.divide(_under);

            result = static_cast<Float>(re_std::ldexp(result, step)) +
                     static_cast<Float>(limb);
            is_odd = ((limb & 1u) != 0u);
        }

        _over.shift_left(1);

        const int half = _over.compare(_under);

        if ( (half > 0) ||
             ( (half == 0) && is_odd ) )
        {
            result += static_cast<Float>(1);
        }

        _power -= (bits > 0) ? (bits - 1) : 0;

        // rounded up to two to the most, which no value is
        if ( (_power == (most - digits)) &&
             (result == static_cast<Float>(re_std::ldexp(static_cast<Float>(1),
                                                         digits))) )
        {
            return infinity;
        }

        return static_cast<Float>(
                   re_std::ldexp(result, (bits > 0) ? _power : least));
    }

    /**
     * @brief Finds the value nearest to a decimal number, a half to the even
     *        one.
     *
     * @param[in] _number  the number, greater than 0.
     * @return the value; 0 if it is nearer to 0 than to the least, an infinity
     *         if there is none so great.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    charconv_nearest_exact(
        const charconv_decimal& _number
    ) RE_STD_NOEXCEPT
    {
        typedef charconv_format<Float>           format;
        typedef charconv_big<format::read_limbs> number;

        const int least = format::least;
        const int most  = format::most;

        // the first digit's power of ten tells what is out of reach by far
        const long place = (_number.count + _number.exponent) - 1;

        if (place > ((most * 4L) / 13L))
        {
            return numeric_limits<Float>::infinity();
        }

        if (place < (((least * 4L) / 13L) - 2L))
        {
            return Float();
        }

        number over;
        number under;
        long   exponent = _number.exponent;
        long   taken    = 0;

        // the digits, a limb's worth at a time. Past what any value or half
        // way between two has, it matters only whether one is not 0
        charconv_limb block     = 0u;
        charconv_limb ten       = 1u;
        int           in_block  = 0;
        const long    limit     = format::decimals;
        const long    kept      = (_number.count < limit) ? _number.count
                                                          : limit;
        const char*   at        = _number.first;
        bool          is_longer = false;

        for (; taken < kept; ++at)
        {
            const int figure = charconv_figure_of(*at);

            if (figure < 10)
            {
                block = static_cast<charconv_limb>((block * 10u) +
                                                   static_cast<unsigned>(
                                                       figure));
                ten   = static_cast<charconv_limb>(ten * 10u);
                ++in_block;
                ++taken;

                if (in_block == charconv_limb_digits)
                {
                    over.multiply_add(ten, block);
                    block    = 0u;
                    ten      = 1u;
                    in_block = 0;
                }
            }
        }

        over.multiply_add(ten, block);

        for (; ( (at != _number.last) && !is_longer ); ++at)
        {
            const int figure = charconv_figure_of(*at);

            is_longer = ( (figure > 0) &&
                          (figure < 10) );
        }

        exponent += _number.count - kept;

        if (is_longer)
        {
            over.multiply_add(10u, 1u);
            --exponent;
        }

        under.multiply_add(1u, 1u);

        if (exponent >= 0)
        {
            over.multiply_five(static_cast<int>(exponent));
        }
        else
        {
            under.multiply_five(static_cast<int>(-exponent));
        }

        return charconv_nearest_ratio<Float>(over,
                                             under,
                                             static_cast<int>(exponent));
    }

    /**
     * @brief Finds the value nearest to a hexadecimal number, a half to the
     *        even one.
     *
     * @param[in] _number    the number, greater than 0; its exponent is less
     *                       than 0 by the digits after the point.
     * @param[in] _exponent  the power of two it is multiplied by.
     * @return the value; 0 or an infinity if it is out of range.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    charconv_nearest_binary(
        const charconv_decimal& _number,
        long                    _exponent
    ) RE_STD_NOEXCEPT
    {
        typedef charconv_format<Float>                 format;
        typedef charconv_big<256 / charconv_limb_bits> number;

        // more digits than a value has; past them, only whether one is not 0
        const long  limit = (format::digits / 4) + 4;
        number      over;
        number      under;
        long        taken = 0;
        const char* at    = _number.first;
        bool        more  = false;

        for (; at != _number.last; ++at)
        {
            const int figure = charconv_figure_of(*at);

            if (figure >= 16)
            {
                continue;
            }

            if (taken < limit)
            {
                over.multiply_add(16u, static_cast<charconv_limb>(figure));
            }
            else
            {
                more = ( more || (figure != 0) );
            }

            ++taken;
        }

        over.multiply_add(2u, more ? 1u : 0u);
        under.multiply_add(1u, 1u);

        const long left  = (taken > limit) ? (taken - limit) : 0;
        const long power = (_exponent + ((_number.exponent + left) * 4)) - 1;

        // far enough for any type, and near enough for an int
        const long beyond = 100000L;
        const long bound  = (power < -beyond) ? -beyond : power;

        return charconv_nearest_ratio<Float>(
                   over,
                   under,
                   static_cast<int>((bound > beyond) ? beyond : bound));
    }

}  // internal

}  // re_std


#endif  // RE_STD_CHARCONV_EXACT_HPP
