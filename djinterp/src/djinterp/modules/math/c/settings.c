/*******************************************************************************
* djinterp [math]                                                     settings.c
*
* The math module's settings (settings.h): the names of its rows' choices, the
* djin `math`, made from its table, and the readers of its rows in force.
*   A row is read by its place at the djin's depth now, since a djin a registry
* adds is one deeper than it was.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/math/c/settings.c
* link(s):   /docs/djinterp/c/option/knob_and_option.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/math/c/settings.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // INT64_MAX, int64_t,
                                                          // SIZE_MAX, uint32_t

#if RE_STD_HAS_INT64


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// D_INTERNAL_MATH_SETTING_MOST
//   constant: the most a count's row takes: half of what a size_t holds, which
// an int64_t holds too.
#define D_INTERNAL_MATH_SETTING_MOST  ((int64_t)(SIZE_MAX >> 1))

// D_INTERNAL_MATH_SETTING_REAL_KNOB
//   macro: a real row whose default is a knob, which option_env.h has no form
// of its own for.
#define D_INTERNAL_MATH_SETTING_REAL_KNOB(name, knob, help)                    \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_REAL,                                   \
                     name,                                                     \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     0,                                                        \
                     INT64_MIN,                                                \
                     INT64_MAX,                                                \
                     knob,                                                     \
                     NULL,                                                     \
                     #knob,                                                    \
                     help)

// dj_internal_math_redeclarations
//   table: what a name declared twice does.
static const struct dj_option_env_name dj_internal_math_redeclarations[] =
{
    { "refuse",           D_CFG_MATH_EXPR_REDECLARE_REFUSE },
    { "keep_last",        D_CFG_MATH_EXPR_REDECLARE_KEEP_LAST },
    { "keep_first",       D_CFG_MATH_EXPR_REDECLARE_KEEP_FIRST },
    { "refuse_different", D_CFG_MATH_EXPR_REDECLARE_REFUSE_DIFFERENT }
};

// dj_internal_math_summations
//   table: how a sum adds.
static const struct dj_option_env_name dj_internal_math_summations[] =
{
    { "plain",       D_CFG_MATH_EXPR_SUMMATION_PLAIN },
    { "compensated", D_CFG_MATH_EXPR_SUMMATION_COMPENSATED },
    { "pairs",       D_CFG_MATH_EXPR_SUMMATION_PAIRS }
};

// dj_internal_math_failures
//   table: what a call with no value gives.
static const struct dj_option_env_name dj_internal_math_failures[] =
{
    { "value", D_CFG_MATH_EXPR_FAILURE_VALUE },
    { "error", D_CFG_MATH_EXPR_FAILURE_ERROR }
};

// dj_internal_math_series
//   table: how a series is summed.
static const struct dj_option_env_name dj_internal_math_series[] =
{
    { "direct",      D_CFG_MATH_EXPR_SERIES_DIRECT },
    { "levin",       D_CFG_MATH_EXPR_SERIES_LEVIN },
    { "epsilon",     D_CFG_MATH_EXPR_SERIES_EPSILON },
    { "alternating", D_CFG_MATH_EXPR_SERIES_ALTERNATING },
    { "condensed",   D_CFG_MATH_EXPR_SERIES_CONDENSED },
    { "automatic",   D_CFG_MATH_EXPR_SERIES_AUTOMATIC }
};

// dj_internal_math_precisions
//   table: what a series, a numeric limit or an integral is computed in.
static const struct dj_option_env_name dj_internal_math_precisions[] =
{
    { "own",   D_CFG_MATH_EXPR_PRECISION_OWN },
    { "wide",  D_CFG_MATH_EXPR_PRECISION_WIDE },
    { "pairs", D_CFG_MATH_EXPR_PRECISION_PAIRS }
};

// dj_internal_math_term_precisions
//   table: what a term is computed in.
static const struct dj_option_env_name dj_internal_math_term_precisions[] =
{
    { "own",    D_CFG_MATH_EXPR_PRECISION_OWN },
    { "wide",   D_CFG_MATH_EXPR_PRECISION_WIDE },
    { "pairs",  D_CFG_MATH_EXPR_PRECISION_PAIRS },
    { "needed", D_CFG_MATH_EXPR_PRECISION_NEEDED }
};

// dj_internal_math_scales
//   table: what a series' tolerance, or an integral's, is relative to.
static const struct dj_option_env_name dj_internal_math_scales[] =
{
    { "answer", D_CFG_MATH_EXPR_SCALE_ANSWER },
    { "terms",  D_CFG_MATH_EXPR_SCALE_TERMS }
};

// dj_internal_math_limits
//   table: how a limit is found.
static const struct dj_option_env_name dj_internal_math_limits[] =
{
    { "numeric",   D_CFG_MATH_EXPR_LIMIT_NUMERIC },
    { "symbolic",  D_CFG_MATH_EXPR_LIMIT_SYMBOLIC },
    { "automatic", D_CFG_MATH_EXPR_LIMIT_AUTOMATIC }
};

// dj_internal_math_sides
//   table: a limit's side.
static const struct dj_option_env_name dj_internal_math_sides[] =
{
    { "both",  D_CFG_MATH_EXPR_LIMIT_BOTH },
    { "left",  D_CFG_MATH_EXPR_LIMIT_LEFT },
    { "right", D_CFG_MATH_EXPR_LIMIT_RIGHT }
};

// dj_internal_math_quadratures
//   table: how an integral is computed.
static const struct dj_option_env_name dj_internal_math_quadratures[] =
{
    { "trapezoid",          D_CFG_MATH_EXPR_QUADRATURE_TRAPEZOID },
    { "simpson",            D_CFG_MATH_EXPR_QUADRATURE_SIMPSON },
    { "gauss_legendre5",    D_CFG_MATH_EXPR_QUADRATURE_GAUSS_LEGENDRE5 },
    { "romberg",            D_CFG_MATH_EXPR_QUADRATURE_ROMBERG },
    { "gauss_kronrod",      D_CFG_MATH_EXPR_QUADRATURE_GAUSS_KRONROD },
    { "double_exponential", D_CFG_MATH_EXPR_QUADRATURE_DOUBLE_EXPONENTIAL },
    { "oscillating",        D_CFG_MATH_EXPR_QUADRATURE_OSCILLATING },
    { "automatic",          D_CFG_MATH_EXPR_QUADRATURE_AUTOMATIC }
};

// dj_internal_math_forms
//   table: how a quotient's derivative is written.
static const struct dj_option_env_name dj_internal_math_forms[] =
{
    { "powers",   D_CFG_MATH_EXPR_DERIVATIVE_POWERS },
    { "square",   D_CFG_MATH_EXPR_DERIVATIVE_SQUARE },
    { "fraction", D_CFG_MATH_EXPR_DERIVATIVE_FRACTION }
};

// dj_internal_math_generics
//   table: what an antiderivative does with what may be 0.
static const struct dj_option_env_name dj_internal_math_generics[] =
{
    { "refused", D_CFG_MATH_EXPR_GENERIC_REFUSED },
    { "assumed", D_CFG_MATH_EXPR_GENERIC_ASSUMED },
    { "cases",   D_CFG_MATH_EXPR_GENERIC_CASES }
};

// dj_internal_math_logarithms
//   table: how a logarithm an antiderivative makes is written.
static const struct dj_option_env_name dj_internal_math_logarithms[] =
{
    { "declared",  D_CFG_MATH_EXPR_LOGARITHM_DECLARED },
    { "plain",     D_CFG_MATH_EXPR_LOGARITHM_PLAIN },
    { "magnitude", D_CFG_MATH_EXPR_LOGARITHM_MAGNITUDE }
};

// dj_internal_math_types
//   table: what `math eval` computes in.
static const struct dj_option_env_name dj_internal_math_types[] =
{
    { "value",       D_MATH_EXPR_TYPE_VALUE },
    { "float",       D_MATH_EXPR_TYPE_FLOAT },
    { "double",      D_MATH_EXPR_TYPE_DOUBLE },
    { "long_double", D_MATH_EXPR_TYPE_LONG_DOUBLE }
};


//==============================================================================
// 1.  THE SETTINGS
//==============================================================================

// the djin's rows, its storage, its frame and d_math_djin
D_OPTION_ENV_DJIN_DEFINE(math, "math", D_MATH_SETTINGS, D_MATH_SETTINGS_SCOPES)

/**
 * @brief The id of a setting at the djin's depth now.
 *
 * @param[in] _place  the setting's place, a d_math_setting_ constant.
 * @return the id.
 */
