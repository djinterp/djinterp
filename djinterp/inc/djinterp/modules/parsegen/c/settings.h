/*******************************************************************************
* djinterp [parsegen]                                                 settings.h
*
* parsegen's settings group: the djin `parsegen`, whose rows are what a GLR
* parse's option of 0 stands for (the knob-and-option pattern,
* knob_and_option.html section 2).
*   Six rows, flat, each defaulting to its knob:
*     glr_binarize_from     1 to 4,294,967,295, or all, auto or never;
*                           D_CFG_PARSEGEN_GLR_BINARIZE_FROM
*     glr_max_stack_nodes   1 to 4,294,967,295; D_PARSEGEN_PARSE_DEFAULT_NODES
*     glr_max_forest        1 to 4,294,967,295; D_PARSEGEN_PARSE_DEFAULT_FOREST
*     glr_max_empty_values  1 to 4,294,967,295;
*                           D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES
*     glr_max_partials      1 to 4,294,967,295;
*                           D_PARSEGEN_PARSE_DEFAULT_PARTIALS
*     glr_warnings          on or off; on
* so `--parsegen.glr_binarize_from=all` and
* DJINTERP_PARSEGEN_GLR_MAX_FOREST=16000000 work once d_parsegen_register has
* run. It installs the group's reader into the GLR parse
* (d_parsegen_parse_settings_from, glr.h), which reads the rows through their
* caches as a parse starts; until then, and in a build without the group
* (D_CFG_PARSEGEN_SETTINGS 0), each means its knob.
*   A row takes the same values as its option, extremes included: a cap far
* from its stock value is warned of as the parse starts, in its sink, unless
* glr_warnings is off or the parse's flags hold D_PARSEGEN_PARSE_QUIET.
*   The djin is made from the table D_PARSEGEN_SETTINGS, static and ready
* before the program runs (option_env.h's D_OPTION_ENV_DJIN_DECLARE). It is
* registered, and its values bound, before the program starts its threads: a
* parse reads the rows, and nothing in it writes them.
*
* HOW TO USE
* ----------
*   Call d_parsegen_register once, before threads start, to add the djin
* `parsegen` and install its reader; d_parsegen_unregister takes them away.
* Its rows are then set like any option: on the command line, in the
* environment (DJINTERP_PARSEGEN_*) or from a file.
*
* OPTIONS
* -------
*   The six rows above. d_parsegen_djin is the djin's frame, for reading or
* binding a row by its id, D_OPTION_ENV_DJIN_VAR(parsegen, <row>).
*
* CONFIGURATION
* -------------
*   Built only with D_CFG_PARSEGEN_SETTINGS on (cfg_parsegen.h). Each row
* defaults to its knob.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/c/settings.h
* link(s):   /docs/djinterp/c/option/knob_and_option.html
*            /docs/djinterp/modules/parsegen/c/BINARIZED.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE SETTINGS
    ------------
    1.  D_PARSEGEN_SETTINGS
    2.  D_PARSEGEN_SETTINGS_SCOPES
    3.  The djin
2.  OPERATIONS
    ----------
    1.  Registering
*/

#ifndef DJINTERP_C_PARSEGEN_SETTINGS_H
#define DJINTERP_C_PARSEGEN_SETTINGS_H 1

// djinterp
#include "../../../c/djinterp.h"                    // framework root
#include "../config/c/cfg_parsegen.h"               // D_INTERNAL_PARSEGEN_SETTINGS
#include "../../../c/option/option_env.h"           // dj_option_env, the djin's tables
#include "../../../c/option/option_env_registry.h"  // dj_option_env_registry
#include "./glr_options.h"                          // the caps' defaults
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t

#if ( (D_INTERNAL_PARSEGEN_SETTINGS == 1)  &&                                  \
      defined(INT64_MAX) )


//==============================================================================
// 1.  THE SETTINGS
//==============================================================================

