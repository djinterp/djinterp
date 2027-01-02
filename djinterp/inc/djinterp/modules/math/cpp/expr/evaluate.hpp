/*******************************************************************************
* djinterp [math]                                                   evaluate.hpp
*
* The folds to numbers: a term's value at its variables' values, in a
* floating-point type or as a math::value; the fourth layer's first half.
*   TWO FOLDS. expr_evaluate<T>, for float, double and long double, and for
* math::complex of each (S339), is typed and fast: each literal rounded
* once, from its text, to T (gate G3), each function the C core's in T.
* expr_evaluate gives a math::value, exact where the value layer is: 1/3 +
* 1/6 is exactly 1/2. Both are one fold of parse/expression's over the
* term, under an expr_context.
*   BINDINGS give the variables their values, by name: at("x", 2.0) binds
* one, and its at(...) the next. A variable no binding gives a value is an
* error, unbound_variable; an error of arithmetic is a value, a NaN in T or
* an error value, as math::value's are.
*   THE CONTEXT, expr_context (expr_common.hpp), is what a fold computes
* under, and each fold gives it to every function's evaluator with the
* arguments (S340): whether the results stay real (S272). By default a
* function of a real argument outside its real domain gives its principal
* complex value, sqrt(-4) being 2im; with real_results set, each standard
* function's evaluator gives a domain error as a value where its real
* arguments' value is complex alone or a quaternion, complex(x, y) and
* quat(w, x, y, z) apart, as Julia's and C's are; the fold holds ^ to the
* same, as it alone applies the operators; and in a complex type a real
* argument's NaN, or a real power's, stays a NaN, no complex value asked
* for, a NaN being a domain error in a type. A caller's evaluator reads the
* option as its function needs. The context will carry what a computation
* at a chosen precision needs too, a big float's precision, the rounding
* mode and the error policy (roadmap Phase 1), each with the first kind that
* reads it (Phase 8).
*   IN A TYPE. + - * / are the type's own; ^ is the C core's pow in it, the
* C library's (power.h); a mod b is the floored remainder, which has b's
* sign, as in Python, MATLAB and Mathematica: the C core's fmod, plus b
* where the two signs differ, and 0 with b's sign; n! is the factorial of a
* whole n >= 0, a NaN for any other n. A variable is its bound value's
* nearest in T, and a boolean 1 or 0; an error or none, which have neither,
* is a NaN, as arithmetic's errors are in T. A constant is the constant
* table's value in T, true and false 1 and 0, im, jm and km NaNs, as every
* number in T is real (S271, S275); a call, its function's evaluator in T
* (function_table.hpp).
* The relations are C's comparisons, 1 where one holds and 0 where it does
* not, none holding of a NaN but !=; and, or and not read 0 as false, a NaN
* as unknown and any other number as true, as Kleene's logic: 0 and
* anything is 0, 1 or anything is 1. x' is x, as a number is its own
* transpose, and indexing, which only a matrix takes, is a NaN, as a domain
* error is in T (S249).
*   IN A COMPLEX TYPE, math::complex<T> (S339), a real number stays real, as a
* value's does, so that a term whose every number is real has there its bits in
* T, plus +0i: a literal is real, a constant its complex value, pi real, im 0 +
* 1i and jm and km NaNs in both parts, a variable its bound value's nearest,
* real where the value is, a quaternion's where its jm and km parts are 0. An
* operator of real operands is T's, and ^ of them, where T's is a NaN of
* operands that are not, the principal complex power of x + 0i (S272), unless
* the context asks real results; of a complex operand the face's by its own
* name, so complex_number.h's plain names at run time (S336), a real operand
* taken as itself (G.5); x' is the conjugate (S333); mod and ! of a complex
* number a NaN; = and != compare the parts, and <, <=, > and >= of a complex
* number are a NaN. A function of real arguments is its real evaluator's, but
* where that is a NaN of arguments that are not, its principal complex value at
* x + 0i, so that sqrt(-4) is 2i, unless the context asks real results; of a
* complex argument its complex evaluator's (arithmetic.hpp), exp2, log2, log10,
* log1p and expm1 among them (S342); linear algebra's functions of a number,
* scalars there too: det, trace and eig z itself, inv 1 / z, a real 1 taken as
* itself, norm |z|, dot(a, b) conj(a) b, solve(a, b) b / a (S351).
*   AS A VALUE. + - * / are value.h's, exact for exact operands. ^ is exact
* for an exact base and an exact whole exponent, by repeated squaring, and
* for an exact rational exponent p/q where the base's terms are whole q-th
* powers: 4 ^ 0.5 is 2, 8 ^ (1/3) is 2. Otherwise its value is the C core's
* pow in the kind the tower gives: the wider of the inexact operands', a
* long double where both are exact, as a root's is. An exact negative base
* to a power not whole is a domain error, exact 0 to a negative one a pole.
* mod is exact for exact operands, a - b floor(a / b), and a domain error
* where b is exactly 0; otherwise in the tower's kind, as ^. n! is exact for
* an exact whole n >= 0, past the family G2's long double, and a domain
* error for any other exact n. Errors pass, the first; a boolean or none in
* arithmetic is a domain error; every result carries its operands' flags,
* as value.h's do. A constant is the constant table's value; a call, its
* function's evaluator as a value, exact wherever the function's value is
* rational (arithmetic.hpp, whose ^, mod and ! are too). A relation is
* a boolean: of two numbers by value.h's exact order, so that 0.1 + 0.2 = 0.3
* holds, none holding of a NaN but !=; of two booleans, = and != by their
* truth; of anything else a domain error. and, or and not take booleans,
* Kleene's: false and anything is false, true or anything is true, an error
* among the others too; otherwise an error passes, the first, and what is no
* boolean is a domain error. (logic.hpp has both.)
*   LITERALS. As a value, a vector literal [a, b, c] is the matrix of its
* elements beside one another, and a matrix literal [a, b; c, d] that of its
* rows one above another, each element a block (S261, matrix_kind.hpp): a number
* is one of 1 by 1, so that a literal of numbers alone is the matrix of
* them, as expr_vector and expr_matrix make it, each element kept as it is,
* as values where any element is exact, and densely where every one is a
* float, a double or a long double, or a complex number of such parts
* (S239, S348); a matrix is one of its own shape,
* [A, b] A with b beside it, and the empty matrix one that is skipped; [] is
* the empty matrix (S260). An element's error passes, the first; an element
* that is no number and no matrix, a boolean or none, is a domain error
* (S241), and so are blocks that do not fit, of other numbers of rows beside
* one another or of columns one above another, as in the arithmetic of
* shapes (S246): a row of more or fewer numbers than the first among them,
* which the parser reports where it can, a term made by hand where it
* cannot.
* In a type a literal has no value: bad_shape (S242), an operand's error
* coming first, as at any node: a vector's first element's error, and a
* matrix's first row's, each row a literal of its own; a variable bound to a
* matrix is a NaN there, as one bound to none is.
*   MATRICES, as values, take + - * / as the matrix kind has them (S246):
* A + B and A - B of one shape, -A, A * s, s * A and A / s, and A * B where
* A's columns are B's rows; any other is a domain error. A ^ n is the power of
* a square matrix to a whole n, a negative one its inverse's, a pole for a
* singular matrix (S248, S259); A' the conjugate transpose, and of a real
* number the number (S273, S350); A[i, j] an element, v[i] a vector's, A[i]
* the row i of another matrix, each index from 1 and whole (S249); and A = B
* and A != B compare two matrices element by element (S242). An error passes
* first, as anywhere, and indexing a number, or by a number not whole or out
* of the matrix, is a domain error (matrix_kind.hpp has them all). A term made
* by hand that indexes by none or by three is wrong_arity.
*   CALLS AND CONSTANTS are looked up in the standard tables, when a fold meets
* them: a function or a constant neither table has is unknown_name, and a call
* of a number of arguments its function does not take wrong_arity. An
* argument's error passes, the first, before either. Linear algebra's
* functions take matrices as values, and numbers as scalars in a type
* (function_table.hpp, S256).
*   COMPLEX NUMBERS are values (complex_kind.hpp): im is the imaginary unit, so
* that 3 + 4im is one, + - * / and the modulus are the kind's, exact for exact
* parts, z' is the conjugate, as A' is the conjugate transpose
* (S273), = and != compare the parts, and < <= > >= of one are a domain error
* (S271). Each function and power of one is its principal value, exact where
* it is a Gaussian rational (arithmetic.hpp, S336, S337); and so is one of a
* real argument where no real value is (S272), unless the context asks real
* results, log2 and log10 of a negative number and log1p of one below -1 among
* them (S342). Complex numbers are matrices' elements (matrix_kind.hpp, S348): a
* literal may hold them, a matrix's arithmetic takes them, and linear
* algebra's functions compute of them, eig giving complex eigenvalues; real,
* imag, conj and arg of a matrix are its elements', and complex(A, B) of two
* of one shape the matrix of complex(a_ij, b_ij) (S350). With real_results, a
* complex result of real operands is a domain error, a matrix's eigenvalues
* among them (S340, S352). The functions of the real line's order, floor and
* the rest, are a domain error of one, as mod and ! are.
*   QUATERNIONS are values too (quaternion_kind.hpp, S275): jm and km are their
* units, so that 1 + 2jm - km is one; + - * / and the norm are the kind's,
* exact for exact parts, p / q being p inv(q), the quotient on the right
* (S277); q' is the conjugate; = and != compare the parts, and < <= > >= of
* one are a domain error. exp, log, sqrt, sign, inv, real, conj, abs and ^
* of a real exponent are their own (arithmetic.hpp), the others a domain
* error, as are a complex or quaternion exponent. With real_results, a
* quaternion of real operands is a domain error, quat(w, x, y, z) apart.
* Matrices hold them (matrix_kind.hpp, S386): a literal of quaternions is a
* matrix, dense or of values; a product of a matrix and a quaternion keeps
* its order, A / q being A inv(q); A' conjugates each; linear algebra takes
* them (S388 to S390); and transpose(q) is q. A sum of a matrix and a
* quaternion is a domain error, as a matrix plus a number is (S246).
*   CALLS THAT BIND A VARIABLE (binder.hpp), sum, product, series, limit,
* taylor and integral. In a type each is compiled, its body once, and run at
* each index or point (program.hpp), so that it gives the bits of
* summation.hpp's entry of the same body and bounds, or numeric.hpp's, the
* context's options its options; a complex type's series, limit and integral
* are those of its parts. As a value a finite sum or product folds its body at
* each index, exact where each term is, of any kind + or * takes, a product's
* factors in their order; a series, or a sum to inf, whose sum is a rational
* number series_exact.hpp knows is exact; and any other is a long double, or a
* complex number of them. An integral that an antiderivative shows to be a
* rational number (integral_exact.hpp) is that number, where the context's exact
* asks for it and what is computed is near one; the other variables' values are
* exact then. A limit is by the rules where they know it
* (limit_exact.hpp), the other variables their values', exact where its term
* is; else numeric, a long double. The body's error comes first, even where no
* index reaches it, then the bounds'. One that has no value - a series, a limit
* or an integral that does not converge, a bound of a sum that is no whole
* number, more terms than the context's most_terms - is a NaN in a type and a
* domain error as a value, as arithmetic's errors are; or, where the context's
* failures asks for it, the fold's error. A series, a limit taken numerically
* and an integral are computed in pairs of doubles, whatever the type
* (series_method.hpp, summation_method.hpp, quadrature_method.hpp), and a
* finite sum where the context asks for it. A call of taylor is not_expanded:
* expr_expand writes it out first (summation.hpp), as every member of the
* handle does.
*   PIECEWISE computes its conditions in turn, and then the branch of the
* first that holds; no other branch, nor a condition after that one, is
* computed, whatever it would cost or come to. An error that no value would
* change is still the fold's, the first in the term's order, wherever it
* stands: a name of no function, a variable not bound, a number of operands
* an operation does not take, and in a type a literal; so that a term is
* sound or not whatever its variables' values.
*   STEPS. Step 14 (2b) filled both folds for numbers, variables and the
* arithmetic, step 15 (2c) for calls, constants and the factorial, step 16
* (2d) for the relations and logic, piecewise a call, step 19 (3a) for the
* literals, step 20 (3b) for indexing, the transpose and the operators on
* matrices, step 21 (3c) for blocks and the empty matrix, and step 23 (3e),
* its first part, for complex numbers, its second, in chunks 41 and 42, for
* their functions, the context's real_results and the folds in
* math::complex<T>, and its third, chunk 43, for matrices of them (S353); and
* step 24 (3f), its second part, in chunk 45, for quaternions, jm and km
* their values, and its third, chunk 46, for matrices of them, whose
* expr_status::not_yet (S369) is gone: no node of the language answers it.
* Chunk 47 gave the complex fold's operations a form that takes their
* operands where they lie, with no vector, which a compiled term runs
* (expr/program.hpp, S395). Step 27 (4c), its second part, added the calls
* that bind a variable, and the fold that meets them whole (binder.hpp); its
* fourth, limits by the rules, and piecewise's branch taken alone. Step 28 (4d)
* made an integral that is rational exact. Chunk 114 has a term computed in a
* finer precision where its context asks for one (program_precision.hpp).
*
* HOW TO USE
* ----------
*   Reached through expr.hpp: expr::eval calls it. expr_evaluate<T>(term,
* bindings) folds a term to float, double, long double or a math::complex of
* each; expr_evaluate(term, bindings) to an exact math::value where it can be.
*
* OPTIONS
* -------
*   The bindings give the variables' values, and an expr_context whether
* results stay real (real_results, off by default); what a term is computed in,
* precision, its own type by default, and precision_units; and how the calls
* that bind compute: sums, series and limits, summation_options.hpp's;
* integrals, numeric_options.hpp's; most_terms, the most a finite sum or product
* reads, 0 for any number; and failures, whether one that has no value gives one
* or an error.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_EXPR_QUADRATURE_EXACT (cfg_expr.h) 0 leaves the antiderivatives
* out of it, whatever a context asks. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) sections 2 and 3 are the language's own source's alone. It
* compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/evaluate.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT A FOLD IS GIVEN, AND ITS ENTRIES
    -------------------------------------
    1.  Bindings
         1.  expr_bindings
         2.  at
    2.  In a type
         1.  expr_computed
         2.  expr_complex_carrier
         3.  expr_evaluate_as
         4.  expr_evaluate<Type>
    3.  As a value
         1.  expr_evaluate
2.  THE OPERATIONS
    --------------
    1.  What a fold cannot compute
         1.  expr_fold_error
         2.  expr_function_of
             expr_constant_of
    2.  In a floating-point type
         1.  The leaves
         2.  The operators and the calls
    3.  As a value
         1.  The operators
    4.  In each type
         1.  expr_typed
         2.  expr_complex_constant_in
             expr_complex_evaluator_in
         3.  expr_operands
         4.  expr_typed<math::complex<Type> >
         5.  expr_value_application
    5.  The calls that bind
         1.  expr_bound_in
             expr_call_error
         2.  expr_index_value
         3.  expr_running_value
         4.  expr_no_value
         5.  expr_series_exact
             expr_integral_exact
             expr_folded_value
         6.  expr_value_branches
         7.  expr_bound_value
3.  THE FOLDS
    ---------
    1.  In a floating-point type
         1.  expr_finer_in
             expr_evaluate_as
    2.  As a value
         1.  expr_finer_value
         2.  expr_evaluate
             expr_folded_value
*/

