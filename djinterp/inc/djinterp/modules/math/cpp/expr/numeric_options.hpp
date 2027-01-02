/*******************************************************************************
* djinterp [math]                                            numeric_options.hpp
*
* The options of numeric.hpp's numeric calculus, in a file of their own, as
* the guides' rule of 2026.12.20 has options another header reads: numeric.hpp
* and the handle's members, expr.hpp's, read them, and so does an integral in
* a text (expr_common_options.hpp's expr_context). A definite integral's: its
* rule, the subintervals of the composite rules, Romberg's most levels, the
* first pieces and the most points of a rule that adapts, its working
* precision, and its tolerance and what that is relative to; and what an
* integral tells of itself. A derivative at a point's: its difference and its
* step. Each default is cfg_expr.h's knob's, or chosen for the type where it
* is a number of the type's own (chunk 99, S700 to S709; chunk 108).
*   LEVELS. C++11 and up, by the owner's ruling N1: below C++11 every header
* of math/expr/ is empty.
*
* HOW TO USE
* ----------
*   Included by numeric.hpp, and so by expr.hpp; a caller reaches it through
* either. Make the options, set what is to differ, and pass them:
*     m::expr_quadrature_options rule;
*     rule.rule      = m::expr_quadrature::double_exponential;
*     rule.tolerance = 1.0e-10L;
*     m::parse("exp(x)").integrate<double>("x", 0, 1, m::expr_bindings(),
*                                          rule);
*
* OPTIONS
* -------
*   expr_quadrature_options: rule, an expr_quadrature; subintervals, the
* trapezoidal and Simpson's rules', from 1; levels, Romberg's most, from 2;
* pieces, a rule's that adapts first, from 1; points, its most, from 1;
* precision, an expr_working_precision, its own; tolerance, relative, 0 to
* choose it for the type, by epsilons, below 0 for the last answer, where it
* has an estimate at all, whatever that is; and relative_to, an
* expr_series_scale. expr_difference_options: method, an expr_difference; and
* step, 0 to choose it for the type.
*
* CONFIGURATION
* -------------
*   cfg_expr.h's D_CFG_MATH_EXPR_QUADRATURE, _QUADRATURE_SUBINTERVALS,
* _QUADRATURE_LEVELS, _QUADRATURE_PIECES, _QUADRATURE_POINTS,
* _QUADRATURE_PRECISION, _QUADRATURE_TOLERANCE, _QUADRATURE_EPSILONS and
* _QUADRATURE_SCALE, and D_CFG_MATH_EXPR_DIFFERENCE, give the options made by
* default: automatic, 128 subintervals, 20 levels, 8 pieces, 2^17 points, pairs
* of doubles, 16 epsilons of the integral of the integrand's magnitude, and
* Ridders' difference. It compiles from C++11, as the run-time language does,
* and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/numeric_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE INTEGRAL
    ------------
    1.  expr_quadrature
    2.  expr_quadrature_options
    3.  expr_quadrature_report
2.  THE DERIVATIVE AT A POINT
    -------------------------
    1.  expr_difference
    2.  expr_difference_options
*/

#ifndef DJINTERP_MATH_EXPR_NUMERIC_OPTIONS_HPP
#define DJINTERP_MATH_EXPR_NUMERIC_OPTIONS_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../config/cpp/expr/cfg_expr.h"  // D_CFG_MATH_EXPR_QUADRATURE*,
                                             // D_CFG_MATH_EXPR_DIFFERENCE
#include "../math_common.hpp"                // NS_MATH
#include "./summation_options.hpp"           // expr_series_scale,
                                             // expr_working_precision


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE INTEGRAL
//==============================================================================

// the tolerance, a floating-point literal no directive can read
D_STATIC_ASSERT(( ((D_CFG_MATH_EXPR_QUADRATURE_TOLERANCE) >= 0.0L) &&
                  ((D_CFG_MATH_EXPR_QUADRATURE_TOLERANCE) < 1.0L) ),
                "cfg_expr.h: D_CFG_MATH_EXPR_QUADRATURE_TOLERANCE must be from "
                "0 to below 1.");

