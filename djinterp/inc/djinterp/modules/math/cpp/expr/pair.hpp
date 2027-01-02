/*******************************************************************************
* djinterp [math]                                                       pair.hpp
*
* A pair of doubles as a number of the language: a working precision of some
* 100 bits, for what loses digits in a type, an infinite series above all.
*   expr_pair is dd.h's pair, a value held as high + low, 106 bits, as the
* folds' templates take a number: + - * / and the comparisons; a decimal
* numeral or a value read to the pair nearest it; and a pair rounded once to
* float, double or long double. Its functions are pair_function.hpp's.
*   WHAT IS EQUAL. A pair's last places are its computation's errors: 8^(1/3)
* is 2 less 10^-32, where a double's answer, rounded, is 2. So a pair is
* compared, and rounded to a whole number, as a double would be: two within
* 2^-84 of each other, relatively, are equal, and one that near a whole
* number is it.
*   PLATFORMS. A pair needs double evaluated in double. Where it is not, on a
* 32-bit x87, D_INTERNAL_MATH_EXPR_PAIRS is 0, expr_pair is a type and no
* more, and long double, which has 64 bits there, takes the pairs' place.
*   STEPS. Step 27 (4c), its third part, a series' accuracy, made this header.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp, whose series compute in it by default. A function
* of the caller's own may take part, where its entry in the function table
* gives an evaluate_pair (function_table.hpp).
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. What computes in
* pairs is summation_options.hpp's expr_working_precision.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++11, as the run-time
* language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/pair.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PAIR
    --------
    1.  The number
         1.  expr_pair
         2.  Its comparisons
         3.  Its arithmetic
    2.  Read and rounded
         1.  expr_pair_of_index
         2.  expr_pair_of_text
         3.  expr_pair_of_value
         4.  expr_pair_to
2.  WORKING TYPES
    -------------
    1.  What a method asks of one
         1.  expr_work<Work>
*/

#ifndef DJINTERP_MATH_EXPR_PAIR_HPP
#define DJINTERP_MATH_EXPR_PAIR_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cfloat>   // DBL_MAX
#include <cmath>    // std::fabs, std::ldexp
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <string>   // std::string
// djinterp
#include "../../c/core/float_order.h"   // d_math_next_up_f, _next_down_f
#include "../../c/core/math_common.h"   // D_MATH_DBL_EVAL_WIDE
#include "../../c/precision/dd.h"       // d_math_dd_add, d_math_dd_mul, ...
#include "../math_common.hpp"           // NS_MATH
#include "../value.hpp"                 // value
#include "./expr_common.hpp"            // expr_nan_of, expr_is_nan_of


// D_INTERNAL_MATH_EXPR_PAIRS
//   constant: 1 where double is evaluated in double, so that a pair holds,
// and this header's arithmetic is there; 0 where it is not.
#if D_MATH_DBL_EVAL_WIDE
    #define D_INTERNAL_MATH_EXPR_PAIRS 0
#else
    #define D_INTERNAL_MATH_EXPR_PAIRS 1
#endif  // D_MATH_DBL_EVAL_WIDE

NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE PAIR
//==============================================================================

// 1.1    The number
//------------------------------------------------------------------------------
// 1.1.1
// expr_pair
//   struct: a pair of doubles as a number: dd.h's, normalized; or a NaN or an
// infinity, its high part, its low part 0.
struct expr_pair
{
    dj_math_dd z;

    // 0.
    expr_pair()
        : z()
    {}

    // _x itself.
    explicit expr_pair(
        double _x
    )
        : z()
    {
        z.high = _x;
    }

    // dd.h's pair, as it is.
    explicit expr_pair(
        const dj_math_dd& _z
    )
        : z(_z)
    {}
};

