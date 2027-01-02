/*******************************************************************************
* djinterp [math]                                          summation_options.hpp
*
* The options of summation.hpp's sums, series, limits and Taylor polynomials,
* in a file of their own, as the guides' rule of 2026.12.20 has options another
* header reads: summation.hpp and the handle's members, expr.hpp's, read them,
* and an expr_context carries them to a text's own calls (binder.hpp). A finite
* sum's: its summation. An infinite series': its method, its most terms, its
* tolerance and what that is relative to, and the precision it works in; and
* the report it may be asked for. A limit's: its side, its method, by rules or
* numerically, the precision, the first step and the tolerance of a numeric
* one, how far the rules go and what they take for granted; and its report. A
* Taylor polynomial's: its coefficients, terms or numbers. And when a compiled
* term compiles what these work in. Each default is cfg_expr.h's knob's, or
* chosen for the type where it is a number of the type's own (chunk 100).
*   LEVELS. C++11 and up, by the owner's ruling N1: below C++11 every header
* of math/expr/ is empty.
*
* HOW TO USE
* ----------
*   Included by summation.hpp, and so by expr.hpp; a caller reaches it
* through either. Make the options, set what is to differ, and pass them:
*     m::expr_limit_options from_right(m::expr_limit_side::right);
*     m::parse("x * log(x)").limit<double>("x", 0, m::expr_bindings(),
*                                          from_right);
*
* OPTIONS
* -------
*   expr_sum_options: summation, an expr_summation. expr_series_options:
* method, an expr_series_method; terms, the most it adds, from 1; tolerance,
* relative, or where that is 0 epsilons, a number of the type's epsilon;
* relative_to, an expr_series_scale; precision, an expr_working_precision; and
* exact, whether one of a rational sum is it, as a value.
*   expr_limit_options: side, an expr_limit_side; method, an
* expr_limit_method; precision, an expr_working_precision; step, the first, 0
* to choose it for the point; tolerance and epsilons, as a series'; steps, the
* most the rules make; and generic, whether they take another variable's part
* for a number that is not 0.
*   expr_taylor_options: coefficients, an expr_coefficients; and precision.
* expr_compiling, which expr_compile takes: when a term's bodies are compiled
* in their working precision.
*
* CONFIGURATION
* -------------
*   cfg_expr.h's D_CFG_MATH_EXPR_SUMMATION, _SERIES, _SERIES_TERMS,
* _SERIES_PRECISION, _SERIES_TOLERANCE, _SERIES_EPSILONS, _SERIES_SCALE,
* _SERIES_EXACT, _LIMIT, _LIMIT_SIDE, _LIMIT_PRECISION, _LIMIT_TOLERANCE,
* _LIMIT_EPSILONS, _LIMIT_STEPS, _LIMIT_GENERIC, _TAYLOR_COEFFICIENTS and
* _BODIES give the options made by default: compensated summation; every
* method, 2^20 terms, pairs of doubles, a tolerance of 16 epsilons of the
* answer, and exact sums where they are known; a limit from both sides, by
* rules, and in pairs to 16 epsilons where they do not know; symbolic
* coefficients; and bodies compiled with their term. It compiles from C++11,
* as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/summation_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE FINITE SUM
    --------------
    1.  expr_summation
    2.  expr_sum_options
2.  THE INFINITE SERIES
    -------------------
    1.  expr_series_method
    2.  expr_working_precision
    3.  expr_series_scale
    4.  expr_series_options
    5.  expr_series_report
3.  THE LIMIT
    ---------
    1.  expr_limit_side
    2.  expr_limit_method
    3.  expr_limit_options
    4.  expr_limit_report
4.  THE TAYLOR POLYNOMIAL
    ---------------------
    1.  expr_coefficients
    2.  expr_taylor_options
5.  A COMPILED TERM'S BODIES
    ------------------------
    1.  expr_compiling
    2.  expr_tolerance_of
        expr_tolerance_over
*/

