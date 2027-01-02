/*******************************************************************************
* djinterp [desc]                                                 desc_options.h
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
*   The djin is static and ready before the program runs. A program
* registers it to read settings into it with the registry's calls:
*     d_desc_register(NULL);                       // the program's registry
*     d_option_env_registry_import(d_option_env_registry(), "DJINTERP_");
* With D_CFG_DESC_OPTIONS 0, or below the option core's 64-bit floor, there
* is no djin, and the knobs decide alone.
*   `ties`, `tie_rules` and `tie_offer` say how a session parts readings tied
* at the best cost (DS5 A). `tree` names a tree, a folder holding
* res/desc/<tag>/, whose lexicons the sessions desc's djin makes read over
* the built-in ones (DS51 B): `djinterp desc form` reads them, and adds a
* word to them with --tree. `frame_phrases` is the most phrases a verb's frame
* may list in the lexicons a program reads from files, a tree's and the line
* the form writes into one (DS67 A): 1 to D_CFG_DESC_FRAME_PHRASES, which it
* is by default. `clarify` says whether a session asks which is meant when a
* sentence offered to several receivers could mean more than one thing (off,
* or ask; DS92 A), and `clarify_list` below how many possibilities a question
* is answered for each instead (DS93 A); a program gives them to its session.
* So too a session's reading (DS156 A): `fold` (off, on), `noun_is` (off,
* on), `check_all` (first, every), `lr_exact` (off, on), `lr_budget` (0 for
* parsegen's cap, or the most items), `grammar_strict` (off, on) and `meant`
* (off, on), whether a sentence is said back as what it was taken to mean
* (DS99 A).
* d_desc_option_give gives a session every one of them at once (DS159 A).
* `language` (en, fr) is the language the djin makes its sessions on, and so
* the one `djinterp desc form` asks about a word in (DS127 A).
*
* HOW TO USE
* ----------
*   d_desc_register adds the djin to a registry; d_desc_declare (desc_units.h)
* makes a type a scope of it, so its variables can be set for that type alone.
* d_desc_djin is the djin's frame.
*
* OPTIONS
* -------
*   desc.ring, desc.layers, desc.style, desc.form, desc.format, desc.text,
* desc.json_integers, desc.json_nonfinite and desc.json_utf8, each also
* desc.<type>.<name> for a declared type; desc.ties, desc.tie_rules,
* desc.tie_offer, desc.tree, desc.frame_phrases, desc.clarify,
* desc.clarify_list, desc.fold, desc.noun_is, desc.check_all, desc.lr_exact,
* desc.lr_budget, desc.grammar_strict, desc.language and desc.meant, for the
* run alone.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_OPTIONS (cfg_desc.h): whether the djin is built, and
* D_CFG_DESC_SCOPES, how many types it can declare. The rest are the
* D_CFG_DESC_* family in cfg_desc_session.h: each variable's default, the
* room kept for the tie's and the tree's texts, and desc.frame_phrases' most.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE DJIN
    --------
    1.  The build and the variables
         1.  D_DESC_OPTIONS_BUILT
         2.  D_DESC_VAR_*
              1.  D_DESC_VAR_RING
              2.  D_DESC_VAR_LAYERS
              3.  D_DESC_VAR_STYLE
              4.  D_DESC_VAR_FORM
              5.  D_DESC_VAR_FORMAT
              6.  D_DESC_VAR_TEXT
              7.  D_DESC_VAR_JSON_INTEGERS
              8.  D_DESC_VAR_JSON_NONFINITE
              9.  D_DESC_VAR_JSON_UTF8
              10. D_DESC_VAR_TIES
              11. D_DESC_VAR_TIE_RULES
              12. D_DESC_VAR_TIE_OFFER
              13. D_DESC_VAR_TREE
              14. D_DESC_VAR_FRAME_PHRASES
              15. D_DESC_VAR_CLARIFY
              16. D_DESC_VAR_CLARIFY_LIST
              17. D_DESC_VAR_FOLD
              18. D_DESC_VAR_NOUN_IS
              19. D_DESC_VAR_CHECK_ALL
              20. D_DESC_VAR_LR_EXACT
              21. D_DESC_VAR_LR_BUDGET
              22. D_DESC_VAR_GRAMMAR_STRICT
              23. D_DESC_VAR_LANGUAGE
              24. D_DESC_VAR_MEANT
              25. D_DESC_VARS
    2.  Registering
2.  THE TIES
    --------
    1.  Accepting a tie
    2.  The rules
    3.  Offering what was set aside
3.  THE TREE
    --------
    1.  d_desc_option_tree
4.  THE FRAMES
    ----------
    1.  d_desc_option_frame_phrases
5.  ASKING WHICH IS MEANT
    ---------------------
    1.  d_desc_option_clarify
    2.  d_desc_option_clarify_list
6.  A SESSION'S READING
    -------------------
    1.  d_desc_option_fold
    2.  d_desc_option_noun_is
    3.  d_desc_option_check_all
    4.  d_desc_option_lr_exact
    5.  d_desc_option_lr_budget
    6.  d_desc_option_grammar_strict
    7.  d_desc_option_meant
7.  A SESSION GIVEN THEM
    --------------------
    1.  d_desc_option_give
8.  THE LANGUAGE
    ------------
    1.  D_DESC_LANGUAGE_*
         1.  D_DESC_LANGUAGE_ENGLISH
         2.  D_DESC_LANGUAGE_FRENCH
    2.  d_desc_option_language
*/

