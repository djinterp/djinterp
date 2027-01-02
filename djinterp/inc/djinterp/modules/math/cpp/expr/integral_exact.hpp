/*******************************************************************************
* djinterp [math]                                             integral_exact.hpp
*
* An antiderivative found by a term's parts, and an integral from one term to
* another by it: what antiderivative.hpp's entries, the fold of a value and
* simplification ask (step 28, 4d).
*   BY PARTS. What the rules (antiderivative_rule.hpp) do not read whole is
* integrated by its parts, where it is a sum, a literal of a vector or a matrix,
* a multiple of what holds the variable, piecewise, or a finite sum or an
* integral over another variable; antiderivative.hpp says which.
*   WHAT IS TAKEN not to be 0 is kept on the way (antiderivative_case.hpp's
* tally) where anyone asks: an answer by cases, or a report. What reads the name
* that a sum or an integral binds is seen to inside it.
*   FROM ONE BOUND TO ANOTHER. The variable is a real number, or one above 0
* where both bounds are. An antiderivative is not continuous everywhere: that of
* 1 / (2 + cos(x)), 2 atan(tan(x / 2) / sqrt(3)) / sqrt(3), jumps at each odd
* multiple of pi. So between numbers its breaks are found (expr_break_finder),
* the integral is that of each piece between them, by the limits at its ends,
* and where the breaks are not all known it is taken only where the integral as
* it is computed (numeric.hpp) agrees. Between terms that are not numbers the
* antiderivative has to be continuous by its form.
*   ITS PLACE. An evaluation reads this header, and this one reads evaluation's:
* so each header it needs includes it again at its own end, and it is read once,
* the first time that none of those is still being read.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp: antiderivative.hpp's entries call it.
*
* OPTIONS
* -------
*   expr_antiderivative_options (antiderivative_options.hpp), which its callers
* give.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it is the language's own source's alone, and empty for a program.
* It compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/integral_exact.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT THE ENTRIES ASK
    --------------------
    1.  An antiderivative of a term
         1.  expr_antiderive
         2.  expr_antiderive_each
             expr_threshold
             expr_limit_from
             expr_antiderive_branches
             expr_antiderive_within
             expr_antiderive_bound
         3.  expr_slope_finder
    2.  An integral between two terms
         1.  expr_is_continuous
         2.  expr_break_finder
         3.  expr_value_from
             expr_agreement
         4.  expr_integral_error
             expr_not_below
             expr_integral_found
         5.  expr_integral_finder
    3.  What an entry gives
         1.  expr_answered
             expr_integral_exact
2.  THE ENTRIES, DEFINED
    --------------------
    1.  An antiderivative
         1.  expr_antiderivative
    2.  An integral
         1.  expr_integral
*/

#ifndef DJINTERP_MATH_EXPR_INTEGRAL_EXACT_HPP
#define DJINTERP_MATH_EXPR_INTEGRAL_EXACT_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED,
                                             // D_MATH_EXPR_FN

// a header this one needs begun, and not yet read to its end
#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) &&    \
    ( ( defined(DJINTERP_MATH_EXPR_EVALUATE_HPP) &&                           \
        !defined(D_INTERNAL_MATH_EXPR_READ_EVALUATE) )                 ||     \
      ( defined(DJINTERP_MATH_EXPR_PROGRAM_HPP) &&                            \
        !defined(D_INTERNAL_MATH_EXPR_READ_PROGRAM) )                  ||     \
      ( defined(DJINTERP_MATH_EXPR_SERIES_EXACT_HPP) &&                       \
        !defined(D_INTERNAL_MATH_EXPR_READ_SERIES_EXACT) )             ||     \
      ( defined(DJINTERP_MATH_EXPR_SIMPLIFY_HPP) &&                           \
        !defined(D_INTERNAL_MATH_EXPR_READ_SIMPLIFY) )                 ||     \
      ( defined(DJINTERP_MATH_EXPR_DERIVATIVE_HPP) &&                         \
        !defined(D_INTERNAL_MATH_EXPR_READ_DERIVATIVE) )               ||     \
      ( defined(DJINTERP_MATH_EXPR_NUMERIC_HPP) &&                            \
        !defined(D_INTERNAL_MATH_EXPR_READ_NUMERIC) )                  ||     \
      ( defined(DJINTERP_MATH_EXPR_ANTIDERIVATIVE_FORM_HPP) &&                \
        !defined(D_INTERNAL_MATH_EXPR_READ_ANTIDERIVATIVE_FORM) )      ||     \
      ( defined(DJINTERP_MATH_EXPR_ANTIDERIVATIVE_RATIONAL_HPP) &&            \
        !defined(D_INTERNAL_MATH_EXPR_READ_ANTIDERIVATIVE_RATIONAL) )  ||     \
      ( defined(DJINTERP_MATH_EXPR_ANTIDERIVATIVE_WAVE_HPP) &&                \
        !defined(D_INTERNAL_MATH_EXPR_READ_ANTIDERIVATIVE_WAVE) )      ||     \
      ( defined(DJINTERP_MATH_EXPR_ANTIDERIVATIVE_WRITER_HPP) &&              \
        !defined(D_INTERNAL_MATH_EXPR_READ_ANTIDERIVATIVE_WRITER) )    ||     \
      ( defined(DJINTERP_MATH_EXPR_ANTIDERIVATIVE_RULE_HPP) &&                \
        !defined(D_INTERNAL_MATH_EXPR_READ_ANTIDERIVATIVE_RULE) )      ||     \
      ( defined(DJINTERP_MATH_EXPR_ANTIDERIVATIVE_CASE_HPP) &&                \
        !defined(D_INTERNAL_MATH_EXPR_READ_ANTIDERIVATIVE_CASE) ) ) )
    // not yet: that header includes this one again at its end
    #undef DJINTERP_MATH_EXPR_INTEGRAL_EXACT_HPP
#endif

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER)  &&                                     \
      (D_INTERNAL_MATH_EXPR_DEFINED)   &&                                     \
      defined(DJINTERP_MATH_EXPR_INTEGRAL_EXACT_HPP) )

// std
#include <algorithm>  // std::max, std::min
#include <cmath>      // std::fabs, std::isfinite
#include <cstddef>    // std::size_t, std::ptrdiff_t
#include <string>     // std::string
#include <utility>    // std::swap
#include <vector>     // std::vector
// djinterp
#include "../math_common.hpp"           // NS_MATH
#include "../value.hpp"                 // value
#include "./antiderivative.hpp"         // expr_antiderivative, expr_integral
#include "./antiderivative_case.hpp"    // expr_by_cases, expr_cases_of
#include "./antiderivative_options.hpp" // expr_antiderivative_options
#include "./antiderivative_rule.hpp"    // expr_antiderivative_solver
#include "./binder.hpp"                 // expr_bound, expr_bound_of
#include "./derivative.hpp"             // expr_calls_checked
#include "./domain.hpp"                 // expr_declarations
#include "./evaluate.hpp"               // expr_evaluate
#include "./expr_common.hpp"            // expr_result
#include "./limit_exact.hpp"            // expr_limit_exact
#include "./memory_reserve.hpp"         // expr_memory_reserve
#include "./numeric.hpp"                // expr_integrate
#include "./numeric_options.hpp"        // expr_quadrature_options
#include "./operator.hpp"               // expr_op, expr_op_kind
#include "./simplify.hpp"               // expr_simplify
#include "./substitute.hpp"             // expr_substitute
#include "./term.hpp"                   // expr_term

NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  WHAT THE ENTRIES ASK
//==============================================================================

// 1.1    An antiderivative of a term
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.1.1
    // expr_antiderive
    //   function: whether an antiderivative of _term by _variable is found, and
    // it, not simplified, to _out: by the rules where they read it; or of its
    // parts, where it is a sum, a literal, a multiple of what holds the
    // variable, piecewise, or a call that binds another. _tally counts what the
    // rules made, and has what they took not to be 0.
    inline bool
    expr_antiderive(
        const expr_term&                   _term,
        const std::string&                 _variable,
        const expr_declarations&           _declared,
        const expr_antiderivative_options& _options,
        expr_antiderive_tally&             _tally,
        expr_term&                         _out
    );

    // 1.1.2
    // expr_antiderive_each, expr_antiderive_branches, expr_antiderive_bound
    //   functions: expr_antiderive's of an operator's operands, each its own;
    // of piecewise's arguments; and of a call that binds a variable.

    // expr_antiderive_each
    //   function: _term's operands from the _first on, to the _last, by theirs;
    // the others as they are.
    inline bool
    expr_antiderive_each(
        const expr_term&                   _term,
        std::size_t                        _first,
        std::size_t                        _last,
        const std::string&                 _variable,
        const expr_declarations&           _declared,
        const expr_antiderivative_options& _options,
        expr_antiderive_tally&             _tally,
        expr_term&                         _out
    )
    {
        std::vector<expr_term> parts = expr_operands_of(_term);

        for (std::size_t i = _first; i < _last; ++i)
        {
            const expr_term part = parts[i];

            if (!expr_antiderive(part, _variable, _declared, _options, _tally,
                                 parts[i]))
            {
                return false;
            }
        }

        _out = expr_application(expr_op_of(_term), parts);

        return true;
    }

    // expr_threshold
    //   function: whether _condition is that _variable is below an exact real
    // number, or with _above above it; and that number, to _at.
    inline bool
    expr_threshold(
        const expr_term&   _condition,
        const std::string& _variable,
        bool&              _above,
        value&             _at
    )
    {
        if ( (!expr_is_application(_condition)) ||
             (expr_operands_of(_condition).size() != 2) )
        {
            return false;
        }

        const expr_op_kind            kind     = expr_op_of(_condition).kind;
        const std::vector<expr_term>& operands = expr_operands_of(_condition);
        const bool                    less     =
            ( (kind == expr_op_kind::lt) || (kind == expr_op_kind::le) );
        const bool                    more     =
            ( (kind == expr_op_kind::gt) || (kind == expr_op_kind::ge) );
        const std::size_t             x        =
            ( (expr_holds_variable(operands[0], _variable)) ? 0 : 1 );

        if ( ( (!less) && (!more) )                                     ||
             (!expr_is_variable(operands[x]))                           ||
             (expr_atom_of(operands[x]).text != _variable)              ||
             (!expr_exact_number(expr_simplify(operands[1 - x]), _at))  ||
             (!expr_complex_real_number(_at)) )
        {
            return false;
        }

        _above = ( (more) == (x == 0) );

        return true;
    }

    // expr_limit_from
    //   function: the limit of _term as _variable nears _point from below it,
    // or with _above from above; and it, where it is finite, to _out; and what
    // it took not to be 0 to _tally.
    inline expr_limit_reached
    expr_limit_from(
        const expr_term&         _term,
        const std::string&       _variable,
        const expr_term&         _point,
        bool                     _above,
        const expr_declarations& _declared,
        expr_antiderive_tally&   _tally,
        expr_term&               _out
    )
    {
        expr_limit_options options;

        options.side    = ( (_above) ? expr_limit_side::right
                                     : expr_limit_side::left );
        options.generic = true;

        const expr_limit_found found = expr_limit_exact(
            _term, _variable, _point, options, _declared);

        _tally.assumed.insert(_tally.assumed.end(), found.assumed.begin(),
                              found.assumed.end());

        return expr_limit_written(found, _out);
    }

    // expr_antiderive_branches
    //   function: of piecewise's arguments: each branch by its own, where no
    // condition reads the variable; or where each is that it is below a number,
    // these rising, or above one, these falling, each with the number added
    // that makes it go on from the one before.
    inline bool
    expr_antiderive_branches(
        const expr_term&                   _term,
        const std::string&                 _variable,
        const expr_declarations&           _declared,
        const expr_antiderivative_options& _options,
        expr_antiderive_tally&             _tally,
        expr_term&                         _out
    )
    {
        std::vector<expr_term> parts = expr_operands_of(_term);
        std::vector<value>     at;
        bool                   reads = false;
        bool                   above = false;

        for (std::size_t i = 0; i + 1 < parts.size(); i += 2)
        {
            reads = ( (reads) || (expr_holds_variable(parts[i], _variable)) );
        }

        // the numbers it changes at, in their order
        for (std::size_t i = 0; ( (reads) && (i + 1 < parts.size()) ); i += 2)
        {
            value number(0);
            bool  way = false;

            if ( (!expr_threshold(parts[i], _variable, way, number)) ||
                 ( (i > 0) && ( (way != above) ||
                                (!( (way) ? (number < at.back())
                                          : (at.back() < number) )) ) ) )
            {
                return false;
            }

            above = way;
            at.push_back(number);
        }

        for (std::size_t i = 1; i < parts.size() + 1; i += 2)
        {
            const std::size_t j    = ( (i < parts.size()) ? i : i - 1 );
            const expr_term   part = parts[j];

            if (!expr_antiderive(part, _variable, _declared, _options, _tally,
                                 parts[j]))
            {
                return false;
            }
        }

        // each from where the one before ends
        for (std::size_t i = 0; i < at.size(); ++i)
        {
            const std::size_t  next = ( (2 * i + 3 < parts.size())
                                            ? 2 * i + 3
                                            : 2 * i + 2 );
            const expr_term    here = expr_number(at[i]);
            expr_term          ends[2];

            if (next >= parts.size())
            {
                break;
            }

            // one that does not end there: no number would do
            if ( (expr_limit_from(parts[2 * i + 1], _variable, here, above,
                                  _declared, _tally, ends[0]) !=
                      expr_limit_reached::finite)  ||
                 (expr_limit_from(parts[next], _variable, here, !above,
                                  _declared, _tally, ends[1]) !=
                      expr_limit_reached::finite) )
            {
                continue;
            }

            const expr_term gap = expr_simplify(
                expr_application(expr_op(expr_op_kind::sub), ends[0], ends[1]),
                _declared);
            value           none(0);

            // nor one that has no value
            parts[next] = ( ( ( (expr_exact_number(gap, none)) &&
                                (expr_is_exactly(none, 0)) ) ||
                              (expr_lacks_value(gap)) )
                                ? parts[next]
                                : expr_application(expr_op(expr_op_kind::add),
                                                   parts[next], gap) );
        }

        _out = expr_application(expr_op_of(_term), parts);

        return true;
    }

    // expr_antiderive_within
    //   function: of _bound's body's antiderivative, _out, those parts that are
    // taken not to be 0 (antiderivative_case.hpp) and read the name bound: each
    // is seen to here, for that name's values, as the options ask: by the
    // body's cases, or told to _tally, or false, _out refused. _within is what
    // the body's own search kept.
    inline bool
    expr_antiderive_within(
        const expr_bound&                  _bound,
        const std::string&                 _variable,
        const expr_declarations&           _declared,
        const expr_antiderivative_options& _options,
        const expr_antiderive_tally&       _within,
        expr_antiderive_tally&             _tally,
        expr_term&                         _out
    );

    // expr_antiderive_bound
    //   function: of a finite sum, or an integral, whose bounds do not read the
    // variable: the same of its body's.
    inline bool
    expr_antiderive_bound(
        const expr_term&                   _term,
        const std::string&                 _variable,
        const expr_declarations&           _declared,
        const expr_antiderivative_options& _options,
        expr_antiderive_tally&             _tally,
        expr_term&                         _out
    )
    {
        const expr_result<expr_bound> read = expr_bound_of(_term);

        if ( (read.is_err()) ||
             ( (read.value().binding != expr_binding::sum) &&
               (read.value().binding != expr_binding::integral) ) )
        {
            return false;
        }

        expr_bound              bound = read.value();
        const expr_declarations inside = expr_declared_inside(bound, _declared);
        expr_antiderive_tally   within(_tally.asked);
        expr_term               body;

        for (std::size_t i = 0; i < bound.bounds.size(); ++i)
        {
            // a bound that reads it, or a sum without end
            if ( (expr_holds_variable(bound.bounds[i], _variable)) ||
                 ( (bound.binding == expr_binding::sum) &&
                   (expr_infinite_point(bound.bounds[i]) != 0) ) )
            {
                return false;
            }
        }

        const bool found = expr_antiderive(bound.body, _variable, inside,
                                           _options, within, body);

        _tally.steps += within.steps;

        if ( (!found) ||
             ( (_tally.asked) &&
               (!expr_antiderive_within(bound, _variable, inside, _options,
                                        within, _tally, body)) ) )
        {
            return false;
        }

        bound.body = body;
        _out       = expr_bound_term(bound);

        return true;
    }

    inline bool
    expr_antiderive(
        const expr_term&                   _term,
        const std::string&                 _variable,
        const expr_declarations&           _declared,
        const expr_antiderivative_options& _options,
        expr_antiderive_tally&             _tally,
        expr_term&                         _out
    )
    {
        const expr_term x = expr_variable(_variable);

        // one that does not read it: a multiple of the variable
        if (!expr_holds_variable(_term, _variable))
        {
            _out = expr_application(expr_op(expr_op_kind::mul), _term, x);

            return true;
        }

        // by the rules
        if ( (!expr_holds_matrix(_term, _declared)) &&
             (!expr_holds_quaternion(_term, _declared)) )
        {
            expr_antiderivative_solver solver(_options, _variable, _declared);
            const bool                 found =
                solver.solved(expr_simplify(_term, _declared), _out);

            _tally.steps += solver.steps();

            if (found)
            {
                if (_tally.asked)
                {
                    const std::vector<expr_term> taken = solver.assumed();

                    _tally.assumed.insert(_tally.assumed.end(), taken.begin(),
                                          taken.end());
                }

                return true;
            }
        }

        if (!expr_is_application(_term))
        {
            return false;
        }

        // by its parts
        const expr_op_kind            kind     = expr_op_of(_term).kind;
        const std::vector<expr_term>& operands = expr_operands_of(_term);
        const std::size_t             n        = operands.size();

        if (expr_binding_of(expr_op_of(_term)) != expr_binding::none)
        {
            return expr_antiderive_bound(_term, _variable, _declared, _options,
                                         _tally, _out);
        }

        // by kind
        switch (kind)
        {
            case expr_op_kind::add:
            case expr_op_kind::sub:
            case expr_op_kind::neg:
            case expr_op_kind::pos:
            case expr_op_kind::vector:
            case expr_op_kind::matrix:
            case expr_op_kind::row:
                return expr_antiderive_each(_term, 0, n, _variable, _declared,
                                            _options, _tally, _out);
            case expr_op_kind::mul:
                // a factor that does not read it, on its own side
                if ( (n == 2) && (!expr_holds_variable(operands[0],
                                                       _variable)) )
                {
                    return expr_antiderive_each(_term, 1, 2, _variable,
                                                _declared, _options, _tally,
                                                _out);
                }

                return ( (n == 2)                                        &&
                         (!expr_holds_variable(operands[1], _variable))  &&
                         (expr_antiderive_each(_term, 0, 1, _variable,
                                               _declared, _options, _tally,
                                               _out)) );
            case expr_op_kind::div:
                return ( (!expr_holds_variable(operands[1], _variable)) &&
                         (expr_antiderive_each(_term, 0, 1, _variable,
                                               _declared, _options, _tally,
                                               _out)) );
            case expr_op_kind::call:
                return ( (expr_op_of(_term).function == "piecewise") &&
                         (expr_antiderive_branches(_term, _variable, _declared,
                                                   _options, _tally, _out)) );
            default:
                break;
        }

        return false;
    }

    // 1.1.3
    // expr_slope_finder
    //   class: what finds an antiderivative by _variable, for its cases
    // (antiderivative_case.hpp): of one term, the integrand; and within a call
    // that binds another variable, _bound's, which that may be.
    class expr_slope_finder
        : public expr_case_finder
    {
    public:
        expr_slope_finder(
            const std::string&                 _variable,
            const expr_declarations&           _declared,
            const expr_antiderivative_options& _options,
            const expr_bound*                  _bound
        )
            : expr_case_finder(),
              m_variable(_variable),
              m_declared(_declared),
              m_options(_options),
              m_bound(_bound)
        {}

        expr_result<expr_term>
        found(
            const std::vector<expr_term>& _terms,
            expr_antiderive_tally&        _tally
        ) D_OVERRIDE
        {
            expr_term made;

            if (expr_antiderive(_terms[0], m_variable, m_declared, m_options,
                                _tally, made))
            {
                return ok<expr_term, expr_error>(expr_simplify(made,
                                                               m_declared));
            }

            const bool spent = ( (m_options.steps != 0) &&
                                 (_tally.steps > m_options.steps) );

            return err<expr_term, expr_error>(
                expr_error(expr_status::no_closed_form,
                           expr_no_offset,
                           std::string("expr_antiderivative: no antiderivative "
                                       "by the rules") +
                               ( (spent) ? " in the steps allowed" : "" )));
        }

        bool
        is_answer(
            const expr_term&              _answer,
            const std::vector<expr_term>& _terms
        ) D_OVERRIDE
        {
            const expr_result<expr_term> slope =
                expr_derivative(_answer, m_variable, m_declared);

            return ( (slope.is_ok()) &&
                     (expr_is_same(slope.value(), _terms[0], _answer,
                                   m_declared)) );
        }

        const std::string&
        variable() const D_OVERRIDE
        {
            return m_variable;
        }

        // parts_of
        //   within a call that binds a name, those that read it.
        std::vector<expr_term>
        parts_of(
            const expr_term&         _answer,
            const expr_declarations& _declared
        ) D_OVERRIDE
        {
            std::vector<expr_term> all;
            std::vector<expr_term> made;

            expr_divided_by(_answer, m_variable, _declared, false, all);

            for (std::size_t i = 0; i < all.size(); ++i)
            {
                if ( (m_bound == D_NULLPTR) ||
                     (expr_holds_variable(all[i], m_bound->variable)) )
                {
                    made.push_back(all[i]);
                }
            }

            return made;
        }

        // is_met
        //   whether the variable _bound binds goes there too: a number between
        // its bounds, where those are numbers.
        bool
        is_met(
            const expr_zero&         _zero,
            const expr_declarations& _declared
        ) D_OVERRIDE
        {
            value at(0);
            value ends[2];

            if ( (m_bound == D_NULLPTR)                 ||
                 (_zero.variable != m_bound->variable)  ||
                 (!expr_exact_number(_zero.at, at))     ||
                 (!expr_complex_real_number(at))        ||
                 (m_bound->bounds.size() != 2) )
            {
                return expr_zero_allowed(_zero, _declared);
            }

            for (int i = 0; i < 2; ++i)
            {
                if ( (!expr_exact_number(expr_simplify(m_bound->bounds[i],
                                                       _declared),
                                         ends[i])) ||
                     (!expr_complex_real_number(ends[i])) )
                {
                    return expr_zero_allowed(_zero, _declared);
                }
            }

            const int lower = ( (ends[1] < ends[0]) ? 1 : 0 );

            return ( (!(at < ends[lower]))      &&
                     (!(ends[1 - lower] < at))  &&
                     (expr_zero_allowed(_zero, _declared)) );
        }

    private:
        std::string                 m_variable;
        expr_declarations           m_declared;
        expr_antiderivative_options m_options;
        const expr_bound*           m_bound;
    };

    inline bool
    expr_antiderive_within(
        const expr_bound&                  _bound,
        const std::string&                 _variable,
        const expr_declarations&           _declared,
        const expr_antiderivative_options& _options,
        const expr_antiderive_tally&       _within,
        expr_antiderive_tally&             _tally,
        expr_term&                         _out
    )
    {
        const std::vector<expr_term> terms(1, _bound.body);
        std::vector<expr_term>       own;
        expr_slope_finder            finder(_variable, _declared, _options,
                                            &_bound);

        _tally.told.insert(_tally.told.end(), _within.told.begin(),
                           _within.told.end());

        // its own, or the whole's
        for (std::size_t i = 0; i < _within.assumed.size(); ++i)
        {
            const expr_term& part = _within.assumed[i];

            ( (expr_holds_variable(part, _bound.variable)) ? own
                                                           : _tally.assumed )
                .push_back(part);
        }

        const std::vector<expr_case> cases = expr_cases_of(
            finder, terms, expr_simplify(_out, _declared), own,
            std::vector<expr_term>(), _declared,
            (_options.generic == expr_generic::refused));

        if ( (cases.empty()) ||
             (_options.generic != expr_generic::cases) )
        {
            for (std::size_t i = 0; i < cases.size(); ++i)
            {
                _tally.told.push_back(cases[i].part);
            }

            return ( (cases.empty()) ||
                     (_options.generic == expr_generic::assumed) );
        }

        const expr_result<expr_term> made = expr_by_cases(
            finder, terms, _declared, std::vector<expr_term>(), _options.steps,
            _tally);

        if (made.is_ok())
        {
            _out = made.value();
        }

        return made.is_ok();
    }

