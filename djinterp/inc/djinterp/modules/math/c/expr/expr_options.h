/*******************************************************************************
* djinterp [math]                                                 expr_options.h
*
* The options of the run-time expression language for C (expr.h): the syntax a
* text is read and written by, the context a value is computed under, with the
* options of its sums, series, limits and integrals, and those of a derivative
* at a point, of a derivative and of an antiderivative. They are C++'s
* expr_syntax, expr_context and the rest (math/cpp/expr/expr_common_options.hpp,
* summation_options.hpp, numeric_options.hpp, derivative_options.hpp,
* antiderivative_options.hpp), member for member, in a file of their own, as the
* guides' rule of 2026.12.20 has options another header reads: expr.h's calls
* take them, and settings.h gives them from a program's settings.
*
* HOW TO USE
* ----------
*   Reached through expr.h. Make either by default, which gives each member
* cfg_expr.h's knob's value, change what is to differ, and pass it:
*     struct dj_math_expr_syntax  syntax  = d_math_expr_syntax_default();
*     struct dj_math_expr_context context = d_math_expr_context_default();
*
*     syntax.implied_multiplication = true;           // 2x is 2 * x
*     context.series.terms          = 1000u;
*     context.integrals.points      = 1000000u;
* A call given NULL for one takes it as made by default.
*
* OPTIONS
* -------
*   dj_math_expr_syntax: implied multiplication, bars for the absolute value,
* and where and how a text declares its variables' domains.
* dj_math_expr_context: whether results stay real, how a sum is added, a
* series summed, a limit found and an integral computed, the most terms of a
* sum, and what a call with no value gives.
* dj_math_expr_difference_options: a derivative at a point's difference, and
* its step.
* dj_math_expr_derivative_options: how a quotient's derivative is written.
* dj_math_expr_antiderivative_options: how an antiderivative's logarithms are
* written, what becomes of what may be 0, and how long it is sought.
*
* CONFIGURATION
* -------------
*   cfg_expr.h's D_CFG_MATH_EXPR_ knobs give what is made by default. A member
* that names a choice takes one of that header's values, described there.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/math/c/expr/expr_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE SYNTAX
    ----------
    1.  dj_math_expr_declare_place
    2.  dj_math_expr_syntax
    3.  d_math_expr_syntax_default
2.  THE CONTEXT
    -----------
    1.  dj_math_expr_series_options
    2.  dj_math_expr_limit_options
    3.  dj_math_expr_quadrature_options
    4.  d_math_expr_quadrature_options_default
    5.  dj_math_expr_context
    6.  d_math_expr_context_default
3.  A DERIVATIVE AT A POINT
    -----------------------
    1.  dj_math_expr_difference_options
    2.  d_math_expr_difference_options_default
4.  A DERIVATIVE
    ------------
    1.  dj_math_expr_derivative_options
    2.  d_math_expr_derivative_options_default
5.  AN ANTIDERIVATIVE
    -----------------
    1.  dj_math_expr_antiderivative_options
    2.  d_math_expr_antiderivative_options_default
*/

#ifndef DJINTERP_C_MATH_EXPR_OPTIONS_H
#define DJINTERP_C_MATH_EXPR_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../c/djinterp.h"          // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_CFG_MATH_EXPR_*
#include "./expr_options_codes.h"            // its flags' values


//==============================================================================
// 1.  THE SYNTAX
//==============================================================================

// 1.1
// dj_math_expr_declare_place
//   enum: the places a text may declare its variables' domains in, bits a
// syntax's `declarations` holds together, C++'s expr_declare_place. Values:
// expr_options_codes.h, 1.
enum dj_math_expr_declare_place
{
    D_MATH_EXPR_DECLARE_NONE   = D_MATH_EXPR_DECLARE_NONE_V,
    D_MATH_EXPR_DECLARE_AFTER  = D_MATH_EXPR_DECLARE_AFTER_V,
    D_MATH_EXPR_DECLARE_WHERE  = D_MATH_EXPR_DECLARE_WHERE_V,
    D_MATH_EXPR_DECLARE_BEFORE = D_MATH_EXPR_DECLARE_BEFORE_V,
    D_MATH_EXPR_DECLARE_INLINE = D_MATH_EXPR_DECLARE_INLINE_V,
    D_MATH_EXPR_DECLARE_EVERY  = D_MATH_EXPR_DECLARE_EVERY_V
};

