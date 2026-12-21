/*******************************************************************************
* djinterp [text]                                                        ascii.h
*
* ASCII character classes and case conversion, and the ASCII characters as
* string literals.
*   Each class and conversion comes twice: as a macro, D_ASCII_IS_NUMERIC(c),
* which evaluates its argument more than once and gives a constant for a
* constant, and as a function, d_ascii_char_is_numeric, which evaluates it once.
* The functions answer for 7-bit ASCII whatever the locale: a byte past 0x7F
* belongs to no class and converts to itself.
*   D_ASCII_ENCLOSE_* put a string literal between brackets or quotes, and
* D_SYM_ASCII_* name each character from 0x00 to 0x7E as a one-character string
* literal, the control characters by their abbreviations.
*
* HOW TO USE
* ----------
*   Test or convert a character with a macro where its argument has no side
* effects or a constant is wanted, and with a function elsewhere; a char is
* passed as it is, with no cast. Concatenate D_SYM_ASCII_* and D_ASCII_ENCLOSE_*
* with other string literals.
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
* path:      /inc/djinterp/c/text/symbol/ascii.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.10.08
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CLASSIFICATION MACROS
    ---------------------
2.  CONVERSION MACROS
    -----------------
3.  ENCLOSING MACROS
    ----------------
4.  CHARACTERS
    ----------
5.  FUNCTIONS
    ---------
    1.  Classification
    2.  Conversion
*/

#ifndef DJINTERP_C_TEXT_SYMBOL_ASCII_H
#define DJINTERP_C_TEXT_SYMBOL_ASCII_H 1

// djinterp
#include "../../djinterp.h"  // framework root


//==============================================================================
// 1.  CLASSIFICATION MACROS
//==============================================================================

// D_ASCII_IS_NUMERIC
//   macro: evaluates to true if character is a numeric digit (0-9).
#define D_ASCII_IS_NUMERIC(c)        \
    ( ( (c) >= '0') &&               \
      ( (c) <= '9') )

// D_ASCII_IS_ALPHA_UPPER
//   macro: evaluates to true if character is an uppercase letter (A-Z).
#define D_ASCII_IS_ALPHA_UPPER(c)    \
    ( ( (c) >= 'A') &&               \
      ( (c) <= 'Z') )

// D_ASCII_IS_ALPHA_LOWER
//   macro: evaluates to true if character is a lowercase letter (a-z).
#define D_ASCII_IS_ALPHA_LOWER(c)    \
    ( ( (c) >= 'a') &&               \
      ( (c) <= 'z') )

// D_ASCII_IS_ALPHABETICAL
//   macro: evaluates to true if character is an alphabetical letter (A-Z or
// a-z).
#define D_ASCII_IS_ALPHABETICAL(c)   \
    ( (D_ASCII_IS_ALPHA_UPPER(c)) || \
      (D_ASCII_IS_ALPHA_LOWER(c)) )

// D_ASCII_IS_ALPHANUMERIC
//   macro: evaluates to true if character is alphanumeric (A-Z, a-z, or 0-9).
#define D_ASCII_IS_ALPHANUMERIC(c)    \
    ( (D_ASCII_IS_ALPHABETICAL(c)) || \
      (D_ASCII_IS_NUMERIC(c)) )

// D_ASCII_IS_WHITESPACE
//   macro: evaluates to true if character is a whitespace character (space,
// tab, newline, carriage return, vertical tab, or form feed).
#define D_ASCII_IS_WHITESPACE(c)     \
    ( ( (c) == ' ' )  ||             \
      ( (c) == '\t')  ||             \
      ( (c) == '\n')  ||             \
      ( (c) == '\r')  ||             \
      ( (c) == '\v')  ||             \
      ( (c) == '\f') )

// D_ASCII_IS_NULL
//   macro: evaluates to true if character is the null terminator.
#define D_ASCII_IS_NULL(c)           \
    ( (c) == '\0' )