NS_END  // internal

// 1.2    An integral between two terms
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.2.1
    // expr_is_continuous
    //   function: whether _term is known by its form to be continuous at every
    // number _declared lets _variable be, a real one: sums, products and whole
    // powers of what is; over what does not read it, or is above 0; and the
    // functions that are, of what is.
    inline bool
    expr_is_continuous(
        const expr_term&         _term,
        const std::string&       _variable,
        const expr_declarations& _declared
    )
    {
        // of any number, of a real one, or of one above 0
        static const struct
        {
            const char* name;
            int         of;
        } functions[] = { { "exp",   0 }, { "exp2",  0 }, { "expm1", 0 },
                          { "sin",   0 }, { "cos",   0 }, { "sinh",  0 },
                          { "cosh",  0 }, { "tanh",  1 }, { "atan",  1 },
                          { "asinh", 1 }, { "abs",   1 }, { "cbrt",  1 },
                          { "max",   1 }, { "min",   1 }, { "sqrt",  2 },
                          { "log",   2 }, { "log2",  2 }, { "log10", 2 } };

        // what does not read it, or the variable
        if ( (!expr_holds_variable(_term, _variable)) ||
             (!expr_is_application(_term)) )
        {
            return true;
        }

        const expr_op&                op       = expr_op_of(_term);
        const std::vector<expr_term>& operands = expr_operands_of(_term);
        const bool                    call     =
            (op.kind == expr_op_kind::call);
        int                           of       = ( (call) ? 3 : 0 );
        value                         n(0);

        for (std::size_t i = 0;
             ( (call) && (i < sizeof(functions) / sizeof(functions[0])) ); ++i)
        {
            of = ( (op.function == functions[i].name) ? functions[i].of : of );
        }

        // each of its parts, and so that the function is of it
        for (std::size_t i = 0; i < operands.size(); ++i)
        {
            if ( (of == 3)                                       ||
                 (!expr_is_continuous(operands[i], _variable,
                                      _declared))                ||
                 ( (of == 1) && (!expr_known_real(operands[i],
                                                  _declared)) )  ||
                 ( (of == 2) && (!expr_known_positive(operands[i],
                                                      _declared)) ) )
            {
                return false;
            }
        }

        // by the operator
        switch (op.kind)
        {
            case expr_op_kind::add:
            case expr_op_kind::sub:
            case expr_op_kind::mul:
            case expr_op_kind::neg:
            case expr_op_kind::pos:
            case expr_op_kind::vector:
            case expr_op_kind::matrix:
            case expr_op_kind::row:
            case expr_op_kind::call:
                return true;
            case expr_op_kind::div:
                return ( (!expr_holds_variable(operands[1], _variable)) ||
                         (expr_known_positive(operands[1], _declared)) );
            case expr_op_kind::pow:
                return ( (expr_known_positive(operands[0], _declared))  ||
                         ( (expr_exact_number(operands[1], n))  &&
                           (expr_complex_real_number(n))        &&
                           (!(n < value(0)))                    &&
                           (expr_known_integer(operands[1], _declared)) ) );
            default:
                break;
        }

        return false;
    }

    // 1.2.2
    // expr_break_finder
    //   class: the points between two numbers at which a term may jump, or have
    // no value: where what it divides by, or takes a logarithm of, is 0, where
    // a tangent has a pole, and where piecewise changes. A term it cannot say
    // it of has breaks that are not known.
    class expr_break_finder
    {
    public:
        // a point, and its value
        struct point
        {
            expr_term   at;
            long double x;
        };

        expr_break_finder(
            const std::string&       _variable,
            const expr_declarations& _declared,
            long double              _from,
            long double              _to
        )
            : m_variable(_variable),
              m_declared(_declared),
              m_from(_from),
              m_to(_to),
              m_found()
        {}

        // found
        //   the points found, from the least up, each once.
        const std::vector<point>&
        found() const
        {
            return m_found;
        }

        // breaks_of
        //   whether every point where _term may break is known; and they, among
        // those found.
        bool
        breaks_of(
            const expr_term& _term
        )
        {
            if ( (!expr_holds_variable(_term, m_variable)) ||
                 (!expr_is_application(_term)) )
            {
                return true;
            }

            const expr_op&                op = expr_op_of(_term);
            const std::vector<expr_term>& x  = expr_operands_of(_term);

            if (op.kind == expr_op_kind::call)
            {
                return call_breaks(op.function, x);
            }

            for (std::size_t i = 0; i < x.size(); ++i)
            {
                if (!breaks_of(x[i]))
                {
                    return false;
                }
            }

            // by the operator
            switch (op.kind)
            {
                case expr_op_kind::add:
                case expr_op_kind::sub:
                case expr_op_kind::mul:
                case expr_op_kind::neg:
                case expr_op_kind::pos:
                    return true;
                case expr_op_kind::div:
                    return zeros_of(x[1]);
                case expr_op_kind::pow:
                    return power_breaks(x[0], x[1]);
                default:
                    break;
            }

            return false;
        }

    private:
        // the most points: a tangent's, over a long range
        static D_CONSTEXPR_VAR std::size_t most = 1024;

        // call_breaks
        //   breaks_of's of the function _name of _x.
        bool
        call_breaks(
            const std::string&            _name,
            const std::vector<expr_term>& _x
        )
        {
            static const char* const entire[] = { "exp", "exp2", "expm1",
                                                  "sin", "cos", "sinh",
                                                  "cosh" };
            static const char* const real[]   = { "tanh", "atan", "asinh",
                                                  "asin", "acos", "acosh",
                                                  "sqrt", "cbrt", "abs",
                                                  "max", "min" };
            static const char* const above[]  = { "log", "log2", "log10",
                                                  "sign" };

            if (_name == "piecewise")
            {
                return branch_breaks(_x);
            }

            bool reals = true;

            for (std::size_t i = 0; i < _x.size(); ++i)
            {
                if (!breaks_of(_x[i]))
                {
                    return false;
                }

                reals = ( (reals) && (expr_known_real(_x[i], m_declared)) );
            }

            for (std::size_t i = 0; i < sizeof(entire) / sizeof(entire[0]); ++i)
            {
                if (_name == entire[i])
                {
                    return true;
                }
            }

            for (std::size_t i = 0; i < sizeof(real) / sizeof(real[0]); ++i)
            {
                if (_name == real[i])
                {
                    return reals;
                }
            }

            for (std::size_t i = 0; i < sizeof(above) / sizeof(above[0]); ++i)
            {
                if (_name == above[i])
                {
                    return ( (reals) && (zeros_of(_x[0])) );
                }
            }

            return ( (_name == "tan") &&
                     (turns_of(_x[0], value::ratio(1, 2))) );
        }

        // branch_breaks
        //   breaks_of's of piecewise: the numbers it changes at, and its
        // branches'.
        bool
        branch_breaks(
            const std::vector<expr_term>& _x
        )
        {
            for (std::size_t i = 0; i < _x.size(); ++i)
            {
                const bool condition = ( (i % 2 == 0) && (i + 1 < _x.size()) );
                value      at(0);
                bool       above     = false;

                if ( ( (!condition) && (!breaks_of(_x[i])) ) ||
                     ( (condition)                               &&
                       (expr_holds_variable(_x[i], m_variable))  &&
                       ( (!expr_threshold(_x[i], m_variable, above,
                                          at))                    ||
                         (!add(expr_number(at))) ) ) )
                {
                    return false;
                }
            }

            return true;
        }

        // power_breaks
        //   breaks_of's of _base ^ _power, beyond those of both.
        bool
        power_breaks(
            const expr_term& _base,
            const expr_term& _power
        )
        {
            value n(0);

            if (expr_known_positive(_base, m_declared))
            {
                return true;
            }

            return ( (expr_exact_number(_power, n))                &&
                     (expr_complex_real_number(n))                 &&
                     ( (expr_known_real(_base, m_declared)) ||
                       (expr_known_integer(_power, m_declared)) )  &&
                     ( (!(n < value(0))) || (zeros_of(_base)) ) );
        }

        // zeros_of
        //   whether every point where _term is 0 is known, and they, among
        // those found: a line's, a quadratic's, those of a product's factors,
        // of a sine and of a cosine.
        bool
        zeros_of(
            const expr_term& _term
        )
        {
            static const char* const logs[] = { "log", "log2", "log10",
                                                "acosh" };
            static const char* const same[] = { "sqrt", "cbrt", "abs", "sign",
                                                "sinh", "tanh", "asinh",
                                                "atan" };

            if ( (!expr_holds_variable(_term, m_variable)) ||
                 (expr_known_positive(_term, m_declared)) )
            {
                return true;
            }

            if (expr_is_application(_term))
            {
                const expr_op&                op = expr_op_of(_term);
                const std::vector<expr_term>& x  = expr_operands_of(_term);
                value                         n(0);

                // by the operator
                switch (op.kind)
                {
                    case expr_op_kind::mul:
                        return ( (zeros_of(x[0])) && (zeros_of(x[1])) );
                    case expr_op_kind::neg:
                    case expr_op_kind::pos:
                    case expr_op_kind::div:
                        return zeros_of(x[0]);
                    case expr_op_kind::pow:
                        return ( (expr_exact_number(x[1], n)) &&
                                 ( (n < value(0)) || (zeros_of(x[0])) ) );
                    case expr_op_kind::call:
                        if ( (op.function == "exp") || (op.function == "cosh") )
                        {
                            return expr_known_real(x[0], m_declared);
                        }

                        if ( (op.function == "sin") || (op.function == "tan") )
                        {
                            return turns_of(x[0], value(0));
                        }

                        if (op.function == "cos")
                        {
                            return turns_of(x[0], value::ratio(1, 2));
                        }

                        for (std::size_t i = 0;
                             i < sizeof(same) / sizeof(same[0]); ++i)
                        {
                            if (op.function == same[i])
                            {
                                return zeros_of(x[0]);
                            }
                        }

                        // where its argument is 1
                        for (std::size_t i = 0;
                             i < sizeof(logs) / sizeof(logs[0]); ++i)
                        {
                            if (op.function == logs[i])
                            {
                                return zeros_of(expr_simplify(
                                    expr_application(
                                        expr_op(expr_op_kind::sub), x[0],
                                        expr_number(value(1))), m_declared));
                            }
                        }

                        break;
                    default:
                        break;
                }
            }

            return roots_of(_term);
        }

        // roots_of
        //   zeros_of's of a line or a quadratic in the variable.
        bool
        roots_of(
            const expr_term& _term
        )
        {
            expr_term   c[3];
            long double x[3] = { 0.0L, 0.0L, 0.0L };

            if ( (!coefficients_of(_term, c)) || (!value_of(c[0], x[0])) ||
                 (!value_of(c[1], x[1]))      || (!value_of(c[2], x[2])) )
            {
                return false;
            }

            const expr_term less = expr_application(expr_op(expr_op_kind::neg),
                                                    c[1]);

            if (!(std::fabs(x[2]) > 0.0L))
            {
                return ( (std::fabs(x[1]) > 0.0L) &&
                         (add(ratio(expr_application(
                                        expr_op(expr_op_kind::neg), c[0]),
                                    c[1]))) );
            }

            // b ^ 2 - 4 a c
            if ((x[1] * x[1]) - (4.0L * x[2] * x[0]) < 0.0L)
            {
                return true;
            }

            const expr_term under = expr_application(
                expr_op(expr_op_kind::sub),
                expr_application(expr_op(expr_op_kind::pow), c[1],
                                 expr_number(value(2))),
                product(expr_number(value(4)), product(c[2], c[0])));
            const expr_term root  = expr_call(
                "sqrt", std::vector<expr_term>(1, under));
            const expr_term twice = product(expr_number(value(2)), c[2]);

            return ( (add(ratio(expr_application(expr_op(expr_op_kind::sub),
                                                 less, root),
                                twice))) &&
                     (add(ratio(expr_application(expr_op(expr_op_kind::add),
                                                 less, root),
                                twice))) );
        }

        // turns_of
        //   whether the points where _u is a whole number and _part of one
        // times pi are known, _u a line; and they, among those found.
        bool
        turns_of(
            const expr_term& _u,
            const value&     _part
        )
        {
            const long double pi      = std::acos(-1.0L);
            expr_term         c[3];
            long double       x[3]    = { 0.0L, 0.0L, 0.0L };
            long double       part    = 0.0L;
            long double       ends[2] = { m_from, m_to };

            if ( (!coefficients_of(_u, c)) || (!value_of(c[0], x[0]))  ||
                 (!value_of(c[1], x[1]))   || (!value_of(c[2], x[2]))  ||
                 (std::fabs(x[2]) > 0.0L)  || (!_part.to(part))        ||
                 (!std::isfinite(m_from))  || (!std::isfinite(m_to)) )
            {
                return false;
            }

            // the whole numbers from one end to the other
            for (int i = 0; i < 2; ++i)
            {
                ends[i] = (((ends[i] * x[1]) + x[0]) / pi) - part;
            }

            const long double least = std::ceil((std::min)(ends[0], ends[1]) -
                                                1.0e-9L);
            const long double last  = std::floor((std::max)(ends[0], ends[1]) +
                                                 1.0e-9L);

            if ( (!(last - least < static_cast<long double>(most))) ||
                 (std::fabs(least) > 1.0e15L) )
            {
                return false;
            }

            for (long double n = least; n <= last; n += 1.0L)
            {
                const value turn = value(static_cast<dj_math_imax>(n)) + _part;

                if (!add(ratio(expr_application(
                                   expr_op(expr_op_kind::sub),
                                   product(expr_number(turn),
                                           expr_constant("pi")),
                                   c[0]),
                               c[1])))
                {
                    return false;
                }
            }

            return true;
        }

        // coefficients_of
        //   whether _u is a polynomial of degree 2 or less in the variable; and
        // its coefficients, the number's first.
        bool
        coefficients_of(
            const expr_term& _u,
            expr_term      (&_out)[3]
        ) const
        {
            const expr_derivative_options brief(expr_derivative_form::powers);
            const expr_term               zero   = expr_number(value(0));
            const expr_result<expr_term>  first  = expr_derivative(
                _u, m_variable, m_declared, brief);
            const expr_result<expr_term>  second =
                ( (first.is_ok()) ? expr_derivative(first.value(), m_variable,
                                                    m_declared, brief)
                                  : first );

            if ( (second.is_err()) ||
                 (expr_holds_variable(second.value(), m_variable)) )
            {
                return false;
            }

            _out[0] = expr_simplify(expr_substitute(_u, m_variable, zero),
                                    m_declared);
            _out[1] = expr_simplify(expr_substitute(first.value(), m_variable,
                                                    zero), m_declared);
            _out[2] = expr_simplify(product(expr_number(value::ratio(1, 2)),
                                            second.value()), m_declared);

            return true;
        }

        // add
        //   the point _at, where it is a number between the two; whether it is
        // a number, and there is room for it.
        bool
        add(
            const expr_term& _at
        )
        {
            point       made;
            long double near_by = 0.0L;
            std::size_t i       = 0;

            made.at = expr_simplify(_at, m_declared);

            if ( (!value_of(made.at, made.x)) || (m_found.size() >= most) )
            {
                return false;
            }

            near_by = 1.0e-12L * (1.0L + std::fabs(made.x));

            // at an end, or beyond one
            if ( (!(made.x > m_from + near_by)) ||
                 (!(made.x < m_to - near_by)) )
            {
                return true;
            }

            while ( (i < m_found.size()) &&
                    (m_found[i].x < made.x - near_by) )
            {
                ++i;
            }

            // one it has
            if ( (i < m_found.size()) && (m_found[i].x < made.x + near_by) )
            {
                return true;
            }

            m_found.insert(m_found.begin() + static_cast<std::ptrdiff_t>(i),
                           made);

            return true;
        }

        // value_of, product, ratio
        //   whether _term is a real number, and it; and a term of two.
        static bool
        value_of(
            const expr_term& _term,
            long double&     _out
        )
        {
            const expr_result<long double> found =
                expr_evaluate<long double>(_term);

            _out = ( (found.is_ok()) ? found.value() : 0.0L );

            return ( (found.is_ok()) && (std::isfinite(found.value())) );
        }

        static expr_term
        product(
            const expr_term& _a,
            const expr_term& _b
        )
        {
            return expr_application(expr_op(expr_op_kind::mul), _a, _b);
        }

        static expr_term
        ratio(
            const expr_term& _a,
            const expr_term& _b
        )
        {
            return expr_application(expr_op(expr_op_kind::div), _a, _b);
        }

        std::string        m_variable;
        expr_declarations  m_declared;
        long double        m_from;
        long double        m_to;
        std::vector<point> m_found;
    };

    // 1.2.3
    // expr_value_from
    //   function: expr_limit_from's; but its value where _term is continuous.
    inline expr_limit_reached
    expr_value_from(
        const expr_term&         _term,
        const std::string&       _variable,
        const expr_term&         _point,
        bool                     _above,
        const expr_declarations& _declared,
        expr_antiderive_tally&   _tally,
        expr_term&               _out
    )
    {
        // at a bound not known above 0 the variable is a real number alone
        expr_declarations there = _declared;

        if (!expr_known_positive(_point, _declared))
        {
            there.at(_variable, expr_domain::real);
        }

        // where it is continuous, its value
        if ( (expr_infinite_point(_point) == 0) &&
             (expr_is_continuous(_term, _variable, there)) )
        {
            _out = expr_substitute(_term, _variable, _point);

            return expr_limit_reached::finite;
        }

        return expr_limit_from(_term, _variable, _point, _above, _declared,
                               _tally, _out);
    }

    // expr_agreement
    //   function: 1 where _value, a number, is the integral of _term from _from
    // to _to as expr_integrate computes it, in long double and 2^14 points at
    // most, to within 2^-36 of the greater of its size and 1; -1 where it is
    // not; and 0 where there is none to say.
    inline int
    expr_agreement(
        const expr_term&   _term,
        const std::string& _variable,
        long double        _from,
        long double        _to,
        const expr_term&   _value
    )
    {
        expr_quadrature_options options(expr_quadrature::automatic);

        options.precision = expr_working_precision::own;
        options.points    = 16384;
        options.tolerance = std::ldexp(1.0L, -38);

        const expr_result<long double> given = expr_evaluate<long double>(
            _value);
        const expr_result<long double> found = expr_integrate<long double>(
            _term, _variable, _from, _to, expr_bindings(), options);

        if ( (given.is_err()) || (found.is_err()) ||
             (!std::isfinite(found.value())) )
        {
            return 0;
        }

        const long double x    = given.value();
        const long double size = ( (std::fabs(x) > 1.0L) ? std::fabs(x)
                                                         : 1.0L );

        return ( (std::fabs(found.value() - x) <= std::ldexp(size, -36)) ? 1
                                                                         : -1 );
    }

    // 1.2.4
    // expr_integral_error
    //   function: expr_integral's error of _status, and why.
    inline expr_result<expr_term>
    expr_integral_error(
        expr_status        _status,
        const std::string& _why
    )
    {
        return err<expr_term, expr_error>(
            expr_error(_status, expr_no_offset, "expr_integral: " + _why));
    }

    // expr_not_below
    //   function: whether the bound _term is inf, or known not to be below 0.
    inline bool
    expr_not_below(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        return ( (expr_infinite_point(_term) > 0) ||
                 (expr_known_nonnegative(_term, _declared)) );
    }

    // expr_integral_found
    //   function: expr_integral's work, its terms sound: between two numbers
    // that of each piece from one break of the antiderivative to the next; and
    // between other terms, that of one continuous. _tally is expr_antiderive's.
    inline expr_result<expr_term>
    expr_integral_found(
        const expr_term&                   _term,
        const std::string&                 _variable,
        const expr_term&                   _from,
        const expr_term&                   _to,
        const expr_declarations&           _declared,
        const expr_antiderivative_options& _options,
        expr_antiderive_tally&             _tally
    )
    {
        typedef expr_limit_reached reached;

        expr_declarations inside = _declared;
        expr_term         ends[2] = { expr_simplify(_from, _declared),
                                      expr_simplify(_to, _declared) };
        long double       x[2]    = { 0.0L, 0.0L };
        bool              numbers = true;
        expr_term         found;

        // over no range
        if ( (expr_same_term(ends[0], ends[1])) &&
             (!expr_holds_matrix(_term, _declared)) )
        {
            return ok<expr_term, expr_error>(expr_number(value(0)));
        }

        // the variable a real number as the range's are, or one above 0
        inside.at(_variable,
                  ( ( (expr_not_below(ends[0], _declared)) &&
                      (expr_not_below(ends[1], _declared)) )
                        ? expr_domain::positive
                        : expr_domain::real ));

        const expr_term body = expr_simplify(_term, inside);

        // a literal's, by its elements'
        if ( (expr_is_application(body)) &&
             ( (expr_op_of(body).kind == expr_op_kind::vector)  ||
               (expr_op_of(body).kind == expr_op_kind::matrix)  ||
               (expr_op_of(body).kind == expr_op_kind::row) ) )
        {
            std::vector<expr_term> elements = expr_operands_of(body);

            for (std::size_t i = 0; i < elements.size(); ++i)
            {
                const expr_result<expr_term> element = expr_integral_found(
                    elements[i], _variable, _from, _to, _declared, _options,
                    _tally);

                if (element.is_err())
                {
                    return element;
                }

                elements[i] = element.value();
            }

            return ok<expr_term, expr_error>(
                expr_application(expr_op_of(body), elements));
        }

        if (!expr_antiderive(body, _variable, inside, _options, _tally, found))
        {
            return expr_integral_error(expr_status::no_closed_form,
                                       "no antiderivative by the rules");
        }

        found = expr_simplify(found, inside);

        // the bounds' values, and the lower of them first
        for (int i = 0; i < 2; ++i)
        {
            const expr_result<long double> at =
                expr_evaluate<long double>(ends[i]);

            numbers = ( (numbers) && (at.is_ok()) &&
                        (!std::isnan(at.value())) );
            x[i]    = ( (numbers) ? at.value() : 0.0L );
        }

        const bool down   = ( (numbers) && (x[1] < x[0]) );
        const bool smooth = expr_is_continuous(found, _variable, inside);

        if (down)
        {
            std::swap(ends[0], ends[1]);
            std::swap(x[0], x[1]);
        }

        // where it may break between them
        expr_break_finder breaks(_variable, inside, x[0], x[1]);
        const bool        known  = ( (numbers) && (!smooth) &&
                                     (breaks.breaks_of(found)) );
        const std::size_t pieces = 1 + ( (known) ? breaks.found().size() : 0 );
        expr_term         whole;

        for (std::size_t i = 0; i < pieces; ++i)
        {
            const expr_term at[2] = {
                ( (i == 0) ? ends[0] : breaks.found()[i - 1].at ),
                ( (i + 1 == pieces) ? ends[1] : breaks.found()[i].at ) };
            expr_term       of[2];

            for (int side = 0; side < 2; ++side)
            {
                const reached to = expr_value_from(
                    found, _variable, at[side], (side == 0), inside, _tally,
                    of[side]);

                if (to == reached::unknown)
                {
                    return expr_integral_error(
                        expr_status::no_closed_form,
                        "a limit of the antiderivative at a bound, or where "
                        "it breaks between them, is not known");
                }

                if (to != reached::finite)
                {
                    return expr_integral_error(
                        expr_status::no_convergence,
                        "the antiderivative has no finite limit at a bound, "
                        "or between them");
                }
            }

            const expr_term piece = expr_application(
                expr_op(expr_op_kind::sub), of[1], of[0]);

            whole = ( (i == 0) ? piece
                               : expr_application(expr_op(expr_op_kind::add),
                                                  whole, piece) );
        }

        whole = expr_plainest(
            ( (down) ? expr_application(expr_op(expr_op_kind::neg), whole)
                     : whole ),
            _variable, _declared, _options);

        // continuous by its form, or as the integral computed has it
        const int agrees =
            ( ( (smooth) || (!numbers) || (!_options.proved) )
                  ? 0
                  : expr_agreement(body, _variable, ( (down) ? x[1] : x[0] ),
                                   ( (down) ? x[0] : x[1] ), whole) );

        return ( ( (smooth) || (agrees == 1) || ( (known) && (agrees == 0) ) )
                     ? ok<expr_term, expr_error>(whole)
                     : expr_integral_error(
                           expr_status::no_closed_form,
                           "the antiderivative is not known to be continuous "
                           "between the bounds") );
    }

    // 1.2.5
    // expr_integral_finder
    //   class: what finds an integral by _variable, for its cases
    // (antiderivative_case.hpp): of the integrand and the two bounds.
    class expr_integral_finder
        : public expr_case_finder
    {
    public:
        expr_integral_finder(
            const std::string&                 _variable,
            const expr_declarations&           _declared,
            const expr_antiderivative_options& _options
        )
            : expr_case_finder(),
              m_variable(_variable),
              m_declared(_declared),
              m_options(_options)
        {}

        expr_result<expr_term>
        found(
            const std::vector<expr_term>& _terms,
            expr_antiderive_tally&        _tally
        ) D_OVERRIDE
        {
            return expr_integral_found(_terms[0], m_variable, _terms[1],
                                       _terms[2], m_declared, m_options,
                                       _tally);
        }

        bool
        is_answer(
            const expr_term&              _answer,
            const std::vector<expr_term>& _terms
        ) D_OVERRIDE
        {
            expr_antiderive_tally        tally(false);
            const expr_result<expr_term> there = found(_terms, tally);

            return ( (there.is_ok()) &&
                     (expr_is_same(_answer, there.value(), _answer,
                                   m_declared)) );
        }

        const std::string&
        variable() const D_OVERRIDE
        {
            return m_variable;
        }

        std::vector<expr_term>
        parts_of(
            const expr_term&         _answer,
            const expr_declarations& _declared
        ) D_OVERRIDE
        {
            std::vector<expr_term> made;

            expr_divided_by(_answer, m_variable, _declared, false, made);

            return made;
        }

    private:
        std::string                 m_variable;
        expr_declarations           m_declared;
        expr_antiderivative_options m_options;
    };

