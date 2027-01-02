/*******************************************************************************
* re_std [numeric]                                          saturation_arith.hpp
*
* saturation_arith algorithm header:
*   C++26 saturation arithmetic:
*   `add_sat`, `sub_sat`, `mul_sat`, `div_sat` and `saturate_cast` - integer
* arithmetic that CLAMPS at the type's limits instead of wrapping or invoking
* undefined behaviour.
*
*     add_sat<int8_t>(120, 120)   ->  127   (not -16)
*     sub_sat(0u, 1u)             ->  0     (not 4294967295)
*     saturate_cast<int8_t>(300)  ->  127
*
*   EVERY OPERATION MUST AVOID THE OVERFLOW IT IS DETECTING.
*   That is the whole difficulty: you cannot compute a + b and then look at
* the result, because for signed types that computation is already UB before
* you get to inspect it.  Each function therefore tests the operands BEFORE
* operating:
*
*     add_sat  signed:   overflow iff b > 0 && a > max - b   (and the mirror)
*     sub_sat  signed:   overflow iff b < 0 && a > max + b   (and the mirror)
*              unsigned: underflow iff a < b  - a single comparison
*     mul_sat            done in the widest unsigned magnitude space with a
*                        division check; sign handled separately
*     div_sat            only ONE case can overflow: min / -1
*
*   THE div_sat SURPRISE.
*   Division looks incapable of overflow, but min / -1 is |min| which is one
* past max in two's complement - so it saturates to max.  It is also the case
* that traps at runtime on x86 (SIGFPE), so getting it wrong is not a quiet
* bug.  Division by zero remains UB in std and here: saturation is defined for
* overflow, not for an undefined operand.
*
*   STD IS C++26; re_std IS C++98 (constexpr from C++11).
*   Nothing needs a language feature past C++98 - comparisons, casts, and
* numeric_limits.  RE_STD_CONSTEXPR lifts everything to constant expressions from
* C++11, twenty-two years earlier than std.
*
*   TYPE RESTRICTION.
*   Per [numeric.sat], the operand type must be an INTEGER type: bool, the
* character types, and the extended char types are excluded even though they
* are technically integral.  is_sat_integer below enforces that via SFINAE, so
* add_sat('a', 'b') does not compile rather than silently doing something
* surprising with an implementation-defined signedness.
*
* HOW TO USE
* ----------
*   Include this header for re_std::saturation_arith, part of re_std's
* <numeric>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/numeric/saturation_arith.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_NUMERIC_SATURATION_ARITH_HPP
#define RE_STD_NUMERIC_SATURATION_ARITH_HPP 1

// floor, for now: below C++11 this header is empty rather than an error
// (README rule 5; re_std omits rather than degrades). The owner's ruling:
// compile at every level first; port to C++98 only where something needs it.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../limits/limits"                 // numeric_limits
#include "../type_traits/type_traits.hpp"   // enable_if, is_same, is_signed,
                                            // make_unsigned, remove_cv


namespace re_std
{

namespace internal
{

    // is_sat_integer
    //   trait: true for the types [numeric.sat] admits - the standard signed
    // and unsigned integer types only.  bool and the character types are
    // integral but NOT integer types for this purpose, so they are excluded
    // by listing what is allowed rather than by negating what is not.
    template<typename Type>
    struct is_sat_integer_base
    {
        // value
        //   constant: 0: an arbitrary type is not admitted.
        enum { value = 0 };
    };

    // is_sat_integer_base<signed char>
    //   trait: signed char is a standard integer type.
    template<>
    struct is_sat_integer_base<signed char>
    {
        // value
        //   constant: 1.
        enum { value = 1 };
    };

    // is_sat_integer_base<short>
    //   trait: short is a standard integer type.
    template<>
    struct is_sat_integer_base<short>
    {
        // value
        //   constant: 1.
        enum { value = 1 };
    };

    // is_sat_integer_base<int>
    //   trait: int is a standard integer type.
    template<>
    struct is_sat_integer_base<int>
    {
        // value
        //   constant: 1.
        enum { value = 1 };
    };

    // is_sat_integer_base<long>
    //   trait: long is a standard integer type.
    template<>
    struct is_sat_integer_base<long>
    {
        // value
        //   constant: 1.
        enum { value = 1 };
    };

    // is_sat_integer_base<unsigned char>
    //   trait: unsigned char is a standard integer type.
    template<>
    struct is_sat_integer_base<unsigned char>
    {
        // value
        //   constant: 1.
        enum { value = 1 };
    };

    // is_sat_integer_base<unsigned short>
    //   trait: unsigned short is a standard integer type.
    template<>
    struct is_sat_integer_base<unsigned short>
    {
        // value
        //   constant: 1.
        enum { value = 1 };
    };

    // is_sat_integer_base<unsigned int>
    //   trait: unsigned int is a standard integer type.
    template<>
    struct is_sat_integer_base<unsigned int>
    {
        // value
        //   constant: 1.
        enum { value = 1 };
    };

    // is_sat_integer_base<unsigned long>
    //   trait: unsigned long is a standard integer type.
    template<>
    struct is_sat_integer_base<unsigned long>
    {
        // value
        //   constant: 1.
        enum { value = 1 };
    };
#if RE_STD_HAS_LONG_LONG
    //   RE_STD_HAS_LONG_LONG is 1 on every mainstream compiler even at C++98,
    // where `long long` is a documented extension rather than a standard type.
    // That is a deliberate project choice, but it means -Wpedantic emits
    // "ISO C++ 1998 does not support 'long long'" for every specialisation
    // like the two below - noise that trains people to stop reading warnings.
    // config.hpp's shared pair suppresses it where it applies.
    RE_STD_LONG_LONG_DIAG_PUSH

    // is_sat_integer_base<long long>
    //   trait: long long is a standard integer type.
    template<>
    struct is_sat_integer_base<long long>
    {
        // value
        //   constant: 1.
        enum { value = 1 };
    };

    // is_sat_integer_base<unsigned long long>
    //   trait: unsigned long long is a standard integer type.
    template<>
    struct is_sat_integer_base<unsigned long long>
    {
        // value
        //   constant: 1.
        enum { value = 1 };
    };

    RE_STD_LONG_LONG_DIAG_POP
#endif

    // is_sat_integer
    //   trait: whether Type, its cv-qualifiers removed, is a standard signed or
    // unsigned integer type.
    template<typename Type>
    struct is_sat_integer
        : is_sat_integer_base<typename remove_cv<Type>::type>
    {};

    // sat_enable
    //   struct: alias-ish: SFINAE guard used on every public entry point.
    template<typename Int,
             typename Result>
    struct sat_enable
        : enable_if<is_sat_integer<Int>::value != 0, Result>
    {};

}  // internal

// =============================================================================
// saturate_cast
// =============================================================================

/**
 * @brief Converts _value to To, clamped to To's range instead of wrapped or
 *        cut.
 *
 * @note    Each comparison is made in a type that holds both sides, which is
 *          why the signed and unsigned cases are kept apart.
 *
 * @param[in] _value  the value.
 * @return _value, or the nearest limit of To.
 */