static
uint32_t
d_internal_math_setting(
    int _place
)
{
    return D_OPTION_ENV_ID(d_math_djin()->depth,
                           (uint32_t)_place);
}

/**
 * @brief A bool setting's value in force.
 *
 * @param[in] _place  the setting's place.
 * @return the value.
 */
static
bool
d_internal_math_setting_bool(
    int _place
)
{
    return d_option_env_bool(d_math_djin(),
                             D_OPTION_ENV_GLOBAL,
                             d_internal_math_setting(_place));
}

/**
 * @brief A choice's value in force, by its number.
 *
 * @param[in] _place  the setting's place.
 * @return the value.
 */
static
int
d_internal_math_setting_choice(
    int _place
)
{
    return (int)d_option_env_int(d_math_djin(),
                                 D_OPTION_ENV_GLOBAL,
                                 d_internal_math_setting(_place));
}

/**
 * @brief A count's value in force, which its row keeps from 0 to
 *        D_INTERNAL_MATH_SETTING_MOST.
 *
 * @param[in] _place  the setting's place.
 * @return the value.
 */
static
size_t
d_internal_math_setting_count(
    int _place
)
{
    return (size_t)d_option_env_int(d_math_djin(),
                                    D_OPTION_ENV_GLOBAL,
                                    d_internal_math_setting(_place));
}

