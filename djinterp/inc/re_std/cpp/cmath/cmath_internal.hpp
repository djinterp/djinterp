/*******************************************************************************
* djinterp [re_std]                                           cmath_internal.hpp
*
* cmath module internals header:
*   What the functions of <cmath> share. No public symbols.
*
*   THREE PARTS:
*
*     promoted    the type a function computes in, from its arguments' types
*     libm        the C library's functions under one name each at every level
*     constant_*  answers by arithmetic alone, for a constant expression,
*                 where the C library cannot be called
*
*   ONE TEMPLATE TAKES THE PLACE OF AN OVERLOAD SET. std declares each function
* for float, double and long double, and says what a call with integers or a
* mixture gives. promoted states that rule once: an integer counts as double,
* the widest type wins, and a class converts to whichever of the three it
* converts to best, exactly as overload resolution over the three would choose.
* A type that converts to none, or to several equally well, leaves the function
* out of the call.
*
*   It also keeps a call from being ambiguous. <math.h> puts double
* floor(double) in the global namespace; where a using-directive brings re_std's
* floor beside it, the one that is no template wins, and both give the same
* value.
*
*   THE CONSTANT HALF HERE IS EXACT. The functions whose result is defined to
* the last bit need nothing else: rounding, remainders, taking a number apart
* and putting it together, neighbours. Each step is an operation that cannot
* round, which the comments say where it is not plain. They are written for any
* binary format of up to 120 digits, so float, double, x87's 64-bit long double
* and the 113-bit one of AArch64 share them. The elementary functions, sin to
* pow, have kernels of their own, in the kernel_*.hpp headers, which come from
* djinterp's math module.
*
*   RUN TIME USES NEITHER: there the C library's function, usually one
* instruction, does the work.
*
* HOW TO USE
* ----------
*   Not included by a program: the module's headers include it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   RE_STD_HAS_C99_MATH, which this header finds and a build may define first.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/cmath/cmath_internal.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  C99 FUNCTIONS
    -------------
2.  PROMOTION
    ---------
3.  THE C LIBRARY'S FUNCTIONS
    -------------------------
4.  CONSTANT EVALUATION
    -------------------
*/

#ifndef RE_STD_CMATH_INTERNAL_HPP
#define RE_STD_CMATH_INTERNAL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// std
#include <cmath>  // the C library's functions

// re_std
#include "../limits/numeric_limits.hpp"       // numeric_limits
#include "../type_traits/enable_if.hpp"       // enable_if
#include "../type_traits/is_integral.hpp"     // is_integral
#include "../type_traits/is_constant_evaluated.hpp"  // is_constant_evaluated
#if ( (RE_STD_LANG_IS_CPP11_OR_HIGHER)  &&                                     \
      !defined(RE_STD_COMPILER_GCC)     &&                                     \
      !defined(RE_STD_COMPILER_CLANG) )
    #include "../bit/bit_cast.hpp"         // bit_cast
    #include "../cstdint/cstdint.hpp"      // uint64_t
#endif


//==============================================================================
// 1.  C99 FUNCTIONS
//==============================================================================

// RE_STD_HAS_C99_MATH
//   constant: 1 if the functions C99 added are there: from C++11, whose
// <cmath> has them, and at C++98 through the builtins of GCC, Clang and what
// follows them. 0 leaves out, at C++98, what only they can give.
#ifndef RE_STD_HAS_C99_MATH
    #if ( (RE_STD_LANG_IS_CPP11_OR_HIGHER) ||                                  \
          defined(__GNUC__) )
        #define RE_STD_HAS_C99_MATH 1
    #else
        #define RE_STD_HAS_C99_MATH 0
    #endif
#endif  // RE_STD_HAS_C99_MATH

namespace re_std
{

namespace internal
{


//==============================================================================
// 2.  PROMOTION
//==============================================================================

    // float_choice
    //   struct: a type of Rank bytes, so that sizeof tells which overload of
    // choose_float a call would take.
    template<int Rank>
    struct float_choice
    {
        // bytes
        //   member: Rank bytes; never read.
        char bytes[Rank];
    };

    // choose_float, for float, double and long double
    //   function: declared alone, for overload resolution to choose among.
    float_choice<1>
    choose_float(
        float _value
    );

