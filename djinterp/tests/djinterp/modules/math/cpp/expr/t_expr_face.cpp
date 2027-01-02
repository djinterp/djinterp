/*******************************************************************************
* djinterp [math]                                                t_expr_face.cpp
*
* Tests for math/expr/, the run-time expression language, as steps 13 to 22 (2a
* to 3d) and step 23's first part (3e) made it: every header in place, its types
* whole; the arithmetic, the functions and the constants, the relations, logic
* and piecewise parsed, printed and evaluated; the handle, math::expr;
* substitution and simplification; and vectors and matrices, their kind, their
* literals, their arithmetic and indexing, and linear algebra's functions.
*   - every header read, at every level, and empty below C++11;
*   - the types: the error, its statuses and the answer of a step; the
*     syntax switches; the token; the operator and the operator table; the
*     atom, the term and its constructors and observers, and the term under
*     parse/expression's queries and transforms; the function and constant
*     tables; the bindings and the context; the shape of a matrix; the
*     handle;
*   - 2b's steps: the tokenizer; the operator table's arithmetic; the parser
*     layer, its grammar, implied multiplication and every error at its
*     place; the renderer, numbers with and without literals; both folds,
*     in each type and as a value, exact where they are; and the round trip,
*     random terms rendered and parsed back as themselves;
*   - 2c's: the comma; the factorial; the standard functions and constants,
*     in each type and as values, exact wherever a function's value is
*     rational; calls and bars in the parser and the renderer; and calls,
*     constants and the factorial in the round trip;
*   - 2d's: the relations and logic at their levels, logic below the
*     relations; chains; brackets as one operand; piecewise, its branches
*     and their errors; true, false, all_of and any_of; both folds, 1 and 0
*     in each type and booleans as values; and all of it in the round trip;
*   - 2e's: the handle, what it holds; str() and eval, in each type and as
*     a value; subs, simplify and diff, each its entry's; parse and
*     try_parse, by the syntax given; chains, roadmap Phase 2's examples
*     among them; an error passed through every member; and the handle
*     agreeing with the entries on random terms;
*   - 2f's: substitution, a variable replaced and nothing else, and on
*     random terms the value it gives; simplification, each rule, what it
*     leaves as it is, and on random terms no larger, a fixed point, its
*     text read back the same, and the value kept wherever each part of the
*     term is finite;
*   - 3a's: the square brackets and the semicolon as tokens; the matrix
*     kind, its storage keeping each element as given, its table and entries,
*     and its holders; expr_matrix, expr_vector, expr_is_matrix,
*     expr_shape_of and expr_element, and their errors; the literals in the
*     parser, each error at its place; the literals and the matrices a
*     fold makes in the renderer, read back; both folds, a literal's matrix
*     as a value and no value in a type; the operators, the rewrites and
*     the handle beside them; and random literals, read back, folded,
*     simplified and substituted in, as their elements are;
*   - 3b's: the kind's arithmetic, sums, scalar products and the product,
*     each result's storage, and what it refuses; the transpose, powers and
*     indexing as values, and two matrices compared; indexing and the
*     transpose in the parser, every error at its place, and in the
*     renderer, read back; both folds of matrix texts; simplification
*     keeping matrix factors in order and no error of matrices made a
*     value; and 1,000 random terms of matrices, each folded as the random
*     part's own arithmetic gives it, read back, and simplified to its
*     value;
*   - 3c's: linear algebra's functions, det, inv, trace, norm, eig, dot,
*     cross and solve, their entries and the table's, of matrices exact,
*     dense in each type, the C core's bit for bit, and of values with an
*     inexact element, and of numbers as scalars, in each type and as
*     values; a norm past its type's range scaled, not an infinity; the
*     eigenvalues exact where rational, repeated, beside irrational ones,
*     a dense symmetric matrix's by Jacobi where QR would find a complex
*     pair, a complex pair complex numbers, exact where they are Gaussian
*     rationals (S352); transpose, in the table; negative powers, and
*     every dense power the C core's; the empty matrix; literals of
*     blocks, in the parser, the folds, the renderer and simplification;
*     and 1,000 random exact matrices against the test's own cofactors and
*     arithmetic;
*   - 3d's: im, jm and km, constants of the table and never variables, as
*     values, in each type and through the handle;
*   - 3e's first part: im the exact imaginary unit as a value and a NaN in
*     each type, complex, real, imag, conj and arg in the table with their
*     four evaluators (t_expr_complex_face.cpp has the rest);
*   - 3f's second part: jm and km the exact units of the quaternions as
*     values, their product in order, and NaNs in each type; quat, parts and
*     rotate in the table with their seven evaluators, and its third part's
*     rotmat, rotquat and slerp, 58 functions with those before
*     (t_expr_quaternion_face.cpp and t_expr_quaternion_matrix_face.cpp have
*     the rest);
*   - 4a's first part (step 25): the parser on expression core v2, terms
*     nested past its depth guard's default, each error where the language
*     always placed it, and a chain's shared operand;
*   - 4a's second part: declared domains, the declarations, what a term is
*     known to be by its form, simplification of declared variables, a
*     variable not declared a complex number, and 2,000 random terms of
*     them, their values kept at bindings in their domains, complex ones
*     among them;
*   - 4a's third part: the symbolic derivative, each operator's rule and
*     each function's partials, the functions of the reals where their
*     arguments are known real, the errors, the n-th derivative, the
*     gradient and diff; quotients', as they are written and six times over;
*     216 references of SymPy's, 60 terms at real and complex points; and
*     4,000 random terms, each derivative's value the difference quotient's;
*   - 4a's fourth part: the declarations a text gives after its term, as
*     the owner ruled for S661: the colon, the grammar, each error at its
*     token, expr_parse reading a term alone, the declarations' members,
*     words and text, and the handle reading, keeping and writing them;
*   - the owner's rulings of 2026.12.21 on S678 and S680: the places a text
*     may declare in, its syntax's choice, after its term, after a word,
*     before it and at a variable's place; each answer to a name declared
*     twice; each place written and read back;
*   - step 26 (4b), the numeric calculus: each rule's bits integration.hpp's
*     in double, within 4 ulps on the x87; integrals and derivatives at a
*     point in each type, within their bounds; their errors and NaNs;
*   - step 27 (4c), its first part: finite sums and products, the
*     compensated summation, infinite series and limits in each type,
*     within their tolerances, and those that do not converge; Taylor
*     polynomials, their exact coefficients, with declarations; their
*     errors;
*   - step 27 (4c), its second part: the calls of a text that bind a
*     variable, sum, product, series, limit and taylor, as values, in each
*     type and compiled; their errors, at their places; Taylor polynomials
*     written out; substitution, simplification and the derivative of them,
*     and 2,000 random terms of nested ones;
*   - step 27 (4c), its third part: pairs of doubles and their functions; a
*     series to its type's last places in each type, by each method and in
*     each working precision, and those with no sum refused; the sums known
*     exactly; a call with no value as an error; compensated sums of many
*     terms;
*   - step 27 (4c), its fourth part: limits by rules, some 150 of them, and
*     by numbers, to each type's last place; the limits simplification and
*     the derivative take; a compiled term's bodies made at each time; a
*     branch of piecewise not taken not computed; finite sums in pairs of
*     doubles; and a Taylor polynomial's coefficients as numbers;
*   - S708's chunk, 108: integrals by rules that adapt, over finite ranges and
*     infinite ones, 53 of known value and 48 of derivatives of random terms,
*     to each type's last place; those with no value refused; what an integral
*     tells of itself; its options; and an integral in a text, as a value, in
*     each type and compiled, its errors, rewritten and differentiated;
*   - step 28 (4d): antiderivatives of some 300 integrands, as they are
*     written, and of the derivatives of 500 random functions; integrals by
*     them between numbers and terms, as terms, as values and simplified; what
*     has none; and their options;
*   - S797's chunk, 114: what an antiderivative takes not to be 0, told,
*     refused or by cases, and right where it is; a term in a finer precision
*     than its type's, always or where it is needed; the three ways to write a
*     quotient's derivative; and the common angles' sines as roots;
*   - every stub of a later step: the answer its contract names until its
*     step, the error not_yet with its message;
*   - each entry's type, by static assertion.
* Each later step of Phases 2 to 4 turns its stubs' checks into checks of
* what it fills.
*   Its text is in twenty parts, t_expr_face_*.hpp beside it, included
* below in order (S438): the helpers, the types, parsing, the rewrites,
* three of matrices, the handle, the derivative, the declarations, their
* places, the numeric calculus, sums, series, limits and Taylor
* polynomials, the same as calls, a series' accuracy, limits by rules,
* integrals, antiderivatives, what they take not to be 0, and a term's own
* precision; this file holds the module's driver and main.
*   Build (from the repo root), at any level from C++98, with expression core
* v2's C units, which the language's parser calls, compiled first as C99, as
* scripts/ci/check_math_tests.sh builds them:
*     cc -std=c99 -D_XOPEN_SOURCE=700 -Iinc -c                                \
*         src/djinterp/modules/parse/c/expr/[a-z]*.c                           \
*         src/djinterp/modules/parse/c/diagnostic.c                            \
*         src/djinterp/modules/parse/c/storage.c
*     c++ -std=c++11 -Wall -Wextra -Werror -Wshadow -pedantic-errors -Iinc    \
*         tests/djinterp/modules/math/cpp/expr/t_expr_face.cpp                \
*         *.o -o t_expr_face
*   With -DD_CFG_MATH_EXPR_COMPILED=1, and
* src/djinterp/modules/math/cpp/expr/expr.cpp among its sources, it tests the
* language's compiled form (S768), as that script's compiled tier builds it: all
* but the matrices' three parts and the pairs' functions, which name what a
* program's headers do not define there.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/expr/t_expr_face.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.26
*******************************************************************************/