#ifndef DJINTERP_MATH_EXPR_SUMMATION_OPTIONS_HPP
#define DJINTERP_MATH_EXPR_SUMMATION_OPTIONS_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cmath>    // std::sqrt
#include <cstddef>  // std::size_t
// djinterp
#include "../../config/cpp/expr/cfg_expr.h"  // D_CFG_MATH_EXPR_SUMMATION,
                                             // D_CFG_MATH_EXPR_SERIES*, ...
#include "../math_common.hpp"                // NS_MATH


NS_DJINTERP
NS_MATH

// the tolerances, floating-point literals no directive can read
D_STATIC_ASSERT(( ((D_CFG_MATH_EXPR_SERIES_TOLERANCE) >= 0.0L) &&
                  ((D_CFG_MATH_EXPR_SERIES_TOLERANCE) < 1.0L) ),
                "cfg_expr.h: D_CFG_MATH_EXPR_SERIES_TOLERANCE must be from 0 "
                "to below 1.");
D_STATIC_ASSERT(( ((D_CFG_MATH_EXPR_LIMIT_TOLERANCE) >= 0.0L) &&
                  ((D_CFG_MATH_EXPR_LIMIT_TOLERANCE) < 1.0L) ),
                "cfg_expr.h: D_CFG_MATH_EXPR_LIMIT_TOLERANCE must be from 0 "
                "to below 1.");


//==============================================================================
// 1.  THE FINITE SUM
//==============================================================================

// 1.1
// expr_summation
//   enum: how a finite sum adds its terms: in the sum's type, plainly or
// compensated; or the terms and the sum in pairs of doubles, rounded once, as
// a product's then are too, compensated where they have no value there.
// cfg_expr.h's values are these.
enum class expr_summation
{
    plain       = D_CFG_MATH_EXPR_SUMMATION_PLAIN,        // 1
    compensated = D_CFG_MATH_EXPR_SUMMATION_COMPENSATED,  // 2
    pairs       = D_CFG_MATH_EXPR_SUMMATION_PAIRS         // 3
};

// 1.2
// expr_sum_options
//   struct: a finite sum's options: its summation. Made by default, it is
// cfg_expr.h's knob's.
struct expr_sum_options
{
    expr_summation summation;

    // the knob's summation.
    expr_sum_options() D_NOEXCEPT
        : summation(static_cast<expr_summation>(D_CFG_MATH_EXPR_SUMMATION))
    {}

    // _summation.
    explicit expr_sum_options(
        expr_summation _summation
    ) D_NOEXCEPT
        : summation(_summation)
    {}
};


//==============================================================================
// 2.  THE INFINITE SERIES
//==============================================================================

// 2.1
// expr_series_method
//   enum: how an infinite series is summed (series_method.hpp), each once
// adding its first terms is not enough: by adding on; by Levin's
// u-transformation or Wynn's epsilon algorithm of its partial sums; by Cohen,
// Villegas and Zagier's rule for alternating terms; by van Wijngaarden's
// condensation of terms of one sign; or by each its terms allow, the best
// taken. cfg_expr.h's values are these.
enum class expr_series_method
{
    direct      = D_CFG_MATH_EXPR_SERIES_DIRECT,       // 1
    levin       = D_CFG_MATH_EXPR_SERIES_LEVIN,        // 2
    epsilon     = D_CFG_MATH_EXPR_SERIES_EPSILON,      // 3
    alternating = D_CFG_MATH_EXPR_SERIES_ALTERNATING,  // 4
    condensed   = D_CFG_MATH_EXPR_SERIES_CONDENSED,    // 5
    automatic   = D_CFG_MATH_EXPR_SERIES_AUTOMATIC     // 6
};

