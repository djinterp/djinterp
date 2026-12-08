/*******************************************************************************
* djinterp [c][desc]                                              desc_options.h
*
*   desc's djin, "desc": the variables a run sets to choose among what the
* knobs built. `ring` (name, line, sentence, detailed) says how much a
* description says, and `layers` (identity, type, state, intent, policy,
* health, provenance, contents, cost; names joined by '|', and '+' or '-' to
* edit the value in force) what it is about. A type declared to desc
* (d_desc_declare) is a scope of the djin, so desc.file_tree.ring sets its
* ring alone. `style` (units, facts), `form` (facts, text), `format` (text,
* json) and `text` (report, line) say how describe writes it
* (desc_machines.h), each per type as well. Defaults come from the knobs:
* D_CFG_DESC_RING, _LAYERS, _STYLE, _FORM, _FORMAT and _TEXT_PRESET; a
* choice the knobs did not build is refused by name.
*
*   Three more say what a session of desc's natural language does with a tie
* (desc_session.h, 3.7): `ties` (refuse, resolve), `tie_rules` (the rules
* that resolve one, in order, joined by commas: near, far, fewer, more,
* shallow, deep, order, rank, known, heard, machine, first) and `tie_offer`
* (chosen, all: whether a reading the rules set aside is offered when those
* before it are refused). Their defaults are D_CFG_DESC_TIES, _TIE_RULES and
* _TIE_OFFER (cfg_desc_session.h). A session does not read the djin: a
* program gives a session what the djin holds,
*     const char* rules = d_desc_option_tie_rules();
*     d_desc_set_ties_text(session, d_desc_option_ties(),
*                          d_desc_option_tie_offer(), rules, strlen(rules));
* and d_desc_set_ties_text refuses a chain that names a rule there is not.
*
*   The djin is static and ready before the program runs.
*
* HOW TO USE
* ----------
*   A program registers the djin to read settings into it with the registry's
* calls:
*     d_desc_register(NULL);                       // the program's registry
*     d_option_env_registry_import(d_option_env_registry(), "DJINTERP_");
* d_desc_option_ties, d_desc_option_tie_rules and d_desc_option_tie_offer give
* what it holds for a session's ties.
*
* OPTIONS
* -------
*   The djin's variables, above: ring, layers, style, form, format, text,
* json_integers, json_nonfinite, json_utf8, ties, tie_rules and tie_offer.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_OPTIONS builds the djin. With it 0, or below the option core's
* 64-bit floor, there is no djin, and the knobs decide alone.
*
*
* path:      /inc/djinterp/c/desc/desc_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.12.08
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE DJIN
    --------
    1.  Built
    2.  Variables
    3.  The djin
    4.  Registering
2.  THE TIES
    --------
    1.  Accepting a tie
    2.  The rules
    3.  Offering what was set aside
*/

#ifndef DJINTERP_C_DESC_OPTIONS_H
#define DJINTERP_C_DESC_OPTIONS_H 1

// djinterp
#include "./desc_units.h"                                // the engine
#include "../option/option_env.h"                        // frames
#include "../option/option_env_registry.h"               // the registry
#include "../../config/c/desc/cfg_desc_session.h"        // the ties' knobs


//==============================================================================
// 1.  THE DJIN
//==============================================================================

// 1.1    Built
//------------------------------------------------------------------------------
// D_DESC_OPTIONS_BUILT
//   constant: 1 when this build has desc's djin.
#if D_CFG_DESC_ENABLED && D_CFG_DESC_OPTIONS && RE_STD_HAS_INT64
    #define D_DESC_OPTIONS_BUILT 1
#else
    #define D_DESC_OPTIONS_BUILT 0
#endif

#if D_DESC_OPTIONS_BUILT

D_EXTERN_C_BEGIN

// 1.2    Variables
//------------------------------------------------------------------------------
//   the djin's variables, by their place among its declarations;
// D_OPTION_ENV_ID(d_desc_djin()->depth, place) is a variable's id.

// D_DESC_VAR_RING
//   constant: desc.ring.
#define D_DESC_VAR_RING            0u

// D_DESC_VAR_LAYERS
//   constant: desc.layers.
#define D_DESC_VAR_LAYERS          1u

// D_DESC_VAR_STYLE
//   constant: desc.style.
#define D_DESC_VAR_STYLE           2u

// D_DESC_VAR_FORM
//   constant: desc.form.
#define D_DESC_VAR_FORM            3u

// D_DESC_VAR_FORMAT
//   constant: desc.format.
#define D_DESC_VAR_FORMAT          4u

// D_DESC_VAR_TEXT
//   constant: desc.text.
#define D_DESC_VAR_TEXT            5u

// D_DESC_VAR_JSON_INTEGERS
//   constant: desc.json_integers.
#define D_DESC_VAR_JSON_INTEGERS   6u

// D_DESC_VAR_JSON_NONFINITE
//   constant: desc.json_nonfinite.
#define D_DESC_VAR_JSON_NONFINITE  7u

// D_DESC_VAR_JSON_UTF8
//   constant: desc.json_utf8.
#define D_DESC_VAR_JSON_UTF8       8u

// D_DESC_VAR_TIES
//   constant: desc.ties.
#define D_DESC_VAR_TIES            9u

// D_DESC_VAR_TIE_RULES
//   constant: desc.tie_rules.
#define D_DESC_VAR_TIE_RULES       10u

// D_DESC_VAR_TIE_OFFER
//   constant: desc.tie_offer.
#define D_DESC_VAR_TIE_OFFER       11u

// D_DESC_VARS
//   constant: how many variables the djin declares.
#define D_DESC_VARS                12u

// 1.3    The djin
//------------------------------------------------------------------------------
/**
 * @brief desc's djin: its frame, static, ready before the program runs.
 *
 * @return the frame; never null.
 */
struct dj_option_env*
d_desc_djin(void);

// 1.4    Registering
//------------------------------------------------------------------------------
/**
 * @brief Registers desc's djin, so the registry's settings reach it.
 *
 * @param[in,out] _registry  the registry; null for the program's.
 * @return as d_option_env_registry_add.
 */
struct dj_option_result
d_desc_register(
    struct dj_option_env_registry* _registry
);

D_EXTERN_C_END

#endif  // D_DESC_OPTIONS_BUILT


//==============================================================================
// 2.  THE TIES
//==============================================================================

D_EXTERN_C_BEGIN

// 2.1    Accepting a tie
//------------------------------------------------------------------------------
/**
 * @brief What a session does with a tie, as the djin holds it: desc.ties,
 *        else D_CFG_DESC_TIES.
 *
 * @return 0 to refuse it, 1 to resolve it by the rules (desc_session.h's
 *         D_DESC_TIES_REFUSE and D_DESC_TIES_RESOLVE).
 */
uint32_t
d_desc_option_ties(void);

// 2.2    The rules
//------------------------------------------------------------------------------
/**
 * @brief The rules that resolve a tie, in order, as the djin holds them:
 *        desc.tie_rules, else D_CFG_DESC_TIE_RULES.
 *
 * @return their names joined by commas; never null. The djin's text lasts
 *         until a binding of it changes: copy it to keep it.
 */
const char*
d_desc_option_tie_rules(void);

// 2.3    Offering what was set aside
//------------------------------------------------------------------------------
/**
 * @brief Whether a reading the rules set aside is offered, as the djin holds
 *        it: desc.tie_offer, else D_CFG_DESC_TIE_OFFER.
 *
 * @return 1 when it is offered once those before it are refused (all), 0
 *         when it is never offered (chosen).
 */
uint32_t
d_desc_option_tie_offer(void);

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_OPTIONS_H
