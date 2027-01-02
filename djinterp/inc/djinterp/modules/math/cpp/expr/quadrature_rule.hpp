/*******************************************************************************
* djinterp [math]                                            quadrature_rule.hpp
*
* What a definite integral is computed with: calculus/integration.hpp's four
* rules, each of so many points at places of its own, in the function's own
* type; and what the rules that adapt (quadrature_method.hpp) are made of.
*   THE POINTS of Gauss and Kronrod's rule, 31 about 15, and the weights of
* both, are pairs of doubles, of 32 digits, for a working type to take its own
* of: float, double, long double or a pair (pair.hpp). What each does its own
* way - a finite number's test, an exact order, what a sum loses - is
* expr_quadrature_work's.
*   A RANGE is legs, each measured from an end of it, with what was seen there
* at each octave; and pieces of them, each with its integral, its error and
* what its rounding makes of it, the one of the greatest error on top of the
* pool they lie in, whose sums keep what each step of them loses.
*   STEPS. S708's chunk, 108, made this header, and moved the four rules here
* from numeric.hpp.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp, whose integrals call it.
*
* OPTIONS
* -------
*   numeric_options.hpp's expr_quadrature_options, whose rule may be one of the
* four, and whose subintervals and levels are theirs.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it is the language's own source's alone, and empty for a program.
* It compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/quadrature_rule.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE FOUR RULES
    --------------
    1.  In the function's type
         1.  expr_trapezoid_in
         2.  expr_simpson_in
         3.  expr_gauss5_points
         4.  expr_gauss_legendre5_in
         5.  expr_romberg_in
         6.  expr_rule_in
2.  WHAT THE RULES THAT ADAPT ARE MADE OF
    -------------------------------------
    1.  A function, its points and their arithmetic
         1.  expr_integrand<Work>
             expr_integrand_at
             expr_integrand_none
             expr_integrand_of
         2.  expr_kronrod_row
             expr_kronrod_places
         3.  expr_quadrature_work<Work>
    2.  A range in pieces
         1.  expr_quadrature_leg<Work>
         2.  expr_quadrature_piece<Work>
         3.  expr_quadrature_pool<Work>
         4.  expr_block_table<Work>
*/

#ifndef DJINTERP_MATH_EXPR_QUADRATURE_RULE_HPP
#define DJINTERP_MATH_EXPR_QUADRATURE_RULE_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <algorithm>  // std::push_heap, std::pop_heap
#include <cmath>      // std::fabs, std::floor, std::exp, std::ldexp, std::pow
#include <cstddef>    // std::size_t
#include <limits>     // std::numeric_limits
#include <vector>     // std::vector
// djinterp
#include "../math_common.hpp"         // NS_MATH
#include "./numeric_options.hpp"      // expr_quadrature_options
#include "./pair.hpp"                 // expr_work, expr_pair
#include "./pair_function.hpp"        // expr_pair_exp
#include "./series_method.hpp"        // expr_levin_table, expr_estimate


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE FOUR RULES
//==============================================================================