// 1.1
// expr_quadrature
//   enum: the rule a definite integral takes: one of
// calculus/integration.hpp's four, over a finite range, computed in the
// integral's type; or one that puts its points where the integrand needs them,
// over a finite range or an infinite one, in the working precision
// (quadrature_method.hpp): Gauss and Kronrod's on pieces halved where the error
// is greatest; the double exponential of each half of the range; Gauss and
// Kronrod's, with an infinite range's far part as the series of the integrals
// between its changes of sign; or automatic, Gauss and Kronrod's, and each of
// the others where the integrand asks for it. cfg_expr.h's values are these.
enum class expr_quadrature
{
    trapezoid          = D_CFG_MATH_EXPR_QUADRATURE_TRAPEZOID,          // 1
    simpson            = D_CFG_MATH_EXPR_QUADRATURE_SIMPSON,            // 2
    gauss_legendre5    = D_CFG_MATH_EXPR_QUADRATURE_GAUSS_LEGENDRE5,    // 3
    romberg            = D_CFG_MATH_EXPR_QUADRATURE_ROMBERG,            // 4
    gauss_kronrod      = D_CFG_MATH_EXPR_QUADRATURE_GAUSS_KRONROD,      // 5
    double_exponential = D_CFG_MATH_EXPR_QUADRATURE_DOUBLE_EXPONENTIAL, // 6
    oscillating        = D_CFG_MATH_EXPR_QUADRATURE_OSCILLATING,        // 7
    automatic          = D_CFG_MATH_EXPR_QUADRATURE_AUTOMATIC           // 8
};

// 1.2
// expr_quadrature_options
//   struct: a definite integral's options: its rule; the subintervals of
// the trapezoidal and Simpson's rules, from 1, Simpson's made even; the
// most levels Romberg's extrapolation takes, from 2; and of the rules that
// adapt the pieces they begin with, from 1, the points they may read the
// integrand at before they give it up, from 1, and the precision they work in.
//   Its relative tolerance is the greatest estimate of its error it is given
// with: 0 chooses it for the type, as many of its epsilon as epsilons says,
// and for 0 of them 2^(-digits / 2); of Romberg's 2^(-3 digits / 4), two levels
// whose diagonals agree within it ending it, a level from the sixth on. What it
// is relative to is the answer, or the integral of the integrand's magnitude,
// as Romberg's always is. Below 0 any estimate will do: the last answer is
// given, as calculus/integration.hpp's romberg<Levels> gives its last level's,
// but for an integral that has none, as one of no value has not. A rule that
// adapts computes an integral to the type's last place where it can, or to a
// sixteenth of a tolerance given that is more.
//   Where exact is so, an integral as a value is the rational number an
// antiderivative shows it to be (antiderivative.hpp), sought where what is
// computed is near such a number, in exact_steps steps or fewer, 0 for any
// number of them; but not where D_CFG_MATH_EXPR_QUADRATURE_EXACT is 0, which
// leaves the antiderivatives out.
//   Made by default, each is cfg_expr.h's knob's.
struct expr_quadrature_options
{
    expr_quadrature        rule;
    std::size_t            subintervals;
    std::size_t            levels;
    long double            tolerance;
    std::size_t            pieces;
    std::size_t            points;
    std::size_t            epsilons;
    expr_series_scale      relative_to;
    expr_working_precision precision;
    bool                   exact;
    std::size_t            exact_steps;

    // the knobs' rule and the rest.
    expr_quadrature_options() D_NOEXCEPT
        : rule(static_cast<expr_quadrature>(D_CFG_MATH_EXPR_QUADRATURE)),
          subintervals(D_CFG_MATH_EXPR_QUADRATURE_SUBINTERVALS),
          levels(D_CFG_MATH_EXPR_QUADRATURE_LEVELS),
          tolerance(D_CFG_MATH_EXPR_QUADRATURE_TOLERANCE),
          pieces(D_CFG_MATH_EXPR_QUADRATURE_PIECES),
          points(D_CFG_MATH_EXPR_QUADRATURE_POINTS),
          epsilons(D_CFG_MATH_EXPR_QUADRATURE_EPSILONS),
          relative_to(static_cast<expr_series_scale>(
              D_CFG_MATH_EXPR_QUADRATURE_SCALE)),
          precision(static_cast<expr_working_precision>(
              D_CFG_MATH_EXPR_QUADRATURE_PRECISION)),
          exact(D_CFG_MATH_EXPR_QUADRATURE_EXACT != 0),
          exact_steps(D_CFG_MATH_EXPR_QUADRATURE_EXACT_STEPS)
    {}

