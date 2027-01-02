/*******************************************************************************
* djinterp [math]                                                  summation.hpp
*
* Sums, products, infinite series, limits and Taylor polynomials of terms;
* roadmap Phase 4's third item, 4c.
*   A SUM OR PRODUCT binds an index variable to each integer from one bound
* to the other, and adds or multiplies the term's values there, the term
* compiled once for the type (program.hpp), as numeric.hpp's integrals are;
* a sum's additions are compensated by default (summation_options.hpp). AN
* INFINITE SERIES adds its terms from a bound on: by default Levin's
* u-transformation of its partial sums, the estimate of least change taken,
* beside a direct test that the tail the terms' ratio bounds is negligible;
* where neither settles within the tolerance, or its terms do not shrink,
* no_convergence. A LIMIT is found numerically: the term evaluated at steps
* halving towards the point, from either side or both, and Richardson's
* extrapolation of those values to the point; at an infinite point, in 1/x.
* Values that grow without bound give an infinity; sides that differ, or
* values that settle on none, no_convergence. A TAYLOR POLYNOMIAL is
* symbolic: the term's derivatives (derivative.hpp) at the point, each over
* its order's factorial, times the variable's distance from the point to
* that power, simplified.
*   ITS NAME. Until chunk 48 this header was series.hpp, the name of the
* compile-time language's calculus/series.hpp; it is named for what step 27
* fills it with, sums and products and the series and limits made of them
* (S400).
*   STEPS. Step 27 (4c), its first part, filled every entry, chunk 100. Its
* second part is these as calls in the language, sum(f, k, a, b) and the
* rest, each binding a variable of its own.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp, whose handle has a member for each:
*     m::parse("1 / k ^ 2").series<double>("k", 1)        // pi^2 / 6
*     m::parse("sin(x) / x").limit<double>("x", 0)        // 1
*     m::parse("exp(x)").taylor("x", m::expr_number(m::value(0)), 4)
*
* OPTIONS
* -------
*   The index's bounds, the limit's point and the Taylor order are
* arguments; the rest are summation_options.hpp's: a sum's summation, a
* series' method, most terms and tolerance, and a limit's side, first step
* and tolerance.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. cfg_expr.h's knobs give its
* options' defaults (summation_options.hpp). It compiles from C++11, as the
* run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/summation.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SUMS AND PRODUCTS
    -----------------
    1.  The summation
         1.  expr_compensated
    2.  The entries
         1.  expr_sum<Type>
         2.  expr_product<Type>
2.  INFINITE SERIES
    ---------------
    1.  The method
         1.  expr_levin_in
         2.  expr_series_in
    2.  The entry
         1.  expr_series<Type>
3.  LIMITS
    ------
    1.  The extrapolation
         1.  expr_limit_state
         2.  expr_limit_from
         3.  expr_limit_answer
    2.  The entry
         1.  expr_limit<Type>
4.  TAYLOR SERIES
    -------------
    1.  The symbolic entries
         1.  expr_taylor
*/

#ifndef DJINTERP_MATH_EXPR_SUMMATION_HPP
#define DJINTERP_MATH_EXPR_SUMMATION_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cmath>    // std::fabs, std::pow
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../c/core/math_common.h"     // dj_math_imax
#include "../math_common.hpp"             // NS_MATH
#include "../value.hpp"                   // value
#include "./derivative.hpp"               // expr_derivative
#include "./domain.hpp"                   // expr_declarations
#include "./evaluate.hpp"                 // expr_bindings
#include "./expr_common.hpp"              // expr_result, expr_floating
#include "./numeric.hpp"                  // expr_numeric_function_of
#include "./operator.hpp"                 // expr_op, expr_op_kind
#include "./simplify.hpp"                 // expr_simplify
#include "./substitute.hpp"               // expr_substitute
#include "./summation_options.hpp"        // expr_sum_options, ...
#include "./term.hpp"                     // expr_term


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  SUMS AND PRODUCTS
//==============================================================================

// 1.1    The summation
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.1.1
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

NS_END  // internal

// 1.2    The entries
//------------------------------------------------------------------------------
// 1.2.1
// expr_sum<Type>
/**
 * @brief The sum of a term over an index from one integer to another, in
 *        float, double or long double.
 *
 * @param[in] _term      the term summed.
 * @param[in] _index     the index variable's name; a binding of it is
 *                       passed over.
 * @param[in] _from      the first value of the index.
 * @param[in] _to        the last value of the index; no term where it is
 *                       below _from.
 * @param[in] _bindings  the values of the term's other variables.
 * @param[in] _options   the summation, compensated by default.
 * @return the sum, 0 for no term, a NaN or an infinity where a term is one;
 *         or the compiled term's error, or unbound_variable for another
 *         variable no binding gives.
 */