/**
 * @brief A real setting's value in force.
 *
 * @param[in] _place  the setting's place.
 * @return the value.
 */
static
long double
d_internal_math_setting_real(
    int _place
)
{
    return (long double)d_option_env_real(d_math_djin(),
                                          D_OPTION_ENV_GLOBAL,
                                          d_internal_math_setting(_place));
}

/**
 * @brief An integral's options, each member its row's.
 *
 * @return the options.
 */
static
struct dj_math_expr_quadrature_options
d_internal_math_setting_quadrature(void)
{
    struct dj_math_expr_quadrature_options options;  // each member set below

    options.rule         =
        d_internal_math_setting_choice(d_math_setting_expr_quadrature);
    options.subintervals =
        d_internal_math_setting_count(
            d_math_setting_expr_quadrature_subintervals);
    options.levels       =
        d_internal_math_setting_count(d_math_setting_expr_quadrature_levels);
    options.tolerance    =
        d_internal_math_setting_real(d_math_setting_expr_quadrature_tolerance);
    options.pieces       =
        d_internal_math_setting_count(d_math_setting_expr_quadrature_pieces);
    options.points       =
        d_internal_math_setting_count(d_math_setting_expr_quadrature_points);
    options.epsilons     =
        d_internal_math_setting_count(d_math_setting_expr_quadrature_epsilons);
    options.relative_to  =
        d_internal_math_setting_choice(d_math_setting_expr_quadrature_scale);
    options.precision    =
        d_internal_math_setting_choice(
            d_math_setting_expr_quadrature_precision);
    options.exact        =
        d_internal_math_setting_bool(d_math_setting_expr_quadrature_exact);
    options.exact_steps  =
        d_internal_math_setting_count(
            d_math_setting_expr_quadrature_exact_steps);

    return options;
}


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

/*
d_math_register
  Adds the djin's frame to the registry given, else to the program's.
*/
struct dj_option_result
d_math_register(
    struct dj_option_env_registry* _registry
)
{
    return d_option_env_registry_add((_registry != NULL)
                                         ? _registry
                                         : d_option_env_registry(),
                                     d_math_djin());
}

/*
d_math_settings_syntax
  Each member its row's; a word with no text is the empty one, which reads no
declaration after a word.
*/
struct dj_math_expr_syntax
d_math_settings_syntax(void)
{
    struct dj_math_expr_syntax syntax;  // each member set below
    const char* const          word   =
        d_option_env_text(d_math_djin(),
                          D_OPTION_ENV_GLOBAL,
                          d_internal_math_setting(
                              d_math_setting_expr_declare_word));
    unsigned                   places = D_MATH_EXPR_DECLARE_NONE;

    // each place a text may declare in
    if (d_internal_math_setting_bool(d_math_setting_expr_declare_after))
    {
        places |= D_MATH_EXPR_DECLARE_AFTER;
    }

    if (d_internal_math_setting_bool(d_math_setting_expr_declare_where))
    {
        places |= D_MATH_EXPR_DECLARE_WHERE;
    }

    if (d_internal_math_setting_bool(d_math_setting_expr_declare_before))
    {
        places |= D_MATH_EXPR_DECLARE_BEFORE;
    }

    if (d_internal_math_setting_bool(d_math_setting_expr_declare_inline))
    {
        places |= D_MATH_EXPR_DECLARE_INLINE;
    }

    syntax.implied_multiplication =
        d_internal_math_setting_bool(
            d_math_setting_expr_implied_multiplication);
    syntax.absolute_bars          =
        d_internal_math_setting_bool(d_math_setting_expr_absolute_bars);
    syntax.declarations           = places;
    syntax.declaration_word       = (word != NULL) ? word : "";
    syntax.redeclaration          =
        d_internal_math_setting_choice(d_math_setting_expr_redeclare);

    return syntax;
}

