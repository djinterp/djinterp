/*******************************************************************************
* djinterp [math]                                        expr_common_options.hpp
*
* The options of math/expr/, the run-time expression language: the switches
* of its syntax, which the tokens, the parser and the handle read, and the
* context a fold computes under, which the folds and each function's
* evaluator read. They were expr_common.hpp's; they are in a file of their
* own, as the guides' rule of 2026.12.20 has options another header reads,
* and expr_common.hpp includes it, so every header of the language sees them
* as it did.
*   LEVELS. C++11 and up, by the owner's ruling N1: below C++11 every header
* of math/expr/ is empty.
*
* HOW TO USE
* ----------
*   Included by expr_common.hpp, and so by every header of the language; a
* caller reaches it through expr.hpp. Set an expr_syntax's switches and pass
* it to parse; pass an expr_context to a fold.
*
* OPTIONS
* -------
*   expr_syntax: implied_multiplication (2x as 2 * x) and absolute_bars (|x| as
* abs(x)), each off unless set. expr_context: real_results, off by default,
* where a real function outside its real domain gives its principal complex
* value; on, a domain error (S272, S340).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++11, as the run-time
* language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/expr_common_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SYNTAX
    ------
    1.  The switches
         1.  expr_syntax
2.  THE CONTEXT
    -----------
    1.  What a fold computes under
         1.  expr_context
*/

#ifndef DJINTERP_MATH_EXPR_COMMON_OPTIONS_HPP
#define DJINTERP_MATH_EXPR_COMMON_OPTIONS_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../math_common.hpp"           // NS_MATH


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  SYNTAX
//==============================================================================

// 1.1    The switches
//------------------------------------------------------------------------------
// 1.1.1
// expr_syntax
//   struct: the two options gate G5 leaves to the caller, each off unless
// set: implied multiplication, 2x read as 2 * x; and bars for the absolute
// value, |x| read as abs(x).
struct expr_syntax
{
    bool implied_multiplication;
    bool absolute_bars;

    // both options off.
    expr_syntax() D_NOEXCEPT
        : implied_multiplication(false),
          absolute_bars(false)
    {}
};


//==============================================================================
// 2.  THE CONTEXT
//==============================================================================

// 2.1    What a fold computes under
//------------------------------------------------------------------------------
// 2.1.1
// expr_context
//   struct: what a fold computes under, which it gives each function's
// evaluator with the arguments (S340): whether the results stay real (S272).
// Where real_results is false, as by default, a function of a real argument
// outside its real domain gives its principal complex value, sqrt(-4) being
// 2im, log(-1) pi im and (-8) ^ (1/3) 1 + 1.732...im, as MATLAB, Mathematica
// and Python's ** give them. Where it is true, each standard function's
// evaluator gives instead, where its real arguments' value is complex alone
// or a quaternion, complex(x, y) and quat(w, x, y, z) apart, a domain error
// as a value, as Julia's and C's are, for a computation meant to stay real;
// the folds hold ^ to the same, and in a complex type keep a real argument's
// NaN where its value has no real part to give, a NaN being a domain error
// there. A caller's evaluator reads the option as its function needs. A big
// float's precision, the rounding mode and the error policy come with the
// first kind that reads them.
struct expr_context
{
    bool real_results;

    // complex results where no real one is.
    expr_context() D_NOEXCEPT
        : real_results(false)
    {}

    // real results only where _real_results is true.
    explicit expr_context(
        bool _real_results
    ) D_NOEXCEPT
        : real_results(_real_results)
    {}
};

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_COMMON_OPTIONS_HPP
