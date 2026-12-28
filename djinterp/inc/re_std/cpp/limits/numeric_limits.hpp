/*******************************************************************************
* djinterp [re_std]                                           numeric_limits.hpp
*
* the numeric_limits<T> trait for every fundamental arithmetic type:
*   a self-contained numeric_limits with per-type specialisations for bool, the
*   character types, every signed/unsigned integer, and float / double / long
*   double, plus cv-qualified passthroughs. Integer limits are derived from the
*   type itself (a generic internal base) so signedness-implementation-defined
*   char / wchar_t are handled automatically with no <climits> value dependency;
*   floating-point limits read the compiler-predefined macros (falling back to
*   <cfloat>), and infinity / NaN use compiler builtins. Works on C++98 up; the
*   C++11 lowest() observer is back-ported to every tier (RE_STD AHEAD OF STD).
*
* HOW TO USE
* ----------
*   Include this header for re_std::numeric_limits, re_std::is_specialized,
* re_std::is_signed and re_std::is_integer, part of re_std's <limits>.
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
* path:      /inc/re_std/cpp/limits/numeric_limits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.05
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_LIMITS_NUMERIC_LIMITS_HPP
#define RE_STD_LIMITS_NUMERIC_LIMITS_HPP 1

// re_std
#include "../../config.hpp"                     // RE_STD_* configuration
#include "../type_traits/integers_by_size.hpp"  // internal::int128
#include "./float_denorm_style.hpp"             // float_denorm_style
#include "./float_round_style.hpp"              // float_round_style


// ---- value sources -------------------------------------------------------
//   primary path: compiler-predefined macros (zero standard headers, the
// re_std ideal). Fallback path: the C fundamental-limits headers
// <climits> / <cfloat> on compilers that do not predefine them (e.g. MSVC).
#if defined(__CHAR_BIT__)
    #define RE_STD_CHAR_BIT __CHAR_BIT__
#else
    // std
    #include <climits>  // CHAR_BIT
    #define RE_STD_CHAR_BIT CHAR_BIT
#endif

#if defined(__FLT_MANT_DIG__)
    #define RE_STD_FLT_MANT_DIG  __FLT_MANT_DIG__
    #define RE_STD_FLT_DIG  __FLT_DIG__
    #define RE_STD_FLT_MIN_EXP  __FLT_MIN_EXP__
    #define RE_STD_FLT_MIN_10_EXP  __FLT_MIN_10_EXP__
    #define RE_STD_FLT_MAX_EXP  __FLT_MAX_EXP__
    #define RE_STD_FLT_MAX_10_EXP  __FLT_MAX_10_EXP__
    #define RE_STD_FLT_MAX  __FLT_MAX__
    #define RE_STD_FLT_MIN  __FLT_MIN__
    #define RE_STD_FLT_EPSILON  __FLT_EPSILON__
    #define RE_STD_FLT_DENORM_MIN  __FLT_DENORM_MIN__
    #if defined(__FLT_HAS_INFINITY__)
        #define RE_STD_FLT_HAS_INF  __FLT_HAS_INFINITY__
    #else
        #define RE_STD_FLT_HAS_INF  1
    #endif
    #if defined(__FLT_HAS_QUIET_NAN__)
        #define RE_STD_FLT_HAS_QNAN  __FLT_HAS_QUIET_NAN__
    #else
        #define RE_STD_FLT_HAS_QNAN  1
    #endif
    #if defined(__FLT_HAS_DENORM__)
        #define RE_STD_FLT_HAS_DENORM  __FLT_HAS_DENORM__
    #else
        #define RE_STD_FLT_HAS_DENORM  1
    #endif
    #define RE_STD_DBL_MANT_DIG  __DBL_MANT_DIG__
    #define RE_STD_DBL_DIG  __DBL_DIG__
    #define RE_STD_DBL_MIN_EXP  __DBL_MIN_EXP__
    #define RE_STD_DBL_MIN_10_EXP  __DBL_MIN_10_EXP__
    #define RE_STD_DBL_MAX_EXP  __DBL_MAX_EXP__
    #define RE_STD_DBL_MAX_10_EXP  __DBL_MAX_10_EXP__
    #define RE_STD_DBL_MAX  __DBL_MAX__
    #define RE_STD_DBL_MIN  __DBL_MIN__
    #define RE_STD_DBL_EPSILON  __DBL_EPSILON__
    #define RE_STD_DBL_DENORM_MIN  __DBL_DENORM_MIN__
    #if defined(__DBL_HAS_INFINITY__)
        #define RE_STD_DBL_HAS_INF  __DBL_HAS_INFINITY__
    #else
        #define RE_STD_DBL_HAS_INF  1
    #endif
    #if defined(__DBL_HAS_QUIET_NAN__)
        #define RE_STD_DBL_HAS_QNAN  __DBL_HAS_QUIET_NAN__
    #else
        #define RE_STD_DBL_HAS_QNAN  1
    #endif
    #if defined(__DBL_HAS_DENORM__)
        #define RE_STD_DBL_HAS_DENORM  __DBL_HAS_DENORM__
    #else
        #define RE_STD_DBL_HAS_DENORM  1
    #endif
    #define RE_STD_LDBL_MANT_DIG  __LDBL_MANT_DIG__
    #define RE_STD_LDBL_DIG  __LDBL_DIG__
    #define RE_STD_LDBL_MIN_EXP  __LDBL_MIN_EXP__
    #define RE_STD_LDBL_MIN_10_EXP  __LDBL_MIN_10_EXP__
    #define RE_STD_LDBL_MAX_EXP  __LDBL_MAX_EXP__
    #define RE_STD_LDBL_MAX_10_EXP  __LDBL_MAX_10_EXP__
    #define RE_STD_LDBL_MAX  __LDBL_MAX__
    #define RE_STD_LDBL_MIN  __LDBL_MIN__
    #define RE_STD_LDBL_EPSILON  __LDBL_EPSILON__
    #define RE_STD_LDBL_DENORM_MIN  __LDBL_DENORM_MIN__
    #if defined(__LDBL_HAS_INFINITY__)
        #define RE_STD_LDBL_HAS_INF  __LDBL_HAS_INFINITY__
    #else
        #define RE_STD_LDBL_HAS_INF  1
    #endif
    #if defined(__LDBL_HAS_QUIET_NAN__)
        #define RE_STD_LDBL_HAS_QNAN  __LDBL_HAS_QUIET_NAN__
    #else
        #define RE_STD_LDBL_HAS_QNAN  1
    #endif
    #if defined(__LDBL_HAS_DENORM__)
        #define RE_STD_LDBL_HAS_DENORM  __LDBL_HAS_DENORM__
    #else
        #define RE_STD_LDBL_HAS_DENORM  1
    #endif
#else
    // std
    #include <cfloat>  // FLT_MANT_DIG, FLT_MAX, FLT_EPSILON, DBL_MANT_DIG
    #define RE_STD_FLT_MANT_DIG  FLT_MANT_DIG
    #define RE_STD_FLT_DIG  FLT_DIG
    #define RE_STD_FLT_MIN_EXP  FLT_MIN_EXP
    #define RE_STD_FLT_MIN_10_EXP  FLT_MIN_10_EXP
    #define RE_STD_FLT_MAX_EXP  FLT_MAX_EXP
    #define RE_STD_FLT_MAX_10_EXP  FLT_MAX_10_EXP
    #define RE_STD_FLT_MAX  FLT_MAX
    #define RE_STD_FLT_MIN  FLT_MIN
    #define RE_STD_FLT_EPSILON  FLT_EPSILON
    #if defined(FLT_TRUE_MIN)
        #define RE_STD_FLT_DENORM_MIN  FLT_TRUE_MIN
    #else
        #define RE_STD_FLT_DENORM_MIN  FLT_MIN  // degraded: no subnormal min
    #endif
    #define RE_STD_FLT_HAS_INF     1
    #define RE_STD_FLT_HAS_QNAN    1
    #define RE_STD_FLT_HAS_DENORM  1
    #define RE_STD_DBL_MANT_DIG  DBL_MANT_DIG
    #define RE_STD_DBL_DIG  DBL_DIG
    #define RE_STD_DBL_MIN_EXP  DBL_MIN_EXP
    #define RE_STD_DBL_MIN_10_EXP  DBL_MIN_10_EXP
    #define RE_STD_DBL_MAX_EXP  DBL_MAX_EXP
    #define RE_STD_DBL_MAX_10_EXP  DBL_MAX_10_EXP
    #define RE_STD_DBL_MAX  DBL_MAX
    #define RE_STD_DBL_MIN  DBL_MIN
    #define RE_STD_DBL_EPSILON  DBL_EPSILON
    #if defined(DBL_TRUE_MIN)
        #define RE_STD_DBL_DENORM_MIN  DBL_TRUE_MIN
    #else
        #define RE_STD_DBL_DENORM_MIN  DBL_MIN  // degraded: no subnormal min
    #endif
    #define RE_STD_DBL_HAS_INF     1
    #define RE_STD_DBL_HAS_QNAN    1
    #define RE_STD_DBL_HAS_DENORM  1
    #define RE_STD_LDBL_MANT_DIG  LDBL_MANT_DIG
    #define RE_STD_LDBL_DIG  LDBL_DIG
    #define RE_STD_LDBL_MIN_EXP  LDBL_MIN_EXP
    #define RE_STD_LDBL_MIN_10_EXP  LDBL_MIN_10_EXP
    #define RE_STD_LDBL_MAX_EXP  LDBL_MAX_EXP
    #define RE_STD_LDBL_MAX_10_EXP  LDBL_MAX_10_EXP
    #define RE_STD_LDBL_MAX  LDBL_MAX
    #define RE_STD_LDBL_MIN  LDBL_MIN
    #define RE_STD_LDBL_EPSILON  LDBL_EPSILON
    #if defined(LDBL_TRUE_MIN)
        #define RE_STD_LDBL_DENORM_MIN  LDBL_TRUE_MIN
    #else
        #define RE_STD_LDBL_DENORM_MIN  LDBL_MIN  // degraded: no subnormal min
    #endif
    #define RE_STD_LDBL_HAS_INF     1
    #define RE_STD_LDBL_HAS_QNAN    1
    #define RE_STD_LDBL_HAS_DENORM  1
#endif

// infinity / NaN need compiler builtins (no portable header source).
#if defined(__has_builtin)
    #if __has_builtin(__builtin_huge_valf)
        #define RE_STD_LIMITS_BUILTINS 1
    #endif
#endif
#if !defined(RE_STD_LIMITS_BUILTINS)
    #if ( defined(__GNUC__) || defined(__clang__) )
        #define RE_STD_LIMITS_BUILTINS 1
    #else
        #define RE_STD_LIMITS_BUILTINS 0
    #endif
#endif

namespace re_std
{

    // numeric_limits
    //   trait: primary template. For every non-arithmetic type, is_specialized
    // is false and all members are zero / false (matching std).
    template<typename Type>
    struct numeric_limits
    {
        static RE_STD_CONSTEXPR const bool is_specialized = false;
        static RE_STD_CONSTEXPR const bool is_signed      = false;
        static RE_STD_CONSTEXPR const bool is_integer     = false;
        static RE_STD_CONSTEXPR const bool is_exact       = false;
        static RE_STD_CONSTEXPR const int  radix          = 0;
        static RE_STD_CONSTEXPR const int  digits         = 0;
        static RE_STD_CONSTEXPR const int  digits10       = 0;
        static RE_STD_CONSTEXPR const int  max_digits10   = 0;
        static RE_STD_CONSTEXPR const int  min_exponent   = 0;
        static RE_STD_CONSTEXPR const int  min_exponent10 = 0;
        static RE_STD_CONSTEXPR const int  max_exponent   = 0;
        static RE_STD_CONSTEXPR const int  max_exponent10 = 0;
        static RE_STD_CONSTEXPR const bool has_infinity      = false;
        static RE_STD_CONSTEXPR const bool has_quiet_NaN     = false;
        static RE_STD_CONSTEXPR const bool has_signaling_NaN = false;
        static RE_STD_CONSTEXPR const float_denorm_style has_denorm = denorm_absent;
        static RE_STD_CONSTEXPR const bool has_denorm_loss   = false;
        static RE_STD_CONSTEXPR const bool is_iec559  = false;
        static RE_STD_CONSTEXPR const bool is_bounded = false;
        static RE_STD_CONSTEXPR const bool is_modulo  = false;
        static RE_STD_CONSTEXPR const bool traps      = false;
        static RE_STD_CONSTEXPR const bool tinyness_before = false;
        static RE_STD_CONSTEXPR const float_round_style round_style = round_toward_zero;

        /**
         * @brief Returns a value-initialized Type: min() for a type
         *        numeric_limits does not know.
         *
         * @note    The primary template, for a type with no specialization:
         *          is_specialized is false and every function returns Type().
         *
         * @return Type().
         */
        static RE_STD_CONSTEXPR
        Type (min)() RE_STD_NOEXCEPT
        {
            return Type();
        }

        /**
         * @brief Returns a value-initialized Type: max() for a type
         *        numeric_limits does not know.
         *
         * @note    The primary template, for a type with no specialization:
         *          is_specialized is false and every function returns Type().
         *
         * @return Type().
         */
        static RE_STD_CONSTEXPR
        Type (max)() RE_STD_NOEXCEPT
        {
            return Type();
        }

        /**
         * @brief Returns a value-initialized Type: lowest() for a type
         *        numeric_limits does not know.
         *
         * @note    The primary template, for a type with no specialization:
         *          is_specialized is false and every function returns Type().
         *
         * @return Type().
         */
        static RE_STD_CONSTEXPR
        Type lowest() RE_STD_NOEXCEPT
        {
            return Type();
        }

        /**
         * @brief Returns a value-initialized Type: epsilon() for a type
         *        numeric_limits does not know.
         *
         * @note    The primary template, for a type with no specialization:
         *          is_specialized is false and every function returns Type().
         *
         * @return Type().
         */
        static RE_STD_CONSTEXPR
        Type epsilon() RE_STD_NOEXCEPT
        {
            return Type();
        }

        /**
         * @brief Returns a value-initialized Type: round_error() for a type
         *        numeric_limits does not know.
         *
         * @note    The primary template, for a type with no specialization:
         *          is_specialized is false and every function returns Type().
         *
         * @return Type().
         */
        static RE_STD_CONSTEXPR
        Type round_error() RE_STD_NOEXCEPT
        {
            return Type();
        }

        /**
         * @brief Returns a value-initialized Type: infinity() for a type
         *        numeric_limits does not know.
         *
         * @note    The primary template, for a type with no specialization:
         *          is_specialized is false and every function returns Type().
         *
         * @return Type().
         */
        static RE_STD_CONSTEXPR
        Type infinity() RE_STD_NOEXCEPT
        {
            return Type();
        }

        /**
         * @brief Returns a value-initialized Type: quiet_NaN() for a type
         *        numeric_limits does not know.
         *
         * @note    The primary template, for a type with no specialization:
         *          is_specialized is false and every function returns Type().
         *
         * @return Type().
         */
        static RE_STD_CONSTEXPR
        Type quiet_NaN() RE_STD_NOEXCEPT
        {
            return Type();
        }

        /**
         * @brief Returns a value-initialized Type: signaling_NaN() for a type
         *        numeric_limits does not know.
         *
         * @note    The primary template, for a type with no specialization:
         *          is_specialized is false and every function returns Type().
         *
         * @return Type().
         */
        static RE_STD_CONSTEXPR
        Type signaling_NaN() RE_STD_NOEXCEPT
        {
            return Type();
        }

        /**
         * @brief Returns a value-initialized Type: denorm_min() for a type
         *        numeric_limits does not know.
         *
         * @note    The primary template, for a type with no specialization:
         *          is_specialized is false and every function returns Type().
         *
         * @return Type().
         */
        static RE_STD_CONSTEXPR
        Type denorm_min() RE_STD_NOEXCEPT
        {
            return Type();
        }
    };

