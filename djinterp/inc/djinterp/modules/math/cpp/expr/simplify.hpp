/*******************************************************************************
* djinterp [math]                                                   simplify.hpp
*
* Simplification: a term rewritten to a simpler one of the same value; the
* fifth layer's second rewrite.
*   THE RULES, each at a node whose operands are simplified already:
*     constants: an operator or a call whose operands are each an exact
*       number, true or false is its value as a value (evaluate.hpp), where
*       that value is exact, a number of its own, or a boolean, the constant
*       true or false: 1/3 + 1/6 is 1/2, sqrt(4) is 2, 1 < 2 is true. Where
*       it is inexact or an error, as sqrt(2), 25! and 1 / 0 are, the node
*       stays as it is;
*     turns: the sine, the cosine and the tangent of a rational multiple of
*       pi are their values where those are rational, as sin(pi / 6) = 1/2, or
*       of a quarter, a third or a sixth of pi, sin(pi / 4) = sqrt(2) / 2; and
*       with D_CFG_MATH_EXPR_ANGLES_ALL every one that square roots write;
*     powers: x ^ 1 is x, and x ^ 0 and 1 ^ x are 1; (x ^ a) ^ n is x ^
*       (a * n) of a whole n, and of any where x is positive, and sqrt(x) ^ 2
*       and cbrt(x) ^ 3 are x;
*     sums: the terms of a chain of + and -, the unary - and + among them,
*       each an exact coefficient times its other factors, are collected by
*       those factors, in any order: their coefficients summed exactly, the
*       exact numbers among them summed into one, and a term whose
*       coefficient sums to 0 dropped. x + 0 is x, 0 - x is -x, -(-x) is x,
*       2 * x + 3 * x is 5 * x, x * y + y * x is 2 * x * y, x / 2 + x / 2 is
*       x, x + 1 + x is 2 * x + 1, x - x is 0;
*     branches: piecewise drops a branch whose condition is false, and every
*       one after a branch whose condition is true;
*     products: the exact numbers among the factors of a chain of * and /
*       are multiplied into one coefficient, written first, or where a number
*       divides beside another factor as one quotient; and the factors of one
*       base are gathered into one power: 2 * x * 3 is 6 * x, 1 * x and x / 1
*       are x, 0 * x is 0, and 2 / (4 * a) is 1 / (2 * a); x * x is x ^ 2, x ^
*       3 / x is x ^ 2, and x / x is 1.
*   MATRICES do not commute: A * B is not B * A. A factor that holds a vector
* or a matrix, a literal, a matrix a fold made or a variable declared one,
* keeps its place among the others that do, so that two terms are alike only
* where those stand in the same order, and A * B + B * A stays as it is; a
* number, a variable not declared a matrix or any factor that holds no
* matrix commutes with every other, so that 2 * A * x + x * A is 3 * A * x,
* in its first term's order (S251). Nor does a rule make an error of
* matrices a value: A ^ 1 is A only where A is square by its shape, a
* literal, a matrix a fold made or a variable declared so, a literal of
* blocks, [A, b], never, as its shape only its value tells (S261); and in a
* sum that holds a matrix the terms of coefficient 0 it drops are written as
* one 0, since a matrix plus a number is an error (S246): [1, 2] + 0 stays,
* and x - x + [1, 2] is 0 + [1, 2].
*   QUATERNIONS do not commute either (S277): a factor that holds one, jm, km,
* a call of quat, a quaternion a fold made or a variable declared one, keeps
* its place among the others that do, as a matrix does; and so, in a product
* that holds a quaternion, does every factor not known real (domain.hpp):
* im, a call of complex, a complex number a fold made, a variable not
* declared real, and a term such as sqrt(-2), whose value is complex, as im
* jm is km and jm im -km. So jm * km + km * jm, im * jm - jm * im and
* x * jm + jm * x stay as they are, and an exact quaternion, or an exact
* complex number beside one, is a factor in its place, never part of the
* coefficient. A factor known real commutes with every factor: 2 * jm * 3 is
* 6 * jm, and of x declared real x * jm + jm * x is 2 * x * jm (S376).
*   DECLARED DOMAINS (domain.hpp). A variable is a complex number unless it
* is declared otherwise (S274), so that every rule holds at every complex
* binding: x * y + y * x is 2 * x * y, x ^ 0 is 1, and what is kept, below,
* is kept for complex numbers. Declared real, positive or an integer, a
* variable takes the rules true only there: sqrt(b ^ 2) is |b| of a b known
* real, |t| is t and arg(t) 0 of a t known not to be below 0, so that |x ^ 2|
* is x ^ 2 of a real x, conj(t) and real(t) are t and imag(t) is 0 of a t
* known real, sign(t) is 1 and 0 ^ t 0 of a t known positive, and floor,
* ceil, round and trunc of a t known an integer are t, sin(pi * t) 0 and
* cos(pi * t) (-1) ^ t. Declared a quaternion, it keeps its place as jm does;
* declared a matrix, as a literal does, and is never well formed, so that
* A - A is 0 * A and A ^ 0 and 0 * A stay.
*   CALLS THAT BIND A VARIABLE (binder.hpp). A body is simplified with its
* call's own variable an integer, where it is an index, or real, where a limit
* is taken in it or it is integrated over, whatever the term declares of that
* name; then the bounds. A sum or a product that then reads no variable, from
* one integer to another, of no more terms than D_CFG_MATH_EXPR_SUM_FOLD_TERMS,
* is its value where that is exact: sum(k ^ 2, k, 1, 10) is 385. A series, or a
* sum to inf, of a rational sum is it, where series_exact.hpp knows it:
* series(1 / 2 ^ k, k, 0) is 2. Any other stays, as its value is not exact. A
* limit is written where the rules of limit_exact.hpp know it, by the domains
* declared, limit(sin(a * x) / x, x, 0) as a; and stays where they do not, or
* where D_CFG_MATH_EXPR_LIMIT asks for numeric ones. An integral of 0, or from
* a bound to itself, is 0; any other is what an antiderivative makes of it
* (integral_exact.hpp) where that is no larger than the call, integral(1 / x, x,
* 1, 2) being log(2), and stays where it is, or where there is none. A call of
* taylor is written out first (summation.hpp, expr_expand).
*   A sum or a product is collected once, at the root of its chain, and in the
* first order of its terms and factors. Each rule makes the term it rewrites
* smaller, or as small with fewer terms, as x + x and 2 * x are; so a pass of
* the rules is made, and made again, until one changes nothing, as
* parse/expression's rewrite_to_fixpoint makes its passes; the result is no
* larger than the term; and a term with nothing to simplify comes back as it
* was, x * 2 as x * 2.
*   THE VALUE KEPT. At every binding of its variables in their domains, a
* variable not declared a complex number, at which each part of the term has a
* finite value, a number or a boolean, the simplified term's value is the same:
* exactly, where the term's is exact, and the same number where it is not,
* rounded perhaps otherwise, as 2 * x + 3 * x rounds once where it rounded
* twice. In a type, a constant folded is the type's nearest to its exact value,
* which may be far from what the type computes: 10 mod 0.001 is 0, where in
* double it is nearly 0.001. Where a part's value is an error, an infinity or a
* NaN, the simplified term's may differ, as in other computer algebra systems: x
* - x is 0 at any x, and 0 * (1 / x) is 0 at x = 0; pi - pi is the exact 0, so
* that 1 / (pi - pi), an infinity as a value, is a pole error after. A part that
* has no value whatever the variables are does not drop, and makes no number
* (S832): 0 / 0 and x + 0 / 0 stay, inf / inf too, and log(0) - log(0) is 0 *
* log(0). And one drops only where it is well formed: each call of a function
* the standard table has, with a number of arguments it takes, and each operator
* on a number of operands it takes, so that an unknown name's or a wrong arity's
* error stays, as in 0 * f(x). A literal, a matrix a fold made, or a variable
* declared a matrix, is never well formed, as it has no value in a type, so that
* [1, 2] - [1, 2] is 0 * [1, 2], the matrix of zeros, and 0 * A stays: a term of
* matrices drops nothing, and keeps its value as a matrix.
*   STEPS. Step 18 (2f) filled expr_simplify, step 20 (3b) kept the order of
* its matrices, and step 21 (3c) took no literal of blocks for square; step 24
* (3f) kept the order of its quaternions, and of complex numbers beside them
* (S277); step 25 (4a), its second part, gave its variables declared domains, a
* variable not declared a complex number, and beside a quaternion kept every
* factor not known real in its place (S274); its third part adds what the
* derivative needs; step 27 (4c), its second part, the calls that bind a
* variable, and its fourth the limits known by rules; S708's chunk, 108, the
* integrals; and step 28 (4d) those an antiderivative gives, a product's equal
* factors as one power (S674), and turns; S810's chunk, 111, a pass that does
* not go again into what it left as it was; and chunk 114 the common angles'
* sines (S801), and what has no value kept (S832).
*
* HOW TO USE
* ----------
*   Reached through expr.hpp: expr::simplify calls it. expr_simplify(term)
* gives a term no larger, but for a sine D_CFG_MATH_EXPR_ANGLES_ALL writes out,
* of the same value wherever each part's value is finite, each variable a
* complex number; expr_simplify(term, declarations) the same, each variable of
* its declared domain (domain.hpp).
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_EXPR_SUM_FOLD_TERMS (modules/math/config/cpp/expr/cfg_expr.h):
* the most terms of a sum or a product it folds, 1024 by default, 0 for any
* number; D_CFG_MATH_EXPR_ANGLES, which angles' sines are written out;
* D_CFG_MATH_EXPR_SERIES_EXACT, whether a series' rational sum is written, 1 by
* default; D_CFG_MATH_EXPR_LIMIT and its _SIDE, _STEPS and _GENERIC, whether and
* how a limit is; and D_CFG_MATH_EXPR_QUADRATURE_EXACT, 1 by default, and its
* _STEPS, whether and how an integral is. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) sections 2 to 4 are the language's own source's alone. It
* compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/simplify.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ENTRY
    ---------
    1.  A term simplified
         1.  expr_simplify
2.  WHAT THE RULES ASK
    ------------------
    1.  Of a leaf
         1.  expr_exact_number
             expr_is_exactly
         2.  expr_is_truth
    2.  Of a term
         1.  expr_holds_matrix
         2.  expr_holds_quaternion
         3.  expr_size_of
         4.  expr_square_matrix
         5.  expr_well_formed
         6.  expr_is_infinity
             expr_is_nothing
             expr_closed_none
             expr_reach
             expr_reach_of
             expr_lacks_value
             expr_may_drop
3.  THE RULES
    ---------
    1.  Constants
         1.  expr_fold_constants
    2.  Powers
         1.  expr_raised
         2.  expr_one_root
             expr_root_power
         3.  expr_power_of_power
             expr_power_identities
    3.  Sums and products
         1.  expr_factor
             expr_monomial
         2.  expr_commutes
             expr_factors_of
         3.  expr_summands_of
         4.  expr_same_factors
         5.  expr_one_quotient
             expr_quotient_term
             expr_monomial_term
             expr_product_term
         6.  expr_collect_sum
         7.  expr_power_read
             expr_gather_powers
         8.  expr_collect_product
    4.  Declared domains
         1.  expr_exact_angle
             expr_exact_part
             expr_exact_angle_term
         2.  expr_exact_cosine
         3.  expr_turn_identities
         4.  expr_domain_identities
         5.  expr_branch_identities
4.  SIMPLIFICATION
    --------------
    1.  A pass
         1.  expr_chain
         2.  expr_unchanged
         3.  expr_simplified
         4.  expr_simplify_passes
         5.  expr_fold_bound
         6.  expr_integral_of_nothing
         7.  expr_ruled_bound
         8.  expr_simplify_bound
         9.  expr_simplify_node
             expr_simplify_pass
    2.  The entry, defined
         1.  expr_simplify_kept
         2.  expr_simplify
*/

#ifndef DJINTERP_MATH_EXPR_SIMPLIFY_HPP
#define DJINTERP_MATH_EXPR_SIMPLIFY_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../config/cpp/expr/cfg_expr.h"  // D_CFG_MATH_EXPR_SUM_FOLD_TERMS,
                                             // D_MATH_EXPR_FN,
                                             // D_INTERNAL_MATH_EXPR_DEFINED