// 1.1    In the function's type
//------------------------------------------------------------------------------
// calculus/integration.hpp's rules, in Type: the same operations in the
// same order, so that in double, evaluated as double, each gives that
// header's bits. The x87 keeps a sum wider than double where the compiler
// chooses, so there Gauss and Legendre's can differ in the last place.
NS_INTERNAL

    // 1.1.1
    // expr_trapezoid_in
    //   function: the composite trapezoidal rule over _n subintervals, at
    // least one, of [_a, _b].
    template<typename Type, typename Function>
    Type
    expr_trapezoid_in(
        Function&   _f,
        Type        _a,
        Type        _b,
        std::size_t _n
    )
    {
        const std::size_t n   = ( (_n < 1) ? 1 : _n );
        const Type        h   = (_b - _a) / static_cast<Type>(n);
        Type              sum = Type(0.5) * (_f(_a) + _f(_b));

        for (std::size_t i = 1; i < n; ++i)
        {
            sum += _f(_a + static_cast<Type>(i) * h);
        }

        return sum * h;
    }

    // 1.1.2
    // expr_simpson_in
    //   function: the composite Simpson's rule over _n subintervals, at
    // least two, made even.
    template<typename Type, typename Function>
    Type
    expr_simpson_in(
        Function&   _f,
        Type        _a,
        Type        _b,
        std::size_t _n
    )
    {
        std::size_t n = ( (_n < 2) ? 2 : _n );

        n += ( (n % 2 != 0) ? 1 : 0 );

        const Type h   = (_b - _a) / static_cast<Type>(n);
        Type       sum = _f(_a) + _f(_b);

        for (std::size_t i = 1; i < n; ++i)
        {
            const Type w = ( (i % 2 != 0) ? Type(4.0) : Type(2.0) );

            sum += w * _f(_a + static_cast<Type>(i) * h);
        }

        return sum * h / Type(3.0);
    }

    // 1.1.3
    // expr_gauss5_points
    //   struct: Gauss and Legendre's five points and weights in Type:
    // integration.hpp's double literals in float and double, each rounded
    // to float once from double in float; long double's to its own
    // precision.
    template<typename Type>
    struct expr_gauss5_points
    {
        static Type x1() { return Type(0.906179845938663992797627); }
        static Type x2() { return Type(0.538469310105683091036314); }
        static Type w1() { return Type(0.236926885056189087514264); }
        static Type w2() { return Type(0.478628670499366468041292); }
        static Type w3() { return Type(0.568888888888888888888889); }
    };

    template<>
    struct expr_gauss5_points<long double>
    {
        static long double x1() { return 0.906179845938663992797627L; }
        static long double x2() { return 0.538469310105683091036314L; }
        static long double w1() { return 0.236926885056189087514264L; }
        static long double w2() { return 0.478628670499366468041292L; }
        static long double w3() { return 0.568888888888888888888889L; }
    };

    // 1.1.4
    // expr_gauss_legendre5_in
    //   function: Gauss and Legendre's rule at five points on [_a, _b],
    // exact for a polynomial of degree 9: integration.hpp's sum, from 0,
    // each weighted point added in order, then times the half-width.
    template<typename Type, typename Function>
    Type
    expr_gauss_legendre5_in(
        Function& _f,
        Type      _a,
        Type      _b
    )
    {
        typedef expr_gauss5_points<Type> at;

        const Type mid  = Type(0.5) * (_a + _b);
        const Type half = Type(0.5) * (_b - _a);
        Type       sum  = Type(0.0);

        sum = sum + at::w1() * _f(mid + half * -at::x1());
        sum = sum + at::w2() * _f(mid + half * -at::x2());
        sum = sum + at::w3() * _f(mid + half * Type(0.0));
        sum = sum + at::w2() * _f(mid + half * at::x2());
        sum = sum + at::w1() * _f(mid + half * at::x1());

        return half * sum;
    }

    // 1.1.5
    // expr_romberg_in
    //   function: Romberg's extrapolation of the trapezoidal rule on
    // [_a, _b], level by level to _levels, each row as integration.hpp's
    // romberg makes it, into _answer. From the sixth level on, or at the
    // last where there are fewer, a level whose diagonal agrees with the
    // last's within _tolerance of the greater of its magnitude and the
    // integral of the integrand's magnitude ends it;
    // _tolerance below 0 takes every level, as romberg<Levels> does. A
    // diagonal that is not finite ends it too, a NaN or an infinity the
    // answer. False where the levels are spent unconverged.
    template<typename Type, typename Function>
    bool
    expr_romberg_in(
        Function&   _f,
        Type        _a,
        Type        _b,
        std::size_t _levels,
        Type        _tolerance,
        Type&       _answer
    )
    {
        const std::size_t levels = ( (_levels < 2) ? 2 : _levels );
        const std::size_t first  = ( (levels > 6) ? 5 : levels - 1 );
        std::vector<Type> row(levels, Type(0.0));
        std::vector<Type> prev(levels, Type(0.0));
        const Type        fa = _f(_a);
        const Type        fb = _f(_b);
        Type              h  = _b - _a;
        Type              sizes = Type(0.5) * h * (std::fabs(fa) +
                                                   std::fabs(fb));

        prev[0] = Type(0.5) * h * (fa + fb);

        for (std::size_t k = 1; k < levels; ++k)
        {
            const std::size_t points =
                static_cast<std::size_t>(1) << (k - 1);
            Type              acc    = Type(0.0);
            Type              size   = Type(0.0);

            h *= Type(0.5);

            // the new midpoints
            for (std::size_t i = 1; i <= points; ++i)
            {
                const Type y = _f(_a + static_cast<Type>(2 * i - 1) * h);

                acc  += y;
                size += std::fabs(y);
            }

            row[0] = Type(0.5) * prev[0] + h * acc;
            sizes  = Type(0.5) * sizes + std::fabs(h) * size;

            Type factor = Type(1.0);

            // Richardson's extrapolation across the row
            for (std::size_t j = 1; j <= k; ++j)
            {
                factor *= Type(4.0);
                row[j]  = row[j - 1] +
                          (row[j - 1] - prev[j - 1]) / (factor - Type(1.0));
            }

            const Type change = std::fabs(row[k] - prev[k - 1]);
            const Type scale  = ( (std::fabs(row[k]) > sizes)
                                      ? std::fabs(row[k])
                                      : sizes );

            for (std::size_t j = 0; j <= k; ++j)
            {
                prev[j] = row[j];
            }

            // a NaN or an infinity: the arithmetic's own answer
            if (!(std::fabs(row[k]) <= (std::numeric_limits<Type>::max)()))
            {
                _answer = row[k];

                return true;
            }

            // two diagonals agree, from the sixth level on, or at the last
            // where there are fewer
            if ( (_tolerance >= Type(0.0))  &&
                 (k >= first)               &&
                 (change <= _tolerance * scale) )
            {
                _answer = row[k];

                return true;
            }
        }

        _answer = prev[levels - 1];

        return (_tolerance < Type(0.0));
    }

    // 1.1.6
    // expr_rule_in
    //   function: the integral of _f from _a to _b, both finite, by the one of
    // the four rules _options names, into _answer; false where Romberg's levels
    // are spent. Its tolerance is 2^(-3 digits / 4) of the type where the
    // options' is 0.
    template<typename Type, typename Function>
    bool
    expr_rule_in(
        Function&                      _f,
        Type                           _a,
        Type                           _b,
        const expr_quadrature_options& _options,
        Type&                          _answer
    )
    {
        // the rule
        switch (_options.rule)
        {
            case expr_quadrature::trapezoid:
                _answer = expr_trapezoid_in(_f, _a, _b, _options.subintervals);

                return true;
            case expr_quadrature::simpson:
                _answer = expr_simpson_in(_f, _a, _b, _options.subintervals);

                return true;
            case expr_quadrature::gauss_legendre5:
                _answer = expr_gauss_legendre5_in(_f, _a, _b);

                return true;
            case expr_quadrature::romberg:
            default:
                break;
        }

        const Type tolerance =
            ( (_options.tolerance == 0.0L)
                  ? std::pow(Type(2.0),
                             -Type(3 * std::numeric_limits<Type>::digits) /
                                 Type(4.0))
                  : static_cast<Type>(_options.tolerance) );

        return expr_romberg_in(_f, _a, _b, _options.levels, tolerance, _answer);
    }