// 1.2
// dj_math_expr_syntax
//   struct: what a text may write, C++'s expr_syntax: 2x for 2 * x, and |x| for
// abs(x); the places it may declare in; the word before the declarations after
// its term, a name, or an empty text for none; and what a name declared twice
// does.
struct dj_math_expr_syntax
{
    bool        implied_multiplication;
    bool        absolute_bars;
    unsigned    declarations;      // D_MATH_EXPR_DECLARE_ bits
    const char* declaration_word;  // borrowed; never NULL
    int         redeclaration;     // a D_CFG_MATH_EXPR_REDECLARE_ value
};

// 1.3
/**
 * @brief The syntax as cfg_expr.h's knobs give it, as C++'s expr_syntax made
 *        by default is: implied multiplication and bars off.
 *
 * @return the syntax; its word is the knob's text, static.
 */
D_NODISCARD D_INLINE
struct dj_math_expr_syntax
d_math_expr_syntax_default(void)
{
    struct dj_math_expr_syntax syntax;  // each member set below

    syntax.implied_multiplication = false;
    syntax.absolute_bars          = false;
    syntax.declarations           =
        ( ( (D_CFG_MATH_EXPR_DECLARE_AFTER)
                ? (unsigned)D_MATH_EXPR_DECLARE_AFTER : 0u )   |
          ( (D_CFG_MATH_EXPR_DECLARE_WHERE)
                ? (unsigned)D_MATH_EXPR_DECLARE_WHERE : 0u )   |
          ( (D_CFG_MATH_EXPR_DECLARE_BEFORE)
                ? (unsigned)D_MATH_EXPR_DECLARE_BEFORE : 0u )  |
          ( (D_CFG_MATH_EXPR_DECLARE_INLINE)
                ? (unsigned)D_MATH_EXPR_DECLARE_INLINE : 0u ) );
    syntax.declaration_word       = D_CFG_MATH_EXPR_DECLARE_WORD;
    syntax.redeclaration          = D_CFG_MATH_EXPR_REDECLARE;

    return syntax;
}


//==============================================================================
// 2.  THE CONTEXT
//==============================================================================

// 2.1
// dj_math_expr_series_options
//   struct: how an infinite series is summed, C++'s expr_series_options: the
// method; the most terms it adds, from 1; its relative tolerance, or where that
// is 0 as many of the answer's type's epsilon, and for 0 of them half of the
// type's digits; what the tolerance is relative to; the precision it works in;
// and whether as a value one whose sum is a rational number is that number.
struct dj_math_expr_series_options
{
    int         method;       // a D_CFG_MATH_EXPR_SERIES_ method
    size_t      terms;        // from 1
    long double tolerance;    // from 0 to below 1
    size_t      epsilons;     // from 0
    int         relative_to;  // a D_CFG_MATH_EXPR_SCALE_ value
    int         precision;    // a D_CFG_MATH_EXPR_PRECISION_ value
    bool        exact;        // a rational sum exact
};

// 2.2
// dj_math_expr_limit_options
//   struct: how a limit is found, C++'s expr_limit_options: its side; by rules,
// numerically, or by rules and then numerically; the precision a numeric one
// works in; its first step, 0 to choose it for the point; its tolerance, as a
// series'; the most steps of the rules, 0 for no limit; and whether they take
// another variable's part, not known to be 0, for a number that is not.
struct dj_math_expr_limit_options
{
    int         side;       // D_CFG_MATH_EXPR_LIMIT_BOTH, _LEFT or _RIGHT
    int         method;     // D_CFG_MATH_EXPR_LIMIT_NUMERIC, _SYMBOLIC or
                            // _AUTOMATIC
    int         precision;  // a D_CFG_MATH_EXPR_PRECISION_ value
    long double step;       // from 0
    long double tolerance;  // from 0 to below 1
    size_t      epsilons;   // from 0
    size_t      steps;      // from 0
    bool        generic;    // another variable's part taken not to be 0
};

// 2.3
// dj_math_expr_quadrature_options
//   struct: how a definite integral is computed, C++'s expr_quadrature_options:
// its rule; the subintervals of the trapezoidal and Simpson's rules, from 1;
// the most levels of Romberg's, from 2; of the rules that adapt the pieces they
// begin with and the most points they read the integrand at, each from 1, and
// the precision they work in; and the relative tolerance, or where that is 0 as
// many of the answer's type's epsilon, for 0 of them half of the type's
// digits, and what it is relative to. A tolerance below 0 takes the last
// answer, whatever its error, where there is one. And whether an integral as a
// value is the rational number an antiderivative shows it to be, and the most
// steps that is sought in, 0 for any number.
struct dj_math_expr_quadrature_options
{
    int         rule;          // a D_CFG_MATH_EXPR_QUADRATURE_ rule
    size_t      subintervals;  // from 1
    size_t      levels;        // from 2
    long double tolerance;     // below 1
    size_t      pieces;        // from 1
    size_t      points;        // from 1
    size_t      epsilons;      // from 0
    int         relative_to;   // a D_CFG_MATH_EXPR_SCALE_ value
    int         precision;     // a D_CFG_MATH_EXPR_PRECISION_ value
    bool        exact;
    size_t      exact_steps;   // from 0
};

