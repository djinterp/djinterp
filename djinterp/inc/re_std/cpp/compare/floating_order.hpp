/*******************************************************************************
* djinterp [re_std]                                           floating_order.hpp
*
* how strong_order and weak_order place floating-point numbers:
*   The built-in < leaves a NaN out of the order and takes the two zeros for
* one. The two functions here leave nothing out:
*
*     strong  -NaN < -inf < -1 < -0 < +0 < 1 < +inf < +NaN, IEEE 754's
*             totalOrder; NaNs of one sign by their bits, a signaling one nearer
*             to the numbers than a quiet one.
*     weak    the same, but both zeros in one place, and all the NaNs of one
*             sign.
*
*   Each gives -1, 0 or 1, and nothing here needs the ordering classes. They are
* constant expressions from C++14, where one long double's NaN is told from
* another by what a double keeps of it.
*
*   A machine whose signaling NaNs have the quiet bit set, as old MIPS and
* PA-RISC have, gets them in the opposite order among themselves.
*
* HOW TO USE
* ----------
*   Include it from a re_std header that orders floating-point numbers; a
* program has no use for it.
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
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/compare/floating_order.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_COMPARE_FLOATING_ORDER_HPP
#define RE_STD_COMPARE_FLOATING_ORDER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstring>  // memcpy
// re_std
#include "../bit/bit_cast.hpp"                       // bit_cast
#include "../cmath/constant_signbit.hpp"             // constant_signbit
#include "../cstdint/cstdint.hpp"                    // uint32_t, uint64_t
#include "../limits/numeric_limits.hpp"              // numeric_limits
#include "../type_traits/is_constant_evaluated.hpp"  // is_constant_evaluated


namespace re_std
{

namespace internal
{

    // nan_bits
    //   struct: a NaN's bits without its sign, the high ones first.
    struct nan_bits
    {
        uint64_t high;
        uint64_t low;
    };

    /**
     * @brief Reads the bits of a NaN in a constant expression, by a double.
     *
     * @param[in] _nan  the NaN.
     * @return its bits, as double has them.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    nan_bits
    constant_nan_bits(
        const Float& _nan
    ) RE_STD_NOEXCEPT
    {
        const nan_bits bits =
        {
            re_std::bit_cast<uint64_t>(static_cast<double>(_nan)) << 1,
            0u
        };

        return bits;
    }

    /**
     * @brief Reads the bits of a NaN of four bytes, or of eight.
     *
     * @param[in] _nan  the NaN; by reference, as an x87 register would make a
     *                  signaling one quiet.
     * @return its bits.
     */
    template<typename Integer,
             typename Float>
    RE_STD_INLINE
    nan_bits
    small_nan_bits(
        const Float& _nan
    ) RE_STD_NOEXCEPT
    {
        Integer  whole = 0u;
        nan_bits bits  = { 0u, 0u };

        std::memcpy(&whole, &_nan, sizeof(whole));
        bits.high = static_cast<uint64_t>(static_cast<Integer>(whole << 1));

        return bits;
    }

    /**
     * @brief Reads the bits of a NaN as the program runs.
     *
     * @param[in] _nan  the NaN.
     * @return its bits: comparing them as numbers is IEEE 754's order.
     */
    RE_STD_INLINE
    nan_bits
    read_nan_bits(
        const float& _nan
    ) RE_STD_NOEXCEPT
    {
        return small_nan_bits<uint32_t>(_nan);
    }

    /**
     * @brief Reads the bits of a double's NaN, as float's are.
     *
     * @param[in] _nan  the NaN.
     * @return its bits.
     */
    RE_STD_INLINE
    nan_bits
    read_nan_bits(
        const double& _nan
    ) RE_STD_NOEXCEPT
    {
        return small_nan_bits<uint64_t>(_nan);
    }

    /**
     * @brief Reads the bits of a long double's NaN, whichever of the four kinds
     *        of long double the machine has.
     *
     * @param[in] _nan  the NaN.
     * @return its bits.
     */
    RE_STD_INLINE
    nan_bits
    read_nan_bits(
        const long double& _nan
    ) RE_STD_NOEXCEPT
    {
        const int digits  = numeric_limits<long double>::digits;
        uint64_t  word[2] = { 0u, 0u };
        nan_bits  bits    = { 0u, 0u };

        std::memcpy(word,
                    &_nan,
                    ( sizeof(_nan) < sizeof(word) ) ? sizeof(_nan)
                                                    : sizeof(word));

        if (digits == 64)
        {
            // x87's: the significand, and above it the sign and the exponent,
            // which is all ones in every NaN
            bits.high = word[0];
        }
        else if (digits == 113)
        {
            // IEEE's quadruple: its high word is where the machine puts it
            const uint32_t one   = 1u;
            unsigned char  first = 0u;

            std::memcpy(&first, &one, sizeof(first));
            bits.high = word[(first == 1u) ? 1 : 0] << 1;
            bits.low  = word[(first == 1u) ? 0 : 1];
        }
        else
        {
            // a double, or two: the first says that it is a NaN
            bits.high = word[0] << 1;
        }

        return bits;
    }

    /**
     * @brief Orders two numbers, NaNs too, both zeros in one place and all the
     *        NaNs of one sign.
     *
     * @param[in] _a  the left number.
     * @param[in] _b  the right number.
     * @return -1, 0 or 1: less, equivalent or greater.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    int
    float_weak_order(
        const Float& _a,
        const Float& _b
    ) RE_STD_NOEXCEPT
    {
        if (_a < _b)
        {
            return -1;
        }

        if (_a > _b)
        {
            return 1;
        }

        if (_a == _b)
        {
            return 0;
        }

        // one is a NaN at least: its place is beyond the infinity of its sign
        const int a = (_a == _a) ? 0 : (constant_signbit(_a) ? -1 : 1);
        const int b = (_b == _b) ? 0 : (constant_signbit(_b) ? -1 : 1);

        return (a < b) ? -1 : ((a > b) ? 1 : 0);
    }

    /**
     * @brief Orders two numbers as IEEE 754's totalOrder does.
     *
     * @param[in] _a  the left number.
     * @param[in] _b  the right number.
     * @return -1, 0 or 1: less, equal or greater.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    int
    float_total_order(
        const Float& _a,
        const Float& _b
    ) RE_STD_NOEXCEPT
    {
        const int order = float_weak_order(_a, _b);

        if (order != 0)
        {
            return order;
        }

        const bool negative = constant_signbit(_a);

        if (_a == _b)
        {
            // equal numbers differ in a zero's sign alone
            const bool other = constant_signbit(_b);

            return (negative == other) ? 0 : (negative ? -1 : 1);
        }

        const nan_bits a     = re_std::is_constant_evaluated()
                                   ? constant_nan_bits(_a)
                                   : read_nan_bits(_a);
        const nan_bits b     = re_std::is_constant_evaluated()
                                   ? constant_nan_bits(_b)
                                   : read_nan_bits(_b);
        const bool     same  = ( (a.high == b.high) &&
                                 (a.low == b.low) );
        const bool     lower = ( (a.high < b.high)  ||
                                 ( (a.high == b.high) &&
                                   (a.low < b.low) ) );

        return same ? 0 : ((lower != negative) ? -1 : 1);
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_COMPARE_FLOATING_ORDER_HPP