NS_END  // internal


//==============================================================================
// 2.  WHAT THE RULES THAT ADAPT ARE MADE OF
//==============================================================================

// 2.1    A function, its points and their arithmetic
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // expr_integrand<Work>, expr_integrand_at, expr_integrand_none,
    // expr_integrand_of
    //   struct: the function integrated, of a point in Work, by its address, so
    // that there is one solver for each working type, not one for each function
    // too, and whether it has no value at the last point, where that was no
    // number: a function's own has_none(); and functions: the value of one
    // there, that, and one's of a function, which outlives it.
    template<typename Work>
    struct expr_integrand
    {
        void* function;
        Work  (*at)(void*, const Work&);
        bool  (*none)(void*);

        Work
        operator()(
            const Work& _point
        ) const
        {
            return at(function, _point);
        }

        bool
        has_none() const
        {
            return none(function);
        }
    };

    template<typename Work, typename Function>
    Work
    expr_integrand_at(
        void*       _function,
        const Work& _point
    )
    {
        return (*static_cast<Function*>(_function))(_point);
    }

    template<typename Function>
    bool
    expr_integrand_none(
        void* _function
    )
    {
        return static_cast<Function*>(_function)->has_none();
    }

    template<typename Work, typename Function>
    expr_integrand<Work>
    expr_integrand_of(
        Function& _function
    )
    {
        const expr_integrand<Work> made = {
            static_cast<void*>(&_function),
            &expr_integrand_at<Work, Function>,
            &expr_integrand_none<Function> };

        return made;
    }

    // 2.1.2
    // expr_kronrod_row
    //   function: the _i'th row, from 0, of the 16 of Gauss and Kronrod's rule
    // on an interval of length 1: a point's distance from the nearer end, the
    // last the middle; its weight of the 31 points; and its weight of the 15,
    // 0 where it is none of them. Each is a pair of doubles, high and low.
    D_MATH_EXPR_FN const double*
    expr_kronrod_row(
        int _i
    )
    {
        static const double rows[16][6] = {
            {     0.00099885065330147,  -5.043573933912911e-20,
                0.0026887399364616746,  -9.059311973026799e-20,
                                  0.0,                     0.0 },
            {    0.006003740989757286, -3.8841831006356805e-19,
                 0.007503973664658061,  3.2142435183573033e-19,
                 0.015376620998058635,  -3.906034606322191e-19 },
            {    0.016130462160430434, -1.6159644302624793e-18,
                  0.01273042366335766,  2.3258617704647483e-19,
                                  0.0,                     0.0 },
            {    0.031363303799647045,  2.7235977001676106e-18,
                 0.017673180395687924, -4.2742020484389047e-19,
                  0.03518302374405406,   1.672529146226913e-19 },
            {     0.05136773382795905,   2.259606454437598e-18,
                  0.02229487566238244,  -9.811780745314011e-19,
                                  0.0,                     0.0 },
            {      0.0758967082947864, -5.0092283406233855e-18,
                 0.026740762345464044, -4.0923787241698263e-19,
                  0.05357961023358597,  -2.241481526581291e-18 },
            {     0.10479074927876704,  -6.193239279806939e-18,
                  0.03100478390033532, -1.0802601609082061e-18,
                                  0.0,                     0.0 },
            {     0.13779113431991497,   1.110243836963571e-17,
                  0.03492706065936413,    7.29489542718073e-19,
                  0.06978533896307716,  -4.776123624104586e-18 },
            {     0.17450162935129152,  -3.578171944256516e-19,
                  0.03842484037886019,  1.3968025068307576e-18,
                                  0.0,                     0.0 },
            {     0.21451391369573058,  -8.531668417451709e-18,
                  0.04154025141156651,  2.2130987026951597e-19,
                  0.08313460290849696,   6.671311410447187e-18 },
            {      0.2574590681798802, -1.9796808784912646e-17,
                  0.04428222152810588,  3.2989870249981205e-18,
                                  0.0,                     0.0 },
            {      0.3029243264612183,   7.746606127391716e-18,
                  0.04656329908541266,  2.0615904495992044e-18,
                   0.0930805000077811, -1.5128342641261863e-19 },
            {      0.3504099964234156,    1.21821925867727e-17,
                  0.04832136349181184,  -1.121234129103259e-18,
                                  0.0,                     0.0 },
            {     0.39940295300128276,  -1.783459006141717e-17,
                  0.04958679936089598,   -9.48908274302227e-19,
                  0.09921574266355579, -1.0765932581567855e-18 },
            {     0.44942896654064124,  1.1195286749846897e-17,
                 0.050384922761937796,  1.2907495794923955e-18,
                                  0.0,                     0.0 },
            {                     0.5,                     0.0,
                  0.05066500350739577,   3.154848997929574e-18,
                  0.10128912096278064,    -6.8132989142256e-18 }
        };

        return rows[_i];
    }

    // expr_kronrod_places
    //   struct: the 31 points, 16 from the interval's start to its middle and
    // 15 from its end, as they are read, and the barycentric weight of each,
    // the inverse of the product of its distances from the others, for the
    // polynomial through their values.
    struct expr_kronrod_places
    {
        long double place[31];
        long double weight[31];

        expr_kronrod_places()
        {
            for (int i = 0; i < 31; ++i)
            {
                const double* const row  =
                    expr_kronrod_row( (i < 16) ? i : i - 16 );
                const long double   from = static_cast<long double>(row[0]) +
                                           static_cast<long double>(row[1]);

                place[i] = ( (i < 16) ? from : 1.0L - from );
            }

            for (int i = 0; i < 31; ++i)
            {
                weight[i] = 1.0L;

                // four times each distance: no product past a number's range
                for (int j = 0; j < 31; ++j)
                {
                    weight[i] /= ( (j == i) ? 1.0L
                                            : 4.0L * (place[i] - place[j]) );
                }
            }
        }

        static const expr_kronrod_places&
        get()
        {
            static const expr_kronrod_places made;

            return made;
        }
    };

    // 2.1.3
    // expr_quadrature_work<Work>
    //   struct: what the rules ask of the working type besides expr_work's: the
    // number two doubles are the digits of; e to a power; whether one number is
    // below another, to the last digit, as a pair's own operators do not tell
    // within 2^-84; the most, of 1, that a distance from an end loses in the
    // point it gives, the end's magnitude rounded: in a pair no more than its
    // low part does, where the end is a double; and what a value's rounding is
    // at the least, however small it is, some 2^10 of the least number.
    template<typename Work>
    struct expr_quadrature_work
    {
        static Work
        of(
            double _high,
            double _low
        )
        {
            return static_cast<Work>(static_cast<long double>(_high) +
                                     static_cast<long double>(_low));
        }

        static Work
        exp(
            const Work& _x
        )
        {
            return std::exp(_x);
        }

        static bool
        below(
            const Work& _a,
            const Work& _b
        )
        {
            return (_a < _b);
        }

        static long double
        lost(
            const Work& _end,
            long double _distance
        )
        {
            const long double part = expr_work<Work>::rounding() / 2.0L *
                                     expr_work<Work>::size(_end) / _distance;

            return ( (part < 1.0L) ? part : 1.0L );
        }

        static long double
        least()
        {
            return std::ldexp(static_cast<long double>(
                                  std::numeric_limits<Work>::denorm_min()),
                              10);
        }
    };