// D_ASCII_IS_CONTROL
//   macro: evaluates to true if character is a control character (0x00-0x1F or
// 0x7F). These are non-printable characters used for device control.
#define D_ASCII_IS_CONTROL(c)        \
    ( ( ( (c) >= 0x00) &&            \
        ( (c) <= 0x1F) ) ||          \
      ( (c) == 0x7F) )

// D_ASCII_IS_PRINTABLE
//   macro: evaluates to true if character is a printable character (0x20-0x7E).
#define D_ASCII_IS_PRINTABLE(c)      \
    ( ((c) >= 0x20) &&               \
      ((c) <= 0x7E) )

// D_ASCII_IS_PUNCTUATION
//   macro: evaluates to true if character is a punctuation or symbol character
// (printable but not alphanumeric or whitespace).
#define D_ASCII_IS_PUNCTUATION(c)        \
    ( (D_ASCII_IS_PRINTABLE(c))      &&  \
      (!D_ASCII_IS_ALPHANUMERIC(c))  &&  \
      (!D_ASCII_IS_WHITESPACE(c)) )

// D_ASCII_IS_HEX_DIGIT
//   macro: evaluates to true if character is a hexadecimal digit (0-9, A-F, or
// a-f).
#define D_ASCII_IS_HEX_DIGIT(c)            \
    ( (D_ASCII_IS_NUMERIC(c))  ||          \
      ( ( (c) >= 'A') &&                   \
        ( (c) <= 'F') )        ||          \
      ( ( (c) >= 'a') &&                   \
        ( (c) <= 'f') ) )


//==============================================================================
// 2.  CONVERSION MACROS
//==============================================================================

// D_ASCII_TO_UPPER
//   macro: converts a lowercase letter to uppercase; leaves other characters
// unchanged.
#define D_ASCII_TO_UPPER(c)              \
    ( D_ASCII_IS_ALPHA_LOWER(c) ? ((c) - 32) : (c) )

// D_ASCII_TO_LOWER
//   macro: converts an uppercase letter to lowercase; leaves other characters
// unchanged.
#define D_ASCII_TO_LOWER(c)              \
    ( D_ASCII_IS_ALPHA_UPPER(c) ? ((c) + 32) : (c) )


//==============================================================================
// 3.  ENCLOSING MACROS
//==============================================================================

// D_ASCII_ENCLOSE_PARENS
//   macro: encloses a string literal in parentheses.
#define D_ASCII_ENCLOSE_PARENS(str)      \
    "(" str ")"

// D_ASCII_ENCLOSE_BRACKETS
//   macro: encloses a string literal in square brackets.
#define D_ASCII_ENCLOSE_BRACKETS(str)    \
    "[" str "]"

// D_ASCII_ENCLOSE_BRACES
//   macro: encloses a string literal in curly braces.
#define D_ASCII_ENCLOSE_BRACES(str)      \
    "{" str "}"

// D_ASCII_ENCLOSE_ANGLES
//   macro: encloses a string literal in angle brackets.
#define D_ASCII_ENCLOSE_ANGLES(str)      \
    "<" str ">"

// D_ASCII_ENCLOSE_QUOTES_DOUBLE
//   macro: encloses a string literal in double quotes.
#define D_ASCII_ENCLOSE_QUOTES_DOUBLE(str)  \
    "\"" str "\""

// D_ASCII_ENCLOSE_QUOTES_SINGLE
//   macro: encloses a string literal in single quotes.
#define D_ASCII_ENCLOSE_QUOTES_SINGLE(str)  \
    "'" str "'"

// D_ASCII_ENCLOSE_BACKTICKS
//   macro: encloses a string literal in backticks.
#define D_ASCII_ENCLOSE_BACKTICKS(str)   \
    "`" str "`"


//==============================================================================
// 4.  CHARACTERS
//==============================================================================

// 0x00-0x1F: control characters, by their abbreviations

// D_SYM_ASCII_NUL
//   constant: U+0000, null.
#define D_SYM_ASCII_NUL                 "\x00"  // 0x00

// D_SYM_ASCII_SOH
//   constant: U+0001, start of heading.
#define D_SYM_ASCII_SOH                 "\x01"  // 0x01 start of heading

