/*******************************************************************************
* djinterp [math]                                           summation_method.hpp
*
* How sums and limits are computed in a floating-point type, of any function
* of a point in it: the methods beneath summation.hpp's entries and beneath
* the calls of a text (binder.hpp), which run them on a compiled body
* (program.hpp), so that both give one answer. An infinite series' methods
* are series_method.hpp's.
*   A SUM adds its terms plainly, or compensated, as the sum of two numbers of
* the type. A LIMIT is found by Richardson's extrapolation of the values at
* steps halving towards the point, from either side or both.
* summation.hpp's banner says what each gives, and summation_options.hpp
* what each may be asked.
*   A METHOD takes its function by reference, as an object called at a point
* of the type and answering in the type, and names nothing of the language's
* terms.
*   STEPS. Step 27 (4c), its first part, wrote the methods, in
* summation.hpp; its second part moved them here, below the folds; its
* third the series' to a header of their own, and made a compensated sum
* one of two numbers.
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
*   None: no knob of its own changes it. It compiles from C++11, as the run-time
* language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/summation_method.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SUMS
    ----
    1.  expr_compensated
    2.  expr_index_in
2.  LIMITS
    ------
    1.  expr_limit_state
    2.  expr_limit_from
    3.  expr_limit_answer
    4.  expr_limit_with
*/

