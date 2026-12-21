/*******************************************************************************
* djinterp [text]                                         cfg_number_to_string.h
*
* Configuration for numbers in words (c/text/numeric/number_to_string_*.h):
* each module's default flags, and how a Latin abbreviated ordinal is written
* past 3999, where the standard numerals end.
*   The knobs are the last of three layers, the nearest winning. A call
* chooses with its flags (and, in Latin, with a record of forms); a call that
* passes a module's D_NTS_*_FLAGS_PROGRAM, or leaves a Latin field 0, takes the
* program's choice; the program's choice is what nts_*_set_program_* last set,
* or what the djins of number_to_string_djin.h last applied from a settings
* file, the environment or the command line; and before either, it is these
* knobs. Each knob's default is what the module wrote before it had one. The
* header needs cfg_common.h, for its helpers and D_CFG_TESTING.
*
* HOW TO USE
* ----------
*   Define a knob before the first number words header is included, or on the
* compiler's command line: -DD_CFG_NTS_EN_FLAGS=3, say, for hyphens and commas
* without "and". Each is checked here, and a value out of range stops the
* build with its #error.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The run-time choices are
* each module's program flags (number_to_string_*.h) and the djins
* (number_to_string_djin.h), which start from these knobs.
*
* CONFIGURATION
* -------------
*   D_CFG_NTS_EN_FLAGS, D_CFG_NTS_ES_FLAGS, D_CFG_NTS_FR_FLAGS,
* D_CFG_NTS_IT_FLAGS, D_CFG_NTS_PT_FLAGS and D_CFG_NTS_LA_FLAGS, each module's
* flags; D_CFG_NTS_LA_LARGE, D_CFG_NTS_LA_LARGE_FALLBACK and
* D_CFG_NTS_LA_M_LIMIT, Latin's forms past 3999.
*
*
* path:      /inc/djinterp/config/c/text/numeric/cfg_number_to_string.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  Each module's default flags
         1.  D_CFG_NTS_EN_FLAGS
         2.  D_CFG_NTS_ES_FLAGS
         3.  D_CFG_NTS_FR_FLAGS
         4.  D_CFG_NTS_IT_FLAGS
         5.  D_CFG_NTS_PT_FLAGS
         6.  D_CFG_NTS_LA_FLAGS
    2.  Latin past 3999
         1.  D_CFG_NTS_LA_LARGE_DIGITS
         2.  D_CFG_NTS_LA_LARGE_VINCULUM
         3.  D_CFG_NTS_LA_LARGE_APOSTROPHUS
         4.  D_CFG_NTS_LA_LARGE_REPEAT
         5.  D_CFG_NTS_LA_LARGE_REFUSE
         6.  D_CFG_NTS_LA_LARGE
         7.  D_CFG_NTS_LA_LARGE_FALLBACK
         8.  D_CFG_NTS_LA_M_LIMIT
2.  VALIDATION
    ----------
    1.  Literals and ranges
*/

#ifndef DJINTERP_CONFIG_C_TEXT_NUMERIC_CFG_NUMBER_TO_STRING_H
#define DJINTERP_CONFIG_C_TEXT_NUMERIC_CFG_NUMBER_TO_STRING_H 1

// djinterp
#include "../../../cfg_common.h"  // the root, first: overrides, D_CFG_NORM,
                                  // D_CFG_IS_INT_LITERAL


//==============================================================================
// 1.  KNOBS
//==============================================================================

// 1.1    Each module's default flags
//------------------------------------------------------------------------------
//   each is the module's NTS_*_FLAGS_DEFAULT, and the program's flags before a
// program sets them: the module's flag bits, as a decimal literal.

// 1.1.1
// D_CFG_NTS_EN_FLAGS
//   knob: English: 1 hyphens, 2 commas, 4 "and"; 7, all three, by default.
#ifndef D_CFG_NTS_EN_FLAGS
    #define D_CFG_NTS_EN_FLAGS 7
#endif  // D_CFG_NTS_EN_FLAGS

// 1.1.2
// D_CFG_NTS_ES_FLAGS
//   knob: Spanish: 1 grouping dots; 0 by default.
#ifndef D_CFG_NTS_ES_FLAGS
    #define D_CFG_NTS_ES_FLAGS 0
