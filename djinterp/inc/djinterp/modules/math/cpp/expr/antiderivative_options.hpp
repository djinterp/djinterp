/*******************************************************************************
* djinterp [math]                                     antiderivative_options.hpp
*
* What an antiderivative is asked for (antiderivative.hpp): how a logarithm it
* makes is written, what becomes of a number that may be 0, whether an answer is
* proved before it is given, and how long it may be looked for.
*   Each choice is an option taken at run time, its default a knob's
* (cfg_expr.h), so that both ways the owner asked for are there: a program
* built to one, or a call that asks for another.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp. Make an expr_antiderivative_options, whose members
* are the knobs' defaults, change the ones wanted, and pass it to
* expr_antiderivative or to the handle's antiderivative.
*
* OPTIONS
* -------
*   expr_antiderivative_options: logarithm, generic, proved and steps, each
* described below.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_EXPR_ANTIDERIVATIVE_LOGARITHM, _GENERIC, _PROVED and _STEPS
* (cfg_expr.h) give the options' defaults. It compiles from C++11, as the
* run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/antiderivative_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ANTIDERIVATIVE
    ------------------
    1.  expr_logarithm
    2.  expr_generic
    3.  expr_antiderivative_options
*/

#ifndef DJINTERP_MATH_EXPR_ANTIDERIVATIVE_OPTIONS_HPP
#define DJINTERP_MATH_EXPR_ANTIDERIVATIVE_OPTIONS_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../config/cpp/expr/cfg_expr.h"  // D_CFG_MATH_EXPR_ANTIDERIVATIVE_*
#include "../math_common.hpp"                // NS_MATH


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE ANTIDERIVATIVE
//==============================================================================

// 1.1
// expr_logarithm
//   enum: how a logarithm an integral makes is written, as 1 / x's is, whose
// derivative is the same whichever: by the variables' domains, log(abs(u)) of
// a u known real but not known above 0, and log(u) otherwise; log(u) always;
// or log(abs(u)) always. A logarithm the integrand has is written as it was.
// cfg_expr.h's values are these.
enum class expr_logarithm
{
    declared  = D_CFG_MATH_EXPR_LOGARITHM_DECLARED,   // 1
    plain     = D_CFG_MATH_EXPR_LOGARITHM_PLAIN,      // 2
    magnitude = D_CFG_MATH_EXPR_LOGARITHM_MAGNITUDE   // 3
};

// 1.2
// expr_generic
//   enum: what becomes of a part that does not read the variable, would divide,
// and is not known not to be 0, as n + 1 of x ^ n: the antiderivative is
// refused; or the part is taken not to be 0, and the caller told which were
// (expr_antiderivative_report's assumed); or the answer has a case for where it
// is, piecewise(when(n == -1, log(x)), otherwise(x ^ (n + 1) / (n + 1))).
// cfg_expr.h's values are these.
enum class expr_generic
{
    refused = D_CFG_MATH_EXPR_GENERIC_REFUSED,  // 1
    assumed = D_CFG_MATH_EXPR_GENERIC_ASSUMED,  // 2
    cases   = D_CFG_MATH_EXPR_GENERIC_CASES     // 3
};

// 1.3
// expr_antiderivative_options
//   struct: an antiderivative's options: how a logarithm it makes is written;
// what becomes of what may be 0 where it would divide; whether an answer is
// given only once its derivative is known to be the term, and an integral
// across a jump once the one computed agrees, or as the rules make it, in some
// three fifths of the time; and the most products it may make as it is looked
// for, 0 for any number.
//   Made by default, each is cfg_expr.h's knob's.
struct expr_antiderivative_options
{
    expr_logarithm logarithm;
    expr_generic   generic;
    bool           proved;
    std::size_t    steps;

    // the knobs' choices.
    expr_antiderivative_options() D_NOEXCEPT
        : logarithm(static_cast<expr_logarithm>(
              D_CFG_MATH_EXPR_ANTIDERIVATIVE_LOGARITHM)),
          generic(static_cast<expr_generic>(
              D_CFG_MATH_EXPR_ANTIDERIVATIVE_GENERIC)),
          proved(D_CFG_MATH_EXPR_ANTIDERIVATIVE_PROVED != 0),
          steps(D_CFG_MATH_EXPR_ANTIDERIVATIVE_STEPS)
    {}

    // _logarithm, the rest as made by default.
    explicit expr_antiderivative_options(
        expr_logarithm _logarithm
    ) D_NOEXCEPT
        : logarithm(_logarithm),
          generic(static_cast<expr_generic>(
              D_CFG_MATH_EXPR_ANTIDERIVATIVE_GENERIC)),
          proved(D_CFG_MATH_EXPR_ANTIDERIVATIVE_PROVED != 0),
          steps(D_CFG_MATH_EXPR_ANTIDERIVATIVE_STEPS)
    {}
};

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_ANTIDERIVATIVE_OPTIONS_HPP
