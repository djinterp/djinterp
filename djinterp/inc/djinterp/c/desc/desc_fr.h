/*******************************************************************************
* djinterp [desc]                                                      desc_fr.h
*
*   desc's French (DS120): the language dj_desc_fr, and its number words for a
* caller to use alone. The language is data (res/desc/fr/, made C in
* desc_fr_data.c by desc_gen): its rules make a noun's plural ("pile",
* "piles"; "journal", "journaux"), an adjective's feminine and plurals
* ("vide", "plein", "pleine"), and a verb's forms in each person, tense and
* mood ("empiler", "empilons", "empilait", "empilera", "empilerait",
* "empilé"), its irregular forms coming from the core lexicon. Its meanings
* are English's: a word's sense is the English lemma it means, so that a
* receiver reads French as it reads English. What tables cannot hold is code
* (desc_fr.c): its numbers, whose words are still the data's (numbers.def).
*   Its numbers are read from words or digits, cardinal or ordinal ("vingt et
* un", "soixante-dix", "quatre-vingt-dix-neuf", "deux cents", "vingt et
* unième", "1 234", "2,5", "1er", "2e") and written in words in the
* traditional spelling, as djinterp's text/number_to_string_fr.h writes them
* by default; a count that agrees with a feminine noun says "une" ("vingt et
* une piles").
*
* HOW TO USE
* ----------
*   d_desc_new(&dj_desc_fr) makes a French session. d_desc_fr_cardinal and
* d_desc_fr_ordinal write a number in words, in either gender. Its word form's
* questions, dj_desc_fr_elicit, make a form on a French word
* (d_desc_elicit_new; DS127 A). The language's hooks (section 3) are its
* data's to name; a caller uses the functions above.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_FRENCH builds the language.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc_fr.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE LANGUAGE
    ------------
    1.  French
2.  FRENCH ALONE
    ------------
    1.  Numbers in words
3.  THE LANGUAGE'S HOOKS
    --------------------
    1.  Numbers
*/

#ifndef DJINTERP_C_DESC_FR_H
#define DJINTERP_C_DESC_FR_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "./desc_language.h"                       // dj_desc_language
#include "../../config/c/desc/cfg_desc_session.h"  // D_CFG_DESC_FRENCH
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // int64_t

#if D_CFG_DESC_FRENCH


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE LANGUAGE
//==============================================================================

// 1.1    French
//------------------------------------------------------------------------------
// dj_desc_fr
//   constant: French, as desc's engine needs it (desc_fr_data.c).
extern const struct dj_desc_language dj_desc_fr;

// dj_desc_fr_meta
//   constant: French's class.
extern const struct dj_desc_meta dj_desc_fr_meta;

// dj_desc_fr_elicit
//   constant: the word form's questions in French, elicit.def's lines,
// NULL-ended, for d_desc_elicit_new (desc_elicit.h; DS127 A); generated into a
// unit of their own, desc_fr_elicit_data.c.
extern const char* const dj_desc_fr_elicit[];


//==============================================================================
// 2.  FRENCH ALONE
//==============================================================================

// 2.1    Numbers in words
//------------------------------------------------------------------------------
/**
 * @brief Writes a whole number's cardinal in French words: "vingt et un",
 *        "quatre-vingts", "moins deux cents"; "une" for one that agrees with a
 *        feminine noun ("vingt et une").
 *
 * @param[in]  _value     the number.
 * @param[in]  _feminine  1 for the feminine, else 0.
 * @param[out] _out       where to write; always terminated when _capacity is
 *                        not 0.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the length the whole text has, its NUL not counted.
 */
size_t
d_desc_fr_cardinal(
    int64_t _value,
    int     _feminine,
    char*   _out,
    size_t  _capacity
);

/**
 * @brief Writes a whole number's ordinal in French words: "premier" (or
 *        "première"), "deuxième", "vingt et unième".
 *
 * @param[in]  _value     the number.
 * @param[in]  _feminine  1 for the feminine, else 0.
 * @param[out] _out       where to write; always terminated when _capacity is
 *                        not 0.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the length the whole text has, its NUL not counted.
 */
size_t
d_desc_fr_ordinal(
    int64_t _value,
    int     _feminine,
    char*   _out,
    size_t  _capacity
);


//==============================================================================
// 3.  THE LANGUAGE'S HOOKS
//==============================================================================

// 3.1    Numbers
//------------------------------------------------------------------------------
/**
 * @brief French's hook that reads a number in words (fn_desc_number_read).
 *
 * @param[in]  _language  the language.
 * @param[in]  _words     the words, in small letters; "-" a hyphen of its own.
 * @param[in]  _sizes     their sizes in bytes.
 * @param[in]  _count     how many.
 * @param[out] _out       the number, set only when one is read.
 * @return how many words it read, 0 for none.
 */
size_t
d_internal_desc_fr_number_read(
    const struct dj_desc_language* _language,
    const char* const*             _words,
    const size_t*                  _sizes,
    size_t                         _count,
    struct dj_desc_number*         _out
);

/**
 * @brief French's hook that writes a number in words (fn_desc_number_write):
 *        its cardinal or ordinal, feminine where the features say so; a
 *        decimal's whole part, "virgule" and each digit by name.
 *
 * @param[in]  _language  the language.
 * @param[in]  _value     the number.
 * @param[in]  _flags     none of French's own yet: 0.
 * @param[in]  _features  what it agrees with: its gender.
 * @param[out] _out       where to write; always terminated when _capacity is
 *                        not 0.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the length the whole text has, its NUL not counted; 0 for an
 *         ordinal that is not whole.
 */
size_t
d_internal_desc_fr_number_write(
    const struct dj_desc_language* _language,
    const struct dj_desc_number*   _value,
    unsigned                       _flags,
    dj_desc_features               _features,
    char*                          _out,
    size_t                         _capacity
);

D_EXTERN_C_END

#endif  // D_CFG_DESC_FRENCH


#endif  // DJINTERP_C_DESC_FR_H
