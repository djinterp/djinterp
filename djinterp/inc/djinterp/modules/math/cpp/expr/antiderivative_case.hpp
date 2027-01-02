/*******************************************************************************
* djinterp [math]                                        antiderivative_case.hpp
*
* What an antiderivative takes for granted (antiderivative.hpp): the parts that
* do not read the variable and were taken not to be 0, which of them matter, and
* the answer where one is 0.
*   THE PARTS are what the answer divides by, or takes a logarithm of, and what
* the rules needed not to be 0 on the way (antiderivative_rational.hpp's taken),
* or a limit took so (limit_exact.hpp's not_nothing), which the answer may not
* show: n + 1 of x ^ n's, a - b of 1 / ((x + a) * (x + b))'s.
* Each is taken apart into its factors. One is 0 where one of its variables has
* the value that the others give it, found where the part is of the first degree
* in it: n = -1, a = b.
*   WHICH MATTER. A part does not where the integrand has no value there, as a's
* in 1 / (a * x), or divides by it itself, as by a ^ 2 + b ^ 2; where the answer
* is right there too; and where the domains declared leave no such value, as n's
* of x ^ n with an n declared positive.
*   REFUSED (expr_generic::refused) is an answer with a part that matters.
*   BY CASES (expr_generic::cases) an answer is piecewise: for each part that
* matters, where it is 0, the answer for the integrand with that value in its
* place, itself by cases; and otherwise the answer found. A part whose zero is
* not found, or where there is no answer, is a condition of the last branch,
* that it is not 0: the answer has no value there, and no wrong one.
*   STEPS. S797's chunk, 114, made this header.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp: expr_antiderivative and expr_integral ask it.
*
* OPTIONS
* -------
*   expr_antiderivative_options' generic (antiderivative_options.hpp).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it is the language's own source's alone, and empty for a program.
* It compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/antiderivative_case.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT IS TAKEN NOT TO BE 0
    -------------------------
    1.  Its parts
         1.  expr_antiderive_tally
         2.  expr_divided_by
         3.  expr_case_options
             expr_zero_parts
             expr_zero_among
             expr_is_zero
             expr_zero_never
         4.  expr_calls_of
             expr_plainest
         5.  expr_zero
             expr_zero_found
             expr_zero_covered
    2.  Where they are 0
         1.  expr_zero_allowed
         2.  expr_case_numbers
             expr_case_value
             expr_has_value
             expr_is_same
2.  THE CASES
    ---------
    1.  Of an answer
         1.  expr_case_finder
             expr_divides_by_zero
             expr_is_whole
         2.  expr_case
             expr_there
             expr_cases_of
             expr_by_cases
         3.  expr_split_cases
*/

#ifndef DJINTERP_MATH_EXPR_ANTIDERIVATIVE_CASE_HPP
#define DJINTERP_MATH_EXPR_ANTIDERIVATIVE_CASE_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_INTERNAL_MATH_EXPR_DEFINED) )

// std
#include <cmath>    // std::hypot, std::isfinite
#include <cstddef>  // std::size_t, std::ptrdiff_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../complex.hpp"         // math::complex
#include "../math_common.hpp"     // NS_MATH
#include "../value.hpp"           // value
#include "./antiderivative_options.hpp" // expr_antiderivative_options
#include "./antiderivative_rule.hpp"    // expr_antiderivative_solver
#include "./binder.hpp"           // expr_bound_of, expr_holds_variable, ...
#include "./complex_kind.hpp"     // expr_complex_of, ..._real_number
#include "./derivative.hpp"       // expr_derivative
#include "./domain.hpp"           // expr_declarations, expr_known_positive
#include "./evaluate.hpp"         // expr_evaluate, expr_bindings
#include "./expr_common.hpp"      // expr_result
#include "./operator.hpp"         // expr_op, expr_op_kind
#include "./simplify.hpp"         // expr_simplify
#include "./substitute.hpp"       // expr_substitute
#include "./term.hpp"             // expr_term


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  WHAT IS TAKEN NOT TO BE 0
//==============================================================================