// D_SYM_ASCII_STX
//   constant: U+0002, start of text.
#define D_SYM_ASCII_STX                 "\x02"  // 0x02 start of text

// D_SYM_ASCII_TRX
//   constant: U+0003, end of text.
#define D_SYM_ASCII_TRX                 "\x03"  // 0x03 the same as ETX

// D_SYM_ASCII_ETX
//   constant: U+0003, end of text.
#define D_SYM_ASCII_ETX                 "\x03"  // 0x03 end of text

// D_SYM_ASCII_EOT
//   constant: U+0004, end of transmission.
#define D_SYM_ASCII_EOT                 "\x04"  // 0x04 end of transmission

// D_SYM_ASCII_ENQ
//   constant: U+0005, enquiry.
#define D_SYM_ASCII_ENQ                 "\x05"  // 0x05 enquiry

// D_SYM_ASCII_ACK
//   constant: U+0006, acknowledge.
#define D_SYM_ASCII_ACK                 "\x06"  // 0x06 acknowledge

// D_SYM_ASCII_BEL
//   constant: U+0007, bell.
#define D_SYM_ASCII_BEL                 "\x07"  // 0x07 bell

// D_SYM_ASCII_BS
//   constant: U+0008, backspace.
#define D_SYM_ASCII_BS                  "\x08"  // 0x08 backspace

// D_SYM_ASCII_HT
//   constant: U+0009, horizontal tab.
#define D_SYM_ASCII_HT                  "\x09"  // 0x09 horizontal tab

// D_SYM_ASCII_LF
//   constant: U+000A, line feed.
#define D_SYM_ASCII_LF                  "\x0A"  // 0x0A line feed

// D_SYM_ASCII_VT
//   constant: U+000B, vertical tab.
#define D_SYM_ASCII_VT                  "\x0B"  // 0x0B vertical tab

// D_SYM_ASCII_FF
//   constant: U+000C, form feed.
#define D_SYM_ASCII_FF                  "\x0C"  // 0x0C form feed

// D_SYM_ASCII_CR
//   constant: U+000D, carriage return.
#define D_SYM_ASCII_CR                  "\x0D"  // 0x0D carriage return

// D_SYM_ASCII_SO
//   constant: U+000E, shift out.
#define D_SYM_ASCII_SO                  "\x0E"  // 0x0E shift out

// D_SYM_ASCII_SI
//   constant: U+000F, shift in.
#define D_SYM_ASCII_SI                  "\x0F"  // 0x0F shift in

// D_SYM_ASCII_DLE
//   constant: U+0010, data link escape.
#define D_SYM_ASCII_DLE                 "\x10"  // 0x10 data link escape

// D_SYM_ASCII_DC1
//   constant: U+0011, device control one (xon).
#define D_SYM_ASCII_DC1                 "\x11"  // 0x11 device control 1 (xon)

// D_SYM_ASCII_DC2
//   constant: U+0012, device control two.
#define D_SYM_ASCII_DC2                 "\x12"  // 0x12 device control 2

// D_SYM_ASCII_DC3
//   constant: U+0013, device control three (xoff).
#define D_SYM_ASCII_DC3                 "\x13"  // 0x13 device control 3 (xoff)

// D_SYM_ASCII_DC4
//   constant: U+0014, device control four.
#define D_SYM_ASCII_DC4                 "\x14"  // 0x14 device control 4

// D_SYM_ASCII_NAK
//   constant: U+0015, negative acknowledge.
#define D_SYM_ASCII_NAK                 "\x15"  // 0x15 negative acknowledge

// D_SYM_ASCII_SYN
//   constant: U+0016, synchronous idle.
#define D_SYM_ASCII_SYN                 "\x16"  // 0x16 synchronous idle

// D_SYM_ASCII_ETB
//   constant: U+0017, end of transmission block.
#define D_SYM_ASCII_ETB                 "\x17"  // 0x17 end of transmission block

// D_SYM_ASCII_CAN
//   constant: U+0018, cancel.
#define D_SYM_ASCII_CAN                 "\x18"  // 0x18 cancel

