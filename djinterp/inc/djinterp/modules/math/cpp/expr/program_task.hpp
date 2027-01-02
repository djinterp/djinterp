/*******************************************************************************
* djinterp [math]                                               program_task.hpp
*
* What a call that binds a variable asks of its body's values, a function of a
* number in any working type (program.hpp): the sum of a series, a limit, a
* finite sum or product, or an integral.
*   A TASK is a struct whose in<Work, Part>(f, precision, answer) computes it of
* f in Work, float, double, long double or a pair of doubles, writes its value
* rounded once to answer, a Part, and says whether it had one, or met a value
* that is no finite number, which the next type down may have; and in its report
* how it was found. program.hpp's expr_working_run gives a task its values in
* the working precision asked for.
*   HOW FAR OUT a value's point is weighs it in an integral, over a range as
* long as that, and in no other: weighs says so.
*   ITS VALUES' OWN ERROR, blur, relatively, is 0 where it is not known. Where
* it is, as of values that only long double has the range for, each off by its
* own rounding, and no tolerance is given, an answer is asked to be no better
* than they are.
*   STEPS. Chunks 103 to 108 wrote these in program.hpp; 114 made the header.
*
* HOW TO USE
* ----------
*   Reached through program.hpp.
*
* OPTIONS
* -------
*   summation_options.hpp's and numeric_options.hpp's, which each task holds.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it is the language's own source's alone, and empty for a program.
* It compiles from C++11, as the language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/program_task.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT A CALL ASKS OF ITS BODY
    ----------------------------
    1.  The tasks
         1.  expr_series_task
         2.  expr_limit_task
         3.  expr_sum_task
         4.  expr_integral_task
*/

#ifndef DJINTERP_MATH_EXPR_PROGRAM_TASK_HPP
#define DJINTERP_MATH_EXPR_PROGRAM_TASK_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <cmath>        // std::fabs, std::ldexp
#include <limits>       // std::numeric_limits
#include <type_traits>  // std::is_same, std::integral_constant
// djinterp
#include "../../c/core/math_common.h"  // dj_math_imax
#include "../math_common.hpp"          // NS_MATH
#include "./numeric_options.hpp"       // expr_quadrature_options
#include "./pair.hpp"                  // expr_pair, expr_work
#include "./quadrature_method.hpp"     // expr_quadrature_solver
#include "./quadrature_rule.hpp"       // expr_integrand_of, expr_rule_in
#include "./series_method.hpp"         // expr_series_solver
#include "./summation_method.hpp"      // expr_compensated, expr_limit_with
#include "./summation_options.hpp"     // expr_series_options, ...


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  WHAT A CALL ASKS OF ITS BODY
//==============================================================================