#ifndef DJINTERP_C_DESC_OPTIONS_H
#define DJINTERP_C_DESC_OPTIONS_H 1

// djinterp
#include "./desc_units.h"                          // the engine
#include "../option/option_env.h"                  // frames
#include "../option/option_env_registry.h"         // the registry
#include "../../config/c/desc/cfg_desc_session.h"  // the session's knobs
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t, RE_STD_HAS_INT64


//==============================================================================
// 1.  THE DJIN
//==============================================================================

// 1.1    The build and the variables
//------------------------------------------------------------------------------
// 1.1.1
// D_DESC_OPTIONS_BUILT
//   constant: 1 when this build has desc's djin.
#if ( (D_CFG_DESC_ENABLED)  &&                                                 \
      (D_CFG_DESC_OPTIONS)  &&                                                 \
      (RE_STD_HAS_INT64) )
    #define D_DESC_OPTIONS_BUILT 1
#else
    #define D_DESC_OPTIONS_BUILT 0
#endif

#if D_DESC_OPTIONS_BUILT

D_EXTERN_C_BEGIN

// 1.1.2
// D_DESC_VAR_*
//   constants: the djin's variables, by their place among its declarations;
// D_OPTION_ENV_ID(d_desc_djin()->depth, place) is a variable's id.

// 1.1.2.1
// D_DESC_VAR_RING
//   constant: desc.ring's place among the djin's declarations.
#define D_DESC_VAR_RING  0u

// 1.1.2.2
// D_DESC_VAR_LAYERS
//   constant: desc.layers's place among the djin's declarations.
#define D_DESC_VAR_LAYERS  1u

// 1.1.2.3
// D_DESC_VAR_STYLE
//   constant: desc.style's place among the djin's declarations.
#define D_DESC_VAR_STYLE  2u

// 1.1.2.4
// D_DESC_VAR_FORM
//   constant: desc.form's place among the djin's declarations.
#define D_DESC_VAR_FORM  3u

// 1.1.2.5
// D_DESC_VAR_FORMAT
//   constant: desc.format's place among the djin's declarations.
#define D_DESC_VAR_FORMAT  4u

// 1.1.2.6
// D_DESC_VAR_TEXT
//   constant: desc.text's place among the djin's declarations.
#define D_DESC_VAR_TEXT  5u

// 1.1.2.7
// D_DESC_VAR_JSON_INTEGERS
//   constant: desc.json_integers's place among the djin's declarations.
#define D_DESC_VAR_JSON_INTEGERS  6u

// 1.1.2.8
// D_DESC_VAR_JSON_NONFINITE
//   constant: desc.json_nonfinite's place among the djin's declarations.
#define D_DESC_VAR_JSON_NONFINITE  7u

