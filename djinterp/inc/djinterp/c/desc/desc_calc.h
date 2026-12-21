/*******************************************************************************
* djinterp [desc]                                                    desc_calc.h
*
*   Sums in sentences (desc's parser plan, step 6; L20 A). Where a sentence
* has a number, it may say a sum instead - "push 2 plus 3", "push the sum of
* 3, 4 and 5" - and its meaning holds the sum as it was said, (calc TREE),
* in the operator names of parse's expression core: (calc (+ 2 3)),
* (calc (+ 3 4 5)), and "2 plus 3 times 4" is (calc (+ 2 (* 3 4))). A sum
* stands wherever a number does, a count among them: "pop 2 plus 1 numbers"
* is (np number (num (calc (+ 2 1)))), its noun agreeing with its value.
*
*   A TREE is a number, or a list headed by one of its operators: + - * /
* (each two operands, or + and * more), % (the remainder, its sign the
* divisor's), ^ (a power) and neg (one operand). Its numbers are desc's
* exact numbers (desc_term.h).
*
*   A receiver that takes a number works a sum's value out with
* d_desc_calc_value, exactly, as desc's numbers are: digits times a power of
* ten, never a double. A value with no such exact form - a third, the
* square root of 2 - is not made up.
*
* HOW TO USE
* ----------
*   d_desc_calc_is tells a sum from anything else; d_desc_calc_value works
* out a sum's value, or a number's, and says why there is none.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc_calc.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.07
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT A VALUE IS
    ---------------
    1.  What working out gives
2.  OPERATIONS
    ----------
    1.  Knowing a sum
    2.  Working it out
*/

#ifndef DJINTERP_C_DESC_CALC_H
#define DJINTERP_C_DESC_CALC_H 1

// djinterp
#include "../djinterp.h"     // framework root
#include "./desc_term.h"     // terms, exact numbers


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  WHAT A VALUE IS
//==============================================================================

// 1.1    What working out gives
//------------------------------------------------------------------------------
//   what working a value out gave.

// D_DESC_CALC_EXACT
//   constant: the value, exactly.
#define D_DESC_CALC_EXACT       0

// D_DESC_CALC_NOT_EXACT
//   constant: none in 18 digits: 1 divided by 3, 2 to the power of 0.5.
#define D_DESC_CALC_NOT_EXACT   1

// D_DESC_CALC_UNDEFINED
//   constant: none at all: a division by 0.
#define D_DESC_CALC_UNDEFINED   2

// D_DESC_CALC_TOO_BIG
//   constant: past what an exact number holds.
#define D_DESC_CALC_TOO_BIG     3

// D_DESC_CALC_NOT_A_SUM
//   constant: neither a sum nor a number.
#define D_DESC_CALC_NOT_A_SUM   4


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

struct dj_desc;

// 2.1    Knowing a sum
//------------------------------------------------------------------------------
/**
 * @brief Whether a term is a sum, (calc TREE).
 *
 * @param[in] _session  the session whose symbols the term names.
 * @param[in] _term     the term.
 * @return 1 when it is a sum, 0 otherwise.
 */
int
d_desc_calc_is(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term
);

// 2.2    Working it out
//------------------------------------------------------------------------------
/**
 * @brief Works out a sum's value, or gives a number's, exactly.
 *
 * @note A number's value is its own, its digits as they were written (2.50); a
 *       sum's is written in as few digits as say it (1.5 plus 1.5 is 3, not
 *       3.0).
 *
 * @param[in]  _session  the session whose symbols the term names.
 * @param[in]  _term     the sum, or the number.
 * @param[out] _out      the value; written only when the result is
 *                       D_DESC_CALC_EXACT.
 * @return D_DESC_CALC_EXACT with the value, D_DESC_CALC_NOT_EXACT when none is
 *         exact in 18 digits, D_DESC_CALC_UNDEFINED for a division by 0,
 *         D_DESC_CALC_TOO_BIG past what an exact number holds, or
 *         D_DESC_CALC_NOT_A_SUM for a term that is neither.
 */
int
d_desc_calc_value(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    struct dj_desc_number*     _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_CALC_H
