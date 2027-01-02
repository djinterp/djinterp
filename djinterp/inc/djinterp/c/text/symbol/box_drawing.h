/*******************************************************************************
* djinterp [text]                                                  box_drawing.h
*
* Box-drawing characters as string literals, with ASCII stand-ins.
*   The light and double lines, corners, tees and crosses of the Box Drawing
* block, U+2500 to U+256C, three ways: by code point in UTF-8 (D_UTF8_U2500),
* by code point as an ASCII stand-in (D_ASCII_U2500: "-", "|", "+", "=" or
* "||"), and by what they draw (D_CHAR_BOX_LIGHT_HORIZONTAL), which is the
* UTF-8 literal unless D_BOX_ASCII asks for the stand-in. The UTF-8 literals
* are escaped bytes, so the source stays ASCII, and plain strings, so they
* compile in C89 and C99 as in C++.
*   The names the comments give the characters are Unicode's. Its licence is in
* docs/unicode_license.txt, and has to go with this file.
*
* HOW TO USE
* ----------
*   Concatenate the names with other string literals to draw a frame, as
* D_CHAR_BOX_CORNER_UL D_CHAR_BOX_LIGHT_HORIZONTAL D_CHAR_BOX_CORNER_UR. Output
* that holds the UTF-8 forms must be read as UTF-8.
*
* OPTIONS
* -------
*   Both sets are always there under their own names, so a program can choose
* at run time, as (plain ? D_ASCII_U2500 : D_UTF8_U2500).
*
* CONFIGURATION
* -------------
*   D_BOX_ASCII, 0 or 1 (0): 1 makes the D_CHAR_BOX_* names the ASCII
* stand-ins.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/symbol/box_drawing.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.10.07
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONFIGURATION
    -------------
    1.  The knob
    2.  Validation
2.  CODE POINTS
    -----------
    1.  UTF-8
    2.  ASCII stand-ins
3.  NAMES
    -----
    1.  The choice
    2.  Light lines
    3.  Double lines
*/

#ifndef DJINTERP_C_TEXT_SYMBOL_BOX_DRAWING_H
#define DJINTERP_C_TEXT_SYMBOL_BOX_DRAWING_H 1


//==============================================================================
// 1.  CONFIGURATION
//==============================================================================

// 1.1    The knob
//------------------------------------------------------------------------------
// D_BOX_ASCII
//   knob: 1 makes the D_CHAR_BOX_* names the ASCII stand-ins; 0, the default,
// the UTF-8 characters. Either way both sets keep their own names.
#ifndef D_BOX_ASCII
    #define D_BOX_ASCII 0
#endif  // D_BOX_ASCII

// 1.2    Validation
//------------------------------------------------------------------------------
#if ( (D_BOX_ASCII != 0) &&                                                   \
      (D_BOX_ASCII != 1) )
    #error "D_BOX_ASCII must be 0 or 1"
#endif


//==============================================================================
// 2.  CODE POINTS
//==============================================================================

// 2.1    UTF-8
//------------------------------------------------------------------------------
// D_UTF8_U2500
//   constant: U+2500, box drawings light horizontal, in UTF-8.
#define D_UTF8_U2500   "\xE2\x94\x80"

// D_UTF8_U2502
//   constant: U+2502, box drawings light vertical, in UTF-8.
#define D_UTF8_U2502   "\xE2\x94\x82"

// D_UTF8_U250C
//   constant: U+250C, box drawings light down and right, in UTF-8.
#define D_UTF8_U250C   "\xE2\x94\x8C"

// D_UTF8_U2510
//   constant: U+2510, box drawings light down and left, in UTF-8.
#define D_UTF8_U2510   "\xE2\x94\x90"

// D_UTF8_U2514
//   constant: U+2514, box drawings light up and right, in UTF-8.
#define D_UTF8_U2514   "\xE2\x94\x94"

// D_UTF8_U2518
//   constant: U+2518, box drawings light up and left, in UTF-8.
#define D_UTF8_U2518   "\xE2\x94\x98"

// D_UTF8_U251C
//   constant: U+251C, box drawings light vertical and right, in UTF-8.
#define D_UTF8_U251C   "\xE2\x94\x9C"

// D_UTF8_U2524
//   constant: U+2524, box drawings light vertical and left, in UTF-8.
#define D_UTF8_U2524   "\xE2\x94\xA4"

