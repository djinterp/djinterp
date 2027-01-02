/*******************************************************************************
* djinterp [math]                                                    numeric.hpp
*
* Numeric calculus: a term's definite integral, and its derivative at a
* point, computed in a floating-point type; roadmap Phase 4's second item,
* 4b.
*   THE INTEGRAL is computed by a rule that adapts, over a finite range or an
* infinite one, in pairs of doubles by default, or in the type where the
* integrand has no value there (quadrature_method.hpp, S708): to the type's
* last place where it can be, and refused, no_convergence, where the estimate
* of its error is past the tolerance. It is what a text's own integral(f, x, a,
* b) is computed as (binder.hpp, program.hpp).
*   ONE OF FOUR RULES may be asked for instead, calculus/integration.hpp's in
* the integral's type (quadrature_rule.hpp), over the term compiled once for it
* (program.hpp): its variable of integration in the first slot, its other
* variables bound as the typed fold binds them (S700). The trapezoidal,
* Simpson's and Gauss and Legendre's rules do integration.hpp's operations in
* its order, so that in double, evaluated as double, each gives its bits (on
* the x87, which keeps a sum wider, Gauss and Legendre's can differ in the last
* place); Romberg's extrapolation goes level by level until two diagonals agree
* within a tolerance, a level from the sixth on, or its levels are spent,
* no_convergence (S701, S702). A bound that is not finite gives each of the
* four a NaN, as an integrand's NaN does any rule: the arithmetic's errors are
* values (S703).
*   THE DERIVATIVE AT A POINT is a difference over the same program: central,
* forward or backward, of a step chosen for the type and the point and made
* exact in it, or Ridders' extrapolation of central differences, the best of
* its table (S704). Where the symbolic derivative (derivative.hpp) exists,
* evaluating it is the exact way; this is the way for any term.
*   ERRORS. The compiled term's, as the typed fold would give them, and
* unbound_variable for a variable other than the one integrated or
* differentiated that the bindings do not give, the first the fold reads;
* no_convergence where an integral has none within its tolerance, or Romberg's
* levels are spent.
*   STEPS. Step 26 (4b) filled both entries, chunk 99; until then each
* answered expr_status::not_yet. S708's chunk, 108, added the rules that adapt,
* infinite ranges and an integral's report, and moved the four rules to
* quadrature_rule.hpp.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp, whose handle's integrate and derivative_at call
* it. expr_integrate<T>(term, name, a, b) and expr_derivative_at<T>(term,
* name, x) compute a definite integral, a or b an infinity too, and a
* derivative at a point in float, double or long double; bindings give the
* term's other variables, and an expr_quadrature, or expr_quadrature_options
* and expr_difference_options (numeric_options.hpp), choose how. A peak far
* narrower than the range, at neither end of it, may be passed over: ask for
* more pieces, or cut the range where it is.
*
* OPTIONS
* -------
*   numeric_options.hpp's: a definite integral's rule, subintervals, levels,
* pieces, points, precision, tolerance and what that is relative to; a
* derivative at a point's difference and step.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) section 2 is the language's own source's alone. cfg_expr.h's
* D_CFG_MATH_EXPR_QUADRATURE* and D_CFG_MATH_EXPR_DIFFERENCE give the options
* made by default (numeric_options.hpp). It compiles from C++11, as the run-time
* language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/numeric.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ENTRIES
    -----------
    1.  An integral, and a derivative at a point
         1.  expr_integrate_as
             expr_derivative_as
         2.  expr_integrate<Type>
         3.  expr_derivative_at<Type>
2.  NUMERIC CALCULUS
    ----------------
    1.  The integrand
         1.  expr_numeric_function
         2.  expr_numeric_function_of
    2.  The differences
         1.  expr_scale_of
         2.  expr_difference_in
         3.  expr_ridders_in
    3.  The entries' work
         1.  expr_adapted_as
         2.  expr_integrate_as
         3.  expr_derivative_as
*/