#ifndef DJINTERP_MATH_EXPR_EVALUATE_HPP
#define DJINTERP_MATH_EXPR_EVALUATE_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <utility>  // std::pair
#include <vector>   // std::vector
// djinterp
#include "../../config/cpp/expr/cfg_expr.h"  // D_MATH_EXPR_FN,
                                             // D_INTERNAL_MATH_EXPR_DEFINED
#include "../complex.hpp"                    // math::complex<T>
#include "../math_common.hpp"                // NS_MATH
#include "../value.hpp"                      // value
#include "./expr_common.hpp"                 // expr_result, expr_context,
                                             // expr_floating
#include "./term.hpp"                        // expr_term


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  WHAT A FOLD IS GIVEN, AND ITS ENTRIES
//==============================================================================

// 1.1    Bindings
//------------------------------------------------------------------------------
// 1.1.1
// expr_bindings
//   class: the values of variables, by name, at most one each: what a fold
// reads a variable's value from. at binds a name, or binds it anew, and
// returns the bindings, so that bindings chain: at("x", 1).at("y", 2).
class expr_bindings
{
public:
    // no binding.
    expr_bindings()
        : m_entries()
    {}

    // at
    //   binds _name to _value, in place of any value it had. Returns the
    // bindings, for the next.
    expr_bindings&
    at(
        const std::string& _name,
        const value&       _value
    )
    {
        // a value bound to the name already
        for (std::size_t i = 0; i < m_entries.size(); ++i)
        {
            if (m_entries[i].first == _name)
            {
                m_entries[i].second = _value;

                return *this;
            }
        }

        m_entries.push_back(std::pair<std::string, value>(_name, _value));

        return *this;
    }

    // find
    //   the value bound to _name, or null where none is; the pointer is
    // good until the bindings next change.
    D_NODISCARD const value*
    find(
        const std::string& _name
    ) const
    {
        // the binding of the name
        for (std::size_t i = 0; i < m_entries.size(); ++i)
        {
            if (m_entries[i].first == _name)
            {
                return &m_entries[i].second;
            }
        }

        return D_NULLPTR;
    }

    D_NODISCARD std::size_t
    size() const D_NOEXCEPT
    {
        return m_entries.size();
    }

    D_NODISCARD bool
    empty() const D_NOEXCEPT
    {
        return m_entries.empty();
    }

private:
    std::vector<std::pair<std::string, value> > m_entries;
};

// 1.1.2
// at
//   function: bindings of one variable, _name to _value, to which at adds
// more: at("x", 2.0).at("y", 3).
D_NODISCARD inline expr_bindings
at(
    const std::string& _name,
    const value&       _value
)
{
    expr_bindings bindings;
    bindings.at(_name, _value);

    return bindings;
}

// 1.2    In a type
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.2.1
    // expr_computed
    //   trait: whether a typed fold computes in Type: float, double or long
    // double, or the math::complex of one. Its entry asserts it.
    template<typename Type>
    struct expr_computed
    {
        static const bool value = expr_floating<Type>::value;
    };

    template<typename Type>
    struct expr_computed<math::complex<Type> >
    {
        static const bool value = expr_floating<Type>::value;
    };

    // 1.2.2
    // expr_complex_carrier
    //   struct: a number of the fold in math::complex<Type>, and whether it
    // is real: a real number has no imaginary part, its z's +0, as a value's
    // real number has none (S339).
    template<typename Type>
    struct expr_complex_carrier
    {
        math::complex<Type> z;
        bool                real;
    };

    // 1.2.3
    // expr_evaluate_as
    //   function: the typed fold, 1.2.4's work, of a Type it computes in,
    // which section 3 defines.
    template<typename Type>
    expr_result<Type>
    expr_evaluate_as(
        const expr_term&     _term,
        const expr_bindings& _bindings,
        const expr_context&  _context
    );

NS_END  // internal

// 1.2.4
// expr_evaluate<Type>
/**
 * @brief The value of a term in float, double or long double, or in the
 *        math::complex of one.
 *
 * @param[in] _term      the term.
 * @param[in] _bindings  the values of its variables.
 * @param[in] _context   what the fold computes under, which it gives each
 *                       function's evaluator (S340).
 * @return the term's value in Type, each literal rounded once from its text
 *         and each operation and function as the banner says; or the error
 *         unbound_variable; unknown_name for a function or a constant the
 *         standard tables have not, or an operator of no kind the language
 *         has; wrong_arity for an operator or a function applied to a
 *         number of operands it does not take; bad_shape for a vector or a
 *         matrix, which has no value in a type; or missing_operand for a
 *         term made by default.
 */
template<typename Type>
D_NODISCARD expr_result<Type>
expr_evaluate(
    const expr_term&     _term,
    const expr_bindings& _bindings = expr_bindings(),
    const expr_context&  _context  = expr_context()
)
{
    D_STATIC_ASSERT(internal::expr_computed<Type>::value,
                    "expr_evaluate<Type>: Type is float, double or long "
                    "double, or the math::complex of one; a math::value "
                    "comes from expr_evaluate with an expr_context.");

    return internal::expr_evaluate_as<Type>(_term,
                                            _bindings,
                                            _context);
}

// 1.3    As a value
//------------------------------------------------------------------------------
// 1.3.1
// expr_evaluate
/**
 * @brief The value of a term as a math::value, exact where the value layer
 *        is.
 *
 * @param[in] _term      the term.
 * @param[in] _bindings  the values of its variables.
 * @param[in] _context   what the fold computes under.
 * @return the term's value: exact where every operation and function on
 *         exact operands is, an error value where arithmetic fails; or the
 *         error unbound_variable; unknown_name for a function or a constant
 *         the standard tables have not, or an operator of no kind the
 *         language has; wrong_arity for an operator or a function applied
 *         to a number of operands it does not take; bad_shape for a vector
 *         or a matrix of no element, or a matrix whose rows are not of as
 *         many elements each; or missing_operand for a term made by
 *         default.
 */
D_NODISCARD D_MATH_EXPR_FN expr_result<value>
expr_evaluate(
    const expr_term&     _term,
    const expr_bindings& _bindings,
    const expr_context&  _context
);

NS_END  // math
NS_END  // djinterp

#if D_INTERNAL_MATH_EXPR_DEFINED

// std
#include <cmath>   // std::fabs, std::isfinite, std::isinf
#include <limits>  // std::numeric_limits
// djinterp
#include "../../c/core/math_common.h"  // dj_math_imax, dj_math_umax
#include "./antiderivative_options.hpp"  // expr_antiderivative_options
#include "./arithmetic.hpp"            // ^, mod and !
#include "./binder.hpp"                // expr_fold, expr_bound
#include "./complex_kind.hpp"          // expr_complex_of
#include "./domain.hpp"                // expr_declarations
#include "./function_table.hpp"        // the tables
#include "./limit_exact.hpp"           // expr_limit_exact
#include "./logic.hpp"                 // the relations, logic
#include "./matrix_kind.hpp"           // expr_matrix
#include "./operator.hpp"              // expr_signature
#include "./quaternion_kind.hpp"       // expr_is_quaternion
#include "./substitute.hpp"            // expr_substitute
#include "./summation_method.hpp"      // expr_index_in
#include "./token.hpp"                 // expr_read_decimal

NS_DJINTERP
NS_MATH


//==============================================================================
// 2.  THE OPERATIONS
//==============================================================================
// What each fold does at a node: its errors, and what it computes there; the
// arithmetic itself, beyond value.h's, is arithmetic.hpp's and logic.hpp's.