#include "../math_common.hpp"                // NS_MATH
#include "./domain.hpp"                      // expr_declarations
#include "./term.hpp"                        // expr_term


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE ENTRY
//==============================================================================

// 1.1    A term simplified
//------------------------------------------------------------------------------
// 1.1.1
// expr_simplify
/**
 * @brief A term rewritten to a simpler one with the same value, its
 *        variables of the domains declared.
 *
 * @param[in] _term      the term.
 * @param[in] _declared  its variables' domains (domain.hpp); a variable
 *                       not declared is a complex number (S274).
 * @return _term with its constants folded, its powers' identities and its
 *         declared domains' applied, and its sums' terms and its products'
 *         factors collected, until none of these changes it (the banner's
 *         rules); no larger than _term, and _term itself where nothing
 *         simplifies, or where it is a term made by default. Its value is
 *         _term's at every binding of its variables in their domains at
 *         which each part of _term has a finite value: the same exact
 *         number where that is exact, else the same number, rounded
 *         perhaps otherwise. A part with no value at any binding stays.
 */
D_NODISCARD D_MATH_EXPR_FN expr_term
expr_simplify(
    const expr_term&         _term,
    const expr_declarations& _declared
);

/**
 * @brief A term rewritten to a simpler one with the same value, no
 *        variable declared: each a complex number (S274).
 *
 * @param[in] _term  the term.
 * @return expr_simplify(_term, expr_declarations()).
 */
D_NODISCARD inline expr_term
expr_simplify(
    const expr_term& _term
)
{
    return expr_simplify(_term,
                         expr_declarations());
}

NS_END  // math
NS_END  // djinterp

#if D_INTERNAL_MATH_EXPR_DEFINED

// std
#include <cmath>          // std::isfinite, std::isinf, std::isnan
#include <cstddef>        // std::size_t
#include <unordered_map>  // std::unordered_map
#include <vector>         // std::vector
// djinterp
#include "../../../parse/cpp/expression/expression_ops.hpp" // size,
                                                       // structural_equal
#include "../complex.hpp"                              // math::complex
#include "../value.hpp"                                // value
#include "./antiderivative_options.hpp"                // the options' struct
#include "./binder.hpp"                                // expr_bound_of
#include "./complex_kind.hpp"                          // expr_complex_to
#include "./evaluate.hpp"                              // expr_evaluate,
                                                       // expr_integral_exact
#include "./expr_common.hpp"                           // expr_result
#include "./limit_exact.hpp"                           // expr_limit_term
#include "./matrix_kind.hpp"                           // expr_is_matrix
#include "./memory_reserve.hpp"                        // expr_memory_reserve
#include "./quaternion_kind.hpp"                       // expr_is_quaternion
#include "./operator.hpp"                              // expr_op_kind
#include "./program.hpp"                               // expr_compile

NS_DJINTERP
NS_MATH


//==============================================================================
// 2.  WHAT THE RULES ASK
//==============================================================================

// 2.1    Of a leaf
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // expr_exact_number, expr_is_exactly
    //   functions: whether _term is a number of an exact value, an integer or
    // a rational, its value then written to _out; and whether _value is
    // exact and the whole number _whole.
    inline bool
    expr_exact_number(
        const expr_term& _term,
        value&           _out
    )
    {
        // a number, exact
        if ( (!expr_is_number(_term)) ||
             (!expr_atom_of(_term).number.is_exact()) )
        {
            return false;
        }

        _out = expr_atom_of(_term).number;

        return true;
    }

    inline bool
    expr_is_exactly(
        const value& _value,
        dj_math_imax _whole
    )
    {
        dj_math_imax whole = 0;

        return ( (_value.is_exact())  &&
                 (_value.to(whole))   &&
                 (whole == _whole) );
    }

    // 2.1.2
    // expr_is_truth
    //   function: whether _term is the constant true or the constant false.
    inline bool
    expr_is_truth(
        const expr_term& _term
    )
    {
        return ( (expr_is_constant(_term)) &&
                 ( (expr_atom_of(_term).text == "true") ||
                   (expr_atom_of(_term).text == "false") ) );
    }

NS_END  // internal

// 2.2    Of a term
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.2.1
    // expr_holds_matrix
    //   function: whether _term holds a vector or a matrix: a literal, a
    // number a fold made that is a matrix, or a variable _declared one
    // (S251).
    inline bool
    expr_holds_matrix(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        // a leaf: a matrix a fold made, or declared
        if (!expr_is_application(_term))
        {
            const expr_atom& atom = expr_atom_of(_term);

            return ( ( (atom.kind == expr_atom_kind::number) &&
                       (expr_is_matrix(atom.number)) ) ||
                     ( (atom.kind == expr_atom_kind::variable) &&
                       (expr_domain_of(_declared, atom.text).domain ==
                            expr_domain::matrix) ) );
        }

        // an application: a literal, or of an operand that holds one
        const std::vector<expr_term>& operands = expr_operands_of(_term);
        const expr_op_kind            kind     = expr_op_of(_term).kind;
        bool                          holds    =
            ( (kind == expr_op_kind::vector) ||
              (kind == expr_op_kind::matrix) );

        for (std::size_t i = 0; ( (!holds) && (i < operands.size()) ); ++i)
        {
            holds = expr_holds_matrix(operands[i], _declared);
        }

        return holds;
    }

    // 2.2.2
    // expr_holds_quaternion
    //   function: whether _term holds a quaternion: jm or km, a call of
    // quat, a quaternion a fold made, or a variable _declared one (S277).
    inline bool
    expr_holds_quaternion(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        // a leaf: jm, km, a quaternion a fold made, or declared
        if (!expr_is_application(_term))
        {
            const expr_atom& atom = expr_atom_of(_term);

            return ( ( (atom.kind == expr_atom_kind::constant) &&
                       ( (atom.text == "jm") || (atom.text == "km") ) )  ||
                     ( (atom.kind == expr_atom_kind::number) &&
                       (expr_is_quaternion(atom.number)) )               ||
                     ( (atom.kind == expr_atom_kind::variable) &&
                       (expr_domain_of(_declared, atom.text).domain ==
                            expr_domain::quaternion) ) );
        }

        // an application: a call of quat, or of an operand that holds one
        const std::vector<expr_term>& operands = expr_operands_of(_term);
        const expr_op&                op       = expr_op_of(_term);
        bool                          holds    =
            ( (op.kind == expr_op_kind::call) && (op.function == "quat") );

        for (std::size_t i = 0; ( (!holds) && (i < operands.size()) ); ++i)
        {
            holds = expr_holds_quaternion(operands[i], _declared);
        }

        return holds;
    }

    // 2.2.3
    // expr_size_of
    //   function: how many nodes _term has, as parse/expression's size, which
    // keeps a list at each: the rules ask at every node.
    inline std::size_t
    expr_size_of(
        const expr_term& _term
    )
    {
        std::size_t nodes = 1;

        if (expr_is_application(_term))
        {
            const std::vector<expr_term>& operands = expr_operands_of(_term);

            for (std::size_t i = 0; i < operands.size(); ++i)
            {
                nodes += expr_size_of(operands[i]);
            }
        }

        return nodes;
    }

    // 2.2.4
    // expr_square_matrix
    //   function: whether _term is a square matrix by its shape alone: a
    // literal of as many rows as each of its rows has elements, the vector
    // [x] among them, no element of which holds a matrix, a block; a square
    // matrix a fold made; or a variable _declared a square matrix. Of a term
    // whose shape only a fold tells, as A * B's, or a literal of blocks
    // (S261), it says nothing: false.
    inline bool
    expr_square_matrix(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        // a variable: square where it is declared so
        if (expr_is_variable(_term))
        {
            return expr_domain_of(_declared,
                                  expr_atom_of(_term).text).is_square();
        }

        // a leaf: square where it is a matrix a fold made, of as many rows
        // as columns
        if (!expr_is_application(_term))
        {
            const expr_result<expr_shape> shape =
                expr_shape_of(expr_atom_of(_term).number);

            return ( (shape.is_ok()) &&
                     (shape.value().rows == shape.value().columns) );
        }

        const std::vector<expr_term>& operands = expr_operands_of(_term);
        const expr_op_kind            kind     = expr_op_of(_term).kind;
        const bool                    vector   = (kind ==
                                                      expr_op_kind::vector);
        bool                          square   =
            ( vector ? (operands.size() == 1)
                     : ( (kind == expr_op_kind::matrix) &&
                         (!operands.empty()) ) );

        // each element: no block; each row of a matrix as long as its rows
        // are many
        for (std::size_t i = 0; ( (square) && (i < operands.size()) ); ++i)
        {
            const bool row = ( (kind == expr_op_kind::matrix)      &&
                               (expr_is_application(operands[i]))  &&
                               (expr_op_of(operands[i]).kind ==
                                    expr_op_kind::row) );
            const std::vector<expr_term> elements =
                ( row ? expr_operands_of(operands[i])
                      : std::vector<expr_term>(1,
                                               operands[i]) );

            square = ( (vector) ||
                       ( (row) &&
                         (elements.size() == operands.size()) ) );

            for (std::size_t j = 0; j < elements.size(); ++j)
            {
                square = ( (square) &&
                           (!expr_holds_matrix(elements[j],
                                               _declared)) );
            }
        }

        return square;
    }

    // 2.2.5
    // expr_well_formed
    //   function: whether _term's folds can fail only for want of a binding:
    // each call of a function the standard table has, with a number of
    // arguments it takes; each constant the table's; each operator of a kind
    // steps 14 to 20 filled, applied to its number of operands; and no
    // vector or matrix, which has no value in a type, a variable _declared
    // one among them. The fold in double fails for nothing else, and what it
    // fails for its compiler finds without running it (program.hpp), so that
    // this is whether _term compiles, and holds no matrix.
    inline bool
    expr_well_formed(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        // no matrix a fold made, or declared, which a type takes for a NaN
        return ( (!expr_holds_matrix(_term, _declared)) &&
                 (expr_compile<double>(_term).is_ok()) );
    }

    // 2.2.6
    // expr_is_infinity
    //   function: whether _term is inf or -inf, as it is written.
    inline bool
    expr_is_infinity(
        const expr_term& _term
    )
    {
        const bool minus = ( (expr_is_application(_term)) &&
                             (expr_op_of(_term).kind == expr_op_kind::neg) );
        const expr_term& of = ( (minus) ? expr_operands_of(_term)[0]
                                        : _term );

        return ( (expr_is_constant(of)) &&
                 (expr_atom_of(of).text == "inf") );
    }

    // expr_is_nothing
    //   function: whether _term is 0 as it is written: the number, exact or of
    // a type, or that negated, multiplied or divided.
    inline bool
    expr_is_nothing(
        const expr_term& _term
    )
    {
        // a leaf
        if (!expr_is_application(_term))
        {
            math::complex<long double> z;

            return ( (expr_is_number(_term))                           &&
                     (expr_complex_to(expr_atom_of(_term).number, z))  &&
                     (z.real() == 0.0L)                                &&
                     (z.imag() == 0.0L) );
        }

        const expr_op_kind            kind     = expr_op_of(_term).kind;
        const std::vector<expr_term>& operands = expr_operands_of(_term);

        return ( ( ( (kind == expr_op_kind::neg)  ||
                     (kind == expr_op_kind::mul)  ||
                     (kind == expr_op_kind::div) ) &&
                   (expr_is_nothing(operands[0])) ) ||
                 ( (kind == expr_op_kind::mul)  &&
                   (operands.size() == 2)       &&
                   (expr_is_nothing(operands[1])) ) );
    }

    // expr_closed_none
    //   function: whether _term, which reads no variable and binds none, has no
    // value: its value is an error, as log(0)'s and 0 / 0's are, a NaN, as inf
    // - inf's is, or, where _infinite, an infinity. One past the range of the
    // types, as 10 ^ 10000, has a value; and where the fold fails, as of a
    // caller's function with none for a value, nothing is known.
    inline bool
    expr_closed_none(
        const expr_term& _term,
        bool             _infinite
    )
    {
        // a number of an exact value, or a constant but inf
        if ( (!_infinite) && (!expr_is_application(_term)) )
        {
            return false;
        }

        const expr_result<value>   made  = expr_evaluate(_term,
                                                         expr_bindings(),
                                                         expr_context());
        dj_math_value_error        error = D_MATH_VALUE_ERROR_DOMAIN;
        math::complex<long double> z;

        return ( (made.is_ok()) &&
                 ( (made.value().to(error)) ||
                   ( (expr_complex_to(made.value(), z)) &&
                     ( (std::isnan(z.real())) || (std::isnan(z.imag())) ||
                       ( (_infinite) && ( (std::isinf(z.real())) ||
                                          (std::isinf(z.imag())) ) ) ) ) ) );
    }

    // expr_reach
    //   enum: what a term has for a value: one that its variables, or a call
    // that binds one, decide, open; one of its own, closed; and none.
    enum class expr_reach
    {
        open,
        closed,
        none
    };

    // expr_reach_of
    //   function: what _term, its parts simplified, has for a value, and
    // whether an infinity as its value tells that it has none, to _infinite:
    // one is written in it, or it holds a quotient, a power of 0 or a
    // logarithm. It has none where something in it divides by 0, or where a
    // part that reads no variable has none (expr_closed_none). Each such part
    // is asked once, the largest there is; and neither the infinite bound of a
    // sum, a limit or an integral is one, nor a branch of a piecewise whose
    // conditions read a variable.
    inline expr_reach
    expr_reach_of(
        const expr_term& _term,
        bool&            _infinite
    )
    {
        // a leaf
        if (!expr_is_application(_term))
        {
            math::complex<long double> z;

            _infinite = ( (expr_is_infinity(_term)) ||
                          ( (expr_is_number(_term))                           &&
                            (!expr_atom_of(_term).number.is_exact())          &&
                            (expr_complex_to(expr_atom_of(_term).number, z))  &&
                            ( (!std::isfinite(z.real())) ||
                              (!std::isfinite(z.imag())) ) ) );

            return ( (expr_is_variable(_term)) ? expr_reach::open
                                               : expr_reach::closed );
        }

        const expr_op&                op       = expr_op_of(_term);
        const std::vector<expr_term>& operands = expr_operands_of(_term);
        const bool                    binds    =
            (expr_binding_of(op) != expr_binding::none);
        const bool                    branches =
            ( (op.kind == expr_op_kind::call) &&
              (op.function == "piecewise") );
        std::vector<char>             parts(operands.size(),
                                            0);
        bool                          closed   = !binds;

        // what divides is 0, whatever it divides
        if ( ( (op.kind == expr_op_kind::div) ||
               (op.kind == expr_op_kind::mod) )  &&
             (operands.size() == 2)              &&
             (expr_is_nothing(operands[1])) )
        {
            return expr_reach::none;
        }

        _infinite = false;

        // each operand: 1 where it is closed, and 2 where an infinity is in it;
        // a branch with no value as closed, which the call's own value tells of
        for (std::size_t i = 0; i < operands.size(); ++i)
        {
            const bool branch   = ( (branches) &&
                                    ( (i % 2 == 1) ||
                                      (i + 1 == operands.size()) ) );
            bool       infinite = false;
            expr_reach reach    = expr_reach_of(operands[i],
                                                infinite);

            if ( (reach == expr_reach::none) &&
                 (!branch) )
            {
                return expr_reach::none;
            }

            _infinite = ( (_infinite) || (infinite) );
            closed    = ( (closed) && (reach != expr_reach::open) );
            parts[i]  = static_cast<char>(
                ( ( (reach == expr_reach::closed) && (!branch) ) ? 1 : 0 ) +
                ( (infinite) ? 2 : 0 ));
        }

        // a quotient, 0 to a power, or a call with a pole, which is an infinity
        // where what divides comes to 0, as log's argument may
        _infinite = ( (_infinite)                         ||
                      (op.kind == expr_op_kind::div)      ||
                      ( (op.kind == expr_op_kind::pow) &&
                        (expr_is_nothing(operands[0])) )  ||
                      ( (op.kind == expr_op_kind::call) &&
                        ( (op.function == "log")    ||
                          (op.function == "log2")   ||
                          (op.function == "log10")  ||
                          (op.function == "log1p")  ||
                          (op.function == "atanh") ) ) );

        if (closed)
        {
            return expr_reach::closed;
        }

        // the closed ones of an open one, each by itself
        for (std::size_t i = 0; i < operands.size(); ++i)
        {
            if ( ((parts[i] & 1) != 0)                 &&
                 ( (!binds) || (i == 0) ||
                   (!expr_is_infinity(operands[i])) )  &&
                 (expr_closed_none(operands[i], (parts[i] & 2) != 0)) )
            {
                return expr_reach::none;
            }
        }

        _infinite = false;

        return expr_reach::open;
    }

    // expr_lacks_value
    //   function: whether _term, its parts simplified, has no value whatever
    // its variables are (expr_reach_of): x + 0 / 0, 0 * log(0) and inf / inf.
    inline bool
    expr_lacks_value(
        const expr_term& _term
    )
    {
        bool             infinite = false;
        const expr_reach reach    = expr_reach_of(_term,
                                                  infinite);

        return ( (reach == expr_reach::none) ||
                 ( (reach == expr_reach::closed) &&
                   (expr_closed_none(_term, infinite)) ) );
    }

    // expr_may_drop
    //   function: whether _term may be left out where it does not matter to
    // what it stands in, as beside a factor 0: it is well formed, and does not
    // lack a value (S228, S832).
    inline bool
    expr_may_drop(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        return ( (expr_well_formed(_term, _declared)) &&
                 (!expr_lacks_value(_term)) );
    }

