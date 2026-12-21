/*******************************************************************************
* djinterp [text]                                        number_to_string_djin.h
*
* The number modules' djins: nts_en, nts_es, nts_fr, nts_it, nts_pt and
* nts_la, one per module, each declaring the module's flags by name, and nts_la
* Latin's forms past 3999 as well.
*   The modules do not read their djins: a number module needs no option tier,
* and keeps the program's choice itself (nts_*_set_program_flags,
* d_nts_la_set_program_large). d_nts_apply reads each djin and writes its values
* there. A setting is named for what it does, not for the word it writes, so
* one behaviour has one name in every language: nts_la.and writes "et" as
* nts_en.and writes "and". On the option core's 64-bit floor, as
* option_env_registry.h is.
*
* HOW TO USE
* ----------
*   Call d_nts_register once at start-up, before the settings are read; then,
* after they arrive and before the program starts its threads, call
* d_nts_apply, as for every setting (docs/djinterp/c/option/
* knob_and_option.html, point 4). A program that reads its settings again
* calls it again: the modules keep what it last wrote, not the djins. A program
* that never calls it keeps the knobs' choices, or its own.
*
* OPTIONS
* -------
*   By full name, from a settings file, the environment or the command line, as
* every djin's (option_env_registry.h): nts_en.hyphens, nts_en.commas,
* nts_en.and; nts_es.group_dots, nts_it.group_dots, nts_pt.group_dots;
* nts_fr.hyphens, nts_fr.commas; nts_la.commas, nts_la.and, nts_la.large,
* nts_la.large_fallback and nts_la.m_limit: --nts_la.large=vinculum, say.
*
* CONFIGURATION
* -------------
*   Each setting's default is its knob's, in config/c/text/
* cfg_number_to_string.h: D_CFG_NTS_EN_FLAGS to D_CFG_NTS_LA_FLAGS, and
* D_CFG_NTS_LA_LARGE, D_CFG_NTS_LA_LARGE_FALLBACK and D_CFG_NTS_LA_M_LIMIT.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/numeric/number_to_string_djin.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE DJINS
    ---------
    1.  Ids
    2.  Djins
    3.  Applying them
*/

#ifndef DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_DJIN_H
#define DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_DJIN_H 1

// djinterp
#include "../../option/option_env_registry.h"  // the registry, a djin's frame

#if RE_STD_HAS_INT64

#ifdef __cplusplus
extern "C"
{
#endif  // __cplusplus


//==============================================================================
// 1.  THE DJINS
//==============================================================================

// 1.1    Ids
//------------------------------------------------------------------------------
// 1.1.1
// dj_nts_djin_id
//   enum: the six djins, a module each.
enum dj_nts_djin_id
{
    D_NTS_DJIN_EN = 0,  // nts_en
    D_NTS_DJIN_ES,      // nts_es
    D_NTS_DJIN_FR,      // nts_fr
    D_NTS_DJIN_IT,      // nts_it
    D_NTS_DJIN_PT,      // nts_pt
    D_NTS_DJIN_LA,      // nts_la
    D_NTS_DJINS
};

// 1.2    Djins
//------------------------------------------------------------------------------
/**
 * @brief A module's djin, for a program that binds by value or reads where a
 *        value came from.
 *
 * @param[in] _id  a dj_nts_djin_id.
 * @return the djin's frame; NULL for an id that is none.
 */
struct dj_option_env*
d_nts_djin(
    int _id
);

/**
 * @brief Registers the six djins.
 *
 * @param[in,out] _registry  the registry, or NULL for the program's
 *                           (d_option_env_registry).
 * @return the last's place in the list, or the first failure: KEY_DUPLICATE
 *         for a djin registered already, CAPACITY for a list out of room.
 */
struct dj_option_result
d_nts_register(
    struct dj_option_env_registry* _registry
);

// 1.3    Applying them
//------------------------------------------------------------------------------
/**
 * @brief Writes each djin's values into its module's program choices: the
 *        flags, and Latin's forms past 3999.
 *
 * @note Each value is one its djin accepted, so every module takes it. The
 *       modules keep the values, not the djins: after the settings are read
 *       again, call it again, as d_log_init is.
 * @warning Not safe while another thread writes a number.
 */
void
d_nts_apply(void);

#ifdef __cplusplus
}
#endif  // __cplusplus

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_DJIN_H