// 2.1    What a fold cannot compute
//------------------------------------------------------------------------------
// 2.1.1
// expr_fold_error
//   function: the error of a node a fold does not compute: an operator
// applied to a number of operands it does not take, wrong_arity; an
// operator of no kind the language has, unknown_name. From step 20 (3b)
// every kind of the language is filled, so that no node answers not_yet.
NS_INTERNAL

    // expr_fold_error
    //   function: as the item says, for an application of _op to _operands
    // operands, which no fold computes.
    inline expr_error
    expr_fold_error(
        const expr_op& _op,
        std::size_t    _operands
    )
    {
        const DOperatorDescriptor* descriptor =
            expr_signature::standard().describe(_op);

        // a kind of no step
        if (descriptor == D_NULLPTR)
        {
            return expr_error(expr_status::unknown_name,
                              expr_no_offset,
                              "no operator of the language is of kind " +
                                  std::to_string(static_cast<int>(_op.kind)));
        }

        return expr_error(expr_status::wrong_arity,
                          expr_no_offset,
                          std::string("'") + descriptor->m_spelling +
                              "' takes " + std::to_string(descriptor->m_arity) +
                              ( (descriptor->m_arity == 1) ? " operand, not "
                                                         : " operands, not " ) +
                              std::to_string(_operands));
    }

    // expr_is_literal
    //   function: whether an operator is a literal's, vector, matrix or row.
    inline bool
    expr_is_literal(
        expr_op_kind _kind
    )
    {
        return ( (_kind == expr_op_kind::vector)  ||
                 (_kind == expr_op_kind::matrix)  ||
                 (_kind == expr_op_kind::row) );
    }

    // expr_unbound
    //   function: the error of a variable no binding gives a value.
    inline expr_error
    expr_unbound(
        const std::string& _name
    )
    {
        return expr_error(expr_status::unbound_variable,
                          expr_no_offset,
                          "the variable " + _name + " is bound to no value");
    }

    // expr_no_term
    //   function: the error of a term made by default, which is no term and
    // has no value: missing_operand.
    inline expr_error
    expr_no_term()
    {
        return expr_error(expr_status::missing_operand,
                          expr_no_offset,
                          "a term made by default has no value");
    }

    // expr_takes
    //   function: whether an operator of the table's takes _operands
    // operands, its arity: two for the binary, one for the unary, the
    // factorial, the transpose and not.
    inline bool
    expr_takes(
        expr_op_kind _kind,
        std::size_t  _operands
    )
    {
        const DOperatorDescriptor* descriptor =
            expr_signature::standard().describe(expr_op(_kind));

        return ( (descriptor != D_NULLPTR) &&
                 (descriptor->m_arity == _operands) );
    }

    // expr_literal_error
    //   function: the error of a vector or a matrix a fold in a type meets.
    inline expr_error
    expr_literal_error()
    {
        return expr_error(expr_status::bad_shape,
                          expr_no_offset,
                          "expr_evaluate<Type>: a vector or a matrix has no "
                          "value in a type");
    }

    // expr_index_error
    //   function: the error of indexing of a number of indices it does not
    // take, one or two: wrong_arity. (Only a term made by hand has one; the
    // parser reads none.)
    inline expr_error
    expr_index_error(
        std::size_t _operands
    )
    {
        const std::size_t indices = ( (_operands > 0) ? (_operands - 1) : 0 );

        return expr_error(expr_status::wrong_arity,
                          expr_no_offset,
                          "indexing takes 1 or 2 indices, not " +
                              std::to_string(indices));
    }

    // expr_index_takes
    //   function: whether indexing takes _operands operands: the indexed
    // one, and one index or two.
    inline bool
    expr_index_takes(
        std::size_t _operands
    )
    {
        return ( (_operands == 2) ||
                 (_operands == 3) );
    }

    // 2.1.2
    // expr_function_of, expr_constant_of
    //   functions: a call's function, the standard table's entry of its name
    // where it takes the call's arguments; and a constant's entry. Where
    // there is none, the error: unknown_name for a name the table has not,
    // wrong_arity for a call of a number of arguments its function does not
    // take, and not_yet, with its entry's message, for a constant whose step
    // has not come.

    // expr_arguments_text
    //   function: the numbers of arguments a standard function takes, in
    // words: 1 argument, 2 arguments, 3 to 4 arguments, at least 1 argument.
    inline std::string
    expr_arguments_text(
        const expr_function& _function
    )
    {
        const std::size_t least = _function.min_arity;

        return ( (_function.max_arity == expr_variadic) ? "at least "
                                                         : "" ) +
               std::to_string(least) +
               ( ( (_function.max_arity != expr_variadic) &&
                   (_function.max_arity > least) )
                     ? " to " + std::to_string(_function.max_arity)
                     : std::string() ) +
               ( (least == 1) ? " argument" : " arguments" );
    }

    inline expr_result<const expr_function*>
    expr_function_of(
        const expr_op& _call,
        std::size_t    _arguments
    )
    {
        const expr_function* function =
            expr_standard_functions().find(_call.function);

        // a name of no function
        if (function == D_NULLPTR)
        {
            return err<const expr_function*, expr_error>(
                expr_error(expr_status::unknown_name,
                           expr_no_offset,
                           "no function of the language is named " +
                               _call.function));
        }

        // a number of arguments it does not take
        if (!function->takes(_arguments))
        {
            return err<const expr_function*, expr_error>(
                expr_error(expr_status::wrong_arity,
                           expr_no_offset,
                           _call.function + " takes " +
                               expr_arguments_text(*function) + ", not " +
                               std::to_string(_arguments)));
        }

        return ok<const expr_function*, expr_error>(function);
    }

    inline expr_result<const expr_named_constant*>
    expr_constant_of(
        const std::string& _name
    )
    {
        const expr_named_constant* constant =
            expr_standard_constants().find(_name);

        // a name of no constant
        if (constant == D_NULLPTR)
        {
            return err<const expr_named_constant*, expr_error>(
                expr_error(expr_status::unknown_name,
                           expr_no_offset,
                           "no constant of the language is named " + _name));
        }

        // a constant whose step has not come: jm and km (S275)
        if (!constant->not_yet.empty())
        {
            return err<const expr_named_constant*, expr_error>(
                internal::expr_not_yet_error(constant->not_yet.c_str()));
        }

        return ok<const expr_named_constant*, expr_error>(constant);
    }

NS_END  // internal

// 2.2    In a floating-point type
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.2.1
    // The leaves
    //   a number in Type: its literal rounded once, by decimal.h
    // (expr_read_decimal), where the literal is a decimal number, and its
    // value's nearest otherwise; and a constant's value in Type.

    // expr_number_in
    //   function: a number atom in Type: its literal rounded once, or its
    // value's nearest.
    template<typename Type>
    Type
    expr_number_in(
        const expr_atom& _atom
    )
    {
        Type read = Type(0);

        // a decimal literal, rounded once
        if ( (!_atom.text.empty()) &&
             (expr_read_decimal(read, _atom.text)) )
        {
            return read;
        }

        return expr_value_in<Type>(_atom.number);
    }

    // expr_constant_in
    //   function: a constant's value in Type, as its entry holds it.
    template<typename Type>
    Type
    expr_constant_in(
        const expr_named_constant& _constant
    );

    template<>
    inline float
    expr_constant_in<float>(
        const expr_named_constant& _constant
    )
    {
        return _constant.as_float;
    }

    template<>
    inline double
    expr_constant_in<double>(
        const expr_named_constant& _constant
    )
    {
        return _constant.as_double;
    }

    template<>
    inline long double
    expr_constant_in<long double>(
        const expr_named_constant& _constant
    )
    {
        return _constant.as_long_double;
    }

#if D_INTERNAL_MATH_EXPR_PAIRS
    // in pairs: a literal by its digits, where it is a plain decimal number
    template<>
    inline expr_pair
    expr_number_in<expr_pair>(
        const expr_atom& _atom
    )
    {
        expr_pair read;

        return ( ( (!_atom.text.empty()) &&
                   (expr_pair_of_text(read, _atom.text)) )
                     ? read
                     : expr_value_in<expr_pair>(_atom.number) );
    }

    template<>
    inline expr_pair
    expr_constant_in<expr_pair>(
        const expr_named_constant& _constant
    )
    {
        return _constant.as_pair;
    }
#endif  // D_INTERNAL_MATH_EXPR_PAIRS

    // 2.2.2
    // The operators and the calls
    //   an operator of steps 14 to 16 applied to its operands in Type; and a
    // function's evaluator in Type, as its entry holds it.

    // expr_apply_in
    //   functions: an operator of steps 14 to 16 applied to its operands in
    // Type, which it takes in their number: the operands where _x points,
    // as a compiled term has them (program.hpp, S395), or in a vector, as
    // the fold has them, the same operation.
    template<typename Type>
    Type
    expr_apply_in(
        expr_op_kind _kind,
        const Type*  _x
    )
    {
        // by kind
        switch (_kind)
        {
            case expr_op_kind::add:       return (_x[0] + _x[1]);
            case expr_op_kind::sub:       return (_x[0] - _x[1]);
            case expr_op_kind::mul:       return (_x[0] * _x[1]);
            case expr_op_kind::div:       return (_x[0] / _x[1]);
            case expr_op_kind::mod:       return expr_mod_in(_x[0], _x[1]);
            case expr_op_kind::pow:       return expr_pow_in(_x[0], _x[1]);
            case expr_op_kind::neg:       return (-_x[0]);
            case expr_op_kind::transpose: return _x[0];
            case expr_op_kind::factorial: return expr_factorial_in(_x[0]);
            case expr_op_kind::eq:
            case expr_op_kind::ne:
            case expr_op_kind::lt:
            case expr_op_kind::le:
            case expr_op_kind::gt:
            case expr_op_kind::ge:
                return expr_relation_in(_kind, _x[0], _x[1]);
            case expr_op_kind::logical_and: return expr_all_in(_x, 2);
            case expr_op_kind::logical_or:  return expr_any_in(_x, 2);
            case expr_op_kind::logical_not: return expr_not_in(_x[0]);
            case expr_op_kind::pos:
            default:
                break;
        }

        return (+_x[0]);
    }

    template<typename Type>
    Type
    expr_apply_in(
        expr_op_kind             _kind,
        const std::vector<Type>& _x
    )
    {
        return expr_apply_in<Type>(_kind,
                                   _x.data());
    }

    // expr_evaluator_in
    //   function: a function's evaluator in Type.
    template<typename Type>
    expr_evaluator<Type>
    expr_evaluator_in(
        const expr_function& _function
    );

    template<>
    inline expr_evaluator<float>
    expr_evaluator_in<float>(
        const expr_function& _function
    )
    {
        return _function.evaluate_float;
    }

    template<>
    inline expr_evaluator<double>
    expr_evaluator_in<double>(
        const expr_function& _function
    )
    {
        return _function.evaluate_double;
    }

    template<>
    inline expr_evaluator<long double>
    expr_evaluator_in<long double>(
        const expr_function& _function
    )
    {
        return _function.evaluate_long_double;
    }

#if D_INTERNAL_MATH_EXPR_PAIRS
    template<>
    inline expr_evaluator<expr_pair>
    expr_evaluator_in<expr_pair>(
        const expr_function& _function
    )
    {
        return _function.evaluate_pair;
    }
#endif  // D_INTERNAL_MATH_EXPR_PAIRS

NS_END  // internal