// D_SYM_ASCII_EM
//   constant: U+0019, end of medium.
#define D_SYM_ASCII_EM                  "\x19"  // 0x19 end of medium

// D_SYM_ASCII_SUB
//   constant: U+001A, substitute.
#define D_SYM_ASCII_SUB                 "\x1A"  // 0x1A substitute

// D_SYM_ASCII_ESC
//   constant: U+001B, escape.
#define D_SYM_ASCII_ESC                 "\x1B"  // 0x1B escape

// D_SYM_ASCII_FS
//   constant: U+001C, file separator.
#define D_SYM_ASCII_FS                  "\x1C"  // 0x1C file separator

// D_SYM_ASCII_GS
//   constant: U+001D, group separator.
#define D_SYM_ASCII_GS                  "\x1D"  // 0x1D group separator

// D_SYM_ASCII_RS
//   constant: U+001E, record separator.
#define D_SYM_ASCII_RS                  "\x1E"  // 0x1E record separator

// D_SYM_ASCII_US
//   constant: U+001F, unit separator.
#define D_SYM_ASCII_US                  "\x1F"  // 0x1F unit separator
// 0x20-0x2F: symbols

// D_SYM_ASCII_SPACE
//   constant: U+0020, space.
#define D_SYM_ASCII_SPACE               "\x20"  // space

// D_SYM_ASCII_EXCLAMATION
//   constant: U+0021, exclamation mark.
#define D_SYM_ASCII_EXCLAMATION         "\x21"  // !

// D_SYM_ASCII_DOUBLE_QUOTE
//   constant: U+0022, quotation mark.
#define D_SYM_ASCII_DOUBLE_QUOTE        "\x22"  // "

// D_SYM_ASCII_HASH
//   constant: U+0023, number sign.
#define D_SYM_ASCII_HASH                "\x23"  // #

// D_SYM_ASCII_DOLLAR
//   constant: U+0024, dollar sign.
#define D_SYM_ASCII_DOLLAR              "\x24"  // $

// D_SYM_ASCII_PERCENT
//   constant: U+0025, percent sign.
#define D_SYM_ASCII_PERCENT             "\x25"  // %

// D_SYM_ASCII_AMPERSAND
//   constant: U+0026, ampersand.
#define D_SYM_ASCII_AMPERSAND           "\x26"  // &

// D_SYM_ASCII_APOSTROPHE
//   constant: U+0027, apostrophe.
#define D_SYM_ASCII_APOSTROPHE          "\x27"  // '

// D_SYM_ASCII_LEFT_PAREN
//   constant: U+0028, left parenthesis.
#define D_SYM_ASCII_LEFT_PAREN          "\x28"  // (

// D_SYM_ASCII_RIGHT_PAREN
//   constant: U+0029, right parenthesis.
#define D_SYM_ASCII_RIGHT_PAREN         "\x29"  // )

// D_SYM_ASCII_ASTERISK
//   constant: U+002A, asterisk.
#define D_SYM_ASCII_ASTERISK            "\x2A"  // *

// D_SYM_ASCII_PLUS
//   constant: U+002B, plus sign.
#define D_SYM_ASCII_PLUS                "\x2B"  // +

// D_SYM_ASCII_COMMA
//   constant: U+002C, comma.
#define D_SYM_ASCII_COMMA               "\x2C"  // ,

// D_SYM_ASCII_MINUS
//   constant: U+002D, hyphen-minus.
#define D_SYM_ASCII_MINUS               "\x2D"  // -

// D_SYM_ASCII_DOT
//   constant: U+002E, full stop.
#define D_SYM_ASCII_DOT                 "\x2E"  // .

// D_SYM_ASCII_SLASH
//   constant: U+002F, solidus.
#define D_SYM_ASCII_SLASH               "\x2F"  // /
// 0x30-0x39: digits

// D_SYM_ASCII_0
//   constant: U+0030, digit zero.
#define D_SYM_ASCII_0                   "\x30"  // 0

// D_SYM_ASCII_1
//   constant: U+0031, digit one.
#define D_SYM_ASCII_1                   "\x31"  // 1

