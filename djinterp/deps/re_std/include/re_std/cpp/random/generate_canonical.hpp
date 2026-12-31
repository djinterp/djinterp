/*******************************************************************************
* re_std [random]                                         generate_canonical.hpp
*
* The function template generate_canonical:
*   A floating-point number in [0, 1), of as many random digits as are asked
* for, from a generator's integers.
*
*   THE METHOD IS C++26'S AT EVERY LEVEL (P0952, which the committee applied to
* C++23 too): the draws are put together as one exact integer, what is past the
* last whole part of the range is drawn again, and the quotient fits the type
* without rounding. So every result is a multiple of 2^-d, each as likely as
* another, and none is 1. A library with the older wording rounds its sum: it
* differs from this in the last digits, and can give exactly 1.
*
*   THE DRAWS ARE ONE where the generator has the digits: a double takes one of
* mt19937_64's numbers and two of mt19937's.
*
* HOW TO USE
* ----------
*   Include this header for re_std::generate_canonical, part of re_std's
* <random>.
*
*     re_std::mt19937 engine;
*
*     re_std::generate_canonical<double, 53>(engine);    // in [0, 1)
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
* path:      /include/re_std/cpp/random/generate_canonical.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A NUMBER OF TWELVE DIGITS
    -------------------------
2.  THE THREE WAYS
    --------------
3.  GENERATE_CANONICAL
    ------------------
*/

#ifndef RE_STD_RANDOM_GENERATE_CANONICAL_HPP
#define RE_STD_RANDOM_GENERATE_CANONICAL_HPP 1

// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "../limits/numeric_limits.hpp"          // numeric_limits
#include "../type_traits/is_floating_point.hpp"  // is_floating_point
#include "./random_internal.hpp"                 // random_word, random_draw
// std
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  A NUMBER OF TWELVE DIGITS
//==============================================================================

namespace internal
{

    // random_number
    //   struct: a whole number below 2^192, sixteen bits a digit, the least
    // significant first: room for any generator's draws and any type's digits,
    // R^k being below R 2^d. Each digit's products fit an unsigned long.
    struct random_number
    {
        // size
        //   constant: the digits.
        enum { size = 12 };

        unsigned long digits[size];
    };

    /**
     * @brief Makes a number of a word.
     *
     * @param[in] _value  the word.
     * @return the number.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14 inline
    random_number
    random_number_of(
        random_word _value
    ) RE_STD_NOEXCEPT
    {
        random_number result = { { 0u } };

        for (int i = 0; i < random_number::size; ++i)
        {
            result.digits[i] = static_cast<unsigned long>(_value & 0xffffu);
            _value >>= 16;
        }

        return result;
    }

    /**
     * @brief Computes _a _b + _c.
     *
     * @param[in] _a  a factor.
     * @param[in] _b  the other; the product is below 2^192.
     * @param[in] _c  what to add.
     * @return the number.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14 inline
    random_number
    random_number_step(
        const random_number& _a,
        random_word          _b,
        random_word          _c
    ) RE_STD_NOEXCEPT
    {
        const random_number factor = random_number_of(_b);
        random_number       result = random_number_of(_c);

        for (int i = 0; i < random_number::size; ++i)
        {
            unsigned long carry = 0u;

            for (int j = 0; (i + j) < random_number::size; ++j)
            {
                const unsigned long sum =
                    (_a.digits[i] * factor.digits[j]) +
                    result.digits[i + j] + carry;

                result.digits[i + j] = sum & 0xffffu;
                carry                = sum >> 16;
            }
        }

        return result;
    }

    /**
     * @brief Shifts a number up or down, dropping what leaves it.
     *
     * @param[in] _value  the number.
     * @param[in] _bits   how far up; down where negative.
     * @return the number shifted.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14 inline
    random_number
    random_number_shift(
        const random_number& _value,
        int                  _bits
    ) RE_STD_NOEXCEPT
    {
        random_number result = { { 0u } };
        // digit i takes from the two that end up over it
        const int     whole  = (_bits >= 0) ? (_bits / 16)
                                            : -((15 - _bits) / 16);
        const int     part   = _bits - (whole * 16);

        for (int i = 0; i < random_number::size; ++i)
        {
            const int           from  = i - whole;
            const unsigned long upper = ( (from >= 0) &&
                                          (from < random_number::size) )
                                            ? _value.digits[from] : 0u;
            const unsigned long lower = ( (from >= 1) &&
                                          (from <= random_number::size) )
                                            ? _value.digits[from - 1] : 0u;

            result.digits[i] =
                ((upper << part) | (lower >> (16 - part))) & 0xffffu;
        }

        return result;
    }

    /**
     * @brief Takes one number from another, if it is no larger.
     *
     * @param[in,out] _from  the number taken from; unchanged if it is smaller.
     * @param[in]     _what  the number taken.
     * @return true if it was taken.
     */
    RE_STD_CONSTEXPR_CPP14 inline
    bool
    random_number_take(
        random_number&       _from,
        const random_number& _what
    ) RE_STD_NOEXCEPT
    {
        random_number result = { { 0u } };
        unsigned long borrow = 0u;

        for (int i = 0; i < random_number::size; ++i)
        {
            const unsigned long less = _what.digits[i] + borrow;

            borrow           = (_from.digits[i] < less) ? 1u : 0u;
            result.digits[i] = (_from.digits[i] + (borrow << 16)) - less;
        }

        if (borrow != 0u)
        {
            return false;
        }

        _from = result;

        return true;
    }


//==============================================================================
// 2.  THE THREE WAYS
//==============================================================================