/*
d_math_settings_context
  Each member its row's.
*/
struct dj_math_expr_context
d_math_settings_context(void)
{
    struct dj_math_expr_context context;  // each member set below

    context.real_results       =
        d_internal_math_setting_bool(d_math_setting_expr_real_results);
    context.precision          =
        d_internal_math_setting_choice(d_math_setting_expr_precision);
    context.precision_units    =
        d_internal_math_setting_count(d_math_setting_expr_precision_units);
    context.summation          =
        d_internal_math_setting_choice(d_math_setting_expr_summation);
    context.series.method      =
        d_internal_math_setting_choice(d_math_setting_expr_series);
    context.series.terms       =
        d_internal_math_setting_count(d_math_setting_expr_series_terms);
    context.series.tolerance   =
        d_internal_math_setting_real(d_math_setting_expr_series_tolerance);
    context.series.epsilons    =
        d_internal_math_setting_count(d_math_setting_expr_series_epsilons);
    context.series.relative_to =
        d_internal_math_setting_choice(d_math_setting_expr_series_scale);
    context.series.precision   =
        d_internal_math_setting_choice(d_math_setting_expr_series_precision);
    context.series.exact       =
        d_internal_math_setting_bool(d_math_setting_expr_series_exact);
    context.limits.side        =
        d_internal_math_setting_choice(d_math_setting_expr_limit_side);
    context.limits.method      =
        d_internal_math_setting_choice(d_math_setting_expr_limit);
    context.limits.precision   =
        d_internal_math_setting_choice(d_math_setting_expr_limit_precision);
    context.limits.step        =
        d_internal_math_setting_real(d_math_setting_expr_limit_step);
    context.limits.tolerance   =
        d_internal_math_setting_real(d_math_setting_expr_limit_tolerance);
    context.limits.epsilons    =
        d_internal_math_setting_count(d_math_setting_expr_limit_epsilons);
    context.limits.steps       =
        d_internal_math_setting_count(d_math_setting_expr_limit_steps);
    context.limits.generic     =
        d_internal_math_setting_bool(d_math_setting_expr_limit_generic);
    context.integrals          = d_internal_math_setting_quadrature();
    context.most_terms         =
        d_internal_math_setting_count(d_math_setting_expr_sum_terms);
    context.failures           =
        d_internal_math_setting_choice(d_math_setting_expr_failure);

    return context;
}

/*
d_math_settings_eval_type
  The row's choice, whose numbers are the type's.
*/
enum dj_math_expr_type
d_math_settings_eval_type(void)
{
    return (enum dj_math_expr_type)
        d_internal_math_setting_choice(d_math_setting_eval_type);
}

/*
d_math_settings_derivative
  Its one member its row's.
*/
struct dj_math_expr_derivative_options
d_math_settings_derivative(void)
{
    struct dj_math_expr_derivative_options options;  // each member set below

    options.form =
        d_internal_math_setting_choice(d_math_setting_expr_derivative_form);

    return options;
}

/*
d_math_settings_antiderivative
  Each member its row's.
*/
struct dj_math_expr_antiderivative_options
d_math_settings_antiderivative(void)
{
    // each member set below
    struct dj_math_expr_antiderivative_options options;

    options.logarithm =
        d_internal_math_setting_choice(
            d_math_setting_expr_antiderivative_logarithm);
    options.generic   =
        d_internal_math_setting_choice(
            d_math_setting_expr_antiderivative_generic);
    options.proved    =
        d_internal_math_setting_bool(d_math_setting_expr_antiderivative_proved);
    options.steps     =
        d_internal_math_setting_count(d_math_setting_expr_antiderivative_steps);

    return options;
}


#endif  // RE_STD_HAS_INT64
