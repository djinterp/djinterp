/*******************************************************************************
* djinterp [math]                                              series_method.hpp
*
* How an infinite series is summed, of any function of a whole number, in a
* working type: float, double, long double or a pair of doubles (pair.hpp),
* wider than the answer's by default, so that a method's cancellation is
* spent on digits the answer does not have.
*   THE DIRECT SUM comes first, 96 terms of it, and is the answer where the
* tail the terms' ratio bounds is below the answer's last place, as it is for
* 1 / k!, e^-20's series among them.
*   THE METHODS follow where it is not, each with an estimate of its own error,
* the least of which is the answer:
*   - CONDENSED: of terms of one sign, van Wijngaarden's: the alternating
* series of the sums over i of 2^i f(2^i j), j = 1, 2, 3, ..., each by
* Wynn's or Levin's. It reads terms far out, to the 2^64th, and where they
* need it to the 2^448th, and so tells
* 1 / k^1.01, which converges, from 1 / k, which does not. Where the terms
* fall faster than 1 / k^1.1 there, Levin's of the first is tried before it;
* where they do not, and it has no answer, no other method is asked.
*   - ALTERNATING: of terms whose signs alternate, Cohen, Villegas and
* Zagier's rule, some 5.8 times nearer for each term.
*   - LEVIN: Levin's u-transformation of the partial sums, of blocks of 1, 2,
* 3, 4 and 6 terms, for signs of such a period, from the 1st, the 9th and
* the 25th term.
*   - EPSILON: Wynn's epsilon algorithm on the partial sums, and on every
* 2nd, 4th, 8th ... of them, for terms that swing, slowly too, to 8,192
* terms; its error the difference of two.
*   - DIRECT: the terms added on, while the rate they shrink at promises an
* end within the most terms.
*   WHAT IS REFUSED. A series whose terms do not shrink, its last quarter of
* those read against its second, or far out; and an estimate beyond the
* tolerance. A method that sums a divergent series, as some of these sum 1 -
* 1 + 1 - 1 ..., is not believed; nor is a sum of terms of one sign that is
* below its own partial sums. No numeric method can know that a series
* converges: one whose first 96 terms, and those far out, tell nothing of the
* rest is summed wrongly by each.
*   STEPS. Step 27 (4c), its third part, a series' accuracy, made this header
* of what was summation_method.hpp's expr_series_in.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp, whose series and folds call it.
*
* OPTIONS
* -------
*   summation_options.hpp's expr_series_options.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it is the language's own source's alone, and empty for a program.
* It compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/series_method.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TRANSFORMATIONS
    ---------------
    1.  Of partial sums
         1.  expr_estimate<Work>
         2.  expr_epsilon_table<Work>
         3.  expr_levin_table<Work>
    2.  Of terms
         1.  expr_alternating_in
         2.  expr_condensed_slow
             expr_condensed_inner
             expr_condensed_in
2.  THE SERIES
    ----------
    1.  The solver
         1.  expr_series_state
         2.  expr_series_solver<Work, Function>
*/

#ifndef DJINTERP_MATH_EXPR_SERIES_METHOD_HPP
#define DJINTERP_MATH_EXPR_SERIES_METHOD_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <cmath>    // std::ldexp, std::log
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <vector>   // std::vector
// djinterp
#include "../../c/core/math_common.h"     // dj_math_imax
#include "../math_common.hpp"             // NS_MATH
#include "./pair.hpp"                     // expr_work, expr_pair
#include "./summation_options.hpp"        // expr_series_options, ...


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  TRANSFORMATIONS
//==============================================================================