template<typename To,
         typename From>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::sat_enable<From, To>::type
saturate_cast(
    From _value
) RE_STD_NOEXCEPT
{
    //   both trait values are cast to bool before comparison.  A trait whose
    // ::value is an unnamed enum (the C++98-compatible spelling) would
    // otherwise make this a comparison between two DIFFERENT enum types,
    // which -Wenum-compare rightly flags.  Casting also keeps the expression
    // correct if a trait ever reports a non-bool integral.
    return
        // signed -> signed, or unsigned -> unsigned: plain range clamp
        (static_cast<bool>(is_signed<From>::value)
             == static_cast<bool>(is_signed<To>::value))
            ? ( (_value > static_cast<From>((numeric_limits<To>::max)()))
                    ? (numeric_limits<To>::max)()
              : (_value < static_cast<From>((numeric_limits<To>::min)()))
                    ? (numeric_limits<To>::min)()
                    : static_cast<To>(_value) )
        // signed -> unsigned: negatives clamp to 0, then clamp the top
        : (static_cast<bool>(is_signed<From>::value))
            ? ( (_value < static_cast<From>(0))
                    ? static_cast<To>(0)
              : (static_cast<typename make_unsigned<From>::type>(_value)
                     > static_cast<typename make_unsigned<From>::type>(
                           (numeric_limits<To>::max)()))
                    ? (numeric_limits<To>::max)()
                    : static_cast<To>(_value) )
        // unsigned -> signed: only the top can overflow
            : ( (_value > static_cast<From>((numeric_limits<To>::max)()))
                    ? (numeric_limits<To>::max)()
                    : static_cast<To>(_value) );
}

