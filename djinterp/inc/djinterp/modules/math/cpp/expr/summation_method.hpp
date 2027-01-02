/*******************************************************************************
* djinterp [math]                                           summation_method.hpp
*
* How sums and limits are computed in a floating-point type, of any function
* of a point in it: the methods beneath summation.hpp's entries and beneath
* the calls of a text (binder.hpp), which run them on a compiled body
* (program.hpp), so that both give one answer. An infinite series' methods
* are series_method.hpp's.
*   A SUM adds its terms plainly, or compensated, as the sum of two numbers of
* the type; of long double, and rounded once, where the target evaluates the
* type wider than itself, as an x87 does float and double. A LIMIT, where the
* rules (limit_exact.hpp) are not asked or do not know, is found by Richardson's
* extrapolation of the values at steps halving towards the point, from either
* side or both, in the working precision asked for; and each side estimates its
* error.
* summation.hpp's banner says what each gives, and summation_options.hpp
* what each may be asked.
*   A METHOD takes its function by reference, as an object called at a point
* of the working type and answering in it, and names nothing of the language's
* terms.
*   STEPS. Step 27 (4c), its first part, wrote the methods, in
* summation.hpp; its second part moved them here, below the folds; its
* third the series' to a header of their own, and made a compensated sum
* one of two numbers; its fourth gave a limit a working precision. On an
* x87 an optimized build kept a compensated sum's steps in its registers, wider
* than their type, and lost the error: chunk 106 rounded each step (S774), and
* chunk 107, as the owner ruled, runs such a sum in long double (S775).
*
* HOW TO USE
* ----------
*   Reached through expr.hpp, whose members and folds call it.
*
* OPTIONS
* -------
*   summation_options.hpp's, each given to its method.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it is the language's own source's alone, and empty for a program.
* It compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/summation_method.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SUMS
    ----
    1.  expr_sum_type
    2.  expr_compensated
    3.  expr_index_in
2.  LIMITS
    ------
    1.  expr_limit_state
    2.  expr_limit_side_found
        expr_limit_grows
    3.  expr_limit_from
    4.  expr_limit_agreed
    5.  expr_limit_with
*/

#ifndef DJINTERP_MATH_EXPR_SUMMATION_METHOD_HPP
#define DJINTERP_MATH_EXPR_SUMMATION_METHOD_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <cmath>    // std::fabs, std::floor, std::ldexp
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <vector>   // std::vector
// djinterp
#include "../../c/core/math_common.h"     // dj_math_imax,
                                          // D_MATH_FLT_EVAL_WIDE,
                                          // D_MATH_DBL_EVAL_WIDE
#include "../math_common.hpp"             // NS_MATH
#include "./pair.hpp"                     // expr_pair, expr_work
#include "./pair_function.hpp"            // expr_pair_whole
#include "./summation_options.hpp"        // expr_limit_options


NS_DJINTERP
NS_MATH
NS_INTERNAL


//==============================================================================
// 1.  SUMS
//==============================================================================

    // 1.1
    // expr_sum_type<Type>
    //   trait: the type a sum of Type's numbers runs in: Type itself; and long
    // double for float and double where the target evaluates them wider
    // (math_common.h), as an x87 does. An optimized build may keep such a
    // number in a register of more digits than its type has, and the error a
    // compensated sum adds back is then 0; a long double it keeps as it is.
    template<typename Type>
    struct expr_sum_type
    {
        typedef Type type;
    };

#if D_MATH_FLT_EVAL_WIDE
    template<>
    struct expr_sum_type<float>
    {
        typedef long double type;
    };
#endif  // D_MATH_FLT_EVAL_WIDE

#if D_MATH_DBL_EVAL_WIDE
    template<>
    struct expr_sum_type<double>
    {
        typedef long double type;
    };