// 1.1    Of partial sums
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.1.1
    // expr_estimate<Work>
    //   struct: an answer and its error's estimate, the least so far, and the
    // method that gave it; an infinite error for none.
    template<typename Work>
    struct expr_estimate
    {
        Work               value;
        long double        error;
        expr_series_method method;

        expr_estimate()
            : value(Work(0.0)),
              error(std::numeric_limits<long double>::infinity()),
              method(expr_series_method::direct)
        {}

        // found
        //   whether there is an answer.
        bool
        found() const
        {
            return (error <= (std::numeric_limits<long double>::max)());
        }

        // take
        //   _value, where its error is less; one that is no number is none.
        void
        take(
            const Work&        _value,
            long double        _error,
            expr_series_method _method
        )
        {
            if ( (_error < error) &&
                 (expr_work<Work>::finite(_value)) )
            {
                value  = _value;
                error  = _error;
                method = _method;
            }

            return;
        }

        // within
        //   whether the answer is within _relative of itself.
        bool
        within(
            long double _relative
        ) const
        {
            return (error <= _relative * expr_work<Work>::size(value));
        }
    };

    // expr_change
    //   struct: the error of a sequence of estimates, at its last: its change
    // from the one before, or an eighth of the change before that where that
    // is more, as two may agree by chance.
    template<typename Work>
    struct expr_change
    {
        Work        last;
        long double change;
        int         count;

        expr_change()
            : last(Work(0.0)),
              change(0.0L),
              count(0)
        {}

        // next
        //   the error at _estimate; an infinity at the first.
        long double
        next(
            const Work& _estimate
        )
        {
            const long double now    = expr_work<Work>::size(_estimate - last);
            const long double before = change / 8.0L;
            const long double error  =
                ( (count == 0)                         ?
                      std::numeric_limits<long double>::infinity() :
                  ( (count > 1) && (before > now) )    ? before    : now );

            last   = _estimate;
            change = now;
            ++count;

            return error;
        }
    };

    // 1.1.2
    // expr_epsilon_table<Work>
    //   class: Wynn's epsilon algorithm, a partial sum at a time: its last
    // diagonal, e(j) = e'(j - 2) + 1 / (e(j - 1) - e'(j - 1)), whose last
    // entry of an even place is the estimate; best the one of least error.
    // Two entries that are equal end it, the sequence come to its limit.
    template<typename Work>
    class expr_epsilon_table
    {
    public:
        expr_estimate<Work> best;

        expr_epsilon_table()
            : best(),
              m_diagonal(),
              m_next(),
              m_change(),
              m_done(false)
        {}

        void
        push(
            const Work& _sum
        )
        {
            typedef expr_work<Work> work;

            if (m_done)
            {
                return;
            }

            const std::size_t length = m_diagonal.size();

            m_next.assign(1, _sum);

            for (std::size_t j = 0; j < length; ++j)
            {
                const Work gap = m_next[j] - m_diagonal[j];

                // the limit reached, or an entry of no meaning
                if (work::size(gap) == 0.0L)
                {
                    m_done = (length >= 2);

                    if ( (j % 2 == 0) && (m_done) )
                    {
                        best.take(m_next[j],
                                  4.0L * work::rounding() *
                                      work::size(m_next[j]),
                                  expr_series_method::epsilon);
                    }

                    break;
                }

                const Work step = Work(1.0) / gap;

                m_next.push_back( (j == 0) ? step
                                           : m_diagonal[j - 1] + step );
            }

            const Work        estimate =
                m_next[((m_next.size() - 1) / 2) * 2];
            const long double error    = m_change.next(estimate);

            if (length >= 2)
            {
                best.take(estimate,
                          error + (4.0L * work::rounding() *
                                   work::size(estimate)),
                          expr_series_method::epsilon);
            }

            m_diagonal.swap(m_next);

            return;
        }

    private:
        std::vector<Work> m_diagonal;
        std::vector<Work> m_next;
        expr_change<Work> m_change;
        bool              m_done;
    };

    // 1.1.3
    // expr_levin_table<Work>
    //   class: Levin's transformation, a partial sum and its weight at a time:
    // numerator and denominator of the kth from Weniger's recurrence, L(n, k +
    // 1) = L(n + 1, k) - c L(n, k), c = (b + n) (b + n + k)^(k - 1) / (b + n +
    // k + 1)^k, b the first place; and the numerator's sum of magnitudes,
    // which bounds what rounding makes of it. best is the estimate of least
    // error, and latest the last, whatever its own; it is done where 8 have
    // passed without a better one.
    template<typename Work>
    class expr_levin_table
    {
    public:
        expr_estimate<Work> best;
        Work                latest;
        bool                done;

        // of the first place _first, its sums within _noise, relatively.
        explicit expr_levin_table(
            double      _first,
            long double _noise = expr_work<Work>::noise()
        )
            : best(),
              latest(Work(0.0)),
              done(false),
              m_first(_first),
              m_noise(_noise),
              m_numerator(),
              m_denominator(),
              m_size(),
              m_change(),
              m_best_at(0)
        {}

        void
        push(
            const Work& _sum,
            const Work& _weight
        )
        {
            typedef expr_work<Work> work;

            const std::size_t m = m_numerator.size();

            m_numerator.push_back(_sum / _weight);
            m_denominator.push_back(Work(1.0) / _weight);
            m_size.push_back(work::size(m_numerator[m]));

            const Work past  = Work(m_first + static_cast<double>(m));
            const Work ratio = (past - Work(1.0)) / past;
            Work       power = Work(1.0);

            // the anti-diagonal, from the newest entry down to the first
            for (std::size_t k = 0; k < m; ++k)
            {
                const std::size_t n = m - k - 1;
                const Work        c =
                    ( (k == 0) ? Work(1.0)
                               : (Work(m_first + static_cast<double>(n)) /
                                  past) * power );

                m_numerator[n]   = m_numerator[n + 1] - (c * m_numerator[n]);
                m_denominator[n] = m_denominator[n + 1] -
                                   (c * m_denominator[n]);
                m_size[n]        = m_size[n + 1] +
                                   (work::size(c) * m_size[n]);
                power            = ( (k == 0) ? power
                                              : power * ratio );
            }

            // one partial sum, or a denominator that cancelled
            if ( (m == 0) ||
                 (work::size(m_denominator[0]) == 0.0L) )
            {
                return;
            }

            const Work        estimate = m_numerator[0] / m_denominator[0];
            const long double error    =
                m_change.next(estimate) +
                (4.0L * m_noise * m_size[0] /
                 work::size(m_denominator[0]));

            if (error <= best.error)
            {
                m_best_at = m;
            }

            best.take(estimate, error, expr_series_method::levin);
            latest = estimate;
            done   = (m > m_best_at + 8);

            return;
        }

    private:
        double                   m_first;
        long double              m_noise;
        std::vector<Work>        m_numerator;
        std::vector<Work>        m_denominator;
        std::vector<long double> m_size;
        expr_change<Work>        m_change;
        std::size_t              m_best_at;
    };

NS_END  // internal

