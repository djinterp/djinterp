/*******************************************************************************
* djinterp [math]                                                  summation.hpp
*
* Sums, products, infinite series, limits and Taylor polynomials of terms;
* roadmap Phase 4's third item, 4c.
*   A SUM OR PRODUCT binds an index variable to each integer from one bound to
* the other, and adds or multiplies the term's values there, the term compiled
* once for the type (program.hpp), as numeric.hpp's integrals are; a sum's
* additions are compensated by default (summation_options.hpp). AN INFINITE
* SERIES, from a bound on, is computed in pairs of doubles, whatever the type,
* by the method its terms allow that is nearest (series_method.hpp), to the
* type's last place where that can be; where its terms do not shrink, or none
* is within the tolerance, no_convergence. A LIMIT is found numerically: the
* term evaluated at steps halving towards the point, from either side or both,
* and Richardson's extrapolation of those values to the point; at an infinite
* point, in 1/x. Values that grow without bound give an infinity; sides that
* differ, or values that settle on none, no_convergence. A TAYLOR POLYNOMIAL
* is symbolic: the term's derivatives (derivative.hpp) at the point, each over
* its order's factorial, times the variable's distance from the point to that
* power, simplified.
*   ITS NAME. Until chunk 48 this header was series.hpp, the name of the
* compile-time language's calculus/series.hpp; it is named for what step 27
* fills it with, sums and products and the series and limits made of them
* (S400).
*   AS CALLS of a text, sum(f, k, a, b) and the rest (binder.hpp), a fold
* computes the first four itself (evaluate.hpp), by the same methods
* (summation_method.hpp, series_method.hpp). A call of taylor is symbolic, and
* expr_expand writes each one out as its polynomial, the innermost first,
* before a term is folded, compiled, simplified or differentiated; its order
* is a whole number the call gives, of D_CFG_MATH_EXPR_TAYLOR_ORDER at most.
*   STEPS. Step 27 (4c), its first part, filled every entry, chunk 100; its
* second part added expr_expand, and moved the methods to
* summation_method.hpp, below the folds; its third gave the series' its own
* header and a working precision.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp, whose handle has a member for each:
*     m::parse("1 / k ^ 2").series<double>("k", 1)        // pi^2 / 6
*     m::expr_series_report report;                       // its error
*     m::parse("sin(k) / k").series<double>("k", 1, m::expr_bindings(),
*                                           m::expr_series_options(),
*                                           &report);     // (pi - 1) / 2
*     m::parse("sin(x) / x").limit<double>("x", 0)        // 1
*     m::parse("exp(x)").taylor("x", m::expr_number(m::value(0)), 4)
*
* OPTIONS
* -------
*   The index's bounds, the limit's point and the Taylor order are
* arguments; the rest are summation_options.hpp's: a sum's summation, a
* series' method, most terms, tolerance and working precision, and a limit's
* side, first step and tolerance.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_EXPR_TAYLOR_ORDER (modules/math/config/cpp/expr/cfg_expr.h):
* the greatest order of a call of taylor written out, 64 by default, 0 for
* any. cfg_expr.h's other knobs give its options' defaults
* (summation_options.hpp). It compiles from C++11, as the run-time language
* does, and is empty below it.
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
    1.  The entries
         1.  expr_sum<Type>
         2.  expr_product<Type>
2.  INFINITE SERIES
    ---------------
    1.  The entry
         1.  expr_series<Type>
3.  LIMITS
    ------
    1.  The entry
         1.  expr_limit<Type>
4.  TAYLOR SERIES
    -------------
    1.  The symbolic entries
         1.  expr_taylor
    2.  In a term
         1.  expr_holds_taylor
             expr_taylor_order
         2.  expr_expand_bound
         3.  expr_expand
*/

#ifndef DJINTERP_MATH_EXPR_SUMMATION_HPP
#define DJINTERP_MATH_EXPR_SUMMATION_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../config/cpp/expr/cfg_expr.h"  // D_CFG_MATH_EXPR_TAYLOR_ORDER
#include "../../c/core/math_common.h"     // dj_math_imax
#include "../math_common.hpp"             // NS_MATH
#include "../value.hpp"                   // value
#include "./binder.hpp"                   // expr_bound_of, expr_binding_of
#include "./derivative.hpp"               // expr_derivative
#include "./domain.hpp"                   // expr_declarations
#include "./evaluate.hpp"                 // expr_bindings
#include "./expr_common.hpp"              // expr_result, expr_floating
#include "./numeric.hpp"                  // expr_numeric_function_of
#include "./operator.hpp"                 // expr_op, expr_op_kind
#include "./program.hpp"                  // expr_bound_in
#include "./simplify.hpp"                 // expr_simplify
#include "./substitute.hpp"               // expr_substitute
#include "./summation_method.hpp"         // expr_compensated, ...
#include "./summation_options.hpp"        // expr_sum_options, ...
#include "./term.hpp"                     // expr_term


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  SUMS AND PRODUCTS
//==============================================================================

