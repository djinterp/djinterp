/*******************************************************************************
* djinterp [math]                                              pair_function.hpp
*
* The language's functions in pairs of doubles (pair.hpp): what an infinite
* series' terms are computed with, some 45 bits past double's.
*   THE REAL FUNCTIONS. Exponentials and logarithms are the double family's
* second phases, within 2^-100 of the value (exponential_dbl.h); sine and
* cosine its table's sines and a series; the inverses one step of Newton's
* from double's answer, which doubles its digits; powers products, roots, or
* exp(y log x); and the rest by those. Each is within 2^-94 of the exact value
* of its pair, relatively, as measured on 1,500 arguments of each, but beside
* a zero of its own other than 0, and but an answer below 2^-960, whose low
* part double cannot hold; and is an infinity or a NaN where double's is.
*   ANGLES. Sine and cosine reduce an angle by pi/2 in three parts, 161
* bits, for one to 2^40; past it they are double's.
*   WHOLE NUMBERS. floor, ceil, round, trunc and what is made of them take a
* pair within 2^-84 of a whole number as that number, as pair.hpp says.
*   WHAT HAS NO PAIR is a number that is no real one, as in any real type, a
* NaN; and a function of the caller's own that gives no evaluate_pair, whose
* term is computed in a floating-point type.
*   STEPS. Step 27 (4c), its third part, a series' accuracy, made this header.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp, whose series compute in it by default.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it is the language's own source's alone, and empty for a program.
* It compiles from C++11, as the run-time language does, and is empty below it,
* and where double is not evaluated in double.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/pair_function.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE FUNCTIONS
    -------------
    1.  Whole numbers
         1.  expr_pair_zero_as
             expr_pair_whole
         2.  expr_pair_rest
         3.  expr_pair_factorial
    2.  Exponentials and logarithms
         1.  expr_pair_exp
             expr_pair_expm1
         2.  expr_pair_log
             expr_pair_log1p
             expr_pair_log_of
    3.  Powers and roots
         1.  expr_pair_sqrt
             expr_pair_cbrt
             expr_pair_hypot
         2.  expr_pair_pow
    4.  Circular functions
         1.  expr_pair_sin_cos
         2.  expr_pair_atan2
             expr_pair_asin_acos
    5.  Hyperbolic functions
         1.  expr_pair_sinh
             expr_pair_cosh
             expr_pair_tanh
         2.  expr_pair_asinh
             expr_pair_acosh
             expr_pair_atanh
2.  THE LANGUAGE'S OWN
    ------------------
    1.  In arithmetic.hpp's names
         1.  expr_value_in
             expr_pow_in
             expr_mod_in
             expr_factorial_in
    2.  As evaluators
         1.  expr_pair_fn
         2.  expr_pair_extreme
*/

#ifndef DJINTERP_MATH_EXPR_PAIR_FUNCTION_HPP
#define DJINTERP_MATH_EXPR_PAIR_FUNCTION_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <cfloat>   // DBL_MIN
#include <cmath>    // std::fabs, std::floor, std::ldexp, std::frexp,
                    // std::copysign
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
// djinterp
#include "../../c/precision/dd.h"                   // d_math_dd_add_d, ...
#include "../../c/real/exponential/exponential.h"   // the second phases
#include "../../c/real/trigonometric/circular.h"    // the sines' table
#include "../math_common.hpp"                       // NS_MATH
#include "../value.hpp"                             // value
#include "./arithmetic.hpp"                         // expr_fn, expr_pow_in
#include "./expr_common.hpp"                        // expr_context
#include "./pair.hpp"                               // expr_pair

#if D_INTERNAL_MATH_EXPR_PAIRS


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE FUNCTIONS
//==============================================================================