NS_END  // internal

// 1.3    What an entry gives
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.3.1
    // expr_answered
    //   function: _finder's answer of _terms, as _options have what may be 0:
    // by cases; or refused, by _who, where it takes a part that matters not to
    // be; or as it is. And what it says of itself, to _report where it is not
    // null: what it is refused for, too. None of an integrand that has no value
    // whatever its variables are (simplify.hpp's expr_lacks_value); and the
    // error no_memory, where memory ran out (memory_reserve.hpp).
    inline expr_result<expr_term>
    expr_answered(
        expr_case_finder&                  _finder,
        const std::vector<expr_term>&      _terms,
        const expr_declarations&           _declared,
        const expr_antiderivative_options& _options,
        const char*                        _who,
        expr_antiderivative_report*        _report
    )
    {
        if (expr_lacks_value(expr_simplify(_terms[0], _declared)))
        {
            return err<expr_term, expr_error>(
                expr_error(expr_status::no_closed_form,
                           expr_no_offset,
                           std::string(_who) +
                               ": an integrand that has no value"));
        }

        const std::vector<expr_term> none;
        const bool                   cases   =
            (_options.generic == expr_generic::cases);
        const bool                   refuses =
            (_options.generic == expr_generic::refused);
        expr_antiderive_tally        tally( (cases) || (refuses) ||
                                            (_report != D_NULLPTR) );
        const expr_result<expr_term> answer =
            ( (cases) ? expr_by_cases(_finder, _terms, _declared, none,
                                      _options.steps, tally)
                      : _finder.found(_terms, tally) );

        if (_report != D_NULLPTR)
        {
            _report->steps = tally.steps;
            _report->assumed.clear();
        }

        // stopped, and not refused
        if (expr_memory_reserve::is_short())
        {
            return err<expr_term, expr_error>(expr_no_memory());
        }

        if ( (cases) || (!tally.asked) || (answer.is_err()) )
        {
            return answer;
        }

        const std::vector<expr_case> taken = expr_cases_of(
            _finder, _terms, answer.value(), tally.assumed, none, _declared,
            (_report == D_NULLPTR));

        if (_report != D_NULLPTR)
        {
            for (std::size_t i = 0; i < taken.size(); ++i)
            {
                _report->assumed.push_back(taken[i].part);
            }

            _report->assumed.insert(_report->assumed.end(), tally.told.begin(),
                                    tally.told.end());
        }

        return ( ( (refuses) && (!taken.empty()) )
                     ? err<expr_term, expr_error>(
                           expr_error(expr_status::no_closed_form,
                                      expr_no_offset,
                                      std::string(_who) +
                                          ": no antiderivative by the rules "
                                          "but one that divides by what may "
                                          "be 0"))
                     : answer );
    }

    // expr_integral_exact
    //   function: expr_integral's answer, its terms sound, with no report: what
    // the fold of a value and simplification ask.
    inline expr_result<expr_term>
    expr_integral_exact(
        const expr_term&                   _term,
        const std::string&                 _variable,
        const expr_term&                   _from,
        const expr_term&                   _to,
        const expr_declarations&           _declared,
        const expr_antiderivative_options& _options
    )
    {
        const expr_term      terms[3] = { _term, _from, _to };
        expr_integral_finder finder(_variable, _declared, _options);

        return expr_answered(finder,
                             std::vector<expr_term>(terms, terms + 3),
                             _declared,
                             _options,
                             "expr_integral",
                             D_NULLPTR);
    }