// 1.1.2.9
// D_DESC_VAR_JSON_UTF8
//   constant: desc.json_utf8's place among the djin's declarations.
#define D_DESC_VAR_JSON_UTF8  8u

// 1.1.2.10
// D_DESC_VAR_TIES
//   constant: desc.ties's place among the djin's declarations.
#define D_DESC_VAR_TIES       9u

// 1.1.2.11
// D_DESC_VAR_TIE_RULES
//   constant: desc.tie_rules's place among the djin's declarations.
#define D_DESC_VAR_TIE_RULES  10u

// 1.1.2.12
// D_DESC_VAR_TIE_OFFER
//   constant: desc.tie_offer's place among the djin's declarations.
#define D_DESC_VAR_TIE_OFFER  11u

// 1.1.2.13
// D_DESC_VAR_TREE
//   constant: desc.tree's place among the djin's declarations.
#define D_DESC_VAR_TREE       12u

// 1.1.2.14
// D_DESC_VAR_FRAME_PHRASES
//   constant: desc.frame_phrases's place among the djin's declarations.
#define D_DESC_VAR_FRAME_PHRASES  13u

// 1.1.2.15
// D_DESC_VAR_CLARIFY
//   constant: desc.clarify's place among the djin's declarations (DS92 A).
#define D_DESC_VAR_CLARIFY       14u

// 1.1.2.16
// D_DESC_VAR_CLARIFY_LIST
//   constant: desc.clarify_list's place among the djin's declarations (DS93
// A).
#define D_DESC_VAR_CLARIFY_LIST  15u

// 1.1.2.17
// D_DESC_VAR_FOLD
//   constant: desc.fold's place among the djin's declarations (DS156 A).
#define D_DESC_VAR_FOLD  16u

// 1.1.2.18
// D_DESC_VAR_NOUN_IS
//   constant: desc.noun_is's place among the djin's declarations (DS156 A).
#define D_DESC_VAR_NOUN_IS  17u

// 1.1.2.19
// D_DESC_VAR_CHECK_ALL
//   constant: desc.check_all's place among the djin's declarations (DS156 A).
#define D_DESC_VAR_CHECK_ALL  18u

// 1.1.2.20
// D_DESC_VAR_LR_EXACT
//   constant: desc.lr_exact's place among the djin's declarations (DS156 A).
#define D_DESC_VAR_LR_EXACT  19u

// 1.1.2.21
// D_DESC_VAR_LR_BUDGET
//   constant: desc.lr_budget's place among the djin's declarations (DS156 A).
#define D_DESC_VAR_LR_BUDGET  20u

// 1.1.2.22
// D_DESC_VAR_GRAMMAR_STRICT
//   constant: desc.grammar_strict's place among the djin's declarations (DS156
// A).
#define D_DESC_VAR_GRAMMAR_STRICT  21u

// 1.1.2.23
// D_DESC_VAR_LANGUAGE
//   constant: desc.language's place among the djin's declarations (DS127 A).
#define D_DESC_VAR_LANGUAGE  22u

// 1.1.2.24
// D_DESC_VAR_MEANT
//   constant: desc.meant's place among the djin's declarations (DS99 A).
#define D_DESC_VAR_MEANT  23u

// 1.1.2.25
// D_DESC_VARS
//   constant: how many variables the djin declares.
#define D_DESC_VARS           24u

D_EXTERN_C_END

#endif  // D_DESC_OPTIONS_BUILT

#if RE_STD_HAS_INT64

D_EXTERN_C_BEGIN

/**
 * @brief desc's djin: its frame, static, ready before the program runs.
 *
 * @return the frame; null in a build without the djin (D_DESC_OPTIONS_BUILT 0).
 */
struct dj_option_env*
d_desc_djin(void);

// 1.2    Registering
//------------------------------------------------------------------------------
/**
 * @brief Registers desc's djin, so the registry's settings reach it.
 *
 * @param[in,out] _registry  the registry; null for the program's.
 * @return as d_option_env_registry_add; INVALID_ARGUMENT without the djin.
 */
