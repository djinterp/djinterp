/*******************************************************************************
* djinterp [event]                                               event_options.h
*
*   Event's djin, "event": what a run may choose of what the knobs built. Its
* one setting, event.key_check, says whether a key is compared with the others
* as it registers (the log's decision 21): d_log_module_add asks it of a
* module's codes, and refuses the module where two keys meet. The knob comes
* first: where D_CFG_EVENT_KEY_CHECK leaves the comparison out, true is
* refused from every source, as not built.
*   The djin is made from the table D_EVENT_SETTINGS (option_env's decision
* 96), static and ready before the program runs. Nothing else of event's needs
* it: event.h leaves this header out, since it asks for option's units, and a
* program that never registers the djin has the comparison wherever it is
* built.
*
* HOW TO USE
* ----------
*   Codes register before a program usually reads its settings, so one whose
* environment or command line is to decide registers this djin first:
*     d_event_register(NULL);                     // the program's registry
*     d_option_env_registry_import(d_option_env_registry(), "DJINTERP_");
*     d_log_module_add(&my_module);               // compared, or not
* and DJINTERP_EVENT_KEY_CHECK=false leaves the comparison out of a run.
*
* OPTIONS
* -------
*   event.key_check: true, its default, where the comparison is built.
*
* CONFIGURATION
* -------------
*   D_CFG_EVENT_KEY_CHECK (cfg_event_common.h): 0 never builds the comparison,
* 1 builds it in debug builds, 2 always.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/event/event_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SETTINGS
    --------
    1.  The tables
         1.  D_EVENT_SETTINGS
         2.  D_EVENT_SETTINGS_SCOPES
    2.  The djin
    3.  What a setting says
*/

#ifndef DJINTERP_C_EVENT_OPTIONS_H
#define DJINTERP_C_EVENT_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL
// djinterp
#include "../djinterp.h"                            // framework root
#include "../option/option_env_registry.h"          // the djin, registering
#include "../../config/c/event/cfg_event_common.h"  // the knob, resolved
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64

#if RE_STD_HAS_INT64


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SETTINGS
//==============================================================================

// 1.1    The tables
//------------------------------------------------------------------------------
//   what the djin is made from (option_env.h's 2.5): the settings, rows
// X(m, id, row), and their scopes, rows X(m, scope).

// 1.1.1
// D_EVENT_SETTINGS
//   table: the one setting, event.key_check. Its default is whether the
// comparison is built, which is its ceiling too; the knob it names is the one
// that builds it.
#define D_EVENT_SETTINGS(X, m)                                                 \
    X(m,                                                                       \
      key_check,                                                               \
      D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_BOOL,                                 \
                       "key_check",                                            \
                       NULL,                                                   \
                       0u,                                                     \
                       d_option_env_true,                                      \
                       (D_INTERNAL_EVENT_KEY_CHECK_BUILT != 0) ? 0u : 1u,      \
                       NULL,                                                   \
                       D_INTERNAL_EVENT_KEY_CHECK_BUILT,                       \
                       INT64_MIN,                                              \
                       INT64_MAX,                                              \
                       0.0,                                                    \
                       NULL,                                                   \
                       "D_CFG_EVENT_KEY_CHECK",                                \
                       "compare a code's key with the others' as it "          \
                       "registers, where built"))

// 1.1.2
// D_EVENT_SETTINGS_SCOPES
//   table: the djin's scopes: none.
#define D_EVENT_SETTINGS_SCOPES(X, m)

// 1.2    The djin
//------------------------------------------------------------------------------
// d_event_djin, the djin's frame; and each setting's place,
// d_event_setting_<id>.
D_OPTION_ENV_DJIN_DECLARE(event,
                          D_EVENT_SETTINGS,
                          D_EVENT_SETTINGS_SCOPES);

/**
 * @brief Registers event's djin, so the registry's settings reach it. What
 *        the program had bound in it before is gone, as
 *        d_option_env_registry_add has it.
 *
 * @param[in,out] _registry  the registry; null for the program's, the one
 *                           d_event_key_check asks.
 * @return as d_option_env_registry_add.
 */
struct dj_option_result
d_event_register(
    struct dj_option_env_registry* _registry
);

// 1.3    What a setting says
//------------------------------------------------------------------------------
/**
 * @brief Whether this run compares a key with the others as it registers.
 *
 * @return false where the build leaves the comparison out; else what
 *         event.key_check says, where the program's registry holds event's
 *         djin; else true.
 *
 * It asks the program's registry for the djin by its name, so that a unit
 * that calls it, as the log's does, does not link event_options.c.
 */
D_INLINE
bool
d_event_key_check(void)
{
#if D_INTERNAL_EVENT_KEY_CHECK_BUILT
    const struct dj_option_env* const djin  =
        d_option_env_registry_find(d_option_env_registry(),
                                   "event",
                                   5u);
    const struct dj_option_result     found = d_option_env_find(djin,
                                                                "key_check",
                                                                9u);

    // no djin of event's in the registry: as built
    return (found.is_ok)
               ? d_option_env_bool(djin,
                                   D_OPTION_ENV_GLOBAL,
                                   found.payload.value)
               : true;
#else
    return false;
#endif
}

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_EVENT_OPTIONS_H