// 1.2    Of terms
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.2.1
    // expr_alternating_in
    //   function: the sum over k below _n of (-1)^k a(k), and of the rest of
    // it, by Cohen, Villegas and Zagier's first algorithm: of the first _n of
    // _terms, a(0) on; within some 5.8^-n of it for terms that are a positive
    // measure's moments, as those of 1 / (k + 1) are. d is Chebyshev's T(n) at
    // 3.
    template<typename Work>
    Work
    expr_alternating_in(
        const std::vector<Work>& _terms,
        std::size_t              _n
    )
    {
        const double n    = static_cast<double>(_n);
        Work         d    = Work(3.0);
        Work         last = Work(1.0);
        Work         b    = Work(-1.0);
        Work         sum  = Work(0.0);

        for (std::size_t i = 1; i < _n; ++i)
        {
            const Work next = (Work(6.0) * d) - last;

            last = d;
            d    = next;
        }

        Work c = -d;

        for (std::size_t i = 0; i < _n; ++i)
        {
            const double k = static_cast<double>(i);

            c   = b - c;
            sum = sum + (c * _terms[i]);
            b   = (b * Work((k + n) * (k - n))) /
                  Work((k + 0.5) * (k + 1.0));
        }

        return sum / d;
    }

    // 1.2.2
    // expr_condensed_slow
    //   function: the sum over i of condensation, whose terms shrink as a
    // power of i does, as those of 1 / (k log(k)^2) do: from _sum, of the
    // terms below _from, on: Levin's of the partial sums after each 16 terms,
    // to the 448th or as far as a number goes, into _found.
    template<typename Work, typename Function>
    void
    expr_condensed_slow(
        Function&            _f,
        const Work&          _first,
        double               _j,
        int                  _from,
        long double          _noise,
        Work                 _sum,
        expr_estimate<Work>& _found
    )
    {
        typedef expr_work<Work> work;

        const double           start = static_cast<double>(_from) / 16.0;
        expr_levin_table<Work> table(start + 1.0, _noise);

        for (int m = 1; ( (!table.done)  &&
                          (m <= 24)      &&
                          (_from + (16 * m) < work::exponent - 8) ); ++m)
        {
            Work block = Work(0.0);

            for (int i = _from + (16 * (m - 1)); i < _from + (16 * m); ++i)
            {
                block = block + work::scaled(
                    _f(_first + (work::scaled(Work(_j), i) - Work(1.0))), i);
            }

            // no number, or none left
            if ( (!work::finite(block)) ||
                 (work::size(block) == 0.0L) )
            {
                return;
            }

            _sum = _sum + block;
            table.push(_sum, block * Work(start + static_cast<double>(m)));
        }

        // no less than the terms so far, of one sign
        if ( (table.best.found()) &&
             (work::size(table.best.value) >= work::size(_sum)) )
        {
            _found.take(table.best.value,
                        4.0L * table.best.error,
                        expr_series_method::condensed);
        }

        return;
    }

    // expr_condensed_inner
    //   function: the sum over i of 2^i f(first + 2^i j - 1), one of
    // condensation's, into _found: added until its terms are below _goal of
    // it; or where they shrink by a ratio near 1, by Wynn's algorithm, or
    // Levin's from the 9th, the 17th and the 25th; each held to be no less
    // than the terms so far; and where 64 are not enough, in pairs, by
    // expr_condensed_slow. A type of fewer digits is read less far, as a term
    // such as log(1 + 1 / k) is 0 in it past its last place. _noise is the
    // terms' relative error. False where a term is no finite number, or none
    // of them is found.
    template<typename Work, typename Function>
    bool
    expr_condensed_inner(
        Function&            _f,
        const Work&          _first,
        double               _j,
        long double          _goal,
        long double          _noise,
        expr_estimate<Work>& _found
    )
    {
        typedef expr_work<Work> work;

        expr_epsilon_table<Work>             epsilon;
        std::vector<expr_levin_table<Work> > levin(
            3, expr_levin_table<Work>(1.0, _noise));
        Work                                 sum    = Work(0.0);
        long double                          before = 0.0L;
        // as far as 1 + 1 / k is not 1 in the type
        const int                            last   =
            ( (work::digits > 71) ? 64 : work::digits - 7 );

        for (int i = 0; i < last; ++i)
        {
            const Work        index = _first +
                (work::scaled(Work(_j), i) - Work(1.0));
            const Work        term  = work::scaled(_f(index), i);
            const long double now   = work::size(term);

            if (!work::finite(term))
            {
                return false;
            }

            sum = sum + term;

            const long double size = work::size(sum);

            // the rest below the goal: terms that halve, or fall faster
            if ( (now == 0.0L) ||
                 ( (i > 2)                 &&
                   (now <= before / 2.0L)  &&
                   (now <= _goal * size / 8.0L) ) )
            {
                _found.take(sum,
                            (2.0L * now) + (_noise * size),
                            expr_series_method::condensed);

                return true;
            }

            epsilon.push(sum);

            for (int l = 0; ( (l < 3) && (i >= 8 * (l + 1)) ); ++l)
            {
                if (!levin[l].done)
                {
                    levin[l].push(sum,
                                  term * Work(static_cast<double>(
                                      i - (8 * (l + 1)) + 1)));
                }
            }

            const long double ratio = now / before;

            before = now;

            // no rate to speak of yet, or terms that do not shrink
            if ( (i < 6) ||
                 (!(ratio < 1.0L)) )
            {
                continue;
            }

            const long double lost = 4.0L * _noise * size / (1.0L - ratio);

            for (int l = -1; l < 3; ++l)
            {
                const expr_estimate<Work>& one = ( (l < 0) ? epsilon.best
                                                           : levin[l].best );

                // no less than the terms so far, of one sign
                if ( (one.found()) &&
                     (work::size(one.value) >=
                          size * (1.0L - (64.0L * _noise))) )
                {
                    _found.take(one.value,
                                (( (l < 0) ? 1.0L : 4.0L ) * one.error) +
                                    lost,
                                expr_series_method::condensed);
                }
            }

            if (_found.error <= (_goal * size) + (2.0L * lost))
            {
                return true;
            }
        }

        if (last == 64)
        {
            expr_condensed_slow(_f, _first, _j, last, _noise, sum, _found);
        }

        return _found.found();
    }

    // expr_condensed_in
    //   function: the sum of _f from _first on, its terms of one sign, into
    // _found: the alternating series of condensation's sums, _goal the
    // relative error asked, _noise the terms'. False where one of them is not
    // found, or the first is not to a quarter of the working digits.
    template<typename Work, typename Function>
    bool
    expr_condensed_in(
        Function&            _f,
        const Work&          _first,
        long double          _goal,
        long double          _noise,
        expr_estimate<Work>& _found
    )
    {
        typedef expr_work<Work> work;

        const long double coarse = std::ldexp(1.0L, -work::digits / 4);
        const std::size_t count  = 8 + static_cast<std::size_t>(
            -std::log(_goal) / 1.7627L);
        std::vector<Work> sums;
        long double       worst  = 0.0L;

        for (std::size_t j = 1; j <= count; ++j)
        {
            expr_estimate<Work> inner;

            if ( (!expr_condensed_inner(_f,
                                        _first,
                                        static_cast<double>(j),
                                        _goal,
                                        _noise,
                                        inner))  ||
                 ( (j == 1) &&
                   (!inner.within(coarse)) ) )
            {
                return false;
            }

            sums.push_back(inner.value);
            worst = ( (inner.error > worst) ? inner.error : worst );
        }

        const Work answer = expr_alternating_in(sums, count);
        const Work other  = expr_alternating_in(sums, count - 5);

        _found.take(answer,
                    work::size(answer - other) + (2.0L * worst),
                    expr_series_method::condensed);

        return true;
    }