// D_SYM_ASCII_2
//   constant: U+0032, digit two.
#define D_SYM_ASCII_2                   "\x32"  // 2

// D_SYM_ASCII_3
//   constant: U+0033, digit three.
#define D_SYM_ASCII_3                   "\x33"  // 3

// D_SYM_ASCII_4
//   constant: U+0034, digit four.
#define D_SYM_ASCII_4                   "\x34"  // 4

// D_SYM_ASCII_5
//   constant: U+0035, digit five.
#define D_SYM_ASCII_5                   "\x35"  // 5

// D_SYM_ASCII_6
//   constant: U+0036, digit six.
#define D_SYM_ASCII_6                   "\x36"  // 6

// D_SYM_ASCII_7
//   constant: U+0037, digit seven.
#define D_SYM_ASCII_7                   "\x37"  // 7

// D_SYM_ASCII_8
//   constant: U+0038, digit eight.
#define D_SYM_ASCII_8                   "\x38"  // 8

// D_SYM_ASCII_9
//   constant: U+0039, digit nine.
#define D_SYM_ASCII_9                   "\x39"  // 9
// 0x3A-0x40: symbols

// D_SYM_ASCII_COLON
//   constant: U+003A, colon.
#define D_SYM_ASCII_COLON               "\x3A"  // :

// D_SYM_ASCII_SEMICOLON
//   constant: U+003B, semicolon.
#define D_SYM_ASCII_SEMICOLON           "\x3B"  // ;

// D_SYM_ASCII_LESS_THAN
//   constant: U+003C, less-than sign.
#define D_SYM_ASCII_LESS_THAN           "\x3C"  // <

// D_SYM_ASCII_EQUALS
//   constant: U+003D, equals sign.
#define D_SYM_ASCII_EQUALS              "\x3D"  // =

// D_SYM_ASCII_GREATER_THAN
//   constant: U+003E, greater-than sign.
#define D_SYM_ASCII_GREATER_THAN        "\x3E"  // >

// D_SYM_ASCII_QUESTION
//   constant: U+003F, question mark.
#define D_SYM_ASCII_QUESTION            "\x3F"  // ?

// D_SYM_ASCII_AT
//   constant: U+0040, commercial at.
#define D_SYM_ASCII_AT                  "\x40"  // @
// 0x41-0x5A: uppercase A-Z

// D_SYM_ASCII_A_UPPER
//   constant: U+0041, latin capital letter a.
#define D_SYM_ASCII_A_UPPER             "\x41"  // A

// D_SYM_ASCII_B_UPPER
//   constant: U+0042, latin capital letter b.
#define D_SYM_ASCII_B_UPPER             "\x42"  // B

// D_SYM_ASCII_C_UPPER
//   constant: U+0043, latin capital letter c.
#define D_SYM_ASCII_C_UPPER             "\x43"  // C

// D_SYM_ASCII_D_UPPER
//   constant: U+0044, latin capital letter d.
#define D_SYM_ASCII_D_UPPER             "\x44"  // D

// D_SYM_ASCII_E_UPPER
//   constant: U+0045, latin capital letter e.
#define D_SYM_ASCII_E_UPPER             "\x45"  // E

// D_SYM_ASCII_F_UPPER
//   constant: U+0046, latin capital letter f.
#define D_SYM_ASCII_F_UPPER             "\x46"  // F

// D_SYM_ASCII_G_UPPER
//   constant: U+0047, latin capital letter g.
#define D_SYM_ASCII_G_UPPER             "\x47"  // G

// D_SYM_ASCII_H_UPPER
//   constant: U+0048, latin capital letter h.
#define D_SYM_ASCII_H_UPPER             "\x48"  // H

// D_SYM_ASCII_I_UPPER
//   constant: U+0049, latin capital letter i.
#define D_SYM_ASCII_I_UPPER             "\x49"  // I

// D_SYM_ASCII_J_UPPER
//   constant: U+004A, latin capital letter j.
#define D_SYM_ASCII_J_UPPER             "\x4A"  // J

// D_SYM_ASCII_K_UPPER
//   constant: U+004B, latin capital letter k.
#define D_SYM_ASCII_K_UPPER             "\x4B"  // K

