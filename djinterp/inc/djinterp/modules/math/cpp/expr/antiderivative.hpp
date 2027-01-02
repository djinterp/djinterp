/*******************************************************************************
* djinterp [math]                                             antiderivative.hpp
*
* Antiderivatives: a term integrated symbolically, and its integral from one
* bound to another as a term; roadmap Phase 4's last item, 4d.
*   THE RULES are antiderivative_rule.hpp's, which has the list of what they
* integrate: rational functions, powers and roots, exponentials and waves,
* functions of an angle, logarithms and inverse functions, and what a
* substitution, or a part taken out, makes one of those. A term they do not
* reach is the error no_closed_form, whether its antiderivative is no term of
* the language, as exp(-x ^ 2)'s and sin(x) / x's are not, or one they do not
* find.
*   EACH ANSWER IS PROVED: its slope is the term, by the rules of the forms it
* is found in, or where those do not say, in long double at numbers for each
* variable. A wrong one is refused, not given. An option leaves that out.
*   WHAT IT IS. One of many, which differ by a number between the points where
* it jumps: none is added, but where a rule leaves one. It holds where both it
* and the term have finite values, but on a function's branch cut, where that
* function's derivative is not its slope either; at a jump or a pole of its own
* the integral across is not the difference of its values, which expr_integral
* sees to.
*   WHAT MAY BE 0. x ^ n has x ^ (n + 1) / (n + 1), which is none where n is -1.
* The options say what becomes of that (expr_generic): it is taken not to be, as
* tables of integrals have it, and the report says so; the answer has a case for
* it, piecewise(n = -1, log(x), x ^ (n + 1) / (n + 1)); or it is refused.
*   THE DOMAINS declared are the rules': 1 / x has log(x), a complex number's,
* or of an x declared real log(abs(x)); and |u|, sign(u), max and min have one
* where their arguments are real, continuous where u is a x + b.
*   THE REST OF THE LANGUAGE. A vector or a matrix literal has that of each
* element; a constant factor, a matrix or a quaternion too, comes out of it, on
* its own side; a finite sum's and an integral's body has it inside, where their
* bounds do not read the variable. piecewise has it branch by branch, where its
* conditions do not read the variable, or are that it is below numbers, or above
* them, one after another: then with the numbers that make it continuous.
*   AN INTEGRAL (expr_integral) from a to b is the difference of an
* antiderivative's limits at its ends, or where it jumps between them of each
* piece's (integral_exact.hpp). Between numbers it is refused where the integral
* as expr_integrate computes it says otherwise; between other terms the
* antiderivative has to be continuous by its form. One known between two bounds
* alone, as exp(-x ^ 2)'s over all numbers is, has none here. simplify writes
* integral(f, x, a, b) as it, where it is no longer; and as a value such a call
* is exact where it is a rational number.
*   STEPS. Step 28 (4d) filled this header.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp: expr::antiderivative and expr::integral call it.
* expr_antiderivative(term, name) integrates a term; expr_antiderivative(term,
* name, declarations, options) with its variables' domains and
* antiderivative_options.hpp's choices; expr_integral(term, name, a, b) from one
* term to another.
*
* OPTIONS
* -------
*   expr_antiderivative_options (antiderivative_options.hpp): how a logarithm it
* makes is written, what becomes of a number that may be 0, whether an answer is
* proved, and how long it may be looked for.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_EXPR_ANTIDERIVATIVE_LOGARITHM, _GENERIC, _PROVED and _STEPS
* (cfg_expr.h), the options' defaults. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) it declares the entries, and the language's own source defines
* them. It compiles from C++11, as the run-time language does, and is empty
* below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/antiderivative.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ENTRIES
    -----------
    1.  An antiderivative
         1.  expr_antiderivative_report
         2.  expr_antiderivative
    2.  An integral
         1.  expr_integral
*/

#ifndef DJINTERP_MATH_EXPR_ANTIDERIVATIVE_HPP
#define DJINTERP_MATH_EXPR_ANTIDERIVATIVE_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../config/cpp/expr/cfg_expr.h"  // D_MATH_EXPR_FN,
                                             // D_INTERNAL_MATH_EXPR_DEFINED
#include "../math_common.hpp"                // NS_MATH
#include "./antiderivative_options.hpp"      // expr_antiderivative_options
#include "./domain.hpp"                      // expr_declarations
#include "./expr_common.hpp"                 // expr_result
#include "./term.hpp"                        // expr_term


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE ENTRIES
//==============================================================================