// D_UTF8_U252C
//   constant: U+252C, box drawings light down and horizontal, in UTF-8.
#define D_UTF8_U252C   "\xE2\x94\xAC"

// D_UTF8_U2534
//   constant: U+2534, box drawings light up and horizontal, in UTF-8.
#define D_UTF8_U2534   "\xE2\x94\xB4"

// D_UTF8_U253C
//   constant: U+253C, box drawings light vertical and horizontal, in UTF-8.
#define D_UTF8_U253C   "\xE2\x94\xBC"

// D_UTF8_U2550
//   constant: U+2550, box drawings double horizontal, in UTF-8.
#define D_UTF8_U2550   "\xE2\x95\x90"

// D_UTF8_U2551
//   constant: U+2551, box drawings double vertical, in UTF-8.
#define D_UTF8_U2551   "\xE2\x95\x91"

// D_UTF8_U2554
//   constant: U+2554, box drawings double down and right, in UTF-8.
#define D_UTF8_U2554   "\xE2\x95\x94"

// D_UTF8_U2557
//   constant: U+2557, box drawings double down and left, in UTF-8.
#define D_UTF8_U2557   "\xE2\x95\x97"

// D_UTF8_U255A
//   constant: U+255A, box drawings double up and right, in UTF-8.
#define D_UTF8_U255A   "\xE2\x95\x9A"

// D_UTF8_U255D
//   constant: U+255D, box drawings double up and left, in UTF-8.
#define D_UTF8_U255D   "\xE2\x95\x9D"

// D_UTF8_U2560
//   constant: U+2560, box drawings double vertical and right, in UTF-8.
#define D_UTF8_U2560   "\xE2\x95\xA0"

// D_UTF8_U2563
//   constant: U+2563, box drawings double vertical and left, in UTF-8.
#define D_UTF8_U2563   "\xE2\x95\xA3"

// D_UTF8_U2566
//   constant: U+2566, box drawings double down and horizontal, in UTF-8.
#define D_UTF8_U2566   "\xE2\x95\xA6"

// D_UTF8_U2569
//   constant: U+2569, box drawings double up and horizontal, in UTF-8.
#define D_UTF8_U2569   "\xE2\x95\xA9"

// D_UTF8_U256C
//   constant: U+256C, box drawings double vertical and horizontal, in UTF-8.
#define D_UTF8_U256C   "\xE2\x95\xAC"

// 2.2    ASCII stand-ins
//------------------------------------------------------------------------------
// D_ASCII_U2500
//   constant: U+2500's ASCII stand-in.
#define D_ASCII_U2500  "-"

// D_ASCII_U2502
//   constant: U+2502's ASCII stand-in.
#define D_ASCII_U2502  "|"

// D_ASCII_U250C
//   constant: U+250C's ASCII stand-in.
#define D_ASCII_U250C  "+"

// D_ASCII_U2510
//   constant: U+2510's ASCII stand-in.
#define D_ASCII_U2510  "+"

// D_ASCII_U2514
//   constant: U+2514's ASCII stand-in.
#define D_ASCII_U2514  "+"

// D_ASCII_U2518
//   constant: U+2518's ASCII stand-in.
#define D_ASCII_U2518  "+"

// D_ASCII_U251C
//   constant: U+251C's ASCII stand-in.
#define D_ASCII_U251C  "+"

// D_ASCII_U2524
//   constant: U+2524's ASCII stand-in.
#define D_ASCII_U2524  "+"

// D_ASCII_U252C
//   constant: U+252C's ASCII stand-in.
#define D_ASCII_U252C  "+"

// D_ASCII_U2534
//   constant: U+2534's ASCII stand-in.
#define D_ASCII_U2534  "+"

// D_ASCII_U253C
//   constant: U+253C's ASCII stand-in.
#define D_ASCII_U253C  "+"

// D_ASCII_U2550
//   constant: U+2550's ASCII stand-in.
#define D_ASCII_U2550  "="

// D_ASCII_U2551
//   constant: U+2551's ASCII stand-in.
#define D_ASCII_U2551  "||"

// D_ASCII_U2554
//   constant: U+2554's ASCII stand-in.
#define D_ASCII_U2554  "+"

// D_ASCII_U2557
//   constant: U+2557's ASCII stand-in.
#define D_ASCII_U2557  "+"

// D_ASCII_U255A
//   constant: U+255A's ASCII stand-in.
#define D_ASCII_U255A  "+"