// 1.1    Whole numbers
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.1.1
    // expr_pair_zero_as
    //   function: _x, but where it is 0 the one of _like's sign, as C's
    // roundings and remainders give it.
    inline expr_pair
    expr_pair_zero_as(
        const expr_pair& _x,
        double           _like
    )
    {
        return ( (_x.z.high == 0.0)
                     ? expr_pair(std::copysign(0.0, _like))
                     : _x );
    }

    // expr_pair_whole
    //   function: _x rounded to a whole number by _how: the whole number near
    // it where there is one, and otherwise the one below it, or above. Each
    // part of a pair past 2^52 is whole of itself or is rounded.
    inline expr_pair
    expr_pair_whole(
        const expr_pair& _x,
        expr_rounding    _how
    )
    {
        // no finite number: itself
        if (!expr_pair_finite(_x.z.high))
        {
            return _x;
        }

        const double    high  = std::floor(_x.z.high);
        const expr_pair below = expr_pair_zero_as(
            expr_pair(d_math_dd_fast_two_sum(
                high,
                ( (high == _x.z.high) ? std::floor(_x.z.low) : 0.0 ))),
            _x.z.high);
        const expr_pair above = expr_pair_zero_as(below + expr_pair(1.0),
                                                  _x.z.high);
        const expr_pair half  = below + expr_pair(0.5);
        const bool      minus = (_x.z.high < 0.0);

        // a whole number, or near one
        if (_x == below)
        {
            return below;
        }

        if (_x == above)
        {
            return above;
        }

        // by the rounding
        switch (_how)
        {
            case expr_rounding::floor:
                return below;

            case expr_rounding::ceil:
                return above;

            case expr_rounding::trunc:
                return ( (minus) ? above : below );

            case expr_rounding::away:
                return ( ( (minus) ? (_x > half) : (_x >= half) ) ? above
                                                                  : below );

            case expr_rounding::even:
            default:
                break;
        }

        // to the nearest, a half to the even one
        if (_x == half)
        {
            const expr_pair two = below * expr_pair(0.5);

            return ( (expr_pair_whole(two, expr_rounding::floor) == two)
                         ? below
                         : above );
        }

        return ( (_x > half) ? above : below );
    }

    // 1.1.2
    // expr_pair_rest
    //   function: _a less _b times their quotient rounded by _how, as fmod,
    // remainder and mod are: double's own where neither has a low part and
    // the rounding is C's, or by _b an infinity or 0; a NaN where the quotient
    // has no whole number. A floored one of 0 has _b's sign, any other _a's.
    inline expr_pair
    expr_pair_rest(
        const expr_pair& _a,
        const expr_pair& _b,
        expr_rounding    _how
    )
    {
        const bool plain = ( (_a.z.low == 0.0) &&
                             (_b.z.low == 0.0) );

        // two doubles, or by none or an infinity: exactly
        if ( ( (plain) && (_how != expr_rounding::even) )  ||
             (!expr_pair_finite(_b.z.high))                ||
             (_b.z.high == 0.0) )
        {
            const double rest = d_math_fmod(_a.z.high, _b.z.high);

            if (_how != expr_rounding::floor)
            {
                return expr_pair(rest);
            }

            return ( ( (rest != 0.0) &&
                       ( (rest < 0.0) != (_b.z.high < 0.0) ) )
                         ? expr_pair(rest) + _b
                         : expr_pair_zero_as(expr_pair(rest), _b.z.high) );
        }

        const expr_pair quotient = _a / _b;

        // past a pair's whole numbers
        if (!(std::fabs(quotient.z.high) < 1.0e24))
        {
            return expr_nan_of<expr_pair>::make();
        }

        const expr_pair rest = _a - (_b * expr_pair_whole(quotient, _how));

        return expr_pair_zero_as(rest, (_how == expr_rounding::floor)
                                           ? _b.z.high
                                           : _a.z.high);
    }

    // 1.1.3
    // expr_pair_factorial
    //   function: _n!, for a whole _n not negative, by its factors; a NaN
    // otherwise.
    inline expr_pair
    expr_pair_factorial(
        const expr_pair& _n
    )
    {
        expr_pair product(1.0);

        if ( (!(_n >= expr_pair(0.0))) ||
             (expr_pair_whole(_n, expr_rounding::trunc) != _n) )
        {
            return expr_nan_of<expr_pair>::make();
        }

        const double last = ( (_n.z.high > 171.0)
                                  ? 171.0
                                  : std::floor(_n.z.high + 0.5) );

        // each factor in turn: 171! is past double's range
        for (double factor = 2.0; factor <= last; factor += 1.0)
        {
            product = product * expr_pair(factor);
        }

        return product;
    }

NS_END  // internal

