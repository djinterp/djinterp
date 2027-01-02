/*******************************************************************************
* djinterp [text]                                                 font_codes.hpp
*
* The values of font.hpp's enums, as #defines: DFontFeat and DFontWeight. Each
* value is defined and commented here and nowhere else: font.hpp's enums take
* their values from these names. This file includes nothing and defines nothing
* but these names, each ending in _V, so a program can take every value without
* the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/text/font_codes.hpp"
*
*     if ((features & D_FONT_FEAT_FF_UNDERLINE_V) != 0u)
*     {
*         ...
*     }
*
*   or include font.hpp, which includes this file.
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
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/text/font_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DFontFeat
    ---------
    1.  D_FONT_FEAT_FF_NONE_V
    2.  D_FONT_FEAT_FF_UNDERLINE_V
    3.  D_FONT_FEAT_FF_STRIKETHROUGH_V
    4.  D_FONT_FEAT_FF_OVERLINE_V
    5.  D_FONT_FEAT_FF_SMALL_CAPS_V
    6.  D_FONT_FEAT_FF_ALL_CAPS_V
    7.  D_FONT_FEAT_FF_SUBSCRIPT_V
    8.  D_FONT_FEAT_FF_SUPERSCRIPT_V
    9.  D_FONT_FEAT_FF_LETTER_SPACING_V
    10. D_FONT_FEAT_FF_LINE_HEIGHT_V
    11. D_FONT_FEAT_FF_STRETCH_V
    12. D_FONT_FEAT_FF_SPACING_V
    13. D_FONT_FEAT_FF_COLOR_V
    14. D_FONT_FEAT_FF_BACKGROUND_V
    15. D_FONT_FEAT_FF_OPENTYPE_FEATURES_V
    16. D_FONT_FEAT_FF_VARIABLE_AXES_V
    17. D_FONT_FEAT_FF_SCRIPT_HINT_V
    18. D_FONT_FEAT_FF_BACKEND_HANDLES_V
2.  DFontWeight
    -----------
    1.  D_FONT_WEIGHT_THIN_V
    2.  D_FONT_WEIGHT_EXTRA_LIGHT_V
    3.  D_FONT_WEIGHT_LIGHT_V
    4.  D_FONT_WEIGHT_NORMAL_V
    5.  D_FONT_WEIGHT_MEDIUM_V
    6.  D_FONT_WEIGHT_SEMI_BOLD_V
    7.  D_FONT_WEIGHT_BOLD_V
    8.  D_FONT_WEIGHT_EXTRA_BOLD_V
    9.  D_FONT_WEIGHT_BLACK_V
    10. D_FONT_WEIGHT_EXTRA_BLACK_V
*/

#ifndef DJINTERP_TEXT_FONT_CODES_HPP
#define DJINTERP_TEXT_FONT_CODES_HPP 1


//==============================================================================
// 1.  DFontFeat
//==============================================================================
// DFontFeat's values (font.hpp, 1). Each feature is one bit; the presets that
// combine them stay in the enum, as combinations of these.

// 1.1
// D_FONT_FEAT_FF_NONE_V
//   value: no feature: a face, a size and a weight alone.
#define D_FONT_FEAT_FF_NONE_V               0

// 1.2
// D_FONT_FEAT_FF_UNDERLINE_V
//   value: an underline.
#define D_FONT_FEAT_FF_UNDERLINE_V          0x1u

// 1.3
// D_FONT_FEAT_FF_STRIKETHROUGH_V
//   value: a line through the text.
#define D_FONT_FEAT_FF_STRIKETHROUGH_V      0x2u

// 1.4
// D_FONT_FEAT_FF_OVERLINE_V
//   value: a line over the text.
#define D_FONT_FEAT_FF_OVERLINE_V           0x4u

// 1.5
// D_FONT_FEAT_FF_SMALL_CAPS_V
//   value: small capitals.
#define D_FONT_FEAT_FF_SMALL_CAPS_V         0x8u

// 1.6
// D_FONT_FEAT_FF_ALL_CAPS_V
//   value: every letter a capital.
#define D_FONT_FEAT_FF_ALL_CAPS_V           0x10u

// 1.7
// D_FONT_FEAT_FF_SUBSCRIPT_V
//   value: subscript, set below the baseline.
#define D_FONT_FEAT_FF_SUBSCRIPT_V          0x20u

// 1.8
// D_FONT_FEAT_FF_SUPERSCRIPT_V
//   value: superscript, set above the baseline.
#define D_FONT_FEAT_FF_SUPERSCRIPT_V        0x40u

// 1.9
// D_FONT_FEAT_FF_LETTER_SPACING_V
//   value: extra space between letters.
#define D_FONT_FEAT_FF_LETTER_SPACING_V     0x80u