struct dj_option_result
d_desc_register(
    struct dj_option_env_registry* _registry
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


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


//==============================================================================
// 3.  THE TREE
//==============================================================================

// 3.1    d_desc_option_tree
//------------------------------------------------------------------------------
/**
 * @brief The tree whose lexicons the sessions desc's djin makes read over the
 *        built-in ones, as the djin holds it: desc.tree, else D_CFG_DESC_TREE.
 *
 * @return its path, "" for none; never null. The djin's text lasts until a
 *         binding of it changes: copy it to keep it.
 */
const char*
d_desc_option_tree(void);


//==============================================================================
// 4.  THE FRAMES
//==============================================================================

// 4.1    d_desc_option_frame_phrases
//------------------------------------------------------------------------------
/**
 * @brief The most phrases a verb's frame may list in a lexicon a program reads
 *        from a file, as the djin holds it: desc.frame_phrases, else
 *        D_CFG_DESC_FRAME_PHRASES (DS67 A). A program gives it to
 *        d_desc_lexicon_set_frame_phrases.
 *
 * @return 1 to D_CFG_DESC_FRAME_PHRASES.
 */
uint32_t
d_desc_option_frame_phrases(void);


//==============================================================================
// 5.  ASKING WHICH IS MEANT
//==============================================================================

// 5.1    d_desc_option_clarify
//------------------------------------------------------------------------------
/**
 * @brief What a session does with a sentence offered to several receivers that
 *        could mean more than one thing, as the djin holds it: desc.clarify,
 *        else D_CFG_DESC_CLARIFY (DS92 A). A program gives it to
 *        d_desc_set_clarify.
 *
 * @return D_DESC_CLARIFY_OFF (0) or D_DESC_CLARIFY_ASK (1).
 */
uint32_t
d_desc_option_clarify(void);

// 5.2    d_desc_option_clarify_list
//------------------------------------------------------------------------------
/**
 * @brief The list's bound, as the djin holds it: desc.clarify_list, else
 *        D_CFG_DESC_CLARIFY_LIST (DS93 A). A program gives it to
 *        d_desc_set_clarify_list.
 *
 * @return 0 to 255; 0 never lists.
 */
uint32_t
d_desc_option_clarify_list(void);


//==============================================================================
// 6.  A SESSION'S READING
//==============================================================================
//   How a session reads and checks its grammar, as the run sets it (DS156
// A): each a knob and a session's setter as well.

// 6.1    d_desc_option_fold
//------------------------------------------------------------------------------
/**
 * @brief Whether a session's readings fold a variant's meaning into its fact's
 *        (DS137 C), as the djin holds it: desc.fold, else D_CFG_DESC_FOLD. A
 *        program gives it to d_desc_set_fold.
 *
 * @return 1 for on, 0 for off.
 */
uint32_t
d_desc_option_fold(void);

// 6.2    d_desc_option_noun_is
//------------------------------------------------------------------------------
/**
 * @brief Whether a word's 's reads as "is" as well as the possessive (DS149 A),
 *        as the djin holds it: desc.noun_is, else D_CFG_DESC_NOUN_IS. A program
 *        gives it to d_desc_set_noun_is.
 *
 * @return 1 for on, 0 for off.
 */
uint32_t
d_desc_option_noun_is(void);

// 6.3    d_desc_option_check_all
//------------------------------------------------------------------------------
/**
 * @brief Whether a pack's check says each finding that fails or the first
 *        (DS154 C), as the djin holds it: desc.check_all, else
 *        D_CFG_DESC_CHECK_ALL. A program gives it to d_desc_set_check_all.
 *
 * @return 1 for each finding, 0 for the first.
 */
uint32_t
d_desc_option_check_all(void);

// 6.4    d_desc_option_lr_exact
//------------------------------------------------------------------------------
/**
 * @brief Whether the reader's tables are built with the exact pass (DS147 A),
 *        as the djin holds it: desc.lr_exact, else D_CFG_DESC_LR_EXACT. A
 *        program gives it to d_desc_set_lr_exact.
 *
 * @return 1 for on, 0 for off.
 */
uint32_t
d_desc_option_lr_exact(void);

// 6.5    d_desc_option_lr_budget
//------------------------------------------------------------------------------
/**
 * @brief The most LR items the reader's tables may hold, 0 for parsegen's cap
 *        (DS142 C), as the djin holds it: desc.lr_budget, else
 *        D_CFG_DESC_LR_BUDGET. A program gives it to d_desc_set_lr_budget.
 *
 * @return 0, parsegen's own cap, or the most items.
 */
uint32_t
d_desc_option_lr_budget(void);

// 6.6    d_desc_option_grammar_strict
//------------------------------------------------------------------------------
/**
 * @brief Whether d_desc_grammar refuses a text that makes a conflict no line
 *        declares (DS142 C), as the djin holds it: desc.grammar_strict, else
 *        D_CFG_DESC_GRAMMAR_STRICT. A program gives it to
 *        d_desc_set_grammar_strict.
 *
 * @return 1 for on, 0 for off.
 */
uint32_t
d_desc_option_grammar_strict(void);

// 6.7    d_desc_option_meant
//------------------------------------------------------------------------------
/**
 * @brief Whether a sentence offered to a receiver of logic forms is said back
 *        as its form's one sentence (DS99 A), as the djin holds it:
 *        desc.meant, else D_CFG_DESC_MEANT. A program gives it to
 *        d_desc_set_meant.
 *
 * @return 1 for on, 0 for off.
 */
uint32_t
d_desc_option_meant(void);


//==============================================================================
// 7.  A SESSION GIVEN THEM
//==============================================================================
//   Every setting the djin holds for a session, in one call (DS159 A): the
// ties' three, clarify and clarify_list, and the seven of a session's reading.
// It is a unit of its own, desc_options_give.c, which a program links where
// it links desc's sessions too; a program of the djin without a session, as
// the log's, links desc_options.c alone.

struct dj_desc;

// 7.1    d_desc_option_give
//------------------------------------------------------------------------------
/**
 * @brief Gives a session every setting desc's djin holds for one (DS159 A):
 *        desc.ties, desc.tie_offer and desc.tie_rules (d_desc_set_ties_text,
 *        the session's machine kept), desc.clarify, desc.clarify_list,
 *        desc.fold, desc.noun_is, desc.check_all, desc.lr_exact,
 *        desc.lr_budget, desc.grammar_strict and desc.meant, each the knob's
 *        where the run set none. The budget is given where it differs from
 *        the session's, so that the readers it keeps are kept.
 *
 * @param[in,out] _session  the session.
 * @return D_DESC_OK; D_DESC_BAD_ARGUMENT for no session; or the first
 *         setting the session refused, the rest given still.
 */
int
d_desc_option_give(
    struct dj_desc* _session
);


//==============================================================================
// 8.  THE LANGUAGE
//==============================================================================

// 8.1    D_DESC_LANGUAGE_*
//------------------------------------------------------------------------------
// 8.1.1
// D_DESC_LANGUAGE_ENGLISH
//   constant: desc.language's English (D_CFG_DESC_LANGUAGE's 0).
#define D_DESC_LANGUAGE_ENGLISH  0u

// 8.1.2
// D_DESC_LANGUAGE_FRENCH
//   constant: desc.language's French (D_CFG_DESC_LANGUAGE's 1).
#define D_DESC_LANGUAGE_FRENCH   1u

// 8.2    d_desc_option_language
//------------------------------------------------------------------------------
/**
 * @brief The language desc's djin makes its sessions on, and so the one
 *        `djinterp desc form` asks about a word in, as the djin holds it
 *        (DS127 A): desc.language, else D_CFG_DESC_LANGUAGE.
 *
 * @return D_DESC_LANGUAGE_ENGLISH or _FRENCH.
 */
uint32_t
d_desc_option_language(void);

D_EXTERN_C_END  // D_DESC_OPTIONS_BUILT


#endif  // DJINTERP_C_DESC_OPTIONS_H