// D_SYM_ASCII_L_UPPER
//   constant: U+004C, latin capital letter l.
#define D_SYM_ASCII_L_UPPER             "\x4C"  // L

// D_SYM_ASCII_M_UPPER
//   constant: U+004D, latin capital letter m.
#define D_SYM_ASCII_M_UPPER             "\x4D"  // M

// D_SYM_ASCII_N_UPPER
//   constant: U+004E, latin capital letter n.
#define D_SYM_ASCII_N_UPPER             "\x4E"  // N

// D_SYM_ASCII_O_UPPER
//   constant: U+004F, latin capital letter o.
#define D_SYM_ASCII_O_UPPER             "\x4F"  // O

// D_SYM_ASCII_P_UPPER
//   constant: U+0050, latin capital letter p.
#define D_SYM_ASCII_P_UPPER             "\x50"  // P

// D_SYM_ASCII_Q_UPPER
//   constant: U+0051, latin capital letter q.
#define D_SYM_ASCII_Q_UPPER             "\x51"  // Q

// D_SYM_ASCII_R_UPPER
//   constant: U+0052, latin capital letter r.
#define D_SYM_ASCII_R_UPPER             "\x52"  // R

// D_SYM_ASCII_S_UPPER
//   constant: U+0053, latin capital letter s.
#define D_SYM_ASCII_S_UPPER             "\x53"  // S

// D_SYM_ASCII_T_UPPER
//   constant: U+0054, latin capital letter t.
#define D_SYM_ASCII_T_UPPER             "\x54"  // T

// D_SYM_ASCII_U_UPPER
//   constant: U+0055, latin capital letter u.
#define D_SYM_ASCII_U_UPPER             "\x55"  // U

// D_SYM_ASCII_V_UPPER
//   constant: U+0056, latin capital letter v.
#define D_SYM_ASCII_V_UPPER             "\x56"  // V

// D_SYM_ASCII_W_UPPER
//   constant: U+0057, latin capital letter w.
#define D_SYM_ASCII_W_UPPER             "\x57"  // W

// D_SYM_ASCII_X_UPPER
//   constant: U+0058, latin capital letter x.
#define D_SYM_ASCII_X_UPPER             "\x58"  // X

// D_SYM_ASCII_Y_UPPER
//   constant: U+0059, latin capital letter y.
#define D_SYM_ASCII_Y_UPPER             "\x59"  // Y

// D_SYM_ASCII_Z_UPPER
//   constant: U+005A, latin capital letter z.
#define D_SYM_ASCII_Z_UPPER             "\x5A"  // Z
// 0x5B-0x60: brackets, backslash, caret, underscore, grave

// D_SYM_ASCII_LEFT_BRACKET
//   constant: U+005B, left square bracket.
#define D_SYM_ASCII_LEFT_BRACKET        "\x5B"  // [

// D_SYM_ASCII_BACKSLASH
//   constant: U+005C, reverse solidus.
#define D_SYM_ASCII_BACKSLASH           "\x5C"  // backslash

// D_SYM_ASCII_RIGHT_BRACKET
//   constant: U+005D, right square bracket.
#define D_SYM_ASCII_RIGHT_BRACKET       "\x5D"  // ]

// D_SYM_ASCII_CARET
//   constant: U+005E, circumflex accent.
#define D_SYM_ASCII_CARET               "\x5E"  // ^

// D_SYM_ASCII_UNDERSCORE
//   constant: U+005F, low line.
#define D_SYM_ASCII_UNDERSCORE          "\x5F"  // _

// D_SYM_ASCII_GRAVE
//   constant: U+0060, grave accent.
#define D_SYM_ASCII_GRAVE               "\x60"  // `
// 0x61-0x7A: lowercase a-z

// D_SYM_ASCII_A_LOWER
//   constant: U+0061, latin small letter a.
#define D_SYM_ASCII_A_LOWER             "\x61"  // a

// D_SYM_ASCII_B_LOWER
//   constant: U+0062, latin small letter b.
#define D_SYM_ASCII_B_LOWER             "\x62"  // b