// 1.2    Exponentials and logarithms
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.2.1
    // expr_pair_exp, expr_pair_expm1
    //   functions: e^x, the second phase's e^xh times e^xl, whose exponent is
    // below 2^-43; and e^x - 1, near 0 by its own polynomial, elsewhere the
    // difference, which loses 8 bits at most.
    inline expr_pair
    expr_pair_exp(
        const expr_pair& _x
    )
    {
        // past double's range, or no number
        if (!(std::fabs(_x.z.high) < 708.0))
        {
            return expr_pair(d_math_exp(_x.z.high));
        }

        const double low = _x.z.low;
        const dj_internal_math_exp_arg_dbl a =
            d_internal_math_exp_arg_of_dbl(_x.z.high);
        const dj_math_dd y = d_internal_math_exp_pair2_dbl(a);
        const dj_math_dd f = d_math_dd_two_sum(
            1.0, low + (low * low * 0.5));

        return expr_pair_scaled(expr_pair(d_math_dd_mul(y, f)), a.e);
    }

    inline expr_pair
    expr_pair_expm1(
        const expr_pair& _x
    )
    {
        // near 0: e^xh - 1, and xl e^xh
        if (std::fabs(_x.z.high) < 0.0027)
        {
            const dj_internal_math_exp_arg_dbl a =
                d_internal_math_exp_arg_of_dbl(_x.z.high);
            const dj_math_dd e = d_internal_math_exp_er2_dbl(a);

            return ( (_x.z.high == 0.0)
                         ? _x
                         : expr_pair(d_math_dd_add_d(
                               e, _x.z.low + (_x.z.low * e.high))) );
        }

        return (expr_pair_exp(_x) - expr_pair(1.0));
    }

    // 1.2.2
    // expr_pair_log, expr_pair_log1p, expr_pair_log_of
    //   functions: log(x), the second phase's log(xh) and log(1 + xl/xh);
    // log(1 + x), by Newton's step from double's answer near 0; and a
    // logarithm to the base 2 or 10, exact of an exact power of it.
    inline expr_pair
    expr_pair_log(
        const expr_pair& _x
    )
    {
        // no positive finite number
        if ( (!(_x.z.high > 0.0)) ||
             (!expr_pair_finite(_x.z.high)) )
        {
            return expr_pair(d_math_log(_x.z.high));
        }

        // a small number, lifted to where its parts are normal
        const int       lift = ( (_x.z.high < 1.0e-250) ? 256 : 0 );
        const expr_pair x    = ( (lift != 0) ? expr_pair_scaled(_x, lift)
                                             : _x );
        const expr_pair main(d_internal_math_ln_pair2_dbl(
            d_internal_math_ln_arg_of_dbl(x.z.high, -lift)));

        if (x.z.low == 0.0)
        {
            return main;
        }

        const expr_pair q = expr_pair(x.z.low) / expr_pair(x.z.high);

        return (main + (q - expr_pair(0.5 * q.z.high * q.z.high)));
    }

    inline expr_pair
    expr_pair_log1p(
        const expr_pair& _x
    )
    {
        const expr_pair sum = expr_pair(1.0) + _x;

        // away from 0, or no logarithm: that of the sum
        if ( (!(std::fabs(_x.z.high) < 0.25)) ||
             (_x.z.high == 0.0) )
        {
            return ( (_x.z.high == 0.0) ? _x
                                        : expr_pair_log(sum) );
        }

        const expr_pair guess(d_math_log1p(_x.z.high));

        return (guess - ((expr_pair_expm1(guess) - _x) / sum));
    }

    // expr_pair_log_of
    //   _base 2 or 10, and _log its natural logarithm.
    inline expr_pair
    expr_pair_log_of(
        const expr_pair& _x,
        double           _base,
        const expr_pair& _log
    )
    {
        const expr_pair answer = expr_pair_log(_x) / _log;
        const double    whole  = std::floor(answer.z.high + 0.5);
        expr_pair       power(1.0);

        // no number near a whole one that _base's power is exact at
        if (!(std::fabs(answer.z.high - whole) < 1.0e-15))
        {
            return answer;
        }

        // the power, whose reciprocal _x is where whole is negative
        for (double i = 0.0; i < std::fabs(whole); i += 1.0)
        {
            power = power * expr_pair(_base);
        }

        return ( ( ( (whole < 0.0) ? expr_pair(1.0) / power
                                   : power ) == _x )
                     ? expr_pair(whole)
                     : answer );
    }

NS_END  // internal