// 2.4
/**
 * @brief An integral's options as cfg_expr.h's knobs give them, as C++'s
 *        expr_quadrature_options made by default are.
 *
 * @return the options.
 */
D_NODISCARD D_INLINE
struct dj_math_expr_quadrature_options
d_math_expr_quadrature_options_default(void)
{
    struct dj_math_expr_quadrature_options options;  // each member set below

    options.rule         = D_CFG_MATH_EXPR_QUADRATURE;
    options.subintervals = (size_t)(D_CFG_MATH_EXPR_QUADRATURE_SUBINTERVALS);
    options.levels       = (size_t)(D_CFG_MATH_EXPR_QUADRATURE_LEVELS);
    options.tolerance    = D_CFG_MATH_EXPR_QUADRATURE_TOLERANCE;
    options.pieces       = (size_t)(D_CFG_MATH_EXPR_QUADRATURE_PIECES);
    options.points       = (size_t)(D_CFG_MATH_EXPR_QUADRATURE_POINTS);
    options.epsilons     = (size_t)(D_CFG_MATH_EXPR_QUADRATURE_EPSILONS);
    options.relative_to  = D_CFG_MATH_EXPR_QUADRATURE_SCALE;
    options.precision    = D_CFG_MATH_EXPR_QUADRATURE_PRECISION;
    options.exact        = (D_CFG_MATH_EXPR_QUADRATURE_EXACT != 0);
    options.exact_steps  = (size_t)(D_CFG_MATH_EXPR_QUADRATURE_EXACT_STEPS);

    return options;
}

// 2.5
// dj_math_expr_context
//   struct: what a value is computed under, C++'s expr_context: whether a
// function of real numbers whose value is complex alone is a domain error
// instead; what a term is computed in, a D_CFG_MATH_EXPR_PRECISION_ value, and
// for D_CFG_MATH_EXPR_PRECISION_NEEDED how many units in the answer's last
// place its rounding errors may come to before it is computed again in pairs of
// doubles; how sum adds, a D_CFG_MATH_EXPR_SUMMATION_ value; how series is
// summed, limit found and integral computed; the most terms a call of sum or
// product takes, 0 for no limit; and what a call of sum, product, series, limit
// or integral with no value gives, a D_CFG_MATH_EXPR_FAILURE_ value: a value,
// or an error.
struct dj_math_expr_context
{
    bool                                   real_results;
    int                                    precision;
    size_t                                 precision_units;  // from 0
    int                                    summation;
    struct dj_math_expr_series_options     series;
    struct dj_math_expr_limit_options      limits;
    struct dj_math_expr_quadrature_options integrals;
    size_t                                 most_terms;  // from 0
    int                                    failures;
};

// 2.6
/**
 * @brief The context as cfg_expr.h's knobs give it, as C++'s expr_context made
 *        by default is: a result complex where no real one is, and a numeric
 *        limit's first step chosen.
 *
 * @return the context.
 */