#if D_INTERNAL_MATH_EXPR_PAIRS
    template<>
    struct expr_quadrature_work<expr_pair>
    {
        static expr_pair
        of(
            double _high,
            double _low
        )
        {
            return expr_pair_of(_high, _low);
        }

        static expr_pair
        exp(
            const expr_pair& _x
        )
        {
            return expr_pair_exp(_x);
        }

        static bool
        below(
            const expr_pair& _a,
            const expr_pair& _b
        )
        {
            return ( (_a.z.high < _b.z.high) ||
                     ( (_a.z.high == _b.z.high) &&
                       (_a.z.low < _b.z.low) ) );
        }

        static long double
        lost(
            const expr_pair& _end,
            long double      _distance
        )
        {
            const long double part = std::ldexp(
                expr_work<expr_pair>::size(_end) / _distance, -106);
            const long double most =
                ( (_end.z.low == 0.0) ? std::ldexp(1.0L, -53) : 1.0L );

            return ( (part < most) ? part : most );
        }

        static long double
        least()
        {
            return expr_quadrature_work<double>::least();
        }
    };
#endif  // D_INTERNAL_MATH_EXPR_PAIRS

NS_END  // internal

// 2.2    A range in pieces
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.2.1
    // expr_quadrature_leg<Work>
    //   struct: a part of a range, measured from an end of it: the end; whether
    // the part lies above it; and what was seen there, at the octaves of a
    // unit, 2^first to 2^last times it, one after the other: the distance, the
    // function's weight at it, its magnitude times the distance, and its sign,
    // 0 for neither; and at a few distances past them, each 4096 times the one
    // before it, eight nearer and, of a leg without end, eight further.
    template<typename Work>
    struct expr_quadrature_leg
    {
        struct sight
        {
            Work        distance;
            long double weight;
            int         sign;
        };

        Work               end;
        bool               up;
        Work               unit;
        int                first;
        int                last;
        std::vector<sight> seen;
        std::vector<sight> past;

        // from _end, up or down, nothing seen yet from the 2^_first'th of
        // _unit on.
        expr_quadrature_leg(
            const Work& _end,
            bool        _up,
            const Work& _unit,
            int         _first
        )
            : end(_end),
              up(_up),
              unit(_unit),
              first(_first),
              last(_first - 1),
              seen(),
              past()
        {}
    };

    // 2.2.2
    // expr_quadrature_piece<Work>
    //   struct: a piece of a leg: which leg's; its bounds, as distances, the
    // greater of no meaning where it is endless; whether it holds the leg's
    // end, or is endless, and so is at an end; whether no rule makes it better,
    // and whether its end was looked at twice; how many halves deep it is, how
    // many of the last of them mended little, and the depth its end's rule is
    // tried at next; its integral, the estimate of its error, an infinity where
    // the function was no finite number at a point of it, what rounding makes
    // of it at least, and of that what it makes of any value, however small;
    // the integral of the function's magnitude; and the distance something was
    // seen at that its points passed over, 0 for none.
    template<typename Work>
    struct expr_quadrature_piece
    {
        std::size_t leg;
        Work        low;
        Work        high;
        bool        endless;
        bool        end;
        bool        done;
        bool        looked;
        int         depth;
        int         stuck;
        int         next;
        Work        value;
        long double error;
        long double least;
        long double floor;
        long double size;
        Work        missed;

        // of the leg _leg, from _low to _high, not measured yet.
        expr_quadrature_piece(
            std::size_t _leg,
            const Work& _low,
            const Work& _high,
            bool        _end
        )
            : leg(_leg),
              low(_low),
              high(_high),
              endless(false),
              end(_end),
              done(false),
              looked(false),
              depth(0),
              stuck(0),
              next(3),
              value(Work(0.0)),
              error(0.0L),
              least(0.0L),
              floor(0.0L),
              size(0.0L),
              missed(Work(0.0))
        {}

        // whether its error is an estimate, not an infinity.
        bool
        measured() const
        {
            return (error <= (std::numeric_limits<long double>::max)());
        }

        // whether _a's error is less than _b's, for a heap whose first is the
        // piece of the greatest.
        static bool
        better(
            const expr_quadrature_piece& _a,
            const expr_quadrature_piece& _b
        )
        {
            return (_a.error < _b.error);
        }
    };

    // 2.2.3
    // expr_quadrature_pool<Work>
    //   struct: the pieces of an integral, a heap whose first has the greatest
    // error, and the sums of what they have; and how many have an infinite
    // error, whose values are in no sum.
    template<typename Work>
    struct expr_quadrature_pool
    {
        typedef expr_quadrature_piece<Work> piece;

        std::vector<piece> pieces;
        Work               value;
        long double        error;
        long double        floor;
        long double        size;
        std::size_t        broken;

        expr_quadrature_pool()
            : pieces(),
              value(Work(0.0)),
              error(0.0L),
              floor(0.0L),
              size(0.0L),
              broken(0)
        {}

        // put
        //   _p into the heap, and into the sums.
        void
        put(
            const piece& _p
        )
        {
            count(_p);
            pieces.push_back(_p);
            std::push_heap(pieces.begin(), pieces.end(), &piece::better);

            return;
        }

        // take
        //   the piece of the greatest error, out of the heap and of the sums.
        piece
        take()
        {
            std::pop_heap(pieces.begin(), pieces.end(), &piece::better);

            const piece taken = pieces.back();

            pieces.pop_back();

            if (taken.measured())
            {
                value  = value - taken.value;
                error -= taken.error;
                floor -= taken.floor;
                size  -= taken.size;
            }
            else
            {
                --broken;
            }

            return taken;
        }

        // add_up
        //   the sums anew, of what taking and putting has rounded.
        void
        add_up()
        {
            value  = Work(0.0);
            error  = 0.0L;
            floor  = 0.0L;
            size   = 0.0L;
            broken = 0;

            for (std::size_t i = 0; i < pieces.size(); ++i)
            {
                count(pieces[i]);
            }

            return;
        }

    private:
        // count
        //   _p into the sums, or as one more whose error is infinite.
        void
        count(
            const piece& _p
        )
        {
            if (_p.measured())
            {
                value  = value + _p.value;
                error += _p.error;
                floor += _p.floor;
                size  += _p.size;
            }
            else
            {
                ++broken;
            }

            return;
        }
    };

    // 2.2.4
    // expr_block_table<Work>
    //   class: Levin's u-transformation (series_method.hpp) of a series'
    // partial sums after each block of size terms, _times _block of them, from
    // the _times _start'th on, where _past more lie before the first. It begins
    // anew where the blocks' sums are of one sign, or alternate, no longer: a
    // weight that passes through 0 among them would give the partial sum there
    // for the limit. Its answer's error is four times the table's, and as many
    // times that as there is still to go where each estimate is nearer the last
    // by a ratio.
    template<typename Work>
    class expr_block_table
    {
    public:
        expr_estimate<Work> best;
        int                 block;
        int                 size;
        int                 start;

        expr_block_table(
            int    _block,
            int    _start,
            int    _times,
            double _past
        )
            : best(),
              block(_block),
              size(_block * _times),
              start(_start * _times),
              m_past(_past),
              m_first(1.0),
              m_table(1.0),
              m_sum(Work(0.0)),
              m_change(0.0L),
              m_error(0.0L),
              m_sign(0),
              m_order(0),
              m_count(0)
        {
            begin(start);
        }

        // push
        //   the _n'th term, from 1, and the sum of it and those before it.
        void
        push(
            int         _n,
            const Work& _term,
            const Work& _sum
        )
        {
            if (_n <= start)
            {
                return;
            }

            m_sum = m_sum + _term;

            if ((_n - start) % size != 0)
            {
                return;
            }

            const Work zero = Work(0.0);
            const int  sign = ( (m_sum > zero) ? 1
                                               : ( (m_sum < zero) ? -1 : 0 ) );

            // of no order with those before it: anew, from it on
            if ( (sign == 0) ||
                 ( (m_order != 0) && (sign * m_sign != m_order) ) )
            {
                begin(_n - size);
            }

            if (sign != 0)
            {
                m_order = sign * m_sign;
                m_sign  = sign;
                add(_sum);
            }

            m_sum = zero;

            return;
        }

    private:
        // begin
        //   anew past the _n'th term: the first block's place, how many it is
        // from where the terms begin, to a 64th, for it and those after it to
        // be exact numbers: what is off in a weight is as in a sum.
        void
        begin(
            int _n
        )
        {
            m_first  = 1.0 + (std::floor((64.0 * (m_past + _n) / size) + 0.5) /
                              64.0);
            m_table  = expr_levin_table<Work>(
                m_first, 8.0L * expr_work<Work>::rounding());
            best     = expr_estimate<Work>();
            m_change = 0.0L;
            m_error  = std::numeric_limits<long double>::infinity();
            m_sign   = 0;
            m_order  = 0;
            m_count  = 0;

            return;
        }

        // add
        //   a block to the table: its terms, summed in m_sum, and _sum, the
        // partial sum after them.
        void
        add(
            const Work& _sum
        )
        {
            if (m_table.done)
            {
                return;
            }

            const Work before = m_table.latest;

            m_table.push(_sum, m_sum * Work(m_first + m_count));
            ++m_count;

            const long double change = expr_work<Work>::size(m_table.latest -
                                                             before);
            const long double ratio  = ( (m_change > 0.0L) ? change / m_change
                                                           : 0.0L );
            const long double left   =
                ( (ratio < 0.5L)
                      ? 1.0L
                      : ( (ratio < 0.999L) ? ratio / (1.0L - ratio)
                                           : 999.0L ) );

            // a better one than those before it
            if ( (m_count >= 4) &&
                 (m_table.best.error < m_error) )
            {
                m_error = m_table.best.error;
                best.take(m_table.best.value,
                          4.0L * left * m_error,
                          expr_series_method::levin);
            }

            m_change = change;

            return;
        }

        double                 m_past;
        double                 m_first;
        expr_levin_table<Work> m_table;
        Work                   m_sum;
        long double            m_change;
        long double            m_error;
        int                    m_sign;
        int                    m_order;
        int                    m_count;
    };

NS_END  // internal

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_QUADRATURE_RULE_HPP
