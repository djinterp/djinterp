/*******************************************************************************
* djinterp [math]                                                 derivative.hpp
*
* The symbolic derivative: a term differentiated by a variable, n times, and
* the gradient; roadmap Phase 4's first item, 4a.
*   THE DERIVATIVE is one fold over the term, then the result simplified
* (simplify.hpp) with the same declarations (domain.hpp). A part that does not
* hold the variable has derivative 0, and no rule is asked of it. A sum's is
* the sum of its terms', and -t's -dt; a product's is the sum, for each
* factor, of the product with that factor's derivative in its place, the
* factors in their order, so that matrices and quaternions keep it; a quotient
* a / b's is the next paragraph's, or, where a or b holds a matrix or a
* quaternion, (da * b - a * db) / b ^ 2 for a b of numbers and
* da / b - a / b * db / b for any other; a power a ^ b's is
* b * a ^ (b - 1) * da where b does not hold the variable, a ^ b * log(a) * db
* where a does not (a ^ b * db of e ^ b), and a ^ b * (db * log(a) +
* b * da / a) where both do. A literal's is the literal of its elements', a
* literal's zeros in its shape, and a matrix's 0 times it; an index's A[i]'s
* dA[i], the index not holding the variable; A''s (dA)'.
*   A QUOTIENT a / b's is da / b less a * df / (f * b) for each factor f of b:
* a * n * dv / (v * b) of a power v ^ n or a root of v, a * dv / b of exp(v).
* What is beneath so goes up by one power, where the rule of b ^ 2 squares it,
* and each derivative after the first adds a term or two, where that rule's
* makes the text several times as long: the sixth of 1 / (1 + x ^ 2) has 126
* characters, and had 13,020. It is written as those quotients, or as one over
* b by every v where the terms above it then come to one, or are a sum with no
* sum among its factors, as (1 - log(x)) / x ^ 2 and
* exp(x) / (1 + exp(x)) ^ 2; the shorter of the two. No product of two sums is
* multiplied out for it, whose terms would cancel near a number where both
* sums are small, and the digits of the value with them. An option has it
* another way: over b ^ 2, as a textbook does; or as one fraction, multiplied
* out, whose terms do not cancel where the parts of the first do.
*   A CALL's derivative is, by the chain rule, the sum of each argument's
* derivative times its partial derivative, the partials the function table's
* (partial.hpp); nothing of an argument that is constant, as sign(x) is, though
* the function has no slope there, as asin has none at 1. piecewise's is
* piecewise of its branches' derivatives, the conditions as they are; max's and
* min's of two or more arguments, piecewise of the argument each condition makes
* the greatest or the least. Linear algebra's: transpose(dA) and trace(dA);
* det(A) * trace(inv(A) * dA); -(inv(A) * dA * inv(A)); dot(da, b) + dot(a, db);
* cross(da, b) + cross(a, db); and solve(A, db) - solve(A, dA * solve(A, b));
* quat's quat(dw, dx, dy, dz).
*   A CALL THAT BINDS A VARIABLE (binder.hpp), by a variable outside it: a
* finite sum's is the sum of its body's derivative; and a product's the sum,
* over an index of its own, of the factors before it, its factor's
* derivative and the factors after it, in their order, or, of a body known
* positive (domain.hpp), the product times the sum of its body's derivative
* over its body, which costs one pass where the other costs one a factor. An
* integral's is Leibniz's: the integral of its body's derivative, and each
* bound's derivative times the body there, the lower one's taken off. A
* limit's that the rules know (limit_exact.hpp) is that of the term it is; a
* series', and any other limit's, are not always those of their terms, and have
* none; nor has a sum or a product whose bounds hold the variable. A call of
* taylor is not_expanded, as the folds' is (summation.hpp).
*   NOT DIFFERENTIABLE (expr_status::not_differentiable). A function with no
* complex derivative - abs, sign, real, imag, conj, arg, the roundings, min,
* max, atan2, hypot, fmod, remainder, the operator mod, A' that conjugates
* and dot's first argument - of an argument that holds the variable and is
* not known real (domain.hpp, S274): of a variable not declared, a complex
* number, abs(x) has none, and of x declared real, sign(x). And factorial,
* norm, eig, parts, rotate, rotmat, rotquat and slerp of an argument that
* holds the variable; a scalar function of a matrix or a quaternion that
* does, and a power of one; a relation, a truth value or a condition; and
* the derivative by a variable declared a matrix or a quaternion. A call of
* a function the table has not, or to a number of arguments it does not
* take, is the fold's error, unknown_name or wrong_arity; a term made by
* default is missing_operand.
*   THE VALUE. At every binding of its variables in their domains at which
* each part of the term and of its derivative has a finite value, off a
* branch cut, a jump or a condition's boundary, the derivative's value is
* the term's derivative's: the limit of its difference quotient.
*   STEPS. Step 25 (4a), its third part, filled every entry; until then each
* answered expr_status::not_yet. Step 27 (4c), its second part, added the
* calls that bind a variable, and its fourth the limits the rules know; S708's
* chunk, 108, the integrals. Step 28 (4d) wrote the quotient's rule by its
* factors (S806).
*
* HOW TO USE
* ----------
*   Reached through expr.hpp: expr::diff calls it. expr_derivative(term, name)
* differentiates once, expr_derivative(term, name, n) n times, and
* expr_gradient(term, names) by each name, each result simplified; each takes
* declarations last, declare("x", expr_domain::real), for the real rules.
*
* OPTIONS
* -------
*   expr_derivative_options (derivative_options.hpp): form, how the derivative
* of a quotient is written.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_EXPR_DERIVATIVE_FORM (cfg_expr.h), the option's default. With
* D_CFG_MATH_EXPR_COMPILED 1 sections 2 to 4 are the language's own source's
* alone. It compiles from C++11, as the run-time language does, and is empty
* below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/derivative.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ENTRIES
    -----------
    1.  A derivative, and a gradient
         1.  expr_derivative
         2.  expr_gradient
2.  WHAT THE DERIVATIVE ASKS OF A TERM
    ----------------------------------
    1.  Its parts
         1.  expr_real_entries
         2.  expr_calls_checked
    2.  Its errors
         1.  expr_not_differentiable
3.  THE RULES
    ---------
    1.  A derivative or none
         1.  expr_differential
             expr_zero_like
         2.  expr_differentiating
         3.  expr_derivative_sum
             expr_derivative_product
    2.  The operators
         1.  expr_differentiate
         2.  expr_divides
         3.  expr_quotient_parts
             expr_quotient_over
             expr_is_quotient
         4.  expr_divisor
             expr_divisor_of
         5.  expr_is_sum
             expr_sum_terms
             expr_unsigned
             expr_ordered_sum
         6.  expr_spread
         7.  expr_settled
         8.  expr_shortest
         9.  expr_differentiate_quotient
         10. expr_differentiate_sum
         11. expr_differentiate_power
    3.  The calls
         1.  expr_differentiate_extreme
         2.  expr_differentiate_algebra
         3.  expr_differentiate_product
         4.  expr_differentiate_integral
         5.  expr_differentiate_bound
         6.  expr_differentiate_call
4.  DERIVATIVES
    -----------
    1.  The entries, defined
         1.  expr_derivative
         2.  expr_gradient
*/

#ifndef DJINTERP_MATH_EXPR_DERIVATIVE_HPP
#define DJINTERP_MATH_EXPR_DERIVATIVE_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../config/cpp/expr/cfg_expr.h"  // D_MATH_EXPR_FN,
                                             // D_INTERNAL_MATH_EXPR_DEFINED
#include "../math_common.hpp"                // NS_MATH
#include "./derivative_options.hpp"          // expr_derivative_options
#include "./domain.hpp"                      // expr_declarations,
                                             // expr_known_real
#include "./expr_common.hpp"                 // expr_result
#include "./term.hpp"                        // expr_term


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE ENTRIES
//==============================================================================

// 1.1    A derivative, and a gradient
//------------------------------------------------------------------------------
// 1.1.1
// expr_derivative
/**
 * @brief The derivative of a term by a variable, its variables of the
 *        domains declared.
 *
 * @param[in] _term      the term.
 * @param[in] _variable  the variable's name.
 * @param[in] _declared  its variables' domains (domain.hpp); a variable not
 *                       declared is a complex number (S274).
 * @param[in] _options   how a quotient's is written (derivative_options.hpp).
 * @return the derivative, simplified with _declared: 0 where _term does not
 *         hold the variable, 0 * _term where it holds a matrix; or the
 *         error unknown_name or wrong_arity of a call a fold refuses,
 *         missing_operand of a term made by default, or
 *         not_differentiable (the banner's).
 */
D_NODISCARD D_MATH_EXPR_FN expr_result<expr_term>
expr_derivative(
    const expr_term&               _term,
    const std::string&             _variable,
    const expr_declarations&       _declared,
    const expr_derivative_options& _options = expr_derivative_options()
);

/**
 * @brief The derivative of a term by a variable, each variable a complex
 *        number.
 *
 * @param[in] _term      the term.
 * @param[in] _variable  the variable's name.
 * @return expr_derivative(_term, _variable, expr_declarations()).
 */
D_NODISCARD inline expr_result<expr_term>
expr_derivative(
    const expr_term&   _term,
    const std::string& _variable
)
{
    return expr_derivative(_term,
                           _variable,
                           expr_declarations());
}