// D_SYM_ASCII_C_LOWER
//   constant: U+0063, latin small letter c.
#define D_SYM_ASCII_C_LOWER             "\x63"  // c

// D_SYM_ASCII_D_LOWER
//   constant: U+0064, latin small letter d.
#define D_SYM_ASCII_D_LOWER             "\x64"  // d

// D_SYM_ASCII_E_LOWER
//   constant: U+0065, latin small letter e.
#define D_SYM_ASCII_E_LOWER             "\x65"  // e

// D_SYM_ASCII_F_LOWER
//   constant: U+0066, latin small letter f.
#define D_SYM_ASCII_F_LOWER             "\x66"  // f

// D_SYM_ASCII_G_LOWER
//   constant: U+0067, latin small letter g.
#define D_SYM_ASCII_G_LOWER             "\x67"  // g

// D_SYM_ASCII_H_LOWER
//   constant: U+0068, latin small letter h.
#define D_SYM_ASCII_H_LOWER             "\x68"  // h

// D_SYM_ASCII_I_LOWER
//   constant: U+0069, latin small letter i.
#define D_SYM_ASCII_I_LOWER             "\x69"  // i

// D_SYM_ASCII_J_LOWER
//   constant: U+006A, latin small letter j.
#define D_SYM_ASCII_J_LOWER             "\x6A"  // j

// D_SYM_ASCII_K_LOWER
//   constant: U+006B, latin small letter k.
#define D_SYM_ASCII_K_LOWER             "\x6B"  // k

// D_SYM_ASCII_L_LOWER
//   constant: U+006C, latin small letter l.
#define D_SYM_ASCII_L_LOWER             "\x6C"  // l

// D_SYM_ASCII_M_LOWER
//   constant: U+006D, latin small letter m.
#define D_SYM_ASCII_M_LOWER             "\x6D"  // m

// D_SYM_ASCII_N_LOWER
//   constant: U+006E, latin small letter n.
#define D_SYM_ASCII_N_LOWER             "\x6E"  // n

// D_SYM_ASCII_O_LOWER
//   constant: U+006F, latin small letter o.
#define D_SYM_ASCII_O_LOWER             "\x6F"  // o

// D_SYM_ASCII_P_LOWER
//   constant: U+0070, latin small letter p.
#define D_SYM_ASCII_P_LOWER             "\x70"  // p

// D_SYM_ASCII_Q_LOWER
//   constant: U+0071, latin small letter q.
#define D_SYM_ASCII_Q_LOWER             "\x71"  // q

// D_SYM_ASCII_R_LOWER
//   constant: U+0072, latin small letter r.
#define D_SYM_ASCII_R_LOWER             "\x72"  // r

// D_SYM_ASCII_S_LOWER
//   constant: U+0073, latin small letter s.
#define D_SYM_ASCII_S_LOWER             "\x73"  // s

// D_SYM_ASCII_T_LOWER
//   constant: U+0074, latin small letter t.
#define D_SYM_ASCII_T_LOWER             "\x74"  // t

// D_SYM_ASCII_U_LOWER
//   constant: U+0075, latin small letter u.
#define D_SYM_ASCII_U_LOWER             "\x75"  // u

// D_SYM_ASCII_V_LOWER
//   constant: U+0076, latin small letter v.
#define D_SYM_ASCII_V_LOWER             "\x76"  // v

// D_SYM_ASCII_W_LOWER
//   constant: U+0077, latin small letter w.
#define D_SYM_ASCII_W_LOWER             "\x77"  // w

// D_SYM_ASCII_X_LOWER
//   constant: U+0078, latin small letter x.
#define D_SYM_ASCII_X_LOWER             "\x78"  // x

// D_SYM_ASCII_Y_LOWER
//   constant: U+0079, latin small letter y.
#define D_SYM_ASCII_Y_LOWER             "\x79"  // y

// D_SYM_ASCII_Z_LOWER
//   constant: U+007A, latin small letter z.
#define D_SYM_ASCII_Z_LOWER             "\x7A"  // z
// 0x7B-0x7E: curly brackets, pipe, tilde