    /**
     * @brief Computes 2^-_bits.
     *
     * @param[in] _bits  the exponent: from 0 to 127.
     * @return the power, exactly.
     */
    template<typename RealType>
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
    RealType
    random_scale(
        int _bits
    ) RE_STD_NOEXCEPT
    {
        // written out, and not a loop, for compilers to fold to a constant
        const RealType one = static_cast<RealType>(1);

        const RealType low  =
            ((((_bits & 1) != 0) ? static_cast<RealType>(0.5) : one) *
             (((_bits & 2) != 0) ? static_cast<RealType>(0.25) : one)) *
            ((((_bits & 4) != 0) ? static_cast<RealType>(0.0625) : one) *
             (((_bits & 8) != 0) ? static_cast<RealType>(0.00390625) : one));
        // 2^-32, which every type takes exactly
        const RealType word = static_cast<RealType>(1.0 / 4294967296.0);
        const RealType high =
            (((_bits & 16) != 0) ? static_cast<RealType>(1.0 / 65536.0) : one) *
            (((_bits & 32) != 0) ? word : one);

        return (low * high) * (((_bits & 64) != 0) ? (word * word) : one);
    }

    /**
     * @brief Puts _digits bits together from a generator of _each bits a draw.
     *
     * @note    The first draw has the least significant bits, of which the last
     *          are dropped. Every partial sum has no more bits than the result,
     *          and so none rounds.
     *
     * @param[in,out] _generator  the generator.
     * @param[in]     _each       the bits of a draw.
     * @param[in]     _digits     the bits wanted.
     * @return the number, in [0, 1).
     */
    template<typename RealType,
             typename Generator>
    RE_STD_CONSTEXPR_CPP14
    RealType
    random_canonical_bits(
        Generator& _generator,
        int        _each,
        int        _digits
    )
    {
        const int      draws = ((_digits + _each) - 1) / _each;
        const int      cut   = (draws * _each) - _digits;
        const RealType step  = random_scale<RealType>(_each);
        RealType       value = static_cast<RealType>(
            random_draw(_generator) >> cut) * random_scale<RealType>(_each -
                                                                     cut);

        for (int i = 1; i < draws; ++i)
        {
            value = (static_cast<RealType>(random_draw(_generator)) + value) *
                    step;
        }

        return value;
    }