// 2.2
// expr_working_precision
//   enum: what an infinite series' terms and methods, or a numeric limit's
// values, are computed in: the answer's own type; long double; or pairs of
// doubles (pair.hpp), 106 bits. A term that has no value in one, a function of
// the caller's own in pairs, or loses it past double's range, is computed in
// the next one down, and a call that loses it past every range has none; pairs
// are long double where double is not evaluated in double. And what a term
// itself is computed in (expr_context's precision), which may be pairs where
// they are needed: elsewhere needed is pairs. cfg_expr.h's values are these.
enum class expr_working_precision
{
    own    = D_CFG_MATH_EXPR_PRECISION_OWN,    // 1
    wide   = D_CFG_MATH_EXPR_PRECISION_WIDE,   // 2
    pairs  = D_CFG_MATH_EXPR_PRECISION_PAIRS,  // 3
    needed = D_CFG_MATH_EXPR_PRECISION_NEEDED  // 4
};

// 2.3
// expr_series_scale
//   enum: what an infinite series' tolerance is relative to: its sum, so that
// one of 0 is refused, no digit of it known; or the sum of its terms'
// magnitudes, of those read. cfg_expr.h's values are these.
enum class expr_series_scale
{
    answer = D_CFG_MATH_EXPR_SCALE_ANSWER,  // 1
    terms  = D_CFG_MATH_EXPR_SCALE_TERMS    // 2
};

// 2.4
// expr_series_options
//   struct: an infinite series' options: its method; the most terms it adds,
// from 1; its relative tolerance, the greatest estimate of its error it is
// given with, or where that is 0 as many of the answer's type's epsilon, and
// for 0 of them 2^(-digits / 2): a sum is computed to the type's last place
// where it can be, whatever these say; what that is relative to; the precision
// it works in; and whether as a value one whose sum is a rational number is
// that number (series_exact.hpp). Made by default, each is cfg_expr.h's
// knob's.
struct expr_series_options
{
    expr_series_method     method;
    std::size_t            terms;
    long double            tolerance;
    std::size_t            epsilons;
    expr_series_scale      relative_to;
    expr_working_precision precision;
    bool                   exact;

    // the knobs' method and the rest.
    expr_series_options() D_NOEXCEPT
        : method(static_cast<expr_series_method>(D_CFG_MATH_EXPR_SERIES)),
          terms(D_CFG_MATH_EXPR_SERIES_TERMS),
          tolerance(D_CFG_MATH_EXPR_SERIES_TOLERANCE),
          epsilons(D_CFG_MATH_EXPR_SERIES_EPSILONS),
          relative_to(static_cast<expr_series_scale>(
              D_CFG_MATH_EXPR_SERIES_SCALE)),
          precision(static_cast<expr_working_precision>(
              D_CFG_MATH_EXPR_SERIES_PRECISION)),
          exact(D_CFG_MATH_EXPR_SERIES_EXACT != 0)
    {}

    // _method, the rest as made by default.
    explicit expr_series_options(
        expr_series_method _method
    ) D_NOEXCEPT
        : method(_method),
          terms(D_CFG_MATH_EXPR_SERIES_TERMS),
          tolerance(D_CFG_MATH_EXPR_SERIES_TOLERANCE),
          epsilons(D_CFG_MATH_EXPR_SERIES_EPSILONS),
          relative_to(static_cast<expr_series_scale>(
              D_CFG_MATH_EXPR_SERIES_SCALE)),
          precision(static_cast<expr_working_precision>(
              D_CFG_MATH_EXPR_SERIES_PRECISION)),
          exact(D_CFG_MATH_EXPR_SERIES_EXACT != 0)
    {}
};

// 2.5
// expr_series_report
//   struct: what an infinite series tells of its sum, where it is asked: the
// estimate of its error, an infinity where it has none; the terms read; the
// method that gave it; and the precision it worked in. Its error is an
// estimate, not a bound: no method knows a series it reads some terms of.
struct expr_series_report
{
    long double            error;
    std::size_t            terms;
    expr_series_method     method;
    expr_working_precision precision;

