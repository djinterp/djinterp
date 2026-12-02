/*******************************************************************************
* djinterp [c][text]                                     number_to_string_djin.h
*
*   The number modules' djins: nts_en, nts_es, nts_fr, nts_it, nts_pt and
* nts_la, one per module, each declaring the module's flags by name, and
* nts_la Latin's forms past 3999 as well:
*     nts_en.hyphens   nts_en.commas   nts_en.and
*     nts_es.group_dots   nts_it.group_dots   nts_pt.group_dots
*     nts_fr.hyphens   nts_fr.commas
*     nts_la.commas   nts_la.and   nts_la.large   nts_la.large_fallback
*     nts_la.m_limit
* Each default is its knob's (config/c/text/cfg_number_to_string.h), and a
* settings file, the environment or the command line sets them by full name,
* as every djin's (option_env_registry.h): --nts_la.large=vinculum, say. A
* setting is named for what it does, not for the word it writes, so one
* behaviour has one name in every language: nts_la.and writes "et" as
* nts_en.and writes "and".
*
*   THE MODULES DO NOT READ THEIR DJINS. A number module needs no option tier;
* it keeps the program's choice itself (nts_*_set_program_flags,
* nts_la_set_program_large). d_nts_apply reads each djin and writes its values
* there: call it after the settings arrive and before the program starts its
* threads, as for every setting (docs/djinterp/c/option/knob_and_option.html,
* point 4). A program that reads its settings again calls it again: the
* modules keep what it last wrote, not the djins. A program that never calls
* it keeps the knobs' choices, or its own.
*
*   On the option core's 64-bit floor, as option_env_registry.h is.
*
*
* path:      /inc/djinterp/c/text/number_to_string_djin.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE DJINS
    ---------
    1.  dj_nts_djin_id
    2.  d_nts_djin
    3.  d_nts_register
    4.  d_nts_apply
*/

#ifndef DJINTERP_C_TEXT_NUMBER_TO_STRING_DJIN_H
#define DJINTERP_C_TEXT_NUMBER_TO_STRING_DJIN_H 1

// djinterp
#include "../option/option_env_registry.h"  // the registry, a djin's frame

#if RE_STD_HAS_INT64

#ifdef __cplusplus
extern "C" {
#endif


//==============================================================================
// 1.  THE DJINS
//==============================================================================

// 1.1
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

// 1.2
// d_nts_djin
//   function: a module's djin, for a program that binds by value or reads
// where a value came from; NULL for an id that is none.
struct dj_option_env* d_nts_djin(int _id);

// 1.3
// d_nts_register
//   function: registers the six djins in _registry (NULL: the program's).
// Returns the last's place in the list, or the first failure: KEY_DUPLICATE
// for a djin registered already, CAPACITY for a list out of room.
struct dj_option_result d_nts_register(
                            struct dj_option_env_registry* _registry);

// 1.4
// d_nts_apply
//   function: writes each djin's values into its module's program choices:
// the flags, and Latin's forms past 3999. Each value is one its djin
// accepted, so every module takes it. The modules keep the values, not the
// djins: after the settings are read again, call it again, as d_log_init
// is.
void d_nts_apply(void);


#ifdef __cplusplus
}
#endif

#endif  // RE_STD_HAS_INT64

#endif  // DJINTERP_C_TEXT_NUMBER_TO_STRING_DJIN_H