// 2.3    As a value
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.3.1
    // The operators
    //   function: an operator of steps 14 to 16 applied to its operands as
    // values, which it takes in their number: value.h's + - * / and -,
    // arithmetic.hpp's ^, mod and !, logic.hpp's relations and logic; + an
    // error or a number itself, and a domain error for what is neither.
    inline value
    expr_apply_value(
        expr_op_kind              _kind,
        const std::vector<value>& _x
    )
    {
        // by kind
        switch (_kind)
        {
            case expr_op_kind::add: return (_x[0] + _x[1]);
            case expr_op_kind::sub: return (_x[0] - _x[1]);
            case expr_op_kind::mul: return (_x[0] * _x[1]);
            case expr_op_kind::div: return (_x[0] / _x[1]);
            case expr_op_kind::mod: return expr_value_mod(_x[0], _x[1]);
            case expr_op_kind::pow: return expr_value_pow(_x[0], _x[1]);
            case expr_op_kind::neg: return (-_x[0]);
            case expr_op_kind::transpose:
                return expr_transpose_value(_x[0]);
            case expr_op_kind::factorial:
                return expr_value_fn(expr_fn::factorial, _x.data(), 1);
            case expr_op_kind::eq:
            case expr_op_kind::ne:
            case expr_op_kind::lt:
            case expr_op_kind::le:
            case expr_op_kind::gt:
            case expr_op_kind::ge:
                return expr_relation_value(_kind, _x[0], _x[1]);
            case expr_op_kind::logical_and:
                return expr_all_value(_x.data(), 2);
            case expr_op_kind::logical_or:
                return expr_any_value(_x.data(), 2);
            case expr_op_kind::logical_not:
                return expr_not_value(_x[0]);
            case expr_op_kind::pos:
            default:
                break;
        }

        // + of a number, a matrix or an error, itself
        if ( (_x[0].is_number())      ||
             (expr_is_matrix(_x[0]))  ||
             (_x[0].kind() == D_MATH_VALUE_ERROR) )
        {
            return _x[0];
        }

        return value(D_MATH_VALUE_ERROR_DOMAIN);
    }

NS_END  // internal

// 2.4    In each type
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.4.1
    // expr_typed
    //   struct: what the typed fold computes with in Type, a floating-point
    // type: the number it carries, Type itself; a number atom, a constant, a
    // bound value and a NaN in it; an operator of steps 14 to 16; a
    // function's evaluator, given the fold's context (S340); and the fold's
    // result of what it carried.
    template<typename Type>
    struct expr_typed
    {
        typedef Type              carrier;
        typedef expr_result<Type> carried;
        typedef expr_result<Type> answer;

        static const bool is_type =
            ( (std::is_same<Type, float>::value)   ||
              (std::is_same<Type, double>::value)  ||
              (std::is_same<Type, long double>::value) );

        static Type
        number(
            const expr_atom& _atom
        )
        {
            return expr_number_in<Type>(_atom);
        }

        static Type
        constant(
            const expr_named_constant& _constant
        )
        {
            return expr_constant_in<Type>(_constant);
        }

        static Type
        bound(
            const value& _value
        )
        {
            return expr_value_in<Type>(_value);
        }

        static Type
        nan()
        {
            return expr_nan_of<Type>::make();
        }

        // whether a condition is true, 1, false, 0, or a NaN, unknown, 2; and
        // what piecewise gives where every one of its is false
        static int
        truth(
            const Type& _x
        )
        {
            return ( (expr_is_nan_of(_x)) ? 2 : ( (_x != Type(0)) ? 1 : 0 ) );
        }

        static Type
        nowhere(
            const expr_context& _context
        )
        {
            static_cast<void>(_context);

            return nan();
        }

        static Type
        apply(
            expr_op_kind             _kind,
            const std::vector<Type>& _x,
            const expr_context&      _context
        )
        {
            static_cast<void>(_context);

            return expr_apply_in<Type>(_kind, _x);
        }

        static Type
        call(
            const expr_function&     _function,
            const std::vector<Type>& _x,
            const expr_context&      _context
        )
        {
            return expr_evaluator_in<Type>(_function)(_x.data(),
                                                      _x.size(),
                                                      _context);
        }

        static answer
        result(
            const carried& _folded
        )
        {
            return _folded;
        }
    };

    // 2.4.2
    // expr_complex_constant_in, expr_complex_evaluator_in
    //   functions: a constant's value in math::complex<Type>, as its entry
    // holds it, and a function's evaluator there.
    template<typename Type>
    math::complex<Type>
    expr_complex_constant_in(
        const expr_named_constant& _constant
    );

    template<>
    inline math::complex<float>
    expr_complex_constant_in<float>(
        const expr_named_constant& _constant
    )
    {
        return _constant.as_complex_float;
    }

    template<>
    inline math::complex<double>
    expr_complex_constant_in<double>(
        const expr_named_constant& _constant
    )
    {
        return _constant.as_complex_double;
    }

    template<>
    inline math::complex<long double>
    expr_complex_constant_in<long double>(
        const expr_named_constant& _constant
    )
    {
        return _constant.as_complex_long_double;
    }

    template<typename Type>
    expr_evaluator<math::complex<Type> >
    expr_complex_evaluator_in(
        const expr_function& _function
    );

    template<>
    inline expr_evaluator<math::complex<float> >
    expr_complex_evaluator_in<float>(
        const expr_function& _function
    )
    {
        return _function.evaluate_complex_float;
    }

    template<>
    inline expr_evaluator<math::complex<double> >
    expr_complex_evaluator_in<double>(
        const expr_function& _function
    )
    {
        return _function.evaluate_complex_double;
    }

    template<>
    inline expr_evaluator<math::complex<long double> >
    expr_complex_evaluator_in<long double>(
        const expr_function& _function
    )
    {
        return _function.evaluate_complex_long_double;
    }

    // 2.4.3
    // expr_operands
    //   class: a call's or an operator's operands in one type, as an array:
    // in the frame up to Frame, by default eight, which every operator and
    // every function but a long min or max takes, else on the heap; so that
    // an operation of the complex fold, which reads its operands' real
    // parts or complex numbers apart, allocates nothing where it needs no
    // more, nor a compiled term's run its variables' (S395).
    template<typename Number,
             std::size_t Frame = 8>
    class expr_operands
    {
    public:
        explicit expr_operands(
            std::size_t _n
        )
            : m_frame(),
              m_heap(),
              m_data(m_frame)
        {
            // past the frame: the heap
            if (_n > Frame)
            {
                m_heap.resize(_n);
                m_data = m_heap.data();
            }
        }

        expr_operands(const expr_operands&)            = delete;
        expr_operands& operator=(const expr_operands&) = delete;

        Number*
        data() D_NOEXCEPT
        {
            return m_data;
        }

        Number&
        operator[](
            std::size_t _i
        ) D_NOEXCEPT
        {
            return m_data[_i];
        }

    private:
        Number              m_frame[Frame];
        std::vector<Number> m_heap;
        Number*             m_data;
    };

    // 2.4.4
    // expr_typed<math::complex<Type> >
    //   struct: the same in math::complex<Type> (S339), where a real number
    // stays real, so that a term whose every number is real has there the
    // bits it has in Type, plus +0i, as the value fold keeps a real number
    // real: a literal rounded once to Type, real; a constant's complex
    // value, real where its imaginary part is +0, im's 0 + 1i not; a bound
    // value's nearest, real where it is a real number, a boolean 1 or 0, and
    // an error, none or a matrix a NaN. An operator of real operands is
    // Type's, but ^ where it gives a NaN of operands that are not, which is
    // then the principal complex power of x + 0i (S272); of a complex
    // operand the face's, a real operand taken as itself (G.5), so
    // complex_number.h's plain names at run time (S336); x' the conjugate
    // (S333); mod and ! of a complex number a NaN; = and != by the parts; <,
    // <=, > and >= of one a NaN; and logic as logic.hpp has it. A function of
    // real arguments is its real evaluator's, but where that gives a NaN of
    // arguments that are not, its principal complex value at x + 0i (S272);
    // where the context asks real results, that NaN, and a real power's, stays
    // (S340); of a complex argument its complex evaluator's, a real number
    // where the function's values are, as abs's and imag's, or a NaN where it
    // has none, exp2, log2, log10, log1p and expm1 among them (S342); and a
    // function of linear algebra of a number the scalar's (S351).
    template<typename Type>
    struct expr_typed<math::complex<Type> >
    {
        typedef math::complex<Type>          number_type;
        typedef expr_complex_carrier<Type>   carrier;
        typedef expr_result<carrier>         carried;
        typedef expr_result<number_type>     answer;

        static const bool is_type =
            ( (std::is_same<Type, float>::value)   ||
              (std::is_same<Type, double>::value)  ||
              (std::is_same<Type, long double>::value) );

        static carrier
        of_real(
            Type _x
        )
        {
            const carrier made = { number_type(_x), true };

            return made;
        }

        static carrier
        of_complex(
            const number_type& _z
        )
        {
            const carrier made = { _z, false };

            return made;
        }

        static carrier
        number(
            const expr_atom& _atom
        )
        {
            // one that is not real, as simplification writes sqrt(-4)
            return ( ( (expr_is_complex(_atom.number)) ||
                       (expr_is_quaternion(_atom.number)) )
                         ? bound(_atom.number)
                         : of_real(expr_number_in<Type>(_atom)) );
        }

        static carrier
        constant(
            const expr_named_constant& _constant
        )
        {
            const number_type z = expr_complex_constant_in<Type>(_constant);

            // an imaginary part of +0: a real constant
            if ( (z.imag() == Type(0)) &&
                 (!std::signbit(z.imag())) )
            {
                return of_real(z.real());
            }

            return of_complex(z);
        }

        static carrier
        bound(
            const value& _value
        )
        {
            number_type z;

            // a complex number: its nearest
            if ( (expr_is_complex(_value)) &&
                 (expr_complex_to(_value, z)) )
            {
                return of_complex(z);
            }

            // a quaternion: the complex number of its w and x, where its jm
            // and km parts are 0, of either sign, and a NaN otherwise
            if (expr_is_quaternion(_value))
            {
                math::quaternion<Type> q(Type(0), Type(0), Type(0), Type(0));

                static_cast<void>(expr_quaternion_to(_value, q));

                return ( ( (q.m_y == Type(0)) &&
                           (q.m_z == Type(0)) )
                             ? of_complex(number_type(q.m_w, q.m_x))
                             : of_complex(expr_nan_of<number_type>::make()) );
            }

            return of_real(expr_value_in<Type>(_value));
        }

        static carrier
        nan()
        {
            return of_real(expr_nan_of<Type>::make());
        }

        // all_real, reals_of, complexes_of
        //   whether each of _n operands is real; their real parts; and each
        // as a complex number, a real one's imaginary part +0, the last two
        // into _out.
        static bool
        all_real(
            const carrier* _x,
            std::size_t    _n
        )
        {
            // each in turn
            for (std::size_t i = 0; i < _n; ++i)
            {
                if (!_x[i].real)
                {
                    return false;
                }
            }

            return true;
        }

        static void
        reals_of(
            const carrier* _x,
            std::size_t    _n,
            Type*          _out
        )
        {
            // each real part
            for (std::size_t i = 0; i < _n; ++i)
            {
                _out[i] = _x[i].z.real();
            }

            return;
        }

        static void
        complexes_of(
            const carrier* _x,
            std::size_t    _n,
            number_type*   _out
        )
        {
            // each complex number
            for (std::size_t i = 0; i < _n; ++i)
            {
                _out[i] = _x[i].z;
            }

            return;
        }

        // nan_of_real
        //   whether a real result is a NaN of _n real operands none of which
        // is one: a function's value outside its real domain.
        static bool
        nan_of_real(
            Type        _result,
            const Type* _x,
            std::size_t _n
        )
        {
            // a NaN given
            for (std::size_t i = 0; i < _n; ++i)
            {
                if (std::isnan(_x[i]))
                {
                    return false;
                }
            }

            return std::isnan(_result);
        }

        // truth_of
        //   a number's truth in Type, as logic.hpp reads it: 0
        // false, a NaN in either part unknown, any other true.
        static Type
        truth_of(
            const carrier& _x
        )
        {
            // unknown, false, true
            if (expr_is_nan_of(_x.z))
            {
                return expr_nan_of<Type>::make();
            }

            return ( (_x.z == number_type(Type(0))) ? Type(0) : Type(1) );
        }

        // truth, nowhere
        //   whether a condition is true, 1, false, 0, or unknown, 2; and what
        // piecewise gives where every one of its is false: a NaN in both
        // parts, or where real results are asked a real one.
        static int
        truth(
            const carrier& _x
        )
        {
            const Type of = truth_of(_x);

            return ( (std::isnan(of)) ? 2 : ( (of != Type(0)) ? 1 : 0 ) );
        }

        static carrier
        nowhere(
            const expr_context& _context
        )
        {
            return ( (_context.real_results)
                         ? nan()
                         : of_complex(expr_nan_of<number_type>::make()) );
        }

        // apply_complex
        //   an operator of _x, of which one at least is complex; each
        // operand's truth read where logic asks it, as it has no effect.
        static carrier
        apply_complex(
            expr_op_kind   _kind,
            const carrier* _x
        )
        {
            const number_type& a = _x[0].z;

            // by kind: a real operand taken as itself
            switch (_kind)
            {
                case expr_op_kind::add:
                    return of_complex( (_x[0].real) ? (a.real() + _x[1].z)
                                     : ( (_x[1].real) ? (a + _x[1].z.real())
                                                      : (a + _x[1].z) ) );
                case expr_op_kind::sub:
                    return of_complex( (_x[0].real) ? (a.real() - _x[1].z)
                                     : ( (_x[1].real) ? (a - _x[1].z.real())
                                                      : (a - _x[1].z) ) );
                case expr_op_kind::mul:
                    return of_complex( (_x[0].real) ? (a.real() * _x[1].z)
                                     : ( (_x[1].real) ? (a * _x[1].z.real())
                                                      : (a * _x[1].z) ) );
                case expr_op_kind::div:
                    return of_complex( (_x[0].real) ? (a.real() / _x[1].z)
                                     : ( (_x[1].real) ? (a / _x[1].z.real())
                                                      : (a / _x[1].z) ) );
                case expr_op_kind::pow:
                    return of_complex(pow(a, _x[1].z));
                case expr_op_kind::neg:
                    return of_complex(-a);
                case expr_op_kind::transpose:
                    return of_complex(conj(a));
                case expr_op_kind::eq:
                    return of_real( (a == _x[1].z) ? Type(1) : Type(0) );
                case expr_op_kind::ne:
                    return of_real( (a != _x[1].z) ? Type(1) : Type(0) );
                case expr_op_kind::logical_and:
                {
                    const Type truths[2] = { truth_of(_x[0]),
                                             truth_of(_x[1]) };

                    return of_real(expr_all_in(truths, 2));
                }
                case expr_op_kind::logical_or:
                {
                    const Type truths[2] = { truth_of(_x[0]),
                                             truth_of(_x[1]) };

                    return of_real(expr_any_in(truths, 2));
                }
                case expr_op_kind::logical_not:
                    return of_real(expr_not_in(truth_of(_x[0])));
                case expr_op_kind::pos:
                    return _x[0];
                case expr_op_kind::mod:
                case expr_op_kind::factorial:
                    return of_complex(expr_nan_of<number_type>::make());
                default:
                    break;
            }

            // an order: none of a complex number
            return nan();
        }

        // apply
        //   an operator of its _n operands _x, where they lie, under
        // _context; and of the fold's vector of them.
        static carrier
        apply(
            expr_op_kind        _kind,
            const carrier*      _x,
            std::size_t         _n,
            const expr_context& _context
        )
        {
            // a complex operand
            if (!all_real(_x, _n))
            {
                return apply_complex(_kind, _x);
            }

            expr_operands<Type> reals(_n);

            reals_of(_x, _n, reals.data());

            const Type result = expr_apply_in<Type>(_kind, reals.data());

            // a real power with no real value: the principal complex one,
            // unless real results are asked (S272, S340)
            if ( (_kind == expr_op_kind::pow)  &&
                 (!_context.real_results)      &&
                 (nan_of_real(result, reals.data(), _n)) )
            {
                return of_complex(pow(_x[0].z, _x[1].z));
            }

            return of_real(result);
        }

        static carrier
        apply(
            expr_op_kind                _kind,
            const std::vector<carrier>& _x,
            const expr_context&         _context
        )
        {
            return apply(_kind, _x.data(), _x.size(), _context);
        }

        // call
        //   a function of its _n arguments _x, where they lie, under
        // _context; and of the fold's vector of them.
        static carrier
        call(
            const expr_function& _function,
            const carrier*       _x,
            std::size_t          _n,
            const expr_context&  _context
        )
        {
            const expr_evaluator<number_type> evaluator =
                expr_complex_evaluator_in<Type>(_function);

            // real arguments: the real value, where there is one, or where
            // real results are asked (S272, S340)
            if (all_real(_x, _n))
            {
                expr_operands<Type> reals(_n);

                reals_of(_x, _n, reals.data());

                const Type result =
                    expr_evaluator_in<Type>(_function)(reals.data(), _n,
                                                       _context);

                if ( (!nan_of_real(result, reals.data(), _n))  ||
                     (_context.real_results)                   ||
                     (evaluator == D_NULLPTR) )
                {
                    return of_real(result);
                }
            }
            else if (evaluator == D_NULLPTR)
            {
                return of_complex(expr_nan_of<number_type>::make());
            }

            expr_operands<number_type> complexes(_n);

            complexes_of(_x, _n, complexes.data());

            const number_type found = evaluator(complexes.data(), _n,
                                                _context);

            return ( (_function.real_valued) ? of_real(found.real())
                                             : of_complex(found) );
        }

        static carrier
        call(
            const expr_function&        _function,
            const std::vector<carrier>& _x,
            const expr_context&         _context
        )
        {
            return call(_function, _x.data(), _x.size(), _context);
        }

        static answer
        result(
            const carried& _folded
        )
        {
            // an error passes
            if (_folded.is_err())
            {
                return err<number_type, expr_error>(_folded.error());
            }

            return ok<number_type, expr_error>(
                ( (_folded.value().real)
                      ? number_type(_folded.value().z.real())
                      : _folded.value().z ));
        }
    };

    // 2.4.5
    // expr_value_application
    //   function: the value of _op of the operands _x, none an error, under
    // _context, as the fold to a value applies it: a literal's matrix
    // (S261), of quaternions too (S386); an element or a row
    // by indexing; a call's evaluator, on the arguments it takes, given
    // _context, which holds its own answer real where _context asks (S340);
    // an operator of the table's, on the operands it takes, its answer real
    // where _context asks (arithmetic.hpp's expr_real_only), as ^ of real
    // operands may stray; and otherwise the error of a node the fold cannot
    // compute.
    inline expr_result<value>
    expr_value_application(
        const expr_context&       _context,
        const expr_op&            _op,
        const std::vector<value>& _x
    )
    {
        // a literal: a vector's or a row's blocks beside one another, a
        // matrix's rows one above another (S261)
        if (_op.kind == expr_op_kind::matrix)
        {
            return ok<value, expr_error>(expr_matrix_stacked(_x));
        }

        if (expr_is_literal(_op.kind))
        {
            return ok<value, expr_error>(expr_matrix_beside(_x));
        }

        // indexing: an element or a row of the matrix
        if (_op.kind == expr_op_kind::index)
        {
            return ( expr_index_takes(_x.size())
                         ? ok<value, expr_error>(expr_matrix_index(_x))
                         : err<value, expr_error>(
                               expr_index_error(_x.size())) );
        }

        // a call: its function's evaluator, on the arguments it takes
        if (_op.kind == expr_op_kind::call)
        {
            const expr_result<const expr_function*> function =
                expr_function_of(_op, _x.size());

            if (function.is_err())
            {
                return err<value, expr_error>(function.error());
            }

            return ok<value, expr_error>(
                function.value()->evaluate_value(_x.data(),
                                                 _x.size(),
                                                 _context));
        }

        // an operator of the table's, on the operands it takes
        if (expr_takes(_op.kind,
                       _x.size()))
        {
            return ok<value, expr_error>(
                expr_real_only(_context,
                               _x.data(),
                               _x.size(),
                               expr_apply_value(_op.kind, _x)));
        }

        return err<value, expr_error>(expr_fold_error(_op,
                                                      _x.size()));
    }