// =============================================================================
// add_sat / sub_sat
// =============================================================================

/**
 * @brief Returns _a + _b, clamped to Int's range.
 *
 * @note    Signed overflow is tested before the addition: testing the sum after
 *          would already be undefined.
 *
 * @param[in] _a  the first value.
 * @param[in] _b  the second value.
 * @return the sum, or the limit it passed.
 */
template<typename Int>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::sat_enable<Int, Int>::type
add_sat(
    Int _a,
    Int _b
) RE_STD_NOEXCEPT
{
    return static_cast<bool>(is_signed<Int>::value)
        ? ( (_b > static_cast<Int>(0)
             && _a > static_cast<Int>((numeric_limits<Int>::max)() - _b))
                ? (numeric_limits<Int>::max)()
          : (_b < static_cast<Int>(0)
             && _a < static_cast<Int>((numeric_limits<Int>::min)() - _b))
                ? (numeric_limits<Int>::min)()
                : static_cast<Int>(_a + _b) )
        // unsigned: wrap is defined, so a single post-check is safe and exact
        : ( (static_cast<Int>(_a + _b) < _a)
                ? (numeric_limits<Int>::max)()
                : static_cast<Int>(_a + _b) );
}

/**
 * @brief Returns _a - _b, clamped to Int's range.
 *
 * @param[in] _a  the first value.
 * @param[in] _b  the value to subtract.
 * @return the difference, or the limit it passed.
 */
template<typename Int>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::sat_enable<Int, Int>::type
sub_sat(
    Int _a,
    Int _b
) RE_STD_NOEXCEPT
{
    return static_cast<bool>(is_signed<Int>::value)
        ? ( (_b < static_cast<Int>(0)
             && _a > static_cast<Int>((numeric_limits<Int>::max)() + _b))
                ? (numeric_limits<Int>::max)()
          : (_b > static_cast<Int>(0)
             && _a < static_cast<Int>((numeric_limits<Int>::min)() + _b))
                ? (numeric_limits<Int>::min)()
                : static_cast<Int>(_a - _b) )
        // unsigned: the only failure is going below zero
        : ( (_a < _b) ? static_cast<Int>(0) : static_cast<Int>(_a - _b) );
}

// =============================================================================
// mul_sat / div_sat
// =============================================================================

namespace internal
{

    /**
     * @brief Multiplies two unsigned values, clamped to _limit, by a division
     *        test; _b == 0 is taken first, so the test never divides by zero.
     *
     * @param[in] _a      the first value.
     * @param[in] _b      the second value.
     * @param[in] _limit  the largest result allowed.
     * @return the product, or _limit.
     */
    template<typename Uint>
    RE_STD_CONSTEXPR
    Uint
    mul_sat_unsigned(
        Uint _a,
        Uint _b,
        Uint _limit
    ) RE_STD_NOEXCEPT
    {
        return (_b == static_cast<Uint>(0))
                   ? static_cast<Uint>(0)
             : (_a > static_cast<Uint>(_limit / _b))
                   ? _limit
                   : static_cast<Uint>(_a * _b);
    }

}  // internal

