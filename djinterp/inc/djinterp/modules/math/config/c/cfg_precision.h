/*******************************************************************************
* djinterp [math]                                                cfg_precision.h
*
*   Build-time configuration of how the C core's functions end: when a value
* that a pair of long doubles holds is worked out again in 256 bits
* (precision/big_functions.h). Each real, complex and quaternion function is
* computed as such pairs, good to some 2^-(P + 26) of themselves, P long
* double's precision, and rounded once to its family; a complex product and
* quotient and the quaternion's algebra in pairs of the family's own. Where a
* pair lies as near the middle between two values of the family, it cannot tell
* which of them is the nearer, and by default the function is worked out again,
* a sum of products by its exact terms: so the value is the exact one correctly
* rounded, the same bits on every platform (S816 to S818).
*   The knob is enumerated: it names one of the values below, and is refused
* otherwise. It is #ifndef-guarded, so a definition made before the first of
* the core's headers is included - with -D, in cfg_custom.h, or in the
* including file - wins over the default here.
*
*   targets:  c/math/precision/big_functions.h, and through it every header of
*             the core with an elementary function -> D_CFG_MATH_LAST_PHASE
*   requires: cfg_common.h (user overrides, the testing preset,
*             D_CFG_IS_INT_LITERAL)
*
* HOW TO USE
* ----------
*   Not included by a caller: big_functions.h includes it. Set the knob before
* the first of the core's headers, with -D, in cfg_custom.h or in the including
* file: -DD_CFG_MATH_LAST_PHASE=D_CFG_MATH_LAST_PHASE_NEVER leaves each value
* as its pair rounds.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A constant expression
* could not ask, and a value that depended on it would no longer be one.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_LAST_PHASE: D_CFG_MATH_LAST_PHASE_NEEDED, the default, where a
* pair cannot tell, one call in some 2^16 where the family is as wide as long
* double and fewer where it is narrower; D_CFG_MATH_LAST_PHASE_NEVER, which
* leaves a value wrong in its last bit once in some 2^26 calls, a quotient
* beside a middle more often, and a part whose terms cancel past what its pairs
* carry with the digits those have left, and the 256 bits' code out of the
* program; or D_CFG_MATH_LAST_PHASE_ALWAYS, every call in 256 bits, 150 to
* 1,000 times as slow, which the tests hold the other two to.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/math/config/c/cfg_precision.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VALUES
    ------
    1.  D_CFG_MATH_LAST_PHASE_NEVER
    2.  D_CFG_MATH_LAST_PHASE_NEEDED
    3.  D_CFG_MATH_LAST_PHASE_ALWAYS
2.  KNOBS
    -----
    1.  D_CFG_MATH_LAST_PHASE
*/

#ifndef DJINTERP_CONFIG_C_MATH_CFG_PRECISION_H
#define DJINTERP_CONFIG_C_MATH_CFG_PRECISION_H 1

// djinterp
#include "../../../../config/cfg_common.h" // D_CFG_* helpers, user overrides


//==============================================================================
// 1.  VALUES
//==============================================================================

// None is 0, which a misspelled or empty value reads as.

// 1.1
// D_CFG_MATH_LAST_PHASE_NEVER
//   constant: a value is its pair, rounded, however near the middle it lies.
#define D_CFG_MATH_LAST_PHASE_NEVER  1

// 1.2
// D_CFG_MATH_LAST_PHASE_NEEDED
//   constant: a value is worked out in 256 bits where its pair cannot tell
// which of two values of its family is the nearer.
#define D_CFG_MATH_LAST_PHASE_NEEDED 2

// 1.3
// D_CFG_MATH_LAST_PHASE_ALWAYS
//   constant: every value is worked out in 256 bits, whatever its pair says.
#define D_CFG_MATH_LAST_PHASE_ALWAYS 3


//==============================================================================
// 2.  KNOBS
//==============================================================================

// 2.1
// D_CFG_MATH_LAST_PHASE
//   knob: when the core's functions are worked out in 256 bits;
// D_CFG_MATH_LAST_PHASE_NEEDED by default.
#ifndef D_CFG_MATH_LAST_PHASE
    #define D_CFG_MATH_LAST_PHASE D_CFG_MATH_LAST_PHASE_NEEDED
#endif  // D_CFG_MATH_LAST_PHASE

#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_LAST_PHASE)) ||                       \
      ( (D_CFG_MATH_LAST_PHASE != D_CFG_MATH_LAST_PHASE_NEVER)   &&           \
        (D_CFG_MATH_LAST_PHASE != D_CFG_MATH_LAST_PHASE_NEEDED)  &&           \
        (D_CFG_MATH_LAST_PHASE != D_CFG_MATH_LAST_PHASE_ALWAYS) ) )
    #error "cfg_precision.h: D_CFG_MATH_LAST_PHASE must name one of its values"
#endif


#endif  // DJINTERP_CONFIG_C_MATH_CFG_PRECISION_H