NS_END  // internal

// 2.5    The calls that bind
//------------------------------------------------------------------------------
NS_INTERNAL

    struct expr_program_note;

    // 2.5.1
    // expr_bound_in, expr_call_error
    //   functions: a binding call's value in Type (binder.hpp), its body
    // compiled and run at each index or point: program.hpp's, which this
    // header includes at its end, as each reads the other; and the error of a
    // call that has no value, of _status, _what said of it.
    template<typename Type>
    typename expr_typed<Type>::carried
    expr_bound_in(
        const expr_result<expr_bound>& _bound,
        const expr_bindings&           _bindings,
        const expr_context&            _context,
        expr_program_note*             _note = D_NULLPTR
    );

    inline expr_error
    expr_call_error(
        expr_binding       _binding,
        const std::string& _variable,
        expr_status        _status,
        const std::string& _what
    )
    {
        static const char* const names[] = { "", "sum", "product", "series",
                                             "limit", "taylor", "integral" };

        return expr_error(_status,
                          expr_no_offset,
                          std::string(names[static_cast<int>(_binding)]) +
                              " over " + _variable + ": " + _what);
    }

    // 2.5.2
    // expr_index_value
    //   function: whether _x is a whole number a dj_math_imax holds, exact or
    // of a floating kind, written to _index.
    inline bool
    expr_index_value(
        const value&  _x,
        dj_math_imax& _index
    )
    {
        long double nearest = 0.0L;

        return ( (_x.is_exact()) ? _x.to(_index)
                                 : ( (_x.to(nearest)) &&
                                     (expr_index_in(nearest, _index)) ) );
    }

    // 2.5.3
    // expr_running_value
    //   struct: a sum of values as it runs: exact while its terms are, and of
    // any kind + takes, a matrix or a quaternion among them; and where
    // compensated is set, each addition of two real numbers not both exact
    // keeps its rounding error, the sum and its error two numbers, as
    // expr_compensated's are.
    struct expr_running_value
    {
        value sum;
        value error;
        bool  compensated;
        bool  begun;

        explicit expr_running_value(
            bool _compensated
        )
            : sum(0),
              error(0),
              compensated(_compensated),
              begun(false)
        {}

        void
        add(
            const value& _term
        )
        {
            // the first term: itself, of its own kind
            if (!begun)
            {
                sum   = _term;
                begun = true;

                return;
            }

            value       next = sum + _term;
            long double a    = 0.0L;
            long double b    = 0.0L;
            long double c    = 0.0L;

            // the error of an inexact addition, and what it adds to the sum
            if ( (compensated)                      &&
                 (!next.is_exact())                 &&
                 (expr_complex_real_number(sum))    &&
                 (expr_complex_real_number(_term))  &&
                 (sum.to(a))                        &&
                 (_term.to(b))                      &&
                 (next.to(c))                       &&
                 (std::fabs(c) <=
                      (std::numeric_limits<long double>::max)()) )
            {
                const value lost = error +
                                   ( (std::fabs(a) >= std::fabs(b))
                                         ? (sum - next) + _term
                                         : (_term - next) + sum );
                const value both = next + lost;

                error = lost - (both - next);
                next  = both;
            }

            sum = next;

            return;
        }

        value
        total() const
        {
            long double lost = 0.0L;

            // nothing lost, or a sum past every number
            return ( ( (error.to(lost)) && (lost != 0.0L) ) ? sum + error
                                                            : sum );
        }
    };

    // 2.5.4
    // expr_no_value
    //   function: the value of a binding call that has none: a domain error.
    inline value
    expr_no_value()
    {
        return value(D_MATH_VALUE_ERROR_DOMAIN);
    }

    // 2.5.5
    // expr_series_exact
    //   function: whether an infinite series' sum is a rational number, and
    // if so it: series_exact.hpp's, which this header includes at its end.
    inline bool
    expr_series_exact(
        const expr_term&     _body,
        const std::string&   _index,
        dj_math_imax         _from,
        const expr_bindings& _bindings,
        value&               _out
    );

    // expr_integral_exact
    //   function: an integral from one term to another by an antiderivative, or
    // why there is none: antiderivative.hpp's, which this header includes at
    // its end.
    inline expr_result<expr_term>
    expr_integral_exact(
        const expr_term&                   _term,
        const std::string&                 _variable,
        const expr_term&                   _from,
        const expr_term&                   _to,
        const expr_declarations&           _declared,
        const expr_antiderivative_options& _options
    );

    // expr_folded_value
    //   function: _term's value by the fold, each operation a value's, whatever
    // precision _context asks for: what a value is made of.
    D_MATH_EXPR_FN expr_result<value>
    expr_folded_value(
        const expr_term&     _term,
        const expr_bindings& _bindings,
        const expr_context&  _context
    );

    // 2.5.6
    // expr_value_branches
    //   function: piecewise's arguments _x as a value, as expr_typed_branches
    // has them in a type: a condition that is an error passes, and one that is
    // no boolean is a domain error, as is piecewise where every condition is
    // false.
    inline expr_result<value>
    expr_value_branches(
        const std::vector<expr_term>& _x,
        const expr_bindings&          _bindings,
        const expr_context&           _context
    );

    // 2.5.7
    // expr_bound_value
    //   function: a binding call as a value, its other variables _bindings': a
    // sum or a product of its body's values, folded at each index, exact where
    // they are; a series, or a sum to infinity, exact where series_exact.hpp
    // knows its sum and _context asks for it; and any other, or a limit, in
    // long double, as a function's value of exact arguments is, or its complex
    // number. The body's error first, as an expr_error, found by one fold of
    // it at 0; then the bounds'. A domain error, or where _context asks for it
    // an expr_error, where a bound is no whole number, a sum has more terms
    // than _context allows, or a series, a limit or an integral does not
    // converge.
    inline expr_result<value>
    expr_bound_value(
        const expr_result<expr_bound>& _bound,
        const expr_bindings&           _bindings,
        const expr_context&            _context
    );