    // _rule, the rest as made by default.
    explicit expr_quadrature_options(
        expr_quadrature _rule
    ) D_NOEXCEPT
        : rule(_rule),
          subintervals(D_CFG_MATH_EXPR_QUADRATURE_SUBINTERVALS),
          levels(D_CFG_MATH_EXPR_QUADRATURE_LEVELS),
          tolerance(D_CFG_MATH_EXPR_QUADRATURE_TOLERANCE),
          pieces(D_CFG_MATH_EXPR_QUADRATURE_PIECES),
          points(D_CFG_MATH_EXPR_QUADRATURE_POINTS),
          epsilons(D_CFG_MATH_EXPR_QUADRATURE_EPSILONS),
          relative_to(static_cast<expr_series_scale>(
              D_CFG_MATH_EXPR_QUADRATURE_SCALE)),
          precision(static_cast<expr_working_precision>(
              D_CFG_MATH_EXPR_QUADRATURE_PRECISION)),
          exact(D_CFG_MATH_EXPR_QUADRATURE_EXACT != 0),
          exact_steps(D_CFG_MATH_EXPR_QUADRATURE_EXACT_STEPS)
    {}
};

// 1.3
// expr_quadrature_report
//   struct: what an integral by a rule that adapts tells of itself, where it is
// asked: the estimate of its error, an infinity where it has none; the points
// the integrand was read at; the pieces the range was measured in; and the
// precision it worked in. Its error is an estimate, not a bound: no rule knows
// an integrand it reads some points of. One of the four rules tells nothing:
// an error of 0 and no point.
struct expr_quadrature_report
{
    long double            error;
    std::size_t            points;
    std::size_t            pieces;
    expr_working_precision precision;

    // no error, no point.
    expr_quadrature_report() D_NOEXCEPT
        : error(0.0L),
          points(0),
          pieces(0),
          precision(expr_working_precision::own)
    {}
};


//==============================================================================
// 2.  THE DERIVATIVE AT A POINT
//==============================================================================

// 2.1
// expr_difference
//   enum: the difference a derivative at a point takes: central, forward or
// backward, of one step; or Ridders' extrapolation of central differences;
// cfg_expr.h's values are these.
enum class expr_difference
{
    central  = D_CFG_MATH_EXPR_DIFFERENCE_CENTRAL,   // 1
    forward  = D_CFG_MATH_EXPR_DIFFERENCE_FORWARD,   // 2
    backward = D_CFG_MATH_EXPR_DIFFERENCE_BACKWARD,  // 3
    ridders  = D_CFG_MATH_EXPR_DIFFERENCE_RIDDERS    // 4
};

// 2.2
// expr_difference_options
//   struct: a derivative at a point's options: its difference, and its
// step, 0 to choose it for the type and the point: the epsilon's cube root
// of the central difference, its square root of the forward and backward
// ones, an eighth of Ridders' first, each times the greater of 1 and the
// point's magnitude. Made by default, the difference is cfg_expr.h's knob's
// and the step 0.
struct expr_difference_options
{
    expr_difference method;
    long double     step;

    // the knob's difference; the step the type's.
    expr_difference_options() D_NOEXCEPT
        : method(static_cast<expr_difference>(D_CFG_MATH_EXPR_DIFFERENCE)),
          step(0.0L)
    {}

    // _method, the step the type's.
    explicit expr_difference_options(
        expr_difference _method
    ) D_NOEXCEPT
        : method(_method),
          step(0.0L)
    {}
};

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_NUMERIC_OPTIONS_HPP
