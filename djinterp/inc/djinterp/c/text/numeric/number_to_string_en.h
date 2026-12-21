/*******************************************************************************
* djinterp [text]                                          number_to_string_en.h
*
* English number words: cardinals, ordinal words and abbreviated ordinals for
* every signed 64-bit value.
*   British usage by default: "and" before the tens, a hyphen in the compounds
* and commas between the groups of thousands, each a flag.
*
* HOW TO USE
* ----------
*   Size a buffer with D_NTS_I64_BUFFER_SIZE and pass it with the value and the
* flags: d_nts_cardinal_i64(buffer, sizeof(buffer), 1234, D_NTS_FLAGS_DEFAULT)
* writes "one thousand, two hundred and thirty-four". Each function returns the
* length the text needs, so a NULL buffer measures it first.
*
* OPTIONS
* -------
*   Each call's flags: D_NTS_FLAG_HYPHENS, D_NTS_FLAG_COMMAS, D_NTS_FLAG_AND; or
* D_NTS_FLAGS_PROGRAM, for the program's flags, which d_nts_set_program_flags
* and the djin nts_en set (number_to_string_djin.h).
*
* CONFIGURATION
* -------------
*   D_CFG_NTS_EN_FLAGS (config/c/text/cfg_number_to_string.h): the flags a
* program starts with; all three unless the build says otherwise.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/numeric/number_to_string_en.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FLAGS AND SIZES
    ---------------
    1.  Flags
    2.  Sizes
2.  WRITING NUMBERS
    ---------------
    1.  Cardinals and ordinals
3.  THE PROGRAM'S FLAGS
    -------------------
    1.  Reading and setting them
*/

#ifndef DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_EN_H
#define DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_EN_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../config/c/text/numeric/cfg_number_to_string.h"  // D_CFG_NTS_EN_FLAGS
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
// 1.  FLAGS AND SIZES
//==============================================================================

// 1.1    Flags
//------------------------------------------------------------------------------
// 1.1.1
// dj_nts_en_flag
//   enum: what a call's flags may combine; the default is the knob's.
enum dj_nts_en_flag
{
    // none of the flags.
    D_NTS_FLAG_NONE     = 0u,
    // a hyphen in the compounds: "twenty-one".
    D_NTS_FLAG_HYPHENS  = 1u << 0,
    // ", " between the groups of thousands, and "," in an abbreviated ordinal:
    // "1,234th".
    D_NTS_FLAG_COMMAS   = 1u << 1,
    // "and" before the tens: "one hundred and one".
    D_NTS_FLAG_AND      = 1u << 2,
    // the knob's, D_CFG_NTS_EN_FLAGS
    D_NTS_FLAGS_DEFAULT = D_CFG_NTS_EN_FLAGS
};

// 1.1.2
// D_NTS_FLAGS_PROGRAM
//   constant: passed as a call's flags, takes the program's in their place
// (d_nts_program_flags).
#define D_NTS_FLAGS_PROGRAM 0x80000000u

// 1.2    Sizes
//------------------------------------------------------------------------------
// 1.2.1
// D_NTS_I64_BUFFER_SIZE
//   constant: a buffer that holds any of this header's texts for a signed
// 64-bit value, its terminating '\0' included.
#define D_NTS_I64_BUFFER_SIZE 256u


//==============================================================================
// 2.  WRITING NUMBERS
//==============================================================================
// each writes its text into _dst, as much as fits in _dst_cap bytes, always
// terminated when _dst_cap is not 0, and returns the length the whole text
// needs, its '\0' not counted: a NULL _dst or a _dst_cap of 0 measures it.

// 2.1    Cardinals and ordinals
//------------------------------------------------------------------------------
/**
 * @brief Writes the English cardinal form of a value.
 *
 * @note 1234 -> "one thousand, two hundred and thirty-four".
 *
 * @param[out] _dst      the buffer, or NULL to measure only.
 * @param[in]  _dst_cap  its size in bytes; 0 to measure only.
 * @param[in]  _value    the value.
 * @param[in]  _flags    NTS_FLAG_* combined, or D_NTS_FLAGS_PROGRAM.
 * @return the length of the whole text, its '\0' not counted: _dst_cap or
 *         more when the text was cut short.
 */
size_t
d_nts_cardinal_i64(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
);

/**
 * @brief Writes the English ordinal word of a value.
 *
 * @note 21 -> "twenty-first".
 *       The ordinal of the last word only: "one hundred and first".
 *
 * @param[out] _dst      the buffer, or NULL to measure only.
 * @param[in]  _dst_cap  its size in bytes; 0 to measure only.
 * @param[in]  _value    the value.
 * @param[in]  _flags    NTS_FLAG_* combined, or D_NTS_FLAGS_PROGRAM.
 * @return the length of the whole text, its '\0' not counted: _dst_cap or
 *         more when the text was cut short.
 */
size_t
d_nts_ordinal_i64(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
);

/**
 * @brief Writes the English abbreviated ordinal of a value.
 *
 * @note 1234 -> "1,234th", with D_NTS_FLAG_COMMAS.
 *       The suffix follows the last two digits: 11th, 12th, 13th, 21st.
 *
 * @param[out] _dst      the buffer, or NULL to measure only.
 * @param[in]  _dst_cap  its size in bytes; 0 to measure only.
 * @param[in]  _value    the value.
 * @param[in]  _flags    NTS_FLAG_* combined, or D_NTS_FLAGS_PROGRAM.
 * @return the length of the whole text, its '\0' not counted: _dst_cap or
 *         more when the text was cut short.
 */
size_t
d_nts_ordinal_abbrev_i64(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
);


//==============================================================================
// 3.  THE PROGRAM'S FLAGS
//==============================================================================
// the flags D_NTS_FLAGS_PROGRAM stands for. They start as the knob's,
// D_CFG_NTS_EN_FLAGS; d_nts_set_program_flags sets them, and so does
// d_nts_apply (number_to_string_djin.h) from the djin nts_en. Set them before
// the program starts its threads.

// 3.1    Reading and setting them
//------------------------------------------------------------------------------
/**
 * @brief The program's flags: what D_NTS_FLAGS_PROGRAM takes.
 *
 * @return the flags; D_CFG_NTS_EN_FLAGS's until they are set.
 */
unsigned
d_nts_program_flags(void);

/**
 * @brief Sets the program's flags: the module's own (hyphens, commas and "and")
 *        of _flags; the rest are dropped.
 *
 * @warning Not safe while another thread writes a number.
 *
 * @param[in] _flags  the flags.
 */
void
d_nts_set_program_flags(
    unsigned _flags
);

#ifdef __cplusplus
}
#endif  // __cplusplus

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_TEXT_NUMERIC_NUMBER_TO_STRING_EN_H