    /**
     * @brief Puts _digits bits together from a generator whose range is no
     *        power of two.
     *
     * @param[in,out] _generator  the generator.
     * @param[in]     _digits     the bits wanted.
     * @return the number, in [0, 1).
     */
    template<typename RealType,
             typename Generator>
    RE_STD_CONSTEXPR_CPP14
    RealType
    random_canonical_range(
        Generator& _generator,
        int        _digits
    )
    {
        // the standard's R, the numbers a draw may give, and its k, the draws
        const random_word radix     = random_span<Generator>() + 1u;
        const random_word every = ~static_cast<random_word>(0);
        random_word       power = radix;
        int               k     = 1;
        bool              fits  = (_digits < random_word_bits);

        while ( (fits) &&
                (power <= random_mask(static_cast<std::size_t>(_digits))) )
        {
            fits = (power <= (every / radix));

            if (fits)
            {
                power *= radix;
                ++k;
            }
        }

        // R^k in one word
        if (fits)
        {
            const random_word piece = power >> _digits;

            for (;;)
            {
                random_word sum   = 0u;
                random_word place = 1u;

                for (int i = 0; i < k; ++i)
                {
                    sum   += random_draw(_generator) * place;
                    place *= radix;
                }

                sum /= piece;

                if (sum <= random_mask(static_cast<std::size_t>(_digits)))
                {
                    return static_cast<RealType>(sum) *
                           random_scale<RealType>(_digits);
                }
            }
        }

        {
            // the same in as many as it takes
            const random_number one   = random_number_of(1u);
            const random_number bound = random_number_shift(one, _digits);
            random_number       whole = random_number_of(radix);
            random_number       probe = whole;

            for (k = 1; !random_number_take(probe, bound); ++k)
            {
                whole = random_number_step(whole, radix, 0u);
                probe = whole;
            }

            // x 2^d, x = floor(R^k / 2^d)
            const random_number most = random_number_shift(
                random_number_shift(whole, -_digits), _digits);

            for (;;)
            {
                random_number sum = random_number_of(0u);
                // R^k is at most 2^192, and k at most 113 where R is 2
                random_word   drawn[128] = { 0u };

                for (int i = 0; i < k; ++i)
                {
                    drawn[i] = random_draw(_generator);
                }

                for (int i = k - 1; i >= 0; --i)
                {
                    sum = random_number_step(sum, radix, drawn[i]);
                }

                probe = sum;

                if (!random_number_take(probe, most))
                {
                    // the quotient by x, a bit at a time from the top
                    RealType value = static_cast<RealType>(0);
                    RealType bit   = static_cast<RealType>(0.5);

                    for (int i = 1; i <= _digits; ++i)
                    {
                        if (random_number_take(sum,
                                               random_number_shift(most, -i)))
                        {
                            value += bit;
                        }

                        bit *= static_cast<RealType>(0.5);
                    }

                    return value;
                }
            }
        }
    }

}  // internal


//==============================================================================
// 3.  GENERATE_CANONICAL
//==============================================================================

/**
 * @brief Draws a floating-point number in [0, 1).
 *
 * @tparam RealType  the type wanted.
 * @tparam Digits    its random bits; no more than the type has are given.
 *
 * @param[in,out] _generator  a uniform random bit generator.
 * @return a multiple of 2^-d, d the bits given, each as likely as another.
 */
template<typename    RealType,
         std::size_t Digits,
         typename    Generator>
RE_STD_CONSTEXPR_CPP14
RealType
generate_canonical(
    Generator& _generator
)
{
    RE_STD_STATIC_ASSERT(is_floating_point<RealType>::value,
                         "the type is a floating-point one");

    const int own  = numeric_limits<RealType>::digits;
    const int bits = (Digits < static_cast<std::size_t>(own))
                         ? static_cast<int>(Digits) : own;
    const internal::random_word span = internal::random_span<Generator>();
    const int each = internal::random_bit_width(span);

    if (bits == 0)
    {
        return static_cast<RealType>(0);
    }

    return (span == internal::random_mask(static_cast<std::size_t>(each)))
        ? internal::random_canonical_bits<RealType>(_generator, each, bits)
        : internal::random_canonical_range<RealType>(_generator, bits);
}

}  // re_std


#endif  // RE_STD_RANDOM_GENERATE_CANONICAL_HPP