    // no error, no term.
    expr_series_report() D_NOEXCEPT
        : error(0.0L),
          terms(0),
          method(expr_series_method::direct),
          precision(expr_working_precision::own)
    {}
};


//==============================================================================
// 3.  THE LIMIT
//==============================================================================

// 3.1
// expr_limit_side
//   enum: the side a limit is taken from: both, which must agree, below
// the point, or above it; at an infinite point, the one side there is.
// cfg_expr.h's values are these.
enum class expr_limit_side
{
    both  = D_CFG_MATH_EXPR_LIMIT_BOTH,   // 1
    left  = D_CFG_MATH_EXPR_LIMIT_LEFT,   // 2
    right = D_CFG_MATH_EXPR_LIMIT_RIGHT   // 3
};

// 3.2
// expr_limit_method
//   enum: how a limit is found: numerically, by the values at steps that halve
// towards the point (summation_method.hpp); by rules, exactly, as a term
// (limit_exact.hpp), one they do not know having no value; or by the rules
// first. cfg_expr.h's values are these.
enum class expr_limit_method
{
    numeric   = D_CFG_MATH_EXPR_LIMIT_NUMERIC,    // 1
    symbolic  = D_CFG_MATH_EXPR_LIMIT_SYMBOLIC,   // 2
    automatic = D_CFG_MATH_EXPR_LIMIT_AUTOMATIC   // 3
};

// 3.3
// expr_limit_options
//   struct: a limit's options: its side; its method; the precision a numeric
// one works in, and the value of one by the rules is computed in; a numeric
// one's first step from the point, halved at each step after, 0 to choose an
// eighth of the greater of 1 and the point's magnitude, or 1/8 in 1/x at an
// infinite point; its relative tolerance, or where that is 0 as many
// of the type's epsilon, and for 0 of them 2^(-digits / 2); the most products
// the rules make before they give a limit up, 0 for any number; and whether
// they take a part that reads another variable, and that is not known to be 0,
// for a number that is not. Made by default, each is cfg_expr.h's knob's, the
// step 0.
struct expr_limit_options
{
    expr_limit_side        side;
    expr_limit_method      method;
    expr_working_precision precision;
    long double            step;
    long double            tolerance;
    std::size_t            epsilons;
    std::size_t            steps;
    bool                   generic;

    // the knobs' side and the rest.
    expr_limit_options() D_NOEXCEPT
        : side(static_cast<expr_limit_side>(D_CFG_MATH_EXPR_LIMIT_SIDE)),
          method(static_cast<expr_limit_method>(D_CFG_MATH_EXPR_LIMIT)),
          precision(static_cast<expr_working_precision>(
              D_CFG_MATH_EXPR_LIMIT_PRECISION)),
          step(0.0L),
          tolerance(D_CFG_MATH_EXPR_LIMIT_TOLERANCE),
          epsilons(D_CFG_MATH_EXPR_LIMIT_EPSILONS),
          steps(D_CFG_MATH_EXPR_LIMIT_STEPS),
          generic(D_CFG_MATH_EXPR_LIMIT_GENERIC != 0)
    {}

    // _side, and _method, the rest as made by default.
    explicit expr_limit_options(
        expr_limit_side   _side,
        expr_limit_method _method =
            static_cast<expr_limit_method>(D_CFG_MATH_EXPR_LIMIT)
    ) D_NOEXCEPT
        : side(_side),
          method(_method),
          precision(static_cast<expr_working_precision>(
              D_CFG_MATH_EXPR_LIMIT_PRECISION)),
          step(0.0L),
          tolerance(D_CFG_MATH_EXPR_LIMIT_TOLERANCE),
          epsilons(D_CFG_MATH_EXPR_LIMIT_EPSILONS),
          steps(D_CFG_MATH_EXPR_LIMIT_STEPS),
          generic(D_CFG_MATH_EXPR_LIMIT_GENERIC != 0)
    {}
};