// 1.3    Powers and roots
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.3.1
    // expr_pair_sqrt, expr_pair_cbrt, expr_pair_hypot
    //   functions: dd.h's square root, of a number scaled by an even power of
    // 2 where its square's rest would be lost; the cube root, by Newton's step
    // from double's; and sqrt(x^2 + y^2), scaled by the greater's exponent.
    inline expr_pair
    expr_pair_sqrt(
        const expr_pair& _x
    )
    {
        // no positive finite number
        if ( (!(_x.z.high > 0.0)) ||
             (!expr_pair_finite(_x.z.high)) )
        {
            return expr_pair(d_math_sqrt(_x.z.high));
        }

        const int lift = ( (_x.z.high < 1.0e-200) ? 400  :
                           (_x.z.high > 1.0e200)  ? -400 : 0 );

        return expr_pair_scaled(
            expr_pair(d_math_dd_sqrt(expr_pair_scaled(_x, lift).z)),
            -lift / 2);
    }

    inline expr_pair
    expr_pair_cbrt(
        const expr_pair& _x
    )
    {
        // no finite number, or 0
        if ( (!expr_pair_finite(_x.z.high)) ||
             (_x.z.high == 0.0) )
        {
            return expr_pair(d_math_cbrt(_x.z.high));
        }

        const double    size   = std::fabs(_x.z.high);
        const int       lift   = ( (size < 1.0e-200) ? 600  :
                                   (size > 1.0e200)  ? -600 : 0 );
        const expr_pair x      = expr_pair_scaled(_x, lift);
        const expr_pair guess(d_math_cbrt(x.z.high));
        const expr_pair square = guess * guess;

        return expr_pair_scaled(
            guess - (((square * guess) - x) / (expr_pair(3.0) * square)),
            -lift / 3);
    }

    inline expr_pair
    expr_pair_hypot(
        const expr_pair& _x,
        const expr_pair& _y
    )
    {
        const double greater = ( (std::fabs(_x.z.high) > std::fabs(_y.z.high))
                                     ? std::fabs(_x.z.high)
                                     : std::fabs(_y.z.high) );
        int          e       = 0;

        // one of no finite value, or both 0
        if ( (!expr_pair_finite(_x.z.high))  ||
             (!expr_pair_finite(_y.z.high))  ||
             (greater == 0.0) )
        {
            return expr_pair(d_math_hypot(_x.z.high, _y.z.high));
        }

        static_cast<void>(std::frexp(greater, &e));

        const expr_pair x = expr_pair_scaled(_x, -e);
        const expr_pair y = expr_pair_scaled(_y, -e);

        return expr_pair_scaled(expr_pair_sqrt((x * x) + (y * y)), e);
    }

    // 1.3.2
    // expr_pair_pow_whole, expr_pair_pow
    //   functions: x^n for |n| <= 64, by its products; and x^y: by an
    // exponent, of 2; by products and a square root, for y a multiple of 1/2
    // to 64; double's own where that is 0, no finite number or no number; and
    // otherwise e^(y log|x|), with x's sign for an odd y.
    inline expr_pair
    expr_pair_pow_whole(
        const expr_pair& _x,
        int              _n
    )
    {
        expr_pair power(1.0);
        expr_pair square = _x;

        // a factor for each bit of the exponent
        for (int left = ( (_n < 0) ? -_n : _n ); left > 0; left /= 2)
        {
            if ((left % 2) != 0)
            {
                power = power * square;
            }

            if (left > 1)
            {
                square = square * square;
            }
        }

        return ( (_n < 0) ? expr_pair(1.0) / power
                          : power );
    }

    inline expr_pair
    expr_pair_pow(
        const expr_pair& _x,
        const expr_pair& _y
    )
    {
        const double plain = d_math_pow(_x.z.high, _y.z.high);
        const double size  = std::fabs(_y.z.high);
        const bool   whole = ( (_y.z.low == 0.0) &&
                               (std::floor(_y.z.high) == _y.z.high) );

        // 0, an infinity or a NaN, as double has it; or the exponent 0
        if ( (!expr_pair_finite(plain))  ||
             (plain == 0.0)              ||
             (_y.z.high == 0.0) )
        {
            return expr_pair(plain);
        }

        // a whole power of 2, exactly
        if ( (whole)             &&
             (_x.z.high == 2.0)  &&
             (_x.z.low == 0.0) )
        {
            return expr_pair(std::ldexp(1.0, static_cast<int>(_y.z.high)));
        }

        if ( (whole) &&
             (size <= 64.0) )
        {
            const expr_pair power =
                expr_pair_pow_whole(_x, static_cast<int>(_y.z.high));

            // but a product past the range on the way to a finite one
            if ( (expr_pair_finite(power.z.high)) &&
                 (power.z.high != 0.0) )
            {
                return power;
            }
        }

        // a half more than a whole power
        if ( (_y.z.low == 0.0)  &&
             (size <= 32.0)     &&
             (std::floor(2.0 * _y.z.high) == 2.0 * _y.z.high) )
        {
            return expr_pair_pow_whole(expr_pair_sqrt(_x),
                                       static_cast<int>(2.0 * _y.z.high));
        }

        const expr_pair power =
            expr_pair_exp(_y * expr_pair_log(expr_pair_abs(_x)));

        // of a negative number, a whole power, whose sign double has
        return ( (plain < 0.0) ? -power
                               : power );
    }