#endif  // D_MATH_DBL_EVAL_WIDE

    // 1.2
    // expr_compensated
    //   struct: a running sum of Type's numbers, plain or compensated: the sum
    // and its error, two numbers of expr_sum_type's normalized at each term,
    // so that the error is added to exactly while it is below the sum's last
    // place, however many terms there are, where Neumaier's grows with them.
    // Its total is rounded to Type, once; a plain sum is rounded at each term,
    // as Type's own + is where Type is evaluated in itself. A sum that is not
    // finite is its own total, with no error.
    template<typename Type>
    struct expr_compensated
    {
        typedef typename expr_sum_type<Type>::type running;

        running sum;
        running error;
        bool    compensated;

        explicit expr_compensated(
            bool _compensated
        )
            : sum(running(0.0)),
              error(running(0.0)),
              compensated(_compensated)
        {}

        void
        add(
            Type _term
        )
        {
            const running term = static_cast<running>(_term);
            const running next = sum + term;

            // plainly, rounded to Type; or past the running type's range
            if ( (!compensated) ||
                 (!expr_work<running>::finite(next)) )
            {
                sum   = ( (compensated)
                              ? next
                              : static_cast<running>(
                                    static_cast<Type>(next)) );
                error = running(0.0);

                return;
            }

            // the addition's error, Knuth's, and the error so far
            const running part = next - sum;
            const running lost = ((sum - (next - part)) + (term - part)) +
                                 error;

            sum   = next + lost;
            error = lost - (sum - next);

            return;
        }

        Type
        total() const
        {
            return static_cast<Type>(sum + error);
        }
    };

    // 1.3
    // expr_index_in
    //   function: whether _x is a whole number a dj_math_imax holds, written
    // to _index: a bound of a sum's, of a type's own numbers.
    template<typename Type>
    bool
    expr_index_in(
        Type          _x,
        dj_math_imax& _index
    )
    {
        const Type past = std::ldexp(
            Type(1.0),
            std::numeric_limits<dj_math_imax>::digits);

        // not whole, past every index, or a NaN
        if ( (!(_x >= -past))  ||
             (!(_x < past))    ||
             (std::floor(_x) != _x) )
        {
            return false;
        }

        _index = static_cast<dj_math_imax>(_x);

        return true;
    }

#if D_INTERNAL_MATH_EXPR_PAIRS
    inline bool
    expr_index_in(
        const expr_pair& _x,
        dj_math_imax&    _index
    )
    {
        const double past = std::ldexp(
            1.0,
            std::numeric_limits<dj_math_imax>::digits - 1);

        // not near a whole number, past every index, or a NaN
        if ( (!(std::fabs(_x.z.high) < past)) ||
             (expr_pair_whole(_x, expr_rounding::floor) != _x) )
        {
            return false;
        }

        const expr_pair whole = expr_pair_whole(_x, expr_rounding::floor);

        _index = static_cast<dj_math_imax>(whole.z.high) +
                 static_cast<dj_math_imax>(whole.z.low);

        return true;
    }
#endif  // D_INTERNAL_MATH_EXPR_PAIRS