    float_choice<2>
    choose_float(
        double _value
    );

    float_choice<3>
    choose_float(
        long double _value
    );

    // argument_of
    //   function: declared alone, an argument of the type for sizeof.
    template<typename Type>
    Type&
    argument_of();

    // float_rank
    //   trait: 1, 2 or 3 for a type computed in float, double or long double;
    // 0 for one that is no argument.
    template<typename Type,
             bool     Integral = is_integral<Type>::value,
             typename Enable   = void>
    struct float_rank
    {
        // value
        //   constant: 0: nothing chosen.
        static const int value = 0;
    };

    // float_rank<Type, true>
    //   trait: an integer is computed in double.
    template<typename Type,
             typename Enable>
    struct float_rank<Type, true, Enable>
    {
        // value
        //   constant: double's rank.
        static const int value = 2;
    };

    // float_rank<Type, false>
    //   trait: any other type is computed in the one it converts to best.
    template<typename Type>
    struct float_rank<
        Type,
        false,
        typename enable_if<
            (sizeof(choose_float(argument_of<Type>())) > 0)>::type>
    {
        // value
        //   constant: the chosen overload's rank.
        static const int value =
            static_cast<int>(sizeof(choose_float(argument_of<Type>())));
    };

    // float_of_rank
    //   trait: the type of a rank; without a type for 0.
    template<int Rank>
    struct float_of_rank
    {};

    // float_of_rank<1>
    //   trait: float.
    template<>
    struct float_of_rank<1>
    {
        // type
        //   type: float.
        typedef float type;
    };

    // float_of_rank<2>
    //   trait: double.
    template<>
    struct float_of_rank<2>
    {
        // type
        //   type: double.
        typedef double type;
    };

    // float_of_rank<3>
    //   trait: long double.
    template<>
    struct float_of_rank<3>
    {
        // type
        //   type: long double.
        typedef long double type;
    };

    // widest_rank
    //   trait: the greatest of three ranks, or 0 if one of them is 0.
    template<int First,
             int Second,
             int Third>
    struct widest_rank
    {
        // pair
        //   constant: the greater of the first two.
        static const int pair = (First > Second) ? First : Second;

        // value
        //   constant: the greatest, or 0.
        static const int value =
            ( (First == 0)   ||
              (Second == 0)  ||
              (Third == 0) )
                ? 0
                : ((pair > Third) ? pair : Third);
    };

    // promoted
    //   trait: the type a function of one, two or three arguments computes in
    // and, but for a few, returns.
    template<typename First,
             typename Second = First,
             typename Third  = First>
    struct promoted
        : float_of_rank<widest_rank<float_rank<First>::value,
                                    float_rank<Second>::value,
                                    float_rank<Third>::value>::value>
    {};

    // result_if_promoted
    //   trait: Result, for a function of one or two arguments that returns a
    // type of its own; without a type where promoted has none.
    template<typename Result,
             typename First,
             typename Second = First>
    struct result_if_promoted
        : enable_if<(widest_rank<float_rank<First>::value,
                                 float_rank<Second>::value,
                                 2>::value > 0),
                    Result>
    {};


//==============================================================================
// 3.  THE C LIBRARY'S FUNCTIONS
//==============================================================================

    // libm
    //   namespace: the functions of the C library that re_std's own call, by
    // one name each, for float, double and long double.
    namespace libm
    {

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER

        using ::std::acos;
        using ::std::acosh;
        using ::std::asin;
        using ::std::asinh;
        using ::std::atan;
        using ::std::atan2;
        using ::std::atanh;
        using ::std::cbrt;
        using ::std::ceil;
        using ::std::copysign;
        using ::std::cos;
        using ::std::cosh;
        using ::std::exp;
        using ::std::exp2;
        using ::std::expm1;
        using ::std::fabs;
        using ::std::fdim;
        using ::std::floor;
        using ::std::fmax;
        using ::std::fmin;
        using ::std::fmod;
        using ::std::fpclassify;
        using ::std::frexp;
        using ::std::hypot;
        using ::std::ilogb;
        using ::std::isfinite;
        using ::std::isgreater;
        using ::std::isgreaterequal;
        using ::std::isinf;
        using ::std::isless;
        using ::std::islessequal;
        using ::std::islessgreater;
        using ::std::isnan;
        using ::std::isnormal;
        using ::std::isunordered;
        using ::std::ldexp;
        using ::std::llround;
        using ::std::log;
        using ::std::log10;
        using ::std::log1p;
        using ::std::log2;
        using ::std::logb;
        using ::std::lround;
        using ::std::modf;
        using ::std::nextafter;
        using ::std::nexttoward;
        using ::std::pow;
        using ::std::remainder;
        using ::std::remquo;
        using ::std::round;
        using ::std::scalbln;
        using ::std::scalbn;
        using ::std::signbit;
        using ::std::sin;
        using ::std::sinh;
        using ::std::sqrt;
        using ::std::tan;
        using ::std::tanh;
        using ::std::trunc;

