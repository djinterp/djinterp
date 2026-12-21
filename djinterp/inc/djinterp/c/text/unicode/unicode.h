/*******************************************************************************
* djinterp [text]                                                      unicode.h
*
* Unicode code points that emoji and other sequences are built from, as UTF-8
* string literals.
*   The 26 regional indicator letters, the two variation selectors, the zero
* width joiner and non-joiner, and the combining enclosing keycap, each written
* as escaped bytes, so that a source using them stays ASCII. emoji_flags.h pairs
* the regional indicators into flags; emoji.h joins the rest into keycaps and
* ZWJ sequences.
*
* HOW TO USE
* ----------
*   Concatenate the literals with other string literals: D_UNICODE_RI_F
* D_UNICODE_RI_R is the flag of France, and a D_UNICODE_ZWJ between two emoji
* joins them where a font has the joined form. Output that holds them must be
* read as UTF-8.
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
* path:      /inc/djinterp/c/text/unicode/unicode.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.10.08
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REGIONAL INDICATORS
    -------------------
2.  VARIATION SELECTORS
    -------------------
3.  JOINERS
    -------
4.  COMBINING MARKS
    ---------------
*/

#ifndef DJINTERP_C_TEXT_UNICODE_H
#define DJINTERP_C_TEXT_UNICODE_H 1


//==============================================================================
// 1.  REGIONAL INDICATORS
//==============================================================================

// the 26 regional indicator letters, A to Z: U+1F1E6 to U+1F1FF

// D_UNICODE_RI_A
//   constant: U+1F1E6, regional indicator symbol letter a, in UTF-8.
#define D_UNICODE_RI_A  "\xF0\x9F\x87\xA6"          // U+1F1E6

// D_UNICODE_RI_B
//   constant: U+1F1E7, regional indicator symbol letter b, in UTF-8.
#define D_UNICODE_RI_B  "\xF0\x9F\x87\xA7"          // U+1F1E7

// D_UNICODE_RI_C
//   constant: U+1F1E8, regional indicator symbol letter c, in UTF-8.
#define D_UNICODE_RI_C  "\xF0\x9F\x87\xA8"          // U+1F1E8

// D_UNICODE_RI_D
//   constant: U+1F1E9, regional indicator symbol letter d, in UTF-8.
#define D_UNICODE_RI_D  "\xF0\x9F\x87\xA9"          // U+1F1E9

// D_UNICODE_RI_E
//   constant: U+1F1EA, regional indicator symbol letter e, in UTF-8.
#define D_UNICODE_RI_E  "\xF0\x9F\x87\xAA"          // U+1F1EA

// D_UNICODE_RI_F
//   constant: U+1F1EB, regional indicator symbol letter f, in UTF-8.
#define D_UNICODE_RI_F  "\xF0\x9F\x87\xAB"          // U+1F1EB

// D_UNICODE_RI_G
//   constant: U+1F1EC, regional indicator symbol letter g, in UTF-8.
#define D_UNICODE_RI_G  "\xF0\x9F\x87\xAC"          // U+1F1EC

// D_UNICODE_RI_H
//   constant: U+1F1ED, regional indicator symbol letter h, in UTF-8.
#define D_UNICODE_RI_H  "\xF0\x9F\x87\xAD"          // U+1F1ED

// D_UNICODE_RI_I
//   constant: U+1F1EE, regional indicator symbol letter i, in UTF-8.
#define D_UNICODE_RI_I  "\xF0\x9F\x87\xAE"          // U+1F1EE

// D_UNICODE_RI_J
//   constant: U+1F1EF, regional indicator symbol letter j, in UTF-8.
#define D_UNICODE_RI_J  "\xF0\x9F\x87\xAF"          // U+1F1EF

// D_UNICODE_RI_K
//   constant: U+1F1F0, regional indicator symbol letter k, in UTF-8.
#define D_UNICODE_RI_K  "\xF0\x9F\x87\xB0"          // U+1F1F0

// D_UNICODE_RI_L
//   constant: U+1F1F1, regional indicator symbol letter l, in UTF-8.
#define D_UNICODE_RI_L  "\xF0\x9F\x87\xB1"          // U+1F1F1

// D_UNICODE_RI_M
//   constant: U+1F1F2, regional indicator symbol letter m, in UTF-8.
#define D_UNICODE_RI_M  "\xF0\x9F\x87\xB2"          // U+1F1F2