// expr_antiderivative, expr_integral
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/antiderivative.hpp"
// what an antiderivative takes not to be 0
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/antiderivative_case.hpp"
// the forms an antiderivative is found in
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/antiderivative_form.hpp"
// expr_antiderivative_options
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/antiderivative_options.hpp"
// rational functions
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/antiderivative_rational.hpp"
// the rules
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/antiderivative_rule.hpp"
// exponentials, waves and angles
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/antiderivative_wave.hpp"
// a form written as a term
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/antiderivative_writer.hpp"
// ^, mod, the functions' evaluators
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/arithmetic.hpp"
// expr_bound_of, expr_bound_term, expr_binding_of
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/binder.hpp"
// the complex kind
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/complex_kind.hpp"
// expr_derivative
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/derivative.hpp"
// expr_derivative_options
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/derivative_options.hpp"
// expr_declarations, declare, expr_known_real
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/domain.hpp"
// expr_evaluate, expr_bindings
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/evaluate.hpp"
// math::expr, parse
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/expr.hpp"
// expr_error, expr_result
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/expr_common.hpp"
// expr_syntax, expr_context
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/expr_common_options.hpp"
// the function and constant tables
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/function_table.hpp"
// an integral by an antiderivative
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/integral_exact.hpp"
// expr_limit_exact
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/limit_exact.hpp"
// expr_forms
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/limit_form.hpp"
// the relations, logic, piecewise
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/logic.hpp"
// det, inv, trace, norm, eig, dot, ...
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/matrix_function.hpp"
// the matrix kind, expr_matrix
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/matrix_kind.hpp"
// its part: storage, entries, table
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/matrix_kind_storage.hpp"
// its part: arithmetic
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/matrix_kind_arithmetic.hpp"
// its part: transposes, blocks
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/matrix_kind_transpose.hpp"
// expr_memory_reserve
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/memory_reserve.hpp"
// expr_integrate, expr_derivative_at
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/numeric.hpp"
// expr_quadrature_options, expr_difference_options
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/numeric_options.hpp"
// expr_op, expr_signature
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/operator.hpp"
// expr_pair, expr_work
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/pair.hpp"
// expr_pair_fn
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/pair_function.hpp"
// expr_parse
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/parse.hpp"
// expr_partial_rule
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/partial.hpp"
// expr_compile, expr_program
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/program.hpp"
// a term in a finer precision
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/program_precision.hpp"
// expr_series_task, expr_integral_task
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/program_task.hpp"
// expr_quadrature_solver
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/quadrature_method.hpp"
// expr_rule_in, expr_kronrod_places
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/quadrature_rule.hpp"
// the quaternion kind
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/quaternion_kind.hpp"
// expr_render
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/render.hpp"
// parts, rotate, rotmat, rotquat, slerp
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/rotation.hpp"
// expr_series_exact
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/series_exact.hpp"
// expr_series_solver
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/series_method.hpp"
// expr_simplify
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/simplify.hpp"
// expr_substitute
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/substitute.hpp"
// expr_sum, expr_series, expr_limit, expr_taylor
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/summation.hpp"
// the sums', series' and limits' methods
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/summation_method.hpp"
// expr_sum_options, expr_series_options, expr_limit_options
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/summation_options.hpp"
// expr_jet_solver
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/taylor_method.hpp"
// expr_term, expr_number
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/term.hpp"
// expr_tokenize, expr_read_decimal
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/token.hpp"

