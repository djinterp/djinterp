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
*   DECLARATIONS. A text declares its variables' domains in the places its
* expr_syntax lets it, after its term by default (S691): after a semicolon,
* x ^ 2; x: real; after a word, x ^ 2 where x: real; before its term,
* x: real; x ^ 2; and at a variable's place, (x: real) ^ 2. A name declared
* twice is refused by default, or its last or first declaration kept, or
* kept where both say the same (S693). cfg_expr.h's knobs give the defaults
* an expr_syntax made by default takes (S694).
*   A TEXT'S OWN SUMS, SERIES, LIMITS AND INTEGRALS (binder.hpp) take their
* options from the expr_context they are folded or run under, as they have no
* place for them: summation_options.hpp's three and numeric_options.hpp's of an
* integral, each made by default, and the most terms a finite sum or product
* reads.
*   LEVELS. C++11 and up, by the owner's ruling N1: below C++11 every header
* of math/expr/ is empty.
*
* HOW TO USE
* ----------
*   Included by expr_common.hpp, and so by every header of the language; a
* caller reaches it through expr.hpp. Set an expr_syntax's switches and pass
* it to parse; pass an expr_context to a fold:
*     m::expr_syntax syntax;
*     syntax.declarations  = m::expr_declare_after | m::expr_declare_inline;
*     syntax.redeclaration = m::expr_redeclaration::keep_last;
*     m::parse("sin(x: real) + y; y: integer", syntax);
*
* OPTIONS
* -------
*   expr_syntax: implied_multiplication (2x as 2 * x) and absolute_bars (|x| as
* abs(x)), each off unless set; declarations, the places a text may declare
* in, expr_declare_place's flags; declaration_word, the word before the
* declarations after it; and redeclaration, what a name declared twice does,
* an expr_redeclaration. expr_context: real_results, off by default, where a
* real function outside its real domain gives its principal complex value;
* on, a domain error (S272, S340); precision, what a term is computed in, and
* precision_units, how far off it may be for its own type to be enough
* (program_precision.hpp); sums, series, limits and integrals, the
* expr_sum_options, expr_series_options, expr_limit_options and
* expr_quadrature_options of a text's own; most_terms, the most terms of a
* text's finite sum or product, 0 for any number; and failures, what one of its
* calls that has no value gives, an expr_failure.
*
* CONFIGURATION
* -------------
*   cfg_expr.h's D_CFG_MATH_EXPR_DECLARE_* and D_CFG_MATH_EXPR_REDECLARE give
* an expr_syntax's declarations, declaration_word and redeclaration made by
* default: after the term alone, "where", and refused; and an expr_context's
* D_CFG_MATH_EXPR_PRECISION its precision, the type's own,
* D_CFG_MATH_EXPR_PRECISION_UNITS its precision_units, 8,
* D_CFG_MATH_EXPR_SUM_TERMS its most_terms, 2^24, and D_CFG_MATH_EXPR_FAILURE
* its failures, a value. It compiles from C++11, as the run-time language does,
* and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/expr_common_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SYNTAX
    ------
    1.  The declarations
         1.  expr_declare_place
         2.  expr_redeclaration
    2.  The switches
         1.  expr_syntax
2.  THE CONTEXT
    -----------
    1.  What a fold computes under
         1.  expr_failure
         2.  expr_context
*/

#ifndef DJINTERP_MATH_EXPR_COMMON_OPTIONS_HPP
#define DJINTERP_MATH_EXPR_COMMON_OPTIONS_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../c/expr/expr_options_codes.h"  // D_MATH_EXPR_DECLARE_*_V
#include "../../config/cpp/expr/cfg_expr.h"   // D_CFG_MATH_EXPR_DECLARE_*,
                                              // D_CFG_MATH_EXPR_REDECLARE
#include "../math_common.hpp"                 // NS_MATH
#include "./numeric_options.hpp"              // expr_quadrature_options
#include "./summation_options.hpp"            // expr_sum_options, ...


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  SYNTAX
//==============================================================================

// 1.1    The declarations
//------------------------------------------------------------------------------
// Where a text may declare its variables' domains, and what a name it
// declares twice does (S691 to S693): the owner's rulings of 2026.12.21 on
// S678 and S680, each a choice of the caller's, with the text's place after
// its term and a refusal the defaults.

// 1.1.1
// expr_declare_place
//   enum: the places a text may declare in, flags an expr_syntax's
// declarations holds together, so that a text may use any of them:
// after its term and a semicolon in no bracket, x ^ 2; x: real; after its
// term and the syntax's word in no bracket, x ^ 2 where x: real; before its
// term, each declaration before a semicolon in no bracket, x: real; x ^ 2;
// and at a variable's place, the declaration a bracket's whole item,
// (x: real) ^ 2 or sin(x: real). None, a text of its term alone. Values: C's
// dj_math_expr_declare_place's (expr_options_codes.h, 1).
enum expr_declare_place : unsigned
{
    expr_declare_none   = D_MATH_EXPR_DECLARE_NONE_V,
    expr_declare_after  = D_MATH_EXPR_DECLARE_AFTER_V,
    expr_declare_where  = D_MATH_EXPR_DECLARE_WHERE_V,
    expr_declare_before = D_MATH_EXPR_DECLARE_BEFORE_V,
    expr_declare_inline = D_MATH_EXPR_DECLARE_INLINE_V,
    expr_declare_every  = D_MATH_EXPR_DECLARE_EVERY_V
};