// D_ASCII_U255D
//   constant: U+255D's ASCII stand-in.
#define D_ASCII_U255D  "+"

// D_ASCII_U2560
//   constant: U+2560's ASCII stand-in.
#define D_ASCII_U2560  "+"

// D_ASCII_U2563
//   constant: U+2563's ASCII stand-in.
#define D_ASCII_U2563  "+"

// D_ASCII_U2566
//   constant: U+2566's ASCII stand-in.
#define D_ASCII_U2566  "+"

// D_ASCII_U2569
//   constant: U+2569's ASCII stand-in.
#define D_ASCII_U2569  "+"

// D_ASCII_U256C
//   constant: U+256C's ASCII stand-in.
#define D_ASCII_U256C  "+"


//==============================================================================
// 3.  NAMES
//==============================================================================

// 3.1    The choice
//------------------------------------------------------------------------------
// D_INTERNAL_BOX_PICK
//   macro: the code point's UTF-8 literal, D_UTF8_U<code>, or its
// stand-in, D_ASCII_U<code>, where D_BOX_ASCII is 1; each name below
// is one.
#if (D_BOX_ASCII == 1)
    #define D_INTERNAL_BOX_PICK(code)  D_ASCII_U##code
#else
    #define D_INTERNAL_BOX_PICK(code)  D_UTF8_U##code
#endif  // D_BOX_ASCII

// 3.2    Light lines
//------------------------------------------------------------------------------
// D_CHAR_BOX_LIGHT_HORIZONTAL
//   constant: U+2500, box drawings light horizontal: D_UTF8_U2500, or
// D_ASCII_U2500 where D_BOX_ASCII is 1.
#define D_CHAR_BOX_LIGHT_HORIZONTAL   D_INTERNAL_BOX_PICK(2500)

// D_CHAR_BOX_LIGHT_VERTICAL
//   constant: U+2502, box drawings light vertical: D_UTF8_U2502, or
// D_ASCII_U2502 where D_BOX_ASCII is 1.
#define D_CHAR_BOX_LIGHT_VERTICAL     D_INTERNAL_BOX_PICK(2502)

// D_CHAR_BOX_CORNER_UL
//   constant: U+250C, box drawings light down and right: D_UTF8_U250C, or
// D_ASCII_U250C where D_BOX_ASCII is 1.
#define D_CHAR_BOX_CORNER_UL          D_INTERNAL_BOX_PICK(250C)

// D_CHAR_BOX_CORNER_UR
//   constant: U+2510, box drawings light down and left: D_UTF8_U2510, or
// D_ASCII_U2510 where D_BOX_ASCII is 1.
#define D_CHAR_BOX_CORNER_UR          D_INTERNAL_BOX_PICK(2510)

// D_CHAR_BOX_CORNER_LL
//   constant: U+2514, box drawings light up and right: D_UTF8_U2514, or
// D_ASCII_U2514 where D_BOX_ASCII is 1.
#define D_CHAR_BOX_CORNER_LL          D_INTERNAL_BOX_PICK(2514)

// D_CHAR_BOX_CORNER_LR
//   constant: U+2518, box drawings light up and left: D_UTF8_U2518, or
// D_ASCII_U2518 where D_BOX_ASCII is 1.
#define D_CHAR_BOX_CORNER_LR          D_INTERNAL_BOX_PICK(2518)

// D_CHAR_BOX_T_RIGHT
//   constant: U+251C, box drawings light vertical and right, which joins
// rightwards: D_UTF8_U251C, or D_ASCII_U251C where D_BOX_ASCII is 1.
#define D_CHAR_BOX_T_RIGHT            D_INTERNAL_BOX_PICK(251C)

// D_CHAR_BOX_T_LEFT
//   constant: U+2524, box drawings light vertical and left, which joins
// leftwards: D_UTF8_U2524, or D_ASCII_U2524 where D_BOX_ASCII is 1.
#define D_CHAR_BOX_T_LEFT             D_INTERNAL_BOX_PICK(2524)

// D_CHAR_BOX_T_DOWN
//   constant: U+252C, box drawings light down and horizontal, which joins
// downwards: D_UTF8_U252C, or D_ASCII_U252C where D_BOX_ASCII is 1.
#define D_CHAR_BOX_T_DOWN             D_INTERNAL_BOX_PICK(252C)