#ifndef DJINTERP_MATH_EXPR_NUMERIC_HPP
#define DJINTERP_MATH_EXPR_NUMERIC_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>  // std::string
// djinterp
#include "../../config/cpp/expr/cfg_expr.h"  // D_INTERNAL_MATH_EXPR_DEFINED
#include "../math_common.hpp"                // NS_MATH
#include "./evaluate.hpp"                    // expr_bindings
#include "./expr_common.hpp"                 // expr_result, expr_floating
#include "./numeric_options.hpp"             // expr_quadrature_options, ...
#include "./term.hpp"                        // expr_term


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE ENTRIES
//==============================================================================

// 1.1    An integral, and a derivative at a point
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.1.1
    // expr_integrate_as, expr_derivative_as
    //   functions: the work of 1.1.2's entries and of 1.1.3's, for a Type of
    // the three, which section 2 defines.
    template<typename Type>
    expr_result<Type>
    expr_integrate_as(
        const expr_term&               _term,
        const std::string&             _variable,
        Type                           _from,
        Type                           _to,
        const expr_bindings&           _bindings,
        const expr_quadrature_options& _options,
        expr_quadrature_report*        _report
    );

    template<typename Type>
    expr_result<Type>
    expr_derivative_as(
        const expr_term&               _term,
        const std::string&             _variable,
        Type                           _point,
        const expr_bindings&           _bindings,
        const expr_difference_options& _options
    );

NS_END  // internal

// 1.1.2
// expr_integrate<Type>
/**
 * @brief The definite integral of a term in a variable, in float, double or
 *        long double.
 *
 * @param[in]  _term      the integrand.
 * @param[in]  _variable  the variable of integration; a binding of it is
 *                        passed over.
 * @param[in]  _from      the lower bound, an infinity too for a rule that
 *                        adapts.
 * @param[in]  _to        the upper bound, as _from; below it, the integral is
 *                        the negative of the one from _to to _from.
 * @param[in]  _bindings  the values of the integrand's other variables.
 * @param[in]  _options   the rule, and what each rule asks (numeric_options.
 *                        hpp).
 * @param[out] _report    what the integral says of itself, its error's
 *                        estimate and the points read, where it is not null.
 * @return the integral from _from to _to; a NaN where a bound is one, or an
 *         infinity for one of calculus/integration.hpp's rules, or where the
 *         integrand is one at a point the rule takes, or over a piece of a
 *         rule's that adapts; or the compiled term's error, unbound_variable
 *         for another variable no binding gives, or no_convergence where there
 *         is no integral within the tolerance.
 */
template<typename Type>
D_NODISCARD expr_result<Type>
expr_integrate(
    const expr_term&               _term,
    const std::string&             _variable,
    Type                           _from,
    Type                           _to,
    const expr_bindings&           _bindings = expr_bindings(),
    const expr_quadrature_options& _options  = expr_quadrature_options(),
    expr_quadrature_report*        _report   = D_NULLPTR
)
{
    D_STATIC_ASSERT(internal::expr_floating<Type>::value,
                    "expr_integrate<Type>: Type is float, double or long "
                    "double.");

    return internal::expr_integrate_as<Type>(_term,
                                             _variable,
                                             _from,
                                             _to,
                                             _bindings,
                                             _options,
                                             _report);
}

/**
 * @brief The definite integral of a term in a variable by a rule, the rest
 *        of the options as made by default.
 *
 * @param[in] _term      the integrand.
 * @param[in] _variable  the variable of integration; a binding of it is
 *                       passed over.
 * @param[in] _from      the lower bound.
 * @param[in] _to        the upper bound.
 * @param[in] _bindings  the values of the integrand's other variables.
 * @param[in] _rule      the rule; what it asks as expr_quadrature_options
 *                       makes it by default.
 * @return as the entry taking options gives it.
 */
template<typename Type>
D_NODISCARD expr_result<Type>
expr_integrate(
    const expr_term&     _term,
    const std::string&   _variable,
    Type                 _from,
    Type                 _to,
    const expr_bindings& _bindings,
    expr_quadrature      _rule
)
{
    return expr_integrate<Type>(_term,
                                _variable,
                                _from,
                                _to,
                                _bindings,
                                expr_quadrature_options(_rule));
}