NS_INTERNAL

    // expr_nan_of<expr_pair>, expr_is_nan_of, expr_pair_finite
    //   struct and functions: a NaN, and whether a pair is one, as the folds'
    // templates ask of a type (expr_common.hpp); and whether a double is
    // finite.
    template<>
    struct expr_nan_of<expr_pair>
    {
        static expr_pair
        make() D_NOEXCEPT
        {
            return expr_pair(std::numeric_limits<double>::quiet_NaN());
        }
    };

    template<>
    inline bool
    expr_is_nan_of<expr_pair>(
        expr_pair _x
    )
    {
        return (_x.z.high != _x.z.high);
    }

    inline bool
    expr_pair_finite(
        double _x
    ) D_NOEXCEPT
    {
        return (std::fabs(_x) <= DBL_MAX);
    }

    // expr_pair_of, expr_pair_of_long
    //   functions: the pair _high + _low, as it is; and a long double as a
    // pair, exactly where it has 106 bits or fewer, its double where that is
    // no finite number.
    inline expr_pair
    expr_pair_of(
        double _high,
        double _low
    ) D_NOEXCEPT
    {
        expr_pair answer(_high);

        answer.z.low = _low;

        return answer;
    }

    inline expr_pair
    expr_pair_of_long(
        long double _x
    ) D_NOEXCEPT
    {
        const double high = static_cast<double>(_x);

        return ( (expr_pair_finite(high))
                     ? expr_pair_of(high,
                                    static_cast<double>(
                                        _x - static_cast<long double>(high)))
                     : expr_pair(high) );
    }

    // expr_held_in_pair
    //   function: whether _pair, made of _x, has it: 78 bits of it or more,
    // all 106 from 1e-291 on, or as the 0, the infinity or the NaN that _x is.
    inline bool
    expr_held_in_pair(
        const expr_pair& _pair,
        long double      _x
    )
    {
        const double size = std::fabs(_pair.z.high);

        return ( (!(std::fabs(_x) > 0.0L))                        ||
                 (!(std::fabs(_x) <= (std::numeric_limits<
                                          long double>::max)()))  ||
                 ( (size >= 1.0e-300) &&
                   (size <= (std::numeric_limits<double>::max)()) ) );
    }

    // expr_pair_order
    //   function: _a against _b: -1 below it, 1 above it, 0 within 2^-84 of
    // it, relatively, as the banner says; 2 where either is a NaN.
    inline int
    expr_pair_order(
        const expr_pair& _a,
        const expr_pair& _b
    ) D_NOEXCEPT
    {
        const double high  = _a.z.high - _b.z.high;
        const double gap   = high + (_a.z.low - _b.z.low);
        const double least = std::fabs(_a.z.high) *
                             (1.0 / 19342813113834066795298816.0);

        // a NaN, or an infinity, whose difference may be one
        if ( (!expr_pair_finite(_a.z.high)) ||
             (!expr_pair_finite(_b.z.high)) )
        {
            return ( (_a.z.high < _b.z.high)    ? -1 :
                     (_a.z.high > _b.z.high)    ? 1  :
                     (_a.z.high == _b.z.high)   ? 0  : 2 );
        }

        return ( (std::fabs(gap) <= least) ? 0 :
                 (gap < 0.0)               ? -1 : 1 );
    }

NS_END  // internal

// 1.1.2
// Its comparisons
//   as the banner says, two near each other equal; a NaN equal to nothing.
inline bool
operator==(
    const expr_pair& _a,
    const expr_pair& _b
) D_NOEXCEPT
{
    return (internal::expr_pair_order(_a, _b) == 0);
}

inline bool
operator!=(
    const expr_pair& _a,
    const expr_pair& _b
) D_NOEXCEPT
{
    return (internal::expr_pair_order(_a, _b) != 0);
}

inline bool
operator<(
    const expr_pair& _a,
    const expr_pair& _b
) D_NOEXCEPT
{
    return (internal::expr_pair_order(_a, _b) == -1);
}

inline bool
operator<=(
    const expr_pair& _a,
    const expr_pair& _b
) D_NOEXCEPT
{
    return (internal::expr_pair_order(_a, _b) <= 0);
}

inline bool
operator>(
    const expr_pair& _a,
    const expr_pair& _b
) D_NOEXCEPT
{
    return (internal::expr_pair_order(_a, _b) == 1);
}