// 1.10
// D_FONT_FEAT_FF_LINE_HEIGHT_V
//   value: a line height of its own.
#define D_FONT_FEAT_FF_LINE_HEIGHT_V        0x100u

// 1.11
// D_FONT_FEAT_FF_STRETCH_V
//   value: a width, condensed to expanded.
#define D_FONT_FEAT_FF_STRETCH_V            0x200u

// 1.12
// D_FONT_FEAT_FF_SPACING_V
//   value: word spacing.
#define D_FONT_FEAT_FF_SPACING_V            0x400u

// 1.13
// D_FONT_FEAT_FF_COLOR_V
//   value: a foreground color.
#define D_FONT_FEAT_FF_COLOR_V              0x800u

// 1.14
// D_FONT_FEAT_FF_BACKGROUND_V
//   value: a distinct background-fill color.
#define D_FONT_FEAT_FF_BACKGROUND_V         0x1000u

// 1.15
// D_FONT_FEAT_FF_OPENTYPE_FEATURES_V
//   value: a list of OpenType features, each a four-letter tag ("liga").
#define D_FONT_FEAT_FF_OPENTYPE_FEATURES_V  0x2000u

// 1.16
// D_FONT_FEAT_FF_VARIABLE_AXES_V
//   value: a variable font's axis settings (wght, wdth, slnt, ital, ...).
#define D_FONT_FEAT_FF_VARIABLE_AXES_V      0x4000u

// 1.17
// D_FONT_FEAT_FF_SCRIPT_HINT_V
//   value: a language or script tag, for choosing a shaping.
#define D_FONT_FEAT_FF_SCRIPT_HINT_V        0x8000u

// 1.18
// D_FONT_FEAT_FF_BACKEND_HANDLES_V
//   value: resolution hints for adapters: a PostScript name, a file path, a
// face index, an opaque native handle.
#define D_FONT_FEAT_FF_BACKEND_HANDLES_V    0x10000u


//==============================================================================
// 2.  DFontWeight
//==============================================================================
// DFontWeight's values (font.hpp, 2). The weights of OpenType's OS/2
// usWeightClass and of CSS's font-weight (CSS Fonts 4, 2.2), 100 to 900, and
// DirectWrite's 950.

// 2.1
// D_FONT_WEIGHT_THIN_V
//   value: Thin (OS/2 usWeightClass; CSS Fonts 4, 2.2).
#define D_FONT_WEIGHT_THIN_V         100

// 2.2
// D_FONT_WEIGHT_EXTRA_LIGHT_V
//   value: Extra Light, or Ultra Light (OS/2 usWeightClass; CSS Fonts 4, 2.2).
#define D_FONT_WEIGHT_EXTRA_LIGHT_V  200

// 2.3
// D_FONT_WEIGHT_LIGHT_V
//   value: Light (OS/2 usWeightClass; CSS Fonts 4, 2.2).
#define D_FONT_WEIGHT_LIGHT_V        300

// 2.4
// D_FONT_WEIGHT_NORMAL_V
//   value: Normal, or Regular: CSS's normal (OS/2 usWeightClass; CSS Fonts 4,
// 2.2).
#define D_FONT_WEIGHT_NORMAL_V       400

// 2.5
// D_FONT_WEIGHT_MEDIUM_V
//   value: Medium (OS/2 usWeightClass; CSS Fonts 4, 2.2).
#define D_FONT_WEIGHT_MEDIUM_V       500

// 2.6
// D_FONT_WEIGHT_SEMI_BOLD_V
//   value: Semi Bold, or Demi Bold (OS/2 usWeightClass; CSS Fonts 4, 2.2).
#define D_FONT_WEIGHT_SEMI_BOLD_V    600

// 2.7
// D_FONT_WEIGHT_BOLD_V
//   value: Bold: CSS's bold (OS/2 usWeightClass; CSS Fonts 4, 2.2).
#define D_FONT_WEIGHT_BOLD_V         700

// 2.8
// D_FONT_WEIGHT_EXTRA_BOLD_V
//   value: Extra Bold, or Ultra Bold (OS/2 usWeightClass; CSS Fonts 4, 2.2).
#define D_FONT_WEIGHT_EXTRA_BOLD_V   800

// 2.9
// D_FONT_WEIGHT_BLACK_V
//   value: Black, or Heavy (OS/2 usWeightClass; CSS Fonts 4, 2.2).
#define D_FONT_WEIGHT_BLACK_V        900

// 2.10
// D_FONT_WEIGHT_EXTRA_BLACK_V
//   value: Extra Black, DirectWrite's DWRITE_FONT_WEIGHT_EXTRA_BLACK: past
// OS/2's names, inside CSS's numeric range of 1 to 1000.
#define D_FONT_WEIGHT_EXTRA_BLACK_V  950


#endif  // DJINTERP_TEXT_FONT_CODES_HPP
