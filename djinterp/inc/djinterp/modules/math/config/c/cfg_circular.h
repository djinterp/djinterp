/*******************************************************************************
* djinterp [c][math]                                              cfg_circular.h
*
*   Build-time configuration of the double family's reduction by pi/2, its
* wrapping of an angle into one turn and its sine, cosine and tangent
* (c/math/circular.h): which path reduces x, how far each reaches, and
* whether the sine, cosine and tangent try their first phase (S563, S587).
* Every path keeps its bound, so a knob chooses how a value is found, never
* which: the wraps, sin, cos and tan are the correctly rounded values at
* every setting, the same bits, and d_math_reduce_half_pi_dbl's pair is
* within 2^-102 of r whichever path gave it. d_math_reduce_half_pi_with_dbl
* takes a path and a precision call by call at run time, by the values
* below, whatever the knobs say (S564).
*   D_CFG_MATH_REDUCE_PATH is enumerated: it names one of its values, and is
* refused otherwise. The two limits are counts, each refused outside its
* range; D_CFG_MATH_SINCOS_FIRST_PHASE is 0 or 1. Each is #ifndef-guarded,
* so a definition made before circular.h is first included - with -D, in
* cfg_custom.h, or in the including file - wins over the default here.
*
*   targets:  c/math/circular.h -> D_CFG_MATH_REDUCE_PATH,
*             D_CFG_MATH_REDUCE_PAIR_LIMIT, D_CFG_MATH_REDUCE_NEAR_LIMIT,
*             D_CFG_MATH_SINCOS_FIRST_PHASE
*   requires: cfg_common.h (user overrides, the testing preset,
*             D_CFG_IS_INT_LITERAL, D_CFG_IS_BOOL)
*
* HOW TO USE
* ----------
*   Not included by a caller: circular.h includes it. Set a knob before the
* first include of circular.h, with -D, in cfg_custom.h or in the including
* file: -DD_CFG_MATH_REDUCE_PATH=D_CFG_MATH_REDUCE_PATH_FIXED reduces every x
* by the fixed path, in integers alone; -DD_CFG_MATH_SINCOS_FIRST_PHASE=0
* gives sin, cos and tan by their last phase alone.
*
* OPTIONS
* -------
*   The path's values, D_CFG_MATH_REDUCE_PATH_AUTOMATIC, _PAYNE_HANEK and
* _FIXED, and the precisions, D_CFG_MATH_REDUCE_PRECISION_PAIR, _TRIPLE and
* _FIXED, are what d_math_reduce_half_pi_with_dbl's options take at run time,
* whatever the knobs say; the precisions are taken at run time alone.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_REDUCE_PATH: D_CFG_MATH_REDUCE_PATH_AUTOMATIC, the default,
* Cody and Waite's way below D_CFG_MATH_REDUCE_PAIR_LIMIT and Payne and
* Hanek's in doubles past it, the sine, cosine and tangent reducing in three
* parts below D_CFG_MATH_REDUCE_NEAR_LIMIT first;
* D_CFG_MATH_REDUCE_PATH_PAYNE_HANEK, Payne and Hanek's in doubles at every
* x; or D_CFG_MATH_REDUCE_PATH_FIXED, the fixed path at every x.
* D_CFG_MATH_REDUCE_PAIR_LIMIT: from 0 to 2^31, 2^31 by default;
* D_CFG_MATH_REDUCE_NEAR_LIMIT: from 0 to 2^20, 2^20 by default; 0 turns
* that way off. D_CFG_MATH_SINCOS_FIRST_PHASE: 1, the default, or 0, the
* last phase alone, as where double is evaluated wider than double. There, a
* 32-bit x87, the wraps, sin, cos and tan take their fixed path whatever the
* knobs say.
*
*
* path:      /inc/djinterp/modules/math/config/c/cfg_circular.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.05
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VALUES
    ------
    1.  The paths
         1.  D_CFG_MATH_REDUCE_PATH_AUTOMATIC
         2.  D_CFG_MATH_REDUCE_PATH_PAYNE_HANEK
         3.  D_CFG_MATH_REDUCE_PATH_FIXED
    2.  The precisions
         1.  D_CFG_MATH_REDUCE_PRECISION_PAIR
         2.  D_CFG_MATH_REDUCE_PRECISION_TRIPLE
         3.  D_CFG_MATH_REDUCE_PRECISION_FIXED
2.  KNOBS
    -----
    1.  D_CFG_MATH_REDUCE_PATH
    2.  D_CFG_MATH_REDUCE_PAIR_LIMIT
    3.  D_CFG_MATH_REDUCE_NEAR_LIMIT
    4.  D_CFG_MATH_SINCOS_FIRST_PHASE
*/

#ifndef DJINTERP_CONFIG_C_MATH_CFG_CIRCULAR_H
#define DJINTERP_CONFIG_C_MATH_CFG_CIRCULAR_H 1

// djinterp
#include "../../../../config/cfg_common.h" // D_CFG_* helpers, user overrides


//==============================================================================
// 1.  VALUES
//==============================================================================

// None is 0, which a misspelled or empty value reads as.


// 1.1    The paths
//------------------------------------------------------------------------------
// Cody and Waite's way reaches only to 2^31, so no value forces it alone:
// the automatic path takes it below its limit, and
// d_math_reduce_half_pi_cody_waite_dbl gives it by name.

// 1.1.1
// D_CFG_MATH_REDUCE_PATH_AUTOMATIC
//   constant: Cody and Waite's way in pairs of doubles below
// D_CFG_MATH_REDUCE_PAIR_LIMIT, within 2^-103 of r, and Payne and Hanek's
// in doubles past it, within 2^-102; the sine and cosine first by three
// parts of pi/2 below D_CFG_MATH_REDUCE_NEAR_LIMIT, where the remainder is
// not below 2^-10.
#define D_CFG_MATH_REDUCE_PATH_AUTOMATIC    1