NS_END  // internal


//==============================================================================
// 3.  THE FOLDS
//==============================================================================
// Each is one fold of parse/expression's over the term, its carrier the
// answer of a step: an operand's error passes, the first, and an operator
// is applied only to the operands it takes, a function only to the
// arguments it takes.

// 3.1    In a floating-point type
//------------------------------------------------------------------------------
NS_INTERNAL

    // expr_typed_leaf, expr_typed_application
    //   functions: the fold in Type of a leaf, a number, a constant or a
    // variable _bindings gives; and of an application of _op to its
    // operands' answers under _context: an operand's error passes; a
    // literal, which has no value in a type, bad_shape; indexing a NaN, as
    // no operand is a matrix; a call its function's evaluator, on the
    // arguments it takes; an operator of the table's, on the operands it
    // takes; and otherwise the error of a node the fold cannot compute.
    template<typename Type>
    typename expr_typed<Type>::carried
    expr_typed_leaf(
        const expr_bindings& _bindings,
        const expr_atom&     _atom
    )
    {
        using typed   = expr_typed<Type>;
        using carrier = typename typed::carrier;

        // by kind
        if (_atom.kind == expr_atom_kind::number)
        {
            return ok<carrier, expr_error>(typed::number(_atom));
        }

        if (_atom.kind == expr_atom_kind::constant)
        {
            const expr_result<const expr_named_constant*> constant =
                expr_constant_of(_atom.text);

            // a name of no constant
            if (constant.is_err())
            {
                return err<carrier, expr_error>(constant.error());
            }

            return ok<carrier, expr_error>(
                typed::constant(*constant.value()));
        }

        const value* bound = _bindings.find(_atom.text);

        // a variable no binding gives a value
        if (bound == D_NULLPTR)
        {
            return err<carrier, expr_error>(expr_unbound(_atom.text));
        }

        return ok<carrier, expr_error>(typed::bound(*bound));
    }

    template<typename Type>
    typename expr_typed<Type>::carried
    expr_typed_application(
        const expr_context&                                    _context,
        const expr_op&                                         _op,
        const std::vector<typename expr_typed<Type>::carried>& _operands
    )
    {
        using typed   = expr_typed<Type>;
        using carrier = typename typed::carrier;

        std::vector<carrier> x;

        // an operand's error passes
        for (std::size_t i = 0; i < _operands.size(); ++i)
        {
            if (_operands[i].is_err())
            {
                return _operands[i];
            }

            x.push_back(_operands[i].value());
        }

        // a literal: no value in a type
        if (expr_is_literal(_op.kind))
        {
            return err<carrier, expr_error>(expr_literal_error());
        }

        // indexing: in a type no operand is a matrix, so a NaN
        if (_op.kind == expr_op_kind::index)
        {
            return ( expr_index_takes(x.size())
                         ? ok<carrier, expr_error>(typed::nan())
                         : err<carrier, expr_error>(
                               expr_index_error(x.size())) );
        }

        // a call: its function's evaluator, on the arguments it takes
        if (_op.kind == expr_op_kind::call)
        {
            const expr_result<const expr_function*> function =
                expr_function_of(_op, x.size());

            if (function.is_err())
            {
                return err<carrier, expr_error>(function.error());
            }

            return ok<carrier, expr_error>(typed::call(*function.value(),
                                                       x,
                                                       _context));
        }

        // an operator of the table's, on the operands it takes
        if (expr_takes(_op.kind,
                       x.size()))
        {
            return ok<carrier, expr_error>(typed::apply(_op.kind,
                                                        x,
                                                        _context));
        }

        return err<carrier, expr_error>(expr_fold_error(_op,
                                                        x.size()));
    }

    // expr_operation_error
    //   function: whether the operation _op of _count operands has an error
    // whatever they are, with _typed in a type: that written to _error.
    inline bool
    expr_operation_error(
        const expr_op& _op,
        std::size_t    _count,
        bool           _typed,
        expr_error&    _error
    )
    {
        if ( (_typed) && (expr_is_literal(_op.kind)) )
        {
            _error = expr_literal_error();

            return true;
        }

        if (_op.kind == expr_op_kind::index)
        {
            _error = ( (expr_index_takes(_count))
                           ? _error
                           : expr_index_error(_count) );

            return !expr_index_takes(_count);
        }

        if (_op.kind == expr_op_kind::call)
        {
            const expr_result<const expr_function*> function =
                expr_function_of(_op, _count);

            _error = ( (function.is_err()) ? function.error() : _error );

            return function.is_err();
        }

        if ( (expr_is_literal(_op.kind)) || (expr_takes(_op.kind, _count)) )
        {
            return false;
        }

        _error = expr_fold_error(_op, _count);

        return true;
    }

    // expr_unfolded_error
    //   function: whether _term, a part a fold does not compute, as a branch of
    // piecewise not taken, has an error the fold would find before computing
    // it, the first of them, written to _error: a name of no function or
    // constant, a number of operands or arguments one does not take, a call
    // that binds badly, a variable _bindings do not give, and with _typed a
    // literal, which has no value in a type. So a term's errors do not depend
    // on its branches' conditions.
    inline bool
    expr_unfolded_error(
        const expr_term&     _term,
        const expr_bindings& _bindings,
        bool                 _typed,
        expr_error&          _error
    )
    {
        // a leaf
        if (!expr_is_application(_term))
        {
            const expr_atom& atom = expr_atom_of(_term);

            if (atom.kind == expr_atom_kind::constant)
            {
                const expr_result<const expr_named_constant*> constant =
                    expr_constant_of(atom.text);

                _error = ( (constant.is_err()) ? constant.error() : _error );

                return constant.is_err();
            }

            if ( (atom.kind != expr_atom_kind::variable) ||
                 (_bindings.find(atom.text) != D_NULLPTR) )
            {
                return false;
            }

            _error = expr_unbound(atom.text);

            return true;
        }

        const expr_op&         op     = expr_op_of(_term);
        std::vector<expr_term> parts  = expr_operands_of(_term);
        const std::size_t      count  = parts.size();
        expr_bindings          inside = _bindings;

        // a call that binds: its body, its own variable known, and its bounds
        if (expr_binding_of(op) != expr_binding::none)
        {
            const expr_result<expr_bound> bound = expr_bound_of(_term);

            if (bound.is_err())
            {
                _error = bound.error();

                return true;
            }

            if (bound.value().binding == expr_binding::taylor)
            {
                _error = expr_error(expr_status::not_expanded,
                                    expr_no_offset,
                                    "taylor is written out by expr_expand "
                                    "before a fold");

                return true;
            }

            inside.at(bound.value().variable, value(0));

            if (expr_unfolded_error(bound.value().body, inside, _typed,
                                    _error))
            {
                return true;
            }

            parts = bound.value().bounds;
        }

        for (std::size_t i = 0; i < parts.size(); ++i)
        {
            if (expr_unfolded_error(parts[i], _bindings, _typed, _error))
            {
                return true;
            }
        }

        if (expr_binding_of(op) != expr_binding::none)
        {
            return false;
        }

        return expr_operation_error(op, count, _typed, _error);
    }

    // expr_carried_in, expr_typed_branches
    //   functions: the fold in Type of a term, the number it carries; and of
    // piecewise's arguments _x: each condition in turn till one is true or
    // unknown, a NaN, which is then its value; the value of the true one's
    // branch; and no other branch computed, only asked for its error.
    template<typename Type>
    typename expr_typed<Type>::carried
    expr_carried_in(
        const expr_term&     _term,
        const expr_bindings& _bindings,
        const expr_context&  _context
    );

    template<typename Type>
    typename expr_typed<Type>::carried
    expr_typed_branches(
        const std::vector<expr_term>& _x,
        const expr_bindings&          _bindings,
        const expr_context&           _context
    )
    {
        typedef expr_typed<Type>        typed;
        typedef typename typed::carrier carrier;
        typedef typename typed::carried carried;

        carried     answer = ok<carrier, expr_error>(typed::nowhere(_context));
        bool        taken  = false;
        bool        holds  = false;
        expr_error  error;

        for (std::size_t i = 0; i < _x.size(); ++i)
        {
            const bool condition = ( (i % 2 == 0) && (i + 1 < _x.size()) );

            // a branch not taken, or a condition after one that is
            if ( (taken) || ( (!condition) && (i % 2 == 1) && (!holds) ) )
            {
                if (expr_unfolded_error(_x[i], _bindings, true, error))
                {
                    return err<carrier, expr_error>(error);
                }

                continue;
            }

            const carried found = expr_carried_in<Type>(_x[i], _bindings,
                                                        _context);

            if (found.is_err())
            {
                return found;
            }

            // a condition, or the branch it or the otherwise takes
            if (condition)
            {
                const int truth = typed::truth(found.value());

                holds  = (truth == 1);
                taken  = (truth == 2);
                answer = ( (taken) ? found : answer );
            }
            else
            {
                taken  = true;
                answer = found;
            }
        }

        return answer;
    }

    // expr_finer_in
    //   function: _term's value in Type, computed in the precision _context
    // asks for: compiled and run once, by program_precision.hpp.
    template<typename Type>
    expr_result<Type>
    expr_finer_in(
        const expr_term&     _term,
        const expr_bindings& _bindings,
        const expr_context&  _context
    );

    // 3.1.1
    // expr_evaluate_as
    //   function: 1.2.3's, defined.
    template<typename Type>
    expr_result<Type>
    expr_evaluate_as(
        const expr_term&     _term,
        const expr_bindings& _bindings,
        const expr_context&  _context
    )
    {
        // no term: a term made by default
        if (_term.empty())
        {
            return err<Type, expr_error>(expr_no_term());
        }

        if (_context.precision != expr_working_precision::own)
        {
            return expr_finer_in<Type>(_term, _bindings, _context);
        }

        return expr_typed<Type>::result(
            expr_carried_in<Type>(_term, _bindings, _context));
    }

    // expr_carried_in
    //   function: 3.1's, defined once what it calls is.
    template<typename Type>
    typename expr_typed<Type>::carried
    expr_carried_in(
        const expr_term&     _term,
        const expr_bindings& _bindings,
        const expr_context&  _context
    )
    {
        typedef typename expr_typed<Type>::carried answer;

        return expr_fold<answer>(
            _term,
            // a leaf: a number, a constant, or a bound variable
            [&_bindings](const expr_atom& _atom) -> answer
            {
                return expr_typed_leaf<Type>(_bindings,
                                             _atom);
            },
            // an application: its operands' first error, or the operation
            [&_context](const expr_op&             _op,
                        const std::vector<answer>& _operands) -> answer
            {
                return expr_typed_application<Type>(_context,
                                                    _op,
                                                    _operands);
            },
            // a call that binds a variable: compiled, and run
            [&_bindings, &_context](const expr_term&               _call,
                                    const expr_result<expr_bound>& _bound)
                -> answer
            {
                static_cast<void>(_call);

                return expr_bound_in<Type>(_bound,
                                           _bindings,
                                           _context);
            },
            // piecewise: the branch taken
            [&_bindings, &_context](const std::vector<expr_term>& _x)
                -> answer
            {
                return expr_typed_branches<Type>(_x,
                                                 _bindings,
                                                 _context);
            });
    }

