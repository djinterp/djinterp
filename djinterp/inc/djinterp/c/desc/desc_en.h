/*******************************************************************************
* djinterp [desc]                                                      desc_en.h
*
*   desc's English: the language dj_desc_en, and its number words for a caller
* to use alone. The language is data (res/desc/en/, made C in desc_en_data.c by
* desc_gen): its rules make a noun's plural ("box", "boxes"; "party",
* "parties"; "leaf", "leaves") and a verb's forms ("stop", "stopped",
* "stopping"), its irregular forms coming from the core lexicon, and guess an
* unknown plural's singular. What tables cannot hold is code (desc_en.c): its
* numbers, and its choice of "a" or "an" by how a word is said, not how it is
* spelled ("an hour", "a unicorn", "an 8-slot", "an SQLite table"), whose words
* are still the data's (articles.def, numbers.def).
*
*   Its numbers are read from words or digits, cardinal or ordinal ("one
* hundred and one", "twenty-first", "1,234", "21st", "two point five") and
* written in words with djinterp's text/numeric/number_to_string_en.h's flags
* and results, so the two agree word for word.
*
* HOW TO USE
* ----------
*   d_desc_new(&dj_desc_en) makes an English session, d_desc_new(&dj_desc_en_gb)
* a British one (L34 B): the same grammar and words, but those British English
* spells otherwise ("colour", "centre", "initialise", "cancelled") and its
* numbers' "and"; each reads the other's spelling. A style asking for -ize
* (desc_style.h's D_DESC_SPELLING_IZE, DS115 C) has the British one write
* Oxford's "initialize". d_desc_en_cardinal
* and d_desc_en_ordinal write a number in words; d_desc_en_article gives a
* word's article. The language's hooks (section 3) are its data's to name; a
* caller uses the functions above.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_ENGLISH builds the language.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc_en.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE LANGUAGE
    ------------
    1.  How numbers are written
    2.  English
2.  ENGLISH ALONE
    -------------
    1.  Numbers in words
    2.  Articles
3.  THE LANGUAGE'S HOOKS
    --------------------
    1.  The article
    2.  Numbers
*/

#ifndef DJINTERP_C_DESC_EN_H
#define DJINTERP_C_DESC_EN_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "./desc_language.h"                       // dj_desc_language
#include "../../config/c/desc/cfg_desc_session.h"  // D_CFG_DESC_ENGLISH
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // int64_t

#if D_CFG_DESC_ENGLISH


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE LANGUAGE
//==============================================================================

// 1.1    How numbers are written
//------------------------------------------------------------------------------
//   how numbers are written in words; the values of number_to_string_en.h's
// NTS_FLAG_*.

// D_DESC_EN_HYPHENS
//   constant: "twenty-one", not "twenty one".
#define D_DESC_EN_HYPHENS    0x1u

// D_DESC_EN_COMMAS
//   constant: "one thousand, two hundred".
#define D_DESC_EN_COMMAS     0x2u

// D_DESC_EN_AND
//   constant: "one hundred and one".
#define D_DESC_EN_AND        0x4u

// 1.2    English
//------------------------------------------------------------------------------
// dj_desc_en
//   constant: English: its profile, tables, hooks and data, its root's class
// dj_desc_en_meta.
extern const struct dj_desc_language dj_desc_en;

// dj_desc_en_meta
//   constant: English's class, "dj_desc_en", based on a language's
// (desc_object.h): a variant of English is a language whose class is based
// on this one.
extern const struct dj_desc_meta dj_desc_en_meta;

// dj_desc_en_gb
//   constant: British English (L34 B), English's variant: English's grammar
// and all else, but the words it spells otherwise ("colour", "centre",
// "initialise", "cancelled") and its numbers' "and" ("one hundred and
// five"), as language.def's variant lines say; its entries keep English's
// senses, so that a sentence means alike in both. Each reads the other's
// spelling. Its "-ise" is written "-ize" where a style asks for it (DS115
// C). Its grammar is English's, so a pack checked for English is checked
// for it.
extern const struct dj_desc_language dj_desc_en_gb;

// dj_desc_en_gb_meta
//   constant: British English's class, "dj_desc_en_gb", based on English's.
extern const struct dj_desc_meta dj_desc_en_gb_meta;

// dj_desc_en_elicit
//   constant: the word form's questions in English, elicit.def's lines,
// NULL-ended, for d_desc_elicit_new (desc_elicit.h); generated into a unit of
// their own, desc_en_elicit_data.c.
extern const char* const dj_desc_en_elicit[];


//==============================================================================
// 2.  ENGLISH ALONE
//==============================================================================