template<typename Type>
D_NODISCARD expr_result<Type>
expr_sum(
    const expr_term&        _term,
    const std::string&      _index,
    dj_math_imax            _from,
    dj_math_imax            _to,
    const expr_bindings&    _bindings = expr_bindings(),
    const expr_sum_options& _options  = expr_sum_options()
)
{
    D_STATIC_ASSERT(internal::expr_floating<Type>::value,
                    "expr_sum<Type>: Type is float, double or long double.");

    expr_result<internal::expr_numeric_function<Type> > made =
        internal::expr_numeric_function_of<Type>(_term,
                                                 _index,
                                                 _bindings);

    // the term's error, or an unbound variable's
    if (made.is_err())
    {
        return err<Type, expr_error>(made.error());
    }

    internal::expr_numeric_function<Type> f = made.value();
    internal::expr_compensated<Type>      sum(
        _options.summation == expr_summation::compensated);

    // each index from _from to _to, the last checked before it is passed
    for (dj_math_imax k = _from; _from <= _to; ++k)
    {
        sum.add(f(static_cast<Type>(k)));

        if (k == _to)
        {
            break;
        }
    }

    return ok<Type, expr_error>(sum.total());
}

// 1.2.2
// expr_product<Type>
/**
 * @brief The product of a term over an index from one integer to another,
 *        in float, double or long double.
 *
 * @param[in] _term      the term multiplied.
 * @param[in] _index     the index variable's name; a binding of it is
 *                       passed over.
 * @param[in] _from      the first value of the index.
 * @param[in] _to        the last value of the index; no term where it is
 *                       below _from.
 * @param[in] _bindings  the values of the term's other variables.
 * @return the product, 1 for no term, as the type's multiplications give
 *         it; or the compiled term's error, or unbound_variable for another
 *         variable no binding gives.
 */
template<typename Type>
D_NODISCARD expr_result<Type>
expr_product(
    const expr_term&     _term,
    const std::string&   _index,
    dj_math_imax         _from,
    dj_math_imax         _to,
    const expr_bindings& _bindings = expr_bindings()
)
{
    D_STATIC_ASSERT(internal::expr_floating<Type>::value,
                    "expr_product<Type>: Type is float, double or long "
                    "double.");

    expr_result<internal::expr_numeric_function<Type> > made =
        internal::expr_numeric_function_of<Type>(_term,
                                                 _index,
                                                 _bindings);

    // the term's error, or an unbound variable's
    if (made.is_err())
    {
        return err<Type, expr_error>(made.error());
    }

    internal::expr_numeric_function<Type> f       = made.value();
    Type                                  product = Type(1.0);

    // each index from _from to _to, the last checked before it is passed
    for (dj_math_imax k = _from; _from <= _to; ++k)
    {
        product *= f(static_cast<Type>(k));

        if (k == _to)
        {
            break;
        }
    }

    return ok<Type, expr_error>(product);
}


//==============================================================================
// 2.  INFINITE SERIES
//==============================================================================

// 2.1    The method
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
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

    // 2.1.2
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

NS_END  // internal

// 2.2    The entry
//------------------------------------------------------------------------------
// 2.2.1
// expr_series<Type>
/**
 * @brief The sum of an infinite series, a term over an index from an
 *        integer on, in float, double or long double.
 *
 * @param[in] _term      the series' term.
 * @param[in] _index     the index variable's name; a binding of it is
 *                       passed over.
 * @param[in] _from      the first value of the index.
 * @param[in] _bindings  the values of the term's other variables.
 * @param[in] _options   the method, Levin's by default; the most terms;
 *                       and the relative tolerance, 0 for 2^(-digits / 2).
 * @return the series' sum, a NaN or an infinity where a term is one; or
 *         no_convergence where it does not settle within the tolerance in
 *         the terms, or the compiled term's error, or unbound_variable for
 *         another variable no binding gives.
 */