    #else

        using ::std::acos;
        using ::std::asin;
        using ::std::atan;
        using ::std::atan2;
        using ::std::ceil;
        using ::std::cos;
        using ::std::cosh;
        using ::std::exp;
        using ::std::fabs;
        using ::std::floor;
        using ::std::fmod;
        using ::std::frexp;
        using ::std::ldexp;
        using ::std::log;
        using ::std::log10;
        using ::std::modf;
        using ::std::pow;
        using ::std::sin;
        using ::std::sinh;
        using ::std::sqrt;
        using ::std::tan;
        using ::std::tanh;

    #if RE_STD_HAS_C99_MATH

        // RE_STD_INTERNAL_LIBM_UNARY, RE_STD_INTERNAL_LIBM_BINARY
        //   macro: defines a C99 function for the three types over the
        // compiler's builtins, which need no declaration that a C++98
        // <math.h> may keep back. Macros, for the 72 definitions differ in a
        // name and a letter; undefined below their use.
        #define RE_STD_INTERNAL_LIBM_UNARY(_name)                              \
            inline float _name(float _x)                                       \
            {                                                                  \
                return __builtin_ ## _name ## f(_x);                           \
            }                                                                  \
            inline double _name(double _x)                                     \
            {                                                                  \
                return __builtin_ ## _name(_x);                                \
            }                                                                  \
            inline long double _name(long double _x)                           \
            {                                                                  \
                return __builtin_ ## _name ## l(_x);                           \
            }
        #define RE_STD_INTERNAL_LIBM_BINARY(_name)                             \
            inline float _name(float _x, float _y)                             \
            {                                                                  \
                return __builtin_ ## _name ## f(_x, _y);                       \
            }                                                                  \
            inline double _name(double _x, double _y)                          \
            {                                                                  \
                return __builtin_ ## _name(_x, _y);                            \
            }                                                                  \
            inline long double _name(long double _x, long double _y)           \
            {                                                                  \
                return __builtin_ ## _name ## l(_x, _y);                       \
            }

        RE_STD_INTERNAL_LIBM_UNARY(acosh)
        RE_STD_INTERNAL_LIBM_UNARY(asinh)
        RE_STD_INTERNAL_LIBM_UNARY(atanh)
        RE_STD_INTERNAL_LIBM_UNARY(cbrt)
        RE_STD_INTERNAL_LIBM_UNARY(erf)
        RE_STD_INTERNAL_LIBM_UNARY(erfc)
        RE_STD_INTERNAL_LIBM_UNARY(exp2)
        RE_STD_INTERNAL_LIBM_UNARY(expm1)
        RE_STD_INTERNAL_LIBM_UNARY(lgamma)
        RE_STD_INTERNAL_LIBM_UNARY(log1p)
        RE_STD_INTERNAL_LIBM_UNARY(log2)
        RE_STD_INTERNAL_LIBM_UNARY(logb)
        RE_STD_INTERNAL_LIBM_UNARY(nearbyint)
        RE_STD_INTERNAL_LIBM_UNARY(rint)
        RE_STD_INTERNAL_LIBM_UNARY(round)
        RE_STD_INTERNAL_LIBM_UNARY(tgamma)
        RE_STD_INTERNAL_LIBM_UNARY(trunc)

        RE_STD_INTERNAL_LIBM_BINARY(copysign)
        RE_STD_INTERNAL_LIBM_BINARY(fdim)
        RE_STD_INTERNAL_LIBM_BINARY(fmax)
        RE_STD_INTERNAL_LIBM_BINARY(fmin)
        RE_STD_INTERNAL_LIBM_BINARY(hypot)
        RE_STD_INTERNAL_LIBM_BINARY(nextafter)
        RE_STD_INTERNAL_LIBM_BINARY(remainder)

