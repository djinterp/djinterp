/*******************************************************************************
* djinterp [math]                                                     settings.h
*
* The math module's settings: the djin `math`, whose rows are the options of the
* expression language that a run may set (the knob-and-option pattern,
* knob_and_option.html), and what its commands take by default (math_djin.h).
*   A row is named as its knob is, D_CFG_MATH_EXPR_SERIES_TERMS's
* math.expr_series_terms, and defaults to it; five have no knob, and default to
* what the language does with none: math.expr_implied_multiplication,
* math.expr_absolute_bars, math.expr_real_results, math.expr_limit_step and
* math.eval_type. So `--math.expr_implied_multiplication` reads 2x as 2 * x,
* DJINTERP_MATH_EXPR_SERIES_TERMS=1000 ends a series sooner, and a settings
* file's `math.eval_type = double` has every value computed in double.
*   THE LANGUAGE DOES NOT READ THEM. expr.h's calls take their options, and
* those of C++ theirs: a program reads the settings in force into them with
* d_math_settings_syntax, d_math_settings_context, d_math_settings_derivative
* and d_math_settings_antiderivative, once, before it computes. The djin's
* commands do.
*   A number the row takes and the language does not, as a tolerance of 2, is
* refused where it is used, by the call it is given to.
*
* HOW TO USE
* ----------
*   Call d_math_register once, before threads start, to add the djin to a
* registry; or register math's djin record (math_djin.h), which brings it. Then,
* after the settings are read, and for each text:
*     const struct dj_math_expr_syntax syntax = d_math_settings_syntax();
*
*     status = d_math_expr_parse(text, length, &syntax, &expr, &error);
*
* OPTIONS
* -------
*   The rows of D_MATH_SETTINGS (1.1), each by its full name, on the command
* line, in the environment (DJINTERP_MATH_*) or from a file.
*
* CONFIGURATION
* -------------
*   Each row defaults to its knob, in cfg_expr.h, where each is described. On
* the option core's 64-bit floor, as option_env.h is: where re_std has no 64-bit
* integer it declares nothing.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/math/c/settings.h
* link(s):   /docs/djinterp/c/option/knob_and_option.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE SETTINGS
    ------------
    1.  D_MATH_SETTINGS
    2.  D_MATH_SETTINGS_SCOPES
    3.  d_math_djin
2.  OPERATIONS
    ----------
    1.  d_math_register
    2.  d_math_settings_syntax
    3.  d_math_settings_context
    4.  d_math_settings_eval_type
    5.  d_math_settings_derivative
    6.  d_math_settings_antiderivative
*/

#ifndef DJINTERP_C_MATH_SETTINGS_H
#define DJINTERP_C_MATH_SETTINGS_H 1

// djinterp
#include "../../../c/djinterp.h"                    // framework root
#include "../../../c/option/option_env.h"           // D_OPTION_ENV_DJIN_DECLARE
#include "../../../c/option/option_env_registry.h"  // dj_option_env_registry
#include "./expr/expr.h"                            // dj_math_expr_type
#include "./expr/expr_options.h"                    // dj_math_expr_syntax,
                                                    // dj_math_expr_context
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64

#if RE_STD_HAS_INT64


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE SETTINGS
//==============================================================================