D_NODISCARD D_INLINE
struct dj_math_expr_context
d_math_expr_context_default(void)
{
    struct dj_math_expr_context context;  // each member set below

    context.real_results       = false;
    context.precision          = D_CFG_MATH_EXPR_PRECISION;
    context.precision_units    = (size_t)(D_CFG_MATH_EXPR_PRECISION_UNITS);
    context.summation          = D_CFG_MATH_EXPR_SUMMATION;
    context.series.method      = D_CFG_MATH_EXPR_SERIES;
    context.series.terms       = (size_t)(D_CFG_MATH_EXPR_SERIES_TERMS);
    context.series.tolerance   = D_CFG_MATH_EXPR_SERIES_TOLERANCE;
    context.series.epsilons    = (size_t)(D_CFG_MATH_EXPR_SERIES_EPSILONS);
    context.series.relative_to = D_CFG_MATH_EXPR_SERIES_SCALE;
    context.series.precision   = D_CFG_MATH_EXPR_SERIES_PRECISION;
    context.series.exact       = (D_CFG_MATH_EXPR_SERIES_EXACT != 0);
    context.limits.side        = D_CFG_MATH_EXPR_LIMIT_SIDE;
    context.limits.method      = D_CFG_MATH_EXPR_LIMIT;
    context.limits.precision   = D_CFG_MATH_EXPR_LIMIT_PRECISION;
    context.limits.step        = 0.0L;
    context.limits.tolerance   = D_CFG_MATH_EXPR_LIMIT_TOLERANCE;
    context.limits.epsilons    = (size_t)(D_CFG_MATH_EXPR_LIMIT_EPSILONS);
    context.limits.steps       = (size_t)(D_CFG_MATH_EXPR_LIMIT_STEPS);
    context.limits.generic     = (D_CFG_MATH_EXPR_LIMIT_GENERIC != 0);
    context.integrals          = d_math_expr_quadrature_options_default();
    context.most_terms         = (size_t)(D_CFG_MATH_EXPR_SUM_TERMS);
    context.failures           = D_CFG_MATH_EXPR_FAILURE;

    return context;
}


//==============================================================================
// 3.  A DERIVATIVE AT A POINT
//==============================================================================

// 3.1
// dj_math_expr_difference_options
//   struct: how a derivative at a point is found, C++'s
// expr_difference_options: its difference, a D_CFG_MATH_EXPR_DIFFERENCE_ value;
// and its step, 0 to choose it for the type and the point.
struct dj_math_expr_difference_options
{
    int         method;
    long double step;  // from 0
};

// 3.2
/**
 * @brief A derivative at a point's options as cfg_expr.h's knob gives them, as
 *        C++'s expr_difference_options made by default are.
 *
 * @return the options, of a step chosen.
 */
D_NODISCARD D_INLINE
struct dj_math_expr_difference_options
d_math_expr_difference_options_default(void)
{
    struct dj_math_expr_difference_options options;  // each member set below

    options.method = D_CFG_MATH_EXPR_DIFFERENCE;
    options.step   = 0.0L;

    return options;
}


//==============================================================================
// 4.  A DERIVATIVE
//==============================================================================

// 4.1
// dj_math_expr_derivative_options
//   struct: how a derivative is written, C++'s expr_derivative_options: the
// form of a quotient's, a D_CFG_MATH_EXPR_DERIVATIVE_ value.
struct dj_math_expr_derivative_options
{
    int form;
};

// 4.2
/**
 * @brief A derivative's options as cfg_expr.h's knob gives them, as C++'s
 *        expr_derivative_options made by default are.
 *
 * @return the options.
 */
D_NODISCARD D_INLINE
struct dj_math_expr_derivative_options
d_math_expr_derivative_options_default(void)
{
    struct dj_math_expr_derivative_options options;  // each member set below

    options.form = D_CFG_MATH_EXPR_DERIVATIVE_FORM;

    return options;
}


//==============================================================================
// 5.  AN ANTIDERIVATIVE
//==============================================================================

// 5.1
// dj_math_expr_antiderivative_options
//   struct: how an antiderivative is found, C++'s expr_antiderivative_options:
// how a logarithm it makes is written, a D_CFG_MATH_EXPR_LOGARITHM_ value;
// what becomes of what does not hold the variable and may be 0, where it would
// divide, a D_CFG_MATH_EXPR_GENERIC_ value; whether it is given only once its
// derivative is known to be the term; and the most steps it is sought in, 0 for
// any number.
struct dj_math_expr_antiderivative_options
{
    int    logarithm;
    int    generic;
    bool   proved;
    size_t steps;  // from 0
};

// 5.2
/**
 * @brief An antiderivative's options as cfg_expr.h's knobs give them, as C++'s
 *        expr_antiderivative_options made by default are.
 *
 * @return the options.
 */
D_NODISCARD D_INLINE
struct dj_math_expr_antiderivative_options
d_math_expr_antiderivative_options_default(void)
{
    // each member set below
    struct dj_math_expr_antiderivative_options options;

    options.logarithm = D_CFG_MATH_EXPR_ANTIDERIVATIVE_LOGARITHM;
    options.generic   = D_CFG_MATH_EXPR_ANTIDERIVATIVE_GENERIC;
    options.proved    = (D_CFG_MATH_EXPR_ANTIDERIVATIVE_PROVED != 0);
    options.steps     = (size_t)(D_CFG_MATH_EXPR_ANTIDERIVATIVE_STEPS);

    return options;
}


#endif  // DJINTERP_C_MATH_EXPR_OPTIONS_H