NS_END  // internal


//==============================================================================
// 2.  THE ENTRIES, DEFINED
//==============================================================================

// 2.1    An antiderivative
//------------------------------------------------------------------------------
// 2.1.1
// expr_antiderivative
//   function: antiderivative.hpp's 1.1.1, defined.
D_NODISCARD D_MATH_EXPR_FN expr_result<expr_term>
expr_antiderivative(
    const expr_term&                   _term,
    const std::string&                 _variable,
    const expr_declarations&           _declared,
    const expr_antiderivative_options& _options,
    expr_antiderivative_report*        _report
)
{
    const expr_declaration of = expr_domain_of(_declared, _variable);

    // a term made by default
    if (_term.empty())
    {
        return err<expr_term, expr_error>(
            expr_error(expr_status::missing_operand,
                       expr_no_offset,
                       "expr_antiderivative: a term made by default, with "
                       "none"));
    }

    // the calls a fold refuses
    const expr_result<bool> checked = internal::expr_calls_checked(_term);

    if (checked.is_err())
    {
        return err<expr_term, expr_error>(checked.error());
    }

    // by a matrix or a quaternion
    if ( (of.domain == expr_domain::matrix) ||
         (of.domain == expr_domain::quaternion) )
    {
        return err<expr_term, expr_error>(
            expr_error(expr_status::no_closed_form,
                       expr_no_offset,
                       "expr_antiderivative: by a matrix or a quaternion"));
    }

    internal::expr_slope_finder finder(_variable, _declared, _options,
                                       D_NULLPTR);

    return internal::expr_answered(finder,
                                   std::vector<expr_term>(1, _term),
                                   _declared,
                                   _options,
                                   "expr_antiderivative",
                                   _report);
}