/**
 * @brief Returns _a * _b, clamped to Int's range.
 *
 * @note    The signed case works on magnitudes as unsigned values, as the most
 *          negative value's has no positive signed form; the sign picks the
 *          limit, and |min| is one more than max.
 *
 * @param[in] _a  the first value.
 * @param[in] _b  the second value.
 * @return the product, or the limit it passed.
 */
template<typename Int>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::sat_enable<Int, Int>::type
mul_sat(
    Int _a,
    Int _b
) RE_STD_NOEXCEPT
{
    typedef typename make_unsigned<Int>::type unsigned_type;

    return static_cast<bool>(is_signed<Int>::value)
        ? ( (_a == static_cast<Int>(0) || _b == static_cast<Int>(0))
                ? static_cast<Int>(0)
          // result is negative when exactly one operand is negative
          : ( ((_a < static_cast<Int>(0)) != (_b < static_cast<Int>(0)))
                ? ( ( (_a < static_cast<Int>(0)
                           ? static_cast<unsigned_type>(
                                 static_cast<unsigned_type>(0)
                                 - static_cast<unsigned_type>(_a))
                           : static_cast<unsigned_type>(_a))
                      > static_cast<unsigned_type>(
                            static_cast<unsigned_type>(
                                static_cast<unsigned_type>(0)
                                - static_cast<unsigned_type>(
                                      (numeric_limits<Int>::min)()))
                            / (_b < static_cast<Int>(0)
                                   ? static_cast<unsigned_type>(
                                         static_cast<unsigned_type>(0)
                                         - static_cast<unsigned_type>(_b))
                                   : static_cast<unsigned_type>(_b))) )
                        ? (numeric_limits<Int>::min)()
                        : static_cast<Int>(_a * _b) )
                : ( ( (_a < static_cast<Int>(0)
                           ? static_cast<unsigned_type>(
                                 static_cast<unsigned_type>(0)
                                 - static_cast<unsigned_type>(_a))
                           : static_cast<unsigned_type>(_a))
                      > static_cast<unsigned_type>(
                            static_cast<unsigned_type>(
                                (numeric_limits<Int>::max)())
                            / (_b < static_cast<Int>(0)
                                   ? static_cast<unsigned_type>(
                                         static_cast<unsigned_type>(0)
                                         - static_cast<unsigned_type>(_b))
                                   : static_cast<unsigned_type>(_b))) )
                        ? (numeric_limits<Int>::max)()
                        : static_cast<Int>(_a * _b) ) ) )
        : static_cast<Int>(internal::mul_sat_unsigned<Int>(
              _a, _b, (numeric_limits<Int>::max)()));
}

// div_sat
//   function: a / b, clamped to Int's range.
/**
 * @brief Returns _a / _b, clamped to Int's range: only min / -1 can overflow,
 *        and it gives max.
 *
 * @param[in] _a  the dividend.
 * @param[in] _b  the divisor.
 * @pre    _b is not 0: saturation covers overflow, not an undefined operand, as
 *         in std.
 * @return the quotient, or max.
 */
template<typename Int>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename internal::sat_enable<Int, Int>::type
div_sat(
    Int _a,
    Int _b
) RE_STD_NOEXCEPT
{
    return (   static_cast<bool>(is_signed<Int>::value)
            && _a == (numeric_limits<Int>::min)()
            && _b == static_cast<Int>(-1))
               ? (numeric_limits<Int>::max)()
               : static_cast<Int>(_a / _b);
}

}  // re_std

#endif  // floor, for now


#endif  // RE_STD_NUMERIC_SATURATION_ARITH_HPP