/**
 * @brief The derivative of a term by a variable, _order times, its
 *        variables of the domains declared.
 *
 * @param[in] _term      the term.
 * @param[in] _variable  the variable's name.
 * @param[in] _order     how many times; 0 gives the term itself.
 * @param[in] _declared  its variables' domains (domain.hpp).
 * @param[in] _options   how a quotient's is written (derivative_options.hpp).
 * @return the first derivative of the one before, each simplified, _order
 *         times; or the first error one gives.
 */
D_NODISCARD D_MATH_EXPR_FN expr_result<expr_term>
expr_derivative(
    const expr_term&               _term,
    const std::string&             _variable,
    unsigned                       _order,
    const expr_declarations&       _declared,
    const expr_derivative_options& _options = expr_derivative_options()
);

/**
 * @brief The derivative of a term by a variable, _order times, each
 *        variable a complex number.
 *
 * @param[in] _term      the term.
 * @param[in] _variable  the variable's name.
 * @param[in] _order     how many times; 0 gives the term itself.
 * @return expr_derivative(_term, _variable, _order, expr_declarations()).
 */
D_NODISCARD inline expr_result<expr_term>
expr_derivative(
    const expr_term&   _term,
    const std::string& _variable,
    unsigned           _order
)
{
    return expr_derivative(_term,
                           _variable,
                           _order,
                           expr_declarations());
}

// 1.1.2
// expr_gradient
/**
 * @brief The gradient of a term: its derivative by each variable named, its
 *        variables of the domains declared.
 *
 * @param[in] _term       the term.
 * @param[in] _variables  the variables' names, in the gradient's order.
 * @param[in] _declared   its variables' domains (domain.hpp).
 * @param[in] _options    how a quotient's is written (derivative_options.hpp).
 * @return the derivatives, one for each name, in its order; or the first
 *         error a derivative gives.
 */
D_NODISCARD D_MATH_EXPR_FN expr_result<std::vector<expr_term> >
expr_gradient(
    const expr_term&                _term,
    const std::vector<std::string>& _variables,
    const expr_declarations&        _declared,
    const expr_derivative_options&  _options = expr_derivative_options()
);

/**
 * @brief The gradient of a term, each variable a complex number.
 *
 * @param[in] _term       the term.
 * @param[in] _variables  the variables' names, in the gradient's order.
 * @return expr_gradient(_term, _variables, expr_declarations()).
 */
D_NODISCARD inline expr_result<std::vector<expr_term> >
expr_gradient(
    const expr_term&                _term,
    const std::vector<std::string>& _variables
)
{
    return expr_gradient(_term,
                         _variables,
                         expr_declarations());
}

NS_END  // math
NS_END  // djinterp

#if D_INTERNAL_MATH_EXPR_DEFINED

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../value.hpp"           // value
#include "./binder.hpp"           // expr_bound_of, expr_fresh_name
#include "./evaluate.hpp"         // expr_function_of
#include "./function_table.hpp"   // expr_function, expr_partial
#include "./limit_exact.hpp"      // expr_limit_term
#include "./memory_reserve.hpp"   // expr_memory_reserve
#include "./operator.hpp"         // expr_op_kind
#include "./partial.hpp"          // expr_partial_rule
#include "./render.hpp"           // expr_render
#include "./simplify.hpp"         // expr_simplify_kept, expr_holds_matrix
#include "./substitute.hpp"       // expr_substitute

NS_DJINTERP
NS_MATH


//==============================================================================
// 2.  WHAT THE DERIVATIVE ASKS OF A TERM
//==============================================================================

// 2.1    Its parts
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // expr_real_entries
    //   function: whether _term is known real (domain.hpp), or is a literal
    // vector or matrix each element of which is, or such a literal's
    // transpose: what a function of the reals asks of its argument.
    inline bool
    expr_real_entries(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        // known real by its form
        if (expr_known_real(_term,
                            _declared))
        {
            return true;
        }

        if (!expr_is_application(_term))
        {
            return false;
        }

        const expr_op_kind            kind     = expr_op_of(_term).kind;
        const std::vector<expr_term>& operands = expr_operands_of(_term);
        bool                          real     = true;

        // a literal, or a transpose, of real entries
        if ( (kind != expr_op_kind::vector)  &&
             (kind != expr_op_kind::matrix)  &&
             (kind != expr_op_kind::row)     &&
             (kind != expr_op_kind::transpose) )
        {
            return false;
        }

        for (std::size_t i = 0; i < operands.size(); ++i)
        {
            real = ( (real) &&
                     (expr_real_entries(operands[i],
                                        _declared)) );
        }

        return real;
    }

    // 2.1.2
    // expr_calls_checked
    //   function: the first error a fold would give _term for its calls: a
    // function the standard table has not (unknown_name), or a number of
    // arguments it does not take (wrong_arity), in the fold's order, its
    // operands first; none, an ok result, where each call is well made.
    inline expr_result<bool>
    expr_calls_checked(
        const expr_term& _term
    )
    {
        if (!expr_is_application(_term))
        {
            return ok<bool, expr_error>(true);
        }

        const std::vector<expr_term>& operands = expr_operands_of(_term);

        // its operands first
        for (std::size_t i = 0; i < operands.size(); ++i)
        {
            const expr_result<bool> checked = expr_calls_checked(operands[i]);

            if (checked.is_err())
            {
                return checked;
            }
        }

        // then its own call
        if (expr_op_of(_term).kind == expr_op_kind::call)
        {
            const expr_result<const expr_function*> function =
                expr_function_of(expr_op_of(_term),
                                 operands.size());

            if (function.is_err())
            {
                return err<bool, expr_error>(function.error());
            }
        }

        // and what it binds
        if (expr_binding_of(expr_op_of(_term)) != expr_binding::none)
        {
            const expr_result<expr_bound> bound = expr_bound_of(_term);

            if (bound.is_err())
            {
                return err<bool, expr_error>(bound.error());
            }
        }

        return ok<bool, expr_error>(true);
    }

NS_END  // internal

// 2.2    Its errors
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.2.1
    // expr_not_differentiable
    //   function: the error not_differentiable, with no place, its message
    // "expr_derivative: " and _what.
    template<typename Type>
    expr_result<Type>
    expr_not_differentiable(
        const std::string& _what
    )
    {
        return err<Type, expr_error>(
            expr_error(expr_status::not_differentiable,
                       expr_no_offset,
                       "expr_derivative: " + _what));
    }

NS_END  // internal


//==============================================================================
// 3.  THE RULES
//==============================================================================

// 3.1    A derivative or none
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.1.1
    // expr_differential, expr_zero_like
    //   struct: the derivative of a part: none, where the part does not hold
    // the variable, its derivative 0; or the term.
    struct expr_differential
    {
        bool      zero;
        expr_term term;

        // the derivative 0.
        expr_differential()
            : zero(true),
              term()
        {}

        // the derivative _term.
        explicit expr_differential(
            const expr_term& _term
        )
            : zero(false),
              term(_term)
        {}

        // its term, or the number 0 where it is 0.
        expr_term
        or_zero() const
        {
            return ( (zero) ? expr_number(value(0))
                            : term );
        }
    };

    typedef expr_result<expr_differential> expr_differential_result;

    //   function, expr_zero_like: the derivative 0 in _term's shape: of a
    // literal, the literal of its elements' zeros; of a term that holds a
    // matrix, 0 times it, the matrix of zeros; of any other, the number 0.
    inline expr_term
    expr_zero_like(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        const bool literal =
            ( (expr_is_application(_term))                         &&
              ( (expr_op_of(_term).kind == expr_op_kind::vector)  ||
                (expr_op_of(_term).kind == expr_op_kind::matrix)  ||
                (expr_op_of(_term).kind == expr_op_kind::row) ) );

        // a literal: its elements' zeros
        if (literal)
        {
            std::vector<expr_term> zeros;

            for (std::size_t i = 0; i < expr_operands_of(_term).size(); ++i)
            {
                zeros.push_back(expr_zero_like(expr_operands_of(_term)[i],
                                               _declared));
            }

            return expr_application(expr_op_of(_term),
                                    zeros);
        }

        return ( (expr_holds_matrix(_term, _declared))
                     ? expr_application(expr_op(expr_op_kind::mul),
                                        expr_number(value(0)),
                                        _term)
                     : expr_number(value(0)) );
    }

    // expr_differential_ok
    //   function: a step's answer; or no_memory, where it ran out on the way.
    inline expr_differential_result
    expr_differential_ok(
        const expr_differential& _differential
    )
    {
        return ( (expr_memory_reserve::is_short())
                     ? err<expr_differential, expr_error>(expr_no_memory())
                     : ok<expr_differential, expr_error>(_differential) );
    }

    // 3.1.2
    // expr_differentiating
    //   struct: what one rule hands to the next: the nodes simplification has
    // left as they are, and how a quotient's derivative is written.
    struct expr_differentiating
        : public expr_simplified
    {
        const expr_derivative_form form;

        explicit expr_differentiating(
            expr_derivative_form _form
        )
            : expr_simplified(),
              form(_form)
        {}
    };

    // 3.1.3
    // expr_derivative_sum, expr_derivative_product
    //   functions: _sum plus _part, where _sum may be none, and _negative
    // made -_part where it starts the sum, _sum - _part after; and the
    // product of _factors in their order.
    inline expr_differential
    expr_derivative_sum(
        const expr_differential& _sum,
        const expr_term&         _part,
        bool                     _negative
    )
    {
        // the first part
        if (_sum.zero)
        {
            return expr_differential( (_negative)
                                          ? expr_application(
                                                expr_op(expr_op_kind::neg),
                                                _part)
                                          : _part );
        }

        return expr_differential(
            expr_application(expr_op( (_negative) ? expr_op_kind::sub
                                                  : expr_op_kind::add ),
                             _sum.term,
                             _part));
    }

    inline expr_term
    expr_derivative_product(
        const std::vector<expr_term>& _factors
    )
    {
        expr_term product = _factors[0];

        for (std::size_t i = 1; i < _factors.size(); ++i)
        {
            product = expr_application(expr_op(expr_op_kind::mul),
                                       product,
                                       _factors[i]);
        }

        return product;
    }