// 1.1    An antiderivative
//------------------------------------------------------------------------------
// 1.1.1
// expr_antiderivative_report
//   struct: what an antiderivative, or an integral by one, says of itself: how
// many products its rules made, which the options' steps bound; and the parts
// that do not read the variable and were taken not to be 0, terms, as n + 1 for
// x ^ n: the answer may be wrong, or none, where one of them is 0, and holds
// where none is; or it is refused for them. None where that is no matter, nor
// where the answer has a case for each (expr_generic::cases).
struct expr_antiderivative_report
{
    std::size_t            steps;
    std::vector<expr_term> assumed;

    // of no answer: no step, and nothing taken.
    expr_antiderivative_report()
        : steps(0),
          assumed()
    {}
};

// 1.1.2
// expr_antiderivative
/**
 * @brief An antiderivative of a term in a variable, its variables of the
 *        domains declared.
 *
 * @param[in]  _term      the integrand.
 * @param[in]  _variable  the variable of integration.
 * @param[in]  _declared  its variables' domains (domain.hpp); a variable not
 *                        declared is a complex number (S274).
 * @param[in]  _options   how a logarithm it makes is written, what becomes of
 *                        what may be 0, and the most steps
 *                        (antiderivative_options.hpp).
 * @param[out] _report    what it says of itself, where it is not null.
 * @return a term whose derivative by _variable is _term, simplified with
 *         _declared, with no constant of integration; or the error
 *         no_closed_form where the rules find none, or _term has no value at
 *         any binding, as x + 0 / 0; unknown_name or wrong_arity of a call a
 *         fold refuses; or missing_operand of a term made by default.
 */
D_NODISCARD D_MATH_EXPR_FN expr_result<expr_term>
expr_antiderivative(
    const expr_term&                   _term,
    const std::string&                 _variable,
    const expr_declarations&           _declared,
    const expr_antiderivative_options& _options = expr_antiderivative_options(),
    expr_antiderivative_report*        _report  = D_NULLPTR
);

/**
 * @brief An antiderivative of a term in a variable, each variable a complex
 *        number.
 *
 * @param[in] _term      the integrand.
 * @param[in] _variable  the variable of integration.
 * @return expr_antiderivative(_term, _variable, expr_declarations()).
 */
D_NODISCARD inline expr_result<expr_term>
expr_antiderivative(
    const expr_term&   _term,
    const std::string& _variable
)
{
    return expr_antiderivative(_term,
                               _variable,
                               expr_declarations());
}

// 1.2    An integral
//------------------------------------------------------------------------------
// 1.2.1
// expr_integral
/**
 * @brief The integral of a term from one bound to another, a term, its
 *        variables of the domains declared, the variable of integration a real
 *        number.
 *
 * @param[in]  _term      the integrand.
 * @param[in]  _variable  the variable of integration.
 * @param[in]  _from      the lower bound: a term that does not read _variable,
 *                        or an infinity.
 * @param[in]  _to        the upper bound, likewise.
 * @param[in]  _declared  the other variables' domains (domain.hpp).
 * @param[in]  _options   as expr_antiderivative takes them.
 * @param[out] _report    what it says of itself, where it is not null.
 * @return the integral, simplified with _declared (the banner's); or
 *         expr_antiderivative's errors; no_closed_form too where an
 *         antiderivative is found that is not known to be continuous between
 *         the bounds; no_convergence where it has no finite limit at one;
 *         bad_binding where a bound reads _variable.
 */
D_NODISCARD D_MATH_EXPR_FN expr_result<expr_term>
expr_integral(
    const expr_term&                   _term,
    const std::string&                 _variable,
    const expr_term&                   _from,
    const expr_term&                   _to,
    const expr_declarations&           _declared = expr_declarations(),
    const expr_antiderivative_options& _options  =
        expr_antiderivative_options(),
    expr_antiderivative_report*        _report   = D_NULLPTR
);

NS_END  // math
NS_END  // djinterp

#if D_INTERNAL_MATH_EXPR_DEFINED

// djinterp
#include "./integral_exact.hpp"  // the entries, defined

#endif  // D_INTERNAL_MATH_EXPR_DEFINED

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_ANTIDERIVATIVE_HPP