template<typename Type>
D_NODISCARD expr_result<Type>
expr_series(
    const expr_term&           _term,
    const std::string&         _index,
    dj_math_imax               _from,
    const expr_bindings&       _bindings = expr_bindings(),
    const expr_series_options& _options  = expr_series_options()
)
{
    D_STATIC_ASSERT(internal::expr_floating<Type>::value,
                    "expr_series<Type>: Type is float, double or long "
                    "double.");

    expr_result<internal::expr_numeric_function<Type> > made =
        internal::expr_numeric_function_of<Type>(_term,
                                                 _index,
                                                 _bindings);

    // the term's error, or an unbound variable's
    if (made.is_err())
    {
        return err<Type, expr_error>(made.error());
    }

    internal::expr_numeric_function<Type> f         = made.value();
    const std::size_t                     terms     =
        ( (_options.terms < 1) ? 1 : _options.terms );
    const Type                            tolerance =
        ( (_options.tolerance > 0.0L)
              ? static_cast<Type>(_options.tolerance)
              : std::pow(Type(2.0),
                         -static_cast<Type>(
                             std::numeric_limits<Type>::digits) /
                             Type(2.0)) );
    Type                                  answer    = Type(0.0);

    // the sum did not settle in its terms
    if (!internal::expr_series_in(f,
                                  _from,
                                  _options.method,
                                  terms,
                                  tolerance,
                                  answer))
    {
        return err<Type, expr_error>(
            expr_error(expr_status::no_convergence,
                       expr_no_offset,
                       "expr_series<Type>: the series did not converge "
                       "in " + std::to_string(terms) + " terms"));
    }

    return ok<Type, expr_error>(answer);
}


//==============================================================================
// 3.  LIMITS
//==============================================================================

// 3.1    The extrapolation
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.1.1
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

    // 3.1.2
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

    // 3.1.3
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

NS_END  // internal

// 3.2    The entry
//------------------------------------------------------------------------------
// 3.2.1
// expr_limit<Type>
/**
 * @brief The limit of a term as a variable nears a point, numerically, in
 *        float, double or long double.
 *
 * @param[in] _term      the term.
 * @param[in] _variable  the variable; a binding of it is passed over.
 * @param[in] _point     the point it nears; an infinity is neared from the
 *                       one side there is, in 1/x.
 * @param[in] _bindings  the values of the term's other variables.
 * @param[in] _options   the side, both by default; the first step; and the
 *                       relative tolerance, 0 for 2^(-digits / 2).
 * @return the limit, an infinity where the values grow without bound, a NaN
 *         where the point is one; or no_convergence where the values
 *         settle on none, the two sides differ, or a value on the way is
 *         not finite, or the compiled term's error, or unbound_variable
 *         for another variable no binding gives.
 */
template<typename Type>
D_NODISCARD expr_result<Type>
expr_limit(
    const expr_term&          _term,
    const std::string&        _variable,
    Type                      _point,
    const expr_bindings&      _bindings = expr_bindings(),
    const expr_limit_options& _options  = expr_limit_options()
)
{
    D_STATIC_ASSERT(internal::expr_floating<Type>::value,
                    "expr_limit<Type>: Type is float, double or long "
                    "double.");

    typedef internal::expr_limit_state state;

    expr_result<internal::expr_numeric_function<Type> > made =
        internal::expr_numeric_function_of<Type>(_term,
                                                 _variable,
                                                 _bindings);

    // the term's error, or an unbound variable's
    if (made.is_err())
    {
        return err<Type, expr_error>(made.error());
    }

    internal::expr_numeric_function<Type> f         = made.value();
    const Type                            largest   =
        std::numeric_limits<Type>::max();
    const Type                            tolerance =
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
        const Type sign  = ( (_point > Type(0.0)) ? Type(1.0) : Type(-1.0) );
        const Type first = ( (_options.step > 0.0L)
                                 ? static_cast<Type>(_options.step)
                                 : Type(0.125) );
        auto       g     = [&f, sign](Type _t) { return f(sign / _t); };

        reached[0] = internal::expr_limit_from(g,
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
            auto       g    = [&f, &_point, sign](Type _h)
                              {
                                  return f(_point + sign * _h);
                              };

            if ( (_options.side == expr_limit_side::both)                   ||
                 ( (s == 0) && (_options.side == expr_limit_side::right) )  ||
                 ( (s == 1) && (_options.side == expr_limit_side::left) ) )
            {
                reached[s] = internal::expr_limit_from(g,
                                                       first,
                                                       tolerance,
                                                       answer[s],
                                                       size[s]);
                taken[s]   = true;
            }
        }
    }

    return internal::expr_limit_answer(reached,
                                       taken,
                                       answer,
                                       size,
                                       tolerance,
                                       _variable);
}