namespace internal
{

    // integer_limits_base
    //   trait: the shared numeric_limits body for every fundamental integer
    // type. Signedness, digit counts and min()/max() are all derived from Type
    // itself (so it is correct for char / wchar_t, whose signedness is
    // implementation-defined) with no dependency on <climits> values.
    template<typename Type>
    struct integer_limits_base
    {
        static RE_STD_CONSTEXPR const bool is_specialized = true;
        // signed iff -1 compares below 1 (avoids the always-false `< 0` warning).
        static RE_STD_CONSTEXPR const bool is_signed =
            ( static_cast<Type>(-1) < static_cast<Type>(1) );
        static RE_STD_CONSTEXPR const bool is_integer = true;
        static RE_STD_CONSTEXPR const bool is_exact   = true;
        static RE_STD_CONSTEXPR const int  radix      = 2;
        static RE_STD_CONSTEXPR const int  digits =
            ( static_cast<int>(sizeof(Type) * RE_STD_CHAR_BIT) - (is_signed ? 1 : 0) );
        static RE_STD_CONSTEXPR const int  digits10     = digits * 643 / 2136;
        static RE_STD_CONSTEXPR const int  max_digits10 = 0;
        static RE_STD_CONSTEXPR const int  min_exponent   = 0;
        static RE_STD_CONSTEXPR const int  min_exponent10 = 0;
        static RE_STD_CONSTEXPR const int  max_exponent   = 0;
        static RE_STD_CONSTEXPR const int  max_exponent10 = 0;
        static RE_STD_CONSTEXPR const bool has_infinity      = false;
        static RE_STD_CONSTEXPR const bool has_quiet_NaN     = false;
        static RE_STD_CONSTEXPR const bool has_signaling_NaN = false;
        static RE_STD_CONSTEXPR const float_denorm_style has_denorm = denorm_absent;
        static RE_STD_CONSTEXPR const bool has_denorm_loss = false;
        static RE_STD_CONSTEXPR const bool is_iec559  = false;
        static RE_STD_CONSTEXPR const bool is_bounded = true;
        static RE_STD_CONSTEXPR const bool is_modulo  = !is_signed;
        static RE_STD_CONSTEXPR const bool traps      = true;
        static RE_STD_CONSTEXPR const bool tinyness_before = false;
        static RE_STD_CONSTEXPR const float_round_style round_style = round_toward_zero;