// 1.1
// D_MATH_SETTINGS
//   x-macro: the settings, a row each: X(m, id, row), `row` one of
// option_env.h's rows, named as `id` is. The choices' names are the unit's,
// settings.c's.
#define D_MATH_SETTINGS(X, m)                                                  \
    X(m, expr_implied_multiplication,                                          \
      D_OPTION_ENV_BOOL("expr_implied_multiplication",                         \
                        0,                                                     \
                        "2x is read as 2 * x"))                                \
    X(m, expr_absolute_bars,                                                   \
      D_OPTION_ENV_BOOL("expr_absolute_bars",                                  \
                        0,                                                     \
                        "|x| is read as abs(x)"))                              \
    X(m, expr_declare_after,                                                   \
      D_OPTION_ENV_BOOL_KNOB("expr_declare_after",                             \
                             D_CFG_MATH_EXPR_DECLARE_AFTER,                    \
                             "a text may declare domains after its term: "     \
                             "x ^ 2; x: real"))                                \
    X(m, expr_declare_where,                                                   \
      D_OPTION_ENV_BOOL_KNOB("expr_declare_where",                             \
                             D_CFG_MATH_EXPR_DECLARE_WHERE,                    \
                             "a text may declare domains after a word: "       \
                             "x ^ 2 where x: real"))                           \
    X(m, expr_declare_before,                                                  \
      D_OPTION_ENV_BOOL_KNOB("expr_declare_before",                            \
                             D_CFG_MATH_EXPR_DECLARE_BEFORE,                   \
                             "a text may declare domains before its term: "    \
                             "x: real; x ^ 2"))                                \
    X(m, expr_declare_inline,                                                  \
      D_OPTION_ENV_BOOL_KNOB("expr_declare_inline",                            \
                             D_CFG_MATH_EXPR_DECLARE_INLINE,                   \
                             "a text may declare a domain at its variable: "   \
                             "(x: real) ^ 2"))                                 \
    X(m, expr_declare_word,                                                    \
      D_OPTION_ENV_TEXT_KNOB("expr_declare_word",                              \
                             D_CFG_MATH_EXPR_DECLARE_WORD,                     \
                             "the word expr_declare_where reads"))             \
    X(m, expr_redeclare,                                                       \
      D_OPTION_ENV_CHOICE_KNOB("expr_redeclare",                               \
                               dj_internal_math_redeclarations,                \
                               D_CFG_MATH_EXPR_REDECLARE,                      \
                               "what a name declared twice in a text does"))   \
    X(m, expr_real_results,                                                    \
      D_OPTION_ENV_BOOL("expr_real_results",                                   \
                        0,                                                     \
                        "sqrt(-4) is a domain error, not 2im"))                \
    X(m, expr_precision,                                                       \
      D_OPTION_ENV_CHOICE_KNOB("expr_precision",                               \
                               dj_internal_math_term_precisions,               \
                               D_CFG_MATH_EXPR_PRECISION,                      \
                               "what a term is computed in: its own type, "    \
                               "a wider one, pairs of doubles, or pairs "      \
                               "where they are needed"))                       \
    X(m, expr_precision_units,                                                 \
      D_OPTION_ENV_INT_RANGE_KNOB("expr_precision_units",                      \
                                  D_CFG_MATH_EXPR_PRECISION_UNITS,             \
                                  0,                                           \
                                  D_INTERNAL_MATH_SETTING_MOST,                \
                                  "the units in the answer's last place "      \
                                  "beyond which pairs are needed"))            \
    X(m, expr_summation,                                                       \
      D_OPTION_ENV_CHOICE_KNOB("expr_summation",                               \
                               dj_internal_math_summations,                    \
                               D_CFG_MATH_EXPR_SUMMATION,                      \
                               "how sum adds its terms"))                      \
    X(m, expr_sum_terms,                                                       \
      D_OPTION_ENV_INT_RANGE_KNOB("expr_sum_terms",                            \
                                  D_CFG_MATH_EXPR_SUM_TERMS,                   \
                                  0,                                           \
                                  D_INTERNAL_MATH_SETTING_MOST,                \
                                  "the most terms of a sum or a product, 0 "   \
                                  "for no limit"))                             \
    X(m, expr_failure,                                                         \
      D_OPTION_ENV_CHOICE_KNOB("expr_failure",                                 \
                               dj_internal_math_failures,                      \
                               D_CFG_MATH_EXPR_FAILURE,                        \
                               "what a sum, a series, a limit or an "          \
                               "integral with no value gives: a NaN or a "     \
                               "domain error, or the text's error"))           \
    X(m, expr_series,                                                          \
      D_OPTION_ENV_CHOICE_KNOB("expr_series",                                  \
                               dj_internal_math_series,                        \
                               D_CFG_MATH_EXPR_SERIES,                         \
                               "how an infinite series is summed"))            \
    X(m, expr_series_terms,                                                    \
      D_OPTION_ENV_INT_RANGE_KNOB("expr_series_terms",                         \
                                  D_CFG_MATH_EXPR_SERIES_TERMS,                \
                                  1,                                           \
                                  D_INTERNAL_MATH_SETTING_MOST,                \
                                  "the most terms of a series"))               \
    X(m, expr_series_precision,                                                \
      D_OPTION_ENV_CHOICE_KNOB("expr_series_precision",                        \
                               dj_internal_math_precisions,                    \
                               D_CFG_MATH_EXPR_SERIES_PRECISION,               \
                               "what a series is computed in"))                \
    X(m, expr_series_tolerance,                                                \
      D_INTERNAL_MATH_SETTING_REAL_KNOB(                                       \
          "expr_series_tolerance",                                             \
          D_CFG_MATH_EXPR_SERIES_TOLERANCE,                                    \
          "a series' relative tolerance, from 0 to below 1; 0 for "            \
          "expr_series_epsilons"))                                             \
    X(m, expr_series_epsilons,                                                 \
      D_OPTION_ENV_INT_RANGE_KNOB("expr_series_epsilons",                      \
                                  D_CFG_MATH_EXPR_SERIES_EPSILONS,             \
                                  0,                                           \
                                  D_INTERNAL_MATH_SETTING_MOST,                \
                                  "a series' tolerance in epsilons of the "    \
                                  "answer's type; 0 for half its digits"))     \
    X(m, expr_series_scale,                                                    \
      D_OPTION_ENV_CHOICE_KNOB("expr_series_scale",                            \
                               dj_internal_math_scales,                        \
                               D_CFG_MATH_EXPR_SERIES_SCALE,                   \
                               "what a series' tolerance is relative to"))     \
    X(m, expr_series_exact,                                                    \
      D_OPTION_ENV_BOOL_KNOB("expr_series_exact",                              \
                             D_CFG_MATH_EXPR_SERIES_EXACT,                     \
                             "a series whose sum is rational is exact"))       \
    X(m, expr_limit,                                                           \
      D_OPTION_ENV_CHOICE_KNOB("expr_limit",                                   \
                               dj_internal_math_limits,                        \
                               D_CFG_MATH_EXPR_LIMIT,                          \
                               "how a limit is found: numerically, by "        \
                               "rules, or by rules and then numerically"))     \
    X(m, expr_limit_side,                                                      \
      D_OPTION_ENV_CHOICE_KNOB("expr_limit_side",                              \
                               dj_internal_math_sides,                         \
                               D_CFG_MATH_EXPR_LIMIT_SIDE,                     \
                               "the side of a limit that names none"))         \
    X(m, expr_limit_precision,                                                 \
      D_OPTION_ENV_CHOICE_KNOB("expr_limit_precision",                         \
                               dj_internal_math_precisions,                    \
                               D_CFG_MATH_EXPR_LIMIT_PRECISION,                \
                               "what a numeric limit is computed in"))         \
    X(m, expr_limit_step,                                                      \
      D_OPTION_ENV_REAL("expr_limit_step",                                     \
                        0.0,                                                   \
                        "a numeric limit's first step; 0 to choose it"))       \
    X(m, expr_limit_tolerance,                                                 \
      D_INTERNAL_MATH_SETTING_REAL_KNOB(                                       \
          "expr_limit_tolerance",                                              \
          D_CFG_MATH_EXPR_LIMIT_TOLERANCE,                                     \
          "a numeric limit's relative tolerance, from 0 to below 1; 0 "        \
          "for expr_limit_epsilons"))                                          \
    X(m, expr_limit_epsilons,                                                  \
      D_OPTION_ENV_INT_RANGE_KNOB("expr_limit_epsilons",                       \
                                  D_CFG_MATH_EXPR_LIMIT_EPSILONS,              \
                                  0,                                           \
                                  D_INTERNAL_MATH_SETTING_MOST,                \
                                  "a numeric limit's tolerance in epsilons "   \
                                  "of the answer's type; 0 for half its "      \
                                  "digits"))                                   \
    X(m, expr_limit_steps,                                                     \
      D_OPTION_ENV_INT_RANGE_KNOB("expr_limit_steps",                          \
                                  D_CFG_MATH_EXPR_LIMIT_STEPS,                 \
                                  0,                                           \
                                  D_INTERNAL_MATH_SETTING_MOST,                \
                                  "the most steps of a limit's rules, 0 for "  \
                                  "no limit"))                                 \
    X(m, expr_limit_generic,                                                   \
      D_OPTION_ENV_BOOL_KNOB("expr_limit_generic",                             \
                             D_CFG_MATH_EXPR_LIMIT_GENERIC,                    \
                             "a limit's rules take another variable for a "    \
                             "number that is not 0"))                          \
    X(m, expr_quadrature,                                                      \
      D_OPTION_ENV_CHOICE_KNOB("expr_quadrature",                              \
                               dj_internal_math_quadratures,                   \
                               D_CFG_MATH_EXPR_QUADRATURE,                     \
                               "how an integral is computed"))                 \
    X(m, expr_quadrature_subintervals,                                         \
      D_OPTION_ENV_INT_RANGE_KNOB("expr_quadrature_subintervals",              \
                                  D_CFG_MATH_EXPR_QUADRATURE_SUBINTERVALS,     \
                                  1,                                           \
                                  D_INTERNAL_MATH_SETTING_MOST,                \
                                  "the subintervals of an integral by the "    \
                                  "trapezoidal or Simpson's rule"))            \
    X(m, expr_quadrature_levels,                                               \
      D_OPTION_ENV_INT_RANGE_KNOB("expr_quadrature_levels",                    \
                                  D_CFG_MATH_EXPR_QUADRATURE_LEVELS,           \
                                  2,                                           \
                                  D_INTERNAL_MATH_SETTING_MOST,                \
                                  "the most levels of an integral by "         \
                                  "Romberg's rule"))                           \
    X(m, expr_quadrature_pieces,                                               \
      D_OPTION_ENV_INT_RANGE_KNOB("expr_quadrature_pieces",                    \
                                  D_CFG_MATH_EXPR_QUADRATURE_PIECES,           \
                                  1,                                           \
                                  D_INTERNAL_MATH_SETTING_MOST,                \
                                  "the pieces an integral by a rule that "     \
                                  "adapts begins with"))                       \
    X(m, expr_quadrature_points,                                               \
      D_OPTION_ENV_INT_RANGE_KNOB("expr_quadrature_points",                    \
                                  D_CFG_MATH_EXPR_QUADRATURE_POINTS,           \
                                  1,                                           \
                                  D_INTERNAL_MATH_SETTING_MOST,                \
                                  "the most points an integral by a rule "     \
                                  "that adapts reads"))                        \
    X(m, expr_quadrature_precision,                                            \
      D_OPTION_ENV_CHOICE_KNOB("expr_quadrature_precision",                    \
                               dj_internal_math_precisions,                    \
                               D_CFG_MATH_EXPR_QUADRATURE_PRECISION,           \
                               "what an integral is computed in"))             \
    X(m, expr_quadrature_tolerance,                                            \
      D_INTERNAL_MATH_SETTING_REAL_KNOB(                                       \
          "expr_quadrature_tolerance",                                         \
          D_CFG_MATH_EXPR_QUADRATURE_TOLERANCE,                                \
          "an integral's relative tolerance, below 1; 0 for "                  \
          "expr_quadrature_epsilons, below 0 for any answer"))                 \
    X(m, expr_quadrature_epsilons,                                             \
      D_OPTION_ENV_INT_RANGE_KNOB("expr_quadrature_epsilons",                  \
                                  D_CFG_MATH_EXPR_QUADRATURE_EPSILONS,         \
                                  0,                                           \
                                  D_INTERNAL_MATH_SETTING_MOST,                \
                                  "an integral's tolerance in epsilons of "    \
                                  "the answer's type; 0 for half its "         \
                                  "digits"))                                   \
    X(m, expr_quadrature_scale,                                                \
      D_OPTION_ENV_CHOICE_KNOB("expr_quadrature_scale",                        \
                               dj_internal_math_scales,                        \
                               D_CFG_MATH_EXPR_QUADRATURE_SCALE,               \
                               "what an integral's tolerance is relative "     \
                               "to"))                                          \
    X(m, expr_quadrature_exact,                                                \
      D_OPTION_ENV_BOOL_KNOB("expr_quadrature_exact",                          \
                             D_CFG_MATH_EXPR_QUADRATURE_EXACT,                 \
                             "an integral that is rational is exact"))         \
    X(m, expr_quadrature_exact_steps,                                          \
      D_OPTION_ENV_INT_RANGE_KNOB("expr_quadrature_exact_steps",               \
                                  D_CFG_MATH_EXPR_QUADRATURE_EXACT_STEPS,      \
                                  0,                                           \
                                  D_INTERNAL_MATH_SETTING_MOST,                \
                                  "the most steps an exact integral is "       \
                                  "sought in; 0 for no limit"))                \
    X(m, expr_derivative_form,                                                 \
      D_OPTION_ENV_CHOICE_KNOB("expr_derivative_form",                         \
                               dj_internal_math_forms,                         \
                               D_CFG_MATH_EXPR_DERIVATIVE_FORM,                \
                               "how a quotient's derivative is written"))      \
    X(m, expr_antiderivative_logarithm,                                        \
      D_OPTION_ENV_CHOICE_KNOB("expr_antiderivative_logarithm",                \
                               dj_internal_math_logarithms,                    \
                               D_CFG_MATH_EXPR_ANTIDERIVATIVE_LOGARITHM,       \
                               "how an antiderivative's logarithm is "         \
                               "written"))                                     \
    X(m, expr_antiderivative_generic,                                          \
      D_OPTION_ENV_CHOICE_KNOB("expr_antiderivative_generic",                  \
                               dj_internal_math_generics,                      \
                               D_CFG_MATH_EXPR_ANTIDERIVATIVE_GENERIC,         \
                               "what becomes of what may be 0 where an "       \
                               "antiderivative would divide by it"))           \
    X(m, expr_antiderivative_proved,                                           \
      D_OPTION_ENV_BOOL_KNOB("expr_antiderivative_proved",                     \
                             D_CFG_MATH_EXPR_ANTIDERIVATIVE_PROVED,            \
                             "an antiderivative is checked before it is "      \
                             "given"))                                         \
    X(m, expr_antiderivative_steps,                                            \
      D_OPTION_ENV_INT_RANGE_KNOB("expr_antiderivative_steps",                 \
                                  D_CFG_MATH_EXPR_ANTIDERIVATIVE_STEPS,        \
                                  0,                                           \
                                  D_INTERNAL_MATH_SETTING_MOST,                \
                                  "the most steps an antiderivative is "       \
                                  "sought in; 0 for no limit"))                \
    X(m, eval_type,                                                            \
      D_OPTION_ENV_CHOICE("eval_type",                                         \
                          dj_internal_math_types,                              \
                          D_MATH_EXPR_TYPE_VALUE,                              \
                          "what math eval computes in: a value, exact "        \
                          "while it can be, or a floating-point type"))

