/*******************************************************************************
* djinterp [math]                                           expr_options_codes.h
*
* The values of expr_options.h's flags, as #defines: dj_math_expr_declare_place,
* and with it C++'s expr_declare_place (math/cpp/expr/expr_common_options.hpp),
* which takes the same. Each value is defined and commented here and nowhere
* else: both enums take their values from these names. This file includes
* nothing and defines nothing but these names, each ending in _V, so a program
* can take every value without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/math/c/expr/expr_options_codes.h"
*     if ((places & D_MATH_EXPR_DECLARE_WHERE_V) != 0u)
*         ...
*   or include expr.h, or C++'s expr.hpp, which include this file.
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
* path:      /inc/djinterp/modules/math/c/expr/expr_options_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_math_expr_declare_place
    --------------------------
    1.  D_MATH_EXPR_DECLARE_NONE_V
    2.  D_MATH_EXPR_DECLARE_AFTER_V
    3.  D_MATH_EXPR_DECLARE_WHERE_V
    4.  D_MATH_EXPR_DECLARE_BEFORE_V
    5.  D_MATH_EXPR_DECLARE_INLINE_V
    6.  D_MATH_EXPR_DECLARE_EVERY_V
*/

#ifndef DJINTERP_C_MATH_EXPR_OPTIONS_CODES_H
#define DJINTERP_C_MATH_EXPR_OPTIONS_CODES_H 1


//==============================================================================
// 1.  dj_math_expr_declare_place
//==============================================================================
// dj_math_expr_declare_place's values (expr_options.h, 1.1), a bit each, which
// a syntax's `declarations` holds together.

// 1.1
// D_MATH_EXPR_DECLARE_NONE_V
//   value: nowhere: a text is its term alone.
#define D_MATH_EXPR_DECLARE_NONE_V    0

// 1.2
// D_MATH_EXPR_DECLARE_AFTER_V
//   value: after the term and a semicolon in no bracket, x ^ 2; x: real.
#define D_MATH_EXPR_DECLARE_AFTER_V   1

// 1.3
// D_MATH_EXPR_DECLARE_WHERE_V
//   value: after the term and the syntax's word in no bracket, x ^ 2 where
// x: real.
#define D_MATH_EXPR_DECLARE_WHERE_V   2

// 1.4
// D_MATH_EXPR_DECLARE_BEFORE_V
//   value: before the term, each declaration before a semicolon in no bracket,
// x: real; x ^ 2.
#define D_MATH_EXPR_DECLARE_BEFORE_V  4

// 1.5
// D_MATH_EXPR_DECLARE_INLINE_V
//   value: at a variable's place, the declaration a bracket's whole item,
// (x: real) ^ 2 or sin(x: real).
#define D_MATH_EXPR_DECLARE_INLINE_V  8

// 1.6
// D_MATH_EXPR_DECLARE_EVERY_V
//   value: each of the four places.
#define D_MATH_EXPR_DECLARE_EVERY_V   15


#endif  // DJINTERP_C_MATH_EXPR_OPTIONS_CODES_H