NS_END  // internal

// 3.2    As a value
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.2.1
    // expr_finer_value
    //   function: _found, _term's value, a real number rounded in Type,
    // computed again in the precision _context asks for, where that has a
    // finite one (program_precision.hpp).
    template<typename Type>
    expr_result<value>
    expr_finer_value(
        const expr_term&     _term,
        const expr_bindings& _bindings,
        const expr_context&  _context,
        const value&         _found
    );

NS_END  // internal

// 3.2.2
// expr_evaluate
//   function: 1.3.1's, defined.
D_NODISCARD D_MATH_EXPR_FN expr_result<value>
expr_evaluate(
    const expr_term&     _term,
    const expr_bindings& _bindings,
    const expr_context&  _context
)
{
    const expr_result<value> found = internal::expr_folded_value(
        _term, _bindings, _context);

    if ( (found.is_err()) ||
         (_context.precision == expr_working_precision::own) )
    {
        return found;
    }

    // a real number that is rounded: again, in the type it is in
    switch (found.value().kind())
    {
        case D_MATH_VALUE_FLOAT:
            return internal::expr_finer_value<float>(
                _term, _bindings, _context, found.value());
        case D_MATH_VALUE_DOUBLE:
            return internal::expr_finer_value<double>(
                _term, _bindings, _context, found.value());
        case D_MATH_VALUE_LONG_DOUBLE:
            return internal::expr_finer_value<long double>(
                _term, _bindings, _context, found.value());
        default:
            break;
    }

    return found;
}