// 1.1    Its parts
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.1.1
    // expr_antiderive_tally
    //   struct: what is kept on the way to an answer: whether anyone asks what
    // was taken not to be 0; how many products the rules made; the parts that
    // they or a limit took so, as they met them, which the answer may not show;
    // and those that read a name bound within the answer, which were seen to
    // there (integral_exact.hpp), and matter.
    struct expr_antiderive_tally
    {
        bool                   asked;
        std::size_t            steps;
        std::vector<expr_term> assumed;
        std::vector<expr_term> told;

        explicit expr_antiderive_tally(
            bool _asked
        )
            : asked(_asked),
              steps(0),
              assumed(),
              told()
        {}
    };

    // 1.1.2
    // expr_divided_by
    //   function: what _term has no value without: that does not read _variable
    // and is not 0, or the term has no value whatever _variable is: what it
    // divides by, a logarithm's argument, and but for _strictly the base of a
    // power that may be below 0; of a product its factors that do not read it;
    // each added to _out. Not what reads a name that a call within it binds.
    inline void
    expr_divided_by(
        const expr_term&         _term,
        const std::string&       _variable,
        const expr_declarations& _declared,
        bool                     _strictly,
        std::vector<expr_term>&  _out
    )
    {
        if (!expr_is_application(_term))
        {
            return;
        }

        const expr_op&                op       = expr_op_of(_term);
        const std::vector<expr_term>& operands = expr_operands_of(_term);

        // a call that binds a name: what its body has that reads it is its own
        if (expr_binding_of(op) != expr_binding::none)
        {
            const expr_result<expr_bound> bound = expr_bound_of(_term);
            std::vector<expr_term>        within;

            if (bound.is_err())
            {
                return;
            }

            expr_divided_by(bound.value().body, _variable,
                            expr_declared_inside(bound.value(), _declared),
                            _strictly, within);

            for (std::size_t i = 0; i < bound.value().bounds.size(); ++i)
            {
                expr_divided_by(bound.value().bounds[i], _variable, _declared,
                                _strictly, _out);
            }

            for (std::size_t i = 0; i < within.size(); ++i)
            {
                if (!expr_holds_variable(within[i], bound.value().variable))
                {
                    _out.push_back(within[i]);
                }
            }

            return;
        }

        for (std::size_t i = 0; i < operands.size(); ++i)
        {
            expr_divided_by(operands[i], _variable, _declared, _strictly, _out);
        }

        const std::size_t of   = ( (op.kind == expr_op_kind::div) ? 1 : 0 );
        const bool        asks =
            ( (op.kind == expr_op_kind::div)            ||
              ( (op.kind == expr_op_kind::pow)  &&
                (!_strictly)                    &&
                (!expr_known_nonnegative(operands[1],
                                         _declared)) )  ||
              ( (op.kind == expr_op_kind::call)  &&
                (operands.size() == 1)           &&
                ( (op.function == "log")   ||
                  (op.function == "log2")  ||
                  (op.function == "log10") ) ) );

        if (!asks)
        {
            return;
        }

        // the factors of it, each a product in turn
        std::vector<expr_term> factors(1, operands[of]);

        while (!factors.empty())
        {
            const expr_term factor = factors.back();

            factors.pop_back();

            if (!expr_holds_variable(factor, _variable))
            {
                _out.push_back(factor);
            }
            else if ( (expr_is_application(factor)) &&
                      (expr_op_of(factor).kind == expr_op_kind::mul) )
            {
                const std::vector<expr_term>& each = expr_operands_of(factor);

                factors.insert(factors.end(), each.begin(), each.end());
            }
        }

        return;
    }

    // 1.1.3
    // expr_case_options
    //   function: the options of what is asked of a part: what does not read
    // the variable is taken for a number that is not 0.
    inline expr_antiderivative_options
    expr_case_options()
    {
        expr_antiderivative_options options;

        options.generic = expr_generic::assumed;

        return options;
    }

    // expr_zero_parts
    //   function: the parts of _part one of which is 0 where it is, each added
    // to _out: of a product its factors, of a quotient what is above, of a
    // power its base, of a root or a magnitude its argument, and of log(u) u -
    // 1; and of a fraction the factors of what is above, as 1 - a and 1 + a of
    // 1 - a ^ 2. Not what reads no variable, nor what is known not to be 0.
    inline void
    expr_zero_parts(
        const expr_term&         _part,
        const expr_declarations& _declared,
        std::vector<expr_term>&  _out
    )
    {
        std::vector<std::string> names;

        expr_read_variables(_part, names);

        if ( (names.empty()) ||
             (expr_known_positive(_part, _declared)) )
        {
            return;
        }

        if (expr_is_application(_part))
        {
            const expr_op&                op       = expr_op_of(_part);
            const std::vector<expr_term>& operands = expr_operands_of(_part);
            const bool                    call     =
                ( (op.kind == expr_op_kind::call) && (operands.size() == 1) );

            if (op.kind == expr_op_kind::mul)
            {
                for (std::size_t i = 0; i < operands.size(); ++i)
                {
                    expr_zero_parts(operands[i], _declared, _out);
                }

                return;
            }

            // but of 0 ^ b, which b says
            if ( (op.kind == expr_op_kind::div)      ||
                 (op.kind == expr_op_kind::neg)      ||
                 (op.kind == expr_op_kind::pos)      ||
                 ( (op.kind == expr_op_kind::pow) &&
                   (!expr_is_number(operands[0])) )  ||
                 ( (call) && ( (op.function == "sqrt")  ||
                               (op.function == "cbrt")  ||
                               (op.function == "abs") ) ) )
            {
                expr_zero_parts(operands[0], _declared, _out);

                return;
            }

            if ( (call) && (op.function == "exp") )
            {
                return;
            }

            if ( (call) && (op.function == "log") )
            {
                expr_zero_parts(
                    expr_simplify(
                        expr_application(expr_op(expr_op_kind::sub),
                                         operands[0], expr_number(value(1))),
                        _declared),
                    _declared, _out);

                return;
            }
        }

        // a fraction, or a polynomial, of one of them
        for (std::size_t i = 0; i < names.size(); ++i)
        {
            const expr_antiderivative_options options = expr_case_options();
            expr_antiderivative_solver        solver(options, names[i],
                                                     _declared);
            std::vector<expr_term>            lines;

            if (solver.zeros_in(_part, lines))
            {
                for (std::size_t j = 0; j < lines.size(); ++j)
                {
                    expr_zero_parts(expr_simplify(lines[j], _declared),
                                    _declared, _out);
                }

                return;
            }
        }

        _out.push_back(_part);

        return;
    }

    // expr_zero_among
    //   function: whether _part is a number times one of _parts: 0 where that
    // is, and nowhere else.
    inline bool
    expr_zero_among(
        const expr_term&              _part,
        const std::vector<expr_term>& _parts,
        const expr_declarations&      _declared
    )
    {
        for (std::size_t i = 0; i < _parts.size(); ++i)
        {
            value number(0);

            if ( (expr_same_term(_part, _parts[i])) ||
                 (expr_exact_number(
                     expr_simplify(
                         expr_application(expr_op(expr_op_kind::div), _part,
                                          _parts[i]),
                         _declared),
                     number)) )
            {
                return true;
            }
        }

        return false;
    }

    // expr_is_zero
    //   function: whether _term is the number 0, simplified, or by the rules of
    // an antiderivative's forms, whatever its variables are.
    inline bool
    expr_is_zero(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        const expr_term                   plain   = expr_simplify(_term,
                                                                  _declared);
        const expr_antiderivative_options options = expr_case_options();
        const std::string                 none;
        value                             number(1);

        if (expr_exact_number(plain, number))
        {
            return expr_is_exactly(number, 0);
        }

        expr_antiderivative_solver solver(options, none, _declared);

        return solver.is_nothing(plain);
    }

    // expr_zero_never
    //   function: whether _term is not 0 where none of _nonzero is: each part
    // of it is one of those (expr_zero_among).
    inline bool
    expr_zero_never(
        const expr_term&              _term,
        const expr_declarations&      _declared,
        const std::vector<expr_term>& _nonzero
    )
    {
        std::vector<expr_term> parts;

        expr_zero_parts(_term, _declared, parts);

        for (std::size_t i = 0; i < parts.size(); ++i)
        {
            if (!expr_zero_among(parts[i], _nonzero, _declared))
            {
                return false;
            }
        }

        // the number 0 has no part
        return !expr_is_zero(_term, _declared);
    }

    // 1.1.4
    // expr_calls_of
    //   function: how many functions _term calls, but for roots.
    inline std::size_t
    expr_calls_of(
        const expr_term& _term
    )
    {
        if (!expr_is_application(_term))
        {
            return 0;
        }

        const expr_op&                op = expr_op_of(_term);
        const std::vector<expr_term>& x  = expr_operands_of(_term);
        std::size_t                   n  =
            ( ( (op.kind == expr_op_kind::call) && (op.function != "sqrt") &&
                (op.function != "cbrt") )
                  ? 1
                  : 0 );

        for (std::size_t i = 0; i < x.size(); ++i)
        {
            n += expr_calls_of(x[i]);
        }

        return n;
    }

    // expr_plainest
    //   function: _term, which does not read _variable, simplified, and as the
    // forms write it, its functions' values those they know: the one that calls
    // fewer functions, or the smaller.
    inline expr_term
    expr_plainest(
        const expr_term&                   _term,
        const std::string&                 _variable,
        const expr_declarations&           _declared,
        const expr_antiderivative_options& _options
    )
    {
        const expr_term            plain = expr_simplify(_term, _declared);
        expr_antiderivative_solver forms(_options, _variable, _declared);
        expr_term                  other;

        if (!forms.valued(plain, other))
        {
            return plain;
        }

        other = expr_simplify(other, _declared);

        const std::size_t calls[2] = { expr_calls_of(plain),
                                       expr_calls_of(other) };

        return ( ( (calls[1] < calls[0]) ||
                   ( (calls[1] == calls[0]) &&
                     (expr_size_of(other) <= expr_size_of(plain)) ) )
                     ? other
                     : plain );
    }

    // 1.1.5
    // expr_zero
    //   struct: where a part is 0: at a value of one of its variables, which
    // the others give.
    struct expr_zero
    {
        std::string variable;
        expr_term   at;
    };

    // expr_zero_found
    //   function: whether _part is of the first degree in one of its variables,
    // so that it is 0 at one value of it, whatever the others are; and that, to
    // _out. By a variable that a number multiplies there, first; or by one that
    // something else does which is not 0 where none of _nonzero is, or beside
    // which there is something that is not: that is 0 only where the first is
    // not. _part is made that variable less its value, as it is where a 1
    // multiplies it, or n + 1 for n = -1.
    inline bool
    expr_zero_found(
        expr_term&                    _part,
        const expr_declarations&      _declared,
        const std::vector<expr_term>& _nonzero,
        expr_zero&                    _out
    )
    {
        std::vector<std::string> names;

        expr_read_variables(_part, names);

        for (int known = 0; known < 2; ++known)
        {
            for (std::size_t i = 0; i < names.size(); ++i)
            {
                const expr_result<expr_term> slope =
                    expr_derivative(_part, names[i], _declared);
                value                        number(0);
                value                        other(0);

                if ( (slope.is_err()) ||
                     (expr_holds_variable(slope.value(), names[i])) )
                {
                    continue;
                }

                const bool      exact = expr_exact_number(slope.value(),
                                                          number);
                const expr_term rest  = expr_simplify(
                    expr_substitute(_part, names[i], expr_number(value(0))),
                    _declared);

                // 0 times it; or no number does
                if ( (exact) ? (expr_is_exactly(number, 0))
                             : ( (known == 0)                           ||
                                 ( (!expr_zero_never(slope.value(),
                                                     _declared,
                                                     _nonzero))  &&
                                   (!expr_zero_never(rest, _declared,
                                                     _nonzero)) ) ) )
                {
                    continue;
                }

                _out.variable = names[i];
                _out.at       = expr_plainest(
                    expr_application(
                        expr_op(expr_op_kind::neg),
                        expr_application(expr_op(expr_op_kind::div), rest,
                                         slope.value())),
                    names[i], _declared, expr_case_options());

                // less a number below 0, or anything else
                if ( (expr_exact_number(_out.at, other))  &&
                     (expr_complex_real_number(other))    &&
                     (other < value(0)) )
                {
                    _part = expr_application(expr_op(expr_op_kind::add),
                                             expr_variable(names[i]),
                                             expr_number(-other));
                }
                else if ( (!exact) || (!expr_is_exactly(number, 1)) )
                {
                    _part = expr_simplify(
                        expr_application(expr_op(expr_op_kind::sub),
                                         expr_variable(names[i]), _out.at),
                        _declared);
                }

                return true;
            }
        }

        return false;
    }

    // expr_zero_covered
    //   function: whether _part is 0 at zeros of _zeros alone: a polynomial of
    // one of its variables of as many of those as its degree is.
    inline bool
    expr_zero_covered(
        const expr_term&              _part,
        const std::vector<expr_zero>& _zeros,
        const expr_declarations&      _declared
    )
    {
        std::vector<std::string> names;

        expr_read_variables(_part, names);

        for (std::size_t i = 0; i < names.size(); ++i)
        {
            expr_term last = _part;
            bool      good = true;
            bool      any  = false;

            for (std::size_t j = 0; ( (good) && (j < _zeros.size()) ); ++j)
            {
                if ( (_zeros[j].variable != names[i]) ||
                     (!expr_is_zero(expr_substitute(_part, names[i],
                                                    _zeros[j].at),
                                    _declared)) )
                {
                    continue;
                }

                const expr_result<expr_term> slope =
                    expr_derivative(last, names[i], _declared);

                any  = true;
                good = slope.is_ok();
                last = ( (good) ? slope.value() : last );
            }

            value number(0);

            // as many slopes on a number is left, and not 0
            if ( (any) && (good) && (expr_exact_number(last, number)) &&
                 (!expr_is_exactly(number, 0)) )
            {
                return true;
            }
        }

        return false;
    }