NS_END  // internal


//==============================================================================
// 3.  THE RULES
//==============================================================================
// Each takes a node whose operands are simplified, and gives the node it
// rewrites it to, or the node itself where the rule does not apply.

// 3.1    Constants
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.1.1
    // expr_fold_constants
    //   function: _term, an application, whose operands are each an exact
    // number, true or false, as its value as a value where that value is
    // exact, a number of its own, or a boolean, the constant true or false;
    // otherwise _term, as where its value is inexact or an error, or its
    // fold fails.
    inline expr_term
    expr_fold_constants(
        const expr_term& _term
    )
    {
        const std::vector<expr_term>& operands = expr_operands_of(_term);

        // each operand an exact number, true or false
        for (std::size_t i = 0; i < operands.size(); ++i)
        {
            value number;

            if ( (!expr_exact_number(operands[i], number)) &&
                 (!expr_is_truth(operands[i])) )
            {
                return _term;
            }
        }

        const expr_result<value> folded = expr_evaluate(_term,
                                                        expr_bindings(),
                                                        expr_context());
        bool                     truth  = false;

        // no value
        if (folded.is_err())
        {
            return _term;
        }

        // a boolean: its constant
        if (folded.value().to(truth))
        {
            return expr_constant( truth ? "true"
                                        : "false" );
        }

        return ( (folded.value().is_exact()) ? expr_number(folded.value())
                                             : _term );
    }

NS_END  // internal

// 3.2    Powers
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.2.1
    // expr_raised
    //   function: _base to the exact power _exponent, itself to the first.
    inline expr_term
    expr_raised(
        const expr_term& _base,
        const value&     _exponent
    )
    {
        return ( (expr_is_exactly(_exponent, 1))
                     ? _base
                     : expr_application(expr_op_kind::pow,
                                        _base,
                                        expr_number(_exponent)) );
    }

    // 3.2.2
    // expr_one_root
    //   function: whether _term is a rational number times one square root of
    // one, or over it, as sqrt(2) / 2 and -3 * sqrt(5), neither 0; and the two,
    // to _by and _of.
    inline bool
    expr_one_root(
        const expr_term& _term,
        value&           _by,
        value&           _of
    )
    {
        if (!expr_is_application(_term))
        {
            return false;
        }

        const expr_op&                op = expr_op_of(_term);
        const std::vector<expr_term>& x  = expr_operands_of(_term);
        value                         number;

        if ( (op.kind == expr_op_kind::call)  &&
             (op.function == "sqrt")          &&
             (x.size() == 1) )
        {
            _by = value(1);

            return ( (expr_exact_number(x[0], _of)) &&
                     (_of > value(0)) );
        }

        if (op.kind == expr_op_kind::neg)
        {
            const bool one = expr_one_root(x[0], _by, _of);

            _by = -_by;

            return one;
        }

        if ( (x.size() != 2) ||
             ( (op.kind != expr_op_kind::mul) &&
               (op.kind != expr_op_kind::div) ) )
        {
            return false;
        }

        // the root over a number, or a number over the root
        const bool ahead = expr_exact_number(x[0], number);

        if ( ( (!ahead) && (!expr_exact_number(x[1], number)) )  ||
             (expr_is_exactly(number, 0))                        ||
             (!expr_one_root(x[ (ahead) ? 1 : 0 ], _by, _of)) )
        {
            return false;
        }

        if (op.kind == expr_op_kind::mul)
        {
            _by = _by * number;
        }
        else
        {
            _by = ( (ahead) ? number / (_by * _of) : _by / number );
        }

        return ( (_by.is_exact()) && (_of.is_exact()) );
    }

    // expr_root_power
    //   function: _base, a number of one square root (expr_one_root), to the
    // whole number _whole, not 0: a rational number, or one times that root,
    // where it is exact; otherwise a term made by default.
    inline expr_term
    expr_root_power(
        const expr_term& _base,
        dj_math_imax     _whole
    )
    {
        value by;
        value of;

        if (!expr_one_root(_base, by, of))
        {
            return expr_term();
        }

        // the root's own power, its half rounded down
        const dj_math_imax odd  = ( (_whole % 2 != 0) ? 1 : 0 );
        const value        made = expr_whole_power(by, _whole) *
                                  expr_whole_power(of, (_whole - odd) / 2);

        if (!made.is_exact())
        {
            return expr_term();
        }

        if (odd == 0)
        {
            return expr_number(made);
        }

        const expr_term root  = expr_call(
            "sqrt", std::vector<expr_term>(1, expr_number(of)));
        const value     under = value(1) / made;
        dj_math_imax    parts = 0;

        // sqrt(2) / 4, and (3/4) * sqrt(2)
        return ( ( (under.to(parts)) && (parts > 1) )
                     ? expr_application(expr_op_kind::div, root,
                                        expr_number(under))
                     : expr_application(expr_op_kind::mul, expr_number(made),
                                        root) );
    }

    // 3.2.3
    // expr_power_of_power
    //   function: _term, a power of _base to the whole number _exponent, or to
    // any exact real one, where _base is itself a power, or a root, of a t that
    // holds no matrix or quaternion, as a power of t (S674): (t ^ a) ^ n = t ^
    // (a * n) of a whole n, and of any where t is known positive and a real;
    // sqrt(t) ^ (2 * n) = t ^ n and cbrt(t) ^ (3 * n) = t ^ n; and |t| ^ (2 *
    // n) = t ^ (2 * n) of a t known real. Each root and power is the principal
    // one, whose whole powers these are at every complex t. And (q * sqrt(r)) ^
    // n of numbers q and r. Otherwise _term, as where t is 0, of which (0 ^
    // (-1)) ^ (-1) has no value.
    inline expr_term
    expr_power_of_power(
        const expr_term&         _term,
        const expr_term&         _base,
        const value&             _exponent,
        const expr_declarations& _declared
    )
    {
        dj_math_imax whole    = 0;
        const bool   is_whole = _exponent.to(whole);

        // a power, or a call, of numbers
        if ( (!expr_is_application(_base))          ||
             (expr_operands_of(_base).empty())      ||
             (expr_holds_matrix(_base, _declared))  ||
             (expr_holds_quaternion(_base, _declared)) )
        {
            return _term;
        }

        const expr_op&  op = expr_op_of(_base);
        const expr_term t  = expr_operands_of(_base)[0];
        value           inner(0);

        // a power of 0 that is not 0
        if (expr_is_nothing(t))
        {
            return _term;
        }

        // (t ^ a) ^ n
        if ( (op.kind == expr_op_kind::pow)         &&
             (expr_operands_of(_base).size() == 2)  &&
             (expr_exact_number(expr_operands_of(_base)[1],
                                inner))             &&
             (expr_complex_real_number(inner))      &&
             ( (is_whole) ||
               (expr_known_positive(t, _declared)) ) )
        {
            return expr_raised(t, inner * _exponent);
        }

        // a root's whole power, or a modulus's
        if ( (op.kind == expr_op_kind::call) &&
             (is_whole) )
        {
            const dj_math_imax root = ( (op.function == "sqrt")
                                            ? 2
                                            : ( (op.function == "cbrt") ? 3
                                                                        : 0 ) );

            if ( (root != 0) &&
                 (whole % root == 0) )
            {
                return expr_raised(t, value(whole / root));
            }

            if ( (op.function == "abs")  &&
                 (whole % 2 == 0)        &&
                 (expr_known_real(t, _declared)) )
            {
                return expr_raised(t, _exponent);
            }
        }

        // a number of one square root
        if ( (is_whole) && (whole != 0) )
        {
            const expr_term made = expr_root_power(_base, whole);

            return ( (made.empty()) ? _term : made );
        }

        return _term;
    }

    // expr_power_identities
    //   function: _term, a power, by the identities x ^ 1 = x, where x holds no
    // matrix or is a square one, as A ^ 1 is an error of any other matrix
    // (S248); where x is well formed, and the power does not lack a value
    // (expr_lacks_value), x ^ 0 = 1 and 1 ^ x = 1, and 0 ^ x = 0 of an x known
    // positive; and those of a power's or a root's power (expr_power_of_power);
    // otherwise _term. A variable is a matrix, or a square one, where _declared
    // says so.
    inline expr_term
    expr_power_identities(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        // a power, of two operands
        if ( (!expr_is_application(_term))                  ||
             (expr_op_of(_term).kind != expr_op_kind::pow)  ||
             (expr_operands_of(_term).size() != 2) )
        {
            return _term;
        }

        const expr_term base     = expr_operands_of(_term)[0];
        const expr_term exponent = expr_operands_of(_term)[1];
        value           number;

        // x ^ 1, of no matrix or a square one
        if ( (expr_exact_number(exponent, number))  &&
             (expr_is_exactly(number, 1))           &&
             ( (!expr_holds_matrix(base, _declared)) ||
               (expr_square_matrix(base, _declared)) ) )
        {
            return base;
        }

        // x ^ 0
        if ( (expr_exact_number(exponent, number))  &&
             (expr_is_exactly(number, 0))           &&
             (expr_well_formed(base, _declared))    &&
             (!expr_lacks_value(_term)) )
        {
            return expr_number(value(1));
        }

        // 1 ^ x
        if ( (expr_exact_number(base, number))        &&
             (expr_is_exactly(number, 1))             &&
             (expr_well_formed(exponent, _declared))  &&
             (!expr_lacks_value(_term)) )
        {
            return expr_number(value(1));
        }

        // 0 ^ x, of an x known above 0
        if ( (expr_exact_number(base, number))           &&
             (expr_is_exactly(number, 0))                &&
             (expr_known_positive(exponent, _declared))  &&
             (expr_well_formed(exponent, _declared))     &&
             (!expr_lacks_value(_term)) )
        {
            return base;
        }

        // a power of a power, or of a root
        return ( ( (expr_exact_number(exponent, number)) &&
                   (expr_complex_real_number(number)) )
                     ? expr_power_of_power(_term, base, number, _declared)
                     : _term );
    }