NS_INTERNAL

    // expr_folded_value
    //   function: 2.5.5's, defined.
    D_MATH_EXPR_FN expr_result<value>
    expr_folded_value(
        const expr_term&     _term,
        const expr_bindings& _bindings,
        const expr_context&  _context
    )
    {
        using answer = expr_result<value>;

        // no term: a term made by default
        if (_term.empty())
        {
            return err<value, expr_error>(expr_no_term());
        }

        return expr_fold<answer>(
            _term,
            // a leaf: a number, a constant, or a bound variable
            [&_bindings](const expr_atom& _atom) -> answer
            {
                // by kind
                if (_atom.kind == expr_atom_kind::number)
                {
                    return ok<value, expr_error>(_atom.number);
                }

                if (_atom.kind == expr_atom_kind::constant)
                {
                    const expr_result<const expr_named_constant*> constant =
                        expr_constant_of(_atom.text);

                    // a name of no constant
                    if (constant.is_err())
                    {
                        return err<value, expr_error>(constant.error());
                    }

                    return ok<value, expr_error>(constant.value()->as_value);
                }

                const value* bound = _bindings.find(_atom.text);

                // a variable no binding gives a value
                if (bound == D_NULLPTR)
                {
                    return err<value, expr_error>(
                        expr_unbound(_atom.text));
                }

                return ok<value, expr_error>(*bound);
            },
            // an application: its operands' first error, or the operation
            [&_context](const expr_op&             _op,
                        const std::vector<answer>& _operands) -> answer
            {
                std::vector<value> values;

                // an operand's error passes
                for (std::size_t i = 0; i < _operands.size(); ++i)
                {
                    if (_operands[i].is_err())
                    {
                        return _operands[i];
                    }

                    values.push_back(_operands[i].value());
                }

                return expr_value_application(_context,
                                                        _op,
                                                        values);
            },
            // a call that binds a variable
            [&_bindings, &_context](const expr_term&               _call,
                                    const expr_result<expr_bound>& _bound)
                -> answer
            {
                static_cast<void>(_call);

                return expr_bound_value(_bound,
                                                  _bindings,
                                                  _context);
            },
            // piecewise: the branch taken
            [&_bindings, &_context](const std::vector<expr_term>& _x) -> answer
            {
                return expr_value_branches(_x,
                                                     _bindings,
                                                     _context);
            });
    }

    // expr_value_branches
    //   function: 2.5.6's, defined once the fold it calls is.
    inline expr_result<value>
    expr_value_branches(
        const std::vector<expr_term>& _x,
        const expr_bindings&          _bindings,
        const expr_context&           _context
    )
    {
        value      answer(D_MATH_VALUE_ERROR_DOMAIN);
        bool       taken = false;
        bool       holds = false;
        expr_error error;

        for (std::size_t i = 0; i < _x.size(); ++i)
        {
            const bool condition = ( (i % 2 == 0) && (i + 1 < _x.size()) );

            // a branch not taken, or a condition after one that is
            if ( (taken) || ( (!condition) && (i % 2 == 1) && (!holds) ) )
            {
                if (expr_unfolded_error(_x[i], _bindings, false, error))
                {
                    return err<value, expr_error>(error);
                }

                continue;
            }

            const expr_result<value> found = expr_folded_value(_x[i], _bindings,
                                                               _context);

            if (found.is_err())
            {
                return found;
            }

            // the branch a condition or the otherwise takes
            if (!condition)
            {
                taken  = true;
                answer = found.value();

                continue;
            }

            // a condition: an error passes, and no boolean is one
            if (!found.value().to(holds))
            {
                taken  = true;
                answer = ( (found.value().kind() == D_MATH_VALUE_ERROR)
                               ? found.value()
                               : answer );
            }
        }

        return ok<value, expr_error>(answer);
    }

    // expr_failed_value
    //   function: a binding call as a value that has none: a domain error, or
    // where _context asks for it the call's error.
    inline expr_result<value>
    expr_failed_value(
        const expr_bound&   _bound,
        const expr_context& _context,
        expr_status         _status,
        const std::string&  _what
    )
    {
        return ( (_context.failures == expr_failure::error)
                     ? err<value, expr_error>(
                           expr_call_error(_bound.binding,
                                           _bound.variable,
                                           _status,
                                           _what))
                     : ok<value, expr_error>(expr_no_value()) );
    }

    // expr_exact_series_value
    //   function: whether _bound is a series, or a sum to infinity, whose
    // first index is a whole number and whose sum series_exact.hpp knows,
    // written to _out.
    inline bool
    expr_exact_series_value(
        const expr_result<expr_bound>& _bound,
        const expr_bindings&           _bindings,
        const expr_context&            _context,
        value&                         _out
    )
    {
        dj_math_imax first = 0;

        if ( (_bound.is_err())                                 ||
             ( (_bound.value().binding != expr_binding::sum) &&
               (_bound.value().binding != expr_binding::series) ) )
        {
            return false;
        }

        const expr_bound&        bound = _bound.value();
        const expr_result<value> from  = expr_folded_value(bound.bounds[0],
                                                           _bindings,
                                                           _context);

        return ( (from.is_ok())                           &&
                 (expr_index_value(from.value(), first))  &&
                 (expr_series_exact(bound.body,
                                    bound.variable,
                                    first,
                                    _bindings,
                                    _out)) );
    }

    // expr_limit_value
    //   function: the value of a limit found by the rules, _term, which does
    // not read _variable, the limit's: where it is a finite long double, by
    // _term's own in pairs of doubles, where the options ask for them, so that
    // what cancels in it costs none of its digits.
    inline expr_result<value>
    expr_limit_value(
        const expr_term&     _term,
        const std::string&   _variable,
        const expr_bindings& _bindings,
        const expr_context&  _context
    )
    {
        typedef math::complex<long double> number;

        const expr_result<value> found = expr_folded_value(_term, _bindings,
                                                           _context);
        long double              x     = 0.0L;

        if ( (found.is_err())                     ||
             (!expr_is_application(_term))        ||
             (_context.limits.precision !=
                  expr_working_precision::pairs)  ||
             (found.value().is_exact())           ||
             (!found.value().to(x))               ||
             (!std::isfinite(x)) )
        {
            return found;
        }

        // the limit at 0 of what reads no variable: it, where it is
        expr_bound   bound;
        expr_context context = _context;

        bound.binding         = expr_binding::limit;
        bound.body            = _term;
        bound.variable        = _variable;
        bound.bounds.push_back(expr_number(value(0)));
        context.limits.method = expr_limit_method::symbolic;

        const typename expr_typed<number>::carried again =
            expr_bound_in<number>(ok<expr_bound, expr_error>(bound), _bindings,
                                  context);

        return ( ( (again.is_ok())       &&
                   (again.value().real)  &&
                   (std::isfinite(again.value().z.real())) )
                     ? ok<value, expr_error>(value(again.value().z.real()))
                     : found );
    }

    // expr_ruled_value
    //   function: whether the limit _bound has a value by the rules
    // (limit_exact.hpp), or has none by them, the term's other variables the
    // values _bindings give them; and so its value, or its failure, in _out.
    inline bool
    expr_ruled_value(
        const expr_bound&     _bound,
        const expr_bindings&  _bindings,
        const expr_context&   _context,
        expr_result<value>&   _out
    )
    {
        typedef expr_limit_reached reached;

        std::vector<std::string> read;
        expr_bound               bound   = _bound;
        expr_limit_options       options = _context.limits;

        options.side = ( (_bound.sided) ? _bound.side : options.side );
        expr_read_variables(_bound.body, read);
        expr_read_variables(_bound.bounds[0], read);

        // each variable's value in its place
        for (std::size_t i = 0; i < read.size(); ++i)
        {
            const value* given = _bindings.find(read[i]);

            if (given == D_NULLPTR)
            {
                continue;
            }

            bound.bounds[0] = expr_substitute(bound.bounds[0], read[i],
                                              expr_number(*given));

            if (read[i] != bound.variable)
            {
                bound.body = expr_substitute(bound.body, read[i],
                                             expr_number(*given));
            }
        }

        const expr_limit_found found =
            expr_limit_exact(bound.body, bound.variable, bound.bounds[0],
                             options, expr_declarations());
        const long double      inf   =
            std::numeric_limits<long double>::infinity();

        // by what the rules say
        switch (found.reached)
        {
            case reached::finite:
                _out = expr_limit_value(found.term, bound.variable, _bindings,
                                        _context);

                return true;
            case reached::above:
            case reached::below:
                _out = ok<value, expr_error>(
                    value( (found.reached == reached::above) ? inf : -inf ));

                return true;
            case reached::nowhere:
                _out = expr_failed_value(_bound, _context,
                                         expr_status::no_convergence,
                                         "the limits from below and above "
                                         "differ");

                return true;
            case reached::unknown:
            default:
                break;
        }

        if (options.method != expr_limit_method::symbolic)
        {
            return false;
        }

        _out = expr_failed_value(_bound, _context,
                                 expr_status::no_closed_form,
                                 "a limit the rules do not know");

        return true;
    }

    // expr_is_near_ratio
    //   function: whether _x is a fraction whose denominator is 10000 at most,
    // to within 1e-13 of the greater of it and 1/100: by its continued
    // fraction.
    inline bool
    expr_is_near_ratio(
        long double _x
    )
    {
        const long double size   = std::fabs(_x);
        const long double near_by =
            1.0e-13L * ( (size > 0.01L) ? size : 0.01L );
        long double       num[2] = { 1.0L, std::floor(size) };
        long double       den[2] = { 0.0L, 1.0L };
        long double       rest   = size - num[1];

        if (!(size < 1.0e15L))
        {
            return false;
        }

        while ( (std::fabs(size - (num[1] / den[1])) > near_by) &&
                (rest > 0.0L) )
        {
            const long double next     = 1.0L / rest;
            const long double whole    = std::floor(next);
            const long double above[2] = { (whole * num[1]) + num[0],
                                           (whole * den[1]) + den[0] };

            if (above[1] > 10000.0L)
            {
                return false;
            }

            num[0] = num[1];
            num[1] = above[0];
            den[0] = den[1];
            den[1] = above[1];
            rest   = next - whole;
        }

        return (std::fabs(size - (num[1] / den[1])) <= near_by);
    }

    // expr_exact_integral_value
    //   function: whether the integral _bound, _x where it is computed, is a
    // rational number by an antiderivative, its other variables the exact
    // values _bindings give them; and it, to _out.
    inline bool
    expr_exact_integral_value(
        const expr_bound&    _bound,
        const expr_bindings& _bindings,
        const expr_context&  _context,
        long double          _x,
        value&               _out
    )
    {
        std::vector<std::string>    read;
        expr_term                   parts[3] = { _bound.body, _bound.bounds[0],
                                                 _bound.bounds[1] };
        expr_antiderivative_options rules;

        rules.generic = expr_generic::refused;
        rules.steps   = _context.integrals.exact_steps;

        if (!expr_is_near_ratio(_x))
        {
            return false;
        }

        // each variable's value in its place
        for (int i = 0; i < 3; ++i)
        {
            read.clear();
            expr_read_variables(parts[i], read);

            for (std::size_t j = 0; j < read.size(); ++j)
            {
                const value* given = _bindings.find(read[j]);

                if ( (i == 0) && (read[j] == _bound.variable) )
                {
                    continue;
                }

                if ( (given == D_NULLPTR) || (!given->is_exact()) )
                {
                    return false;
                }

                parts[i] = expr_substitute(parts[i], read[j],
                                           expr_number(*given));
            }
        }

        const expr_result<expr_term> found = expr_integral_exact(
            parts[0], _bound.variable, parts[1], parts[2],
            expr_declarations(), rules);
        long double                  x     = 0.0L;

        if ( (found.is_err()) || (!expr_is_number(found.value())) ||
             (!expr_atom_of(found.value()).number.is_exact()) )
        {
            return false;
        }

        _out = expr_atom_of(found.value()).number;

        return ( (_out.to(x)) &&
                 (std::fabs(x - _x) <=
                      1.0e-9L * ( (std::fabs(x) > 1.0L) ? std::fabs(x)
                                                        : 1.0L )) );
    }

    // expr_infinite_value
    //   function: a series, a limit or an integral, or a sum to infinity, as a
    // value: a series' rational sum, or an integral's rational value, where
    // _context asks for it and it is known; a limit by the rules, where
    // _context asks them and they know; and otherwise a long double, or a
    // complex number of them, computed there.
    inline expr_result<value>
    expr_infinite_value(
        const expr_result<expr_bound>& _bound,
        const expr_bindings&           _bindings,
        const expr_context&            _context
    )
    {
        typedef math::complex<long double> number;

        value        exact;
        expr_context context = _context;

        if ( (_context.series.exact) &&
             (expr_exact_series_value(_bound, _bindings, _context, exact)) )
        {
            return ok<value, expr_error>(exact);
        }

        // a limit by the rules, once each part of it is known to be sound
        if ( (_bound.is_ok())                                 &&
             (_bound.value().binding == expr_binding::limit)  &&
             (_context.limits.method != expr_limit_method::numeric) )
        {
            expr_result<value> ruled  = ok<value, expr_error>(exact);
            expr_error         error;

            if (expr_unfolded_error(expr_bound_term(_bound.value()),
                                    _bindings, true, error))
            {
                return err<value, expr_error>(error);
            }

            if (expr_ruled_value(_bound.value(), _bindings, _context, ruled))
            {
                return ruled;
            }

            context.limits.method = expr_limit_method::numeric;
        }

        const typename expr_typed<number>::carried found =
            expr_bound_in<number>(_bound, _bindings, context);

        if (found.is_err())
        {
            return err<value, expr_error>(found.error());
        }

        const number z = found.value().z;

#if D_CFG_MATH_EXPR_QUADRATURE_EXACT
        // an integral that is a rational number
        if ( (_context.integrals.exact)                          &&
             (_bound.is_ok())                                    &&
             (_bound.value().binding == expr_binding::integral)  &&
             (found.value().real)                                &&
             (std::isfinite(z.real()))                           &&
             (expr_exact_integral_value(_bound.value(), _bindings, _context,
                                        z.real(), exact)) )
        {
            return ok<value, expr_error>(exact);
        }
#endif  // D_CFG_MATH_EXPR_QUADRATURE_EXACT

        return ok<value, expr_error>(
            (expr_is_nan_of(z))
                ? expr_no_value()
                : ( (found.value().real) ? value(z.real())
                                         : expr_complex_of(z) ));
    }

    // expr_finite_value
    //   function: a sum or a product, _bound, as a value, its bounds'
    // values _at: its body folded at each index.
    inline expr_result<value>
    expr_finite_value(
        const expr_bound&    _bound,
        const value*         _at,
        const expr_bindings& _bindings,
        const expr_context&  _context
    )
    {
        const bool    sums   = (_bound.binding == expr_binding::sum);
        dj_math_imax  first  = 0;
        dj_math_imax  last   = 0;
        expr_bindings inside = _bindings;
        value         product(1);

        // a bound that is no index, or too many terms
        if ( (!expr_index_value(_at[0], first)) ||
             (!expr_index_value(_at[1], last)) )
        {
            return expr_failed_value(_bound,
                                     _context,
                                     expr_status::bad_bound,
                                     "a bound that is no whole number");
        }

        if ( (_context.most_terms != 0)  &&
             (last >= first)             &&
             (static_cast<dj_math_umax>(last) -
                  static_cast<dj_math_umax>(first) >=
                  _context.most_terms) )
        {
            return expr_failed_value(_bound,
                                     _context,
                                     expr_status::too_many_terms,
                                     "more than " +
                                         std::to_string(
                                             _context.most_terms) +
                                         " terms");
        }

        expr_running_value sum(_context.sums.summation ==
                                   expr_summation::compensated);

        // each index, the last checked before it is passed
        for (dj_math_imax k = first; first <= last; ++k)
        {
            inside.at(_bound.variable, value(k));

            const expr_result<value> found = expr_folded_value(_bound.body,
                                                               inside,
                                                               _context);

            if (found.is_err())
            {
                return found;
            }

            if (sums)
            {
                sum.add(found.value());
            }
            else
            {
                product = ( (k == first) ? found.value()
                                         : product * found.value() );
            }

            if (k == last)
            {
                break;
            }
        }

        product = ( (sums) ? sum.total() : product );

        // one of real numbers that is not exact, in pairs where they are
        // asked for
        if ( (_context.sums.summation == expr_summation::pairs)  &&
             (!product.is_exact())                               &&
             (expr_complex_real_number(product)) )
        {
            const expr_result<long double> found =
                expr_bound_in<long double>(
                    ok<expr_bound, expr_error>(_bound), _bindings, _context);

            return ( (found.is_ok())
                         ? ok<value, expr_error>(value(found.value()))
                         : ok<value, expr_error>(product) );
        }

        return ok<value, expr_error>(product);
    }

    // expr_bound_value
    //   function: 2.5.7's, defined once the fold it calls is.
    inline expr_result<value>
    expr_bound_value(
        const expr_result<expr_bound>& _bound,
        const expr_bindings&           _bindings,
        const expr_context&            _context
    )
    {
        // a call that binds badly, a series, a limit or an integral
        if ( (_bound.is_err())  ||
             ( (_bound.value().binding != expr_binding::sum) &&
               (_bound.value().binding != expr_binding::product) ) )
        {
            return expr_infinite_value(_bound, _bindings, _context);
        }

        const expr_bound& bound  = _bound.value();
        expr_bindings     inside = _bindings;
        expr_context      quiet  = _context;
        value             at[2];
        long double       end    = 0.0L;

        // the body's error, at 0, which may be no index of its: no call's
        // failure is one
        inside.at(bound.variable, value(0));
        quiet.failures = expr_failure::value;

        const expr_result<value> body = expr_folded_value(bound.body,
                                                          inside,
                                                          quiet);

        if (body.is_err())
        {
            return body;
        }

        // the bounds'
        for (std::size_t i = 0; i < 2; ++i)
        {
            const expr_result<value> found = expr_folded_value(bound.bounds[i],
                                                               _bindings,
                                                               _context);

            if (found.is_err())
            {
                return found;
            }

            at[i] = found.value();
        }

        // a sum to infinity
        if ( (bound.binding == expr_binding::sum)  &&
             (at[1].to(end))                       &&
             (std::isinf(end))                     &&
             (end > 0.0L) )
        {
            return expr_infinite_value(_bound, _bindings, _context);
        }

        return expr_finite_value(bound, at, _bindings, _context);
    }

NS_END  // internal

NS_END  // math
NS_END  // djinterp

// read whole: integral_exact.hpp may be, once what else it needs is
#define D_INTERNAL_MATH_EXPR_READ_EVALUATE 1

// djinterp
#include "./program.hpp"         // expr_bound_in,
#include "./series_exact.hpp"    // expr_series_exact, and
#include "./integral_exact.hpp"  // expr_integral_exact, which read this whole

#endif  // D_INTERNAL_MATH_EXPR_DEFINED

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_EVALUATE_HPP