// 1.1.3
// expr_derivative_at<Type>
/**
 * @brief The derivative of a term by a variable at a point, numerically,
 *        in float, double or long double.
 *
 * @param[in] _term      the term.
 * @param[in] _variable  the variable; a binding of it is passed over.
 * @param[in] _point     the point.
 * @param[in] _bindings  the values of the term's other variables.
 * @param[in] _options   the difference and its step.
 * @return the derivative at _point, a NaN where the term is one at a point
 *         the difference takes; or the compiled term's error, or
 *         unbound_variable for another variable no binding gives.
 */
template<typename Type>
D_NODISCARD expr_result<Type>
expr_derivative_at(
    const expr_term&               _term,
    const std::string&             _variable,
    Type                           _point,
    const expr_bindings&           _bindings = expr_bindings(),
    const expr_difference_options& _options  = expr_difference_options()
)
{
    D_STATIC_ASSERT(internal::expr_floating<Type>::value,
                    "expr_derivative_at<Type>: Type is float, double or long "
                    "double.");

    return internal::expr_derivative_as<Type>(_term,
                                              _variable,
                                              _point,
                                              _bindings,
                                              _options);
}

NS_END  // math
NS_END  // djinterp

#if D_INTERNAL_MATH_EXPR_DEFINED

// std
#include <cmath>    // std::fabs, std::sqrt, std::cbrt, std::pow
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <vector>   // std::vector
// djinterp
#include "./program.hpp"          // expr_compile, expr_variables,
                                  // expr_bound_in, expr_integral_task
#include "./quadrature_rule.hpp"  // expr_rule_in

NS_DJINTERP
NS_MATH


//==============================================================================
// 2.  NUMERIC CALCULUS
//==============================================================================

// 2.1    The integrand
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // expr_numeric_function
    //   struct: a term compiled for Type, as a function of one variable: the
    // program, and the values of its slots, the variable's first, the
    // others bound. Called at a point, it runs the program there.
    template<typename Type>
    struct expr_numeric_function
    {
        expr_program<Type> program;
        std::vector<Type>  slots;

        Type
        operator()(
            Type _point
        )
        {
            slots[0] = _point;

            return program.run(slots.data());
        }
    };

    // 2.1.2
    // expr_numeric_function_of
    //   function: _term as a function of _variable in Type, its other
    // variables bound by _bindings, as the typed fold binds them; or the
    // compiler's error, or unbound_variable for the first other variable,
    // in the fold's order, no binding gives.
    template<typename Type>
    expr_result<expr_numeric_function<Type> >
    expr_numeric_function_of(
        const expr_term&     _term,
        const std::string&   _variable,
        const expr_bindings& _bindings
    )
    {
        typedef expr_numeric_function<Type> function;

        const std::vector<std::string> read  = expr_variables(_term);
        std::vector<std::string>       names(1, _variable);

        // the variable's slot first, then the others, in the fold's order
        for (std::size_t i = 0; i < read.size(); ++i)
        {
            if (read[i] != _variable)
            {
                names.push_back(read[i]);
            }
        }

        expr_result<expr_program<Type> > compiled =
            expr_compile<Type>(_term, names);

        if (compiled.is_err())
        {
            return err<function, expr_error>(compiled.error());
        }

        function made;

        made.program = compiled.value();
        made.slots.assign(names.size(), expr_typed<Type>::nan());

        // the others' values, as the fold takes them
        for (std::size_t i = 1; i < names.size(); ++i)
        {
            const value* bound = _bindings.find(names[i]);

            if (bound == D_NULLPTR)
            {
                return err<function, expr_error>(expr_unbound(names[i]));
            }

            made.slots[i] = expr_typed<Type>::bound(*bound);
        }

        return ok<function, expr_error>(made);
    }

NS_END  // internal