NS_END  // internal


//==============================================================================
// 2.  THE SERIES
//==============================================================================

// 2.1    The solver
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // expr_series_state
    //   enum: what a series came to: an answer; none within the tolerance; or
    // a term that is no finite number, the sum with it the answer.
    enum class expr_series_state
    {
        found,
        unsettled,
        not_finite
    };

    // 2.1.2
    // expr_series_solver<Work, Function>
    //   class: a series summed once, as the banner says: _f its terms, of an
    // index in Work; _from its first index; _options the method, the most
    // terms and the tolerance; _unit the answer's type's epsilon, the
    // relative error asked for; _far whether _f may be read far out, which a
    // term that itself adds up to its index may not; and _noise its values'
    // relative error, 0 for the working type's.
    template<typename Work, typename Function>
    class expr_series_solver
    {
    public:
        typedef expr_work<Work> work;

        // the answer, its error and its method; and the terms read, each
        // time one is
        expr_estimate<Work> best;
        std::size_t         read;

        expr_series_solver(
            Function&                  _f,
            dj_math_imax               _from,
            const expr_series_options& _options,
            long double                _unit,
            bool                       _far,
            long double                _noise = 0.0L
        )
            : best(),
              read(0),
              m_f(_f),
              m_from(work::of_index(_from)),
              m_method(_options.method),
              m_most( (_options.terms < 1) ? 1 : _options.terms ),
              m_tolerance(expr_tolerance_of(_options.tolerance,
                                            _options.epsilons,
                                            _unit)),
              m_relative_to(_options.relative_to),
              m_unit(_unit),
              m_goal(_unit / 8.0L),
              m_noise( (_noise > 0.0L) ? _noise : work::noise() ),
              m_far(_far),
              m_terms(),
              m_sums(),
              m_sum(Work(0.0)),
              m_size(0.0L),
              m_last(0.0L),
              m_tail(std::numeric_limits<long double>::infinity()),
              m_settled(0),
              m_zeros(0),
              m_up(true),
              m_ended(false),
              m_one_sign(false),
              m_steady(false),
              m_alternates(false),
              m_shrinks(false)
        {
            // terms that are themselves series, each of which costs what
            // this one does: the estimate, which their errors swell, held
            // to some 48 bits, or 36 where they are no pairs, but not past
            // the tolerance
            const long double most   = std::ldexp(1.0L, -36);
            const long double wide   = std::ldexp(m_noise, 36);
            const long double held   = ( (wide < most) ? wide : most );
            const long double coarse =
                ( (held > m_tolerance) ? m_tolerance : held );

            if ( (_noise > work::noise()) && (coarse > m_goal) )
            {
                m_goal = coarse;
            }
        }

        // a term, at an index of the type's own.
        Work
        operator()(
            const Work& _index
        )
        {
            ++read;

            return m_f(_index);
        }

        // solve
        //   the series summed: best its answer, where one was found.
        expr_series_state
        solve()
        {
            // the first terms, which may be all there is to add
            if (add_to(96))
            {
                return outcome();
            }

            // terms that grow, but slower and slower, as 300^k / k!'s do
            while ( (!m_ended) && (turning()) )
            {
                if (add_to(2 * m_terms.size()))
                {
                    return outcome();
                }
            }

            // a term that is no number: the arithmetic's own answer
            if ( (m_ended) &&
                 ( (m_terms.size() < 96) || (turning()) ) )
            {
                best.value = m_sum;

                return expr_series_state::not_finite;
            }

            look();

            // terms of one sign that grow as a power of a number does, or
            // faster: past every number, as adding them would find
            if ( (m_one_sign) && (!m_shrinks) && (soaring()) )
            {
                best.value = Work( (m_up)
                    ? std::numeric_limits<double>::infinity()
                    : -std::numeric_limits<double>::infinity() );
                best.error = 0.0L;

                return expr_series_state::found;
            }

            const bool readable = ( (m_one_sign) && (m_far) && (!m_ended) );
            const bool falling  = ( (readable) && (falls()) );

            // terms of one sign that fall fast far out: Levin's of them,
            // which costs a tenth of the condensed sum
            if (falling)
            {
                m_shrinks = true;

                if (asks(expr_series_method::levin))
                {
                    transform_blocks(1, 0);
                }
            }

            // that do not, and no condensed sum: only adding can tell
            if ( (!condense(!falling))  &&
                 (readable)             &&
                 (!falling) )
            {
                if (m_shrinks)
                {
                    add_on();
                }

                return outcome();
            }

            // terms that do not shrink, and no sum far out
            if (m_shrinks)
            {
                alternate();
                transform();
                swing();

                // more of them, where they swing slowly
                for (std::size_t n = 512; n <= 8192; n *= 4)
                {
                    if ( (asks(expr_series_method::epsilon)) &&
                         ( (n == 512) || (!m_one_sign) ) )
                    {
                        static_cast<void>(add_to(n, false));
                        swing();
                    }
                }

                if (!settled())
                {
                    add_on();
                }
            }

            return outcome();
        }

    private:
        // outcome
        //   the best answer found, where it is within the tolerance.
        expr_series_state
        outcome() const
        {
            return ( (accepted()) ? expr_series_state::found
                                  : expr_series_state::unsettled );
        }

        // asks
        //   whether _method is to be tried: no answer yet to the answer's own
        // place, and it, or every one, asked for.
        bool
        asks(
            expr_series_method _method
        ) const
        {
            return ( (!settled()) &&
                     ( (m_method == _method) ||
                       (m_method == expr_series_method::automatic) ) );
        }

        bool
        settled() const
        {
            return best.within(m_goal);
        }

        // accepted
        //   whether the answer's error is within the tolerance, of the answer
        // or of the terms' magnitudes, as the options say.
        bool
        accepted() const
        {
            const long double scale =
                ( (m_relative_to == expr_series_scale::terms)
                      ? m_size
                      : work::size(best.value) );

            return ( (best.found()) &&
                     (best.error <= m_tolerance * scale) );
        }

        // lost
        //   what rounding may have made of the terms so far.
        long double
        lost() const
        {
            return (2.0L * m_noise * m_size);
        }

        // add
        //   the next term, added; true where no more need be: the tail its
        // last two terms' ratio bounds below the answer's place four times in
        // a row, or 64 terms in a row 0; the sum then an answer. A term that
        // is no finite number ends the terms, the sum with it kept.
        bool
        add()
        {
            const Work        index = m_from + work::of_index(
                static_cast<dj_math_imax>(m_terms.size()));
            const Work        term  = (*this)(index);
            const long double size  = work::size(term);

            if (!work::finite(term))
            {
                m_ended = true;
                m_sum   = m_sum + term;

                return false;
            }

            m_sum   = m_sum + term;
            m_size += size;
            m_terms.push_back(term);
            m_sums.push_back(m_sum);

            if (size == 0.0L)
            {
                ++m_zeros;
            }
            else
            {
                const long double ratio = size / m_last;

                m_zeros   = 0;
                m_tail    = ( ( (m_last > 0.0L) && (ratio < 1.0L) )
                                  ? size * ratio / (1.0L - ratio)
                                  : std::numeric_limits<
                                        long double>::infinity() );
                m_settled = ( (m_tail <= (m_unit / 64.0L) *
                                             work::size(m_sum))
                                  ? m_settled + 1
                                  : 0 );
                m_last    = size;
                m_up      = (term > Work(0.0));
            }

            // the sum itself
            if ( (m_settled >= 4) ||
                 (m_zeros >= 64) )
            {
                best.take(m_sum,
                          lost() + ( (m_zeros >= 64) ? 0.0L : m_tail ),
                          expr_series_method::direct);

                return true;
            }

            return false;
        }

        // add_to
        //   terms until there are _count of them, or the most; true where no
        // more need be, unless _ends is false, when they are added still.
        bool
        add_to(
            std::size_t _count,
            bool        _ends = true
        )
        {
            while ( (!m_ended)                 &&
                    (m_terms.size() < _count)  &&
                    (m_terms.size() < m_most) )
            {
                if ( (add()) && (_ends) )
                {
                    return true;
                }
            }

            return false;
        }

        // growth
        //   how fast the terms grow, in logarithms for each: from the first
        // quarter's end to the half, _before, and to the last, _now.
        void
        growth(
            long double& _before,
            long double& _now
        ) const
        {
            const std::size_t count  = m_terms.size();
            const long double places = static_cast<long double>(count);
            const long double middle = work::size(m_terms[count / 2]);

            _before = std::log(middle / work::size(m_terms[count / 4])) *
                      4.0L / places;
            _now    = std::log(work::size(m_terms[count - 1]) / middle) *
                      2.0L / places;

            return;
        }

        // turning
        //   whether the terms still grow, by less for each doubling of their
        // place by a twentieth of a logarithm at least, so that they will
        // shrink. A power of the place, which grows on, falls by less from
        // its 100th term on, or soon after.
        bool
        turning() const
        {
            long double before = 0.0L;
            long double now    = 0.0L;

            if ( (m_terms.size() < 96) ||
                 (m_terms.size() >= m_most) )
            {
                return false;
            }

            growth(before, now);

            return ( (now > 0.0L) &&
                     (before - now >= 0.05L) );
        }

        // soaring
        //   whether the terms grow as fast as they did, by a hundredth of a
        // hundredth for each at least.
        bool
        soaring() const
        {
            long double before = 0.0L;
            long double now    = 0.0L;

            growth(before, now);

            return ( (now > 1.0e-4L) &&
                     (now >= 0.75L * before) );
        }

        // look
        //   what the terms so far tell: whether those past the first quarter
        // not 0 are of one sign, or of alternating signs; whether each of them
        // is no more than the one before, none 0; and whether they shrink, the
        // last quarter's greatest below the second's, or else far out.
        void
        look()
        {
            std::vector<std::size_t> places;
            long double              second = 0.0L;
            long double              fourth = 0.0L;

            for (std::size_t i = 0; i < m_terms.size(); ++i)
            {
                if (work::size(m_terms[i]) != 0.0L)
                {
                    places.push_back(i);
                }
            }

            const std::size_t count   = places.size();
            const std::size_t quarter = count / 4;

            // too few to tell
            if (count < 6)
            {
                return;
            }

            m_one_sign   = true;
            m_steady     = true;
            m_alternates = true;

            for (std::size_t i = quarter; i < count; ++i)
            {
                const long double size = work::size(m_terms[places[i]]);
                const bool        up   = (m_terms[places[i]] > Work(0.0));

                if (i > quarter)
                {
                    const bool same =
                        (up == (m_terms[places[i - 1]] > Work(0.0)));

                    m_steady     = ( (m_steady)                        &&
                                     (places[i] == places[i - 1] + 1)  &&
                                     (size <= work::size(
                                          m_terms[places[i - 1]])) );
                    m_one_sign   = ( (m_one_sign) && (same) );
                    m_alternates = ( (m_alternates) && (!same) );
                }

                second = ( ( (i < 2 * quarter) && (size > second) ) ? size
                                                                    : second );
                fourth = ( ( (i >= 3 * quarter) && (size > fourth) )
                               ? size
                               : fourth );
            }

            m_shrinks = (fourth < 0.97L * second);

            // slowly, or not at all: from the 2^8th to the 2^32nd
            if ( (!m_shrinks) && (m_far) && (!m_ended) )
            {
                m_shrinks = shrinks_far(fourth);
            }

            return;
        }

        // shrinks_far
        //   whether the terms far out are each below those before them, from
        // _size, and the last below nine tenths of it.
        bool
        shrinks_far(
            long double _size
        )
        {
            long double before = _size;
            const int   past   = work::digits - 3;

            for (int e = 8; ( (e <= 32) && (e < past) ); e += 6)
            {
                long double size = 0.0L;

                for (int d = 0; d < 4; ++d)
                {
                    const Work        term = (*this)(
                        m_from + work::scaled(Work(1.0), e) +
                        Work(static_cast<double>(d)));
                    const long double one  = work::size(term);

                    if (!work::finite(term))
                    {
                        return false;
                    }

                    size = ( (one > size) ? one : size );
                }

                if (size > before)
                {
                    return false;
                }

                before = size;
            }

            return (before < 0.9L * _size);
        }

        // falls
        //   whether 2^i f(2^i), of the greatest f of four there, falls to a
        // third, about, from the 10th i to the 20th, the 40th and the 80th, or
        // to 0. Where terms that shrink steadily have no sum it falls to a
        // half at most, or a little less, by Cauchy's condensation, twice: as
        // for 1 / k, and it over log(k), or log(k) log(log(k)). It falls for 1
        // / k^1.2; for 1 / k^1.1, which has a sum, this cannot tell.
        bool
        falls()
        {
            const int   places[4] = { 10, 20, 40, 80 };
            long double before    = std::numeric_limits<
                                        long double>::infinity();

            for (int i = 0; ( (i < 4) &&
                              (places[i] < work::digits - 7) ); ++i)
            {
                long double size = 0.0L;

                for (int d = 0; d < 4; ++d)
                {
                    const Work        term = work::scaled(
                        (*this)(m_from + work::scaled(Work(1.0), places[i]) +
                                Work(static_cast<double>(d))),
                        places[i]);
                    const long double one  = work::size(term);

                    if (!work::finite(term))
                    {
                        return false;
                    }

                    size = ( (one > size) ? one : size );
                }

                if (size == 0.0L)
                {
                    return true;
                }

                if (!(size < 0.35L * before))
                {
                    return false;
                }

                before = size;
            }

            return true;
        }

        // believed
        //   whether _value can be the sum: of terms of one sign, none below
        // the partial sums.
        bool
        believed(
            const Work& _value
        ) const
        {
            const Work past = _value - m_sum;

            return ( (!m_one_sign)                              ||
                     (work::size(past) <=
                          64.0L * m_noise * work::size(m_sum))  ||
                     ( (past > Work(0.0)) == m_up ) );
        }

        // condense
        //   CONDENSED: from the second quarter of the first terms on, where
        // they shrink steadily, as it reads a few of them for the rest; true
        // where there is an answer within the tolerance, which is the series'
        // where this method may give it. Where another is asked for by name
        // it is computed only where _proof asks whether there is a sum.
        bool
        condense(
            bool _proof
        )
        {
            const std::size_t   first = m_terms.size() / 4;
            const bool          asked = asks(expr_series_method::condensed);
            expr_estimate<Work> rest;

            if (settled())
            {
                return true;
            }

            if ( ( (!asked) &&
                   ( (!_proof) ||
                     (m_method == expr_series_method::direct) ) )  ||
                 (!m_one_sign)                                     ||
                 (!m_steady)                                       ||
                 (!m_far)                                          ||
                 (m_ended)                                         ||
                 (first == 0) )
            {
                return false;
            }

            const Work at = m_from + Work(static_cast<double>(first));

            if (!expr_condensed_in(*this, at, m_unit / 64.0L, m_noise, rest))
            {
                return false;
            }

            const Work        sum   = m_sums[first - 1] + rest.value;
            const long double error = rest.error + lost();

            if (asked)
            {
                best.take(sum, error, expr_series_method::condensed);
            }

            if (!(error <= m_tolerance * work::size(sum)))
            {
                return false;
            }

            m_shrinks = true;

            return true;
        }

        // alternate
        //   ALTERNATING: of the terms not 0, from their second quarter on.
        void
        alternate()
        {
            std::vector<Work> sizes;
            std::size_t       first = m_terms.size();
            std::size_t       seen  = 0;
            std::size_t       count = 0;

            if ( (!asks(expr_series_method::alternating)) ||
                 (!m_alternates) )
            {
                return;
            }

            for (std::size_t i = 0; i < m_terms.size(); ++i)
            {
                count += ( (work::size(m_terms[i]) != 0.0L) ? 1 : 0 );
            }

            for (std::size_t i = 0; i < m_terms.size(); ++i)
            {
                if (work::size(m_terms[i]) == 0.0L)
                {
                    continue;
                }

                if (seen++ >= count / 4)
                {
                    first = ( (sizes.empty()) ? i : first );
                    sizes.push_back( (m_terms[i] > Work(0.0)) ? m_terms[i]
                                                              : -m_terms[i] );
                }
            }

            const std::size_t most = 12 + static_cast<std::size_t>(
                -std::log(m_unit / 64.0L) / 1.7627L);
            const std::size_t n    = ( (sizes.size() < most) ? sizes.size()
                                                             : most );

            // too few for two estimates
            if (n < 12)
            {
                return;
            }

            const Work one   = expr_alternating_in(sizes, n);
            const Work other = expr_alternating_in(sizes, n - 6);
            const Work base  = ( (first == 0) ? Work(0.0)
                                              : m_sums[first - 1] );

            best.take( (m_terms[first] > Work(0.0)) ? base + one
                                                    : base - one,
                       work::size(one - other) + lost(),
                       expr_series_method::alternating);

            return;
        }

        // transform
        //   LEVIN: of blocks of terms, from three places.
        void
        transform()
        {
            const std::size_t blocks[5] = { 1, 2, 3, 4, 6 };
            const std::size_t starts[3] = { 0, 8, 24 };

            for (int b = 0; b < 5; ++b)
            {
                for (int s = 0; s < 3; ++s)
                {
                    if (!asks(expr_series_method::levin))
                    {
                        return;
                    }

                    transform_blocks(blocks[b], starts[s]);
                }
            }

            return;
        }

        // transform_blocks
        //   Levin's of the partial sums after each block of _size terms from
        // the place _start: where the blocks' sums are of one sign, or
        // alternate, as a weight near 0 among others is no weight.
        void
        transform_blocks(
            std::size_t _size,
            std::size_t _start
        )
        {
            const double           first = static_cast<double>(_start) /
                                           static_cast<double>(_size);
            const std::size_t      count = ( (m_terms.size() < 96)
                                                 ? m_terms.size()
                                                 : 96 );
            expr_levin_table<Work> table(1.0 + first, m_noise);
            std::vector<Work>      sums;
            bool                   same  = true;
            bool                   turns = true;

            for (std::size_t i = _start; i + _size <= count; i += _size)
            {
                Work block = Work(0.0);

                for (std::size_t j = 0; j < _size; ++j)
                {
                    block = block + m_terms[i + j];
                }

                // a block of no weight: no transformation of these
                if (work::size(block) == 0.0L)
                {
                    return;
                }

                if (!sums.empty())
                {
                    const bool kept = ( (block > Work(0.0)) ==
                                        (sums.back() > Work(0.0)) );

                    same  = ( (same) && (kept) );
                    turns = ( (turns) && (!kept) );
                }

                sums.push_back(block);
            }

            // too few, or signs of no order
            if ( (sums.size() < 6) ||
                 ( (!same) && (!turns) ) )
            {
                return;
            }

            for (std::size_t i = 0; ( (i < sums.size())  &&
                                      (i < 45)           &&
                                      (!table.done) ); ++i)
            {
                table.push(m_sums[_start + ((i + 1) * _size) - 1],
                           sums[i] * Work(first +
                                          static_cast<double>(i + 1)));
            }

            if (believed(table.best.value))
            {
                best.take(table.best.value,
                          (4.0L * table.best.error) + lost(),
                          expr_series_method::levin);
            }

            return;
        }

        // swing
        //   EPSILON: of the partial sums at the terms not 0, the last 64 of
        // them, and of every 2nd, 4th, 8th ..., while there are 24 at least;
        // each with the difference from the next one's its error, where that
        // is more than its own.
        void
        swing()
        {
            std::vector<Work>   sums;
            expr_estimate<Work> before;

            if (!asks(expr_series_method::epsilon))
            {
                return;
            }

            for (std::size_t i = 0; i < m_terms.size(); ++i)
            {
                if (work::size(m_terms[i]) != 0.0L)
                {
                    sums.push_back(m_sums[i]);
                }
            }

            for (std::size_t stride = 1; ( (stride == 1) ||
                                           (24 * stride <= 2 * sums.size()) );
                 stride *= 2)
            {
                expr_epsilon_table<Work> table;

                // the last 64 of them, the last of all among them
                for (std::size_t i = 0; i < 64; ++i)
                {
                    const std::size_t back = (63 - i) * stride;

                    if (back < sums.size())
                    {
                        table.push(sums[sums.size() - 1 - back]);
                    }
                }

                const long double apart = work::size(table.best.value -
                                                     before.value);
                const long double own   = 4.0L * before.error;

                // the one before, against this one
                if ( (before.found())      &&
                     (table.best.found())  &&
                     (believed(before.value)) )
                {
                    best.take(before.value,
                              ( (apart > own) ? apart : own ) + lost(),
                              expr_series_method::epsilon);
                }

                before = table.best;
            }

            return;
        }

        // rate
        //   how fast the terms fall: the logarithm of the greatest term's
        // fall, for each term, from the third eighth of the first _count of
        // them to their last half, _peak the greatest of that; 0 or less
        // where they do not.
        long double
        rate(
            std::size_t  _count,
            long double& _peak
        ) const
        {
            long double before = 0.0L;

            _peak = 0.0L;

            for (std::size_t i = _count / 4; i < _count; ++i)
            {
                const long double size = work::size(m_terms[i]);
                long double&      peak = ( (i < _count / 2) ? before
                                                            : _peak );

                peak = ( (size > peak) ? size : peak );
            }

            return (std::log(before / _peak) * 4.0L /
                    static_cast<long double>(_count));
        }

        // add_on
        //   DIRECT: the terms added on, to the most, or until no more need be.
        // Unless asked for by name, it ends where the terms promise no end
        // within the most, or the end moves off three times running as they
        // double, as it does for terms that shrink by a power of their place.
        void
        add_on()
        {
            const bool  named   = (m_method == expr_series_method::direct);
            long double before  = std::numeric_limits<long double>::infinity();
            long double peak    = 0.0L;
            int         further = 0;
            std::size_t count   = 32;

            while (!m_ended)
            {
                // as many terms again
                if (add_to(count))
                {
                    return;
                }

                if ( (m_terms.size() < count) ||
                     (count >= m_most) )
                {
                    break;
                }

                // the place the terms, at the rate they fall, end at
                const long double fall = rate(count, peak);
                const long double left = std::log(
                    peak / (m_unit * work::size(m_sum) / 64.0L));
                const long double end  = static_cast<long double>(count) +
                                         (left / fall);

                further = ( (end > 1.4L * before) ? further + 1 : 0 );
                before  = end;

                if ( (!named)                                       &&
                     ( (!(fall > 0.0L))                          ||
                       (end > static_cast<long double>(m_most))  ||
                       (further >= 3) ) )
                {
                    break;
                }

                count *= 2;
            }

            // the sum so far, its tail the terms' at the rate they fall
            const long double fall = rate(m_terms.size(), peak);

            if ( (!m_ended) &&
                 (fall > 0.0L) )
            {
                best.take(m_sum,
                          (8.0L * peak / fall) + lost(),
                          expr_series_method::direct);
            }

            return;
        }

        Function&                m_f;
        Work                     m_from;
        expr_series_method       m_method;
        std::size_t              m_most;
        long double              m_tolerance;
        expr_series_scale        m_relative_to;
        long double              m_unit;
        long double              m_goal;
        long double              m_noise;
        bool                     m_far;
        std::vector<Work>        m_terms;
        std::vector<Work>        m_sums;
        Work                     m_sum;
        long double              m_size;
        long double              m_last;
        long double              m_tail;
        int                      m_settled;
        int                      m_zeros;
        bool                     m_up;
        bool                     m_ended;
        bool                     m_one_sign;
        bool                     m_steady;
        bool                     m_alternates;
        bool                     m_shrinks;
    };

NS_END  // internal

NS_END  // math
NS_END  // djinterp

#endif  // C++11, where the language is defined


#endif  // DJINTERP_MATH_EXPR_SERIES_METHOD_HPP
