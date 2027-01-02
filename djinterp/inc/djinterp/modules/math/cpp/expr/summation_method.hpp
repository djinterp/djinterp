/*******************************************************************************
* djinterp [math]                                           summation_method.hpp
*
* How sums, infinite series and limits are computed in a floating-point type,
* of any function of a point in it: the methods beneath summation.hpp's
* entries and beneath the calls of a text (binder.hpp), which run them on a
* compiled body (program.hpp), so that both give one answer.
*   A SUM adds its terms plainly or with Neumaier's compensation. AN INFINITE
* SERIES is summed by Levin's u-transformation of its partial sums, a direct
* test of its tail beside it, or by that test alone. A LIMIT is found by
* Richardson's extrapolation of the values at steps halving towards the
* point, from either side or both. summation.hpp's banner says what each
* gives, and summation_options.hpp what each may be asked.
*   A METHOD takes its function by reference, as an object called at a point
* of the type and answering in the type, and names nothing of the language's
* terms.
*   STEPS. Step 27 (4c), its first part, wrote the methods, in
* summation.hpp; its second part moved them here, below the folds.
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
2.  INFINITE SERIES
    ---------------
    1.  expr_levin_in
    2.  expr_series_in
    3.  expr_series_with
3.  LIMITS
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
#include "./summation_options.hpp"        // expr_series_options, ...


NS_DJINTERP
NS_MATH
NS_INTERNAL


//==============================================================================
// 1.  SUMS
//==============================================================================

    // 1.1
    // expr_compensated
    //   struct: a running sum in Type, plain or Neumaier's compensated: each
    // addition's rounding error kept apart, and added back in total(). A sum
    // that is not finite is its own total, the error not added.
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

            // the error of the addition, as Neumaier keeps it
            if (compensated)
            {
                error += ( (std::fabs(sum) >= std::fabs(_term))
                               ? (sum - next) + _term
                               : (_term - next) + sum );
            }

            sum = next;

            return;
        }

        Type
        total() const
        {
            return ( (std::fabs(sum) <= std::numeric_limits<Type>::max())
                         ? sum + error
                         : sum );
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


//==============================================================================
// 2.  INFINITE SERIES
//==============================================================================

    // 2.1
    // expr_levin_in
    //   function: Levin's u-transformation, beta 1, of the partial sums
    // _sums, their weights _weights (each the term times its place from 1):
    // with k the last place from 0, the sum over j of (-1)^j C(k, j)
    // ((1 + j) / (1 + k))^(k - 1) S_j / w_j, over the same sum of 1 / w_j.
    template<typename Type>
    Type
    expr_levin_in(
        const std::vector<Type>& _sums,
        const std::vector<Type>& _weights
    )
    {
        const std::size_t k           = _sums.size() - 1;
        Type              numerator   = Type(0.0);
        Type              denominator = Type(0.0);
        Type              binomial    = Type(1.0);

        for (std::size_t j = 0; j <= k; ++j)
        {
            // C(k, j), from C(k, j - 1)
            if (j > 0)
            {
                binomial = binomial * static_cast<Type>(k - j + 1) /
                           static_cast<Type>(j);
            }

            const Type ratio = std::pow(static_cast<Type>(1 + j) /
                                            static_cast<Type>(1 + k),
                                        static_cast<Type>(k) - Type(1.0));
            const Type c     = ( (j % 2 != 0) ? -binomial : binomial ) *
                               ratio / _weights[j];

            numerator   += c * _sums[j];
            denominator += c;
        }

        return numerator / denominator;
    }

    // 2.2
    // expr_series_in
    //   function: the sum of _f from the index _from on, by _method, at
    // most _terms terms, within _tolerance, into _answer; false where it
    // does not settle. A term that is not finite ends it, the sum so far
    // with it the answer. The direct test: the tail the ratio of two terms
    // bounds, |a| r / (1 - r) where r is below 1, within the type's epsilon
    // of the sum four terms in a row ends it; within _tolerance, four in a
    // row at the last term, the sum is taken. Levin's, beside it: the
    // estimate of the 2nd to the 31st terms not 0 whose change from the one
    // before is least, until it changes by no more than twice the epsilon,
    // or six estimates pass without a smaller change; taken where that
    // change is within _tolerance and the terms shrink, the last smaller
    // than the middle one. 64 terms that are 0 in a row end the sum too.
    template<typename Type, typename Function>
    bool
    expr_series_in(
        Function&          _f,
        dj_math_imax       _from,
        expr_series_method _method,
        std::size_t        _terms,
        Type               _tolerance,
        Type&              _answer
    )
    {
        const Type          epsilon  = std::numeric_limits<Type>::epsilon();
        const Type          largest  = std::numeric_limits<Type>::max();
        const std::size_t   order    = 30;
        expr_compensated<Type> sum(true);
        std::vector<Type>   sums;
        std::vector<Type>   weights;
        std::vector<Type>   terms;
        Type                last     = Type(0.0);
        Type                previous = Type(0.0);
        Type                best     = Type(0.0);
        Type                least    = largest;
        std::size_t         best_k   = 0;
        std::size_t         settled  = 0;
        std::size_t         within   = 0;
        std::size_t         zeros    = 0;
        bool                levin    = (_method == expr_series_method::levin);
        dj_math_imax        k        = _from;

        for (std::size_t n = 0; n < _terms; ++n, ++k)
        {
            const Type term = _f(static_cast<Type>(k));

            // a NaN or an infinity: the arithmetic's own answer
            if (!(std::fabs(term) <= largest))
            {
                _answer = sum.total() + term;

                return true;
            }

            sum.add(term);

            const Type total = sum.total();

            // a run of terms that are 0
            if (term == Type(0.0))
            {
                if (++zeros >= 64)
                {
                    _answer = total;

                    return true;
                }

                continue;
            }

            zeros = 0;

            // the direct test: the tail the last two terms' ratio bounds
            if (last != Type(0.0))
            {
                const Type ratio = std::fabs(term) / std::fabs(last);
                const Type tail  = ( (ratio < Type(1.0))
                                         ? std::fabs(term) * ratio /
                                               (Type(1.0) - ratio)
                                         : largest );

                settled = ( (tail <= epsilon * std::fabs(total))
                                ? settled + 1
                                : 0 );
                within  = ( (tail <= _tolerance * std::fabs(total))
                                ? within + 1
                                : 0 );

                if (settled >= 4)
                {
                    _answer = total;

                    return true;
                }
            }

            last = term;

            // Levin's, while its estimates still improve
            if (levin)
            {
                sums.push_back(total);
                weights.push_back(static_cast<Type>(sums.size()) * term);
                terms.push_back(term);

                const std::size_t place = sums.size() - 1;

                // one partial sum: no estimate yet
                if (place == 0)
                {
                    previous = total;

                    continue;
                }

                const Type estimate = expr_levin_in(sums, weights);
                bool       done     = !(std::fabs(estimate) <= largest);

                if (!done)
                {
                    const Type change = std::fabs(estimate - previous);

                    if (change <= least)
                    {
                        least  = change;
                        best   = estimate;
                        best_k = place;
                    }

                    previous = estimate;
                    done     = ( (change <= Type(2.0) * epsilon *
                                                std::fabs(estimate))  ||
                                 (place >= best_k + 6)                ||
                                 (place >= order) );
                }

                // the best estimate taken, where it settled and the terms
                // shrink
                if (done)
                {
                    const Type middle = std::fabs(terms[terms.size() / 2]);

                    levin = false;

                    if ( (terms.size() > 2)                  &&
                         (std::fabs(terms.back()) < middle)  &&
                         (least <= _tolerance * std::fabs(best)) )
                    {
                        _answer = best;

                        return true;
                    }
                }
            }
        }

        // the terms spent while Levin's still improved: its best, where
        // it is taken as above
        if ( (levin)                                   &&
             (terms.size() > 2)                        &&
             (std::fabs(terms.back()) <
                  std::fabs(terms[terms.size() / 2]))  &&
             (least <= _tolerance * std::fabs(best)) )
        {
            _answer = best;

            return true;
        }

        _answer = sum.total();

        return (within >= 4);
    }

    // 2.3
    // expr_series_with
    //   function: the sum of _f from the index _from on, as _options say, its
    // tolerance 2^(-digits / 2) of the type where they give none, into
    // _answer; false where it does not settle in its terms.
    template<typename Type, typename Function>
    bool
    expr_series_with(
        Function&                  _f,
        dj_math_imax               _from,
        const expr_series_options& _options,
        Type&                      _answer
    )
    {
        const std::size_t terms     = ( (_options.terms < 1)
                                            ? 1
                                            : _options.terms );
        const Type        tolerance =
            ( (_options.tolerance > 0.0L)
                  ? static_cast<Type>(_options.tolerance)
                  : std::pow(Type(2.0),
                             -static_cast<Type>(
                                 std::numeric_limits<Type>::digits) /
                                 Type(2.0)) );

        return expr_series_in(_f,
                              _from,
                              _options.method,
                              terms,
                              tolerance,
                              _answer);
    }


//==============================================================================
// 3.  LIMITS
//==============================================================================

    // 3.1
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

    // 3.2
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

    // 3.3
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

    // 3.4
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