        #undef RE_STD_INTERNAL_LIBM_UNARY
        #undef RE_STD_INTERNAL_LIBM_BINARY

        // RE_STD_INTERNAL_LIBM_RESULT, RE_STD_INTERNAL_LIBM_SCALED
        //   macro: as the two above, for a function of one value that returns
        // the type given, and for one whose second argument has a type of its
        // own.
        #define RE_STD_INTERNAL_LIBM_RESULT(_result, _name)                    \
            inline _result _name(float _x)                                     \
            {                                                                  \
                return __builtin_ ## _name ## f(_x);                           \
            }                                                                  \
            inline _result _name(double _x)                                    \
            {                                                                  \
                return __builtin_ ## _name(_x);                                \
            }                                                                  \
            inline _result _name(long double _x)                               \
            {                                                                  \
                return __builtin_ ## _name ## l(_x);                           \
            }
        #define RE_STD_INTERNAL_LIBM_SCALED(_name, _second)                    \
            inline float _name(float _x, _second _y)                           \
            {                                                                  \
                return __builtin_ ## _name ## f(_x, _y);                       \
            }                                                                  \
            inline double _name(double _x, _second _y)                         \
            {                                                                  \
                return __builtin_ ## _name(_x, _y);                            \
            }                                                                  \
            inline long double _name(long double _x, _second _y)               \
            {                                                                  \
                return __builtin_ ## _name ## l(_x, _y);                       \
            }

        RE_STD_INTERNAL_LIBM_RESULT(int, ilogb)
        RE_STD_INTERNAL_LIBM_RESULT(int, signbit)
        RE_STD_INTERNAL_LIBM_RESULT(long, lrint)
        RE_STD_INTERNAL_LIBM_RESULT(long, lround)

    #if RE_STD_HAS_LONG_LONG
        RE_STD_LONG_LONG_DIAG_PUSH

        RE_STD_INTERNAL_LIBM_RESULT(long long, llrint)
        RE_STD_INTERNAL_LIBM_RESULT(long long, llround)

        RE_STD_LONG_LONG_DIAG_POP
    #endif  // RE_STD_HAS_LONG_LONG

        RE_STD_INTERNAL_LIBM_SCALED(scalbn, int)
        RE_STD_INTERNAL_LIBM_SCALED(scalbln, long)
        RE_STD_INTERNAL_LIBM_SCALED(nexttoward, long double)

        #undef RE_STD_INTERNAL_LIBM_RESULT
        #undef RE_STD_INTERNAL_LIBM_SCALED

        // fma and remquo, whose three arguments fit none of the macros
        inline
        float
        fma(
            float _x,
            float _y,
            float _z
        )
        {
            return __builtin_fmaf(_x,
                                  _y,
                                  _z);
        }

        inline
        double
        fma(
            double _x,
            double _y,
            double _z
        )
        {
            return __builtin_fma(_x,
                                 _y,
                                 _z);
        }

        inline
        long double
        fma(
            long double _x,
            long double _y,
            long double _z
        )
        {
            return __builtin_fmal(_x,
                                  _y,
                                  _z);
        }

        inline
        float
        remquo(
            float _x,
            float _y,
            int*  _quotient
        )
        {
            return __builtin_remquof(_x,
                                     _y,
                                     _quotient);
        }

        inline
        double
        remquo(
            double _x,
            double _y,
            int*   _quotient
        )
        {
            return __builtin_remquo(_x,
                                    _y,
                                    _quotient);
        }

        inline
        long double
        remquo(
            long double _x,
            long double _y,
            int*        _quotient
        )
        {
            return __builtin_remquol(_x,
                                     _y,
                                     _quotient);
        }

        // the classification and comparison functions, whose builtins take
        // any of the three types
        template<typename Float>
        bool
        isfinite(
            Float _x
        )
        {
            return __builtin_isfinite(_x) != 0;
        }

        template<typename Float>
        bool
        isinf(
            Float _x
        )
        {
            return __builtin_isinf(_x) != 0;
        }