NS_END  // internal

// 3.3    Sums and products
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.3.1
    // expr_factor, expr_monomial
    //   structs: a factor of a product, and whether it divides the product;
    // and a term of a sum, or a product, as its coefficient, an exact
    // number, times its other factors, in their order; with how it was
    // written, the product of the exact numbers that divide it, how many
    // such numbers it has but 1, and how many quotients.
    struct expr_factor
    {
        expr_term term;
        bool      divides;

        expr_factor(
            const expr_term& _term,
            bool             _divides
        )
            : term(_term),
              divides(_divides)
        {}
    };

    struct expr_monomial
    {
        value                    coefficient;
        std::vector<expr_factor> factors;
        value                    beneath;
        std::size_t              numbers;
        std::size_t              quotients;

        // _coefficient times no factor.
        explicit expr_monomial(
            const value& _coefficient
        )
            : coefficient(_coefficient),
              factors(),
              beneath(1),
              numbers(0),
              quotients(0)
        {}
    };

    // 3.3.2
    // expr_factors_of
    //   function: the factors of _term, as a factor of a product, dividing
    // it where _divides, added to _monomial: through * and / and the unary -
    // and +, each exact number that commutes with the product's factors
    // multiplying the coefficient, or dividing it where it is not 0, each -
    // negating it, and each other term a factor. An exact quaternion never
    // commutes, nor an exact complex number in a product that holds a
    // quaternion, _quaternion (S277): each is a factor, in its place. False
    // where the coefficient is no longer exact, as where it passes the
    // family's integers.

    // expr_commutes
    //   function: whether the exact number _number commutes with every
    // factor of a product, which holds a quaternion where _quaternion: a
    // real number always, a complex one where no quaternion stands beside
    // it, a quaternion never.
    inline bool
    expr_commutes(
        const value& _number,
        bool         _quaternion
    )
    {
        return ( (!expr_is_quaternion(_number)) &&
                 ( (!_quaternion) ||
                   (!expr_is_complex(_number)) ) );
    }

    inline bool
    expr_factors_of(
        const expr_term& _term,
        bool             _divides,
        bool             _quaternion,
        expr_monomial&   _monomial
    )
    {
        value number;

        // an exact number that commutes: into the coefficient, but 0
        // dividing
        if ( (expr_exact_number(_term, number)) &&
             (expr_commutes(number, _quaternion)) )
        {
            _monomial.numbers += ( (expr_is_exactly(number, 1)) ? 0u
                                                                : 1u );

            if (!_divides)
            {
                _monomial.coefficient = _monomial.coefficient * number;
            }
            else if (!expr_is_exactly(number, 0))
            {
                _monomial.coefficient = _monomial.coefficient / number;
                _monomial.beneath     = _monomial.beneath * number;
            }
            else
            {
                _monomial.factors.push_back(expr_factor(_term,
                                                        true));
            }

            return _monomial.coefficient.is_exact();
        }

        // an operator of the chain, of its operands
        if (expr_is_application(_term))
        {
            const expr_op_kind            kind     = expr_op_of(_term).kind;
            const std::vector<expr_term>& operands = expr_operands_of(_term);

            if ( ( (kind == expr_op_kind::mul) ||
                   (kind == expr_op_kind::div) ) &&
                 (operands.size() == 2) )
            {
                // one over 0 that divides itself: whole, as it has no value
                if ( (_divides) && (kind == expr_op_kind::div) &&
                     (expr_is_nothing(operands[1])) )
                {
                    _monomial.factors.push_back(expr_factor(_term,
                                                            true));

                    return true;
                }

                _monomial.quotients += ( (kind == expr_op_kind::div) ? 1u
                                                                     : 0u );

                return ( (expr_factors_of(operands[0],
                                          _divides,
                                          _quaternion,
                                          _monomial)) &&
                         (expr_factors_of(operands[1],
                                          ( (kind == expr_op_kind::div)
                                                ? !_divides
                                                : _divides ),
                                          _quaternion,
                                          _monomial)) );
            }

            if ( ( (kind == expr_op_kind::neg) ||
                   (kind == expr_op_kind::pos) ) &&
                 (operands.size() == 1) )
            {
                if (kind == expr_op_kind::neg)
                {
                    _monomial.coefficient = -_monomial.coefficient;
                }

                return expr_factors_of(operands[0],
                                       _divides,
                                       _quaternion,
                                       _monomial);
            }
        }

        _monomial.factors.push_back(expr_factor(_term,
                                                _divides));

        return true;
    }

    // 3.3.3
    // expr_summands_of
    //   function: the terms of _term, as a term of a sum, negated where
    // _negative, added to _summands, each a monomial: through + and - and
    // the unary - and +. False where a coefficient is no longer exact.
    inline bool
    expr_summands_of(
        const expr_term&            _term,
        bool                        _negative,
        const expr_declarations&    _declared,
        std::vector<expr_monomial>& _summands
    )
    {
        // an operator of the chain, of its operands
        if (expr_is_application(_term))
        {
            const expr_op_kind            kind     = expr_op_of(_term).kind;
            const std::vector<expr_term>& operands = expr_operands_of(_term);

            if ( ( (kind == expr_op_kind::add) ||
                   (kind == expr_op_kind::sub) ) &&
                 (operands.size() == 2) )
            {
                return ( (expr_summands_of(operands[0],
                                           _negative,
                                           _declared,
                                           _summands)) &&
                         (expr_summands_of(operands[1],
                                           ( (kind == expr_op_kind::sub)
                                                 ? !_negative
                                                 : _negative ),
                                           _declared,
                                           _summands)) );
            }

            if ( ( (kind == expr_op_kind::neg) ||
                   (kind == expr_op_kind::pos) ) &&
                 (operands.size() == 1) )
            {
                return expr_summands_of(operands[0],
                                        ( (kind == expr_op_kind::neg)
                                              ? !_negative
                                              : _negative ),
                                        _declared,
                                        _summands);
            }
        }

        expr_monomial summand(value( _negative ? -1
                                               : 1 ));

        // a term: its coefficient and its factors
        if (!expr_factors_of(_term,
                             false,
                             expr_holds_quaternion(_term,
                                                   _declared),
                             summand))
        {
            return false;
        }

        _summands.push_back(summand);

        return true;
    }

    // 3.3.4
    // expr_same_factors
    //   function: whether _a and _b are the same factors: as many, each the
    // same as one of the other's, however its exact numbers were written
    // (expr_same_term), and dividing as it does; those that keep their places
    // (expr_keeps_places) in the same order, as matrices and quaternions do
    // not commute, and the others in any order (S251, S277).
    inline bool
    expr_same_factor(
        const expr_factor& _a,
        const expr_factor& _b
    )
    {
        return ( (_a.divides == _b.divides) &&
                 (expr_same_term(_a.term,
                                 _b.term)) );
    }

    // expr_keeps_places
    //   function: for each of _factors whether it keeps its place among
    // them: one that holds a matrix (S251) or a quaternion, a variable
    // _declared one among them; and, among factors one of which holds a
    // quaternion, every one not known real (domain.hpp), as im jm is km and
    // jm im -km, and a variable not declared is a complex number (S274,
    // S277); the others commute with every factor.
    inline std::vector<bool>
    expr_keeps_places(
        const std::vector<expr_factor>& _factors,
        const expr_declarations&        _declared
    )
    {
        std::vector<bool> keeps(_factors.size(),
                                false);
        bool              quaternion = false;

        // a matrix or a quaternion keeps its place
        for (std::size_t i = 0; i < _factors.size(); ++i)
        {
            const bool held = expr_holds_quaternion(_factors[i].term,
                                                    _declared);

            quaternion = ( (quaternion) || (held) );
            keeps[i]   = ( (held) ||
                           (expr_holds_matrix(_factors[i].term,
                                              _declared)) );
        }

        // beside a quaternion, any factor not known real keeps its place
        // too
        for (std::size_t i = 0; ( (quaternion) && (i < _factors.size()) );
             ++i)
        {
            keeps[i] = ( (keeps[i]) ||
                         (!expr_known_real(_factors[i].term,
                                           _declared)) );
        }

        return keeps;
    }

    inline bool
    expr_same_factors(
        const std::vector<expr_factor>& _a,
        const std::vector<expr_factor>& _b,
        const expr_declarations&        _declared
    )
    {
        // as many
        if (_a.size() != _b.size())
        {
            return false;
        }

        const std::vector<bool> matrix_a = expr_keeps_places(_a,
                                                             _declared);
        const std::vector<bool> matrix_b = expr_keeps_places(_b,
                                                             _declared);
        std::vector<bool>       taken(_b.size(),
                                      false);
        std::size_t             j = 0;

        // the factors that keep their places: the same, in the same order
        for (std::size_t i = 0; i < _a.size(); ++i)
        {
            if (!matrix_a[i])
            {
                continue;
            }

            while ( (j < _b.size()) &&
                    (!matrix_b[j]) )
            {
                ++j;
            }

            if ( (j == _b.size()) ||
                 (!expr_same_factor(_a[i],
                                    _b[j])) )
            {
                return false;
            }

            taken[j] = true;
            ++j;
        }

        // each other factor of _a's matched by one of _b's not taken yet,
        // which holds no matrix: of as many factors, _b then has no more of
        // those that do
        for (std::size_t i = 0; i < _a.size(); ++i)
        {
            bool matched = matrix_a[i];

            for (std::size_t k = 0; ( (k < _b.size()) && (!matched) ); ++k)
            {
                if ( (!taken[k])     &&
                     (!matrix_b[k])  &&
                     (expr_same_factor(_a[i],
                                       _b[k])) )
                {
                    taken[k] = true;
                    matched  = true;
                }
            }

            if (!matched)
            {
                return false;
            }
        }

        return true;
    }

    // expr_factors_kept
    //   function: those of _factors that may not drop beside a factor 0, by
    // _declared, one that divides as what it divides: 1 over it
    // (expr_may_drop).
    inline std::vector<expr_factor>
    expr_factors_kept(
        const std::vector<expr_factor>& _factors,
        const expr_declarations&        _declared
    )
    {
        std::vector<expr_factor> kept;

        for (std::size_t i = 0; i < _factors.size(); ++i)
        {
            if (!expr_may_drop(
                    (_factors[i].divides)
                        ? expr_application(expr_op_kind::div,
                                           expr_number(value(1)),
                                           _factors[i].term)
                        : _factors[i].term,
                    _declared))
            {
                kept.push_back(_factors[i]);
            }
        }

        return kept;
    }

    // 3.3.5
    // expr_one_quotient
    //   function: whether _product, a factor of which divides it, is written
    // as one quotient, x / (a * b) and not x / a / b: where it was so, or
    // where a number divided it, which then stands beneath as well, x / (4 *
    // a) and not (1/4) * x / a; and none of its factors keeps its place
    // (expr_keeps_places).
    inline bool
    expr_one_quotient(
        const expr_monomial&     _product,
        const expr_declarations& _declared
    )
    {
        dj_rational q       = { 0, 1 };
        bool        divides = false;

        if ( (!_product.coefficient.to(q)) ||
             ( (_product.quotients > 1) &&
               (expr_is_exactly(_product.beneath, 1)) ) )
        {
            return false;
        }

        for (std::size_t i = 0; i < _product.factors.size(); ++i)
        {
            divides = ( (divides) || (_product.factors[i].divides) );
        }

        if (!divides)
        {
            return false;
        }

        const std::vector<bool> keeps = expr_keeps_places(_product.factors,
                                                          _declared);

        for (std::size_t i = 0; i < keeps.size(); ++i)
        {
            if (keeps[i])
            {
                return false;
            }
        }

        return true;
    }

    // expr_quotient_term
    //   function: _coefficient, a rational number, times _factors, one of
    // which divides it, as one quotient: the number first above, where it is
    // not 1, or with _beneath its numerator there and its denominator first
    // beneath; then each factor on its side, in its order, the first above
    // with a minus for a -1.
    inline expr_term
    expr_quotient_term(
        const value&                    _coefficient,
        const std::vector<expr_factor>& _factors,
        bool                            _beneath
    )
    {
        dj_rational q = { 0, 1 };
        expr_term   sides[2];

        static_cast<void>(_coefficient.to(q));

        const value above = ( (_beneath) ? value(q.num)
                                         : _coefficient );
        const bool  minus = expr_is_exactly(above, -1);

        if ( (!minus) &&
             (!expr_is_exactly(above, 1)) )
        {
            sides[0] = expr_number(above);
        }

        if ( (_beneath) &&
             (q.den != 1) )
        {
            sides[1] = expr_number(value(q.den));
        }

        for (std::size_t i = 0; i < _factors.size(); ++i)
        {
            expr_term& side = sides[ (_factors[i].divides) ? 1 : 0 ];

            if (!side.empty())
            {
                side = expr_application(expr_op_kind::mul,
                                        side,
                                        _factors[i].term);
            }
            else
            {
                side = ( ( (minus) && (!_factors[i].divides) )
                             ? expr_application(expr_op_kind::neg,
                                                _factors[i].term)
                             : _factors[i].term );
            }
        }

        if (sides[0].empty())
        {
            sides[0] = expr_number(above);
        }

        return expr_application(expr_op_kind::div,
                                sides[0],
                                sides[1]);
    }

    // expr_monomial_term
    //   function: _coefficient times _factors, as a term: the coefficient
    // first where it is neither 1 nor -1, then each factor in its order,
    // multiplying or dividing; a minus before them where it is -1, and 1
    // over the first where it divides; with no factor, the coefficient.
    inline expr_term
    expr_monomial_term(
        const value&                    _coefficient,
        const std::vector<expr_factor>& _factors
    )
    {
        const bool one       = expr_is_exactly(_coefficient, 1);
        const bool minus_one = expr_is_exactly(_coefficient, -1);
        expr_term  product;
        bool       begun     = false;

        // no factor: the coefficient
        if (_factors.empty())
        {
            return expr_number(_coefficient);
        }

        // the coefficient, where it is written
        if ( (!one) &&
             (!minus_one) )
        {
            product = expr_number(_coefficient);
            begun   = true;
        }

        // each factor, in its order
        for (std::size_t i = 0; i < _factors.size(); ++i)
        {
            const expr_op_kind kind = ( (_factors[i].divides)
                                            ? expr_op_kind::div
                                            : expr_op_kind::mul );

            if (begun)
            {
                product = expr_application(kind,
                                           product,
                                           _factors[i].term);
            }
            else
            {
                product = ( (_factors[i].divides)
                                ? expr_application(kind,
                                                   expr_number(value(1)),
                                                   _factors[i].term)
                                : _factors[i].term );
                begun   = true;
            }
        }

        return ( (minus_one) ? expr_application(expr_op_kind::neg,
                                                product)
                             : product );
    }

    // expr_product_term
    //   function: _coefficient times the factors of _product as a term, as one
    // quotient where that is so written (expr_one_quotient).
    inline expr_term
    expr_product_term(
        const value&             _coefficient,
        const expr_monomial&     _product,
        const expr_declarations& _declared
    )
    {
        return ( (expr_one_quotient(_product,
                                    _declared))
                     ? expr_quotient_term(
                           _coefficient,
                           _product.factors,
                           !expr_is_exactly(_product.beneath, 1))
                     : expr_monomial_term(_coefficient,
                                          _product.factors) );
    }

    // 3.3.6
    // expr_collect_sum
    //   function: _term, the root of a chain of + and -, with its terms
    // collected: grouped by their factors, in the order each group's first
    // stands, each group's coefficients summed; a group of coefficient 0
    // dropped, where its factors may drop; and each group after the first
    // subtracted where its coefficient is negative. In a sum that
    // holds a matrix, the groups of coefficient 0 it drops are written as
    // one 0, where the first stood, since a matrix plus a number is an error
    // (S246): x - x + A is 0 + A, and A + 0 stays. The collected sum
    // where it is smaller than _term, or as small with fewer terms; _term
    // otherwise, or where a coefficient is no longer exact. Its variables'
    // domains are _declared's.
    inline expr_term
    expr_collect_sum(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        std::vector<expr_monomial> summands;
        std::vector<expr_monomial> groups;

        // the terms, each coefficient exact
        if (!expr_summands_of(_term,
                              false,
                              _declared,
                              summands))
        {
            return _term;
        }

        // grouped by their factors
        for (std::size_t i = 0; i < summands.size(); ++i)
        {
            bool joined = false;

            for (std::size_t j = 0; ( (j < groups.size()) && (!joined) ); ++j)
            {
                if (expr_same_factors(groups[j].factors,
                                      summands[i].factors,
                                      _declared))
                {
                    groups[j].coefficient = ( groups[j].coefficient +
                                              summands[i].coefficient );
                    groups[j].beneath     = ( groups[j].beneath *
                                              summands[i].beneath );
                    joined                = true;
                }
            }

            if (!joined)
            {
                groups.push_back(summands[i]);
            }
        }

        const value zero(0);
        expr_term   sum;
        bool        begun    = false;
        bool        matrices = false;
        bool        zeroed   = false;

        // whether a group holds a matrix
        for (std::size_t i = 0; i < groups.size(); ++i)
        {
            for (std::size_t j = 0; j < groups[i].factors.size(); ++j)
            {
                matrices = ( (matrices) ||
                             (expr_holds_matrix(groups[i].factors[j].term,
                                                _declared)) );
            }
        }

        // the sum of the groups, in their order
        for (std::size_t i = 0; i < groups.size(); ++i)
        {
            const expr_monomial& group = groups[i];
            expr_term            term;

            // a coefficient summed past exact
            if (!group.coefficient.is_exact())
            {
                return _term;
            }

            // a group of coefficient 0: dropped, or beside a matrix the first
            // such written as 0
            if ( (expr_is_exactly(group.coefficient, 0)) &&
                 (expr_factors_kept(group.factors,
                                    _declared).empty()) )
            {
                if ( (!matrices) ||
                     (zeroed) )
                {
                    continue;
                }

                term   = expr_number(zero);
                zeroed = true;
            }
            else if ( (begun) &&
                      (group.coefficient < zero) )
            {
                term = expr_product_term(-group.coefficient,
                                         group,
                                         _declared);
            }
            else
            {
                term = expr_product_term(group.coefficient,
                                         group,
                                         _declared);
            }

            if (!begun)
            {
                sum   = term;
                begun = true;
            }
            else if (group.coefficient < zero)
            {
                sum = expr_application(expr_op_kind::sub,
                                       sum,
                                       term);
            }
            else
            {
                sum = expr_application(expr_op_kind::add,
                                       sum,
                                       term);
            }
        }

        // every group dropped
        if (!begun)
        {
            sum = expr_number(zero);
        }

        const std::size_t before = expr_size_of(_term);
        const std::size_t after  = expr_size_of(sum);

        return ( ( (after < before) ||
                   ( (after == before) &&
                     (groups.size() < summands.size()) ) ) ? sum
                                                           : _term );
    }

    // 3.3.7
    // expr_power_read
    //   function: a factor's base and its exponent, an exact real number: 1
    // where it is no power of one; negative where it divides.
    inline void
    expr_power_read(
        const expr_factor& _factor,
        expr_term&         _base,
        value&             _exponent
    )
    {
        value number(1);

        _base = _factor.term;

        if ( (expr_is_application(_factor.term))                   &&
             (expr_op_of(_factor.term).kind == expr_op_kind::pow)  &&
             (expr_operands_of(_factor.term).size() == 2) )
        {
            const std::vector<expr_term>& operands =
                expr_operands_of(_factor.term);

            if ( (expr_exact_number(operands[1], number)) &&
                 (expr_complex_real_number(number)) )
            {
                _base = operands[0];
            }
            else
            {
                number = value(1);
            }
        }

        _exponent = ( (_factor.divides) ? -number : number );

        return;
    }

    // expr_gather_powers
    //   function: _factors with those of one base gathered into one power,
    // where the first stood, their exponents summed, one that divides counted
    // negative (S674): x * x is x ^ 2, x ^ 3 / x is x ^ 2 and x / x ^ 2 is 1 /
    // x; and those whose exponents sum to 0 dropped, where the base may drop
    // (expr_may_drop). A factor's exponent is an exact real number, 1 where it
    // is no power of one; and a factor that keeps its place (expr_keeps_places)
    // is left there. x ^ a * x ^ b is x ^ (a + b) of principal powers at every
    // complex x but 0, whose own are left as they are.
    inline std::vector<expr_factor>
    expr_gather_powers(
        const std::vector<expr_factor>& _factors,
        const expr_declarations&        _declared
    )
    {
        const std::vector<bool>  keeps = expr_keeps_places(_factors,
                                                           _declared);
        std::vector<bool>        taken(_factors.size(),
                                       false);
        std::vector<expr_factor> gathered;

        for (std::size_t i = 0; i < _factors.size(); ++i)
        {
            expr_term                base;
            value                    exponent(1);
            std::vector<std::size_t> alike;

            if (taken[i])
            {
                continue;
            }

            expr_power_read(_factors[i], base, exponent);

            const bool zero = expr_is_nothing(base);

            // the later ones of its base, which commute with what stands
            // between
            for (std::size_t j = i + 1; ( (!keeps[i]) && (!zero) &&
                                          (j < _factors.size()) ); ++j)
            {
                expr_term other;
                value     more(0);

                expr_power_read(_factors[j], other, more);

                if ( (!keeps[j])  &&
                     (!taken[j])  &&
                     (expr_same_term(base, other)) )
                {
                    exponent = exponent + more;
                    alike.push_back(j);
                }
            }

            const bool gone = expr_is_exactly(exponent, 0);

            // none, or no exact sum, or a base that must stay: as it is
            if ( (alike.empty())         ||
                 (!exponent.is_exact())  ||
                 ( (gone) &&
                   (!expr_may_drop(base, _declared)) ) )
            {
                gathered.push_back(_factors[i]);

                continue;
            }

            for (std::size_t j = 0; j < alike.size(); ++j)
            {
                taken[alike[j]] = true;
            }

            if (!gone)
            {
                const bool  divides = (exponent < value(0));
                const value size    = ( (divides) ? -exponent : exponent );

                gathered.push_back(expr_factor(
                    (expr_is_exactly(size, 1))
                        ? base
                        : expr_application(expr_op_kind::pow,
                                           base,
                                           expr_number(size)),
                    divides));
            }
        }

        return gathered;
    }

    // 3.3.8
    // expr_collect_product
    //   function: _term, the root of a chain of * and /, with the exact numbers
    // among its factors multiplied into one coefficient, written first, or its
    // denominator beneath where a number was (expr_one_quotient), its like
    // factors gathered (expr_gather_powers), and of a coefficient of 0 what may
    // drop dropped (expr_may_drop), so that it is 0, or 0 beside what has no
    // value. The collected product where it is smaller than _term, or as small
    // with fewer factors, or one quotient of a number less than _term has or
    // for more than one; _term otherwise, or where the coefficient is no longer
    // exact. Its variables' domains are _declared's.
    inline expr_term
    expr_collect_product(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        expr_monomial product(value(1));
        expr_term     collected;

        // the factors, the coefficient exact
        if (!expr_factors_of(_term,
                             false,
                             expr_holds_quaternion(_term,
                                                   _declared),
                             product))
        {
            return _term;
        }

        const std::size_t many     = product.factors.size();
        bool              quotient = false;

        // 0, and what may not drop
        if (expr_is_exactly(product.coefficient, 0))
        {
            product.factors = expr_factors_kept(product.factors,
                                                _declared);
            collected       = expr_monomial_term(value(0),
                                                 product.factors);
        }
        else
        {
            product.factors = expr_gather_powers(product.factors,
                                                 _declared);
            quotient        = ( (!expr_is_exactly(product.beneath, 1)) &&
                                (expr_one_quotient(product,
                                                   _declared)) );
            collected       = expr_product_term(product.coefficient,
                                                product,
                                                _declared);
        }

        // the numbers it needs as one quotient, and whether it is one so
        dj_rational q = { 0, 1 };

        static_cast<void>(product.coefficient.to(q));

        const std::size_t needed = ( ( (q.num == 1) || (q.num == -1) )
                                         ? 0u : 1u ) +
                                   ( (q.den == 1) ? 0u : 1u );
        const bool        fewer  = ( (quotient) &&
                                     ( (product.quotients > 1)     ||
                                       (product.numbers > needed)  ||
                                       (!expr_is_exactly(product.beneath,
                                                         q.den)) ) );

        const std::size_t before = expr_size_of(_term);
        const std::size_t after  = expr_size_of(collected);

        return ( ( (after < before) ||
                   ( (after == before) &&
                     ( (product.factors.size() < many) || (fewer) ) ) )
                     ? collected
                     : _term );
    }

