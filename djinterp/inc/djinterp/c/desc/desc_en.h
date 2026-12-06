/*******************************************************************************
* djinterp [c][desc]                                                   desc_en.h
*
*   desc's English: the pack d_desc_en, and its number words for a caller
* to use alone. The pack is data (res/desc/en/, made C in desc_en_data.c by
* scripts/gen_desc.py): its rules make a noun's plural ("box", "boxes";
* "party", "parties"; "leaf", "leaves") and a verb's forms ("stop", "stopped",
* "stopping"), its irregular forms coming from the core lexicon, and guess an
* unknown plural's singular. What tables cannot hold is code (desc_en.c): its
* numbers, and its choice of "a" or "an" by how a word is said, not how it is
* spelled ("an hour", "a unicorn", "an 8-slot", "an SQLite table"), whose words
* are still the data's (articles.def, numbers.def).
*
*   Its numbers are read from words or digits, cardinal or ordinal ("one
* hundred and one", "twenty-first", "1,234", "21st", "two point five") and
* written in words with djinterp's text/number_to_string_en.h's flags and
* results, so the two agree word for word.
*
* HOW TO USE
* ----------
*   d_desc_new(&d_desc_en) makes an English session. d_desc_en_cardinal
* and d_desc_en_ordinal write a number in words; d_desc_en_article gives a
* word's article. The pack's hooks (section 3) are its data's to name; a
* caller uses the functions above.
*
* OPTIONS
* -------
*   None.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_ENGLISH builds the pack.
*
*
* path:      /inc/djinterp/c/desc/desc_en.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.11.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PACK
    --------
    1.  D_DESC_EN_*
    2.  d_desc_en
2.  ENGLISH ALONE
    -------------
    1.  d_desc_en_cardinal, d_desc_en_ordinal
    2.  d_desc_en_article
3.  THE PACK'S HOOKS
    ----------------
    1.  d_internal_desc_en_article
    2.  d_internal_desc_en_number_read, d_internal_desc_en_number_write
*/

#ifndef DJINTERP_C_DESC_EN_H
#define DJINTERP_C_DESC_EN_H 1

// djinterp
#include "./desc_language.h"                       // dj_desc_language
#include "../../config/c/desc/cfg_desc_session.h"  // D_CFG_DESC_ENGLISH


#if D_CFG_DESC_ENGLISH

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE PACK
//==============================================================================

// 1.1
// D_DESC_EN_*
//   constants: how numbers are written in words; the values of
// number_to_string_en.h's NTS_FLAG_*.
#define D_DESC_EN_HYPHENS    0x1u  // "twenty-one", not "twenty one"
#define D_DESC_EN_COMMAS     0x2u  // "one thousand, two hundred"
#define D_DESC_EN_AND        0x4u  // "one hundred and one"

// 1.2
// d_desc_en
//   constant: the English pack.
extern const struct dj_desc_language d_desc_en;


//==============================================================================
// 2.  ENGLISH ALONE
//==============================================================================

// 2.1
// d_desc_en_cardinal, d_desc_en_ordinal
//   functions: a number in words; the length, as d_desc_term_write gives.
size_t d_desc_en_cardinal(int64_t    _value,
                          unsigned   _flags,
                          char*      _out,
                          size_t     _capacity);
size_t d_desc_en_ordinal(int64_t    _value,
                         unsigned   _flags,
                         char*      _out,
                         size_t     _capacity);

// 2.2
// d_desc_en_article
//   function: "a" or "an" before a word (see fn_desc_article).
const char* d_desc_en_article(const char*   _word,
                              size_t        _size,
                              unsigned      _flags);


//==============================================================================
// 3.  THE PACK'S HOOKS
//==============================================================================

// 3.1
// d_internal_desc_en_article
//   function: d_desc_en_article, as the pack's article hook.
const char* d_internal_desc_en_article(
    const struct dj_desc_language*   _language,
    const char*                      _word,
    size_t                           _size,
    unsigned                         _flags
);

// 3.2
// d_internal_desc_en_number_read, d_internal_desc_en_number_write
//   functions: English's numbers in words, read and written, as the pack's
// number hooks (fn_desc_number_read, fn_desc_number_write).
size_t d_internal_desc_en_number_read(
    const struct dj_desc_language*   _language,
    const char* const*               _words,
    const size_t*                    _sizes,
    size_t                           _count,
    struct dj_desc_number*           _out
);
size_t d_internal_desc_en_number_write(
    const struct dj_desc_language*   _language,
    const struct dj_desc_number*     _value,
    unsigned                         _flags,
    dj_desc_features                 _features,
    char*                            _out,
    size_t                           _capacity
);


D_EXTERN_C_END

#endif  // D_CFG_DESC_ENGLISH


#endif  // DJINTERP_C_DESC_EN_H