NS_END  // internal

// 1.4    Circular functions
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.4.1
    // expr_pair_sin_cos
    //   function: sin(x) and cos(x), written to _sine and _cosine: x less n
    // pi/2, r, |r| below 0.79; i/256 the angle nearest |r| of the table's,
    // whose sine and cosine are pairs; and those of the rest, below 2^-8.9,
    // by their series. Past 2^40, to double's precision alone.
    inline void
    expr_pair_sin_cos(
        const expr_pair& _x,
        expr_pair&       _sine,
        expr_pair&       _cosine
    )
    {
        // past the reduction's: double's of each part, or no angle
        if (!(std::fabs(_x.z.high) <= 1099511627776.0))
        {
            const double s = d_math_sin(_x.z.high);
            const double c = d_math_cos(_x.z.high);
            const double t = d_math_sin(_x.z.low);
            const double u = d_math_cos(_x.z.low);

            _sine   = expr_pair((s * u) + (c * t));
            _cosine = expr_pair((c * u) - (s * t));

            return;
        }

        const double    n    = std::floor(
            (_x.z.high * 0.6366197723675814) + 0.5);
        const expr_pair r    =
            ( (_x - expr_pair(d_math_dd_two_product(n, 1.5707963267948966))) -
              expr_pair(d_math_dd_two_product(n, 6.123233995736766e-17)) ) -
            expr_pair(n * -1.4973849048591698e-33);
        const bool      back = (r.z.high < 0.0);
        const expr_pair size = ( (back) ? -r : r );
        int             i    = static_cast<int>((size.z.high * 256.0) + 0.5);

        // the table's last angle, 201/256
        i = ( (i > 201) ? 201 : i );

        const expr_pair d      = size - expr_pair(i * 0.00390625);
        const expr_pair square = d * d;
        const double    s      = square.z.high;
        // sin(d) - d and cos(d) - 1, their first terms in pairs
        const expr_pair sixth  = expr_pair_of(-0.16666666666666666,
                                              -9.25185853854297e-18);
        const expr_pair sine   = d + ((d * square) *
            (sixth + expr_pair(s * (0.008333333333333333 -
                                    (s * (0.0001984126984126984 -
                                          (s * 2.7557319223985893e-06)))))));
        const expr_pair fourth = expr_pair_of(0.041666666666666664,
                                              2.3129646346357427e-18);
        const expr_pair less   = square *
            (expr_pair(-0.5) +
             (square * (fourth -
                        expr_pair(s * (0.001388888888888889 -
                                       (s * 2.48015873015873e-05))))));
        const expr_pair ts     = expr_pair_of(
            d_internal_math_sincos_t_dbl(4 * i),
            d_internal_math_sincos_t_dbl((4 * i) + 1));
        const expr_pair tc     = expr_pair_of(
            d_internal_math_sincos_t_dbl((4 * i) + 2),
            d_internal_math_sincos_t_dbl((4 * i) + 3));
        const expr_pair up     = ts + ((ts * less) + (tc * sine));
        const expr_pair side   = ( (back) ? -up : up );
        const expr_pair along  = tc + ((tc * less) - (ts * sine));
        const int       turn   = static_cast<int>(
            n - (4.0 * std::floor(n * 0.25)));

        // by the quarter turn
        _sine   = ( (turn == 0)  ? side  :
                    (turn == 1)  ? along :
                    (turn == 2)  ? -side : -along );
        _cosine = ( (turn == 0)  ? along :
                    (turn == 1)  ? -side :
                    (turn == 2)  ? -along : side );

        return;
    }

    // 1.4.2
    // expr_pair_atan2, expr_pair_asin_acos
    //   functions: the angle of (x, y), double's answer t less the angle
    // between it and (x, y), (y cos t - x sin t) / (x cos t + y sin t); and
    // asin(x), or acos(x), the angle of x and sqrt(1 - x^2).
    inline expr_pair
    expr_pair_atan2(
        const expr_pair& _y,
        const expr_pair& _x
    )
    {
        const double    plain   = d_math_atan2(_y.z.high, _x.z.high);
        const double    greater = std::fabs(_x.z.high) + std::fabs(_y.z.high);
        const expr_pair guess(plain);
        expr_pair       sine;
        expr_pair       cosine;
        int             e       = 0;

        // no angle of two finite parts, or of none
        if ( (!expr_pair_finite(greater))  ||
             (greater == 0.0)              ||
             (plain != plain) )
        {
            return guess;
        }

        static_cast<void>(std::frexp(greater, &e));
        expr_pair_sin_cos(guess, sine, cosine);

        const expr_pair x = expr_pair_scaled(_x, -e);
        const expr_pair y = expr_pair_scaled(_y, -e);

        return (guess + ( ((y * cosine) - (x * sine)) /
                          ((x * cosine) + (y * sine)) ));
    }

    inline expr_pair
    expr_pair_asin_acos(
        const expr_pair& _x,
        bool             _sine
    )
    {
        const expr_pair one(1.0);
        const expr_pair size  = expr_pair_abs(_x);
        const expr_pair other = ( (size == one)
                                      ? expr_pair(0.0)
                                      : expr_pair_sqrt(
                                            (one - _x) * (one + _x)) );

        // past 1, or no number
        if (!(size <= one))
        {
            return expr_nan_of<expr_pair>::make();
        }

        return ( (_sine) ? expr_pair_atan2(_x, other)
                         : expr_pair_atan2(other, _x) );
    }