#include "./t_expr_face_helpers.hpp"          // sections 1 and 2
#include "./t_expr_face_types.hpp"            // sections 3 to 7
#include "./t_expr_face_parsing.hpp"          // sections 8 and 9
#include "./t_expr_face_rewrites.hpp"         // section 10
#include "./t_expr_face_matrices.hpp"         // section 11's first third
#include "./t_expr_face_arithmetic.hpp"       // section 11's second third
#include "./t_expr_face_algebra.hpp"          // section 11's last third
#include "./t_expr_face_handle.hpp"           // sections 12 to 14
#include "./t_expr_face_derivative.hpp"       // section 15
#include "./t_expr_face_declarations.hpp"     // section 16
#include "./t_expr_face_places.hpp"           // section 17
#include "./t_expr_face_numeric.hpp"          // section 18
#include "./t_expr_face_summation.hpp"        // section 19
#include "./t_expr_face_calls.hpp"            // section 20
#include "./t_expr_face_series.hpp"           // section 21
#include "./t_expr_face_limits.hpp"           // section 22
#include "./t_expr_face_integral.hpp"         // section 23
#include "./t_expr_face_antiderive.hpp"       // section 24
#include "./t_expr_face_case.hpp"             // section 25
#include "./t_expr_face_precision.hpp"        // section 26


