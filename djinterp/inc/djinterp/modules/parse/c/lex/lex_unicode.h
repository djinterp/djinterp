/*******************************************************************************
* djinterp [parse.lex]                                             lex_unicode.h
*
* UTF-8 decoding and the identifier character classes of C and C++.
*   Which code points may appear in an identifier is a fact about the
* standard, and the standards disagree: C99 and C11 each published a closed
* table in an annex, and C23 and C++ replaced both with UAX #31's XID_Start
* and XID_Continue, which move with every Unicode release.  The set a dialect
* uses is one of the D_LEX_IDSET_* constants below, and every test here takes
* it, so the scanner asks one question whatever the language.
*   C++ uses UAX #31 at every level.  P1949 was adopted for C++23 as a defect
* report against the earlier standards, and both major compilers apply it
* retroactively; C, which made no such change, keeps its annexes until C23.
*   The tables, in lex_unicode_data.h, come from the Unicode Character
* Database and are never edited by hand; d_lex_unicode_version names the
* release they came from.
*
* HOW TO USE
* ----------
*   Ask d_lex_unicode_is_id_start and d_lex_unicode_is_id_continue whether a
* code point may begin or continue an identifier under a D_LEX_IDSET_ set;
* check a name's normalization with d_lex_unicode_nfc_check and
* d_lex_unicode_is_nfc; measure a code point's UTF-8 form with
* d_lex_utf8_length.
*
* OPTIONS
* -------
*   The identifier set each test takes: D_LEX_IDSET_C99, D_LEX_IDSET_C11 or
* D_LEX_IDSET_XID.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/lex/lex_unicode.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.22
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Identifier sets
         1.  D_LEX_IDSET_NONE
         2.  D_LEX_IDSET_C99
         3.  D_LEX_IDSET_C11
         4.  D_LEX_IDSET_XID
    2.  Normalization
         1.  dj_lex_nfc_check
2.  OPERATIONS
    ----------
    1.  UTF-8
    2.  Code points
    3.  Identifier classes
    4.  Normalization
*/

#ifndef DJINTERP_C_PARSE_LEX_UNICODE_H
#define DJINTERP_C_PARSE_LEX_UNICODE_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    Identifier sets
//------------------------------------------------------------------------------
// 1.1.1
// D_LEX_IDSET_NONE
//   constant: only the basic identifier characters; C89 has no other.
#define D_LEX_IDSET_NONE  0u

// 1.1.2
// D_LEX_IDSET_C99
//   constant: ISO/IEC 9899:1999 Annex D, whose digits may not begin a name.
#define D_LEX_IDSET_C99   1u

// 1.1.3
// D_LEX_IDSET_C11
//   constant: ISO/IEC 9899:2011 Annex D, shared by C17; D.2 may not begin a
// name.
#define D_LEX_IDSET_C11   2u

// 1.1.4
// D_LEX_IDSET_XID
//   constant: UAX #31 XID_Start and XID_Continue, for C23 and all of C++.
#define D_LEX_IDSET_XID   3u

// 1.2    Normalization
//------------------------------------------------------------------------------
// 1.2.1
// dj_lex_nfc_check
//   enum: the UAX #15 quick-check answer for one code point.  NO is final: a
// name containing the character is not in NFC.  MAYBE means the character may
// compose with the one before it, so only a full normalization can decide.
enum dj_lex_nfc_check
{
    D_LEX_NFC_YES   = 0,
    D_LEX_NFC_MAYBE = 1,
    D_LEX_NFC_NO    = 2
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 2.1    UTF-8
//------------------------------------------------------------------------------
/**
 * @brief The length of a code point's UTF-8 form.
 *
 * @note Decoding is phase 1's, d_source_utf8_decode in source_reader.h.
 *
 * @param[in] _code_point  the code point.
 * @return 1 to 4; 0 for one that is not a scalar value.
 */
size_t
d_lex_utf8_length(
    uint32_t _code_point
);

// 2.2    Code points
//------------------------------------------------------------------------------
/**
 * @brief Whether a code point is a Unicode scalar value: at most U+10FFFF and
 *        not a surrogate.
 *
 * @param[in] _code_point  the code point.
 * @return true for a scalar value, false otherwise.
 */
bool
d_lex_unicode_is_scalar(
    uint32_t _code_point
);

// 2.3    Identifier classes
//------------------------------------------------------------------------------
/**
 * @brief Whether a code point may begin an identifier under an identifier set.
 *
 * @note ASCII is answered false, for the scanner tests the basic characters
 *       itself.
 *
 * @param[in] _set         a D_LEX_IDSET_* value.
 * @param[in] _code_point  the code point.
 * @return true where it may, false otherwise and for an unknown set.
 */
bool
d_lex_unicode_is_id_start(
    unsigned _set,
    uint32_t _code_point
);

/**
 * @brief Whether a code point may continue an identifier under an identifier
 *        set.
 *
 * @note ASCII is answered false, for the scanner tests the basic characters
 *       itself.
 *
 * @param[in] _set         a D_LEX_IDSET_* value.
 * @param[in] _code_point  the code point.
 * @return true where it may, false otherwise and for an unknown set.
 */
bool
d_lex_unicode_is_id_continue(
    unsigned _set,
    uint32_t _code_point
);

// 2.4    Normalization
//------------------------------------------------------------------------------
/**
 * @brief The NFC quick check of a code point.
 *
 * @param[in] _code_point  the code point.
 * @return D_LEX_NFC_YES, D_LEX_NFC_MAYBE or D_LEX_NFC_NO.
 */
int
d_lex_unicode_nfc_check(
    uint32_t _code_point
);

/**
 * @brief Decides whether a sequence of code points is in NFC.
 *
 * @note Exact when `_complete`: the sequence is decomposed, reordered and
 *       recomposed by UAX #15 and compared with itself.  When the caller
 *       holds only part of a name, only the quick check's definite answers -
 *       a NO character, or combining marks out of canonical order - count,
 *       so the result can miss a violation but never invents one.
 *
 * @param[in] _code_points  the sequence.
 * @param[in] _count        its length.
 * @param[in] _complete     whether the sequence is the whole name.
 * @return `true` if the sequence is in NFC, or could not be shown not to be.
 */
bool
d_lex_unicode_is_nfc(
    const uint32_t* _code_points,
    size_t          _count,
    bool            _complete
);

/**
 * @brief The Unicode release the tables were generated from.
 *
 * @return its version, as text.
 */
const char*
d_lex_unicode_version(void);

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_LEX_UNICODE_H