NS_END  // internal

// 3.4    Declared domains
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.4.1
    // expr_exact_angle
    //   struct: the cosine or the tangent of num pi / den, an angle from 0 to a
    // right one, by whole numbers and square roots: (a sqrt(b) + c sqrt(d)) /
    // e, or where it is nested sqrt(b + c sqrt(d)) / e; and the least value of
    // D_CFG_MATH_EXPR_ANGLES that writes it out.
    struct expr_exact_angle
    {
        bool tangent;
        int  num;
        int  den;
        int  angles;
        bool nested;
        int  a;
        int  b;
        int  c;
        int  d;
        int  e;
    };

    // expr_exact_part
    //   function: _times sqrt(_of), a number where _of is 1.
    inline expr_term
    expr_exact_part(
        int _times,
        int _of
    )
    {
        const expr_term times = expr_number(value(_times));

        return ( (_of == 1)
                     ? times
                     : expr_application(
                           expr_op_kind::mul,
                           times,
                           expr_call("sqrt",
                                     std::vector<expr_term>(
                                         1, expr_number(value(_of))))) );
    }

    // expr_exact_angle_term
    //   function: _angle's cosine or tangent, a term.
    inline expr_term
    expr_exact_angle_term(
        const expr_exact_angle& _angle
    )
    {
        const int  one    = ( (_angle.nested) ? _angle.b : _angle.a );
        const int  of_one = ( (_angle.nested) ? 1 : _angle.b );
        const bool turned = ( (one < 0) && (_angle.c > 0) );
        const bool off    = ( (turned) || (_angle.c < 0) );
        expr_term  above  = expr_application(
            ( (off) ? expr_op_kind::sub : expr_op_kind::add ),
            ( (turned) ? expr_exact_part(_angle.c, _angle.d)
                       : expr_exact_part(one, of_one) ),
            ( (turned) ? expr_exact_part(-one, of_one)
                       : expr_exact_part(( (off) ? -_angle.c : _angle.c ),
                                         _angle.d) ));

        if (_angle.nested)
        {
            above = expr_call("sqrt", std::vector<expr_term>(1, above));
        }

        return expr_application(expr_op_kind::div, above,
                                expr_number(value(_angle.e)));
    }

    // 3.4.2
    // expr_exact_cosine
    //   function: whether the cosine of _num pi / _den, _den above 0 and 240 at
    // most, or its tangent, is written by square roots as far as
    // D_CFG_MATH_EXPR_ANGLES says; and it, to _out. Beyond the table, of all of
    // them: a cosine by the angle twice its own, or of fifteenths and
    // thirtieths by thirds, sixths and fifths; and a tangent by the sine and
    // the cosine of twice it. False of a pole.
    inline bool
    expr_exact_cosine(
        dj_math_imax _num,
        dj_math_imax _den,
        bool         _tangent,
        expr_term&   _out
    )
    {
        // each angle's, a cosine's first; the last column but its own numbers
        static const expr_exact_angle table[] =
            { { false, 0, 1,  1, false,  1, 1,  0, 1, 1 },
              { false, 1, 2,  1, false,  0, 1,  0, 1, 1 },
              { false, 1, 3,  1, false,  1, 1,  0, 1, 2 },
              { false, 1, 4,  2, false,  0, 1,  1, 2, 2 },
              { false, 1, 6,  2, false,  0, 1,  1, 3, 2 },
              { false, 1, 5,  3, false,  1, 1,  1, 5, 4 },
              { false, 2, 5,  3, false, -1, 1,  1, 5, 4 },
              { false, 1, 12, 3, false,  1, 2,  1, 6, 4 },
              { false, 5, 12, 3, false, -1, 2,  1, 6, 4 },
              { false, 1, 8,  3, true,   1, 2,  1, 2, 2 },
              { false, 3, 8,  3, true,   1, 2, -1, 2, 2 },
              { false, 1, 10, 3, true,   1, 10, 2, 5, 4 },
              { false, 3, 10, 3, true,   1, 10, -2, 5, 4 },
              { true,  0, 1,  1, false,  0, 1,  0, 1, 1 },
              { true,  1, 4,  1, false,  1, 1,  0, 1, 1 },
              { true,  1, 6,  2, false,  0, 1,  1, 3, 3 },
              { true,  1, 3,  2, false,  0, 1,  1, 3, 1 },
              { true,  1, 12, 3, false,  2, 1, -1, 3, 1 },
              { true,  5, 12, 3, false,  2, 1,  1, 3, 1 },
              { true,  1, 8,  3, false, -1, 1,  1, 2, 1 },
              { true,  3, 8,  3, false,  1, 1,  1, 2, 1 },
              { true,  1, 5,  3, true,   1, 5, -2, 5, 1 },
              { true,  2, 5,  3, true,   1, 5,  2, 5, 1 },
              { true,  1, 10, 3, true,   1, 25, -10, 5, 5 },
              { true,  3, 10, 3, true,   1, 25, 10, 5, 5 } };
        const expr_op_kind mul  = expr_op_kind::mul;
        const expr_op_kind div  = expr_op_kind::div;
        const expr_op_kind add  = expr_op_kind::add;
        const dj_math_imax turn = ( (_tangent) ? _den : (2 * _den) );
        dj_math_imax       num  = _num % turn;
        dj_math_imax       den  = _den;
        bool               down = false;

        // into the half turn from 0, and from there into its first half
        num = ( (num < 0) ? (num + turn) : num );

        if ( (!_tangent) && (num > den) )
        {
            num = turn - num;
        }

        if ((2 * num) > den)
        {
            num  = den - num;
            down = true;
        }

        for (dj_math_imax by = 2; by <= num; ++by)
        {
            while ( (num % by == 0) && (den % by == 0) )
            {
                num /= by;
                den /= by;
            }
        }

        den = ( (num == 0) ? 1 : den );

        // a pole
        if ( (_tangent) && (2 * num == den) )
        {
            return false;
        }

        for (std::size_t i = 0; i < sizeof(table) / sizeof(table[0]); ++i)
        {
            if ( (table[i].tangent == _tangent)  &&
                 (table[i].num == num)           &&
                 (table[i].den == den) )
            {
                if (table[i].angles > D_CFG_MATH_EXPR_ANGLES)
                {
                    return false;
                }

                _out = expr_exact_angle_term(table[i]);
                _out = ( (down) ? expr_application(expr_op_kind::neg, _out)
                                : _out );

                return true;
            }
        }

        // the others: of a power of 2 times 1, 3, 5 or 15
        dj_math_imax odd = den;

        while (odd % 2 == 0)
        {
            odd /= 2;
        }

        if ( (D_CFG_MATH_EXPR_ANGLES < D_CFG_MATH_EXPR_ANGLES_ALL)  ||
             ( (odd != 1) && (odd != 3) && (odd != 5) && (odd != 15) ) )
        {
            return false;
        }

        const expr_term one = expr_number(value(1));
        const expr_term two = expr_number(value(2));
        expr_term       c;
        expr_term       s;

        // sin(2 t) / (1 + cos(2 t))
        if (_tangent)
        {
            if ( (!expr_exact_cosine(2 * num, den, false, c)) ||
                 (!expr_exact_cosine(den - (4 * num), 2 * den, false, s)) )
            {
                return false;
            }

            _out = expr_application(div, s, expr_application(add, one, c));
        }
        // sqrt(2 + 2 cos(2 t)) / 2
        else if ( (den % 2 == 0) && (den != 30) )
        {
            if (!expr_exact_cosine(2 * num, den, false, c))
            {
                return false;
            }

            c    = expr_application(add, two, expr_application(mul, two, c));
            _out = expr_application(
                div, expr_call("sqrt", std::vector<expr_term>(1, c)), two);
        }
        // cos(u + v) of a third or a sixth, and of fifths
        else
        {
            const dj_math_imax other = den / 5;
            dj_math_imax       u     = 0;
            expr_term          cu;
            expr_term          su;

            while ( ((num - (5 * u)) % other) != 0 )
            {
                ++u;
            }

            const dj_math_imax v = (num - (5 * u)) / other;

            if ( (!expr_exact_cosine(u, other, false, cu))  ||
                 (!expr_exact_cosine(other - (2 * u), 2 * other, false,
                                     su))                   ||
                 (!expr_exact_cosine(v, 5, false, c))       ||
                 (!expr_exact_cosine(5 - (2 * v), 10, false, s)) )
            {
                return false;
            }

            _out = expr_application(expr_op_kind::sub,
                                    expr_application(mul, cu, c),
                                    expr_application(mul, su, s));
        }

        _out = ( (down) ? expr_application(expr_op_kind::neg, _out) : _out );

        return true;
    }

    // 3.4.3
    // expr_turn_identities
    //   function: _term, sin, cos or tan of q pi n, q a rational number and n
    // the rest of the product, known an integer, or nothing: of a whole q, 0,
    // (-1) ^ n or 1, and 0; and of no n its value, where that is a rational
    // number, as sin(pi / 6) = 1/2 is, or by square roots as far as
    // D_CFG_MATH_EXPR_ANGLES says. Otherwise _term.
    inline expr_term
    expr_turn_identities(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        const std::string name = expr_op_of(_term).function;
        expr_monomial     turn(value(1));
        dj_rational       q    = { 0, 1 };
        expr_term         n;
        bool              pi   = false;

        if ( ( (name != "sin") && (name != "cos") && (name != "tan") )  ||
             (!expr_factors_of(expr_operands_of(_term)[0], false, false,
                               turn))                                   ||
             (!turn.coefficient.to(q)) )
        {
            return _term;
        }

        // pi once, and integers
        for (std::size_t i = 0; i < turn.factors.size(); ++i)
        {
            const expr_term& factor = turn.factors[i].term;

            if ( (!pi) && (!turn.factors[i].divides)  &&
                 (expr_is_constant(factor))           &&
                 (expr_atom_of(factor).text == "pi") )
            {
                pi = true;
            }
            else if ( (turn.factors[i].divides)                 ||
                      (!expr_known_integer(factor, _declared))  ||
                      (!expr_may_drop(factor, _declared)) )
            {
                return _term;
            }
            else
            {
                n = ( (n.empty()) ? factor
                                  : expr_application(expr_op_kind::mul, n,
                                                     factor) );
            }
        }

        if ( (!pi) || (q.den > 240) || ( (q.den != 1) && (!n.empty()) ) )
        {
            return _term;
        }

        // of n whole turns, or halves
        if (!n.empty())
        {
            return ( (name != "cos")
                         ? expr_number(value(0))
                         : ( (q.num % 2 == 0)
                                 ? expr_number(value(1))
                                 : expr_application(expr_op_kind::pow,
                                                    expr_number(value(-1)),
                                                    n) ) );
        }

        // a sine's is the cosine of what is left of a right angle
        const dj_math_imax num  = q.num % (2 * q.den);
        const bool         sine = (name == "sin");
        expr_term          made;

        return ( (expr_exact_cosine( ( (sine) ? (q.den - (2 * num)) : num ),
                                     ( (sine) ? (2 * q.den) : q.den ),
                                     (name == "tan"),
                                     made ))
                     ? made
                     : _term );
    }

    // 3.4.4
    // expr_domain_identities
    //   function: _term, a call of one argument t, by the identities that
    // hold where t is known real, not below 0, positive or an integer, by its
    // form and _declared (domain.hpp, S274): sqrt(b ^ 2) = |b| of a b known
    // real; |t| = t of a t known not to be below 0; conj(t) = t and real(t) = t
    // of a t known real, and imag(t) = 0 where t is well formed too; sign(t) =
    // 1 of a t known positive and arg(t) = 0 of one known not to be below 0,
    // each well formed, and none of them where the call lacks a value
    // (expr_lacks_value); floor(t), ceil(t), round(t) and trunc(t) = t of a t
    // known an integer; and those of a sine of turns (expr_turn_identities).
    // Otherwise _term, as of a variable not declared, a complex number.
    inline expr_term
    expr_domain_identities(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        // a call of one argument
        if ( (!expr_is_application(_term))                   ||
             (expr_op_of(_term).kind != expr_op_kind::call)  ||
             (expr_operands_of(_term).size() != 1) )
        {
            return _term;
        }

        const std::string& name     = expr_op_of(_term).function;
        const expr_term    argument = expr_operands_of(_term)[0];
        value              number;

        // sqrt(b ^ 2), of a real b: |b|, itself b where b is positive
        if ( (name == "sqrt")                                  &&
             (expr_is_application(argument))                   &&
             (expr_op_of(argument).kind == expr_op_kind::pow)  &&
             (expr_operands_of(argument).size() == 2)          &&
             (expr_exact_number(expr_operands_of(argument)[1],
                                number))                       &&
             (expr_is_exactly(number, 2))                      &&
             (expr_known_real(expr_operands_of(argument)[0],
                              _declared)) )
        {
            return expr_domain_identities(
                       expr_call("abs",
                                 std::vector<expr_term>(
                                     1,
                                     expr_operands_of(argument)[0])),
                       _declared);
        }

        // |t| of a t not below 0
        if ( (name == "abs") &&
             (expr_known_nonnegative(argument, _declared)) )
        {
            return argument;
        }

        // conj(t) and real(t) of a real t
        if ( ( (name == "conj") ||
               (name == "real") ) &&
             (expr_known_real(argument, _declared)) )
        {
            return argument;
        }

        // imag(t) of a real t, well formed
        if ( (name == "imag")                         &&
             (expr_known_real(argument, _declared))   &&
             (expr_well_formed(argument, _declared))  &&
             (!expr_lacks_value(_term)) )
        {
            return expr_number(value(0));
        }

        // sign(t) of a positive t, and arg(t) of one not below 0, well formed
        if ( ( ( (name == "sign") &&
                 (expr_known_positive(argument, _declared)) )  ||
               ( (name == "arg") &&
                 (expr_known_nonnegative(argument, _declared)) ) )  &&
             (expr_well_formed(argument, _declared))                &&
             (!expr_lacks_value(_term)) )
        {
            return expr_number(value( (name == "sign") ? 1
                                                       : 0 ));
        }

        // a rounding of an integer
        if ( ( (name == "floor")  ||
               (name == "ceil")   ||
               (name == "round")  ||
               (name == "trunc") ) &&
             (expr_known_integer(argument, _declared)) )
        {
            return argument;
        }

        return expr_turn_identities(_term, _declared);
    }

    // 3.4.5
    // expr_branch_identities
    //   function: _term, a call of piecewise, without the branches whose
    // condition is false, nor any after one whose condition is true, what that
    // gives then being the last; and one that is its last opened, its branches
    // after the others. Any other term, one of which a part that would go is
    // not well formed, and one with no branch left, as it is.
    inline expr_term
    expr_branch_identities(
        const expr_term&         _term,
        const expr_declarations& _declared
    )
    {
        if ( (!expr_is_application(_term))                   ||
             (expr_op_of(_term).kind != expr_op_kind::call)  ||
             (expr_op_of(_term).function != "piecewise") )
        {
            return _term;
        }

        const std::vector<expr_term>& x = expr_operands_of(_term);
        std::vector<expr_term>        kept;
        bool                          ends = false;
        bool                          same = true;

        for (std::size_t i = 0; i < x.size(); i += 2)
        {
            const bool last  = (i + 1 == x.size());
            const bool told  = ( (!last) && (expr_is_truth(x[i])) );
            const bool taken = ( (last) ||
                                 ( (told) &&
                                   (expr_atom_of(x[i]).text == "true") ) );

            // one that is not taken
            if ( (ends) || ( (told) && (!taken) ) )
            {
                if ( (!expr_well_formed(x[i], _declared)) ||
                     ( (!last) && (!expr_well_formed(x[i + 1], _declared)) ) )
                {
                    return _term;
                }

                same = false;

                continue;
            }

            if (!taken)
            {
                kept.push_back(x[i]);
                kept.push_back(x[i + 1]);

                continue;
            }

            const expr_term& end = x[ (last) ? i : i + 1 ];

            ends = true;
            same = ( (same) && (last) );

            // the last, or its own branches
            if ( (expr_is_application(end))                    &&
                 (expr_op_of(end).kind == expr_op_kind::call)  &&
                 (expr_op_of(end).function == "piecewise") )
            {
                const std::vector<expr_term>& more = expr_operands_of(end);

                kept.insert(kept.end(), more.begin(), more.end());
                same = false;
            }
            else
            {
                kept.push_back(end);
            }
        }

        if ( (same) || (kept.empty()) )
        {
            return _term;
        }

        return ( (kept.size() == 1) ? kept[0]
                                    : expr_call("piecewise", kept) );
    }