#ifndef DJINTERP_MATH_EXPR_SUMMATION_METHOD_HPP
#define DJINTERP_MATH_EXPR_SUMMATION_METHOD_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cmath>    // std::fabs, std::floor, std::ldexp, std::pow
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../c/core/math_common.h"     // dj_math_imax
#include "../math_common.hpp"             // NS_MATH
#include "./expr_common.hpp"              // expr_result, expr_error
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
    // expr_compensated
    //   struct: a running sum in Type, plain or compensated: the sum and its
    // error, two numbers of Type normalized at each term, so that the error
    // is added to exactly while it is below the sum's last place, however
    // many terms there are, where Neumaier's grows with them. A sum that is
    // not finite is its own total, with no error.
    template<typename Type>
    struct expr_compensated
    {
        Type sum;
        Type error;
        bool compensated;

        explicit expr_compensated(
            bool _compensated
        )
            : sum(Type(0.0)),
              error(Type(0.0)),
              compensated(_compensated)
        {}

        void
        add(
            Type _term
        )
        {
            const Type next = sum + _term;

            // plainly, or past the type's range
            if ( (!compensated) ||
                 (!expr_work<Type>::finite(next)) )
            {
                sum   = next;
                error = Type(0.0);

                return;
            }

            // the addition's error, Knuth's, and the error so far
            const Type part = next - sum;
            const Type lost = ((sum - (next - part)) + (_term - part)) +
                              error;

            sum   = next + lost;
            error = lost - (sum - next);

            return;
        }

        Type
        total() const
        {
            return (sum + error);
        }
    };

    // 1.2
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
    //   enum: what one side of a limit came to: a finite value; an
    // infinity, the values growing without bound; values that settle on
    // none; or a value that is not finite on the way.
    enum class expr_limit_state
    {
        finite,
        infinite,
        unsettled,
        not_finite
    };

    // 2.2
    // expr_limit_from
    //   function: the limit of _g(h) as h falls to 0 from _first, halving:
    // Neville's table of the values, extrapolated to 0 in h as Richardson's
    // is, its entry of least error estimate taken, until the error grows
    // past twice the least, 20 values at most; finite where that error is
    // within _tolerance of the greater of the answer and the table's
    // values' magnitude. Otherwise, with 12 values at least, infinite where
    // each of the last six is at least 1.5 times the one before, of one
    // sign. _answer, the limit; _size, the table's values' greatest
    // magnitude.
    template<typename Type, typename Function>
    expr_limit_state
    expr_limit_from(
        Function& _g,
        Type      _first,
        Type      _tolerance,
        Type&     _answer,
        Type&     _size
    )
    {
        const std::size_t levels  = 20;
        const Type        largest = std::numeric_limits<Type>::max();
        std::vector<Type> values;
        std::vector<Type> prev;
        std::vector<Type> row;
        Type              error   = largest;
        Type              h       = _first;
        bool              stopped = false;

        _answer = Type(0.0);
        _size   = Type(0.0);

        for (std::size_t i = 0; i < levels; ++i, h *= Type(0.5))
        {
            const Type y = _g(h);

            // a NaN or an infinity on the way
            if (!(std::fabs(y) <= largest))
            {
                return expr_limit_state::not_finite;
            }

            values.push_back(y);

            // Neville's table, while its error estimates still fall
            if (!stopped)
            {
                _size = ( (std::fabs(y) > _size) ? std::fabs(y) : _size );
                row.assign(i + 1, Type(0.0));
                row[0] = y;

                // the first value: no extrapolation yet
                if (i == 0)
                {
                    _answer = y;
                    prev    = row;

                    continue;
                }

                Type factor = Type(1.0);

                for (std::size_t j = 1; j <= i; ++j)
                {
                    factor *= Type(2.0);
                    row[j]  = row[j - 1] +
                              (row[j - 1] - prev[j - 1]) /
                                  (factor - Type(1.0));

                    const Type left  = std::fabs(row[j] - row[j - 1]);
                    const Type right = std::fabs(row[j] - prev[j - 1]);
                    const Type guess = ( (left > right) ? left : right );

                    if (guess <= error)
                    {
                        error   = guess;
                        _answer = row[j];
                    }
                }

                stopped = ( (i >= 3)                                    &&
                            (std::fabs(row[i] - prev[i - 1]) >=
                                 Type(2.0) * error) );
                prev    = row;

                // settled within the tolerance: no more values needed
                if (stopped)
                {
                    const Type scale = ( (std::fabs(_answer) > _size)
                                             ? std::fabs(_answer)
                                             : _size );

                    if (error <= _tolerance * scale)
                    {
                        return expr_limit_state::finite;
                    }
                }
            }
            else if (values.size() >= 12)
            {
                break;
            }
        }

        const Type scale = ( (std::fabs(_answer) > _size)
                                 ? std::fabs(_answer)
                                 : _size );

        // within the tolerance at the last value
        if (error <= _tolerance * scale)
        {
            return expr_limit_state::finite;
        }

        const std::size_t count = values.size();
        bool              grows = (count >= 7);

        // each of the last six at least 1.5 times the one before, one sign
        for (std::size_t j = count - 6; ( (grows) && (j < count) ); ++j)
        {
            grows = ( (values[j] * values[j - 1] > Type(0.0))  &&
                      (std::fabs(values[j]) >=
                           Type(1.5) * std::fabs(values[j - 1])) );
        }

        if (grows)
        {
            _answer = ( (values[count - 1] > Type(0.0))
                            ? std::numeric_limits<Type>::infinity()
                            : -std::numeric_limits<Type>::infinity() );

            return expr_limit_state::infinite;
        }

        return expr_limit_state::unsettled;
    }

    // 2.3
    // expr_limit_answer
    //   function: the limit the sides taken came to: a side whose value on
    // the way is not finite, or whose values settle on none, no_convergence;
    // one side, its value; both, their mean where each is finite and they
    // agree within _tolerance of the greater of the values' magnitudes, or
    // their infinity where both are one of one sign, else no_convergence.
    // The sides are [0] above the point, [1] below it.
    template<typename Type>
    expr_result<Type>
    expr_limit_answer(
        const expr_limit_state _reached[2],
        const bool             _taken[2],
        const Type             _answer[2],
        const Type             _size[2],
        Type                   _tolerance,
        const std::string&     _variable
    )
    {
        typedef expr_limit_state state;

        const std::string who = "expr_limit<Type>: ";

        // each side taken: a value that is not finite, or none settled on
        for (int s = 0; s < 2; ++s)
        {
            const std::string where = ( (s == 0) ? "above" : "below" );

            if ( (_taken[s]) && (_reached[s] == state::not_finite) )
            {
                return err<Type, expr_error>(
                    expr_error(expr_status::no_convergence,
                               expr_no_offset,
                               who + "the term is not finite " + where +
                                   " the point, as " + _variable +
                                   " nears it"));
            }

            if ( (_taken[s]) && (_reached[s] == state::unsettled) )
            {
                return err<Type, expr_error>(
                    expr_error(expr_status::no_convergence,
                               expr_no_offset,
                               who + "the values settle on none as " +
                                   _variable + " nears the point from " +
                                   where));
            }
        }

        // one side
        if (!(_taken[0] && _taken[1]))
        {
            return ok<Type, expr_error>( (_taken[0]) ? _answer[0]
                                                     : _answer[1] );
        }

        const Type gap   = std::fabs(_answer[0] - _answer[1]);
        Type       scale = ( (_size[0] > _size[1]) ? _size[0] : _size[1] );

        scale = ( (std::fabs(_answer[0]) > scale) ? std::fabs(_answer[0])
                                                  : scale );

        // both infinite, of one sign; or both finite and within the
        // tolerance
        if ( ( (_reached[0] == state::infinite)  &&
               (_reached[1] == state::infinite)  &&
               (_answer[0] == _answer[1]) )                 ||
             ( (_reached[0] == state::finite)  &&
               (_reached[1] == state::finite)  &&
               (gap <= _tolerance * scale) ) )
        {
            return ok<Type, expr_error>(
                (_reached[0] == state::infinite)
                    ? _answer[0]
                    : Type(0.5) * (_answer[0] + _answer[1]));
        }

        return err<Type, expr_error>(
            expr_error(expr_status::no_convergence,
                       expr_no_offset,
                       who + "the limits from below and above differ"));
    }

    // 2.4
    // expr_limit_with
    //   function: the limit of _f as _variable nears _point, as _options say,
    // an infinite point neared from the one side there is, in 1/x; or
    // no_convergence.
    template<typename Type, typename Function>
    expr_result<Type>
    expr_limit_with(
        Function&                 _f,
        Type                      _point,
        const expr_limit_options& _options,
        const std::string&        _variable
    )
    {
        typedef expr_limit_state state;

        const Type largest   = std::numeric_limits<Type>::max();
        const Type tolerance =
            ( (_options.tolerance > 0.0L)
                  ? static_cast<Type>(_options.tolerance)
                  : std::pow(Type(2.0),
                             -static_cast<Type>(
                                 std::numeric_limits<Type>::digits) /
                                 Type(2.0)) );

        // a NaN: the arithmetic's own answer
        if (!(_point == _point))
        {
            return ok<Type, expr_error>(_point);
        }

        Type  answer[2]  = { Type(0.0), Type(0.0) };
        Type  size[2]    = { Type(0.0), Type(0.0) };
        state reached[2] = { state::unsettled, state::unsettled };
        bool  taken[2]   = { false, false };

        // an infinite point: the one side there is, in t = 1/x from above 0
        if (!(std::fabs(_point) <= largest))
        {
            const Type sign  = ( (_point > Type(0.0)) ? Type(1.0)
                                                      : Type(-1.0) );
            const Type first = ( (_options.step > 0.0L)
                                     ? static_cast<Type>(_options.step)
                                     : Type(0.125) );
            auto       g     = [&_f, sign](Type _t)
                               {
                                   return _f(sign / _t);
                               };

            reached[0] = expr_limit_from(g,
                                         first,
                                         tolerance,
                                         answer[0],
                                         size[0]);
            taken[0]   = true;
        }
        else
        {
            const Type scale = ( (std::fabs(_point) > Type(1.0))
                                     ? std::fabs(_point)
                                     : Type(1.0) );
            const Type first = ( (_options.step > 0.0L)
                                     ? static_cast<Type>(_options.step)
                                     : scale / Type(8.0) );

            // from above, then from below, as the side says
            for (int s = 0; s < 2; ++s)
            {
                const Type sign = ( (s == 0) ? Type(1.0) : Type(-1.0) );
                auto       g    = [&_f, &_point, sign](Type _h)
                                  {
                                      return _f(_point + sign * _h);
                                  };

                if ( (_options.side == expr_limit_side::both)       ||
                     ( (s == 0) &&
                       (_options.side == expr_limit_side::right) )  ||
                     ( (s == 1) &&
                       (_options.side == expr_limit_side::left) ) )
                {
                    reached[s] = expr_limit_from(g,
                                                 first,
                                                 tolerance,
                                                 answer[s],
                                                 size[s]);
                    taken[s]   = true;
                }
            }
        }

        return expr_limit_answer(reached,
                                 taken,
                                 answer,
                                 size,
                                 tolerance,
                                 _variable);
    }

NS_END  // internal
NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_SUMMATION_METHOD_HPP