// 1.2
// D_MATH_SETTINGS_SCOPES
//   x-macro: the djin's scopes, a row each: X(m, scope); it has none.
#define D_MATH_SETTINGS_SCOPES(X, m)

// 1.3
// d_math_djin
//   function: the djin's frame, `math`; and each setting's place in it,
// d_math_setting_<id>, for reading or binding a row by its id
// (D_OPTION_ENV_DJIN_VAR), and their count, d_math_settings.
D_OPTION_ENV_DJIN_DECLARE(math, D_MATH_SETTINGS, D_MATH_SETTINGS_SCOPES);


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1
/**
 * @brief Adds the djin `math` to a registry, so that its settings are set by
 *        name.
 *
 * @note Called before the program starts its threads. A djin is in one registry
 *       at a time.
 *
 * @param[in,out] _registry  the registry; NULL for the program's
 *                           (d_option_env_registry()).
 * @return the djin's place in the registry; KEY_DUPLICATE where a djin of the
 *         name is there already; the registry's failure otherwise.
 */
struct dj_option_result
d_math_register(
    struct dj_option_env_registry* _registry
);

// 2.2
/**
 * @brief The syntax the settings in force give.
 *
 * @return the syntax; its word is the setting's text, borrowed until the
 *         setting next changes.
 */
D_NODISCARD
struct dj_math_expr_syntax
d_math_settings_syntax(void);

// 2.3
/**
 * @brief The context the settings in force give.
 *
 * @return the context.
 */
D_NODISCARD
struct dj_math_expr_context
d_math_settings_context(void);

// 2.4
/**
 * @brief What `math eval` computes in, as the settings in force have it.
 *
 * @return the type.
 */
D_NODISCARD
enum dj_math_expr_type
d_math_settings_eval_type(void);

// 2.5
/**
 * @brief The options of a derivative the settings in force give.
 *
 * @return the options.
 */
D_NODISCARD
struct dj_math_expr_derivative_options
d_math_settings_derivative(void);

// 2.6
/**
 * @brief The options of an antiderivative the settings in force give.
 *
 * @return the options.
 */
D_NODISCARD
struct dj_math_expr_antiderivative_options
d_math_settings_antiderivative(void);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_MATH_SETTINGS_H