// D_UNICODE_RI_N
//   constant: U+1F1F3, regional indicator symbol letter n, in UTF-8.
#define D_UNICODE_RI_N  "\xF0\x9F\x87\xB3"          // U+1F1F3

// D_UNICODE_RI_O
//   constant: U+1F1F4, regional indicator symbol letter o, in UTF-8.
#define D_UNICODE_RI_O  "\xF0\x9F\x87\xB4"          // U+1F1F4

// D_UNICODE_RI_P
//   constant: U+1F1F5, regional indicator symbol letter p, in UTF-8.
#define D_UNICODE_RI_P  "\xF0\x9F\x87\xB5"          // U+1F1F5

// D_UNICODE_RI_Q
//   constant: U+1F1F6, regional indicator symbol letter q, in UTF-8.
#define D_UNICODE_RI_Q  "\xF0\x9F\x87\xB6"          // U+1F1F6

// D_UNICODE_RI_R
//   constant: U+1F1F7, regional indicator symbol letter r, in UTF-8.
#define D_UNICODE_RI_R  "\xF0\x9F\x87\xB7"          // U+1F1F7

// D_UNICODE_RI_S
//   constant: U+1F1F8, regional indicator symbol letter s, in UTF-8.
#define D_UNICODE_RI_S  "\xF0\x9F\x87\xB8"          // U+1F1F8

// D_UNICODE_RI_T
//   constant: U+1F1F9, regional indicator symbol letter t, in UTF-8.
#define D_UNICODE_RI_T  "\xF0\x9F\x87\xB9"          // U+1F1F9

// D_UNICODE_RI_U
//   constant: U+1F1FA, regional indicator symbol letter u, in UTF-8.
#define D_UNICODE_RI_U  "\xF0\x9F\x87\xBA"          // U+1F1FA

// D_UNICODE_RI_V
//   constant: U+1F1FB, regional indicator symbol letter v, in UTF-8.
#define D_UNICODE_RI_V  "\xF0\x9F\x87\xBB"          // U+1F1FB

// D_UNICODE_RI_W
//   constant: U+1F1FC, regional indicator symbol letter w, in UTF-8.
#define D_UNICODE_RI_W  "\xF0\x9F\x87\xBC"          // U+1F1FC

// D_UNICODE_RI_X
//   constant: U+1F1FD, regional indicator symbol letter x, in UTF-8.
#define D_UNICODE_RI_X  "\xF0\x9F\x87\xBD"          // U+1F1FD

// D_UNICODE_RI_Y
//   constant: U+1F1FE, regional indicator symbol letter y, in UTF-8.
#define D_UNICODE_RI_Y  "\xF0\x9F\x87\xBE"          // U+1F1FE

// D_UNICODE_RI_Z
//   constant: U+1F1FF, regional indicator symbol letter z, in UTF-8.
#define D_UNICODE_RI_Z  "\xF0\x9F\x87\xBF"          // U+1F1FF


//==============================================================================
// 2.  VARIATION SELECTORS
//==============================================================================

// D_UNICODE_VS15
//   constant: variation selector-15 (requests text presentation when
// applicable).
#define D_UNICODE_VS15           "\xEF\xB8\x8E"     // U+FE0E

// D_UNICODE_VS16
//   constant: variation selector-16 (requests emoji presentation when
// applicable).
#define D_UNICODE_VS16           "\xEF\xB8\x8F"     // U+FE0F


//==============================================================================
// 3.  JOINERS
//==============================================================================

// D_UNICODE_ZWJ
//   constant: zero width joiner (used to form zwj sequences).
#define D_UNICODE_ZWJ            "\xE2\x80\x8D"     // U+200D

// D_UNICODE_ZWNJ
//   constant: zero width non-joiner (prevents joining in some scripts).
#define D_UNICODE_ZWNJ           "\xE2\x80\x8C"     // U+200C


//==============================================================================
// 4.  COMBINING MARKS
//==============================================================================

// D_UNICODE_KEYCAP_SUFFIX
//   constant: combining enclosing keycap.
#define D_UNICODE_KEYCAP_SUFFIX  "\xE2\x83\xA3"     // U+20E3


#endif  // DJINTERP_C_TEXT_UNICODE_H