NS_END  // internal

// 3.2    The operators
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.2.1
    // expr_differentiate
    //   function: the derivative of _term by _name, its variables of the
    // domains _declared: section 3's rules, simplified by no one; or the
    // first error a part gives (the banner's).
    inline expr_differential_result
    expr_differentiate(
        const expr_term&         _term,
        const std::string&       _name,
        const expr_declarations& _declared,
        expr_differentiating&    _kept
    );

    // 3.2.2
    // expr_divides
    //   function: whether _term divides, by itself or through sums, products,
    // minus signs and powers.
    inline bool
    expr_divides(
        const expr_term& _term
    )
    {
        if (!expr_is_application(_term))
        {
            return false;
        }

        const expr_op_kind            kind     = expr_op_of(_term).kind;
        const std::vector<expr_term>& operands = expr_operands_of(_term);

        if (kind == expr_op_kind::div)
        {
            return true;
        }

        if ( (kind != expr_op_kind::add)  &&
             (kind != expr_op_kind::sub)  &&
             (kind != expr_op_kind::mul)  &&
             (kind != expr_op_kind::neg)  &&
             (kind != expr_op_kind::pow) )
        {
            return false;
        }

        for (std::size_t i = 0; i < operands.size(); ++i)
        {
            if (expr_divides(operands[i]))
            {
                return true;
            }
        }

        return false;
    }

    // 3.2.3
    // expr_quotient_parts, expr_quotient_over, expr_is_quotient
    //   functions: _term's factors, through products, quotients and minus
    // signs, to _above, and those it divides by to _beneath, in their order;
    // and _top over _beneath as one quotient, x / a over b as x / (b * a).
    inline void
    expr_quotient_parts(
        const expr_term&        _term,
        std::vector<expr_term>& _above,
        std::vector<expr_term>& _beneath
    )
    {
        const bool         applied = expr_is_application(_term);
        const expr_op_kind kind    = ( (applied) ? expr_op_of(_term).kind
                                                 : expr_op_kind::call );

        switch (kind)
        {
            case expr_op_kind::mul:
                for (std::size_t i = 0;
                     i < expr_operands_of(_term).size();
                     ++i)
                {
                    expr_quotient_parts(expr_operands_of(_term)[i],
                                        _above,
                                        _beneath);
                }
                return;
            case expr_op_kind::div:
                expr_quotient_parts(expr_operands_of(_term)[0],
                                    _above,
                                    _beneath);
                expr_quotient_parts(expr_operands_of(_term)[1],
                                    _beneath,
                                    _above);
                return;
            case expr_op_kind::neg:
                _above.push_back(expr_number(value(-1)));
                expr_quotient_parts(expr_operands_of(_term)[0],
                                    _above,
                                    _beneath);
                return;
            default:
                _above.push_back(_term);
                return;
        }
    }

    inline expr_term
    expr_quotient_over(
        const expr_term& _top,
        const expr_term& _beneath
    )
    {
        std::vector<expr_term> above;
        std::vector<expr_term> beneath;

        expr_quotient_parts(_beneath, beneath, above);
        expr_quotient_parts(_top, above, beneath);

        return expr_application(expr_op(expr_op_kind::div),
                                expr_derivative_product(above),
                                expr_derivative_product(beneath));
    }

    //   function, expr_is_quotient: whether _term is a quotient, or a product
    // with one among its factors, that holds no matrix or quaternion.
    inline bool
    expr_is_quotient(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        std::vector<expr_term> above;
        std::vector<expr_term> beneath;

        if ( (!expr_is_application(_term))  ||
             ( (expr_op_of(_term).kind != expr_op_kind::div) &&
               (expr_op_of(_term).kind != expr_op_kind::mul) ) )
        {
            return false;
        }

        expr_quotient_parts(_term, above, beneath);

        return ( (!beneath.empty())                      &&
                 (!expr_holds_matrix(_term, _declared))  &&
                 (!expr_holds_quaternion(_term, _declared)) );
    }

    // 3.2.4
    // expr_divisor, expr_divisor_of
    //   struct: a factor f beneath a quotient, by what its derivative is of
    // it: f * n * v' / v of a power v ^ n, n without the variable, a square
    // root's n the half and a cubic one's the third; f * n * v' of exp(v) ^ n;
    // and of any other f, v is f and n 1.
    struct expr_divisor
    {
        expr_term base;         // v
        expr_term slope;        // v'
        expr_term power;        // n
        bool      exponential;  // of exp(v)

        expr_divisor()
            : base(),
              slope(),
              power(expr_number(value(1))),
              exponential(false)
        {}
    };

    //   function, expr_divisor_of: that of _factor, which holds _name; or the
    // error v's derivative gives.
    inline expr_result<expr_divisor>
    expr_divisor_of(
        const expr_term&         _factor,
        const std::string&       _name,
        const expr_declarations& _declared,
        expr_differentiating&    _kept
    )
    {
        expr_divisor divisor;
        bool         found = true;

        divisor.base = _factor;

        // a power of a root, a root of a power: down to v
        while ( (found)                 &&
                (!divisor.exponential)  &&
                (expr_is_application(divisor.base)) )
        {
            const expr_term              term     = divisor.base;
            const expr_op                op       = expr_op_of(term);
            const std::vector<expr_term> operands = expr_operands_of(term);
            const bool                   power    =
                ( (op.kind == expr_op_kind::pow) &&
                  (operands.size() == 2) );
            const bool                   call     =
                ( (op.kind == expr_op_kind::call) &&
                  (operands.size() == 1) );
            expr_term                    times;

            found = false;

            // v ^ n
            if ( (power) &&
                 (!expr_holds_variable(operands[1], _name)) )
            {
                divisor.base = operands[0];
                times        = operands[1];
                found        = true;
            }
            // e ^ v, exp(v)
            else if ( ( (power)                          &&
                        (expr_is_constant(operands[0]))  &&
                        (expr_atom_of(operands[0]).text == "e") ) ||
                      ( (call) &&
                        (op.function == "exp") ) )
            {
                divisor.base        = operands.back();
                divisor.exponential = true;
            }
            // a root
            else if ( (call) &&
                      ( (op.function == "sqrt") ||
                        (op.function == "cbrt") ) )
            {
                divisor.base = operands[0];
                times        =
                    expr_number(value::ratio(
                        1, (op.function == "sqrt") ? 2 : 3));
                found        = true;
            }

            if (found)
            {
                divisor.power = expr_application(expr_op(expr_op_kind::mul),
                                                 divisor.power,
                                                 times);
            }
        }

        const expr_differential_result slope =
            expr_differentiate(divisor.base, _name, _declared, _kept);

        if (slope.is_err())
        {
            return err<expr_divisor, expr_error>(slope.error());
        }

        divisor.slope = expr_simplify_kept(slope.value().or_zero(), _declared,
                                           _kept);

        return ok<expr_divisor, expr_error>(divisor);
    }

    // 3.2.5
    // expr_is_sum, expr_sum_terms, expr_unsigned, expr_ordered_sum
    //   functions: whether _term is a sum or a difference; and the terms of
    // _term, in their order, to _terms, whether each is taken off to
    // _negative.
    inline bool
    expr_is_sum(
        const expr_term& _term
    )
    {
        return ( (expr_is_application(_term)) &&
                 ( (expr_op_of(_term).kind == expr_op_kind::add) ||
                   (expr_op_of(_term).kind == expr_op_kind::sub) ) );
    }

    inline void
    expr_sum_terms(
        const expr_term&        _term,
        bool                    _taken,
        std::vector<expr_term>& _terms,
        std::vector<bool>&      _negative
    )
    {
        const bool neg = ( (expr_is_application(_term)) &&
                           (expr_op_of(_term).kind == expr_op_kind::neg) );

        if ( (!neg) &&
             (!expr_is_sum(_term)) )
        {
            _terms.push_back(_term);
            _negative.push_back(_taken);

            return;
        }

        const std::vector<expr_term>& operands = expr_operands_of(_term);

        for (std::size_t i = 0; i < operands.size(); ++i)
        {
            const bool turned =
                ( (neg) ||
                  ( (expr_op_of(_term).kind == expr_op_kind::sub) &&
                    (i > 0) ) );

            expr_sum_terms(operands[i],
                           (_taken != turned),
                           _terms,
                           _negative);
        }
    }

    //   functions, expr_unsigned and expr_ordered_sum: _term simplified, a
    // number below 0 among the factors above it made its opposite, and
    // _negative turned; and the sum of _terms, one that is added before those
    // that are taken off.
    inline expr_term
    expr_unsigned(
        const expr_term&         _term,
        bool&                    _negative,
        const expr_declarations& _declared,
        expr_simplified&         _kept
    )
    {
        const value            zero(0);
        const expr_term        term = expr_simplify_kept(_term, _declared,
                                                         _kept);
        std::vector<expr_term> above;
        std::vector<expr_term> beneath;

        expr_quotient_parts(term, above, beneath);

        for (std::size_t i = 0; i < above.size(); ++i)
        {
            if ( (expr_is_number(above[i]))                  &&
                 (expr_atom_of(above[i]).number.is_exact())  &&
                 (expr_atom_of(above[i]).number < zero) )
            {
                _negative = !_negative;

                return expr_simplify_kept(
                    expr_application(expr_op(expr_op_kind::neg), term),
                    _declared,
                    _kept);
            }
        }

        return term;
    }

    inline expr_term
    expr_ordered_sum(
        const std::vector<expr_term>& _terms,
        const expr_declarations&      _declared,
        expr_simplified&              _kept
    )
    {
        std::vector<expr_term> terms;
        std::vector<bool>      negative(_terms.size(), false);
        std::size_t            first = 0;
        expr_differential      sum;

        for (std::size_t i = 0; i < _terms.size(); ++i)
        {
            bool taken = false;

            terms.push_back(expr_unsigned(_terms[i], taken, _declared,
                                          _kept));
            negative[i] = taken;
        }

        // the first that is added
        while ( (first < terms.size()) &&
                (negative[first]) )
        {
            ++first;
        }

        if (first == terms.size())
        {
            first = 0;
        }

        sum = expr_derivative_sum(sum, terms[first], negative[first]);

        for (std::size_t i = 0; i < terms.size(); ++i)
        {
            if (i != first)
            {
                sum = expr_derivative_sum(sum, terms[i], negative[i]);
            }
        }

        return sum.term;
    }

    // 3.2.6
    // expr_spread
    //   function: _term's terms, _negative of each taken, to _terms: a product
    // over the terms of the sum among its factors, where one of them is a sum;
    // or, _numbers, where every other is a number.
    //   One of two sums stays: multiplied out, near a number where both are
    // small, its terms cancel, and the digits of its value with them.
    inline void
    expr_spread(
        const expr_term&        _term,
        bool                    _negative,
        bool                    _numbers,
        std::vector<expr_term>& _terms
    )
    {
        std::vector<expr_term> terms;
        std::vector<bool>      negative;

        expr_sum_terms(_term, _negative, terms, negative);

        for (std::size_t i = 0; i < terms.size(); ++i)
        {
            std::vector<expr_term> factors;
            std::vector<expr_term> beneath;
            std::vector<expr_term> parts;
            std::size_t            sum    = 0;
            std::size_t            sums   = 0;
            std::size_t            others = 0;

            expr_quotient_parts(terms[i], factors, beneath);

            for (std::size_t j = 0; j < factors.size(); ++j)
            {
                if (expr_is_sum(factors[j]))
                {
                    sum = j;
                    ++sums;
                }
                else if (!expr_is_number(factors[j]))
                {
                    ++others;
                }
            }

            // no sum, or more than one
            if ( (sums != 1)         ||
                 (!beneath.empty())  ||
                 ( (_numbers) && (others > 0) ) )
            {
                _terms.push_back( (negative[i])
                                      ? expr_application(
                                            expr_op(expr_op_kind::neg),
                                            terms[i])
                                      : terms[i] );

                continue;
            }

            expr_spread(factors[sum], negative[i], _numbers, parts);

            for (std::size_t j = 0; j < parts.size(); ++j)
            {
                factors[sum] = parts[j];
                expr_spread(expr_derivative_product(factors),
                            false,
                            _numbers,
                            _terms);
            }
        }
    }

    // 3.2.7
    // expr_settled
    //   function: whether _top, above one quotient, is as good as a sum of
    // quotients to go on from: one term, or no term with _name in it; or, but
    // where _single, terms with no sum of _name's among their factors, whose
    // next derivatives would be written one inside the other.
    inline bool
    expr_settled(
        const expr_term&   _top,
        const std::string& _name,
        bool               _single
    )
    {
        std::vector<expr_term> terms;
        std::vector<bool>      negative;

        expr_sum_terms(_top, false, terms, negative);

        if ( (terms.size() == 1) ||
             (!expr_holds_variable(_top, _name)) )
        {
            return true;
        }

        for (std::size_t i = 0; ( (!_single) && (i < terms.size()) ); ++i)
        {
            std::vector<expr_term> factors;
            std::vector<expr_term> beneath;

            expr_quotient_parts(terms[i], factors, beneath);

            for (std::size_t j = 0; j < factors.size(); ++j)
            {
                const bool power =
                    ( (expr_is_application(factors[j])) &&
                      (expr_op_of(factors[j]).kind == expr_op_kind::pow) );
                const expr_term base = ( (power)
                                             ? expr_operands_of(factors[j])[0]
                                             : factors[j] );

                if ( (expr_is_sum(base)) &&
                     (expr_holds_variable(base, _name)) )
                {
                    return false;
                }
            }
        }

        return (!_single);
    }

    // 3.2.8
    // expr_shortest
    //   function: the one of _terms, each simplified, with the shortest text,
    // the first of those with as short a one; or as it is by where memory runs
    // out.
    inline expr_term
    expr_shortest(
        const std::vector<expr_term>& _terms,
        const expr_declarations&      _declared,
        expr_simplified&              _kept
    )
    {
        expr_term   best;
        std::size_t least = 0;

        for (std::size_t i = 0; i < _terms.size(); ++i)
        {
            const expr_term term = expr_simplify_kept(_terms[i], _declared,
                                                      _kept);

            if (expr_memory_reserve::is_short())
            {
                return term;
            }

            const std::size_t length = expr_render(term).size();

            if ( (least == 0) ||
                 (length < least) )
            {
                best  = term;
                least = length;
            }
        }

        return best;
    }

    // 3.2.9
    // expr_differentiate_quotient
    //   functions: the derivative of _term, a quotient or a product with one
    // among its factors, a / b, that holds no matrix or quaternion: with b of
    // the factors f of 3.2.4, a' / b less a * f' / (f * b) for each; the same,
    // each term of a' and of a by itself, to _apart too; or that sum over b by
    // every v, where what is above is settled (3.2.7): the shortest; or, where
    // _kept's form is the square, a textbook's rule. And, given the derivatives
    // _da and _db of _a and _b, by that rule, or where one of those holds a
    // matrix or a quaternion by the banner's, b's keeping its side.
    inline expr_differential_result
    expr_differentiate_quotient(
        const expr_term&         _a,
        const expr_term&         _b,
        const expr_differential& _da,
        const expr_differential& _db,
        const expr_declarations& _declared
    );

    inline expr_differential_result
    expr_differentiate_quotient(
        const expr_term&         _term,
        const std::string&       _name,
        const expr_declarations& _declared,
        expr_differentiating&    _kept,
        expr_differential&       _apart
    )
    {
        const expr_op             mul(expr_op_kind::mul);
        std::vector<expr_term>    above(1, expr_number(value(1)));
        std::vector<expr_term>    beneath(above);
        std::vector<expr_divisor> divisors;

        expr_quotient_parts(_term, above, beneath);

        const expr_term                a     = expr_derivative_product(above);
        const expr_term                b     = expr_derivative_product(beneath);
        const expr_differential_result slope =
            expr_differentiate(a, _name, _declared, _kept);

        if (slope.is_err())
        {
            return slope;
        }

        // the square, a textbook's
        if (_kept.form == expr_derivative_form::square)
        {
            const expr_differential_result other =
                expr_differentiate(b, _name, _declared, _kept);

            if (other.is_err())
            {
                return other;
            }

            const expr_differential_result made = expr_differentiate_quotient(
                a, b, slope.value(), other.value(), _declared);

            _apart = made.value();

            return made;
        }

        // what each factor beneath gives, those of one v together
        for (std::size_t i = 0; i < beneath.size(); ++i)
        {
            if (!expr_holds_variable(beneath[i], _name))
            {
                continue;
            }

            const expr_result<expr_divisor> made =
                expr_divisor_of(beneath[i], _name, _declared, _kept);

            if (made.is_err())
            {
                return err<expr_differential, expr_error>(made.error());
            }

            const expr_divisor divisor = made.value();
            std::size_t        at      = 0;

            while ( (at < divisors.size()) &&
                    ( (divisors[at].exponential != divisor.exponential) ||
                      (!expr_same_term(divisors[at].base,
                                       divisor.base)) ) )
            {
                ++at;
            }

            if (at < divisors.size())
            {
                divisors[at].power =
                    expr_application(expr_op(expr_op_kind::add),
                                     divisors[at].power,
                                     divisor.power);
            }
            else
            {
                divisors.push_back(divisor);
            }
        }

        // a' simplified; b by every v; how many a v is a sum, and whether one
        // is there to another power than 1
        const expr_differential da  =
            ( (slope.value().zero)
                  ? expr_differential()
                  : expr_differential(expr_simplify_kept(slope.value().term,
                                                         _declared, _kept)) );
        expr_term               all      = b;
        std::size_t             sums     = 0;
        bool                    of_power = false;

        for (std::size_t i = 0; i < divisors.size(); ++i)
        {
            const bool sum = ( (!divisors[i].exponential) &&
                               (expr_is_sum(divisors[i].base)) );

            if (!divisors[i].exponential)
            {
                all = expr_application(mul, all, divisors[i].base);
            }

            sums    += ( (sum) ? 1u : 0u );
            of_power = ( (of_power) ||
                         ( (sum) &&
                           (!expr_same_term(
                               expr_simplify_kept(divisors[i].power, _declared,
                                                  _kept),
                               expr_number(value(1)))) ) );
        }

        // a' / b less each factor's part: over what it is over, whole and by
        // its terms; and by the other factors' v, over all: spread by numbers
        // alone, and spread
        expr_differential      whole;
        std::vector<expr_term> numbered;
        std::vector<expr_term> spread;
        std::size_t            parts  = 0;
        std::size_t            pieces = 0;

        _apart = expr_differential();

        for (std::size_t i = ( (da.zero) ? 1u : 0u );
             i <= divisors.size();
             ++i)
        {
            const bool             first = (i == 0);
            expr_term              line  = ( (first) ? da.term : a );
            expr_term              by    = expr_number(value(1));
            expr_term              under = b;
            std::vector<expr_term> terms;
            std::vector<bool>      negative;

            expr_sum_terms(line, (!first), terms, negative);

            if (!first)
            {
                const expr_divisor& divisor = divisors[i - 1];

                by   = expr_application(mul, divisor.power, divisor.slope);
                line = expr_application(mul, line, by);

                if (!divisor.exponential)
                {
                    under = expr_application(mul, b, divisor.base);
                }
            }

            bool            taken = (!first);
            const expr_term part  = expr_unsigned(
                expr_quotient_over(line, under), taken, _declared, _kept);

            whole = expr_derivative_sum(whole, part, taken);
            ++parts;
            pieces += terms.size();

            // one term, or minus one: the whole again
            if (terms.size() == 1)
            {
                _apart = expr_derivative_sum(_apart, part, taken);
            }

            for (std::size_t j = 0;
                 ( (terms.size() > 1) && (j < terms.size()) );
                 ++j)
            {
                bool            off   = negative[j];
                const expr_term piece = expr_unsigned(
                    expr_quotient_over(expr_application(mul, terms[j], by),
                                       under),
                    off,
                    _declared,
                    _kept);

                _apart = expr_derivative_sum(_apart, piece, off);
            }

            // by every other factor's v
            for (std::size_t j = 0; j < divisors.size(); ++j)
            {
                if ( (j + 1 != i) &&
                     (!divisors[j].exponential) )
                {
                    line = expr_application(mul, line, divisors[j].base);
                }
            }

            expr_spread(line, (!first), true, numbered);
            expr_spread(line, (!first), false, spread);
        }

        // one part: itself
        if (parts < 2)
        {
            return expr_differential_ok(whole);
        }

        // over all, spread by numbers, and spread where that is another; none
        // where a line has two sums or more among its factors, not settled
        std::vector<expr_term> forms;
        const bool             lines = ( sums < ( (da.zero) ? 3u : 2u ) );

        for (int i = ( (lines) ? 0 : 2 );
             i < ( (spread.size() > numbered.size()) ? 2 : 1 );
             ++i)
        {
            const expr_term        sum = expr_simplify_kept(
                expr_ordered_sum(( (i == 0) ? numbered : spread ),
                                 _declared, _kept),
                _declared, _kept);
            std::vector<expr_term> terms;
            std::vector<bool>      negative;

            // collected, one that is added first
            expr_sum_terms(sum, false, terms, negative);

            for (std::size_t j = 0; j < terms.size(); ++j)
            {
                if (negative[j])
                {
                    terms[j] = expr_application(expr_op(expr_op_kind::neg),
                                                terms[j]);
                }
            }

            const expr_term top =
                ( (terms.size() > 1)
                      ? expr_ordered_sum(terms, _declared, _kept)
                      : sum );

            if ( (!expr_divides(top)) &&
                 (expr_settled(top,
                               _name,
                               ( (of_power) ||
                                 ( (sums > 0) && (i == 1) ) ))) )
            {
                forms.push_back(expr_quotient_over(top, all));
            }
        }

        // the parts alone, in the one form there is
        if ( (forms.empty()) &&
             (pieces == parts) )
        {
            return expr_differential_ok(whole);
        }

        forms.push_back(whole.term);

        if (pieces > parts)
        {
            forms.push_back(_apart.term);
        }

        return expr_differential_ok(
            expr_differential(expr_shortest(forms, _declared, _kept)));
    }

    inline expr_differential_result
    expr_differentiate_quotient(
        const expr_term&         _a,
        const expr_term&         _b,
        const expr_differential& _da,
        const expr_differential& _db,
        const expr_declarations& _declared
    )
    {
        const expr_op_kind div = expr_op_kind::div;
        const expr_op_kind mul = expr_op_kind::mul;

        // b constant: da / b
        if (_db.zero)
        {
            return expr_differential_ok(
                ( (_da.zero) ? expr_differential()
                             : expr_differential(
                                   expr_application(expr_op(div),
                                                    _da.term,
                                                    _b)) ));
        }

        // b of matrices or quaternions: da / b - a / b * db / b
        if ( (expr_holds_matrix(_b, _declared)) ||
             (expr_holds_quaternion(_b, _declared)) )
        {
            const expr_term second =
                expr_application(
                    expr_op(div),
                    expr_application(expr_op(mul),
                                     expr_application(expr_op(div), _a, _b),
                                     _db.term),
                    _b);
            const expr_differential first =
                ( (_da.zero) ? expr_differential()
                             : expr_differential(
                                   expr_application(expr_op(div),
                                                    _da.term,
                                                    _b)) );

            return expr_differential_ok(
                expr_derivative_sum(first, second, true));
        }

        // (da * b - a * db) / b ^ 2
        const expr_differential top = expr_derivative_sum(
            ( (_da.zero) ? expr_differential()
                         : expr_differential(
                               expr_application(expr_op(mul),
                                                _da.term,
                                                _b)) ),
            expr_application(expr_op(mul), _a, _db.term),
            true);

        return expr_differential_ok(expr_differential(
            expr_application(expr_op(div),
                             top.term,
                             expr_application(expr_op(expr_op_kind::pow),
                                              _b,
                                              expr_number(value(2))))));
    }

    // 3.2.10
    // expr_differentiate_sum
    //   function: the derivative of _term, a sum: its terms' derivatives', a
    // quotient's as a sum of quotients where like ones then make it shorter.
    inline expr_differential_result
    expr_differentiate_sum(
        const expr_term&         _term,
        const std::string&       _name,
        const expr_declarations& _declared,
        expr_differentiating&    _kept
    )
    {
        std::vector<expr_term> terms;
        std::vector<bool>      negative;
        expr_differential      whole;
        expr_differential      parted;
        bool                   other = false;

        expr_sum_terms(_term, false, terms, negative);

        for (std::size_t i = 0; i < terms.size(); ++i)
        {
            const bool quotient = ( (terms.size() > 1) &&
                                    (expr_is_quotient(terms[i], _declared)) );
            expr_differential              apart;
            const expr_differential_result slope =
                ( (quotient)
                      ? expr_differentiate_quotient(terms[i], _name,
                                                    _declared, _kept, apart)
                      : expr_differentiate(terms[i], _name, _declared,
                                           _kept) );

            if (slope.is_err())
            {
                return slope;
            }

            if (slope.value().zero)
            {
                continue;
            }

            other = ( (other) ||
                      ( (quotient) &&
                        (!expr_same_term(apart.term, slope.value().term)) ) );

            // whole, then each quotient's as a sum: side by side
            for (int j = 0; j < 2; ++j)
            {
                expr_differential&     sum = ( (j == 0) ? whole : parted );
                std::vector<expr_term> parts;
                std::vector<bool>      taken;

                expr_sum_terms(( ( (j == 1) && (quotient) )
                                     ? apart.term
                                     : slope.value().term ),
                               negative[i],
                               parts,
                               taken);

                for (std::size_t k = 0; k < parts.size(); ++k)
                {
                    sum = expr_derivative_sum(sum, parts[k], taken[k]);
                }
            }
        }

        if ( (!other) ||
             (whole.zero) )
        {
            return expr_differential_ok(whole);
        }

        std::vector<expr_term> forms(1, whole.term);

        forms.push_back(parted.term);

        return expr_differential_ok(
            expr_differential(expr_shortest(forms, _declared, _kept)));
    }

    // 3.2.11
    // expr_differentiate_power
    //   function: the derivative of _a ^ _b, of derivatives _da and _db
    // (the banner's rule); not_differentiable where a or b holds a matrix
    // or a quaternion.
    inline expr_differential_result
    expr_differentiate_power(
        const expr_term&         _a,
        const expr_term&         _b,
        const expr_differential& _da,
        const expr_differential& _db,
        const expr_declarations& _declared
    )
    {
        const expr_op_kind mul = expr_op_kind::mul;
        const expr_op_kind pow = expr_op_kind::pow;
        const expr_term    power = expr_application(expr_op(pow), _a, _b);
        const expr_term    log_a =
            expr_call("log", std::vector<expr_term>(1, _a));

        // a power of a matrix or a quaternion
        if ( (expr_holds_matrix(_a, _declared))      ||
             (expr_holds_matrix(_b, _declared))      ||
             (expr_holds_quaternion(_a, _declared))  ||
             (expr_holds_quaternion(_b, _declared)) )
        {
            return expr_not_differentiable<expr_differential>(
                "a power of a matrix or a quaternion has no rule");
        }

        // b constant: b * a ^ (b - 1) * da
        if (_db.zero)
        {
            return expr_differential_ok(expr_differential(
                expr_application(
                    expr_op(mul),
                    expr_application(
                        expr_op(mul),
                        _b,
                        expr_application(
                            expr_op(pow),
                            _a,
                            expr_application(expr_op(expr_op_kind::sub),
                                             _b,
                                             expr_number(value(1))))),
                    _da.term)));
        }

        // a constant: a ^ b * log(a) * db, and e ^ b * db
        if (_da.zero)
        {
            const bool e = ( (expr_is_constant(_a)) &&
                             (expr_atom_of(_a).text == "e") );

            return expr_differential_ok(expr_differential(
                expr_application(
                    expr_op(mul),
                    ( (e) ? power
                          : expr_application(expr_op(mul), power, log_a) ),
                    _db.term)));
        }

        // both: a ^ b * (db * log(a) + b * da / a)
        return expr_differential_ok(expr_differential(
            expr_application(
                expr_op(mul),
                power,
                expr_application(
                    expr_op(expr_op_kind::add),
                    expr_application(expr_op(mul), _db.term, log_a),
                    expr_application(
                        expr_op(expr_op_kind::div),
                        expr_application(expr_op(mul), _b, _da.term),
                        _a)))));
    }