inline bool
operator>=(
    const expr_pair& _a,
    const expr_pair& _b
) D_NOEXCEPT
{
    const int order = internal::expr_pair_order(_a, _b);

    return ( (order == 0) || (order == 1) );
}

#if D_INTERNAL_MATH_EXPR_PAIRS
NS_INTERNAL

    // expr_pair_scaled
    //   function: _x 2^_n, the exponent of each part moved.
    inline expr_pair
    expr_pair_scaled(
        const expr_pair& _x,
        int              _n
    )
    {
        expr_pair answer(std::ldexp(_x.z.high, _n));

        // an answer past double's range: no low part
        if (expr_pair_finite(answer.z.high))
        {
            answer.z.low = std::ldexp(_x.z.low, _n);
        }

        return answer;
    }

NS_END  // internal

// 1.1.3
// Its arithmetic
//   +x, -x and + - * /, dd.h's. An answer that is no finite number, or 0, is
// double's own; a factor past 2^990 is scaled first, as dd.h's exact product
// asks.
inline expr_pair
operator+(
    const expr_pair& _x
)
{
    return _x;
}

inline expr_pair
operator-(
    const expr_pair& _x
)
{
    return expr_pair(d_math_dd_neg(_x.z));
}

inline expr_pair
operator+(
    const expr_pair& _a,
    const expr_pair& _b
)
{
    const double plain = _a.z.high + _b.z.high;

    if (!internal::expr_pair_finite(plain))
    {
        return expr_pair(plain);
    }

    return expr_pair(d_math_dd_add(_a.z, _b.z));
}

inline expr_pair
operator-(
    const expr_pair& _a,
    const expr_pair& _b
)
{
    return (_a + (-_b));
}

inline expr_pair
operator*(
    const expr_pair& _a,
    const expr_pair& _b
)
{
    const double plain = _a.z.high * _b.z.high;
    const double large = 1.0e298;

    if ( (!internal::expr_pair_finite(plain)) ||
         (plain == 0.0) )
    {
        return expr_pair(plain);
    }

    // a factor too large to split
    if ( (std::fabs(_a.z.high) > large) ||
         (std::fabs(_b.z.high) > large) )
    {
        const bool      first = (std::fabs(_a.z.high) > large);
        const expr_pair scaled =
            internal::expr_pair_scaled( (first) ? _a : _b, -64);

        return internal::expr_pair_scaled(
            scaled * ( (first) ? _b : _a ), 64);
    }

    return expr_pair(d_math_dd_mul(_a.z, _b.z));
}

inline expr_pair
operator/(
    const expr_pair& _a,
    const expr_pair& _b
)
{
    const double plain = _a.z.high / _b.z.high;
    const double large = 1.0e298;

    if ( (!internal::expr_pair_finite(plain))      ||
         (!internal::expr_pair_finite(_b.z.high))  ||
         (plain == 0.0) )
    {
        return expr_pair(plain);
    }

    // a divisor too large to split, or a quotient
    if (std::fabs(_b.z.high) > large)
    {
        return internal::expr_pair_scaled(
            _a / internal::expr_pair_scaled(_b, -64), -64);
    }

    if (std::fabs(plain) > large)
    {
        return internal::expr_pair_scaled(
            internal::expr_pair_scaled(_a, -64) / _b, 64);
    }

    return expr_pair(d_math_dd_div(_a.z, _b.z));
}

NS_INTERNAL

    // expr_pair_abs
    //   function: |_x|, 0 of either zero.
    inline expr_pair
    expr_pair_abs(
        const expr_pair& _x
    )
    {
        return ( (_x.z.high < 0.0)
                     ? -_x
                     : ( (_x.z.high == 0.0) ? expr_pair(0.0) : _x ) );
    }

NS_END  // internal