        template<typename Float>
        bool
        isnan(
            Float _x
        )
        {
            return __builtin_isnan(_x) != 0;
        }

        template<typename Float>
        bool
        isnormal(
            Float _x
        )
        {
            return __builtin_isnormal(_x) != 0;
        }

        template<typename Float>
        int
        fpclassify(
            Float _x
        )
        {
            return __builtin_fpclassify(FP_NAN,
                                        FP_INFINITE,
                                        FP_NORMAL,
                                        FP_SUBNORMAL,
                                        FP_ZERO,
                                        _x);
        }

        template<typename Float>
        bool
        isgreater(
            Float _x,
            Float _y
        )
        {
            return __builtin_isgreater(_x,
                                       _y) != 0;
        }

        template<typename Float>
        bool
        isgreaterequal(
            Float _x,
            Float _y
        )
        {
            return __builtin_isgreaterequal(_x,
                                            _y) != 0;
        }

        template<typename Float>
        bool
        isless(
            Float _x,
            Float _y
        )
        {
            return __builtin_isless(_x,
                                    _y) != 0;
        }

        template<typename Float>
        bool
        islessequal(
            Float _x,
            Float _y
        )
        {
            return __builtin_islessequal(_x,
                                         _y) != 0;
        }

        template<typename Float>
        bool
        islessgreater(
            Float _x,
            Float _y
        )
        {
            return __builtin_islessgreater(_x,
                                           _y) != 0;
        }

        template<typename Float>
        bool
        isunordered(
            Float _x,
            Float _y
        )
        {
            return __builtin_isunordered(_x,
                                         _y) != 0;
        }

    #endif  // RE_STD_HAS_C99_MATH

    #endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    }  // libm


//==============================================================================
// 4.  CONSTANT EVALUATION
//==============================================================================

    // each function below is for a constant expression, and constexpr from
    // C++14, whose rules a loop needs. Below C++14 nothing evaluates them.

#if ( defined(RE_STD_COMPILER_GCC) ||                                          \
      defined(RE_STD_COMPILER_CLANG) )

    /**
     * @brief Tells whether a value's sign bit is set, zeros and NaNs included.
     *
     * @note    copysign is the one builtin that reads the sign of a zero in a
     *          constant expression of both compilers: Clang 18 refuses signbit.
     *
     * @param[in] _value  the value.
     * @return true if the sign bit is set.
     */
    RE_STD_CONSTEXPR_INLINE
    bool
    constant_signbit(
        float _value
    ) RE_STD_NOEXCEPT
    {
        return __builtin_copysignf(1.0f, _value) < 0.0f;
    }

    /**
     * @brief Tells whether a double's sign bit is set, as float's does.
     *
     * @param[in] _value  the value.
     * @return true if the sign bit is set.
     */
    RE_STD_CONSTEXPR_INLINE
    bool
    constant_signbit(
        double _value
    ) RE_STD_NOEXCEPT
    {
        return __builtin_copysign(1.0, _value) < 0.0;
    }

    /**
     * @brief Tells whether a long double's sign bit is set, as float's does.
     *
     * @param[in] _value  the value.
     * @return true if the sign bit is set.
     */
    RE_STD_CONSTEXPR_INLINE
    bool
    constant_signbit(
        long double _value
    ) RE_STD_NOEXCEPT
    {
        return __builtin_copysignl(1.0L, _value) < 0.0L;
    }

#elif RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Tells whether a value's sign bit is set, zeros and NaNs included.
     *
     * @note    Read from a double's bits: a conversion to double keeps the
     *          sign of every value, a zero's and an underflowing one's too.
     *
     * @param[in] _value  the value.
     * @return true if the sign bit is set.
     */
    template<typename Float>
    RE_STD_CONSTEXPR
    bool
    constant_signbit(
        Float _value
    ) RE_STD_NOEXCEPT
    {
        return (re_std::bit_cast<uint64_t>(static_cast<double>(_value)) >> 63)
                   != 0;
    }

#else

    /**
     * @brief Tells whether a value is negative; at C++98 nothing evaluates it.
     *
     * @param[in] _value  the value.
     * @return true if the value is less than zero.
     */
    template<typename Float>
    bool
    constant_signbit(
        Float _value
    )
    {
        return _value < static_cast<Float>(0);
    }

#endif