// 2.2    An integral
//------------------------------------------------------------------------------
// 2.2.1
// expr_integral
//   function: antiderivative.hpp's 1.2.1, defined.
D_NODISCARD D_MATH_EXPR_FN expr_result<expr_term>
expr_integral(
    const expr_term&                   _term,
    const std::string&                 _variable,
    const expr_term&                   _from,
    const expr_term&                   _to,
    const expr_declarations&           _declared,
    const expr_antiderivative_options& _options,
    expr_antiderivative_report*        _report
)
{
    const expr_term              given[3] = { _term, _from, _to };
    const std::vector<expr_term> terms(given, given + 3);

    // each made, and its calls sound
    for (std::size_t i = 0; i < terms.size(); ++i)
    {
        if (terms[i].empty())
        {
            return err<expr_term, expr_error>(
                expr_error(expr_status::missing_operand,
                           expr_no_offset,
                           "expr_integral: a term made by default, with "
                           "none"));
        }

        const expr_result<bool> checked =
            internal::expr_calls_checked(terms[i]);

        if (checked.is_err())
        {
            return err<expr_term, expr_error>(checked.error());
        }

        if ( (i > 0) &&
             (internal::expr_holds_variable(terms[i], _variable)) )
        {
            return err<expr_term, expr_error>(
                expr_error(expr_status::bad_binding,
                           expr_no_offset,
                           "expr_integral: a bound reads the variable of "
                           "integration"));
        }
    }

    internal::expr_integral_finder finder(_variable, _declared, _options);

    return internal::expr_answered(finder,
                                   terms,
                                   _declared,
                                   _options,
                                   "expr_integral",
                                   _report);
}

NS_END  // math
NS_END  // djinterp

#endif  // C++11, where the language is defined, nothing it needs being read


#endif  // DJINTERP_MATH_EXPR_INTEGRAL_EXACT_HPP