#endif  // D_CFG_NTS_ES_FLAGS

// 1.1.3
// D_CFG_NTS_FR_FLAGS
//   knob: French: 1 hyphens, 2 commas; 1, hyphens, by default.
#ifndef D_CFG_NTS_FR_FLAGS
    #define D_CFG_NTS_FR_FLAGS 1
#endif  // D_CFG_NTS_FR_FLAGS

// 1.1.4
// D_CFG_NTS_IT_FLAGS
//   knob: Italian: 1 grouping dots; 0 by default.
#ifndef D_CFG_NTS_IT_FLAGS
    #define D_CFG_NTS_IT_FLAGS 0
#endif  // D_CFG_NTS_IT_FLAGS

// 1.1.5
// D_CFG_NTS_PT_FLAGS
//   knob: Portuguese: 1 grouping dots; 0 by default.
#ifndef D_CFG_NTS_PT_FLAGS
    #define D_CFG_NTS_PT_FLAGS 0
#endif  // D_CFG_NTS_PT_FLAGS

// 1.1.6
// D_CFG_NTS_LA_FLAGS
//   knob: Latin: 1 commas, 2 et; 0 by default.
#ifndef D_CFG_NTS_LA_FLAGS
    #define D_CFG_NTS_LA_FLAGS 0
#endif  // D_CFG_NTS_LA_FLAGS

// 1.2    Latin past 3999
//------------------------------------------------------------------------------
//   an abbreviated Latin ordinal is a Roman numeral and a period, and the
// standard numerals end at MMMCMXCIX. Past it, one of five forms: each of the
// three numeral forms reaches only so far, and past its reach the fallback is
// written instead.

// 1.2.1
// D_CFG_NTS_LA_LARGE_DIGITS
//   constant: form selector: the digits and a period, "4000.", as for 0.
#define D_CFG_NTS_LA_LARGE_DIGITS       1

// 1.2.2
// D_CFG_NTS_LA_LARGE_VINCULUM
//   constant: form selector: the thousands as a numeral with a bar over each
// letter (U+0305 after it), then the rest: "I̅V̅." for 4000; to
// 3,999,999.
#define D_CFG_NTS_LA_LARGE_VINCULUM     2

// 1.2.3
// D_CFG_NTS_LA_LARGE_APOSTROPHUS
//   constant: form selector: the thousands in the apostrophus's signs, U+2180
// (1,000), U+2181 (5,000), U+2182 (10,000), U+2187 (50,000) and U+2188
// (100,000), then the rest; to 399,999.
#define D_CFG_NTS_LA_LARGE_APOSTROPHUS  3

// 1.2.4
// D_CFG_NTS_LA_LARGE_REPEAT
//   constant: form selector: one M for every thousand, as clock faces write
// IIII, then the rest: "MMMM." for 4000; to D_CFG_NTS_LA_M_LIMIT Ms.
#define D_CFG_NTS_LA_LARGE_REPEAT       4

// 1.2.5
// D_CFG_NTS_LA_LARGE_REFUSE
//   constant: form selector: nothing written, and 0 returned.
#define D_CFG_NTS_LA_LARGE_REFUSE       5

// 1.2.6
// D_CFG_NTS_LA_LARGE
//   knob: the form past 3999; one of the selectors above. Digits by default.
#ifndef D_CFG_NTS_LA_LARGE
    #define D_CFG_NTS_LA_LARGE D_CFG_NTS_LA_LARGE_DIGITS
#endif  // D_CFG_NTS_LA_LARGE

// 1.2.7
// D_CFG_NTS_LA_LARGE_FALLBACK
//   knob: the form past a numeral form's reach: DIGITS (the default) or
// REFUSE.
#ifndef D_CFG_NTS_LA_LARGE_FALLBACK
    #define D_CFG_NTS_LA_LARGE_FALLBACK D_CFG_NTS_LA_LARGE_DIGITS
#endif  // D_CFG_NTS_LA_LARGE_FALLBACK

// 1.2.8
// D_CFG_NTS_LA_M_LIMIT
//   knob: the most Ms the repeating form writes, 4 to 700: 4, the clock
// face's MMMM, by default, so it reaches 4,999. 700 Ms still fit in
// D_NTS_LA_I64_BUFFER_SIZE.
#ifndef D_CFG_NTS_LA_M_LIMIT
    #define D_CFG_NTS_LA_M_LIMIT 4