//==============================================================================
// 4.  TAYLOR SERIES
//==============================================================================

// 4.1    The symbolic entries
//------------------------------------------------------------------------------
// 4.1.1
// expr_taylor
/**
 * @brief The Taylor polynomial of a term in a variable about a point, its
 *        variables' domains as declared.
 *
 * @param[in] _term      the term.
 * @param[in] _variable  the variable.
 * @param[in] _point     the point, a term.
 * @param[in] _order     the polynomial's degree.
 * @param[in] _declared  the declared domains of the term's variables.
 * @return the polynomial, the sum over k to _order of the kth derivative at
 *         _point over k!, times (_variable - _point)^k, simplified; each
 *         factorial exact while it is an integer of the value layer, to
 *         20!; or missing_operand for a term or point made by default,
 *         not_differentiable where a derivative of no variable left has no
 *         value at the point, or an error the derivative gives.
 */
D_NODISCARD inline expr_result<expr_term>
expr_taylor(
    const expr_term&         _term,
    const std::string&       _variable,
    const expr_term&         _point,
    unsigned                 _order,
    const expr_declarations& _declared
)
{
    // a term or a point made by default
    if ( (_term.empty()) || (_point.empty()) )
    {
        return err<expr_term, expr_error>(
            expr_error(expr_status::missing_operand,
                       expr_no_offset,
                       "expr_taylor: a term or a point made by default, "
                       "with none"));
    }

    const expr_term distance =
        expr_simplify(expr_application(expr_op(expr_op_kind::sub),
                                       expr_variable(_variable),
                                       _point),
                      _declared);
    expr_term       current  = _term;
    expr_term       sum;
    value           factorial(1);

    for (unsigned k = 0; k <= _order; ++k)
    {
        // the kth derivative, from the one before
        if (k > 0)
        {
            const expr_result<expr_term> next =
                expr_derivative(current, _variable, _declared);

            if (next.is_err())
            {
                return err<expr_term, expr_error>(next.error());
            }

            current   = next.value();
            factorial = factorial * value(static_cast<dj_math_imax>(k));
        }

        const expr_term at    =
            expr_simplify(expr_substitute(current, _variable, _point),
                          _declared);

        // a coefficient of no variable whose value is an error: a pole, or
        // 0 / 0, where the derivative has no value
        if (expr_variables(at).empty())
        {
            const expr_result<value> worth  = expr_evaluate(at,
                                                            expr_bindings(),
                                                            expr_context());
            dj_math_value_error      code   = dj_math_value_error();
            const bool               failed =
                ( (worth.is_err()) || (worth.value().to(code)) );

            if (failed)
            {
                return err<expr_term, expr_error>(
                    expr_error(expr_status::not_differentiable,
                               expr_no_offset,
                               "expr_taylor: the term's derivative of order " +
                                   std::to_string(k) + " in " + _variable +
                                   " has no value at the point"));
            }
        }

        const expr_term power =
            (k == 0)
                ? expr_number(value(1))
                : (k == 1)
                      ? distance
                      : expr_application(
                            expr_op(expr_op_kind::pow),
                            distance,
                            expr_number(value(static_cast<dj_math_imax>(
                                k))));
        const expr_term piece =
            expr_application(expr_op(expr_op_kind::mul),
                             expr_application(expr_op(expr_op_kind::div),
                                              at,
                                              expr_number(factorial)),
                             power);

        sum = ( (k == 0)
                    ? piece
                    : expr_application(expr_op(expr_op_kind::add),
                                       sum,
                                       piece) );
    }

    return ok<expr_term, expr_error>(expr_simplify(sum, _declared));
}

/**
 * @brief The Taylor polynomial of a term in a variable about a point, no
 *        domain declared.
 *
 * @param[in] _term      the term.
 * @param[in] _variable  the variable.
 * @param[in] _point     the point, a term.
 * @param[in] _order     the polynomial's degree.
 * @return as the entry taking declarations gives it.
 */
D_NODISCARD inline expr_result<expr_term>
expr_taylor(
    const expr_term&   _term,
    const std::string& _variable,
    const expr_term&   _point,
    unsigned           _order
)
{
    return expr_taylor(_term,
                       _variable,
                       _point,
                       _order,
                       expr_declarations());
}

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_SUMMATION_HPP