// 2.2    The differences
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.2.1
    // expr_scale_of
    //   function: the greater of 1 and _x's magnitude, by which a step is
    // made to the point.
    template<typename Type>
    Type
    expr_scale_of(
        Type _x
    )
    {
        return ( (std::fabs(_x) > Type(1.0)) ? std::fabs(_x) : Type(1.0) );
    }

    // 2.2.2
    // expr_difference_in
    //   function: the central, forward or backward difference of _f at _x,
    // its step _step where it is above 0, else the type's epsilon's cube
    // root (central) or square root times the point's scale; each step made
    // exact in Type, the distance between the points the difference takes.
    template<typename Type, typename Function>
    Type
    expr_difference_in(
        Function&       _f,
        Type            _x,
        expr_difference _method,
        Type            _step
    )
    {
        const Type epsilon = std::numeric_limits<Type>::epsilon();
        const Type scale   = expr_scale_of(_x);

        // central: the points x - h and x + h
        if (_method == expr_difference::central)
        {
            const Type h     = ( (_step > Type(0.0))
                                     ? _step
                                     : std::cbrt(epsilon) * scale );
            const Type above = _x + h;
            const Type below = _x - h;

            return (_f(above) - _f(below)) / (above - below);
        }

        const Type h = ( (_step > Type(0.0)) ? _step
                                             : std::sqrt(epsilon) * scale );

        // forward: x and x + h
        if (_method == expr_difference::forward)
        {
            const Type above = _x + h;

            return (_f(above) - _f(_x)) / (above - _x);
        }

        const Type below = _x - h;

        // backward: x - h and x
        return (_f(_x) - _f(below)) / (_x - below);
    }

    // 2.2.3
    // expr_ridders_in
    //   function: Ridders' extrapolation of central differences of _f at
    // _x: ten steps, the first _step where it is above 0, else an eighth of
    // the point's scale, each the last over 1.4; Neville's table of their
    // differences, extrapolated; the entry of least error estimate, until
    // the error grows past twice the least.
    template<typename Type, typename Function>
    Type
    expr_ridders_in(
        Function& _f,
        Type      _x,
        Type      _step
    )
    {
        const std::size_t ntab   = 10;
        const Type        con    = Type(1.4);
        const Type        con2   = con * con;
        const Type        safe   = Type(2.0);
        Type              h      = ( (_step > Type(0.0))
                                         ? _step
                                         : expr_scale_of(_x) / Type(8.0) );
        std::vector<Type> table(ntab * ntab, Type(0.0));
        Type              error  = (std::numeric_limits<Type>::max)();
        Type              answer = Type(0.0);

        table[0] = (_f(_x + h) - _f(_x - h)) / (Type(2.0) * h);
        answer   = table[0];

        for (std::size_t i = 1; i < ntab; ++i)
        {
            Type factor = con2;

            h               /= con;
            table[i * ntab]  = (_f(_x + h) - _f(_x - h)) / (Type(2.0) * h);

            // each order of the extrapolation
            for (std::size_t j = 1; j <= i; ++j)
            {
                const Type next  = (table[i * ntab + j - 1] * factor -
                                    table[(i - 1) * ntab + j - 1]) /
                                   (factor - Type(1.0));
                const Type left  = std::fabs(next -
                                             table[i * ntab + j - 1]);
                const Type right = std::fabs(next -
                                             table[(i - 1) * ntab + j - 1]);
                const Type guess = ( (left > right) ? left : right );

                table[i * ntab + j]  = next;
                factor              *= con2;

                if (guess <= error)
                {
                    error  = guess;
                    answer = next;
                }
            }

            // the error grown past twice the least: no better entry follows
            if (std::fabs(table[i * ntab + i] -
                          table[(i - 1) * ntab + i - 1]) >= safe * error)
            {
                break;
            }
        }

        return answer;
    }

NS_END  // internal

