/*******************************************************************************
* djinterp [math]                                         derivative_options.hpp
*
* How a symbolic derivative is written (derivative.hpp): of a quotient, whose
* derivative has forms of one value that differ in length and in the digits a
* value computed of them keeps.
*   Which is the best depends on where it is computed. With one more power
* beneath, the default, a derivative's parts stay apart, and may cancel where it
* is far smaller than they are. One fraction over the least power has fewer of
* them, and a sixth derivative a third of the length; it loses more digits where
* the function is 0 / 0 close by, as log(x) / (x - 1) is at 1. Beside a pole the
* two are even. evaluate.hpp's precision is the way to have the digits of
* either.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp. Make an expr_derivative_options, whose member is
* the knob's default, change it, and pass it to expr_derivative, expr_gradient
* or the handle's diff.
*
* OPTIONS
* -------
*   expr_derivative_options: form, described below.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_EXPR_DERIVATIVE_FORM (cfg_expr.h) gives the option's default. It
* compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/derivative_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE DERIVATIVE
    --------------
    1.  expr_derivative_form
    2.  expr_derivative_options
*/

#ifndef DJINTERP_MATH_EXPR_DERIVATIVE_OPTIONS_HPP
#define DJINTERP_MATH_EXPR_DERIVATIVE_OPTIONS_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../config/cpp/expr/cfg_expr.h"  // D_CFG_MATH_EXPR_DERIVATIVE_*
#include "../math_common.hpp"                // NS_MATH


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE DERIVATIVE
//==============================================================================

// 1.1
// expr_derivative_form
//   enum: how the derivative of a quotient a / b is written: a' / b less a * v'
// n / (b * v) for each factor v ^ n of b, apart or over b by every v, the
// shortest; (b * a' - a * b') / b ^ 2, a textbook's; or one fraction, all of it
// over b by every v, what is above multiplied out. cfg_expr.h's values are
// these.
enum class expr_derivative_form
{
    powers   = D_CFG_MATH_EXPR_DERIVATIVE_POWERS,   // 1
    square   = D_CFG_MATH_EXPR_DERIVATIVE_SQUARE,   // 2
    fraction = D_CFG_MATH_EXPR_DERIVATIVE_FRACTION  // 3
};

// 1.2
// expr_derivative_options
//   struct: a derivative's options: the form of a quotient's.
//   Made by default, it is cfg_expr.h's knob's.
struct expr_derivative_options
{
    expr_derivative_form form;

    // the knob's choice.
    expr_derivative_options() D_NOEXCEPT
        : form(static_cast<expr_derivative_form>(
              D_CFG_MATH_EXPR_DERIVATIVE_FORM))
    {}

    // _form.
    explicit expr_derivative_options(
        expr_derivative_form _form
    ) D_NOEXCEPT
        : form(_form)
    {}
};

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_DERIVATIVE_OPTIONS_HPP