// 1.1    The tasks
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.1.1
    // expr_series_task
    //   struct: the sum of an infinite series from first on, by the methods of
    // options; whether a term of it is a call of its own, a finite one, and
    // whether it is arithmetic alone.
    struct expr_series_task
    {
        static const bool weighs = false;

        dj_math_imax               first;
        const expr_series_options& options;
        bool                       nested;
        bool                       finite;
        bool                       plain;
        expr_series_report         report;
        long double                blur;

        template<typename Work, typename Part, typename Function>
        expr_series_state
        in(
            Function&              _f,
            expr_working_precision _precision,
            Part&                  _answer
        )
        {
            const bool                         pairs  =
                (_precision == expr_working_precision::pairs);
            // series in pairs are to 84 bits, arithmetic to 100 or more
            const long double                  noise  =
                ( ( (nested) && (!finite) )
                      ? ( (pairs) ? std::ldexp(1.0L, -84)
                                  : 2.0L * expr_work<Work>::noise() )
                      : ( ( (pairs) && (plain) ) ? std::ldexp(1.0L, -100)
                                                 : 0.0L ) );
            const long double                  unit   =
                static_cast<long double>(std::numeric_limits<Part>::epsilon());
            expr_series_options                asked  = options;

            asked.tolerance = expr_tolerance_over(asked.tolerance,
                                                  asked.epsilons, unit, blur);

            expr_series_solver<Work, Function> solver(
                _f,
                first,
                asked,
                unit,
                !finite,
                (blur > noise) ? blur : noise);
            const expr_series_state            state = solver.solve();

            _answer          = expr_work<Work>::template to<Part>(
                solver.best.value);
            report.error     = solver.best.error;
            report.terms     = solver.read;
            report.method    = solver.best.method;
            report.precision = _precision;

            return state;
        }
    };

    // 1.1.2
    // expr_limit_task
    //   struct: a limit at point, numerically; and where it has none the
    // reason, why.
    struct expr_limit_task
    {
        static const bool weighs = false;

        long double               point;
        const expr_limit_options& options;
        const char*               why;
        expr_limit_report         report;

        template<typename Work, typename Part, typename Function>
        expr_series_state
        in(
            Function&              _f,
            expr_working_precision _precision,
            Part&                  _answer
        )
        {
            typedef expr_work<Work> work;

            const expr_limit_side_found<Work> found =
                expr_limit_with(
                    _f,
                    work::of_long(point),
                    options,
                    expr_tolerance_of(
                        options.tolerance,
                        options.epsilons,
                        static_cast<long double>(
                            std::numeric_limits<Part>::epsilon())));

            _answer          = work::template to<Part>(found.value);
            report.error     = found.error;
            report.method    = expr_limit_method::numeric;
            report.precision = _precision;

            // by what it came to
            switch (found.state)
            {
                case expr_limit_state::finite:
                case expr_limit_state::infinite:
                    return expr_series_state::found;
                case expr_limit_state::differs:
                    why = "the limits from below and above differ";
                    break;
                case expr_limit_state::not_finite:
                    why = "a value on the way that is no finite number";

                    return expr_series_state::not_finite;
                case expr_limit_state::unsettled:
                default:
                    why = "values that settle on none";
                    break;
            }

            return expr_series_state::unsettled;
        }
    };

    // 1.1.3
    // expr_sum_task
    //   struct: a finite sum, or product, plainly added or multiplied.
    struct expr_sum_task
    {
        static const bool weighs = false;

        dj_math_imax first;
        dj_math_imax last;
        bool         product;

        template<typename Work, typename Part, typename Function>
        expr_series_state
        in(
            Function&              _f,
            expr_working_precision _precision,
            Part&                  _answer
        )
        {
            typedef expr_work<Work> work;

            Work                   times( (product) ? 1.0 : 0.0 );
            expr_compensated<Work> sum(true);

            static_cast<void>(_precision);

            // each index, the last checked before it is passed
            for (dj_math_imax k = first; first <= last; ++k)
            {
                const Work term = _f(work::of_index(k));

                if (product)
                {
                    times = times * term;
                }
                else
                {
                    sum.add(term);
                }

                if (k == last)
                {
                    break;
                }
            }

            times   = ( (product) ? times : sum.total() );
            _answer = work::template to<Part>(times);

            return ( (work::finite(times)) ? expr_series_state::found
                                           : expr_series_state::not_finite );
        }
    };

    // 1.1.4
    // expr_integral_task
    //   struct: an integral between bounds in pairs, by the rule of options;
    // one of calculus/integration.hpp's four in the answer's type alone.
    struct expr_integral_task
    {
        static const bool weighs = true;

        expr_pair                      from;
        expr_pair                      to;
        const expr_quadrature_options& options;
        bool                           nested;
        bool                           plain;
        expr_quadrature_report         report;
        long double                    blur;

        // adapts
        //   whether the rule puts its points where the integrand needs them,
        // in a working type.
        static bool
        adapts(
            const expr_quadrature_options& _options
        )
        {
            return ( (_options.rule != expr_quadrature::trapezoid)        &&
                     (_options.rule != expr_quadrature::simpson)          &&
                     (_options.rule != expr_quadrature::gauss_legendre5)  &&
                     (_options.rule != expr_quadrature::romberg) );
        }

        template<typename Work, typename Part, typename Function>
        expr_series_state
        in(
            Function&              _f,
            expr_working_precision _precision,
            Part&                  _answer
        )
        {
            typedef expr_work<Work> work;

            if (!adapts(options))
            {
                return in_type(_f, _answer, std::is_same<Work, Part>());
            }

            const bool                   pairs  =
                (_precision == expr_working_precision::pairs);
            // calls in pairs are to 84 bits, arithmetic to 100 or more
            const long double            noise  =
                ( (nested) ? ( (pairs) ? std::ldexp(1.0L, -84)
                                       : 2.0L * work::noise() )
                           : ( ( (pairs) && (plain) ) ? std::ldexp(1.0L, -100)
                                                      : 0.0L ) );
            const long double            unit   =
                static_cast<long double>(std::numeric_limits<Part>::epsilon());
            expr_quadrature_options      asked  = options;

            asked.tolerance = expr_tolerance_over(asked.tolerance,
                                                  asked.epsilons, unit, blur);

            expr_quadrature_solver<Work> solver(
                expr_integrand_of<Work, Function>(_f),
                asked,
                unit,
                (blur > noise) ? blur : noise);
            const expr_series_state      state  =
                solver.solve(end_in<Work>(from), end_in<Work>(to));

            _answer          = work::template to<Part>(solver.value);
            report.error     = solver.error;
            report.points    = solver.points;
            report.pieces    = solver.pieces;
            report.precision = _precision;

            return state;
        }

    private:
        // end_in
        //   a bound in Work, rounded once.
        template<typename Work>
        static Work
        end_in(
            const expr_pair& _end
        )
        {
            return end_as(_end, static_cast<const Work*>(D_NULLPTR));
        }

        template<typename Work>
        static Work
        end_as(
            const expr_pair& _end,
            const Work*      _work
        )
        {
            static_cast<void>(_work);

            return static_cast<Work>(static_cast<long double>(_end.z.high) +
                                     static_cast<long double>(_end.z.low));
        }

        static expr_pair
        end_as(
            const expr_pair& _end,
            const expr_pair* _work
        )
        {
            static_cast<void>(_work);

            return _end;
        }

        // in_type
        //   by one of the four rules, in the function's own type, an infinite
        // bound a NaN's, as calculus/integration.hpp's is.
        template<typename Part, typename Function>
        expr_series_state
        in_type(
            Function&      _f,
            Part&          _answer,
            std::true_type _own
        )
        {
            const Part low   = end_in<Part>(from);
            const Part high  = end_in<Part>(to);
            const Part limit = (std::numeric_limits<Part>::max)();

            static_cast<void>(_own);

            report = expr_quadrature_report();

            if ( (!(std::fabs(low) <= limit)) ||
                 (!(std::fabs(high) <= limit)) )
            {
                _answer = std::numeric_limits<Part>::quiet_NaN();

                return expr_series_state::not_finite;
            }

            return ( (expr_rule_in(_f, low, high, options, _answer))
                         ? expr_series_state::found
                         : expr_series_state::unsettled );
        }

        template<typename Part, typename Function>
        expr_series_state
        in_type(
            Function&       _f,
            Part&           _answer,
            std::false_type _own
        )
        {
            static_cast<void>(_f);
            static_cast<void>(_answer);
            static_cast<void>(_own);

            return expr_series_state::not_finite;
        }
    };

NS_END  // internal
NS_END  // math
NS_END  // djinterp

#endif  // C++11, where the language is defined


#endif  // DJINTERP_MATH_EXPR_PROGRAM_TASK_HPP
