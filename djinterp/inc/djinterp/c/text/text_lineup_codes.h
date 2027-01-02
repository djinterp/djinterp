/*******************************************************************************
* djinterp [text]                                            text_lineup_codes.h
*
* The values of text_lineup.h's enum, as #defines: dj_text_lineup_flag. Each
* value is defined and commented here and nowhere else: text_lineup.h's enum
* takes its values from these names. This file includes nothing and defines
* nothing but these names, each ending in _V, so a program can take every value
* without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/c/text/text_lineup_codes.h"
*
*     if ((flags & D_TEXT_LINEUP_FLAG_TOKEN_ALIGN_LEFT_V) != 0u)
*     {
*         ...
*     }
*
*   or include text_lineup.h, which includes this file.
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
* path:      /inc/djinterp/c/text/text_lineup_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_text_lineup_flag
    -------------------
    1.  D_TEXT_LINEUP_FLAG_NONE_V
    2.  D_TEXT_LINEUP_FLAG_LINE_PREFIX_ALL_LINES_V
    3.  D_TEXT_LINEUP_FLAG_LINE_SUFFIX_ALL_LINES_V
    4.  D_TEXT_LINEUP_FLAG_ALLOW_OVERSIZE_PREFIX_V
    5.  D_TEXT_LINEUP_FLAG_ALLOW_OVERSIZE_SUFFIX_V
    6.  D_TEXT_LINEUP_FLAG_ALIGN_SINGLE_ROW_V
    7.  D_TEXT_LINEUP_FLAG_LINE_SUFFIX_ON_SINGLE_LINE_V
    8.  D_TEXT_LINEUP_FLAG_LINE_SUFFIX_AFTER_SUFFIX_V
    9.  D_TEXT_LINEUP_FLAG_RIGHT_ALIGN_LINE_SUFFIX_V
    10. D_TEXT_LINEUP_FLAG_TOKEN_ALIGN_LEFT_V
    11. D_TEXT_LINEUP_FLAG_TOKEN_ALIGN_CENTER_V
    12. D_TEXT_LINEUP_FLAG_PAD_AFTER_SEPARATOR_V
    13. D_TEXT_LINEUP_FLAG_ALIGN_FIRST_ROW_TO_SLOTS_V
*/

#ifndef DJINTERP_C_TEXT_LINEUP_CODES_H
#define DJINTERP_C_TEXT_LINEUP_CODES_H 1


//==============================================================================
// 1.  dj_text_lineup_flag
//==============================================================================
// dj_text_lineup_flag's values (text_lineup.h, 2.1). Each is one bit, and they
// combine.

// 1.1
// D_TEXT_LINEUP_FLAG_NONE_V
//   value: none of the flags: a short token right-aligned in its slot, the line
// suffix on every line but the last, and a prefix or suffix wider than the line
// refused.
#define D_TEXT_LINEUP_FLAG_NONE_V                        0x0000

// 1.2
// D_TEXT_LINEUP_FLAG_LINE_PREFIX_ALL_LINES_V
//   value: the line prefix on every line but the first. Accepted and not yet
// read: a later line always takes it.
#define D_TEXT_LINEUP_FLAG_LINE_PREFIX_ALL_LINES_V       0x0001

// 1.3
// D_TEXT_LINEUP_FLAG_LINE_SUFFIX_ALL_LINES_V
//   value: the line suffix on every line. Accepted and not yet read: it changes
// nothing yet.
#define D_TEXT_LINEUP_FLAG_LINE_SUFFIX_ALL_LINES_V       0x0002

// 1.4
// D_TEXT_LINEUP_FLAG_ALLOW_OVERSIZE_PREFIX_V
//   value: a prefix wider than the line is written, not refused.
#define D_TEXT_LINEUP_FLAG_ALLOW_OVERSIZE_PREFIX_V       0x0004

// 1.5
// D_TEXT_LINEUP_FLAG_ALLOW_OVERSIZE_SUFFIX_V
//   value: a suffix wider than the line is written, not refused.
#define D_TEXT_LINEUP_FLAG_ALLOW_OVERSIZE_SUFFIX_V       0x0008

// 1.6
// D_TEXT_LINEUP_FLAG_ALIGN_SINGLE_ROW_V
//   value: a layout of one row aligned to the slots. Accepted and not yet read:
// it changes nothing yet.
#define D_TEXT_LINEUP_FLAG_ALIGN_SINGLE_ROW_V            0x0010

// 1.7
// D_TEXT_LINEUP_FLAG_LINE_SUFFIX_ON_SINGLE_LINE_V
//   value: the line suffix on a layout of one line. Accepted and not yet read:
// it changes nothing yet.
#define D_TEXT_LINEUP_FLAG_LINE_SUFFIX_ON_SINGLE_LINE_V  0x0020

// 1.8
// D_TEXT_LINEUP_FLAG_LINE_SUFFIX_AFTER_SUFFIX_V
//   value: the last line takes the line suffix after the suffix.
#define D_TEXT_LINEUP_FLAG_LINE_SUFFIX_AFTER_SUFFIX_V    0x0040

// 1.9
// D_TEXT_LINEUP_FLAG_RIGHT_ALIGN_LINE_SUFFIX_V
//   value: the line suffix padded out to the line's width: on the last line,
// and on the others where the suffix is outdented.
#define D_TEXT_LINEUP_FLAG_RIGHT_ALIGN_LINE_SUFFIX_V     0x0080

// 1.10
// D_TEXT_LINEUP_FLAG_TOKEN_ALIGN_LEFT_V
//   value: a short token left-aligned in its slot.
#define D_TEXT_LINEUP_FLAG_TOKEN_ALIGN_LEFT_V            0x0100

// 1.11
// D_TEXT_LINEUP_FLAG_TOKEN_ALIGN_CENTER_V
//   value: a short token centred in its slot.
#define D_TEXT_LINEUP_FLAG_TOKEN_ALIGN_CENTER_V          0x0200

// 1.12
// D_TEXT_LINEUP_FLAG_PAD_AFTER_SEPARATOR_V
//   value: a left-aligned or centred token's separator before its padding, not
// after it.
#define D_TEXT_LINEUP_FLAG_PAD_AFTER_SEPARATOR_V         0x0400

// 1.13
// D_TEXT_LINEUP_FLAG_ALIGN_FIRST_ROW_TO_SLOTS_V
//   value: the first row aligned to the slots. Accepted and not yet read: the
// first row always is.
#define D_TEXT_LINEUP_FLAG_ALIGN_FIRST_ROW_TO_SLOTS_V    0x0800


#endif  // DJINTERP_C_TEXT_LINEUP_CODES_H