NS_END  // internal

// 1.5    Hyperbolic functions
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.5.1
    // expr_pair_sinh, expr_pair_cosh, expr_pair_tanh
    //   functions: by e = e^|x| - 1, (e + e / (1 + e)) / 2; (e^x + e^-x) / 2;
    // and e / (e + 2), e = e^(2|x|) - 1; past 40, where e^-x is below a
    // pair's last place, sinh and cosh e^|x| / 2, by e^(|x|/2)'s square, and
    // tanh 1.
    inline expr_pair
    expr_pair_half_exp(
        const expr_pair& _size
    )
    {
        const expr_pair root = expr_pair_exp(_size * expr_pair(0.5));

        return ((root * expr_pair(0.5)) * root);
    }

    inline expr_pair
    expr_pair_sinh(
        const expr_pair& _x
    )
    {
        const expr_pair size = expr_pair_abs(_x);
        const expr_pair e    = expr_pair_expm1(
            ( (size.z.high > 40.0) ? expr_pair(0.0) : size ));
        const expr_pair up   = ( (size.z.high > 40.0)
                                     ? expr_pair_half_exp(size)
                                     : (e + (e / (e + expr_pair(1.0)))) *
                                           expr_pair(0.5) );

        return ( (_x.z.high < 0.0) ? -up
                                   : up );
    }

    inline expr_pair
    expr_pair_cosh(
        const expr_pair& _x
    )
    {
        const expr_pair size = expr_pair_abs(_x);

        if (size.z.high > 40.0)
        {
            return expr_pair_half_exp(size);
        }

        const expr_pair e = expr_pair_exp(size);

        return ((e + (expr_pair(1.0) / e)) * expr_pair(0.5));
    }

    inline expr_pair
    expr_pair_tanh(
        const expr_pair& _x
    )
    {
        const expr_pair size = expr_pair_abs(_x);

        if (size.z.high > 40.0)
        {
            return expr_pair( (_x.z.high < 0.0) ? -1.0 : 1.0 );
        }

        const expr_pair e  = expr_pair_expm1(size + size);
        const expr_pair up = e / (e + expr_pair(2.0));

        return ( (_x.z.high < 0.0) ? -up
                                   : up );
    }

    // 1.5.2
    // expr_pair_asinh, expr_pair_acosh, expr_pair_atanh
    //   functions: log1p(|x| + x^2 / (1 + sqrt(1 + x^2))), with x's sign;
    // log1p(t + sqrt(t (2 + t))), t = x - 1; and log1p(2|x| / (1 - |x|)) / 2,
    // with x's sign; the first two log(2|x|) past 2^60.
    inline expr_pair
    expr_pair_asinh(
        const expr_pair& _x
    )
    {
        const expr_pair one(1.0);
        const expr_pair size = expr_pair_abs(_x);
        expr_pair       up;

        // no finite number, or 0
        if ( (!expr_pair_finite(_x.z.high)) ||
             (_x.z.high == 0.0) )
        {
            return _x;
        }

        if (size.z.high > 1152921504606846976.0)
        {
            up = expr_pair_log(expr_pair_scaled(size, -4)) +
                 (expr_pair(5.0) * expr_pair_of(0.6931471805599453,
                                                2.3190468138462996e-17));
        }
        else
        {
            const expr_pair square = size * size;

            up = expr_pair_log1p(
                size + (square / (one + expr_pair_sqrt(one + square))));
        }

        return ( (_x.z.high < 0.0) ? -up
                                   : up );
    }

    inline expr_pair
    expr_pair_acosh(
        const expr_pair& _x
    )
    {
        const expr_pair one(1.0);
        const expr_pair t = _x - one;

        // 1, or below it, or no finite number
        if ( (!(t.z.high > 0.0)) ||
             (!expr_pair_finite(_x.z.high)) )
        {
            return ( (_x == one) ? expr_pair(0.0)
                                 : expr_pair(d_math_acosh(_x.z.high)) );
        }

        if (_x.z.high > 1152921504606846976.0)
        {
            return expr_pair_asinh(_x);
        }

        return expr_pair_log1p(
            t + expr_pair_sqrt(t * (expr_pair(2.0) + t)));
    }

    inline expr_pair
    expr_pair_atanh(
        const expr_pair& _x
    )
    {
        const expr_pair one(1.0);
        const expr_pair size = expr_pair_abs(_x);

        // 1 or past it, 0, or no number
        if ( (!(size < one)) ||
             (_x.z.high == 0.0) )
        {
            return expr_pair(d_math_atanh(_x.z.high));
        }

        return (expr_pair_log1p((size + size) / (one - size)) *
                expr_pair( (_x.z.high < 0.0) ? -0.5 : 0.5 ));
    }