// 2.3    The entries' work
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.3.1
    // expr_adapted_as
    //   function: expr_integrate_as's by a rule that adapts: a text's own
    // integral, of the same body and bounds, under the same options.
    template<typename Type>
    expr_result<Type>
    expr_adapted_as(
        const expr_term&               _term,
        const std::string&             _variable,
        Type                           _from,
        Type                           _to,
        const expr_bindings&           _bindings,
        const expr_quadrature_options& _options,
        expr_quadrature_report&        _report
    )
    {
        // a term made by default
        if (_term.empty())
        {
            return err<Type, expr_error>(expr_no_term());
        }

        expr_bound        bound;
        expr_context      context;
        expr_program_note note;

        bound.binding  = expr_binding::integral;
        bound.body     = _term;
        bound.variable = _variable;
        bound.bounds.push_back(expr_number(value(_from)));
        bound.bounds.push_back(expr_number(value(_to)));
        context.integrals = _options;
        context.failures  = expr_failure::value;

        const expr_result<Type> found = expr_bound_in<Type>(
            ok<expr_bound, expr_error>(bound), _bindings, context, &note);

        _report = note.integral;

        // the term's error, or an unbound variable's; or its value
        if ( (found.is_err()) ||
             (note.settled) )
        {
            return found;
        }

        return err<Type, expr_error>(
            expr_error(expr_status::no_convergence,
                       expr_no_offset,
                       "expr_integrate<Type>: no integral within the "
                       "tolerance, of " + std::to_string(note.integral.points) +
                           " points"));
    }

    // 2.3.2
    // expr_integrate_as
    //   function: 1.1.1's, defined.
    template<typename Type>
    expr_result<Type>
    expr_integrate_as(
        const expr_term&               _term,
        const std::string&             _variable,
        Type                           _from,
        Type                           _to,
        const expr_bindings&           _bindings,
        const expr_quadrature_options& _options,
        expr_quadrature_report*        _report
    )
    {
        expr_quadrature_report  own;
        expr_quadrature_report& report = ( (_report != D_NULLPTR) ? *_report
                                                                  : own );

        report = expr_quadrature_report();

        if (expr_integral_task::adapts(_options))
        {
            return expr_adapted_as(_term, _variable, _from, _to, _bindings,
                                   _options, report);
        }

        expr_result<expr_numeric_function<Type> > made =
            expr_numeric_function_of<Type>(_term, _variable, _bindings);

        // the term's error, or an unbound variable's
        if (made.is_err())
        {
            return err<Type, expr_error>(made.error());
        }

        expr_numeric_function<Type> f     = made.value();
        const Type                  limit =
            (std::numeric_limits<Type>::max)();

        // a bound not finite: a NaN
        if ( (!(std::fabs(_from) <= limit)) ||
             (!(std::fabs(_to) <= limit)) )
        {
            return ok<Type, expr_error>(std::numeric_limits<Type>::quiet_NaN());
        }

        Type answer = Type(0.0);

        // Romberg's levels spent
        if (!expr_rule_in(f, _from, _to, _options, answer))
        {
            return err<Type, expr_error>(
                expr_error(expr_status::no_convergence,
                           expr_no_offset,
                           "expr_integrate<Type>: Romberg's extrapolation did "
                           "not converge in " +
                               std::to_string(_options.levels) + " levels"));
        }

        return ok<Type, expr_error>(answer);
    }

    // 2.3.3
    // expr_derivative_as
    //   function: 1.1.1's, defined.
    template<typename Type>
    expr_result<Type>
    expr_derivative_as(
        const expr_term&               _term,
        const std::string&             _variable,
        Type                           _point,
        const expr_bindings&           _bindings,
        const expr_difference_options& _options
    )
    {
        expr_result<expr_numeric_function<Type> > made =
            expr_numeric_function_of<Type>(_term, _variable, _bindings);

        // the term's error, or an unbound variable's
        if (made.is_err())
        {
            return err<Type, expr_error>(made.error());
        }

        expr_numeric_function<Type> f    = made.value();
        const Type                  step = static_cast<Type>(_options.step);

        return ok<Type, expr_error>(
            ( (_options.method == expr_difference::ridders)
                  ? expr_ridders_in(f, _point, step)
                  : expr_difference_in(f, _point, _options.method, step) ));
    }

NS_END  // internal

NS_END  // math
NS_END  // djinterp

// read whole: integral_exact.hpp may be, once what else it needs is
#define D_INTERNAL_MATH_EXPR_READ_NUMERIC 1

// djinterp
#include "./integral_exact.hpp"  // expr_integral_exact, which reads this whole

#endif  // D_INTERNAL_MATH_EXPR_DEFINED

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_NUMERIC_HPP