// 1.1    The entries
//------------------------------------------------------------------------------
// 1.1.1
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

// 1.1.2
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

// 2.1    The entry
//------------------------------------------------------------------------------
// 2.1.1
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
 * @param[in] _options   the method, each the terms allow by default; the
 *                       most terms added; the relative tolerance, 0 for
 *                       2^(-digits / 2), and what it is relative to; and the
 *                       precision it works in, pairs of doubles by default.
 * @param[out] _report   where not null, the sum's error's estimate, the
 *                       terms read, and the method and precision that gave
 *                       it.
 * @return the series' sum, a NaN or an infinity where a term is one; or
 *         no_convergence where no method gives one within the tolerance, or
 *         the compiled term's error, or unbound_variable for another
 *         variable no binding gives.
 */
template<typename Type>
D_NODISCARD expr_result<Type>
expr_series(
    const expr_term&           _term,
    const std::string&         _index,
    dj_math_imax               _from,
    const expr_bindings&       _bindings = expr_bindings(),
    const expr_series_options& _options  = expr_series_options(),
    expr_series_report*        _report   = D_NULLPTR
)
{
    D_STATIC_ASSERT(internal::expr_floating<Type>::value,
                    "expr_series<Type>: Type is float, double or long "
                    "double.");

    // a term made by default
    if (_term.empty())
    {
        return err<Type, expr_error>(internal::expr_no_term());
    }

    expr_bound                  bound;
    expr_context                context;
    internal::expr_program_note note;

    bound.binding   = expr_binding::series;
    bound.body      = _term;
    bound.variable  = _index;
    bound.bounds.push_back(expr_number(value(_from)));
    context.series   = _options;
    context.failures = expr_failure::value;

    const expr_result<Type> found = internal::expr_bound_in<Type>(
        ok<expr_bound, expr_error>(bound), _bindings, context, &note);

    if (_report != D_NULLPTR)
    {
        *_report = note.report;
    }

    // the term's error, or an unbound variable's
    if (found.is_err())
    {
        return found;
    }

    // the sum did not settle in its terms
    if (!note.settled)
    {
        return err<Type, expr_error>(
            expr_error(expr_status::no_convergence,
                       expr_no_offset,
                       "expr_series<Type>: the series has no sum within the "
                       "tolerance"));
    }

    return found;
}


//==============================================================================
// 3.  LIMITS
//==============================================================================

