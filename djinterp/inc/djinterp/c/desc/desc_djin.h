/*******************************************************************************
* djinterp [desc]                                                    desc_djin.h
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
* program's route does. A French word is asked about in French:
*     djinterp desc form glisser --category=verb --language=fr
*
* OPTIONS
* -------
*   `form WORD --category=CATEGORY`: the word, as a lexicon spells it, and
* its category: verb, noun, adjective or adverb. Run by hand:
*     djinterp desc form run --category=verb
*   An answer is yes or no, choices by number or name (several, with spaces,
* where a question takes more than one), none, or the words a question asks
* for. A blank line or the end of the input ends the form unsettled.
*   `form --sheet=FILE`: the batch run over the review Sheet (DS34 A, DS42
* B, DS102 A). For each class the form asks about whose words the Words tab
* has, verbs, nouns, adjectives and adverbs in that order, the run takes its
* tab, Verbs, Nouns, Adjectives or Adverbs, making it where the Sheet has
* none; it gives the tab a Word column, a column for each question the form
* can ask of a word of the class, and Next and Line, and a row for each word
* of the class the Words tab has and it has none for. With --category, the
* run takes that class alone. Each row's word is then asked from its cells,
* an answer as the command line takes one: where every question is
* answered, Line gets the lexicon line and the Words tab's Form line and
* Form found columns the review row; else Next gets the question still to
* answer, its choices spelled out. The Sheet is written back whole, and the
* run says, for each class it took, how many words settled and how many
* wait, then how many settled verbs refuse each phrase.
*   `form --sheet=FILE --tree=DIR`: as `form --sheet`, and each settled
* row's line written into the tree, as one word's is (DS74 A): into its
* core.lex, or with `--domain=DOMAIN` into DOMAIN.lex, in its place. A line
* the file has as it is stays; a word the file lacks is written, unless,
* with no --domain, another of the tree's .lex files has it, which leaves it
* there; and a word the file has with another line is put in its place with
* `--replace`, while without it the file is not written at all and the run
* says which words. The file is written once, whole, when its new text reads
* back with every word, and the run says how many lines it wrote, replaced
* and found the same, and which words it left.
*   `form WORD --category=CATEGORY --tree=DIR`: as `form WORD`, and the word
* added to a tree at run time (DS51 B): DIR holds res/desc/<tag>/, and the
* settled line is written into its core.lex, among the words of its category
* in the common core, in order, or with `--domain=DOMAIN` into DOMAIN.lex;
* the file is written whole over itself once its new text reads back with
* the word in it, and the command says where the line went. A file that has
* the word already is left as it is, unless `--replace` says to put the new
* line in place of the word's own.
*   A tree, named by --tree or by the setting desc.tree (desc_options.h), is
* read when the form's session is made: its core.lex over the built-in core,
* and the words of its other .lex files that no core has, so that a word
* added is known to the next run with no rebuild; the next build takes it
* into the tables. --sheet's session reads it too.
*   The word's language, by its tag, en or fr, is the option
* D_DESC_DJIN_LANGUAGE names, or the setting desc.language (DS127 A): the
* session is on it, the questions are its own (dj_desc_fr_elicit, in
* French), and a tree's folder read and written is res/desc/TAG/; English by
* default (D_CFG_DESC_LANGUAGE).
*
* CONFIGURATION
* -------------
*   Without D_CFG_DESC_ENGLISH there are no questions; `form` says so. A
* language desc is not built with (D_CFG_DESC_FRENCH) is refused by name.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc_djin.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RECORD
    ----------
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

// D_DESC_DJIN_SHEET
//   constant: the form's option naming the review Sheet, for its batch run
// over the Sheet's verbs, nouns, adjectives and adverbs (DS34 A, DS42 B,
// DS102 A).
#define D_DESC_DJIN_SHEET "--sheet"

// D_DESC_DJIN_TREE
//   constant: the form's option naming a tree, a folder holding res/desc/:
// the session reads its lexicons over the built-in ones, and the settled
// line, or with --sheet each settled row's, is written into its core.lex in
// its place (DS51 B, DS74 A).
#define D_DESC_DJIN_TREE "--tree"

// D_DESC_DJIN_DOMAIN
//   constant: the form's option naming the domain whose .lex file in the
// tree takes the settled lines, in place of core.lex (DS51 B).
#define D_DESC_DJIN_DOMAIN "--domain"

// D_DESC_DJIN_REPLACE
//   constant: the form's flag that puts a settled line in place of its
// word's own, where the tree's file has one.
#define D_DESC_DJIN_REPLACE "--replace"

// D_DESC_DJIN_LANGUAGE
//   constant: the form's option naming the language the word is in, by its
// tag, en or fr: the session is on it, the questions are its own, and the
// tree's folder read is its (DS127 A); desc.language's by default.
#define D_DESC_DJIN_LANGUAGE "--language"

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
