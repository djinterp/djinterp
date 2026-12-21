/*******************************************************************************
* djinterp [text]                                                text_distance.h
*
* The edit distance between two texts, for "did you mean".
*   d_text_distance counts the fewest single-byte insertions, deletions and
* substitutions, and swaps of two neighbouring bytes, that make one text the
* other: the optimal string alignment distance, which is Levenshtein's with a
* swap counting one, as a typing slip usually is. D_TEXT_DISTANCE_NO_SWAP
* counts a swap as two, Levenshtein's own.
*   It takes a limit, and computes only the band of the table within it of the
* diagonal, three rows at a time, stopping as soon as a row holds nothing
* within it: a suggestion is wanted only when the distance is small, so the
* cost grows with the limit and the shorter text, not with their product.
*   ASCII case can be folded, and underscores left out of both texts, as a
* command-line parser that ignores them compares names.
*   One distance for the framework, where the argument parser, the options'
* environment, dawk's settings and bitwisedom each measured their own.
*
* HOW TO USE
* ----------
*   Measure a name against each candidate, and keep the nearest within the
* limit:
*         const size_t distance =
*             d_text_distance(given, given_length, name, name_length,
*                             D_TEXT_DISTANCE_FOLD_CASE, 2u);
*         if (distance <= 2u) { ... a candidate ... }
*
* OPTIONS
* -------
*   The flags: D_TEXT_DISTANCE_FOLD_CASE, D_TEXT_DISTANCE_IGNORE_UNDERSCORE and
* D_TEXT_DISTANCE_NO_SWAP; 0 compares bytes as they are, a swap counting one.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/text_distance.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FLAGS
    -----
2.  THE DISTANCE
    ------------
*/

#ifndef DJINTERP_C_TEXT_DISTANCE_H
#define DJINTERP_C_TEXT_DISTANCE_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../djinterp.h"  // framework root


//==============================================================================
// 1.  FLAGS
//==============================================================================

// D_TEXT_DISTANCE_FOLD_CASE
//   flag: ASCII letters are compared without their case.
#define D_TEXT_DISTANCE_FOLD_CASE          0x1u

// D_TEXT_DISTANCE_IGNORE_UNDERSCORE
//   flag: underscores are left out of both texts before they are compared.
#define D_TEXT_DISTANCE_IGNORE_UNDERSCORE  0x2u

// D_TEXT_DISTANCE_NO_SWAP
//   flag: a swap of two neighbours counts two, a deletion and an insertion,
// as Levenshtein's distance counts it.
#define D_TEXT_DISTANCE_NO_SWAP            0x4u

// D_TEXT_DISTANCE_FAILED
//   constant: what d_text_distance gives when it could not have storage for
// a limit past the band it keeps on the stack.
#define D_TEXT_DISTANCE_FAILED             ((size_t)-1)

D_EXTERN_C_BEGIN


//==============================================================================
// 2.  THE DISTANCE
//==============================================================================

/**
 * @brief The edit distance between two texts, within a limit.
 *
 * @note It keeps three rows of the band within `_limit` of the diagonal on
 *       the stack up to a limit of 64 and the texts' lengths, and on the heap
 *       past that; so does it keep the texts without their underscores where
 *       D_TEXT_DISTANCE_IGNORE_UNDERSCORE leaves them out of texts of more
 *       than 128 bytes.
 *
 * @param[in] _a         one text; need not be terminated; may be NULL when
 *                       `_a_length` is 0.
 * @param[in] _a_length  its length.
 * @param[in] _b         the other text, likewise.
 * @param[in] _b_length  its length.
 * @param[in] _flags     the D_TEXT_DISTANCE_* flags.
 * @param[in] _limit     the greatest distance wanted; SIZE_MAX, or any limit
 *                       at least the longer length, for no limit.
 * @return the distance where it is at most `_limit`; `_limit` + 1 where it
 *         is more; D_TEXT_DISTANCE_FAILED where storage could not be had.
 */
size_t
d_text_distance(
    const char* _a,
    size_t      _a_length,
    const char* _b,
    size_t      _b_length,
    unsigned    _flags,
    size_t      _limit
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEXT_DISTANCE_H