// D_TESTS_MODULE_READ
//   1 where each of math/expr/'s 54 headers this test reads was read, every one
// but reify.hpp, t_reify_face's: at every level, as each defines its guard
// before its floor.
#if ( defined(DJINTERP_MATH_EXPR_ANTIDERIVATIVE_HPP)           &&              \
      defined(DJINTERP_MATH_EXPR_ANTIDERIVATIVE_CASE_HPP)      &&              \
      defined(DJINTERP_MATH_EXPR_ANTIDERIVATIVE_FORM_HPP)      &&              \
      defined(DJINTERP_MATH_EXPR_ANTIDERIVATIVE_OPTIONS_HPP)   &&              \
      defined(DJINTERP_MATH_EXPR_ANTIDERIVATIVE_RATIONAL_HPP)  &&              \
      defined(DJINTERP_MATH_EXPR_ANTIDERIVATIVE_RULE_HPP)      &&              \
      defined(DJINTERP_MATH_EXPR_ANTIDERIVATIVE_WAVE_HPP)      &&              \
      defined(DJINTERP_MATH_EXPR_ANTIDERIVATIVE_WRITER_HPP)    &&              \
      defined(DJINTERP_MATH_EXPR_ARITHMETIC_HPP)               &&              \
      defined(DJINTERP_MATH_EXPR_BINDER_HPP)                   &&              \
      defined(DJINTERP_MATH_EXPR_COMPLEX_KIND_HPP)             &&              \
      defined(DJINTERP_MATH_EXPR_DERIVATIVE_HPP)               &&              \
      defined(DJINTERP_MATH_EXPR_DERIVATIVE_OPTIONS_HPP)       &&              \
      defined(DJINTERP_MATH_EXPR_DOMAIN_HPP)                   &&              \
      defined(DJINTERP_MATH_EXPR_PARTIAL_HPP)                  &&              \
      defined(DJINTERP_MATH_EXPR_EVALUATE_HPP)                 &&              \
      defined(DJINTERP_MATH_EXPR_EXPR_HPP)                     &&              \
      defined(DJINTERP_MATH_EXPR_EXPR_COMMON_HPP)              &&              \
      defined(DJINTERP_MATH_EXPR_COMMON_OPTIONS_HPP)           &&              \
      defined(DJINTERP_MATH_EXPR_FUNCTION_TABLE_HPP)           &&              \
      defined(DJINTERP_MATH_EXPR_INTEGRAL_EXACT_HPP)           &&              \
      defined(DJINTERP_MATH_EXPR_LIMIT_EXACT_HPP)              &&              \
      defined(DJINTERP_MATH_EXPR_LIMIT_FORM_HPP)               &&              \
      defined(DJINTERP_MATH_EXPR_LOGIC_HPP)                    &&              \
      defined(DJINTERP_MATH_EXPR_MATRIX_FUNCTION_HPP)          &&              \
      defined(DJINTERP_MATH_EXPR_MATRIX_KIND_HPP)              &&              \
      defined(DJINTERP_MATH_EXPR_MATRIX_KIND_STORAGE_HPP)      &&              \
      defined(DJINTERP_MATH_EXPR_MATRIX_KIND_ARITHMETIC_HPP)   &&              \
      defined(DJINTERP_MATH_EXPR_MATRIX_KIND_TRANSPOSE_HPP)    &&              \
      defined(DJINTERP_MATH_EXPR_MEMORY_RESERVE_HPP)           &&              \
      defined(DJINTERP_MATH_EXPR_NUMERIC_HPP)                  &&              \
      defined(DJINTERP_MATH_EXPR_NUMERIC_OPTIONS_HPP)          &&              \
      defined(DJINTERP_MATH_EXPR_OPERATOR_HPP)                 &&              \
      defined(DJINTERP_MATH_EXPR_PAIR_HPP)                     &&              \
      defined(DJINTERP_MATH_EXPR_PAIR_FUNCTION_HPP)            &&              \
      defined(DJINTERP_MATH_EXPR_PARSE_HPP)                    &&              \
      defined(DJINTERP_MATH_EXPR_PROGRAM_HPP)                  &&              \
      defined(DJINTERP_MATH_EXPR_PROGRAM_PRECISION_HPP)        &&              \
      defined(DJINTERP_MATH_EXPR_PROGRAM_TASK_HPP)             &&              \
      defined(DJINTERP_MATH_EXPR_QUADRATURE_METHOD_HPP)        &&              \
      defined(DJINTERP_MATH_EXPR_QUADRATURE_RULE_HPP)          &&              \
      defined(DJINTERP_MATH_EXPR_QUATERNION_KIND_HPP)          &&              \
      defined(DJINTERP_MATH_EXPR_RENDER_HPP)                   &&              \
      defined(DJINTERP_MATH_EXPR_ROTATION_HPP)                 &&              \
      defined(DJINTERP_MATH_EXPR_SERIES_EXACT_HPP)             &&              \
      defined(DJINTERP_MATH_EXPR_SERIES_METHOD_HPP)            &&              \
      defined(DJINTERP_MATH_EXPR_SIMPLIFY_HPP)                 &&              \
      defined(DJINTERP_MATH_EXPR_SUBSTITUTE_HPP)               &&              \
      defined(DJINTERP_MATH_EXPR_SUMMATION_HPP)                &&              \
      defined(DJINTERP_MATH_EXPR_SUMMATION_METHOD_HPP)         &&              \
      defined(DJINTERP_MATH_EXPR_SUMMATION_OPTIONS_HPP)        &&              \
      defined(DJINTERP_MATH_EXPR_TAYLOR_METHOD_HPP)            &&              \
      defined(DJINTERP_MATH_EXPR_TERM_HPP)                     &&              \
      defined(DJINTERP_MATH_EXPR_TOKEN_HPP) )
    #define D_TESTS_MODULE_READ 1