NS_END  // internal


//==============================================================================
// 4.  SIMPLIFICATION
//==============================================================================

// 4.1    A pass
//------------------------------------------------------------------------------
NS_INTERNAL

    // 4.1.1
    // expr_chain
    //   enum: the chain a node's operator is in: a sum's, of + and - and the
    // unary - and +; a product's, of * and /; or none.
    enum class expr_chain
    {
        none    = 0,
        sum     = 1,
        product = 2
    };

    // expr_chain_of
    //   function: the chain of an operator of _kind.
    inline expr_chain
    expr_chain_of(
        expr_op_kind _kind
    )
    {
        // by kind
        switch (_kind)
        {
            case expr_op_kind::add:
            case expr_op_kind::sub:
            case expr_op_kind::neg:
            case expr_op_kind::pos:
                return expr_chain::sum;

            case expr_op_kind::mul:
            case expr_op_kind::div:
                return expr_chain::product;

            default:
                return expr_chain::none;
        }
    }

    // 4.1.2
    // expr_unchanged
    //   function: whether _a is _b as it is written: one node, a leaf of an
    // equal atom, exact alike, or a node of an equal operator whose operands
    // are so. Two nodes of one address are not gone into.
    inline bool
    expr_unchanged(
        const expr_term& _a,
        const expr_term& _b
    )
    {
        if (expr_is_application(_a) != expr_is_application(_b))
        {
            return false;
        }

        if (!expr_is_application(_a))
        {
            const expr_atom& a = expr_atom_of(_a);
            const expr_atom& b = expr_atom_of(_b);

            return ( (&a == &b) ||
                     ( (a == b) &&
                       (a.number.is_exact() == b.number.is_exact()) ) );
        }

        if (&expr_op_of(_a) == &expr_op_of(_b))
        {
            return true;
        }

        const std::vector<expr_term>& a    = expr_operands_of(_a);
        const std::vector<expr_term>& b    = expr_operands_of(_b);
        bool                          same =
            ( (expr_op_of(_a) == expr_op_of(_b)) &&
              (a.size() == b.size()) );

        for (std::size_t i = 0; ( (same) && (i < a.size()) ); ++i)
        {
            same = expr_unchanged(a[i], b[i]);
        }

        return same;
    }

    // 4.1.3
    // expr_simplified
    //   class: the nodes a pass has left as they are, each with the chains it
    // was in, for the variables' domains of one set of declarations: no pass
    // goes into one again. Each is held, so that its address stays its own.
    class expr_simplified
    {
    public:
        expr_simplified()
            : m_nodes()
        {}

        // holds
        //   whether a pass leaves _node, in a chain _parent, as it is.
        bool
        holds(
            const expr_term& _node,
            expr_chain       _parent
        ) const
        {
            const std::unordered_map<const expr_op*, held>::const_iterator at =
                m_nodes.find(&expr_op_of(_node));

            return ( (at != m_nodes.end()) &&
                     ((at->second.chains & bit_of(_parent)) != 0u) );
        }

        // hold
        //   that it does.
        void
        hold(
            const expr_term& _node,
            expr_chain       _parent
        )
        {
            held& at = m_nodes[&expr_op_of(_node)];

            at.node    = _node;
            at.chains |= bit_of(_parent);

            return;
        }

    private:
        struct held
        {
            expr_term node;
            unsigned  chains;

            held()
                : node(),
                  chains(0u)
            {}
        };

        static unsigned
        bit_of(
            expr_chain _chain
        )
        {
            return (1u << static_cast<unsigned>(_chain));
        }

        std::unordered_map<const expr_op*, held> m_nodes;
    };

    // 4.1.4
    // expr_simplify_passes
    //   constant: the most passes expr_simplify makes, as many as
    // rewrite_to_fixpoint's; each pass that changes the term makes it
    // smaller, or as small with fewer sums, so that a term reaches its fixed
    // point long before.
    D_CONSTEXPR_VAR std::size_t expr_simplify_passes = 1024;

    inline expr_term
    expr_simplify_pass(
        const expr_term&         _term,
        expr_chain               _parent,
        const expr_declarations& _declared,
        expr_simplified&         _kept
    );

    // 4.1.5
    // expr_fold_bound
    //   function: the value of _bound, a sum or a product that reads no
    // variable, from one exact integer to another, of no more terms than
    // D_CFG_MATH_EXPR_SUM_FOLD_TERMS, where that value is exact, written to
    // _out; or of a series of none from an exact integer, or a sum to inf,
    // whose sum is a rational number series_exact.hpp knows, where
    // D_CFG_MATH_EXPR_SERIES_EXACT is 1; false otherwise.
    inline bool
    expr_fold_bound(
        const expr_bound& _bound,
        value&            _out
    )
    {
        const expr_term call  = expr_bound_term(_bound);
        expr_context    context;
        dj_math_imax    first = 0;
        const expr_term last  = _bound.bounds.back();
        const bool      ends  =
            ( (_bound.binding != expr_binding::series)  &&
              ( (!expr_is_constant(last)) ||
                (expr_atom_of(last).text != "inf") ) );

        // a series, or a sum to infinity, closed, its sum known
        if ( ( (_bound.binding == expr_binding::series) ||
               (_bound.binding == expr_binding::sum) )  &&
             (!ends)                                    &&
             (context.series.exact)                     &&
             (expr_exact_whole(_bound.bounds[0]))       &&
             (expr_variables(call).empty()) )
        {
            return ( (expr_atom_of(_bound.bounds[0]).number.to(first)) &&
                     (expr_series_exact(_bound.body,
                                        _bound.variable,
                                        first,
                                        expr_bindings(),
                                        _out)) );
        }

        // a sum or a product, closed
        if ( ( (_bound.binding != expr_binding::sum) &&
               (_bound.binding != expr_binding::product) )  ||
             (!expr_exact_whole(_bound.bounds[0]))          ||
             (!expr_exact_whole(_bound.bounds[1]))          ||
             (!expr_variables(call).empty()) )
        {
            return false;
        }

        context.most_terms = D_CFG_MATH_EXPR_SUM_FOLD_TERMS;

        const expr_result<value> folded = expr_evaluate(call,
                                                        expr_bindings(),
                                                        context);

        // no value, or none exact
        if ( (folded.is_err()) ||
             (!folded.value().is_exact()) )
        {
            return false;
        }

        _out = folded.value();

        return true;
    }

    // 4.1.6
    // expr_integral_of_nothing
    //   function: whether _bound, its parts simplified, is an integral of 0, or
    // one whose bounds differ by 0, and so is 0 itself; and may drop, by the
    // domains _declared (expr_may_drop).
    inline bool
    expr_integral_of_nothing(
        const expr_bound&        _bound,
        const expr_declarations& _declared
    )
    {
        value           number;
        expr_simplified kept;

        if (_bound.binding != expr_binding::integral)
        {
            return false;
        }

        // of something, over a range
        if ( ( (!expr_exact_number(_bound.body, number)) ||
               (!expr_is_exactly(number, 0)) )  &&
             ( (!expr_exact_number(
                    expr_simplify_pass(
                        expr_application(expr_op(expr_op_kind::sub),
                                         _bound.bounds[1],
                                         _bound.bounds[0]),
                        expr_chain::none,
                        _declared,
                        kept),
                    number)) ||
               (!expr_is_exactly(number, 0)) ) )
        {
            return false;
        }

        return expr_may_drop(expr_bound_term(_bound),
                             _declared);
    }

    // 4.1.7
    // expr_ruled_bound
    //   function: the limit, or the integral, _bound, its parts simplified, by
    // the rules, to _out: the limit where D_CFG_MATH_EXPR_LIMIT asks them; and
    // the integral where D_CFG_MATH_EXPR_QUADRATURE_EXACT is 1 and it is well
    // formed, nothing in it taken not to be 0. _out is left empty where they do
    // not know it.
    inline void
    expr_ruled_bound(
        const expr_bound&        _bound,
        const expr_declarations& _declared,
        expr_term&               _out
    )
    {
        expr_limit_options options;

        // a limit
        if ( (_bound.binding == expr_binding::limit) &&
             (options.method != expr_limit_method::numeric) )
        {
            options.side = ( (_bound.sided) ? _bound.side : options.side );
            static_cast<void>(
                expr_limit_term(_bound.body, _bound.variable, _bound.bounds[0],
                                options, _declared, _out));

            return;
        }

#if D_CFG_MATH_EXPR_QUADRATURE_EXACT
        // an integral, by an antiderivative
        if ( (_bound.binding == expr_binding::integral) &&
             (expr_well_formed(expr_bound_term(_bound), _declared)) )
        {
            expr_antiderivative_options rules;

            rules.generic = expr_generic::refused;
            rules.steps   = D_CFG_MATH_EXPR_QUADRATURE_EXACT_STEPS;

            const expr_result<expr_term> found = expr_integral_exact(
                _bound.body, _bound.variable, _bound.bounds[0],
                _bound.bounds[1], _declared, rules);

            _out = ( (found.is_ok()) ? found.value() : _out );
        }
#endif  // D_CFG_MATH_EXPR_QUADRATURE_EXACT

        return;
    }

    // 4.1.8
    // expr_simplify_bound
    //   function: one pass over _term, a binding call (binder.hpp): its body in
    // the domains inside it, its index an integer, then its bounds, each a term
    // of its own; and a sum or a product that is then an exact number written
    // as it, and an integral of nothing as 0; and a limit or an integral as the
    // rules have it, where that is no larger. A call that binds badly is left
    // as it is.
    inline expr_term
    expr_simplify_bound(
        const expr_term&         _term,
        const expr_declarations& _declared,
        expr_simplified&         _kept
    )
    {
        const expr_result<expr_bound> read = expr_bound_of(_term);
        // what is simplified in the body's domains
        expr_simplified               within;

        if (read.is_err())
        {
            return _term;
        }

        expr_bound bound = read.value();
        value      folded;

        bound.body = expr_simplify_pass(bound.body,
                                        expr_chain::none,
                                        expr_declared_inside(bound,
                                                             _declared),
                                        within);

        for (std::size_t i = 0; i < bound.bounds.size(); ++i)
        {
            bound.bounds[i] = expr_simplify_pass(bound.bounds[i],
                                                 expr_chain::none,
                                                 _declared,
                                                 _kept);
        }

        // of 0, or over no range
        if (expr_integral_of_nothing(bound, _declared))
        {
            return expr_number(value(0));
        }

        const expr_term left = ( (expr_fold_bound(bound, folded))
                                     ? expr_number(folded)
                                     : expr_bound_term(bound) );
        expr_term       ruled;

        // what the rules know, no larger than its call
        expr_ruled_bound(bound, _declared, ruled);

        return ( ( (!ruled.empty()) &&
                   (expr_size_of(ruled) <= expr_size_of(left)) )
                     ? ruled
                     : left );
    }

    // 4.1.9
    // expr_simplify_node, expr_simplify_pass
    //   functions: one pass of the rules over _term, bottom up: its operands
    // first, then at its node the constants folded, the powers' identities
    // and the declared domains', and, where the node is the root of a
    // chain, its parent's chain, _parent, another, the chain collected; its
    // variables' domains _declared's. The pass is that, but for what _kept has
    // as it is already, and it keeps there each node that comes out as it went
    // in: that node itself is given, not one like it.
    inline expr_term
    expr_simplify_node(
        const expr_term&         _term,
        expr_chain               _parent,
        const expr_declarations& _declared,
        expr_simplified&         _kept
    )
    {
        // a call that binds a variable: its body apart
        if (expr_binding_of(expr_op_of(_term)) != expr_binding::none)
        {
            return expr_simplify_bound(_term,
                                       _declared,
                                       _kept);
        }

        const expr_op                 op       = expr_op_of(_term);
        const std::vector<expr_term>& operands = expr_operands_of(_term);
        std::vector<expr_term>        simplified;

        simplified.reserve(operands.size());

        // the operands, each in this node's chain
        for (std::size_t i = 0; i < operands.size(); ++i)
        {
            simplified.push_back(expr_simplify_pass(operands[i],
                                                    expr_chain_of(op.kind),
                                                    _declared,
                                                    _kept));
        }

        // where memory ran out in them, the term as it is
        if (expr_memory_reserve::is_short())
        {
            return _term;
        }

        const expr_term node = expr_branch_identities(
            expr_domain_identities(
                expr_power_identities(expr_fold_constants(
                                          expr_application(op,
                                                           simplified)),
                                      _declared),
                _declared),
            _declared);

        // a leaf now, or no chain's root
        if (!expr_is_application(node))
        {
            return node;
        }

        const expr_chain chain = expr_chain_of(expr_op_of(node).kind);

        if ( (chain == expr_chain::none) ||
             (chain == _parent) )
        {
            return node;
        }

        return ( (chain == expr_chain::sum)
                     ? expr_collect_sum(node,
                                        _declared)
                     : expr_collect_product(node,
                                            _declared) );
    }

    inline expr_term
    expr_simplify_pass(
        const expr_term&         _term,
        expr_chain               _parent,
        const expr_declarations& _declared,
        expr_simplified&         _kept
    )
    {
        // a leaf, or a node that stays, as each does once memory ran out
        if ( (!expr_is_application(_term))  ||
             (_kept.holds(_term, _parent))  ||
             (expr_memory_reserve::is_short()) )
        {
            return _term;
        }

        const expr_term made = expr_simplify_node(_term,
                                                  _parent,
                                                  _declared,
                                                  _kept);

        if (!expr_unchanged(made, _term))
        {
            return made;
        }

        _kept.hold(_term, _parent);

        return _term;
    }

