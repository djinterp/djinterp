/*******************************************************************************
* djinterp [text]                                          number_to_string_la.h
*
* Latin number words: cardinals, ordinal words and abbreviated ordinals for
* every signed 64-bit value.
*   Classical vocabulary throughout: past the thousands the words stack
* "mille" and "milia" rather than borrow a later word for a million. The
* ordinals are masculine, nominative and singular; an abbreviated ordinal is a
* Roman numeral and a period, with a choice of forms past 3999.
*
* HOW TO USE
* ----------
*   Size a buffer with D_NTS_LA_I64_BUFFER_SIZE and pass it with the value and
* the flags: d_nts_la_cardinal_i64(buffer, sizeof(buffer), 1234,
* D_NTS_LA_FLAGS_DEFAULT) writes "mille ducenti triginta quattuor", and
* d_nts_la_ordinal_abbrev_i64 with 21 writes "XXI.". Each function returns the
* length the text needs, so a NULL buffer measures it first.
*
* OPTIONS
* -------
*   Each call's flags: D_NTS_LA_FLAG_COMMAS, D_NTS_LA_FLAG_ET, and the forms
* past 3999 in D_NTS_LA_FLAG_LARGE and D_NTS_LA_FLAG_FALLBACK; or
* D_NTS_LA_FLAGS_PROGRAM, for the program's. A struct dj_nts_la_large given to
* d_nts_la_ordinal_abbrev_i64_with chooses the forms past 3999 for one call. The
* program's flags and forms are what d_nts_la_set_program_flags,
* d_nts_la_set_program_large and the djin nts_la (number_to_string_djin.h) set.
*
* CONFIGURATION
* -------------
*   In config/c/text/cfg_number_to_string.h: D_CFG_NTS_LA_FLAGS, the flags a
* program starts with (none unless the build says otherwise); and
* D_CFG_NTS_LA_LARGE, D_CFG_NTS_LA_LARGE_FALLBACK and D_CFG_NTS_LA_M_LIMIT, the
* forms past 3999 it starts with (digits and a period unless the build says
* otherwise).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/numeric/number_to_string_la.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FLAGS, FORMS AND SIZES
    ----------------------
    1.  Flags
    2.  Forms past 3999
    3.  Sizes
2.  WRITING NUMBERS
    ---------------
    1.  Cardinals and ordinals
3.  THE PROGRAM'S CHOICES
    ---------------------
    1.  Forms past 3999
    2.  Flags
*/

#ifndef DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_LA_H
#define DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_LA_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../config/c/text/numeric/cfg_number_to_string.h"  // D_CFG_NTS_LA_*
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int64_t


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64