// 2.1    Numbers in words
//------------------------------------------------------------------------------
/**
 * @brief Writes an integer as English words, its cardinal: "twenty-one".
 *
 * @param[in]  _value     the integer.
 * @param[in]  _flags     how to write it: D_DESC_EN_HYPHENS, D_DESC_EN_COMMAS
 *                        and D_DESC_EN_AND, or 0.
 * @param[out] _out       where to write; always terminated when _capacity is
 *                        not 0.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the length the whole has, as d_desc_term_write gives it.
 */
size_t
d_desc_en_cardinal(
    int64_t  _value,
    unsigned _flags,
    char*    _out,
    size_t   _capacity
);

/**
 * @brief Writes an integer as English words, its ordinal: "twenty-first".
 *
 * @param[in]  _value     the integer.
 * @param[in]  _flags     how to write it: D_DESC_EN_HYPHENS, D_DESC_EN_COMMAS
 *                        and D_DESC_EN_AND, or 0.
 * @param[out] _out       where to write; always terminated when _capacity is
 *                        not 0.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the length the whole has, as d_desc_term_write gives it.
 */
size_t
d_desc_en_ordinal(
    int64_t  _value,
    unsigned _flags,
    char*    _out,
    size_t   _capacity
);

// 2.2    Articles
//------------------------------------------------------------------------------
/**
 * @brief The indefinite article before an English word as written: "an" before
 *        "hour", "8-slot" and "SQLite"; "a" before "unicorn" and "one".
 *
 * @param[in] _word   the word's bytes.
 * @param[in] _size   how many bytes.
 * @param[in] _flags  the word's entry's flags (D_DESC_FLAG_AN, D_DESC_FLAG_A,
 *                    D_DESC_FLAG_SPELLED), or 0.
 * @return "a" or "an".
 */
const char*
d_desc_en_article(
    const char* _word,
    size_t      _size,
    unsigned    _flags
);


//==============================================================================
// 3.  THE LANGUAGE'S HOOKS
//==============================================================================

// 3.1    The article
//------------------------------------------------------------------------------
/**
 * @brief d_desc_en_article, as English's article hook (fn_desc_article).
 *
 * @param[in] _language  the language it is called for; English reads nothing of
 *                       it.
 * @param[in] _word      the word's bytes.
 * @param[in] _size      how many bytes.
 * @param[in] _flags     the word's entry's flags, or 0.
 * @return "a" or "an".
 */
const char*
d_internal_desc_en_article(
    const struct dj_desc_language* _language,
    const char*                    _word,
    size_t                         _size,
    unsigned                       _flags
);

// 3.2    Numbers
//------------------------------------------------------------------------------
/**
 * @brief Reads a number in English words from the start of a sentence's words,
 *        as English's number hook (fn_desc_number_read): "twenty-one", "three
 *        hundred and five".
 *
 * @param[in]  _language  the language it is called for.
 * @param[in]  _words     the words, each as written, in lower case; "-" a
 *                        hyphen of its own.
 * @param[in]  _sizes     each word's size, in bytes.
 * @param[in]  _count     how many words.
 * @param[out] _out       the number read.
 * @return how many words it took, or 0 when they begin no number.
 */
size_t
d_internal_desc_en_number_read(
    const struct dj_desc_language* _language,
    const char* const*             _words,
    const size_t*                  _sizes,
    size_t                         _count,
    struct dj_desc_number*         _out
);

/**
 * @brief Writes a number in English words, its cardinal or its ordinal as the
 *        number says, as English's number hook (fn_desc_number_write):
 *        "twenty-one", "two point five".
 *
 * @param[in]  _language  the language it is called for.
 * @param[in]  _value     the number.
 * @param[in]  _flags     how to write it: D_DESC_EN_HYPHENS, D_DESC_EN_COMMAS
 *                        and D_DESC_EN_AND, or 0.
 * @param[in]  _features  the features it agrees with; English's numbers agree
 *                        with none.
 * @param[out] _out       where to write; always terminated when _capacity is
 *                        not 0.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the length the whole has, as d_desc_term_write gives it: a decimal
 *         says its whole part, "point" and each digit after; 0 for an ordinal
 *         that is not an integer.
 */
size_t
d_internal_desc_en_number_write(
    const struct dj_desc_language* _language,
    const struct dj_desc_number*   _value,
    unsigned                       _flags,
    dj_desc_features               _features,
    char*                          _out,
    size_t                         _capacity
);

D_EXTERN_C_END

#endif  // D_CFG_DESC_ENGLISH


#endif  // DJINTERP_C_DESC_EN_H