// 1.1.2
// D_CFG_MATH_REDUCE_PATH_PAYNE_HANEK
//   constant: Payne and Hanek's way in doubles at every x, within 2^-102.
#define D_CFG_MATH_REDUCE_PATH_PAYNE_HANEK  2

// 1.1.3
// D_CFG_MATH_REDUCE_PATH_FIXED
//   constant: the fixed path at every x, integer arithmetic within 3.08
// units of 2^-224, its value as a pair within 2^-105.
#define D_CFG_MATH_REDUCE_PATH_FIXED        3


// 1.2    The precisions
//------------------------------------------------------------------------------
// Taken at run time alone, by d_math_reduce_half_pi_with_dbl's options:
// d_math_reduce_half_pi_dbl gives a pair.

// 1.2.1
// D_CFG_MATH_REDUCE_PRECISION_PAIR
//   constant: r as a pair of doubles, by the path the options name.
#define D_CFG_MATH_REDUCE_PRECISION_PAIR    1

// 1.2.2
// D_CFG_MATH_REDUCE_PRECISION_TRIPLE
//   constant: r as three doubles, within 2^-158, by the fixed path.
#define D_CFG_MATH_REDUCE_PRECISION_TRIPLE  2

// 1.2.3
// D_CFG_MATH_REDUCE_PRECISION_FIXED
//   constant: r in fixed point, units of 2^-224, within 3.08 units, and as
// three doubles, by the fixed path.
#define D_CFG_MATH_REDUCE_PRECISION_FIXED   3


//==============================================================================
// 2.  KNOBS
//==============================================================================

// 2.1
// D_CFG_MATH_REDUCE_PATH
//   knob: the path that reduces x for d_math_reduce_half_pi_dbl, the wraps
// and the sine and cosine; D_CFG_MATH_REDUCE_PATH_AUTOMATIC by default.
#ifndef D_CFG_MATH_REDUCE_PATH
    #define D_CFG_MATH_REDUCE_PATH D_CFG_MATH_REDUCE_PATH_AUTOMATIC
#endif  // D_CFG_MATH_REDUCE_PATH

#if ( (!D_CFG_IS_INT_LITERAL(D_CFG_MATH_REDUCE_PATH)) ||                      \
      ( (D_CFG_MATH_REDUCE_PATH != D_CFG_MATH_REDUCE_PATH_AUTOMATIC) &&       \
        (D_CFG_MATH_REDUCE_PATH != D_CFG_MATH_REDUCE_PATH_PAYNE_HANEK) &&     \
        (D_CFG_MATH_REDUCE_PATH != D_CFG_MATH_REDUCE_PATH_FIXED) ) )
    #error "cfg_circular.h: D_CFG_MATH_REDUCE_PATH must name one of its values"
#endif

// 2.2
// D_CFG_MATH_REDUCE_PAIR_LIMIT
//   knob: the automatic path takes Cody and Waite's way for |x| below it,
// from 0 to 2^31, past which that way's quotient and bound do not reach;
// 2^31 by default. 0 sends every x to Payne and Hanek's way.
#ifndef D_CFG_MATH_REDUCE_PAIR_LIMIT
    #define D_CFG_MATH_REDUCE_PAIR_LIMIT 2147483648ul
#endif  // D_CFG_MATH_REDUCE_PAIR_LIMIT

#if ( ( ((D_CFG_MATH_REDUCE_PAIR_LIMIT) + 0) < 0 ) ||                         \
      ( ((D_CFG_MATH_REDUCE_PAIR_LIMIT) + 0ul) > 2147483648ul ) )
    #error "cfg_circular.h: D_CFG_MATH_REDUCE_PAIR_LIMIT must be 0 to 2^31"
#endif

// 2.3
// D_CFG_MATH_REDUCE_NEAR_LIMIT
//   knob: the automatic path's sine and cosine reduce |x| below it by three
// parts of pi/2 first, from 0 to 2^20, past which the parts' products are
// not exact; 2^20 by default. 0 turns that way off.
#ifndef D_CFG_MATH_REDUCE_NEAR_LIMIT
    #define D_CFG_MATH_REDUCE_NEAR_LIMIT 1048576ul
#endif  // D_CFG_MATH_REDUCE_NEAR_LIMIT

#if ( ( ((D_CFG_MATH_REDUCE_NEAR_LIMIT) + 0) < 0 ) ||                         \
      ( ((D_CFG_MATH_REDUCE_NEAR_LIMIT) + 0ul) > 1048576ul ) )
    #error "cfg_circular.h: D_CFG_MATH_REDUCE_NEAR_LIMIT must be 0 to 2^20"
#endif

// 2.4
// D_CFG_MATH_SINCOS_FIRST_PHASE
//   knob: 1, the default, the sine, cosine and tangent try their first
// phase, in pairs of doubles, before the last; 0, the last phase alone, in
// fixed point, every argument at its cost.
#ifndef D_CFG_MATH_SINCOS_FIRST_PHASE
    #define D_CFG_MATH_SINCOS_FIRST_PHASE 1
#endif  // D_CFG_MATH_SINCOS_FIRST_PHASE

#if !D_CFG_IS_BOOL(D_CFG_MATH_SINCOS_FIRST_PHASE)
    #error "cfg_circular.h: D_CFG_MATH_SINCOS_FIRST_PHASE must be 0 or 1"
#endif


#endif  // DJINTERP_CONFIG_C_MATH_CFG_CIRCULAR_H