#ifdef __cplusplus
extern "C"
{
#endif  // __cplusplus


//==============================================================================
// 1.  FLAGS, FORMS AND SIZES
//==============================================================================

// 1.1    Flags
//------------------------------------------------------------------------------
// 1.1.1
// dj_nts_la_flag
//   enum: what a call's flags may combine; the default is the knob's.
enum dj_nts_la_flag
{
    // ", " between the recursive groups of thousands in a cardinal: off by
    // default, plain spaces being the more Latin-looking style.
    D_NTS_LA_FLAG_COMMAS   = 1u << 0,
    // " et " in the two-part compounds where Latin allows it: "viginti et
    // unus", "centum et unus", keeping the descending order.
    D_NTS_LA_FLAG_ET       = 1u << 1,
    // the knob's, D_CFG_NTS_LA_FLAGS
    D_NTS_LA_FLAGS_DEFAULT = D_CFG_NTS_LA_FLAGS
};

// 1.1.2
// D_NTS_LA_FLAGS_PROGRAM
//   constant: passed as a call's flags, takes the program's in their place
// (d_nts_la_program_flags).
#define D_NTS_LA_FLAGS_PROGRAM 0x80000000u

// 1.2    Forms past 3999
//------------------------------------------------------------------------------
//   an abbreviated ordinal past 3999 (MMMCMXCIX), where the standard numerals
// end, is written in a form, with a fallback past a numeral form's reach and,
// for the repeating form, a limit on its Ms. 0, and every magnitude to 3999,
// is written the same whatever the form.

// 1.2.1
// dj_nts_la_large_form
//   enum: the forms past 3999 (config/c/text/cfg_number_to_string.h, 1.2).
enum dj_nts_la_large_form
{
    // not given: the program's form is used.
    D_NTS_LA_LARGE_PROGRAM     = 0,
    // "4000.", as for 0; every value.
    D_NTS_LA_LARGE_DIGITS      = D_CFG_NTS_LA_LARGE_DIGITS,
    // the thousands with a bar over each letter, U+0305 after it, then the
    // rest: 4000 -> "I\xCC\x85V\xCC\x85."; to 3,999,999.
    D_NTS_LA_LARGE_VINCULUM    = D_CFG_NTS_LA_LARGE_VINCULUM,
    // the thousands in U+2180 (1,000), U+2181 (5,000), U+2182 (10,000),
    // U+2187 (50,000) and U+2188 (100,000), then the rest; to 399,999.
    D_NTS_LA_LARGE_APOSTROPHUS = D_CFG_NTS_LA_LARGE_APOSTROPHUS,
    // one M for every thousand, as clock faces write IIII: 4000 -> "MMMM.";
    // to m_limit Ms.
    D_NTS_LA_LARGE_REPEAT      = D_CFG_NTS_LA_LARGE_REPEAT,
    // nothing: the call returns 0 and writes an empty string.
    D_NTS_LA_LARGE_REFUSE      = D_CFG_NTS_LA_LARGE_REFUSE
};

// 1.2.2
// dj_nts_la_large
//   struct: the form, the fallback and the Ms' limit, for one call or for the
// program. A field left 0 (D_NTS_LA_LARGE_PROGRAM) is not given; for one call,
// neither is a field out of range.
struct dj_nts_la_large
{
    int      form;      // a dj_nts_la_large_form
    int      fallback;  // D_NTS_LA_LARGE_DIGITS or D_NTS_LA_LARGE_REFUSE
    unsigned m_limit;   // 4 to 700
};

// 1.2.3
// D_NTS_LA_FLAG_LARGE
//   macro: the form past 3999 as a field of a call's flags, beside
// D_NTS_LA_FLAG_COMMAS and D_NTS_LA_FLAG_ET:
// D_NTS_LA_FLAG_LARGE(D_NTS_LA_LARGE_VINCULUM). 0 takes the program's.
#define D_NTS_LA_FLAG_LARGE(form)     ( ((unsigned)(form) & 7u) << 4 )

// 1.2.4
// D_NTS_LA_FLAG_FALLBACK
//   macro: the fallback as a field of a call's flags. 0 takes the program's.
#define D_NTS_LA_FLAG_FALLBACK(form)  ( ((unsigned)(form) & 7u) << 8 )

// 1.3    Sizes
//------------------------------------------------------------------------------
// 1.3.1
// D_NTS_LA_I64_BUFFER_SIZE
//   constant: a buffer that holds any of this header's texts for a signed
// 64-bit value, the repeating form's 700 Ms and the terminating '\0' included.
#define D_NTS_LA_I64_BUFFER_SIZE 768u


//==============================================================================
// 2.  WRITING NUMBERS
//==============================================================================
// each writes its text into _dst, as much as fits in _dst_cap bytes, always
// terminated when _dst_cap is not 0, and returns the length the whole text
// needs, its '\0' not counted: a NULL _dst or a _dst_cap of 0 measures it.

// 2.1    Cardinals and ordinals
//------------------------------------------------------------------------------
/**
 * @brief Writes the Latin cardinal form of a value.
 *
 * @note 1234 -> "mille ducenti triginta quattuor"; 0 -> "nihil", a modern
 *       convenience. Past the thousands the words stack "mille" and "milia":
 *       2,000,000 -> "duo milia milia".
 *
 * @param[out] _dst      the buffer, or NULL to measure only.
 * @param[in]  _dst_cap  its size in bytes; 0 to measure only.
 * @param[in]  _value    the value.
 * @param[in]  _flags    NTS_LA_FLAG_* combined, or D_NTS_LA_FLAGS_PROGRAM.
 * @return the length of the whole text, its '\0' not counted: _dst_cap or
 *         more when the text was cut short.
 */
size_t
d_nts_la_cardinal_i64(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
);

/**
 * @brief Writes the Latin ordinal word of a value.
 *
 * @note 21 -> "vicesimus primus"; 2000 -> "bis millesimus". Masculine,
 *       nominative and singular.
 *
 * @param[out] _dst      the buffer, or NULL to measure only.
 * @param[in]  _dst_cap  its size in bytes; 0 to measure only.
 * @param[in]  _value    the value.
 * @param[in]  _flags    NTS_LA_FLAG_* combined, or D_NTS_LA_FLAGS_PROGRAM.
 * @return the length of the whole text, its '\0' not counted: _dst_cap or
 *         more when the text was cut short.
 */
size_t
d_nts_la_ordinal_i64(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
);

/**
 * @brief Writes the abbreviated Latin ordinal of a value: a Roman numeral and
 *        a period.
 *
 * @note 21 -> "XXI."; -44 -> "-XLIV."; 0 -> "0.", Latin having no numeral
 *       for it. Past 3999 the form is the flags' D_NTS_LA_FLAG_LARGE field,
 *       else the program's: digits and a period by default, 4000 -> "4000.".
 *
 * @param[out] _dst      the buffer, or NULL to measure only.
 * @param[in]  _dst_cap  its size in bytes; 0 to measure only.
 * @param[in]  _value    the value.
 * @param[in]  _flags    NTS_LA_FLAG_* combined with the forms' fields, or
 *                       D_NTS_LA_FLAGS_PROGRAM.
 * @return the length of the whole text, its '\0' not counted: _dst_cap or
 *         more when the text was cut short; 0, with an empty string written,
 *         when the form refuses the value.
 */
size_t
d_nts_la_ordinal_abbrev_i64(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
);

/**
 * @brief d_nts_la_ordinal_abbrev_i64, with the forms past 3999 given by a
 *        record as well.
 *
 * @note Each field of _large that is given wins over the flags', and each of
 *       the flags' fields that is given wins over the program's.
 *
 * @param[out] _dst      the buffer, or NULL to measure only.
 * @param[in]  _dst_cap  its size in bytes; 0 to measure only.
 * @param[in]  _value    the value.
 * @param[in]  _flags    NTS_LA_FLAG_* combined with the forms' fields, or
 *                       D_NTS_LA_FLAGS_PROGRAM.
 * @param[in]  _large    the forms for this call, or NULL for none.
 * @return the length of the whole text, its '\0' not counted: _dst_cap or
 *         more when the text was cut short; 0, with an empty string written,
 *         when the form refuses the value.
 */
size_t
d_nts_la_ordinal_abbrev_i64_with(
    char*                         _dst,
    size_t                        _dst_cap,
    int64_t                       _value,
    unsigned                      _flags,
    const struct dj_nts_la_large* _large
);


//==============================================================================
// 3.  THE PROGRAM'S CHOICES
//==============================================================================
// what a call that leaves a choice to the program gets. They start as the
// knobs'; the setters set them, and so does d_nts_apply
// (number_to_string_djin.h) from the djin nts_la. Set them before the program
// starts its threads.

// 3.1    Forms past 3999
//------------------------------------------------------------------------------
/**
 * @brief The program's forms past 3999.
 *
 * @note They start as the knobs': D_CFG_NTS_LA_LARGE,
 *       D_CFG_NTS_LA_LARGE_FALLBACK and D_CFG_NTS_LA_M_LIMIT.
 *
 * @param[out] _out  the record filled with them, every field given; or NULL,
 *                   to do nothing.
 */
void
d_nts_la_program_large(
    struct dj_nts_la_large* _out
);

/**
 * @brief Sets the program's forms past 3999: each field of _large that is
 *        given.
 *
 * @warning Not safe while another thread writes a number.
 *
 * @param[in] _large  the forms.
 * @return 1; or 0, changing nothing, when _large is NULL or a field given is
 *         out of range.
 */
int
d_nts_la_set_program_large(
    const struct dj_nts_la_large* _large
);

// 3.2    Flags
//------------------------------------------------------------------------------
/**
 * @brief The program's flags: what D_NTS_LA_FLAGS_PROGRAM takes.
 *
 * @return the flags; D_CFG_NTS_LA_FLAGS's until they are set.
 */
unsigned
d_nts_la_program_flags(void);

/**
 * @brief Sets the program's flags: the module's own (commas and et) of
 *        _flags; the rest are dropped.
 *
 * @warning Not safe while another thread writes a number.
 *
 * @param[in] _flags  the flags.
 */
void
d_nts_la_set_program_flags(
    unsigned _flags
);

#ifdef __cplusplus
}
#endif  // __cplusplus

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_LA_H