NS_END  // internal

// 3.3    The calls
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.3.1
    // expr_differentiate_extreme
    //   function: the derivative of max (_greatest) or min of _arguments, of
    // derivatives _derivatives: the one argument's, or piecewise of each
    // argument's derivative where it is at least (at most) each after it,
    // the last's otherwise, as the first such argument is the extreme.
    inline expr_differential
    expr_differentiate_extreme(
        const std::vector<expr_term>&         _arguments,
        const std::vector<expr_differential>& _derivatives,
        bool                                  _greatest
    )
    {
        std::vector<expr_term> branches;

        // one argument: its own
        if (_arguments.size() == 1)
        {
            return _derivatives[0];
        }

        for (std::size_t i = 0; i + 1 < _arguments.size(); ++i)
        {
            expr_term condition;

            for (std::size_t j = i + 1; j < _arguments.size(); ++j)
            {
                const expr_term step = expr_application(
                    expr_op( (_greatest) ? expr_op_kind::ge
                                         : expr_op_kind::le ),
                    _arguments[i],
                    _arguments[j]);

                condition = ( (j == i + 1)
                                  ? step
                                  : expr_application(
                                        expr_op(expr_op_kind::logical_and),
                                        condition,
                                        step) );
            }

            branches.push_back(condition);
            branches.push_back(_derivatives[i].or_zero());
        }

        branches.push_back(_derivatives.back().or_zero());

        return expr_differential(expr_call("piecewise",
                                           branches));
    }

    // 3.3.2
    // expr_differentiate_algebra
    //   function: the derivative of a call of linear algebra's _function,
    // or of quat, on _arguments of derivatives _derivatives (the banner's
    // rules); not_differentiable of a function with none.
    inline expr_differential_result
    expr_differentiate_algebra(
        const std::string&                    _function,
        const std::vector<expr_term>&         _arguments,
        const std::vector<expr_differential>& _derivatives,
        const expr_declarations&              _declared
    )
    {
        const expr_op_kind     mul = expr_op_kind::mul;
        std::vector<expr_term> pair(2);

        // linear: transpose, trace, quat
        if ( (_function == "transpose")  ||
             (_function == "trace")      ||
             (_function == "quat") )
        {
            std::vector<expr_term> each;

            for (std::size_t i = 0; i < _derivatives.size(); ++i)
            {
                each.push_back(_derivatives[i].or_zero());
            }

            return expr_differential_ok(
                expr_differential(expr_call(_function, each)));
        }

        // det(A) * trace(inv(A) * dA)
        if (_function == "det")
        {
            const expr_term inverse =
                expr_call("inv", std::vector<expr_term>(1, _arguments[0]));

            return expr_differential_ok(expr_differential(
                expr_application(
                    expr_op(mul),
                    expr_call("det",
                              std::vector<expr_term>(1, _arguments[0])),
                    expr_call("trace",
                              std::vector<expr_term>(
                                  1,
                                  expr_application(expr_op(mul),
                                                   inverse,
                                                   _derivatives[0].term))))));
        }

        // -(inv(A) * dA * inv(A))
        if (_function == "inv")
        {
            const expr_term inverse =
                expr_call("inv", std::vector<expr_term>(1, _arguments[0]));

            return expr_differential_ok(expr_differential(
                expr_application(
                    expr_op(expr_op_kind::neg),
                    expr_application(
                        expr_op(mul),
                        expr_application(expr_op(mul),
                                         inverse,
                                         _derivatives[0].term),
                        inverse))));
        }

        // dot and cross: bilinear, dot's first argument of the reals
        if ( (_function == "dot") ||
             (_function == "cross") )
        {
            expr_differential sum;

            if ( (_function == "dot")     &&
                 (!_derivatives[0].zero)  &&
                 (!expr_real_entries(_arguments[0], _declared)) )
            {
                return expr_not_differentiable<expr_differential>(
                    "dot conjugates its first argument, which is not "
                    "known real");
            }

            for (std::size_t i = 0; i < 2; ++i)
            {
                if (!_derivatives[i].zero)
                {
                    pair[0] = ( (i == 0) ? _derivatives[0].term
                                         : _arguments[0] );
                    pair[1] = ( (i == 1) ? _derivatives[1].term
                                         : _arguments[1] );
                    sum     = expr_derivative_sum(sum,
                                                  expr_call(_function, pair),
                                                  false);
                }
            }

            return expr_differential_ok(sum);
        }

        // solve(A, db) - solve(A, dA * solve(A, b))
        if (_function == "solve")
        {
            expr_differential sum;

            if (!_derivatives[1].zero)
            {
                pair[0] = _arguments[0];
                pair[1] = _derivatives[1].term;
                sum     = expr_derivative_sum(sum,
                                              expr_call("solve", pair),
                                              false);
            }

            if (!_derivatives[0].zero)
            {
                pair[0] = _arguments[0];
                pair[1] = _arguments[1];

                const expr_term solved = expr_call("solve", pair);

                pair[1] = expr_application(expr_op(mul),
                                           _derivatives[0].term,
                                           solved);
                sum     = expr_derivative_sum(sum,
                                              expr_call("solve", pair),
                                              true);
            }

            return expr_differential_ok(sum);
        }

        // norm, eig, parts, rotate, rotmat, rotquat, slerp, factorial
        return expr_not_differentiable<expr_differential>(
            _function + " has no rule for its derivative");
    }

    // 3.3.3
    // expr_differentiate_product
    //   function: the derivative by _name of _bound, a finite product whose
    // body's is _derivative: of a body known positive in _inside, the
    // product times the sum of _derivative over the body, one pass over the
    // index; and of any other, whose factors may be 0 or may not commute,
    // the product rule itself, the sum over an index of its own of the
    // factors before it, its factor's derivative, and the factors after it.
    inline expr_term
    expr_differentiate_product(
        const expr_bound&        _bound,
        const expr_term&         _derivative,
        const std::string&       _name,
        const expr_declarations& _inside
    )
    {
        expr_bound sum = _bound;

        sum.binding = expr_binding::sum;

        // of its logarithm
        if (expr_known_positive(_bound.body, _inside))
        {
            sum.body = expr_application(expr_op(expr_op_kind::div),
                                        _derivative,
                                        _bound.body);

            return expr_application(expr_op(expr_op_kind::mul),
                                    expr_bound_term(_bound),
                                    expr_bound_term(sum));
        }

        // an index of its own, that nothing in the product reads
        std::vector<std::string> taken(1, _name);

        expr_read_variables(_bound.body, taken);
        expr_read_variables(_derivative, taken);
        expr_read_variables(_bound.bounds[0], taken);
        expr_read_variables(_bound.bounds[1], taken);

        const std::string index  = expr_fresh_name(_bound.variable, taken);
        const expr_term   at     = expr_variable(index);
        const expr_term   one    = expr_number(value(1));
        expr_bound        before = _bound;
        expr_bound        after  = _bound;

        before.bounds[1] = expr_application(expr_op(expr_op_kind::sub),
                                            at,
                                            one);
        after.bounds[0]  = expr_application(expr_op(expr_op_kind::add),
                                            at,
                                            one);
        sum.variable     = index;
        sum.body         =
            expr_application(
                expr_op(expr_op_kind::mul),
                expr_application(expr_op(expr_op_kind::mul),
                                 expr_bound_term(before),
                                 expr_substitute(_derivative,
                                                 _bound.variable,
                                                 at)),
                expr_bound_term(after));

        return expr_bound_term(sum);
    }

    // 3.3.4
    // expr_differentiate_integral
    //   function: the derivative by _name of _bound, an integral, by Leibniz's
    // rule: the integral of its body's derivative, where the body reads _name;
    // and each bound that does, its derivative times the body there, the lower
    // one's taken off.
    inline expr_differential_result
    expr_differentiate_integral(
        const expr_bound&        _bound,
        const std::string&       _name,
        const expr_declarations& _declared,
        expr_differentiating&    _kept
    )
    {
        // what is simplified in the body's domains
        expr_differentiating           within(_kept.form);
        const expr_differential_result inside =
            ( (_bound.variable == _name)
                  ? expr_differential_ok(expr_differential())
                  : expr_differentiate(_bound.body,
                                       _name,
                                       expr_declared_inside(_bound,
                                                            _declared),
                                       within) );
        expr_differential              sum;

        if (inside.is_err())
        {
            return inside;
        }

        // what the body gains
        if (!inside.value().zero)
        {
            expr_bound gained = _bound;

            gained.body = inside.value().term;
            sum         = expr_differential(expr_bound_term(gained));
        }

        // the upper bound's, then the lower one's
        for (std::size_t i = 2; i > 0; --i)
        {
            const expr_differential_result moved =
                expr_differentiate(_bound.bounds[i - 1], _name, _declared,
                                   _kept);

            if (moved.is_err())
            {
                return moved;
            }

            if (!moved.value().zero)
            {
                sum = expr_derivative_sum(
                    sum,
                    expr_application(expr_op(expr_op_kind::mul),
                                     expr_substitute(_bound.body,
                                                     _bound.variable,
                                                     _bound.bounds[i - 1]),
                                     moved.value().term),
                    (i == 1));
            }
        }

        return expr_differential_ok(sum);
    }

    // 3.3.5
    // expr_differentiate_bound
    //   function: the derivative of _term, a call that binds a variable, by
    // _name, which it reads outside what it binds: a finite sum's, the sum of
    // its body's derivative; a product's, expr_differentiate_product; an
    // integral's, expr_differentiate_integral; and a limit's that the rules
    // know, the term's it is. A series', and any other limit's, are not, in
    // general, those of its terms, and are refused, as is a sum or a product
    // whose bounds hold _name; and a Taylor polynomial's waits for it to be
    // written out, not_expanded.
    inline expr_differential_result
    expr_differentiate_bound(
        const expr_term&         _term,
        const std::string&       _name,
        const expr_declarations& _declared,
        expr_differentiating&    _kept
    )
    {
        const expr_result<expr_bound> read     = expr_bound_of(_term);
        const std::string&            function = expr_op_of(_term).function;

        if (read.is_err())
        {
            return err<expr_differential, expr_error>(read.error());
        }

        expr_bound              bound  = read.value();
        const expr_declarations inside = expr_declared_inside(bound,
                                                              _declared);
        // what is simplified in the body's domains
        expr_differentiating    within(_kept.form);

        // a Taylor polynomial: written out first
        if (bound.binding == expr_binding::taylor)
        {
            return err<expr_differential, expr_error>(
                expr_error(expr_status::not_expanded,
                           expr_no_offset,
                           "taylor is written out by expr_expand before a "
                           "derivative"));
        }

        expr_limit_options options;
        expr_term          limit;

        // a limit the rules know: the term it is
        if ( (bound.binding == expr_binding::limit) &&
             (options.method != expr_limit_method::numeric) )
        {
            options.side = ( (bound.sided) ? bound.side : options.side );
            static_cast<void>(
                expr_limit_term(bound.body, bound.variable, bound.bounds[0],
                                options, _declared, limit));
        }

        if (!limit.empty())
        {
            return expr_differentiate(limit, _name, _declared, _kept);
        }

        if (bound.binding == expr_binding::integral)
        {
            return expr_differentiate_integral(bound, _name, _declared, _kept);
        }

        // a bound that holds the variable
        for (std::size_t i = 0; i < bound.bounds.size(); ++i)
        {
            if (expr_holds_variable(bound.bounds[i], _name))
            {
                return expr_not_differentiable<expr_differential>(
                    "a bound of " + function + " that holds the variable "
                    "has no derivative");
            }
        }

        // a series or a limit
        if ( (bound.binding == expr_binding::series)  ||
             (bound.binding == expr_binding::limit)   ||
             ( (bound.binding == expr_binding::sum)  &&
               (expr_is_constant(bound.bounds[1]))   &&
               (expr_atom_of(bound.bounds[1]).text == "inf") ) )
        {
            return expr_not_differentiable<expr_differential>(
                "the derivative of an infinite series or a limit is not "
                "always its terms'");
        }

        const expr_differential_result derivative =
            expr_differentiate(bound.body, _name, inside, within);

        // its error, or none of the body's
        if ( (derivative.is_err()) ||
             (derivative.value().zero) )
        {
            return derivative;
        }

        // a sum: term by term
        if (bound.binding == expr_binding::sum)
        {
            bound.body = derivative.value().term;

            return expr_differential_ok(
                expr_differential(expr_bound_term(bound)));
        }

        return expr_differential_ok(
            expr_differential(
                expr_differentiate_product(bound,
                                           derivative.value().term,
                                           _name,
                                           inside)));
    }

    // 3.3.6
    // expr_differentiate_call
    //   function: the derivative of _term, a call, by _name: piecewise's,
    // max's and min's, linear algebra's, or the chain rule's of the
    // table's partials (the banner's).
    inline expr_differential_result
    expr_differentiate_call(
        const expr_term&         _term,
        const std::string&       _name,
        const expr_declarations& _declared,
        expr_differentiating&    _kept
    )
    {
        const std::string&             function = expr_op_of(_term).function;
        const std::vector<expr_term>&  arguments = expr_operands_of(_term);
        std::vector<expr_differential> derivatives;
        bool                           none      = true;

        // each argument's derivative
        for (std::size_t i = 0; i < arguments.size(); ++i)
        {
            // piecewise's conditions: as they are
            if ( (function == "piecewise")  &&
                 (i % 2 == 0)               &&
                 (i + 1 < arguments.size()) )
            {
                derivatives.push_back(expr_differential());

                continue;
            }

            const expr_differential_result derivative =
                expr_differentiate(arguments[i], _name, _declared, _kept);

            if (derivative.is_err())
            {
                return derivative;
            }

            none = ( (none) && (derivative.value().zero) );
            derivatives.push_back(derivative.value());
        }

        // no argument holds the variable
        if (none)
        {
            return expr_differential_ok(expr_differential());
        }

        // piecewise: of its branches' derivatives
        if (function == "piecewise")
        {
            std::vector<expr_term> branches;

            for (std::size_t i = 0; i < arguments.size(); ++i)
            {
                const bool condition = ( (i % 2 == 0) &&
                                         (i + 1 < arguments.size()) );

                branches.push_back( (condition) ? arguments[i]
                                                : derivatives[i].or_zero() );
            }

            return expr_differential_ok(
                expr_differential(expr_call("piecewise", branches)));
        }

        // truth values
        if ( (function == "all_of") ||
             (function == "any_of") )
        {
            return expr_not_differentiable<expr_differential>(
                function + " is a truth value, which has no derivative");
        }

        const expr_function* entry =
            expr_standard_functions().find(function);
        const bool           of_reals =
            ( (function == "abs")    || (function == "sign")   ||
              (function == "real")   || (function == "imag")   ||
              (function == "conj")   || (function == "arg")    ||
              (function == "floor")  || (function == "ceil")   ||
              (function == "round")  || (function == "trunc")  ||
              (function == "min")    || (function == "max")    ||
              (function == "atan2")  || (function == "hypot")  ||
              (function == "fmod")   || (function == "remainder") );

        // a function of the reals: each argument that holds the variable
        // known real (S274)
        for (std::size_t i = 0; ( (of_reals) && (i < arguments.size()) );
             ++i)
        {
            if ( (!derivatives[i].zero)                       &&
                 (!expr_known_real(arguments[i], _declared)) )
            {
                return expr_not_differentiable<expr_differential>(
                    function + " has no complex derivative, and its "
                    "argument is not known real: declare its variables "
                    "real");
            }
        }

        if ( (function == "max") ||
             (function == "min") )
        {
            return expr_differential_ok(
                expr_differentiate_extreme(arguments,
                                           derivatives,
                                           (function == "max")));
        }

        // no partials: linear algebra's own, or none
        if ( (entry == D_NULLPTR) ||
             (entry->partial == D_NULLPTR) )
        {
            return expr_differentiate_algebra(function,
                                              arguments,
                                              derivatives,
                                              _declared);
        }

        expr_differential sum;

        // the chain rule: each partial times its argument's derivative
        for (std::size_t i = 0; i < arguments.size(); ++i)
        {
            if (derivatives[i].zero)
            {
                continue;
            }

            // a scalar function of a matrix or a quaternion
            if ( (expr_holds_matrix(arguments[i], _declared)) ||
                 (expr_holds_quaternion(arguments[i], _declared)) )
            {
                return expr_not_differentiable<expr_differential>(
                    function + " of a matrix or a quaternion has no rule");
            }

            const expr_result<expr_term> partial =
                entry->partial(arguments, i);

            if (partial.is_err())
            {
                return err<expr_differential, expr_error>(partial.error());
            }

            sum = expr_derivative_sum(
                sum,
                expr_application(expr_op(expr_op_kind::mul),
                                 derivatives[i].term,
                                 partial.value()),
                false);
        }

        return expr_differential_ok(sum);
    }

    inline expr_differential_result
    expr_differentiate(
        const expr_term&         _term,
        const std::string&       _name,
        const expr_declarations& _declared,
        expr_differentiating&    _kept
    )
    {
        // where memory ran out, no further
        if (expr_memory_reserve::is_short())
        {
            return err<expr_differential, expr_error>(expr_no_memory());
        }

        // a part that does not hold the variable: 0
        if (!expr_holds_variable(_term, _name))
        {
            return expr_differential_ok(expr_differential());
        }

        // the variable itself: 1
        if (!expr_is_application(_term))
        {
            return expr_differential_ok(
                expr_differential(expr_number(value(1))));
        }

        const expr_op_kind             kind     = expr_op_of(_term).kind;
        const std::vector<expr_term>&  operands = expr_operands_of(_term);
        std::vector<expr_differential> derivatives;
        bool                           none     = true;

        // a call that binds a variable: its body's
        if (expr_binding_of(expr_op_of(_term)) != expr_binding::none)
        {
            return expr_differentiate_bound(_term, _name, _declared, _kept);
        }

        // a call: its own rules
        if (kind == expr_op_kind::call)
        {
            return expr_differentiate_call(_term, _name, _declared, _kept);
        }

        // relations and truth values
        if ( (kind == expr_op_kind::eq)           ||
             (kind == expr_op_kind::ne)           ||
             (kind == expr_op_kind::lt)           ||
             (kind == expr_op_kind::le)           ||
             (kind == expr_op_kind::gt)           ||
             (kind == expr_op_kind::ge)           ||
             (kind == expr_op_kind::logical_and)  ||
             (kind == expr_op_kind::logical_or)   ||
             (kind == expr_op_kind::logical_not) )
        {
            return expr_not_differentiable<expr_differential>(
                "a relation or a truth value has no derivative");
        }

        if (kind == expr_op_kind::factorial)
        {
            return expr_not_differentiable<expr_differential>(
                "factorial has no rule for its derivative");
        }

        // an index: the indices hold no variable; dA[i]
        if (kind == expr_op_kind::index)
        {
            for (std::size_t i = 1; i < operands.size(); ++i)
            {
                if (expr_holds_variable(operands[i], _name))
                {
                    return expr_not_differentiable<expr_differential>(
                        "an index that holds the variable has no "
                        "derivative");
                }
            }
        }

        // a quotient of numbers
        if (expr_is_quotient(_term, _declared))
        {
            expr_differential apart;

            return expr_differentiate_quotient(_term, _name, _declared, _kept,
                                               apart);
        }

        // a sum
        if ( (kind == expr_op_kind::add)  ||
             (kind == expr_op_kind::sub)  ||
             (kind == expr_op_kind::neg) )
        {
            return expr_differentiate_sum(_term, _name, _declared, _kept);
        }

        // each operand's derivative
        for (std::size_t i = 0; i < operands.size(); ++i)
        {
            const expr_differential_result derivative =
                expr_differentiate(operands[i], _name, _declared, _kept);

            if (derivative.is_err())
            {
                return derivative;
            }

            none = ( (none) && (derivative.value().zero) );
            derivatives.push_back(derivative.value());
        }

        // no operand's derivative but 0, a condition's alone holding it
        if (none)
        {
            return expr_differential_ok(expr_differential());
        }

        switch (kind)
        {
            case expr_op_kind::pos:
                return expr_differential_ok(
                    expr_differential(expr_application(expr_op(kind),
                                                       derivatives[0].term)));
            case expr_op_kind::mul:
            {
                expr_differential sum;

                for (std::size_t i = 0; i < operands.size(); ++i)
                {
                    if (!derivatives[i].zero)
                    {
                        std::vector<expr_term> factors = operands;

                        factors[i] = derivatives[i].term;
                        sum        = expr_derivative_sum(
                                         sum,
                                         expr_derivative_product(factors),
                                         false);
                    }
                }

                return expr_differential_ok(sum);
            }
            case expr_op_kind::div:
                return expr_differentiate_quotient(operands[0],
                                                   operands[1],
                                                   derivatives[0],
                                                   derivatives[1],
                                                   _declared);
            case expr_op_kind::pow:
                return expr_differentiate_power(operands[0],
                                                operands[1],
                                                derivatives[0],
                                                derivatives[1],
                                                _declared);
            case expr_op_kind::mod:
            {
                expr_differential sum;

                for (std::size_t i = 0; i < 2; ++i)
                {
                    if (derivatives[i].zero)
                    {
                        continue;
                    }

                    if (!expr_known_real(operands[i], _declared))
                    {
                        return expr_not_differentiable<expr_differential>(
                            "mod has no complex derivative, and its "
                            "operand is not known real: declare its "
                            "variables real");
                    }

                    sum = expr_derivative_sum(
                        sum,
                        expr_application(
                            expr_op(expr_op_kind::mul),
                            derivatives[i].term,
                            expr_partial_rule<expr_fn::mod>(operands,
                                                            i).value()),
                        false);
                }

                return expr_differential_ok(sum);
            }
            case expr_op_kind::transpose:
                // A' conjugates: of real entries alone
                if (!expr_real_entries(operands[0], _declared))
                {
                    return expr_not_differentiable<expr_differential>(
                        "' conjugates, and its operand is not known "
                        "real: declare its variables real");
                }

                return expr_differential_ok(
                    expr_differential(expr_application(expr_op(kind),
                                                       derivatives[0].term)));
            case expr_op_kind::index:
            {
                std::vector<expr_term> indexed = operands;

                indexed[0] = derivatives[0].term;

                return expr_differential_ok(
                    expr_differential(expr_application(expr_op(kind),
                                                       indexed)));
            }
            case expr_op_kind::vector:
            case expr_op_kind::matrix:
            case expr_op_kind::row:
            {
                std::vector<expr_term> elements;

                for (std::size_t i = 0; i < operands.size(); ++i)
                {
                    elements.push_back(
                        (derivatives[i].zero)
                            ? expr_zero_like(operands[i], _declared)
                            : derivatives[i].term);
                }

                return expr_differential_ok(
                    expr_differential(expr_application(expr_op_of(_term),
                                                       elements)));
            }
            default:
                return expr_not_differentiable<expr_differential>(
                    "an operator of no kind the derivative knows");
        }
    }