NS_END  // internal

// 4.2    The entry, defined
//------------------------------------------------------------------------------
NS_INTERNAL

    // 4.2.1
    // expr_simplify_kept
    //   function: expr_simplify, for a caller that simplifies terms made of
    // ones that it simplified before, in the same domains: _kept has what
    // stays as it is from one call to the next.
    inline expr_term
    expr_simplify_kept(
        const expr_term&         _term,
        const expr_declarations& _declared,
        expr_simplified&         _kept
    )
    {
        // a term made by default: nothing to rewrite
        if (_term.empty())
        {
            return _term;
        }

        expr_term   current = _term;
        expr_term   next    = expr_simplify_pass(current,
                                                 expr_chain::none,
                                                 _declared,
                                                 _kept);
        std::size_t passes  = 1;

        // pass after pass, until one changes nothing
        while ( (!expr_unchanged(current, next))                           &&
                (!::djinterp::structural_equal<expr_op, expr_atom>(current,
                                                                   next))  &&
                (passes < expr_simplify_passes) )
        {
            current = next;
            next    = expr_simplify_pass(current,
                                         expr_chain::none,
                                         _declared,
                                         _kept);
            ++passes;
        }

        return next;
    }

NS_END  // internal

// 4.2.2
// expr_simplify
//   function: 1.1.1's, defined.
D_NODISCARD D_MATH_EXPR_FN expr_term
expr_simplify(
    const expr_term&         _term,
    const expr_declarations& _declared
)
{
    internal::expr_simplified kept;

    return internal::expr_simplify_kept(_term, _declared, kept);
}

NS_END  // math
NS_END  // djinterp

// read whole: integral_exact.hpp may be, once what else it needs is
#define D_INTERNAL_MATH_EXPR_READ_SIMPLIFY 1

// djinterp
#include "./integral_exact.hpp"  // expr_integral_exact, which reads this whole

#endif  // D_INTERNAL_MATH_EXPR_DEFINED

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_SIMPLIFY_HPP