// 1.1
// D_PARSEGEN_SETTINGS
//   table: the settings, rows X(m, id, row): `row` one of option_env.h's rows,
// named as the setting is, and `id` that name as an identifier. Each row's
// default is its knob; the slider's names are D_PARSEGEN_BINARIZE_ALL, _AUTO
// and _NEVER's (cfg_parsegen.h).
#define D_PARSEGEN_SETTINGS(X, m)                                              \
    X(m, glr_binarize_from,                                                    \
      D_OPTION_ENV_INT_RANGE_KNOB_NAMED("glr_binarize_from",                   \
                                        D_CFG_PARSEGEN_GLR_BINARIZE_FROM,      \
                                        1,                                     \
                                        INT64_C(4294967295),                   \
                                        dj_internal_parsegen_slider,           \
                                        "the shortest production a GLR "       \
                                        "parse binarizes: 1 to 4294967295, "   \
                                        "or all, auto or never"))              \
    X(m, glr_max_stack_nodes,                                                  \
      D_OPTION_ENV_INT_RANGE_KNOB("glr_max_stack_nodes",                       \
                                  D_PARSEGEN_PARSE_DEFAULT_NODES,              \
                                  1,                                           \
                                  INT64_C(4294967295),                         \
                                  "the most stack nodes a GLR parse makes: "   \
                                  "1 to 4294967295"))                          \
    X(m, glr_max_forest,                                                       \
      D_OPTION_ENV_INT_RANGE_KNOB("glr_max_forest",                            \
                                  D_PARSEGEN_PARSE_DEFAULT_FOREST,             \
                                  1,                                           \
                                  INT64_C(4294967295),                         \
                                  "the most forest nodes and families a GLR "  \
                                  "parse makes: 1 to 4294967295"))             \
    X(m, glr_max_empty_values,                                                 \
      D_OPTION_ENV_INT_RANGE_KNOB("glr_max_empty_values",                      \
                                  D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES,       \
                                  1,                                           \
                                  INT64_C(4294967295),                         \
                                  "the most values one symbol's empty "        \
                                  "derivation takes: 1 to 4294967295"))        \
    X(m, glr_max_partials,                                                     \
      D_OPTION_ENV_INT_RANGE_KNOB("glr_max_partials",                          \
                                  D_PARSEGEN_PARSE_DEFAULT_PARTIALS,           \
                                  1,                                           \
                                  INT64_C(4294967295),                         \
                                  "the most partial reductions one position "  \
                                  "of a binarized parse holds: 1 to "          \
                                  "4294967295"))                               \
    X(m, glr_warnings,                                                         \
      D_OPTION_ENV_BOOL("glr_warnings",                                        \
                        1,                                                     \
                        "whether a GLR parse warns of a cap far from its "     \
                        "stock value"))

// 1.2
// D_PARSEGEN_SETTINGS_SCOPES
//   table: the djin's scopes, rows X(m, scope): none, as its rows are read
// in the global scope.
#define D_PARSEGEN_SETTINGS_SCOPES(X, m)

// 1.3    The djin
//------------------------------------------------------------------------------
// d_parsegen_setting_glr_binarize_from to d_parsegen_setting_glr_warnings
// and d_parsegen_settings, the settings' places and count; d_parsegen_scopes,
// 0; and d_parsegen_djin, the djin's frame, named "parsegen", whose rows a
// caller reads or binds by D_OPTION_ENV_DJIN_VAR(parsegen, <row>). A suite
// checks its rows with d_option_env_verify.
D_OPTION_ENV_DJIN_DECLARE(parsegen,
                          D_PARSEGEN_SETTINGS,
                          D_PARSEGEN_SETTINGS_SCOPES);


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 2.1    Registering
//------------------------------------------------------------------------------
/**
 * @brief Registers the djin `parsegen` in a registry, and installs its reader
 *        into the GLR parse, so that an option of 0 reads its row.
 *
 * @note Called before the program starts its threads. A djin is in one
 *       registry at a time: d_parsegen_unregister takes it off.
 *
 * @param[in,out] _registry  the registry; NULL for the program's
 *                           (d_option_env_registry()).
 * @return the djin's place in the registry; KEY_DUPLICATE where a djin of
 *         the name is there already; the registry's failure otherwise, the
 *         reader then not installed.
 */
struct dj_option_result
d_parsegen_register(
    struct dj_option_env_registry* _registry
);

/**
 * @brief Takes the djin off the registry it is in, and puts the GLR parse
 *        back on its knobs.
 *
 * @return D_OPTION_STATUS_OK, or KEY_ABSENT where the djin is in none.
 */
struct dj_option_result
d_parsegen_unregister(void);

D_EXTERN_C_END

#endif  // D_INTERNAL_PARSEGEN_SETTINGS && INT64_MAX


#endif  // DJINTERP_C_PARSEGEN_SETTINGS_H