NS_END  // internal


//==============================================================================
// 4.  DERIVATIVES
//==============================================================================

// 4.1    The entries, defined
//------------------------------------------------------------------------------
NS_INTERNAL

    // antiderivative_writer.hpp's 1.3
    D_MATH_EXPR_FN expr_term
    expr_one_quotient(
        const expr_term&         _term,
        const std::string&       _variable,
        const expr_declarations& _declared
    );

NS_END  // internal

// 4.1.1
// expr_derivative
//   functions: 1.1.1's, defined.
D_NODISCARD D_MATH_EXPR_FN expr_result<expr_term>
expr_derivative(
    const expr_term&               _term,
    const std::string&             _variable,
    const expr_declarations&       _declared,
    const expr_derivative_options& _options
)
{
    const expr_declaration of = expr_domain_of(_declared, _variable);

    // a term made by default
    if (_term.empty())
    {
        return err<expr_term, expr_error>(
            expr_error(expr_status::missing_operand,
                       expr_no_offset,
                       "expr_derivative: a term made by default, with "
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
        return internal::expr_not_differentiable<expr_term>(
            "a derivative by " + _variable + ", declared a matrix or a "
            "quaternion, has no rule");
    }

    // what is simplified, from one rule to the next, and the form asked for
    internal::expr_differentiating           kept(_options.form);
    const internal::expr_differential_result derivative =
        internal::expr_differentiate(_term, _variable, _declared, kept);

    if (derivative.is_err())
    {
        return err<expr_term, expr_error>(derivative.error());
    }

    // 0, in the term's shape
    if (derivative.value().zero)
    {
        return ok<expr_term, expr_error>(
            expr_simplify(internal::expr_zero_like(_term, _declared),
                          _declared));
    }

    const expr_term made  = internal::expr_simplify_kept(
        derivative.value().term, _declared, kept);
    const expr_term found =
        ( (_options.form == expr_derivative_form::fraction)
              ? expr_simplify(internal::expr_one_quotient(made, _variable,
                                                          _declared),
                              _declared)
              : made );

    // one with no value at any number: that of the term once it is simplified,
    // where a part of it is a constant that an outer function has no slope at,
    // as asin(sign(x)) of an x above 0
    if (internal::expr_lacks_value(found))
    {
        const expr_term              simple = expr_simplify(_term, _declared);
        const expr_result<expr_term> again  =
            ( (internal::expr_same_term(simple, _term))
                  ? ok<expr_term, expr_error>(found)
                  : expr_derivative(simple, _variable, _declared, _options) );

        if ( (again.is_ok()) &&
             (!internal::expr_lacks_value(again.value())) )
        {
            return again;
        }
    }

    return ok<expr_term, expr_error>(found);
}

D_NODISCARD D_MATH_EXPR_FN expr_result<expr_term>
expr_derivative(
    const expr_term&               _term,
    const std::string&             _variable,
    unsigned                       _order,
    const expr_declarations&       _declared,
    const expr_derivative_options& _options
)
{
    expr_result<expr_term> current = ok<expr_term, expr_error>(_term);

    // _order times, each of the one before
    for (unsigned i = 0; ( (i < _order) && (current.is_ok()) ); ++i)
    {
        current = expr_derivative(current.value(),
                                  _variable,
                                  _declared,
                                  _options);
    }

    return current;
}

// 4.1.2
// expr_gradient
//   function: 1.1.2's, defined.
D_NODISCARD D_MATH_EXPR_FN expr_result<std::vector<expr_term> >
expr_gradient(
    const expr_term&                _term,
    const std::vector<std::string>& _variables,
    const expr_declarations&        _declared,
    const expr_derivative_options&  _options
)
{
    std::vector<expr_term> gradient;

    // by each name, in order
    for (std::size_t i = 0; i < _variables.size(); ++i)
    {
        const expr_result<expr_term> derivative =
            expr_derivative(_term, _variables[i], _declared, _options);

        if (derivative.is_err())
        {
            return err<std::vector<expr_term>, expr_error>(
                derivative.error());
        }

        gradient.push_back(derivative.value());
    }

    return ok<std::vector<expr_term>, expr_error>(gradient);
}

NS_END  // math
NS_END  // djinterp

// read whole: integral_exact.hpp may be, once what else it needs is
#define D_INTERNAL_MATH_EXPR_READ_DERIVATIVE 1

// djinterp
#include "./integral_exact.hpp"  // expr_integral_exact, which reads this whole

#endif  // D_INTERNAL_MATH_EXPR_DEFINED

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_DERIVATIVE_HPP
