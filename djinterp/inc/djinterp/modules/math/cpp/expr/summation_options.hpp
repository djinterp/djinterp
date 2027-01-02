/*******************************************************************************
* djinterp [math]                                          summation_options.hpp
*
* The options of summation.hpp's sums, series and limits, in a file of their
* own, as the guides' rule of 2026.12.20 has options another header reads:
* summation.hpp and the handle's members, expr.hpp's, read them, and an
* expr_context carries them to a text's own calls (binder.hpp). A finite
* sum's: its summation. An infinite series': its method, its most terms, its
* tolerance and what that is relative to, and the precision it works in; and
* the report it may be asked for. A limit's: its side, its first step and
* its tolerance. Each
* default is cfg_expr.h's knob's, or chosen for the type where it is a
* number of the type's own (chunk 100).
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
* method, an expr_series_method; terms, the most it adds, from 1;
* tolerance, relative, 0 to choose it for the type; relative_to, an
* expr_series_scale; precision, an expr_working_precision; and exact, whether
* one of a rational sum is it, as a value.
* expr_limit_options:
* side, an expr_limit_side; step, the first, 0 to choose it for the point;
* and tolerance, relative, 0 to choose it for the type.
*
* CONFIGURATION
* -------------
*   cfg_expr.h's D_CFG_MATH_EXPR_SUMMATION, _SERIES, _SERIES_TERMS,
* _SERIES_PRECISION, _SERIES_SCALE, _SERIES_EXACT and _LIMIT_SIDE give the
* options made by default: compensated summation; every method, 2^20 terms,
* pairs of doubles, a tolerance relative to the answer, and exact sums where
* they are known; and both sides. It compiles from C++11, as the run-time
* language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/summation_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.22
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
    2.  expr_limit_options
*/

#ifndef DJINTERP_MATH_EXPR_SUMMATION_OPTIONS_HPP
#define DJINTERP_MATH_EXPR_SUMMATION_OPTIONS_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../config/cpp/expr/cfg_expr.h"  // D_CFG_MATH_EXPR_SUMMATION,
                                             // D_CFG_MATH_EXPR_SERIES*, ...
#include "../math_common.hpp"                // NS_MATH


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE FINITE SUM
//==============================================================================

// 1.1
// expr_summation
//   enum: how a finite sum adds its terms, in the sum's type; cfg_expr.h's
// values are these.
enum class expr_summation
{
    plain       = D_CFG_MATH_EXPR_SUMMATION_PLAIN,       // 1
    compensated = D_CFG_MATH_EXPR_SUMMATION_COMPENSATED  // 2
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
//   enum: what an infinite series' terms and methods are computed in: the
// answer's own type; long double; or pairs of doubles (pair.hpp), 106 bits. A
// term that has no value in one, a function of the caller's own in pairs or a
// power past double's range, is computed in the next one down; pairs are long
// double where double is not evaluated in double. cfg_expr.h's values are
// these.
enum class expr_working_precision
{
    own   = D_CFG_MATH_EXPR_PRECISION_OWN,   // 1
    wide  = D_CFG_MATH_EXPR_PRECISION_WIDE,  // 2
    pairs = D_CFG_MATH_EXPR_PRECISION_PAIRS  // 3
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
// given with, 0 to choose 2^(-digits / 2) of the type: a sum is computed to
// the type's last place where it can be, whatever this says; what that is
// relative to; the precision it works in; and whether as a value one whose
// sum is a rational number is that number (series_exact.hpp). Made by
// default, each is cfg_expr.h's knob's, the tolerance 0.
struct expr_series_options
{
    expr_series_method     method;
    std::size_t            terms;
    long double            tolerance;
    expr_series_scale      relative_to;
    expr_working_precision precision;
    bool                   exact;

    // the knobs' method and the rest; the type's tolerance.
    expr_series_options() D_NOEXCEPT
        : method(static_cast<expr_series_method>(D_CFG_MATH_EXPR_SERIES)),
          terms(D_CFG_MATH_EXPR_SERIES_TERMS),
          tolerance(0.0L),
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
          tolerance(0.0L),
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
// expr_limit_options
//   struct: a limit's options: its side; its first step from the point,
// halved at each step after, 0 to choose an eighth of the greater of 1 and
// the point's magnitude, or 1/8 in 1/x at an infinite point; and its
// relative tolerance, 0 to choose 2^(-digits / 2) of the type. Made by
// default, the side is cfg_expr.h's knob's, the step and tolerance 0.
struct expr_limit_options
{
    expr_limit_side side;
    long double     step;
    long double     tolerance;

    // the knob's side; the step and tolerance the type's.
    expr_limit_options() D_NOEXCEPT
        : side(static_cast<expr_limit_side>(D_CFG_MATH_EXPR_LIMIT_SIDE)),
          step(0.0L),
          tolerance(0.0L)
    {}

    // _side, the rest as made by default.
    explicit expr_limit_options(
        expr_limit_side _side
    ) D_NOEXCEPT
        : side(_side),
          step(0.0L),
          tolerance(0.0L)
    {}
};

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_SUMMATION_OPTIONS_HPP