#endif  // D_CFG_NTS_LA_M_LIMIT


//==============================================================================
// 2.  VALIDATION
//==============================================================================

// 2.1    Literals and ranges
//------------------------------------------------------------------------------
#if ( !D_CFG_IS_INT_LITERAL(D_CFG_NTS_EN_FLAGS)  ||                            \
      !D_CFG_IS_INT_LITERAL(D_CFG_NTS_ES_FLAGS)  ||                            \
      !D_CFG_IS_INT_LITERAL(D_CFG_NTS_FR_FLAGS)  ||                            \
      !D_CFG_IS_INT_LITERAL(D_CFG_NTS_IT_FLAGS)  ||                            \
      !D_CFG_IS_INT_LITERAL(D_CFG_NTS_PT_FLAGS)  ||                            \
      !D_CFG_IS_INT_LITERAL(D_CFG_NTS_LA_FLAGS) )
    #error "each D_CFG_NTS_*_FLAGS must be a decimal literal of its flags"
#endif

#if ( (D_CFG_NORM(D_CFG_NTS_EN_FLAGS) < 0) ||                                  \
      (D_CFG_NORM(D_CFG_NTS_EN_FLAGS) > 7) )
    #error "D_CFG_NTS_EN_FLAGS must be 0 to 7: hyphens 1, commas 2, and 4"
#endif

#if ( (D_CFG_NORM(D_CFG_NTS_ES_FLAGS) < 0)  ||                                 \
      (D_CFG_NORM(D_CFG_NTS_ES_FLAGS) > 1)  ||                                 \
      (D_CFG_NORM(D_CFG_NTS_IT_FLAGS) < 0)  ||                                 \
      (D_CFG_NORM(D_CFG_NTS_IT_FLAGS) > 1)  ||                                 \
      (D_CFG_NORM(D_CFG_NTS_PT_FLAGS) < 0)  ||                                 \
      (D_CFG_NORM(D_CFG_NTS_PT_FLAGS) > 1) )
    #error "D_CFG_NTS_ES_FLAGS, _IT_ and _PT_ must be 0 or 1: grouping dots"
#endif

#if ( (D_CFG_NORM(D_CFG_NTS_FR_FLAGS) < 0)  ||                                 \
      (D_CFG_NORM(D_CFG_NTS_FR_FLAGS) > 3)  ||                                 \
      (D_CFG_NORM(D_CFG_NTS_LA_FLAGS) < 0)  ||                                 \
      (D_CFG_NORM(D_CFG_NTS_LA_FLAGS) > 3) )
    #error "D_CFG_NTS_FR_FLAGS and _LA_ must be 0 to 3: two flags each"
#endif

#if ( (D_CFG_NORM(D_CFG_NTS_LA_LARGE) < D_CFG_NTS_LA_LARGE_DIGITS) ||          \
      (D_CFG_NORM(D_CFG_NTS_LA_LARGE) > D_CFG_NTS_LA_LARGE_REFUSE) )
    #error "D_CFG_NTS_LA_LARGE must be a form selector"
#endif

#if ( (D_CFG_NORM(D_CFG_NTS_LA_LARGE_FALLBACK) !=                              \
       D_CFG_NTS_LA_LARGE_DIGITS) &&                                           \
      (D_CFG_NORM(D_CFG_NTS_LA_LARGE_FALLBACK) !=                              \
       D_CFG_NTS_LA_LARGE_REFUSE) )
    #error "D_CFG_NTS_LA_LARGE_FALLBACK must be DIGITS or REFUSE"
#endif

#if ( !D_CFG_IS_INT_LITERAL(D_CFG_NTS_LA_M_LIMIT)  ||                          \
      (D_CFG_NORM(D_CFG_NTS_LA_M_LIMIT) < 4)       ||                          \
      (D_CFG_NORM(D_CFG_NTS_LA_M_LIMIT) > 700) )
    #error "D_CFG_NTS_LA_M_LIMIT must be 4 to 700"
#endif

#endif  // DJINTERP_CONFIG_C_TEXT_NUMERIC_CFG_NUMBER_TO_STRING_H
