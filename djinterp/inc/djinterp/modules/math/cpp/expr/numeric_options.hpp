/*******************************************************************************
* djinterp [math]                                            numeric_options.hpp
*
* The options of numeric.hpp's numeric calculus, in a file of their own, as
* the guides' rule of 2026.12.20 has options another header reads: numeric.hpp
* and the handle's members, expr.hpp's, read them. A definite integral's: its
* rule, the subintervals of the composite rules, Romberg's most levels and
* its tolerance. A derivative at a point's: its difference and its step.
* Each default is cfg_expr.h's knob's, or chosen for the type where it is a
* number of the type's own (chunk 99, S700 to S709).
*   LEVELS. C++11 and up, by the owner's ruling N1: below C++11 every header
* of math/expr/ is empty.
*
* HOW TO USE
* ----------
*   Included by numeric.hpp, and so by expr.hpp; a caller reaches it through
* either. Make the options, set what is to differ, and pass them:
*     m::expr_quadrature_options rule;
*     rule.rule      = m::expr_quadrature::gauss_legendre5;
*     m::parse("exp(x)").integrate<double>("x", 0, 1, m::expr_bindings(),
*                                          rule);
*
* OPTIONS
* -------
*   expr_quadrature_options: rule, an expr_quadrature; subintervals, the
* trapezoidal and Simpson's rules', from 1; levels, Romberg's most, from 2;
* and tolerance, Romberg's relative one, 0 to choose it for the type, below 0
* to take every level. expr_difference_options: method, an expr_difference;
* and step, 0 to choose it for the type.
*
* CONFIGURATION
* -------------
*   cfg_expr.h's D_CFG_MATH_EXPR_QUADRATURE, _QUADRATURE_SUBINTERVALS,
* _QUADRATURE_LEVELS and D_CFG_MATH_EXPR_DIFFERENCE give the options made by
* default: Romberg's rule, 128 subintervals, 20 levels, and Ridders'
* difference. It compiles from C++11, as the run-time language does, and is
* empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/numeric_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE INTEGRAL
    ------------
    1.  expr_quadrature
    2.  expr_quadrature_options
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


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE INTEGRAL
//==============================================================================

// 1.1
// expr_quadrature
//   enum: the rule a definite integral takes, calculus/integration.hpp's,
// computed in the integral's type; cfg_expr.h's values are these.
enum class expr_quadrature
{
    trapezoid       = D_CFG_MATH_EXPR_QUADRATURE_TRAPEZOID,       // 1
    simpson         = D_CFG_MATH_EXPR_QUADRATURE_SIMPSON,         // 2
    gauss_legendre5 = D_CFG_MATH_EXPR_QUADRATURE_GAUSS_LEGENDRE5, // 3
    romberg         = D_CFG_MATH_EXPR_QUADRATURE_ROMBERG          // 4
};

// 1.2
// expr_quadrature_options
//   struct: a definite integral's options: its rule; the subintervals of
// the trapezoidal and Simpson's rules, from 1, Simpson's made even; the
// most levels Romberg's extrapolation takes, from 2; and its relative
// tolerance: two levels whose diagonals agree within it end it, a level
// from the sixth on; 0 chooses 2^(-3 digits / 4) of the type, and one below
// 0 takes every level, as calculus/integration.hpp's romberg<Levels> does.
// Made by default, each is cfg_expr.h's knob's, the tolerance 0.
struct expr_quadrature_options
{
    expr_quadrature rule;
    std::size_t     subintervals;
    std::size_t     levels;
    long double     tolerance;

    // the knobs' rule, subintervals and levels; the tolerance the type's.
    expr_quadrature_options() D_NOEXCEPT
        : rule(static_cast<expr_quadrature>(D_CFG_MATH_EXPR_QUADRATURE)),
          subintervals(D_CFG_MATH_EXPR_QUADRATURE_SUBINTERVALS),
          levels(D_CFG_MATH_EXPR_QUADRATURE_LEVELS),
          tolerance(0.0L)
    {}

    // _rule, the rest as made by default.
    explicit expr_quadrature_options(
        expr_quadrature _rule
    ) D_NOEXCEPT
        : rule(_rule),
          subintervals(D_CFG_MATH_EXPR_QUADRATURE_SUBINTERVALS),
          levels(D_CFG_MATH_EXPR_QUADRATURE_LEVELS),
          tolerance(0.0L)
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