NS_END  // internal

// 1.2    Where they are 0
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.2.1
    // expr_zero_allowed
    //   function: whether _zero's variable may have that value, for all that
    // _declared says of its domain.
    inline bool
    expr_zero_allowed(
        const expr_zero&         _zero,
        const expr_declarations& _declared
    )
    {
        const expr_declaration of = expr_domain_of(_declared, _zero.variable);
        value                  number(0);
        const bool             exact = expr_exact_number(_zero.at, number);

        // a number that is not real, or not whole
        if ( (exact) &&
             ( ( (of.is_real()) && (!expr_complex_real_number(number)) )   ||
               ( (of.domain == expr_domain::integer) &&
                 (!expr_known_integer(_zero.at, _declared)) ) ) )
        {
            return false;
        }

        // or not above 0
        return ( (of.domain != expr_domain::positive) ||
                 (!expr_known_nonnegative(
                     expr_simplify(
                         expr_application(expr_op(expr_op_kind::neg),
                                          _zero.at),
                         _declared),
                     _declared)) );
    }

    // 1.2.2
    // expr_case_numbers
    //   function: the _i-th of 8 sets of numbers for _names, each of its domain
    // as _declared has it: above 0 in two of them; all below 0 in the next, and
    // every other one in two more; and three such again, not real, where a
    // domain has numbers of those.
    inline expr_bindings
    expr_case_numbers(
        const std::vector<std::string>& _names,
        const expr_declarations&        _declared,
        std::size_t                     _i
    )
    {
        expr_bindings at;

        for (std::size_t j = 0; j < _names.size(); ++j)
        {
            const expr_declaration of   = expr_domain_of(_declared, _names[j]);
            const double           turn = static_cast<double>(
                ((j * 37u) + (_i * 53u) + 11u) % 97u) / 97.0;
            const double           x    = 0.3 + (2.2 * turn);
            const bool             down =
                ( (of.domain != expr_domain::positive) &&
                  ( (_i == 2) || (_i == 5) ||
                    ( (_i > 2) && ((_i + j) % 2 == 0) ) ) );

            if (of.domain == expr_domain::integer)
            {
                const int n = static_cast<int>(2u + (3u * _i) + (5u * j));

                at.at(_names[j], value( (down) ? -n : n ));
            }
            else if ( (of.is_real()) || (_i < 5) )
            {
                at.at(_names[j], value( (down) ? -x : x ));
            }
            else
            {
                at.at(_names[j],
                      expr_complex_of(math::complex<double>(
                          (down) ? -x : x, 0.2 + (0.3 * turn))));
            }
        }

        return at;
    }

    // expr_case_value
    //   function: whether _term has a finite value, a complex number, at the
    // numbers _at; and it, to _out.
    inline bool
    expr_case_value(
        const expr_term&       _term,
        const expr_bindings&   _at,
        math::complex<double>& _out
    )
    {
        const expr_result<math::complex<double> > found =
            expr_evaluate<math::complex<double> >(_term, _at);

        if ( (found.is_err())                        ||
             (!std::isfinite(found.value().real()))  ||
             (!std::isfinite(found.value().imag())) )
        {
            return false;
        }

        _out = found.value();

        return true;
    }

    // expr_has_value
    //   function: whether _term may have a value: it has one at one of the sets
    // of numbers (expr_case_numbers); or it is no term of numbers alone, a
    // matrix, one of its rows or a quaternion, or no fold computes it, which
    // tells nothing.
    inline bool
    expr_has_value(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        std::vector<std::string> names;
        math::complex<double>    x;
        bool                     has =
            ( (expr_holds_matrix(_term, _declared))      ||
              (expr_holds_quaternion(_term, _declared))  ||
              ( (expr_is_application(_term)) &&
                (expr_op_of(_term).kind == expr_op_kind::row) ) );

        expr_read_variables(_term, names);

        for (std::size_t i = 0; ( (!has) && (i < 8) ); ++i)
        {
            const expr_bindings at = expr_case_numbers(names, _declared, i);

            has = ( (expr_case_value(_term, at, x)) ||
                    (expr_evaluate<math::complex<double> >(_term, at)
                         .is_err()) );
        }

        return has;
    }

    // expr_is_same
    //   function: whether _a is _b, and _whole has a value, at each of the sets
    // of numbers where _b has one, two of them at least.
    inline bool
    expr_is_same(
        const expr_term&         _a,
        const expr_term&         _b,
        const expr_term&         _whole,
        const expr_declarations& _declared
    )
    {
        std::vector<std::string> names;
        bool                     same = true;
        int                      good = 0;

        expr_read_variables(_a, names);
        expr_read_variables(_b, names);
        expr_read_variables(_whole, names);

        for (std::size_t i = 0; ( (same) && (i < 8) ); ++i)
        {
            const expr_bindings   at = expr_case_numbers(names, _declared, i);
            math::complex<double> a;
            math::complex<double> b;
            math::complex<double> whole;

            if (!expr_case_value(_b, at, b))
            {
                continue;
            }

            same = ( (expr_case_value(_a, at, a))          &&
                     (expr_case_value(_whole, at, whole))  &&
                     (std::hypot(a.real() - b.real(), a.imag() - b.imag()) <=
                          1.0e-7 * (1.0 + std::hypot(b.real(), b.imag()))) );
            ++good;
        }

        return ( (same) && (good >= 2) );
    }