// 3.1    The entry
//------------------------------------------------------------------------------
// 3.1.1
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

    expr_result<internal::expr_numeric_function<Type> > made =
        internal::expr_numeric_function_of<Type>(_term,
                                                 _variable,
                                                 _bindings);

    // the term's error, or an unbound variable's
    if (made.is_err())
    {
        return err<Type, expr_error>(made.error());
    }

    internal::expr_numeric_function<Type> f = made.value();

    return internal::expr_limit_with(f,
                                     _point,
                                     _options,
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

// 4.2    In a term
//------------------------------------------------------------------------------
NS_INTERNAL

    // 4.2.1
    // expr_holds_taylor
    //   function: whether _term holds a call of taylor.
    inline bool
    expr_holds_taylor(
        const expr_term& _term
    )
    {
        // a leaf
        if (!expr_is_application(_term))
        {
            return false;
        }

        const std::vector<expr_term>& operands = expr_operands_of(_term);
        bool                          holds    =
            (expr_binding_of(expr_op_of(_term)) == expr_binding::taylor);

        for (std::size_t i = 0; ( (!holds) && (i < operands.size()) ); ++i)
        {
            holds = expr_holds_taylor(operands[i]);
        }

        return holds;
    }

    // expr_taylor_order
    //   function: whether _term is an order a Taylor polynomial is written
    // out to: an exact whole number of 0 or more, or a term of no variable
    // whose value is one, no greater than D_CFG_MATH_EXPR_TAYLOR_ORDER;
    // written to _order.
    inline bool
    expr_taylor_order(
        const expr_term& _term,
        unsigned&        _order
    )
    {
        const unsigned           most  = D_CFG_MATH_EXPR_TAYLOR_ORDER;
        const expr_result<value> found = expr_evaluate(_term,
                                                       expr_bindings(),
                                                       expr_context());
        dj_math_imax             whole = 0;

        if ( (found.is_err())            ||
             (!found.value().to(whole))  ||
             (whole < 0)                 ||
             (whole > std::numeric_limits<int>::max()) )
        {
            return false;
        }

        _order = static_cast<unsigned>(whole);

        return ( (most == 0u) || (_order <= most) );
    }

    // 4.2.2
    // expr_expand_bound
    //   function: a call of taylor, _bound, its parts written out already, as
    // its polynomial at its place. Where its point reads a variable of the
    // name it binds, which is the term's, the call's own is renamed first.
    inline expr_result<expr_term>
    expr_expand_bound(
        const expr_bound&        _bound,
        const expr_declarations& _declared
    )
    {
        unsigned          order    = 0u;
        std::string       variable = _bound.variable;
        expr_term         body     = _bound.body;
        expr_declarations declared = _declared;

        if (!expr_taylor_order(_bound.bounds[1], order))
        {
            return err<expr_term, expr_error>(
                expr_error(expr_status::not_expanded,
                           expr_no_offset,
                           "taylor's order must be an exact whole number "
                           "from 0, no more than " +
                               std::to_string(
                                   D_CFG_MATH_EXPR_TAYLOR_ORDER)));
        }

        // a point that reads the term's variable of that name
        if (expr_holds_variable(_bound.bounds[0], variable))
        {
            std::vector<std::string> taken(1, variable);

            expr_read_variables(body, taken);
            expr_read_variables(_bound.bounds[0], taken);
            variable = expr_fresh_name(variable, taken);
            body     = expr_substitute(body,
                                       _bound.variable,
                                       expr_variable(variable));
            declared.at(variable, expr_domain_of(_declared, _bound.variable));
        }

        const expr_result<expr_term> polynomial =
            expr_taylor(body, variable, _bound.bounds[0], order, declared);

        // its error, or itself at its own variable
        if ( (polynomial.is_err()) ||
             ( (expr_is_variable(_bound.bounds[2])) &&
               (expr_atom_of(_bound.bounds[2]).text == variable) ) )
        {
            return polynomial;
        }

        return ok<expr_term, expr_error>(
            expr_simplify(expr_substitute(polynomial.value(),
                                          variable,
                                          _bound.bounds[2]),
                          _declared));
    }

NS_END  // internal

// 4.2.3
// expr_expand
/**
 * @brief A term with each call of taylor written out as its polynomial, as
 *        the folds, the compiler and the derivative take it.
 *
 * @param[in] _term      the term.
 * @param[in] _declared  its variables' domains.
 * @return _term, the innermost calls written out first, and every other part
 *         as it was; _term itself where it holds none; or not_expanded for
 *         a call whose order is no exact whole number from 0, or above
 *         D_CFG_MATH_EXPR_TAYLOR_ORDER, bad_binding or wrong_arity for one
 *         that binds badly, or expr_taylor's error.
 */
D_NODISCARD inline expr_result<expr_term>
expr_expand(
    const expr_term&         _term,
    const expr_declarations& _declared = expr_declarations()
)
{
    // none to write out, or no term
    if ( (_term.empty()) ||
         (!internal::expr_holds_taylor(_term)) )
    {
        return ok<expr_term, expr_error>(_term);
    }

    const expr_binding binding = expr_binding_of(expr_op_of(_term));

    // a call that binds: its body in its own domains, then its bounds
    if (binding != expr_binding::none)
    {
        const expr_result<expr_bound> read = expr_bound_of(_term);

        if (read.is_err())
        {
            return err<expr_term, expr_error>(read.error());
        }

        expr_bound                   bound = read.value();
        const expr_result<expr_term> body  =
            expr_expand(bound.body,
                        internal::expr_declared_inside(bound,
                                                       _declared));

        if (body.is_err())
        {
            return body;
        }

        bound.body = body.value();

        for (std::size_t i = 0; i < bound.bounds.size(); ++i)
        {
            const expr_result<expr_term> written =
                expr_expand(bound.bounds[i], _declared);

            if (written.is_err())
            {
                return written;
            }

            bound.bounds[i] = written.value();
        }

        return ( (binding == expr_binding::taylor)
                     ? internal::expr_expand_bound(bound, _declared)
                     : ok<expr_term, expr_error>(expr_bound_term(bound)) );
    }

    const std::vector<expr_term>& operands = expr_operands_of(_term);
    std::vector<expr_term>        written;

    // any other application: its operands
    for (std::size_t i = 0; i < operands.size(); ++i)
    {
        const expr_result<expr_term> operand = expr_expand(operands[i],
                                                           _declared);

        if (operand.is_err())
        {
            return operand;
        }

        written.push_back(operand.value());
    }

    return ok<expr_term, expr_error>(expr_application(expr_op_of(_term),
                                                      written));
}

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_SUMMATION_HPP