        /**
         * @brief Returns the integer type's largest value: its digits value
         *        bits all set.
         *
         * @return the maximum.
         */
        static RE_STD_CONSTEXPR
        Type (max)() RE_STD_NOEXCEPT
        {
            // the highest value bit, those below it, and so all of them: no step
            // leaves Type, whichever its size
            return static_cast<Type>(
                ( ( (static_cast<Type>(1) << (digits - 1)) - 1 ) << 1 ) + 1);
        }

        /**
         * @brief Returns the integer type's smallest value.
         *
         * @return -max() - 1 for a signed type, 0 for an unsigned one.
         */
        static RE_STD_CONSTEXPR
        Type (min)() RE_STD_NOEXCEPT
        {
            return is_signed ? static_cast<Type>( -(max)() - 1 )
                             : static_cast<Type>(0);
        }

        /**
         * @brief Returns the integer type's lowest value, the same as min().
         *
         * @return min().
         */
        static RE_STD_CONSTEXPR
        Type lowest() RE_STD_NOEXCEPT
        {
            return (min)();
        }

        /**
         * @brief Returns 0: an integer type has no epsilon.
         *
         * @return 0.
         */
        static RE_STD_CONSTEXPR
        Type epsilon() RE_STD_NOEXCEPT
        {
            return static_cast<Type>(0);
        }