// 1.2    Read and rounded
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.2.1
    // expr_pair_of_index
    //   function: a whole number, exactly: its high and low 32 bits, each a
    // double's.
    inline expr_pair
    expr_pair_of_index(
        dj_math_imax _n
    )
    {
        const dj_math_imax part = static_cast<dj_math_imax>(1) << 32;
        const dj_math_imax low  = _n % part;

        return expr_pair(d_math_dd_two_sum(static_cast<double>(_n - low),
                                           static_cast<double>(low)));
    }

    // 1.2.2
    // expr_pair_of_text
    //   function: the decimal number _text as a pair, within 2^-98 of it,
    // relatively, written to _x: its first 40 digits, times a power of ten;
    // false where it is no plain decimal number, or that power is past 280.
    inline bool
    expr_pair_of_text(
        expr_pair&         _x,
        const std::string& _text
    )
    {
        const expr_pair ten(10.0);
        expr_pair       digits(0.0);
        int             count    = 0;
        int             scale    = 0;
        bool            point    = false;
        std::size_t     i        = 0;

        // the digits, a point among them
        for (; i < _text.size(); ++i)
        {
            const char c = _text[i];

            if ( (c == '.') && (!point) )
            {
                point = true;

                continue;
            }

            if ( (c < '0') || (c > '9') )
            {
                break;
            }

            // past 40 digits: their places alone
            if (count < 40)
            {
                digits = digits * ten +
                         expr_pair(static_cast<double>(c - '0'));
                count += ( ( (count > 0) || (c != '0') ) ? 1 : 0 );
                scale -= ( (point) ? 1 : 0 );
            }
            else
            {
                scale += ( (point) ? 0 : 1 );
            }
        }

        // an exponent
        if ( (i < _text.size()) &&
             ( (_text[i] == 'e') || (_text[i] == 'E') ) )
        {
            const bool below = ( (i + 1 < _text.size()) &&
                                 (_text[i + 1] == '-') );
            int        power = 0;

            i += ( ( (below) || ( (i + 1 < _text.size()) &&
                                  (_text[i + 1] == '+') ) ) ? 2 : 1 );

            for (; ( (i < _text.size())  &&
                     (_text[i] >= '0')   &&
                     (_text[i] <= '9') ); ++i)
            {
                power = ( (power > 100000) ? power
                                           : power * 10 + (_text[i] - '0') );
            }

            scale += ( (below) ? -power : power );
        }

        // something else in it: no decimal number
        if ( (i != _text.size()) || (_text.empty()) )
        {
            return false;
        }

        // a power of ten that is no double's: no answer here
        if ( (scale > 280) || (scale < -280) )
        {
            return false;
        }

        expr_pair factor(1.0);
        expr_pair square = ten;

        // 10^|scale|, by squaring
        for (int n = ( (scale < 0) ? -scale : scale ); n > 0; n /= 2)
        {
            factor = ( (n % 2 != 0) ? factor * square : factor );
            square = square * square;
        }

        _x = ( (scale < 0) ? digits / factor
                           : digits * factor );

        return true;
    }

    // 1.2.3
    // expr_pair_of_value
    //   function: a value as a pair: an exact number's, of a numerator and a
    // denominator of dj_math_imax, their quotient; any other number's, its
    // nearest long double as two doubles, a wide integer's rounded so; a
    // boolean's 1 or 0; and a NaN for what is no real number.
    inline expr_pair
    expr_pair_of_value(
        const value& _value
    )
    {
        dj_rational exact = { 0, 1 };
        long double real  = 0.0L;
        bool        truth = false;

        if ( (_value.is_exact()) &&
             (_value.to(exact)) )
        {
            return (expr_pair_of_index(exact.num) /
                    expr_pair_of_index(exact.den));
        }

        if (_value.to(real))
        {
            return expr_pair_of_long(real);
        }

        if (_value.to(truth))
        {
            return expr_pair( (truth) ? 1.0 : 0.0 );
        }

        return expr_nan_of<expr_pair>::make();
    }

    // 1.2.4
    // expr_pair_to
    //   function: a pair rounded to Type: once to double or long double, as
    // high + low is taken there, a zero with its sign; to float, once too, a
    // high part halfway between two floats moved to the side of the low part
    // first.
    template<typename Type>
    Type
    expr_pair_to(
        const expr_pair& _x
    )
    {
        return ( (_x.z.low == 0.0)
                     ? static_cast<Type>(_x.z.high)
                     : static_cast<Type>(_x.z.high) +
                           static_cast<Type>(_x.z.low) );
    }

    template<>
    inline float
    expr_pair_to<float>(
        const expr_pair& _x
    )
    {
        const double high    = _x.z.high;
        const float  nearest = static_cast<float>(high);
        const double gap     = high - static_cast<double>(nearest);

        // none, or no number, or a high part that is a float
        if ( (!expr_pair_finite(gap))  ||
             (gap == 0.0)              ||
             (_x.z.low == 0.0) )
        {
            return nearest;
        }

        const float next = ( (gap > 0.0) ? d_math_next_up_f(nearest)
                                         : d_math_next_down_f(nearest) );

        // halfway between two, on the other one's side
        if ( (std::fabs(static_cast<double>(next) - high) ==
              std::fabs(gap))                                 &&
             ( (_x.z.low > 0.0) == (gap > 0.0) ) )
        {
            return next;
        }

        return nearest;
    }