//==============================================================================
// 2.  LIMITS
//==============================================================================

    // 2.1
    // expr_limit_state
    //   enum: what one side of a limit, or a limit, came to: a finite value;
    // an infinity, the values growing without bound; values that settle on
    // none; a value that is not finite on the way; or two sides that differ.
    enum class expr_limit_state
    {
        finite,
        infinite,
        unsettled,
        not_finite,
        differs
    };

    // 2.2
    // expr_limit_side_found<Work>
    //   struct: what one side came to: its state; its value, or its infinity;
    // the estimate of its error, a magnitude; and the greatest of the values
    // read, or of its own, which a tolerance is of.
    template<typename Work>
    struct expr_limit_side_found
    {
        expr_limit_state state;
        Work             value;
        long double      error;
        long double      size;

        expr_limit_side_found()
            : state(expr_limit_state::unsettled),
              value(Work(0.0)),
              error(std::numeric_limits<long double>::infinity()),
              size(0.0L)
        {}
    };

    // expr_limit_grows
    //   function: whether the last six of _values are each at least 1.5 times
    // the one before, of one sign.
    template<typename Work>
    bool
    expr_limit_grows(
        const std::vector<Work>& _values
    )
    {
        typedef expr_work<Work> work;

        const std::size_t count = _values.size();
        bool              grows = (count >= 7);

        for (std::size_t j = count - 6; ( (grows) && (j < count) ); ++j)
        {
            grows = ( ( (_values[j] > Work(0.0)) ==
                        (_values[j - 1] > Work(0.0)) )  &&
                      (work::size(_values[j]) >=
                           1.5L * work::size(_values[j - 1])) );
        }

        return grows;
    }

    // 2.3
    // expr_limit_from
    //   function: the limit of _g(h) as h falls to 0 from _first, halving:
    // Neville's table of the values, extrapolated to 0 in h as Richardson's
    // is, its entry of least error estimate taken, until the error grows past
    // twice the least, 20 values at most, or 28 in pairs of doubles; finite
    // where that error is within _tolerance of the greater of the answer and
    // the table's values' magnitude. Otherwise, with 12 values at least,
    // infinite where the last six grow.
    template<typename Work, typename Function>
    expr_limit_side_found<Work>
    expr_limit_from(
        Function&   _g,
        Work        _first,
        long double _tolerance
    )
    {
        typedef expr_work<Work> work;

        const std::size_t           levels  = ( (work::digits > 64) ? 28
                                                                    : 20 );
        std::vector<Work>           values;
        std::vector<Work>           prev;
        std::vector<Work>           row;
        Work                        h       = _first;
        bool                        stopped = false;
        expr_limit_side_found<Work> found;

        for (std::size_t i = 0; i < levels; ++i, h = work::scaled(h, -1))
        {
            const Work y = _g(h);

            // a NaN or an infinity on the way
            if (!work::finite(y))
            {
                found.state = expr_limit_state::not_finite;

                return found;
            }

            values.push_back(y);

            // the table given up: the values that tell whether they grow
            if (stopped)
            {
                if (values.size() >= 12)
                {
                    break;
                }

                continue;
            }

            found.size = ( (work::size(y) > found.size) ? work::size(y)
                                                        : found.size );
            row.assign(i + 1, Work(0.0));
            row[0] = y;

            double factor = 1.0;

            // Neville's table, while its error estimates still fall
            for (std::size_t j = 1; j <= i; ++j)
            {
                factor *= 2.0;
                row[j]  = row[j - 1] +
                          ((row[j - 1] - prev[j - 1]) / Work(factor - 1.0));

                const long double left  = work::size(row[j] - row[j - 1]);
                const long double right = work::size(row[j] - prev[j - 1]);
                const long double guess = ( (left > right) ? left : right );

                if (guess <= found.error)
                {
                    found.error = guess;
                    found.value = row[j];
                }
            }

            stopped = ( (i >= 3) &&
                        (work::size(row[i] - prev[i - 1]) >=
                             2.0L * found.error) );
            prev    = row;

            const long double at    = work::size(found.value);
            const long double scale = ( (at > found.size) ? at
                                                          : found.size );

            // settled within the tolerance: no more values needed
            if ( ( (stopped) || (i + 1 == levels) ) &&
                 (found.error <= _tolerance * scale) )
            {
                found.state = expr_limit_state::finite;
                found.size  = scale;

                return found;
            }
        }

        if (expr_limit_grows(values))
        {
            found.state = expr_limit_state::infinite;
            found.error = 0.0L;
            found.value = Work( (values.back() > Work(0.0))
                                    ? std::numeric_limits<double>::infinity()
                                    : -std::numeric_limits<
                                          double>::infinity() );
        }

        return found;
    }

    // 2.4
    // expr_limit_agreed
    //   function: what two sides, _a and _b, come to together: the state of one
    // that has no value; their mean, where each is finite and they agree within
    // _tolerance of the greater of their magnitudes; their infinity, where both
    // are one of one sign; or that they differ.
    template<typename Work>
    expr_limit_side_found<Work>
    expr_limit_agreed(
        const expr_limit_side_found<Work>& _a,
        const expr_limit_side_found<Work>& _b,
        long double                        _tolerance
    )
    {
        typedef expr_work<Work>  work;
        typedef expr_limit_state state;

        expr_limit_side_found<Work> both = _a;

        // one with no value
        if ( (_a.state != state::finite) && (_a.state != state::infinite) )
        {
            return _a;
        }

        if ( (_b.state != state::finite) && (_b.state != state::infinite) )
        {
            return _b;
        }

        const long double scale = ( (_a.size > _b.size) ? _a.size : _b.size );
        const bool        alike = ( (_a.state == _b.state) &&
                                    ( (_a.value > Work(0.0)) ==
                                      (_b.value > Work(0.0)) ) );

        // two infinities, or two numbers
        if (_a.state == state::infinite)
        {
            both.state = ( (alike) ? state::infinite : state::differs );

            return both;
        }

        if ( (_b.state != state::finite) ||
             (!(work::size(_a.value - _b.value) <= _tolerance * scale)) )
        {
            both.state = state::differs;

            return both;
        }

        both.value = work::scaled(_a.value + _b.value, -1);
        both.error = ( (_a.error > _b.error) ? _a.error : _b.error );
        both.size  = scale;

        return both;
    }

    // 2.5
    // expr_limit_with
    //   function: the limit of _f as its variable nears _point, as _options
    // say, within _tolerance, an infinite point neared from the one side there
    // is, in 1/x.
    template<typename Work, typename Function>
    expr_limit_side_found<Work>
    expr_limit_with(
        Function&                 _f,
        const Work&               _point,
        const expr_limit_options& _options,
        long double               _tolerance
    )
    {
        typedef expr_work<Work> work;

        expr_limit_side_found<Work> sides[2];
        const double                step =
            static_cast<double>(_options.step);

        // a NaN: the arithmetic's own answer
        if (_point != _point)
        {
            sides[0].state = expr_limit_state::finite;
            sides[0].value = _point;

            return sides[0];
        }

        // an infinite point: the one side there is, in t = 1/x from above 0
        if (!work::finite(_point))
        {
            const Work sign( (_point > Work(0.0)) ? 1.0 : -1.0 );
            auto       g = [&_f, &sign](const Work& _t) -> Work
                           {
                               return _f(sign / _t);
                           };

            return expr_limit_from(g,
                                   Work( (step > 0.0) ? step : 0.125 ),
                                   _tolerance);
        }

        const long double at    = work::size(_point);
        const double      first =
            ( (step > 0.0)
                  ? step
                  : static_cast<double>( (at > 1.0L) ? at : 1.0L ) / 8.0 );

        // from above, then from below, as the side says
        for (int s = 0; s < 2; ++s)
        {
            const Work sign( (s == 0) ? 1.0 : -1.0 );
            auto       g = [&_f, &_point, &sign](const Work& _h) -> Work
                           {
                               return _f(_point + (sign * _h));
                           };

            if (_options.side != ( (s == 0) ? expr_limit_side::left
                                            : expr_limit_side::right ))
            {
                sides[s] = expr_limit_from(g, Work(first), _tolerance);
            }
        }

        // one side, or both
        if (_options.side != expr_limit_side::both)
        {
            return sides[ (_options.side == expr_limit_side::right) ? 0 : 1 ];
        }

        return expr_limit_agreed(sides[0], sides[1], _tolerance);
    }

NS_END  // internal
NS_END  // math
NS_END  // djinterp

#endif  // C++11, where the language is defined


#endif  // DJINTERP_MATH_EXPR_SUMMATION_METHOD_HPP