// 1.1.2
// expr_redeclaration
//   enum: what a text that declares one name twice does, across every place
// it declares in, in the order its text gives them: refused at the second,
// "'x' is declared twice"; its last kept, as declare's at keeps it; its
// first kept; or kept where both give the same domain and shape, refused
// where they differ. cfg_expr.h's values are these, in this order.
enum class expr_redeclaration
{
    refuse           = D_CFG_MATH_EXPR_REDECLARE_REFUSE,
    keep_last        = D_CFG_MATH_EXPR_REDECLARE_KEEP_LAST,
    keep_first       = D_CFG_MATH_EXPR_REDECLARE_KEEP_FIRST,
    refuse_different = D_CFG_MATH_EXPR_REDECLARE_REFUSE_DIFFERENT
};

// 1.2    The switches
//------------------------------------------------------------------------------
// 1.2.1
// expr_syntax
//   struct: the surface syntax's options. The two gate G5 leaves to the
// caller, each off unless set: implied multiplication, 2x read as 2 * x;
// and bars for the absolute value, |x| read as abs(x).
//   Its declarations (S691 to S694): the places a text may declare in,
// expr_declare_place's flags; the word before the declarations after it, a
// name, or the text of none; and what a name declared twice does. Made by
// default, each is cfg_expr.h's knob's: after the term alone, "where", and
// refused.
struct expr_syntax
{
    bool               implied_multiplication;
    bool               absolute_bars;
    unsigned           declarations;
    const char*        declaration_word;
    expr_redeclaration redeclaration;

    // both options off; the declarations as the knobs give them.
    expr_syntax() D_NOEXCEPT
        : implied_multiplication(false),
          absolute_bars(false),
          declarations(
              ( (D_CFG_MATH_EXPR_DECLARE_AFTER)  ? expr_declare_after  : 0u ) |
              ( (D_CFG_MATH_EXPR_DECLARE_WHERE)  ? expr_declare_where  : 0u ) |
              ( (D_CFG_MATH_EXPR_DECLARE_BEFORE) ? expr_declare_before : 0u ) |
              ( (D_CFG_MATH_EXPR_DECLARE_INLINE) ? expr_declare_inline : 0u ) ),
          declaration_word(D_CFG_MATH_EXPR_DECLARE_WORD),
          redeclaration(static_cast<expr_redeclaration>(
              D_CFG_MATH_EXPR_REDECLARE))
    {}
};


//==============================================================================
// 2.  THE CONTEXT
//==============================================================================

// 2.1    What a fold computes under
//------------------------------------------------------------------------------
// 2.1.1
// expr_failure
//   enum: what a text's call of sum, product, series, limit or integral gives
// where it has no value, a bound that is no whole number, too many terms, or
// no convergence: a value, a NaN in a type and a domain error as a value,
// which the rest of the term takes on, as it does log(-1)'s in a real type; or
// an error of the fold, which names the call, the first that failed; one in a
// branch of piecewise not taken is not computed, and fails nothing.
// cfg_expr.h's values are these.
enum class expr_failure
{
    value = D_CFG_MATH_EXPR_FAILURE_VALUE,  // 1
    error = D_CFG_MATH_EXPR_FAILURE_ERROR   // 2
};

// 2.1.2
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
//   The rest are the options of the calls that bind a variable (binder.hpp):
// how sum adds, how series is summed and limit found, as the entries of
// summation.hpp take them, and how integral is computed, as numeric.hpp's
// does; and the most terms a call of sum or product takes, 0 for no limit, so
// that a text from outside cannot ask for a sum without end; and what one that
// has no value gives. Made by default, each is cfg_expr.h's knob's.
//   And what a term itself is computed in (program_precision.hpp): its own
// type, by default; a wider one, long double, or pairs of doubles, rounded once
// at the end; or its own with a bound on its rounding errors beside it, and
// pairs where that is more than precision_units units in the answer's last
// place.
struct expr_context
{
    bool                    real_results;
    expr_working_precision  precision;
    std::size_t             precision_units;
    expr_sum_options        sums;
    expr_series_options     series;
    expr_limit_options      limits;
    expr_quadrature_options integrals;
    std::size_t             most_terms;
    expr_failure            failures;

    // complex results where no real one is; the calls' options the knobs'.
    expr_context() D_NOEXCEPT
        : real_results(false),
          precision(static_cast<expr_working_precision>(
              D_CFG_MATH_EXPR_PRECISION)),
          precision_units(D_CFG_MATH_EXPR_PRECISION_UNITS),
          sums(),
          series(),
          limits(),
          integrals(),
          most_terms(D_CFG_MATH_EXPR_SUM_TERMS),
          failures(static_cast<expr_failure>(D_CFG_MATH_EXPR_FAILURE))
    {}

    // real results only where _real_results is true, the rest as made by
    // default.
    explicit expr_context(
        bool _real_results
    ) D_NOEXCEPT
        : real_results(_real_results),
          precision(static_cast<expr_working_precision>(
              D_CFG_MATH_EXPR_PRECISION)),
          precision_units(D_CFG_MATH_EXPR_PRECISION_UNITS),
          sums(),
          series(),
          limits(),
          integrals(),
          most_terms(D_CFG_MATH_EXPR_SUM_TERMS),
          failures(static_cast<expr_failure>(D_CFG_MATH_EXPR_FAILURE))
    {}
};

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_COMMON_OPTIONS_HPP