NS_END  // internal


//==============================================================================
// 2.  THE CASES
//==============================================================================

// 2.1    Of an answer
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // expr_case_finder
    //   class: what finds an answer from its terms, an integrand first, and
    // tells whether one it is given is an answer: an antiderivative's, or an
    // integral's (integral_exact.hpp).
    class expr_case_finder
    {
    public:
        expr_case_finder()
        {}

        virtual ~expr_case_finder()
        {}

        // found
        //   the answer of _terms, simplified, or why there is none; and what
        // the rules made and took for it, added to _tally.
        virtual expr_result<expr_term>
        found(
            const std::vector<expr_term>& _terms,
            expr_antiderive_tally&        _tally
        ) = 0;

        // is_answer
        //   whether _answer is one of _terms, as far as numbers tell
        // (expr_is_same).
        virtual bool
        is_answer(
            const expr_term&              _answer,
            const std::vector<expr_term>& _terms
        ) = 0;

        // variable
        //   the variable of integration.
        virtual const std::string&
        variable() const = 0;

        // parts_of
        //   what _answer has no value without (expr_divided_by).
        virtual std::vector<expr_term>
        parts_of(
            const expr_term&         _answer,
            const expr_declarations& _declared
        ) = 0;

        // is_met
        //   whether _zero's variable may have that value there.
        virtual bool
        is_met(
            const expr_zero&         _zero,
            const expr_declarations& _declared
        )
        {
            return expr_zero_allowed(_zero, _declared);
        }

    private:
        expr_case_finder(const expr_case_finder&);
        expr_case_finder& operator=(const expr_case_finder&);
    };

    // expr_divides_by_zero
    //   function: whether _term divides by 0, or takes a logarithm of it, as it
    // is written, whatever _variable is.
    inline bool
    expr_divides_by_zero(
        const expr_term&         _term,
        const std::string&       _variable,
        const expr_declarations& _declared
    )
    {
        std::vector<expr_term> by;
        bool                   none = true;

        expr_divided_by(_term, _variable, _declared, true, by);

        for (std::size_t i = 0; ( (none) && (i < by.size()) ); ++i)
        {
            none = !expr_is_zero(by[i], _declared);
        }

        return !none;
    }

    // expr_is_whole
    //   function: whether _term has a value only where each part of it has: no
    // call of piecewise in it, nor one that binds a variable.
    inline bool
    expr_is_whole(
        const expr_term& _term
    )
    {
        if (!expr_is_application(_term))
        {
            return true;
        }

        const expr_op&                op       = expr_op_of(_term);
        const std::vector<expr_term>& operands = expr_operands_of(_term);
        bool                          whole    =
            ( (expr_binding_of(op) == expr_binding::none) &&
              ( (op.kind != expr_op_kind::call) ||
                (op.function != "piecewise") ) );

        for (std::size_t i = 0; ( (whole) && (i < operands.size()) ); ++i)
        {
            whole = expr_is_whole(operands[i]);
        }

        return whole;
    }

    // 2.1.2
    // expr_case
    //   struct: a part taken not to be 0 that matters; whether where it is 0
    // was found, and where; and the terms there.
    struct expr_case
    {
        expr_term              part;
        bool                   found;
        expr_zero              zero;
        std::vector<expr_term> terms;
    };

    // expr_there
    //   function: each of _terms where _zero is, simplified.
    inline std::vector<expr_term>
    expr_there(
        const std::vector<expr_term>& _terms,
        const expr_zero&              _zero,
        const expr_declarations&      _declared
    )
    {
        std::vector<expr_term> made;

        for (std::size_t i = 0; i < _terms.size(); ++i)
        {
            made.push_back(expr_simplify(
                expr_substitute(_terms[i], _zero.variable, _zero.at),
                _declared));
        }

        return made;
    }

    // expr_cases_of
    //   function: the parts that matter to _answer, _terms' answer where none
    // of _nonzero is 0 (the banner's), each once: of what it divides by, and of
    // _assumed; and not what the integrand has no value without itself. First
    // those whose zero is found, by those before them too; and with _first no
    // more than one.
    inline std::vector<expr_case>
    expr_cases_of(
        expr_case_finder&             _finder,
        const std::vector<expr_term>& _terms,
        const expr_term&              _answer,
        const std::vector<expr_term>& _assumed,
        const std::vector<expr_term>& _nonzero,
        const expr_declarations&      _declared,
        bool                          _first
    )
    {
        std::vector<expr_term> known = _nonzero;
        std::vector<expr_term> met;
        std::vector<expr_zero> zeros;
        std::vector<expr_term> taken = _finder.parts_of(_answer, _declared);
        std::vector<expr_term> own;
        std::vector<expr_term> parts;
        std::vector<expr_case> made;
        const bool             whole = expr_is_whole(_terms[0]);

        taken.insert(taken.end(), _assumed.begin(), _assumed.end());

        // the integrand's own
        if (whole)
        {
            expr_divided_by(_terms[0], _finder.variable(), _declared, true,
                            own);
        }

        for (std::size_t i = 0; i < own.size(); ++i)
        {
            expr_zero_parts(expr_simplify(own[i], _declared), _declared, known);
        }

        met = known;

        for (std::size_t i = 0; i < taken.size(); ++i)
        {
            expr_zero_parts(expr_simplify(taken[i], _declared), _declared,
                            parts);
        }

        while ( (!parts.empty()) &&
                ( (!_first) || (made.empty()) ) )
        {
            expr_case   one;
            std::size_t at   = 0;
            bool        past = false;

            one.found = false;

            // the first whose zero is found, or the first
            for (std::size_t i = 0; ( (!one.found) && (i < parts.size()) ); ++i)
            {
                one.part  = parts[i];
                one.found = expr_zero_found(one.part, _declared, known,
                                            one.zero);
                at        = ( (one.found) ? i : 0 );
            }

            one.part = ( (one.found) ? one.part : parts[0] );
            parts.erase(parts.begin() + static_cast<std::ptrdiff_t>(at));

            // 0 only where one before it is
            for (std::size_t i = 0; ( (one.found) && (!past) &&
                                      (i < met.size()) ); ++i)
            {
                past = expr_is_zero(expr_substitute(met[i], one.zero.variable,
                                                    one.zero.at),
                                    _declared);
            }

            if ( (past) ||
                 ( (!one.found) &&
                   ( (expr_zero_among(one.part, met, _declared)) ||
                     (expr_zero_covered(one.part, zeros, _declared)) ) ) )
            {
                continue;
            }

            met.push_back(one.part);

            if (one.found)
            {
                const expr_term of    = expr_substitute(
                    _terms[0], one.zero.variable, one.zero.at);
                const expr_term there = expr_substitute(
                    _answer, one.zero.variable, one.zero.at);

                zeros.push_back(one.zero);
                one.terms = expr_there(_terms, one.zero, _declared);

                // never there, or with no integrand there
                if ( (!_finder.is_met(one.zero, _declared))  ||
                     ( (whole) &&
                       (expr_divides_by_zero(of, _finder.variable(),
                                             _declared)) )   ||
                     (!expr_has_value(of, _declared)) )
                {
                    known.push_back(one.part);

                    continue;
                }

                // or the same answer, which divides by no 0
                if ( (!expr_divides_by_zero(there, _finder.variable(),
                                            _declared)) &&
                     (_finder.is_answer(there, one.terms)) )
                {
                    continue;
                }
            }

            known.push_back(one.part);
            made.push_back(one);
        }

        return made;
    }

    // expr_by_cases
    //   function: _terms' answer by cases (the banner's), where none of
    // _nonzero is 0: each case's own by cases too, until the rules have made
    // more than _most products in all, where it is not 0; and what they made,
    // added to _tally.
    inline expr_result<expr_term>
    expr_by_cases(
        expr_case_finder&             _finder,
        const std::vector<expr_term>& _terms,
        const expr_declarations&      _declared,
        const std::vector<expr_term>& _nonzero,
        std::size_t                   _most,
        expr_antiderive_tally&        _tally
    );

    // 2.1.3
    // expr_split_cases
    //   function: whether _terms' integrand is a sum or a literal, some part of
    // which has fewer of _cases than the whole, and each has an answer by
    // cases; and that of those, to _out: two cases of two parts, not the four
    // of both at once.
    inline bool
    expr_split_cases(
        expr_case_finder&             _finder,
        const std::vector<expr_term>& _terms,
        const std::vector<expr_case>& _cases,
        const expr_declarations&      _declared,
        const std::vector<expr_term>& _nonzero,
        std::size_t                   _most,
        expr_antiderive_tally&        _tally,
        expr_term&                    _out
    )
    {
        if ( (_cases.size() < 2) ||
             (!expr_is_application(_terms[0])) )
        {
            return false;
        }

        const expr_op_kind     kind  = expr_op_of(_terms[0]).kind;
        std::vector<expr_term> parts = expr_operands_of(_terms[0]);

        if ( (kind != expr_op_kind::add)     &&
             (kind != expr_op_kind::sub)     &&
             (kind != expr_op_kind::neg)     &&
             (kind != expr_op_kind::vector)  &&
             (kind != expr_op_kind::matrix)  &&
             (kind != expr_op_kind::row) )
        {
            return false;
        }

        bool fewer = false;

        // the cases that each has
        for (std::size_t i = 0; i < parts.size(); ++i)
        {
            std::size_t has = 0;

            for (std::size_t j = 0; j < _cases.size(); ++j)
            {
                std::vector<std::string> names;
                bool                     reads = true;

                expr_read_variables(_cases[j].part, names);

                for (std::size_t k = 0; k < names.size(); ++k)
                {
                    reads = ( (reads) &&
                              (expr_holds_variable(parts[i], names[k])) );
                }

                has += ( (reads) ? 1u : 0u );
            }

            fewer = ( (fewer) || (has < _cases.size()) );
        }

        if (!fewer)
        {
            return false;
        }

        for (std::size_t i = 0; i < parts.size(); ++i)
        {
            std::vector<expr_term> terms = _terms;

            terms[0] = parts[i];

            const expr_result<expr_term> found = expr_by_cases(
                _finder, terms, _declared, _nonzero, _most, _tally);

            if (found.is_err())
            {
                return false;
            }

            parts[i] = found.value();
        }

        _out = expr_application(expr_op_of(_terms[0]), parts);

        return true;
    }

    inline expr_result<expr_term>
    expr_by_cases(
        expr_case_finder&             _finder,
        const std::vector<expr_term>& _terms,
        const expr_declarations&      _declared,
        const std::vector<expr_term>& _nonzero,
        std::size_t                   _most,
        expr_antiderive_tally&        _tally
    )
    {
        expr_antiderive_tally        own(true);
        const expr_result<expr_term> answer = _finder.found(_terms, own);

        _tally.steps += own.steps;

        if (answer.is_err())
        {
            return answer;
        }

        const std::vector<expr_case> cases = expr_cases_of(
            _finder, _terms, answer.value(), own.assumed, _nonzero, _declared,
            false);
        std::vector<expr_term>       known = _nonzero;
        std::vector<expr_term>       branches;
        expr_term                    guard;
        expr_term                    split;

        if (expr_split_cases(_finder, _terms, cases, _declared, _nonzero, _most,
                             _tally, split))
        {
            return ok<expr_term, expr_error>(split);
        }

        for (std::size_t i = 0; i < cases.size(); ++i)
        {
            const expr_case& one = cases[i];
            bool             has = ( (one.found) &&
                                     ( (_most == 0) ||
                                       (_tally.steps <= _most) ) );

            // the answer there
            if (has)
            {
                const expr_result<expr_term> found = expr_by_cases(
                    _finder, one.terms, _declared,
                    expr_there(known, one.zero, _declared), _most, _tally);

                has = found.is_ok();

                if (has)
                {
                    branches.push_back(expr_application(
                        expr_op(expr_op_kind::eq),
                        expr_variable(one.zero.variable), one.zero.at));
                    branches.push_back(found.value());
                }
            }

            // none: no value there
            if (!has)
            {
                const expr_term other = expr_application(
                    expr_op(expr_op_kind::ne), one.part,
                    expr_number(value(0)));

                guard = ( (guard.empty())
                              ? other
                              : expr_application(
                                    expr_op(expr_op_kind::logical_and), guard,
                                    other) );
            }

            known.push_back(one.part);
        }

        if ( (branches.empty()) && (guard.empty()) )
        {
            return answer;
        }

        if (!guard.empty())
        {
            branches.push_back(guard);
        }

        branches.push_back(answer.value());

        return ok<expr_term, expr_error>(
            expr_branch_identities(expr_call("piecewise", branches),
                                   _declared));
    }

NS_END  // internal
NS_END  // math
NS_END  // djinterp

// read whole: integral_exact.hpp may be, once what else it needs is
#define D_INTERNAL_MATH_EXPR_READ_ANTIDERIVATIVE_CASE 1

// djinterp
#include "./integral_exact.hpp"  // expr_integral_exact, which reads this whole

#endif  // C++11, where the language is defined


#endif  // DJINTERP_MATH_EXPR_ANTIDERIVATIVE_CASE_HPP