// D_CHAR_BOX_T_UP
//   constant: U+2534, box drawings light up and horizontal, which joins
// upwards: D_UTF8_U2534, or D_ASCII_U2534 where D_BOX_ASCII is 1.
#define D_CHAR_BOX_T_UP               D_INTERNAL_BOX_PICK(2534)

// D_CHAR_BOX_CROSS
//   constant: U+253C, box drawings light vertical and horizontal: D_UTF8_U253C,
// or D_ASCII_U253C where D_BOX_ASCII is 1.
#define D_CHAR_BOX_CROSS              D_INTERNAL_BOX_PICK(253C)

// 3.3    Double lines
//------------------------------------------------------------------------------
// D_CHAR_BOX_DOUBLE_HORIZONTAL
//   constant: U+2550, box drawings double horizontal: D_UTF8_U2550, or
// D_ASCII_U2550 where D_BOX_ASCII is 1.
#define D_CHAR_BOX_DOUBLE_HORIZONTAL  D_INTERNAL_BOX_PICK(2550)

// D_CHAR_BOX_DOUBLE_VERTICAL
//   constant: U+2551, box drawings double vertical: D_UTF8_U2551, or
// D_ASCII_U2551 where D_BOX_ASCII is 1.
#define D_CHAR_BOX_DOUBLE_VERTICAL    D_INTERNAL_BOX_PICK(2551)

// D_CHAR_BOX_DOUBLE_UL
//   constant: U+2554, box drawings double down and right: D_UTF8_U2554, or
// D_ASCII_U2554 where D_BOX_ASCII is 1.
#define D_CHAR_BOX_DOUBLE_UL          D_INTERNAL_BOX_PICK(2554)

// D_CHAR_BOX_DOUBLE_UR
//   constant: U+2557, box drawings double down and left: D_UTF8_U2557, or
// D_ASCII_U2557 where D_BOX_ASCII is 1.
#define D_CHAR_BOX_DOUBLE_UR          D_INTERNAL_BOX_PICK(2557)

// D_CHAR_BOX_DOUBLE_LL
//   constant: U+255A, box drawings double up and right: D_UTF8_U255A, or
// D_ASCII_U255A where D_BOX_ASCII is 1.
#define D_CHAR_BOX_DOUBLE_LL          D_INTERNAL_BOX_PICK(255A)

// D_CHAR_BOX_DOUBLE_LR
//   constant: U+255D, box drawings double up and left: D_UTF8_U255D, or
// D_ASCII_U255D where D_BOX_ASCII is 1.
#define D_CHAR_BOX_DOUBLE_LR          D_INTERNAL_BOX_PICK(255D)

// D_CHAR_BOX_DOUBLE_TR
//   constant: U+2560, box drawings double vertical and right: D_UTF8_U2560, or
// D_ASCII_U2560 where D_BOX_ASCII is 1.
#define D_CHAR_BOX_DOUBLE_TR          D_INTERNAL_BOX_PICK(2560)

// D_CHAR_BOX_DOUBLE_TL
//   constant: U+2563, box drawings double vertical and left: D_UTF8_U2563, or
// D_ASCII_U2563 where D_BOX_ASCII is 1.
#define D_CHAR_BOX_DOUBLE_TL          D_INTERNAL_BOX_PICK(2563)

// D_CHAR_BOX_DOUBLE_TD
//   constant: U+2566, box drawings double down and horizontal: D_UTF8_U2566, or
// D_ASCII_U2566 where D_BOX_ASCII is 1.
#define D_CHAR_BOX_DOUBLE_TD          D_INTERNAL_BOX_PICK(2566)

// D_CHAR_BOX_DOUBLE_TU
//   constant: U+2569, box drawings double up and horizontal: D_UTF8_U2569, or
// D_ASCII_U2569 where D_BOX_ASCII is 1.
#define D_CHAR_BOX_DOUBLE_TU          D_INTERNAL_BOX_PICK(2569)

// D_CHAR_BOX_DOUBLE_CROSS
//   constant: U+256C, box drawings double vertical and horizontal:
// D_UTF8_U256C, or D_ASCII_U256C where D_BOX_ASCII is 1.
#define D_CHAR_BOX_DOUBLE_CROSS       D_INTERNAL_BOX_PICK(256C)


#endif  // DJINTERP_C_TEXT_SYMBOL_BOX_DRAWING_H