    /**
     * @brief Returns a power of two.
     *
     * @note    By squaring. The base is squared only while a bit of the
     *          exponent is left, so it never passes the result.
     *
     * @param[in] _exponent  the exponent, from min_exponent - 1 to
     *                       max_exponent - 1, where the result is normal.
     * @return 2 to the _exponent.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    constant_power_of_two(
        int _exponent
    ) RE_STD_NOEXCEPT
    {
        Float result = static_cast<Float>(1);
        Float base   = static_cast<Float>((_exponent < 0) ? 0.5 : 2.0);
        int   left   = (_exponent < 0) ? -_exponent : _exponent;

        // multiply in the base for each bit of the exponent
        while (left != 0)
        {
            if ((left % 2) != 0)
            {
                result *= base;
            }

            left /= 2;

            if (left != 0)
            {
                base *= base;
            }
        }

        return result;
    }

    /**
     * @brief Returns a value without its fraction.
     *
     * @note    Taken off 30 bits at a time, from the top: each piece fits a
     *          long of any width, and each sum and difference is exact.
     *
     * @param[in] _value  the value; an infinity or a NaN comes back as it is.
     * @return the integer nearest _value that is no farther from zero, with
     *         _value's sign, a zero's too.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    constant_trunc(
        Float _value
    ) RE_STD_NOEXCEPT
    {
        const bool  negative = internal::constant_signbit(_value);
        const Float piece    = static_cast<Float>(1073741824.0);  // 2 to the 30
        const Float integral =
            internal::constant_power_of_two<Float>(
                numeric_limits<Float>::digits - 1);

        Float rest  = negative ? -_value : _value;
        Float whole = static_cast<Float>(0);
        Float scale = static_cast<Float>(1);

        // from 2 to the digits - 1 up, every value is an integer
        if (!(rest < integral))
        {
            return _value;
        }

        // find the topmost piece
        while ((rest / scale) >= piece)
        {
            scale *= piece;
        }

        // move the integer part over, piece by piece
        while (scale >= static_cast<Float>(1))
        {
            const Float part =
                static_cast<Float>(static_cast<long>(rest / scale)) * scale;

            whole += part;
            rest  -= part;
            scale /= piece;
        }

        return negative ? -whole : whole;
    }

    /**
     * @brief Divides two magnitudes, for the remainder and the quotient's low
     *        bits.
     *
     * @note    Long division in base two. The divisor is doubled while it goes
     *          into what is left twice, then halved back. A subtraction takes
     *          it from less than twice itself, which is exact (Sterbenz), and
     *          halving undoes a doubling, which is exact too.
     *
     * @param[in]  _dividend  what to divide, finite and not negative.
     * @param[in]  _divisor   what to divide by, finite and positive.
     * @param[out] _quotient  receives the integer quotient, modulo unsigned's
     *                        range.
     * @return the remainder, less than _divisor.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    constant_divide(
        Float     _dividend,
        Float     _divisor,
        unsigned& _quotient
    ) RE_STD_NOEXCEPT
    {
        Float    rest     = _dividend;
        Float    step     = _divisor;
        unsigned quotient = 0u;

        // double the divisor while twice it still goes in; asked this way
        // around, the doubling cannot overflow
        while (step <= (rest - step))
        {
            step += step;
        }

        // one bit of the quotient for each halving
        while (step >= _divisor)
        {
            quotient *= 2u;

            if (rest >= step)
            {
                rest     -= step;
                quotient += 1u;
            }

            step /= static_cast<Float>(2);
        }

        _quotient = quotient;

        return rest;
    }

    /**
     * @brief Takes a magnitude apart into a fraction and a power of two.
     *
     * @param[in]  _magnitude  the value, finite and positive.
     * @param[out] _exponent   receives the power of two.
     * @return the fraction, from one half up to but not one, so that
     *         _magnitude is it times 2 to the _exponent, exactly.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    constant_frexp(
        Float _magnitude,
        int&  _exponent
    ) RE_STD_NOEXCEPT
    {
        const Float leap     = static_cast<Float>(1073741824.0);  // 2 to the 30
        const Float two      = static_cast<Float>(2);
        const Float one      = static_cast<Float>(1);
        Float       fraction = _magnitude;
        int         exponent = 0;

        // by thirty places while far away, then by one
        while (fraction >= leap)
        {
            fraction /= leap;
            exponent += 30;
        }

        while ((fraction * leap) < one)
        {
            fraction *= leap;
            exponent -= 30;
        }

        while (fraction >= one)
        {
            fraction /= two;
            exponent += 1;
        }

        while ((fraction * two) < one)
        {
            fraction *= two;
            exponent -= 1;
        }

        _exponent = exponent;

        return fraction;
    }

    /**
     * @brief Multiplies a value by a power of two, rounding once at most.
     *
     * @note    A subnormal result is reached in one multiplication from a
     *          normal one, so that its bits are rounded off together: two steps
     *          could round twice. An overflow is computed as a division by
     *          zero: the same infinity, and one every compiler refuses in a
     *          constant expression, where Clang lets a product overflow. The
     *          zero is a difference, as MSVC refuses a literal one outright.
     *
     * @param[in] _value     the value.
     * @param[in] _exponent  the power of two.
     * @return _value times 2 to the _exponent.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    constant_ldexp(
        Float _value,
        long  _exponent
    ) RE_STD_NOEXCEPT
    {
        const bool  negative  = internal::constant_signbit(_value);
        const Float magnitude = negative ? -_value : _value;
        const Float largest   = (numeric_limits<Float>::max)();
        const long  lowest    = numeric_limits<Float>::min_exponent;
        const long  highest   = numeric_limits<Float>::max_exponent;
        const long  digits    = numeric_limits<Float>::digits;
        const long  span      = highest - lowest + digits + 2;

        // a zero, an infinity or a NaN is its own multiple
        if ( (magnitude == static_cast<Float>(0)) ||
             (!(magnitude <= largest)) )
        {
            return _value;
        }

        int         exponent = 0;
        const Float fraction =
            internal::constant_frexp(magnitude, exponent) *
                static_cast<Float>(2);

        // past the span every result is an overflow or zero
        const long shift = (_exponent > span)
                               ? span
                               : ((_exponent < -span) ? -span : _exponent);
        const long target = shift + exponent;

        Float result = static_cast<Float>(0);

        if (target > highest)
        {
            result = largest / (magnitude - magnitude);
        }
        else if (target >= lowest)
        {
            result = fraction *
                         internal::constant_power_of_two<Float>(
                             static_cast<int>(target - 1));
        }
        else
        {
            // more than digits + 1 places below the least normal value the
            // result is zero, as it is at that distance
            const long below = ((lowest - target) > (digits + 1))
                                   ? (digits + 1)
                                   : (lowest - target);

            result = (fraction * (numeric_limits<Float>::min)()) *
                         internal::constant_power_of_two<Float>(
                             static_cast<int>(-below));
        }

        return negative ? -result : result;
    }

    /**
     * @brief Hands on a kernel's result, unless a C library function would have
     *        reported an error for it.
     *
     * @note    std makes no constant expression of a call that raises a
     *          floating-point exception but FE_INEXACT. A NaN from arguments
     *          that are none is a domain error, and an infinity from finite
     *          ones an overflow or a pole: each is computed here again in a way
     *          the compiler refuses in a constant expression.
     *
     * @param[in] _result  the kernel's result.
     * @param[in] _first   the first argument.
     * @param[in] _second  the second, or the first again.
     * @return _result, or the same NaN or infinity by an invalid operation.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    Float
    constant_result(
        Float _result,
        Float _first,
        Float _second
    ) RE_STD_NOEXCEPT
    {
        const Float zero    = static_cast<Float>(0);
        const Float largest = (numeric_limits<Float>::max)();

        if ( (_result != _result)  &&
             (_first == _first)    &&
             (_second == _second) )
        {
            return zero / (_first - _first);
        }

        // an infinity the arguments did not bring
        if ( (_result > largest) ||
             (_result < -largest) )
        {
            const bool finite = ( (_first <= largest)   &&
                                  (_first >= -largest)  &&
                                  (_second <= largest)  &&
                                  (_second >= -largest) );

            if (finite)
            {
                return ((_result > zero) ? largest : -largest) /
                           (_first - _first);
            }
        }

        return _result;
    }

}  // internal

}  // re_std


#endif  // RE_STD_CMATH_INTERNAL_HPP
