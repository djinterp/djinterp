/*******************************************************************************
* djinterp [c][desc]                                                 desc_djin.h
*
*   desc's djin record (DS38 B): the djin a program registers to reach desc
* by its commands - its settings, desc's frame (desc_options.h), and its one
* command, `form`, which the djinterp program routes `djinterp desc form` to
* (DS39 A, DESIGN.html 6.4). `form` asks people about a word through desc's
* word form (desc_elicit.h): a question at a time on its standard output, an
* answer a line on its standard input, and once the word is settled and
* confirmed, the word's lexicon line, its corpus lines and its review row.
*
* HOW TO USE
* ----------
*   A program registers desc's frame (d_desc_register), then the record:
*     d_djin_register(&set, d_desc_djin_record());
*   and makes each of its commands a command of its parser, as the djinterp
* program's route does.
*
* OPTIONS
* -------
*   `form WORD --category=CATEGORY`: the word, as a lexicon spells it, and
* its category: verb, noun, adjective or adverb. Run by hand:
*     djinterp desc form run --category=verb
*   An answer is yes or no, choices by number or name (several, with spaces,
* where a question takes more than one), none, or the words a question asks
* for. A blank line or the end of the input ends the form unsettled.
*
* CONFIGURATION
* -------------
*   Without D_CFG_DESC_ENGLISH there are no questions; `form` says so.
*
*
* path:      /inc/djinterp/c/desc/desc_djin.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.10
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RECORD
    -----------
    1.  The command's names
    2.  The record
*/

#ifndef DJINTERP_C_DESC_DJIN_H
#define DJINTERP_C_DESC_DJIN_H 1

// djinterp
#include "../djinterp.h"                              // framework root
#include "../../modules/interp/c/djin.h"              // dj_djin


D_EXTERN_C_BEGIN

//==============================================================================
// 1.  THE RECORD
//==============================================================================

// 1.1    The command's names
//------------------------------------------------------------------------------

// D_DESC_DJIN_FORM
//   constant: the form's command, `djinterp desc form`.
#define D_DESC_DJIN_FORM "form"

// D_DESC_DJIN_WORD
//   constant: the form's operand, the word it asks about.
#define D_DESC_DJIN_WORD "WORD"

// D_DESC_DJIN_CATEGORY
//   constant: the form's option naming the word's category: verb, noun,
// adjective or adverb.
#define D_DESC_DJIN_CATEGORY "--category"

// 1.2    The record
//------------------------------------------------------------------------------

/**
 * @brief desc's djin record: its name, "desc"; its version and summary; its
 *        commands; and its settings, desc's frame (d_desc_djin).
 *
 * @return the record, static; never null. Its frame must be in the set's
 *         registry, or d_djin_register registers it there.
 */
const struct dj_djin*
d_desc_djin_record(void);

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_DJIN_H