#else
    #define D_TESTS_MODULE_READ 0
#endif

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

namespace
{
    //==========================================================================
    // 27. THE MODULE
    //==========================================================================

    // d_tests_module
    //   every part of the module, from its floor.
    void
    d_tests_module()
    {
        D_TESTS_EXPECT( (D_TESTS_MODULE_READ == 1),
                        "the module's 54 headers read");

        d_tests_errors();
        d_tests_tokens();
        d_tests_tokenize();
        d_tests_operators();
        d_tests_table();
        d_tests_atoms();
        d_tests_terms();
        d_tests_tables();
        d_tests_standard_functions();
        d_tests_standard_constants();
        d_tests_bindings();
        d_tests_fold_typed();
        d_tests_fold_value();
        d_tests_fold_passing();
        d_tests_fold_functions();
        d_tests_fold_functions_value();
        d_tests_fold_logic();
        d_tests_fold_errors();
        d_tests_parse_numbers();
        d_tests_parse_grammar();
        d_tests_parse_implied();
        d_tests_parse_calls();
        d_tests_parse_bars();
        d_tests_parse_logic();
        d_tests_parse_piecewise();
        d_tests_parse_tokens();
        d_tests_parse_errors();
        d_tests_parse_core();
        d_tests_render();
        d_tests_render_numbers();
        d_tests_round_trip();
        d_tests_folds_agree();
        d_tests_numbers_read_back();
        d_tests_substitute();
        d_tests_substitute_random();
        d_tests_simplify_constants();
        d_tests_simplify_powers();
        d_tests_simplify_roots();
        d_tests_simplify_complex();
        d_tests_simplify_sums();
        d_tests_simplify_products();
        d_tests_simplify_values();
        d_tests_simplify_lacking();
        d_tests_simplify_random();
        d_tests_declarations();
        d_tests_known_terms();
        d_tests_known_signs();
        d_tests_simplify_declared();
        d_tests_simplify_declared_random();
        d_tests_rewrites();
        d_tests_derivative_rules();
        d_tests_derivative_errors();
        d_tests_derivative_entries();
        d_tests_derivative_quotients();
        d_tests_derivative_sympy();
        d_tests_derivative_forms();
        d_tests_derivative_deep();
        d_tests_derivative_random();
        d_tests_declarations_tokens();
        d_tests_declarations_grammar();
        d_tests_declarations_errors();
        d_tests_declarations_parse();
        d_tests_declarations_members();
        d_tests_declarations_handle();
        d_tests_declarations_types();
        d_tests_places_syntax();
        d_tests_places_grammar();
        d_tests_places_errors();
        d_tests_places_parse();
        d_tests_places_redeclaration();
        d_tests_places_render();
        d_tests_places_handle();
        d_tests_places_types();
        d_tests_numeric_options();
        d_tests_numeric_rules();
        d_tests_numeric_integrals();
        d_tests_numeric_errors();
        d_tests_numeric_derivatives();
        d_tests_numeric_types();
        d_tests_summation_options();
        d_tests_summation_sums();
        d_tests_summation_series();
        d_tests_summation_limits();
        d_tests_summation_taylor();
        d_tests_summation_types();
        d_tests_calls_table();
        d_tests_calls_sums();
        d_tests_calls_limits();
        d_tests_calls_bounds();
        d_tests_calls_compiled();
        d_tests_calls_errors();
        d_tests_calls_taylor();
        d_tests_calls_rewrites();
        d_tests_calls_random();
        d_tests_calls_types();
#if ( (D_INTERNAL_MATH_EXPR_PAIRS) && (D_INTERNAL_MATH_EXPR_DEFINED) )
        d_tests_series_pairs();
#endif  // pairs, whose functions are defined here
        d_tests_series_knobs();
        d_tests_series_accuracy();
        d_tests_series_methods();
        d_tests_series_terms();
        d_tests_series_exact();
        d_tests_series_failures();
        d_tests_series_compensated();
        d_tests_limits_knobs();
        d_tests_limits_ruled();
        d_tests_limits_granted();
        d_tests_limits_deep();
        d_tests_limits_methods();
        d_tests_limits_in_terms();
        d_tests_limits_compiled();
        d_tests_branches();
        d_tests_folds_in_pairs();
        d_tests_taylor_numbers();
        d_tests_integral_options();
        d_tests_integral_values();
        d_tests_integral_rules();
        d_tests_integral_refused();
        d_tests_integral_reports();
        d_tests_integral_tolerances();
        d_tests_integral_ranges();
        d_tests_integral_scales();
        d_tests_integral_texts();
        d_tests_integral_rewrites();
        d_tests_integral_types();
        d_tests_antiderivative_knobs();
        d_tests_antiderivative_tables();
        d_tests_antiderivative_refused();
        d_tests_antiderivative_options();
        d_tests_antiderivative_steps();
        d_tests_antiderivative_deep();
        d_tests_antiderivative_parts();
        d_tests_antiderivative_random();
        d_tests_antiderivative_chains();
        d_tests_definite_integrals();
        d_tests_definite_refused();
        d_tests_integral_as_value();
        d_tests_integral_simplified();
        d_tests_antiderivative_types();
        d_tests_case_table();
        d_tests_case_integrands();
        d_tests_case_reports();
        d_tests_case_piecewise();
        d_tests_precision_knobs();
        d_tests_precision_table();
        d_tests_precision_random();
        d_tests_precision_ways();
        d_tests_precision_needs();
        d_tests_precision_ranges();
        d_tests_precision_complex_ways();
        d_tests_precision_edges();
        d_tests_precision_errors();
#if D_INTERNAL_MATH_EXPR_DEFINED
        d_tests_matrices();
        d_tests_parse_literals();
        d_tests_render_literals();
        d_tests_fold_literals();
        d_tests_literals_random();
        d_tests_matrix_arithmetic();
        d_tests_matrix_powers();
        d_tests_parse_indexing();
        d_tests_render_indexing();
        d_tests_fold_indexing();
        d_tests_simplify_matrices();
        d_tests_matrices_random();
        d_tests_matrix_algebra();
        d_tests_matrix_eigenvalues();
        d_tests_matrix_negative_powers();
        d_tests_empty_matrix();
        d_tests_blocks();
        d_tests_fold_algebra();
        d_tests_algebra_random();
#endif  // D_INTERNAL_MATH_EXPR_DEFINED
        d_tests_units();
        d_tests_calculus();
        d_tests_handle();
        d_tests_handle_rewrites();
        d_tests_handle_entries();
        d_tests_handle_chains();
        d_tests_handle_agrees();
        d_tests_types();

        return;
    }
}  // namespace

#else

namespace
{
    //==========================================================================
    // 27. THE MODULE
    //==========================================================================

    // d_tests_module
    //   below the module's floor: each header read, and nothing more to
    // test, as each is empty here.
    void
    d_tests_module()
    {
        D_TESTS_EXPECT( (D_TESTS_MODULE_READ == 1),
                        "the module's 54 headers read");

        return;
    }
}  // namespace

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

int
main()
{
    d_tests_module();

    std::printf("t_expr_face: %ld checks, %ld failures\n",
                g_checks,
                g_failures);

    return (g_failures == 0) ? 0 : 1;
}
