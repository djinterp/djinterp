/*******************************************************************************
* djinterp [test]                                             cfg_test_pattern.h
*
* Build-time defaults for DTest's patterns (test_pattern.h): the prefix a
* directive starts with, how a space in a pattern matches, whether a pattern
* matches a whole line, and how many variables one check's patterns define.
*   Every knob here is a default. A check's own options
* (dj_test_pattern_options, which d_test_pattern_options_init fills from these)
* always win; these choose only what a check made without options gets.
*
*   targets:  modules/test/c/test_pattern.h -> D_INTERNAL_TEST_PATTERN_*
*   requires: cfg_common.h
*
* HOW TO USE
* ----------
*   Nothing to call: test_pattern.h includes this file. Define a knob before
* that, or pass it with -D, to change its default.
*
*     cc -DD_CFG_TEST_PATTERN_PREFIX='"EXPECT"' ...
*
* OPTIONS
* -------
*   Each knob is only a default; a check's options always win.
*
* CONFIGURATION
* -------------
*   The D_CFG_TEST_PATTERN_* knobs, each described where it is defined: the
* prefix, strict spaces, whole lines and the variables' room.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/config/c/cfg_test_pattern.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  USER KNOBS
    ----------
    1.  Directives
    2.  Matching
2.  VALIDATION
    ----------
3.  RESOLVED
    --------
*/

#ifndef DJINTERP_CONFIG_C_TEST_CFG_TEST_PATTERN_H
#define DJINTERP_CONFIG_C_TEST_CFG_TEST_PATTERN_H 1

// djinterp
#include "../../../../config/cfg_common.h"  // root first


//==============================================================================
// 1.  USER KNOBS
//==============================================================================

// 1.1    Directives
//------------------------------------------------------------------------------
// D_CFG_TEST_PATTERN_PREFIX
//   knob: the word a directive starts with, a string: a line of the patterns
// holding PREFIX: or PREFIX-NEXT: and the rest is a directive. Default:
// "CHECK", as LLVM's FileCheck has it.
#ifndef D_CFG_TEST_PATTERN_PREFIX
    #define D_CFG_TEST_PATTERN_PREFIX "CHECK"
#endif  // D_CFG_TEST_PATTERN_PREFIX

// D_CFG_TEST_PATTERN_VARIABLES
//   knob: how many variables ([[NAME:regex]]) one check's patterns may define,
// 1 to 1024; a definition past them is an error in the patterns. Default: 64.
#ifndef D_CFG_TEST_PATTERN_VARIABLES
    #define D_CFG_TEST_PATTERN_VARIABLES 64
#endif  // D_CFG_TEST_PATTERN_VARIABLES

// 1.2    Matching
//------------------------------------------------------------------------------
// D_CFG_TEST_PATTERN_STRICT
//   knob: how a run of spaces and tabs in a pattern matches: 0, any run of one
// or more spaces and tabs in the text; 1, itself alone. Default: 0, as
// FileCheck has it without --strict-whitespace.
#ifndef D_CFG_TEST_PATTERN_STRICT
    #define D_CFG_TEST_PATTERN_STRICT 0
#endif  // D_CFG_TEST_PATTERN_STRICT

// D_CFG_TEST_PATTERN_WHOLE_LINES
//   knob: whether a pattern matches a whole line (1), spaces around it allowed
// unless they are strict, or any part of one (0). Default: 0, as FileCheck
// has it without --match-full-lines.
#ifndef D_CFG_TEST_PATTERN_WHOLE_LINES
    #define D_CFG_TEST_PATTERN_WHOLE_LINES 0
#endif  // D_CFG_TEST_PATTERN_WHOLE_LINES


//==============================================================================
// 2.  VALIDATION
//==============================================================================

#if ( (D_CFG_NORM(D_CFG_TEST_PATTERN_STRICT) != 0) &&                          \
      (D_CFG_NORM(D_CFG_TEST_PATTERN_STRICT) != 1) )
    #error "D_CFG_TEST_PATTERN_STRICT must be 0 or 1"
#endif

#if ( (D_CFG_NORM(D_CFG_TEST_PATTERN_WHOLE_LINES) != 0) &&                     \
      (D_CFG_NORM(D_CFG_TEST_PATTERN_WHOLE_LINES) != 1) )
    #error "D_CFG_TEST_PATTERN_WHOLE_LINES must be 0 or 1"
#endif

#if ( (D_CFG_TEST_PATTERN_VARIABLES < 1) ||                                    \
      (D_CFG_TEST_PATTERN_VARIABLES > 1024) )
    #error "D_CFG_TEST_PATTERN_VARIABLES must be 1 to 1024"
#endif


//==============================================================================
// 3.  RESOLVED
//==============================================================================

// D_INTERNAL_TEST_PATTERN_STRICT
//   constant: D_CFG_TEST_PATTERN_STRICT, 0 or 1.
#define D_INTERNAL_TEST_PATTERN_STRICT                                         \
    D_CFG_NORM(D_CFG_TEST_PATTERN_STRICT)

// D_INTERNAL_TEST_PATTERN_WHOLE_LINES
//   constant: D_CFG_TEST_PATTERN_WHOLE_LINES, 0 or 1.
#define D_INTERNAL_TEST_PATTERN_WHOLE_LINES                                    \
    D_CFG_NORM(D_CFG_TEST_PATTERN_WHOLE_LINES)


#endif  // DJINTERP_CONFIG_C_TEST_CFG_TEST_PATTERN_H