        /**
         * @brief Returns 0: an integer type has no rounding error.
         *
         * @return 0.
         */
        static RE_STD_CONSTEXPR
        Type round_error() RE_STD_NOEXCEPT
        {
            return static_cast<Type>(0);
        }

        /**
         * @brief Returns 0: an integer type has no infinity.
         *
         * @return 0.
         */
        static RE_STD_CONSTEXPR
        Type infinity() RE_STD_NOEXCEPT
        {
            return static_cast<Type>(0);
        }

        /**
         * @brief Returns 0: an integer type has no quiet NaN.
         *
         * @return 0.
         */
        static RE_STD_CONSTEXPR
        Type quiet_NaN() RE_STD_NOEXCEPT
        {
            return static_cast<Type>(0);
        }

        /**
         * @brief Returns 0: an integer type has no signaling NaN.
         *
         * @return 0.
         */
        static RE_STD_CONSTEXPR
        Type signaling_NaN() RE_STD_NOEXCEPT
        {
            return static_cast<Type>(0);
        }

        /**
         * @brief Returns 0: an integer type has no denormal.
         *
         * @return 0.
         */
        static RE_STD_CONSTEXPR
        Type denorm_min() RE_STD_NOEXCEPT
        {
            return static_cast<Type>(0);
        }
    };

}  // internal

    // numeric_limits<bool>
    //   trait: specialisation for bool (digits = 1, not modulo).
    template<>
    struct numeric_limits<bool>
    {
        static RE_STD_CONSTEXPR const bool is_specialized = true;
        static RE_STD_CONSTEXPR const bool is_signed   = false;
        static RE_STD_CONSTEXPR const bool is_integer  = true;
        static RE_STD_CONSTEXPR const bool is_exact    = true;
        static RE_STD_CONSTEXPR const int  radix       = 2;
        static RE_STD_CONSTEXPR const int  digits      = 1;
        static RE_STD_CONSTEXPR const int  digits10    = 0;
        static RE_STD_CONSTEXPR const int  max_digits10 = 0;
        static RE_STD_CONSTEXPR const int  min_exponent   = 0;
        static RE_STD_CONSTEXPR const int  min_exponent10 = 0;
        static RE_STD_CONSTEXPR const int  max_exponent   = 0;
        static RE_STD_CONSTEXPR const int  max_exponent10 = 0;
        static RE_STD_CONSTEXPR const bool has_infinity      = false;
        static RE_STD_CONSTEXPR const bool has_quiet_NaN     = false;
        static RE_STD_CONSTEXPR const bool has_signaling_NaN = false;
        static RE_STD_CONSTEXPR const float_denorm_style has_denorm = denorm_absent;
        static RE_STD_CONSTEXPR const bool has_denorm_loss = false;
        static RE_STD_CONSTEXPR const bool is_iec559  = false;
        static RE_STD_CONSTEXPR const bool is_bounded = true;
        static RE_STD_CONSTEXPR const bool is_modulo  = false;
        static RE_STD_CONSTEXPR const bool traps      = true;
        static RE_STD_CONSTEXPR const bool tinyness_before = false;
        static RE_STD_CONSTEXPR const float_round_style round_style = round_toward_zero;

        /**
         * @brief Returns bool's smallest value.
         *
         * @return false.
         */
        static RE_STD_CONSTEXPR
        bool (min)() RE_STD_NOEXCEPT
        {
            return false;
        }

        /**
         * @brief Returns bool's largest value.
         *
         * @return true.
         */
        static RE_STD_CONSTEXPR
        bool (max)() RE_STD_NOEXCEPT
        {
            return true;
        }

        /**
         * @brief Returns bool's lowest value.
         *
         * @return false.
         */
        static RE_STD_CONSTEXPR
        bool lowest() RE_STD_NOEXCEPT
        {
            return false;
        }

        /**
         * @brief Returns bool's epsilon: it has none.
         *
         * @return false.
         */
        static RE_STD_CONSTEXPR
        bool epsilon() RE_STD_NOEXCEPT
        {
            return false;
        }

        /**
         * @brief Returns bool's round_error: it has none.
         *
         * @return false.
         */
        static RE_STD_CONSTEXPR
        bool round_error() RE_STD_NOEXCEPT
        {
            return false;
        }

        /**
         * @brief Returns bool's infinity: it has none.
         *
         * @return false.
         */
        static RE_STD_CONSTEXPR
        bool infinity() RE_STD_NOEXCEPT
        {
            return false;
        }

        /**
         * @brief Returns bool's quiet_NaN: it has none.
         *
         * @return false.
         */
        static RE_STD_CONSTEXPR
        bool quiet_NaN() RE_STD_NOEXCEPT
        {
            return false;
        }

        /**
         * @brief Returns bool's signaling_NaN: it has none.
         *
         * @return false.
         */
        static RE_STD_CONSTEXPR
        bool signaling_NaN() RE_STD_NOEXCEPT
        {
            return false;
        }

        /**
         * @brief Returns bool's denorm_min: it has none.
         *
         * @return false.
         */
        static RE_STD_CONSTEXPR
        bool denorm_min() RE_STD_NOEXCEPT
        {
            return false;
        }
    };
    // numeric_limits<char>
    //   trait: specialisation for char (via integer_limits_base).
    template<>
    struct numeric_limits<char> : internal::integer_limits_base<char>
    {
    };
    // numeric_limits<signed char>
    //   trait: specialisation for signed char (via integer_limits_base).
    template<>
    struct numeric_limits<signed char> : internal::integer_limits_base<signed char>
    {
    };
    // numeric_limits<unsigned char>
    //   trait: specialisation for unsigned char (via integer_limits_base).
    template<>
    struct numeric_limits<unsigned char> : internal::integer_limits_base<unsigned char>
    {
    };
    // numeric_limits<wchar_t>
    //   trait: specialisation for wchar_t (via integer_limits_base).
    template<>
    struct numeric_limits<wchar_t> : internal::integer_limits_base<wchar_t>
    {
    };
    // numeric_limits<short>
    //   trait: specialisation for short (via integer_limits_base).
    template<>
    struct numeric_limits<short> : internal::integer_limits_base<short>
    {
    };
    // numeric_limits<unsigned short>
    //   trait: specialisation for unsigned short (via integer_limits_base).
    template<>
    struct numeric_limits<unsigned short> : internal::integer_limits_base<unsigned short>
    {
    };
    // numeric_limits<int>
    //   trait: specialisation for int (via integer_limits_base).
    template<>
    struct numeric_limits<int> : internal::integer_limits_base<int>
    {
    };
    // numeric_limits<unsigned int>
    //   trait: specialisation for unsigned int (via integer_limits_base).
    template<>
    struct numeric_limits<unsigned int> : internal::integer_limits_base<unsigned int>
    {
    };
    // numeric_limits<long>
    //   trait: specialisation for long (via integer_limits_base).
    template<>
    struct numeric_limits<long> : internal::integer_limits_base<long>
    {
    };
    // numeric_limits<unsigned long>
    //   trait: specialisation for unsigned long (via integer_limits_base).
    template<>
    struct numeric_limits<unsigned long> : internal::integer_limits_base<unsigned long>
    {
    };
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // numeric_limits<long long>
    //   trait: specialisation for long long (via integer_limits_base).
    template<>
    struct numeric_limits<long long> : internal::integer_limits_base<long long>
    {
    };
    // numeric_limits<unsigned long long>
    //   trait: specialisation for unsigned long long (via integer_limits_base).
    template<>
    struct numeric_limits<unsigned long long> : internal::integer_limits_base<unsigned long long>
    {
    };