NS_END  // internal


//==============================================================================
// 2.  THE LANGUAGE'S OWN
//==============================================================================

// 2.1    In arithmetic.hpp's names
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // expr_value_in, expr_pow_in, expr_mod_in, expr_factorial_in
    //   functions: what the folds compute of any type, of a pair: a value's,
    // x ^ y, the floored remainder, and n!.
    template<>
    inline expr_pair
    expr_value_in<expr_pair>(
        const value& _value
    )
    {
        return expr_pair_of_value(_value);
    }

    template<>
    inline expr_pair
    expr_pow_in<expr_pair>(
        expr_pair _base,
        expr_pair _exponent
    )
    {
        return expr_pair_pow(_base, _exponent);
    }

    template<>
    inline expr_pair
    expr_mod_in<expr_pair>(
        expr_pair _a,
        expr_pair _b
    )
    {
        return expr_pair_rest(_a, _b, expr_rounding::floor);
    }

    template<>
    inline expr_pair
    expr_factorial_in<expr_pair>(
        expr_pair _n
    )
    {
        return expr_pair_factorial(_n);
    }

NS_END  // internal

// 2.2    As evaluators
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.2.1
    // expr_pair_plain, expr_pair_fn
    //   functions: an operation in pairs, of the arguments it takes, the
    // first at _x, as expr_fn_in is in a type: the circular and hyperbolic
    // ones and the whole numbers', and all of them.
    inline expr_pair
    expr_pair_plain(
        expr_fn          _fn,
        const expr_pair* _x
    )
    {
        expr_pair sine;
        expr_pair cosine;

        // by operation
        switch (_fn)
        {
            case expr_fn::sin:
            case expr_fn::cos:
            case expr_fn::tan:
                expr_pair_sin_cos(_x[0], sine, cosine);

                return ( (_fn == expr_fn::sin) ? sine   :
                         (_fn == expr_fn::cos) ? cosine : sine / cosine );

            case expr_fn::asin:  return expr_pair_asin_acos(_x[0], true);
            case expr_fn::acos:  return expr_pair_asin_acos(_x[0], false);
            case expr_fn::atan:  return expr_pair_atan2(_x[0],
                                                        expr_pair(1.0));
            case expr_fn::atan2: return expr_pair_atan2(_x[0], _x[1]);
            case expr_fn::sinh:  return expr_pair_sinh(_x[0]);
            case expr_fn::cosh:  return expr_pair_cosh(_x[0]);
            case expr_fn::tanh:  return expr_pair_tanh(_x[0]);
            case expr_fn::asinh: return expr_pair_asinh(_x[0]);
            case expr_fn::acosh: return expr_pair_acosh(_x[0]);
            case expr_fn::atanh: return expr_pair_atanh(_x[0]);
            case expr_fn::floor:
                return expr_pair_whole(_x[0], expr_rounding::floor);
            case expr_fn::ceil:
                return expr_pair_whole(_x[0], expr_rounding::ceil);
            case expr_fn::round:
                return expr_pair_whole(_x[0], expr_rounding::away);
            case expr_fn::trunc:
                return expr_pair_whole(_x[0], expr_rounding::trunc);
            case expr_fn::fmod:
                return expr_pair_rest(_x[0], _x[1], expr_rounding::trunc);
            case expr_fn::remainder:
                return expr_pair_rest(_x[0], _x[1], expr_rounding::even);
            case expr_fn::mod:
                return expr_pair_rest(_x[0], _x[1], expr_rounding::floor);
            case expr_fn::arg:
                return expr_pair_atan2(expr_pair(0.0), _x[0]);
            case expr_fn::complex:
                return ( (_x[1].z.high == 0.0)
                             ? _x[0]
                             : expr_nan_of<expr_pair>::make() );
            case expr_fn::sign:
                return ( (_x[0].z.high > 0.0) ? expr_pair(1.0)  :
                         (_x[0].z.high < 0.0) ? expr_pair(-1.0) : _x[0] );
            default:
                break;
        }

        return expr_nan_of<expr_pair>::make();
    }

    inline expr_pair
    expr_pair_fn(
        expr_fn          _fn,
        const expr_pair* _x
    )
    {
        const expr_pair ln2  = expr_pair_of(0.6931471805599453,
                                            2.3190468138462996e-17);
        const expr_pair ln10 = expr_pair_of(2.302585092994046,
                                            -2.1707562233822494e-16);

        // by operation
        switch (_fn)
        {
            case expr_fn::sqrt:      return expr_pair_sqrt(_x[0]);
            case expr_fn::cbrt:      return expr_pair_cbrt(_x[0]);
            case expr_fn::exp:       return expr_pair_exp(_x[0]);
            case expr_fn::exp2:      return expr_pair_pow(expr_pair(2.0),
                                                          _x[0]);
            case expr_fn::expm1:     return expr_pair_expm1(_x[0]);
            case expr_fn::log:       return expr_pair_log(_x[0]);
            case expr_fn::log2:      return expr_pair_log_of(_x[0], 2.0, ln2);
            case expr_fn::log10:     return expr_pair_log_of(_x[0], 10.0,
                                                             ln10);
            case expr_fn::log1p:     return expr_pair_log1p(_x[0]);
            case expr_fn::abs:       return expr_pair_abs(_x[0]);
            case expr_fn::factorial: return expr_pair_factorial(_x[0]);
            case expr_fn::hypot:     return expr_pair_hypot(_x[0], _x[1]);
            case expr_fn::pow:       return expr_pair_pow(_x[0], _x[1]);
            case expr_fn::real:
            case expr_fn::conj:      return _x[0];
            case expr_fn::imag:      return expr_pair(0.0);
            default:
                break;
        }

        return expr_pair_plain(_fn, _x);
    }

    // 2.2.2
    // expr_pair_extreme
    //   function: the least of _count pairs, the first at _x, or where
    // _greatest the greatest; a NaN where any is one.
    inline expr_pair
    expr_pair_extreme(
        const expr_pair* _x,
        std::size_t      _count,
        bool             _greatest
    )
    {
        expr_pair best = _x[0];

        for (std::size_t i = 0; i < _count; ++i)
        {
            if (expr_is_nan_of(_x[i]))
            {
                return _x[i];
            }

            if ( (_greatest) ? (_x[i] > best)
                             : (_x[i] < best) )
            {
                best = _x[i];
            }
        }

        return best;
    }

NS_END  // internal

NS_END  // math
NS_END  // djinterp

#endif  // D_INTERNAL_MATH_EXPR_PAIRS

#endif  // C++11, where the language is defined


#endif  // DJINTERP_MATH_EXPR_PAIR_FUNCTION_HPP