// D_SYM_ASCII_LEFT_BRACE
//   constant: U+007B, left curly bracket.
#define D_SYM_ASCII_LEFT_BRACE          "\x7B"  // {

// D_SYM_ASCII_VERTICAL_BAR
//   constant: U+007C, vertical line.
#define D_SYM_ASCII_VERTICAL_BAR        "\x7C"  // |

// D_SYM_ASCII_RIGHT_BRACE
//   constant: U+007D, right curly bracket.
#define D_SYM_ASCII_RIGHT_BRACE         "\x7D"  // }

// D_SYM_ASCII_TILDE
//   constant: U+007E, tilde.
#define D_SYM_ASCII_TILDE               "\x7E"  // ~


//==============================================================================
// 5.  FUNCTIONS
//==============================================================================

//   C linkage for the functions below, so that a C++ translation unit can
// consume this header and link against the C archive.
D_EXTERN_C_BEGIN

// 5.1    Classification
//------------------------------------------------------------------------------
/**
 * @brief Whether a character is a decimal digit, 0-9.
 *
 * @param[in] _c  the character; a byte past 0x7F is no ASCII character.
 * @return true if it is one, else false.
 */
bool
d_ascii_char_is_numeric(
    char _c
);

/**
 * @brief Whether a character is a letter, A-Z or a-z.
 *
 * @param[in] _c  the character; a byte past 0x7F is no ASCII character.
 * @return true if it is one, else false.
 */
bool
d_ascii_char_is_alphabetical(
    char _c
);

/**
 * @brief Whether a character is a letter or a decimal digit.
 *
 * @param[in] _c  the character; a byte past 0x7F is no ASCII character.
 * @return true if it is one, else false.
 */
bool
d_ascii_char_is_alphanumeric(
    char _c
);

/**
 * @brief Whether a character is white space, as isspace says in the "C" locale.
 *
 * @param[in] _c  the character; a byte past 0x7F is no ASCII character.
 * @return true if it is one, else false.
 */
bool
d_ascii_char_is_whitespace(
    char _c
);

/**
 * @brief Whether a character is NUL.
 *
 * @param[in] _c  the character; a byte past 0x7F is no ASCII character.
 * @return true if it is NUL, else false.
 */
bool
d_ascii_char_is_null(
    char _c
);

/**
 * @brief Whether a character is a control character: 0x00 to 0x1F, or DEL.
 *
 * @param[in] _c  the character; a byte past 0x7F is no ASCII character.
 * @return true if it is one, else false.
 */
bool
d_ascii_char_is_control(
    char _c
);

/**
 * @brief Whether a character is printable, as isprint says in the "C" locale.
 *
 * @param[in] _c  the character; a byte past 0x7F is no ASCII character.
 * @return true if it is one, else false.
 */
bool
d_ascii_char_is_printable(
    char _c
);

/**
 * @brief Whether a character is punctuation.
 *
 * @param[in] _c  the character; a byte past 0x7F is no ASCII character.
 * @return true if it is printable and neither a space nor alphanumeric, else
 *         false.
 */
bool
d_ascii_char_is_punctuation(
    char _c
);

/**
 * @brief Whether a character is a hexadecimal digit: 0-9, A-F or a-f.
 *
 * @param[in] _c  the character; a byte past 0x7F is no ASCII character.
 * @return true if it is one, else false.
 */
bool
d_ascii_char_is_hex_digit(
    char _c
);

// 5.2    Conversion
//------------------------------------------------------------------------------
/**
 * @brief A character in upper case.
 *
 * @param[in] _c  the character; a byte past 0x7F is no ASCII character.
 * @return the upper-case letter for a-z; any other character as it is.
 */
char
d_ascii_char_to_upper(
    char _c
);

/**
 * @brief A character in lower case.
 *
 * @param[in] _c  the character; a byte past 0x7F is no ASCII character.
 * @return the lower-case letter for A-Z; any other character as it is.
 */
char
d_ascii_char_to_lower(
    char _c
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEXT_SYMBOL_ASCII_H