#endif  // C++11 (long long)
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // numeric_limits<char16_t>
    //   trait: specialisation for char16_t (via integer_limits_base).
    template<>
    struct numeric_limits<char16_t> : internal::integer_limits_base<char16_t>
    {
    };
    // numeric_limits<char32_t>
    //   trait: specialisation for char32_t (via integer_limits_base).
    template<>
    struct numeric_limits<char32_t> : internal::integer_limits_base<char32_t>
    {
    };
#endif  // C++11 (char16_t / char32_t)
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // numeric_limits<char8_t>
    //   trait: specialisation for char8_t (via integer_limits_base).
    template<>
    struct numeric_limits<char8_t> : internal::integer_limits_base<char8_t>
    {
    };
#endif  // C++20 (char8_t)
#if defined(__SIZEOF_INT128__)
    // numeric_limits<int128>
    //   trait: specialisation for the compiler's signed integer of 128 bits.
    template<>
    struct numeric_limits<internal::int128>
        : internal::integer_limits_base<internal::int128>
    {
    };
    // numeric_limits<uint128>
    //   trait: specialisation for the unsigned one.
    template<>
    struct numeric_limits<internal::uint128>
        : internal::integer_limits_base<internal::uint128>
    {
    };
#endif  // the compiler's 128-bit integers

    // numeric_limits<float>
    //   trait: specialisation for float. Constant values come from the FLT_*
    // macros (compiler-predefined, else <cfloat>); infinity / NaN come from
    // compiler builtins when available, degrading to a documented best effort.
    template<>
    struct numeric_limits<float>
    {
        static RE_STD_CONSTEXPR const bool is_specialized = true;
        static RE_STD_CONSTEXPR const bool is_signed   = true;
        static RE_STD_CONSTEXPR const bool is_integer  = false;
        static RE_STD_CONSTEXPR const bool is_exact    = false;
        static RE_STD_CONSTEXPR const int  radix       = 2;
        static RE_STD_CONSTEXPR const int  digits       = RE_STD_FLT_MANT_DIG;
        static RE_STD_CONSTEXPR const int  digits10     = RE_STD_FLT_DIG;
        static RE_STD_CONSTEXPR const int  max_digits10 = 2 + RE_STD_FLT_MANT_DIG * 643 / 2136;
        static RE_STD_CONSTEXPR const int  min_exponent   = RE_STD_FLT_MIN_EXP;
        static RE_STD_CONSTEXPR const int  min_exponent10 = RE_STD_FLT_MIN_10_EXP;
        static RE_STD_CONSTEXPR const int  max_exponent   = RE_STD_FLT_MAX_EXP;
        static RE_STD_CONSTEXPR const int  max_exponent10 = RE_STD_FLT_MAX_10_EXP;
        static RE_STD_CONSTEXPR const bool has_infinity      = ( RE_STD_FLT_HAS_INF  != 0 );
        static RE_STD_CONSTEXPR const bool has_quiet_NaN     = ( RE_STD_FLT_HAS_QNAN != 0 );
        static RE_STD_CONSTEXPR const bool has_signaling_NaN = ( RE_STD_FLT_HAS_QNAN != 0 );
        static RE_STD_CONSTEXPR const float_denorm_style has_denorm =
            ( RE_STD_FLT_HAS_DENORM != 0 ) ? denorm_present : denorm_absent;
        static RE_STD_CONSTEXPR const bool has_denorm_loss = false;
        static RE_STD_CONSTEXPR const bool is_iec559  = true;
        static RE_STD_CONSTEXPR const bool is_bounded = true;
        static RE_STD_CONSTEXPR const bool is_modulo  = false;
        static RE_STD_CONSTEXPR const bool traps      = false;
        static RE_STD_CONSTEXPR const bool tinyness_before = false;
        static RE_STD_CONSTEXPR const float_round_style round_style = round_to_nearest;

        /**
         * @brief Returns float's smallest positive normal value.
         *
         * @return RE_STD_FLT_MIN.
         */
        static RE_STD_CONSTEXPR
        float (min)() RE_STD_NOEXCEPT
        {
            return RE_STD_FLT_MIN;
        }

        /**
         * @brief Returns float's largest finite value.
         *
         * @return RE_STD_FLT_MAX.
         */
        static RE_STD_CONSTEXPR
        float (max)() RE_STD_NOEXCEPT
        {
            return RE_STD_FLT_MAX;
        }

        /**
         * @brief Returns float's lowest finite value.
         *
         * @return -RE_STD_FLT_MAX.
         */
        static RE_STD_CONSTEXPR
        float lowest() RE_STD_NOEXCEPT
        {
            return -RE_STD_FLT_MAX;
        }

        /**
         * @brief Returns the gap between 1 and the next float.
         *
         * @return RE_STD_FLT_EPSILON.
         */
        static RE_STD_CONSTEXPR
        float epsilon() RE_STD_NOEXCEPT
        {
            return RE_STD_FLT_EPSILON;
        }

        /**
         * @brief Returns float's largest rounding error, rounding to nearest.
         *
         * @return 0.5.
         */
        static RE_STD_CONSTEXPR
        float round_error() RE_STD_NOEXCEPT
        {
            return static_cast<float>(0.5);
        }

        /**
         * @brief Returns float's smallest positive denormal value.
         *
         * @return RE_STD_FLT_DENORM_MIN.
         */
        static RE_STD_CONSTEXPR
        float denorm_min() RE_STD_NOEXCEPT
        {
            return RE_STD_FLT_DENORM_MIN;
        }
#if RE_STD_LIMITS_BUILTINS
        /**
         * @brief Returns float's positive infinity, by the compiler's builtin.
         *
         * @return the infinity.
         */
        static RE_STD_CONSTEXPR
        float infinity() RE_STD_NOEXCEPT
        {
            return __builtin_huge_valf();
        }

        /**
         * @brief Returns a quiet NaN of float, by the compiler's builtin.
         *
         * @return the NaN.
         */
        static RE_STD_CONSTEXPR
        float quiet_NaN() RE_STD_NOEXCEPT
        {
            return __builtin_nanf("");
        }

        /**
         * @brief Returns a signaling NaN of float, by the compiler's builtin.
         *
         * @return the NaN.
         */
        static RE_STD_CONSTEXPR
        float signaling_NaN() RE_STD_NOEXCEPT
        {
            return __builtin_nansf("");
        }
#else
        /**
         * @brief Stands in for float's infinity where the compiler has no
         *        builtin.
         *
         * @note    A best effort where the compiler has no builtins;
         *          has_infinity and has_quiet_NaN say what the type really has.
         *
         * @return max(), the nearest value.
         */
        static RE_STD_CONSTEXPR
        float infinity() RE_STD_NOEXCEPT
        {
            return RE_STD_FLT_MAX;
        }

        /**
         * @brief Stands in for a quiet NaN of float where the compiler has no
         *        builtin.
         *
         * @note    A best effort where the compiler has no builtins;
         *          has_infinity and has_quiet_NaN say what the type really has.
         *
         * @return 0.
         */
        static RE_STD_CONSTEXPR
        float quiet_NaN() RE_STD_NOEXCEPT
        {
            return static_cast<float>(0);
        }

        /**
         * @brief Stands in for a signaling NaN of float where the compiler has
         *        no builtin.
         *
         * @note    A best effort where the compiler has no builtins;
         *          has_infinity and has_quiet_NaN say what the type really has.
         *
         * @return 0.
         */
        static RE_STD_CONSTEXPR
        float signaling_NaN() RE_STD_NOEXCEPT
        {
            return static_cast<float>(0);
        }
#endif
    };

    // numeric_limits<double>
    //   trait: specialisation for double. Constant values come from the DBL_*
    // macros (compiler-predefined, else <cfloat>); infinity / NaN come from
    // compiler builtins when available, degrading to a documented best effort.
    template<>
    struct numeric_limits<double>
    {
        static RE_STD_CONSTEXPR const bool is_specialized = true;
        static RE_STD_CONSTEXPR const bool is_signed   = true;
        static RE_STD_CONSTEXPR const bool is_integer  = false;
        static RE_STD_CONSTEXPR const bool is_exact    = false;
        static RE_STD_CONSTEXPR const int  radix       = 2;
        static RE_STD_CONSTEXPR const int  digits       = RE_STD_DBL_MANT_DIG;
        static RE_STD_CONSTEXPR const int  digits10     = RE_STD_DBL_DIG;
        static RE_STD_CONSTEXPR const int  max_digits10 = 2 + RE_STD_DBL_MANT_DIG * 643 / 2136;
        static RE_STD_CONSTEXPR const int  min_exponent   = RE_STD_DBL_MIN_EXP;
        static RE_STD_CONSTEXPR const int  min_exponent10 = RE_STD_DBL_MIN_10_EXP;
        static RE_STD_CONSTEXPR const int  max_exponent   = RE_STD_DBL_MAX_EXP;
        static RE_STD_CONSTEXPR const int  max_exponent10 = RE_STD_DBL_MAX_10_EXP;
        static RE_STD_CONSTEXPR const bool has_infinity      = ( RE_STD_DBL_HAS_INF  != 0 );
        static RE_STD_CONSTEXPR const bool has_quiet_NaN     = ( RE_STD_DBL_HAS_QNAN != 0 );
        static RE_STD_CONSTEXPR const bool has_signaling_NaN = ( RE_STD_DBL_HAS_QNAN != 0 );
        static RE_STD_CONSTEXPR const float_denorm_style has_denorm =
            ( RE_STD_DBL_HAS_DENORM != 0 ) ? denorm_present : denorm_absent;
        static RE_STD_CONSTEXPR const bool has_denorm_loss = false;
        static RE_STD_CONSTEXPR const bool is_iec559  = true;
        static RE_STD_CONSTEXPR const bool is_bounded = true;
        static RE_STD_CONSTEXPR const bool is_modulo  = false;
        static RE_STD_CONSTEXPR const bool traps      = false;
        static RE_STD_CONSTEXPR const bool tinyness_before = false;
        static RE_STD_CONSTEXPR const float_round_style round_style = round_to_nearest;

        /**
         * @brief Returns double's smallest positive normal value.
         *
         * @return RE_STD_DBL_MIN.
         */
        static RE_STD_CONSTEXPR
        double (min)() RE_STD_NOEXCEPT
        {
            return RE_STD_DBL_MIN;
        }

        /**
         * @brief Returns double's largest finite value.
         *
         * @return RE_STD_DBL_MAX.
         */
        static RE_STD_CONSTEXPR
        double (max)() RE_STD_NOEXCEPT
        {
            return RE_STD_DBL_MAX;
        }

        /**
         * @brief Returns double's lowest finite value.
         *
         * @return -RE_STD_DBL_MAX.
         */
        static RE_STD_CONSTEXPR
        double lowest() RE_STD_NOEXCEPT
        {
            return -RE_STD_DBL_MAX;
        }

        /**
         * @brief Returns the gap between 1 and the next double.
         *
         * @return RE_STD_DBL_EPSILON.
         */
        static RE_STD_CONSTEXPR
        double epsilon() RE_STD_NOEXCEPT
        {
            return RE_STD_DBL_EPSILON;
        }

        /**
         * @brief Returns double's largest rounding error, rounding to nearest.
         *
         * @return 0.5.
         */
        static RE_STD_CONSTEXPR
        double round_error() RE_STD_NOEXCEPT
        {
            return static_cast<double>(0.5);
        }

        /**
         * @brief Returns double's smallest positive denormal value.
         *
         * @return RE_STD_DBL_DENORM_MIN.
         */
        static RE_STD_CONSTEXPR
        double denorm_min() RE_STD_NOEXCEPT
        {
            return RE_STD_DBL_DENORM_MIN;
        }
#if RE_STD_LIMITS_BUILTINS
        /**
         * @brief Returns double's positive infinity, by the compiler's builtin.
         *
         * @return the infinity.
         */
        static RE_STD_CONSTEXPR
        double infinity() RE_STD_NOEXCEPT
        {
            return __builtin_huge_val();
        }

        /**
         * @brief Returns a quiet NaN of double, by the compiler's builtin.
         *
         * @return the NaN.
         */
        static RE_STD_CONSTEXPR
        double quiet_NaN() RE_STD_NOEXCEPT
        {
            return __builtin_nan("");
        }

        /**
         * @brief Returns a signaling NaN of double, by the compiler's builtin.
         *
         * @return the NaN.
         */
        static RE_STD_CONSTEXPR
        double signaling_NaN() RE_STD_NOEXCEPT
        {
            return __builtin_nans("");
        }
#else
        /**
         * @brief Stands in for double's infinity where the compiler has no
         *        builtin.
         *
         * @note    A best effort where the compiler has no builtins;
         *          has_infinity and has_quiet_NaN say what the type really has.
         *
         * @return max(), the nearest value.
         */
        static RE_STD_CONSTEXPR
        double infinity() RE_STD_NOEXCEPT
        {
            return RE_STD_DBL_MAX;
        }

        /**
         * @brief Stands in for a quiet NaN of double where the compiler has no
         *        builtin.
         *
         * @note    A best effort where the compiler has no builtins;
         *          has_infinity and has_quiet_NaN say what the type really has.
         *
         * @return 0.
         */
        static RE_STD_CONSTEXPR
        double quiet_NaN() RE_STD_NOEXCEPT
        {
            return static_cast<double>(0);
        }

        /**
         * @brief Stands in for a signaling NaN of double where the compiler has
         *        no builtin.
         *
         * @note    A best effort where the compiler has no builtins;
         *          has_infinity and has_quiet_NaN say what the type really has.
         *
         * @return 0.
         */
        static RE_STD_CONSTEXPR
        double signaling_NaN() RE_STD_NOEXCEPT
        {
            return static_cast<double>(0);
        }
#endif
    };

    // numeric_limits<long double>
    //   trait: specialisation for long double. Constant values come from the LDBL_*
    // macros (compiler-predefined, else <cfloat>); infinity / NaN come from
    // compiler builtins when available, degrading to a documented best effort.
    template<>
    struct numeric_limits<long double>
    {
        static RE_STD_CONSTEXPR const bool is_specialized = true;
        static RE_STD_CONSTEXPR const bool is_signed   = true;
        static RE_STD_CONSTEXPR const bool is_integer  = false;
        static RE_STD_CONSTEXPR const bool is_exact    = false;
        static RE_STD_CONSTEXPR const int  radix       = 2;
        static RE_STD_CONSTEXPR const int  digits       = RE_STD_LDBL_MANT_DIG;
        static RE_STD_CONSTEXPR const int  digits10     = RE_STD_LDBL_DIG;
        static RE_STD_CONSTEXPR const int  max_digits10 = 2 + RE_STD_LDBL_MANT_DIG * 643 / 2136;
        static RE_STD_CONSTEXPR const int  min_exponent   = RE_STD_LDBL_MIN_EXP;
        static RE_STD_CONSTEXPR const int  min_exponent10 = RE_STD_LDBL_MIN_10_EXP;
        static RE_STD_CONSTEXPR const int  max_exponent   = RE_STD_LDBL_MAX_EXP;
        static RE_STD_CONSTEXPR const int  max_exponent10 = RE_STD_LDBL_MAX_10_EXP;
        static RE_STD_CONSTEXPR const bool has_infinity      = ( RE_STD_LDBL_HAS_INF  != 0 );
        static RE_STD_CONSTEXPR const bool has_quiet_NaN     = ( RE_STD_LDBL_HAS_QNAN != 0 );
        static RE_STD_CONSTEXPR const bool has_signaling_NaN = ( RE_STD_LDBL_HAS_QNAN != 0 );
        static RE_STD_CONSTEXPR const float_denorm_style has_denorm =
            ( RE_STD_LDBL_HAS_DENORM != 0 ) ? denorm_present : denorm_absent;
        static RE_STD_CONSTEXPR const bool has_denorm_loss = false;
        static RE_STD_CONSTEXPR const bool is_iec559  = true;
        static RE_STD_CONSTEXPR const bool is_bounded = true;
        static RE_STD_CONSTEXPR const bool is_modulo  = false;
        static RE_STD_CONSTEXPR const bool traps      = false;
        static RE_STD_CONSTEXPR const bool tinyness_before = false;
        static RE_STD_CONSTEXPR const float_round_style round_style = round_to_nearest;

        /**
         * @brief Returns long double's smallest positive normal value.
         *
         * @return RE_STD_LDBL_MIN.
         */
        static RE_STD_CONSTEXPR
        long double (min)() RE_STD_NOEXCEPT
        {
            return RE_STD_LDBL_MIN;
        }

        /**
         * @brief Returns long double's largest finite value.
         *
         * @return RE_STD_LDBL_MAX.
         */
        static RE_STD_CONSTEXPR
        long double (max)() RE_STD_NOEXCEPT
        {
            return RE_STD_LDBL_MAX;
        }

        /**
         * @brief Returns long double's lowest finite value.
         *
         * @return -RE_STD_LDBL_MAX.
         */
        static RE_STD_CONSTEXPR
        long double lowest() RE_STD_NOEXCEPT
        {
            return -RE_STD_LDBL_MAX;
        }

        /**
         * @brief Returns the gap between 1 and the next long double.
         *
         * @return RE_STD_LDBL_EPSILON.
         */
        static RE_STD_CONSTEXPR
        long double epsilon() RE_STD_NOEXCEPT
        {
            return RE_STD_LDBL_EPSILON;
        }

        /**
         * @brief Returns long double's largest rounding error, rounding to
         *        nearest.
         *
         * @return 0.5.
         */
        static RE_STD_CONSTEXPR
        long double round_error() RE_STD_NOEXCEPT
        {
            return static_cast<long double>(0.5);
        }

        /**
         * @brief Returns long double's smallest positive denormal value.
         *
         * @return RE_STD_LDBL_DENORM_MIN.
         */
        static RE_STD_CONSTEXPR
        long double denorm_min() RE_STD_NOEXCEPT
        {
            return RE_STD_LDBL_DENORM_MIN;
        }
#if RE_STD_LIMITS_BUILTINS
        /**
         * @brief Returns long double's positive infinity, by the compiler's
         *        builtin.
         *
         * @return the infinity.
         */
        static RE_STD_CONSTEXPR
        long double infinity() RE_STD_NOEXCEPT
        {
            return __builtin_huge_vall();
        }

        /**
         * @brief Returns a quiet NaN of long double, by the compiler's builtin.
         *
         * @return the NaN.
         */
        static RE_STD_CONSTEXPR
        long double quiet_NaN() RE_STD_NOEXCEPT
        {
            return __builtin_nanl("");
        }

        /**
         * @brief Returns a signaling NaN of long double, by the compiler's
         *        builtin.
         *
         * @return the NaN.
         */
        static RE_STD_CONSTEXPR
        long double signaling_NaN() RE_STD_NOEXCEPT
        {
            return __builtin_nansl("");
        }
#else
        /**
         * @brief Stands in for long double's infinity where the compiler has no
         *        builtin.
         *
         * @note    A best effort where the compiler has no builtins;
         *          has_infinity and has_quiet_NaN say what the type really has.
         *
         * @return max(), the nearest value.
         */
        static RE_STD_CONSTEXPR
        long double infinity() RE_STD_NOEXCEPT
        {
            return RE_STD_LDBL_MAX;
        }

        /**
         * @brief Stands in for a quiet NaN of long double where the compiler
         *        has no builtin.
         *
         * @note    A best effort where the compiler has no builtins;
         *          has_infinity and has_quiet_NaN say what the type really has.
         *
         * @return 0.
         */
        static RE_STD_CONSTEXPR
        long double quiet_NaN() RE_STD_NOEXCEPT
        {
            return static_cast<long double>(0);
        }

        /**
         * @brief Stands in for a signaling NaN of long double where the
         *        compiler has no builtin.
         *
         * @note    A best effort where the compiler has no builtins;
         *          has_infinity and has_quiet_NaN say what the type really has.
         *
         * @return 0.
         */
        static RE_STD_CONSTEXPR
        long double signaling_NaN() RE_STD_NOEXCEPT
        {
            return static_cast<long double>(0);
        }
#endif
    };

    // numeric_limits<const Type>
    //   trait: a const type has the limits of the unqualified one.
    template<typename Type>
    struct numeric_limits<const Type> : numeric_limits<Type>
    {
    };

    // numeric_limits<volatile Type>
    //   trait: a volatile type has the limits of the unqualified one.
    template<typename Type>
    struct numeric_limits<volatile Type> : numeric_limits<Type>
    {
    };

    // numeric_limits<const volatile Type>
    //   trait: a const volatile type has the limits of the unqualified one.
    template<typename Type>
    struct numeric_limits<const volatile Type> : numeric_limits<Type>
    {
    };

}  // re_std