NS_END  // internal
#endif  // D_INTERNAL_MATH_EXPR_PAIRS


//==============================================================================
// 2.  WORKING TYPES
//==============================================================================

// 2.1    What a method asks of one
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // expr_work<Work>
    //   struct: what the methods of sums and series ask of the type they work
    // in, a floating-point type or expr_pair: an index, or a long double, as
    // its number; a number's magnitude, a long double, which bounds need no
    // more than; whether it is finite; it times a power of 2; its nearest
    // Type; the rounding of one operation, and a term's error, each relative;
    // the most bits a whole number has in it; and the exponent its numbers are
    // below.
    template<typename Work>
    struct expr_work
    {
        static const int digits   = std::numeric_limits<Work>::digits;
        static const int exponent = std::numeric_limits<Work>::max_exponent;

        static Work
        of_index(
            dj_math_imax _k
        )
        {
            return static_cast<Work>(_k);
        }

        static Work
        of_long(
            long double _x
        )
        {
            return static_cast<Work>(_x);
        }

        static long double
        size(
            const Work& _x
        )
        {
            return std::fabs(static_cast<long double>(_x));
        }

        static bool
        finite(
            const Work& _x
        )
        {
            return (std::fabs(_x) <= (std::numeric_limits<Work>::max)());
        }

        static Work
        scaled(
            const Work& _x,
            int         _n
        )
        {
            return std::ldexp(_x, _n);
        }

        template<typename Type>
        static Type
        to(
            const Work& _x
        )
        {
            return static_cast<Type>(_x);
        }

        static long double
        rounding()
        {
            return static_cast<long double>(
                std::numeric_limits<Work>::epsilon());
        }

        static long double
        noise()
        {
            return rounding();
        }
    };

#if D_INTERNAL_MATH_EXPR_PAIRS
    template<>
    struct expr_work<expr_pair>
    {
        static const int digits   = 106;
        static const int exponent = std::numeric_limits<double>::max_exponent;

        static expr_pair
        of_index(
            dj_math_imax _k
        )
        {
            return expr_pair_of_index(_k);
        }

        static expr_pair
        of_long(
            long double _x
        )
        {
            return expr_pair_of_long(_x);
        }

        static long double
        size(
            const expr_pair& _x
        )
        {
            return static_cast<long double>(std::fabs(_x.z.high));
        }

        static bool
        finite(
            const expr_pair& _x
        )
        {
            return expr_pair_finite(_x.z.high);
        }

        static expr_pair
        scaled(
            const expr_pair& _x,
            int              _n
        )
        {
            return expr_pair_scaled(_x, _n);
        }

        template<typename Type>
        static Type
        to(
            const expr_pair& _x
        )
        {
            return expr_pair_to<Type>(_x);
        }

        // 2^-104, and pair_function.hpp's 2^-94
        static long double
        rounding()
        {
            return std::ldexp(1.0L, -104);
        }

        static long double
        noise()
        {
            return std::ldexp(1.0L, -94);
        }
    };
#endif  // D_INTERNAL_MATH_EXPR_PAIRS

NS_END  // internal

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_PAIR_HPP