// 3.4
// expr_limit_report
//   struct: what a limit tells of itself, where it is asked: the method that
// gave it, the rules' or the numeric one; of the numeric one the estimate of
// its error, the greater of its sides'; and the precision it worked in, or its
// value was computed in.
struct expr_limit_report
{
    long double            error;
    expr_limit_method      method;
    expr_working_precision precision;

    // no error, by the rules.
    expr_limit_report() D_NOEXCEPT
        : error(0.0L),
          method(expr_limit_method::symbolic),
          precision(expr_working_precision::own)
    {}
};


//==============================================================================
// 4.  THE TAYLOR POLYNOMIAL
//==============================================================================

// 4.1
// expr_coefficients
//   enum: what a Taylor polynomial's coefficients are: terms, exact where the
// term's derivatives at the point are; or numbers, long doubles computed with
// no derivative (taylor_method.hpp), where the term and the point read no
// other variable, and terms where they do. cfg_expr.h's values are these.
enum class expr_coefficients
{
    symbolic = D_CFG_MATH_EXPR_TAYLOR_SYMBOLIC,  // 1
    numbers  = D_CFG_MATH_EXPR_TAYLOR_NUMBERS    // 2
};

// 4.2
// expr_taylor_options
//   struct: a Taylor polynomial's options: its coefficients; and the precision
// numbers are computed in, pairs of doubles by default. Made by default, the
// coefficients are cfg_expr.h's knob's.
struct expr_taylor_options
{
    expr_coefficients      coefficients;
    expr_working_precision precision;

    // the knob's coefficients.
    expr_taylor_options() D_NOEXCEPT
        : coefficients(static_cast<expr_coefficients>(
              D_CFG_MATH_EXPR_TAYLOR_COEFFICIENTS)),
          precision(expr_working_precision::pairs)
    {}

    // _coefficients.
    explicit expr_taylor_options(
        expr_coefficients _coefficients
    ) D_NOEXCEPT
        : coefficients(_coefficients),
          precision(expr_working_precision::pairs)
    {}
};


//==============================================================================
// 5.  A COMPILED TERM'S BODIES
//==============================================================================

// 5.1
// expr_compiling
//   enum: when a compiled term compiles the body of a series, a limit, an
// integral or a sum in its working precision, and finds a limit by the rules:
// with the term, so that a run compiles nothing; at the first run that asks for
// it, kept for the others; or at each that does. cfg_expr.h's values are these.
enum class expr_compiling
{
    with_term    = D_CFG_MATH_EXPR_BODIES_WITH_TERM,     // 1
    at_first_run = D_CFG_MATH_EXPR_BODIES_AT_FIRST_RUN,  // 2
    at_each_run  = D_CFG_MATH_EXPR_BODIES_AT_EACH_RUN    // 3
};

NS_INTERNAL

    // 5.2
    // expr_tolerance_of
    //   function: the relative tolerance of an answer in a type whose epsilon
    // is _unit: _tolerance, or where that is 0 _epsilons of it, and for none
    // of them 2^(-digits / 2).
    inline long double
    expr_tolerance_of(
        long double _tolerance,
        std::size_t _epsilons,
        long double _unit
    )
    {
        // a tolerance given
        if (_tolerance > 0.0L)
        {
            return _tolerance;
        }

        return ( (_epsilons > 0)
                     ? static_cast<long double>(_epsilons) * _unit
                     : std::sqrt(_unit / 2.0L) );
    }

    // expr_tolerance_over
    //   function: _tolerance, or where that is 0 and what it stands for is less
    // than values _blur off, relatively, allow, 16 times that.
    inline long double
    expr_tolerance_over(
        long double _tolerance,
        std::size_t _epsilons,
        long double _unit,
        long double _blur
    )
    {
        const long double least = 16.0L * _blur;

        return ( ( (_tolerance == 0.0L) &&
                   (expr_tolerance_of(0.0L, _epsilons, _unit) < least) )
                     ? least
                     : _tolerance );
    }

NS_END  // internal

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_SUMMATION_OPTIONS_HPP