#undef RE_STD_CHAR_BIT
#undef RE_STD_FLT_MANT_DIG
#undef RE_STD_FLT_DIG
#undef RE_STD_FLT_MIN_EXP
#undef RE_STD_FLT_MIN_10_EXP
#undef RE_STD_FLT_MAX_EXP
#undef RE_STD_FLT_MAX_10_EXP
#undef RE_STD_FLT_MAX
#undef RE_STD_FLT_MIN
#undef RE_STD_FLT_EPSILON
#undef RE_STD_FLT_DENORM_MIN
#undef RE_STD_FLT_HAS_INF
#undef RE_STD_FLT_HAS_QNAN
#undef RE_STD_FLT_HAS_DENORM
#undef RE_STD_DBL_MANT_DIG
#undef RE_STD_DBL_DIG
#undef RE_STD_DBL_MIN_EXP
#undef RE_STD_DBL_MIN_10_EXP
#undef RE_STD_DBL_MAX_EXP
#undef RE_STD_DBL_MAX_10_EXP
#undef RE_STD_DBL_MAX
#undef RE_STD_DBL_MIN
#undef RE_STD_DBL_EPSILON
#undef RE_STD_DBL_DENORM_MIN
#undef RE_STD_DBL_HAS_INF
#undef RE_STD_DBL_HAS_QNAN
#undef RE_STD_DBL_HAS_DENORM
#undef RE_STD_LDBL_MANT_DIG
#undef RE_STD_LDBL_DIG
#undef RE_STD_LDBL_MIN_EXP
#undef RE_STD_LDBL_MIN_10_EXP
#undef RE_STD_LDBL_MAX_EXP
#undef RE_STD_LDBL_MAX_10_EXP
#undef RE_STD_LDBL_MAX
#undef RE_STD_LDBL_MIN
#undef RE_STD_LDBL_EPSILON
#undef RE_STD_LDBL_DENORM_MIN
#undef RE_STD_LDBL_HAS_INF
#undef RE_STD_LDBL_HAS_QNAN
#undef RE_STD_LDBL_HAS_DENORM
#undef RE_STD_LIMITS_BUILTINS


#endif  // RE_STD_LIMITS_NUMERIC_LIMITS_HPP
