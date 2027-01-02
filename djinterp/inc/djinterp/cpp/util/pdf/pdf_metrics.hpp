/*******************************************************************************
* djinterp [utility]                                             pdf_metrics.hpp
*
* Text metrics for the standard-14 PDF fonts: glyph and string widths, fitting
* and wrapping.
*   This is the keystone of any real layout: center / right alignment,
* justification, word wrapping, and fitting text into a box all require the true
* rendered width of a string, which for proportional faces (Helvetica, Times)
* demands the actual Adobe Font Metrics rather than an average-advance
* approximation.
*
*   Data. The embedded width tables are the exact Adobe Core-14 advances
* expressed in 1000-em units, indexed by code point. The Helvetica and Times
* families are tabulated under WinAnsiEncoding (matching the /Encoding the
* foundation emits); Symbol and ZapfDingbats use their own built-in encodings.
* The Courier family is uniformly 600/1000 em and is computed rather than
* tabulated. A glyph with no entry in a face contributes 0. Adobe's notice for
* its metrics is in docs/adobe_afm_license.txt, and has to go with this file.
*
*   Width model. The rendered width of a byte at point size S is:
*     width = advance_per_1000em[code] * S / 1000
*   String width is the sum of its bytes' widths. Inputs are treated as
* single-byte (Latin-1 / WinAnsi) text, consistent with the foundation's
* WinAnsiEncoding output; multi-byte encodings are out of scope here.
*
*   Wrapping. wrap_to_width performs greedy word wrapping against a measured
* maximum width, breaking on spaces and hard-breaking any single word that
* exceeds the line on its own. It is the metric-aware counterpart to the
* character cell wrapping used by fixed-pitch layout.
*
*   Portability. C++11 minimum. Uses env.h / env_*.h via djinterp.hpp for
* version detection (D_NOEXCEPT, D_CONSTEXPR) and namespace macros. No
* third-party dependency; the tables are compile-time constant data.
*
* HOW TO USE
* ----------
*   Measure, fit or wrap a string in a face at a size:
*
*     double w = text_width(DPdfBaseFont::helvetica, 12.0, "Hello");
*     std::vector<std::string> lines =
*         wrap_to_width(DPdfBaseFont::helvetica, 12.0, text, 200.0);
*
* OPTIONS
* -------
*   The face, the size and the width, at each call.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/pdf/pdf_metrics.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  EMBEDDED WIDTH TABLES
    ---------------------
2.  GLYPH WIDTH
    -----------
3.  STRING WIDTH
    ------------
4.  FITTING & TRUNCATION
    --------------------
5.  WORD WRAPPING
    -------------
*/

#ifndef DJINTERP_UTIL_PDF_METRICS_HPP
#define DJINTERP_UTIL_PDF_METRICS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../djinterp.hpp"  // framework root
#include "./pdf.hpp"           // DPdfBaseFont


NS_DJINTERP


//==============================================================================
// 1.  EMBEDDED WIDTH TABLES
//==============================================================================

NS_INTERNAL

    // HELVETICA_WIDTHS
    //   data: WinAnsi-indexed glyph advances (per 1000 em) for
    // the helvetica standard-14 face.
    static const short HELVETICA_WIDTHS[256] =
    {
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x00
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x08
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x10
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x18
         278,  278,  355,  556,  556,  889,  667,  191,  // 0x20
         333,  333,  389,  584,  278,  333,  278,  278,  // 0x28
         556,  556,  556,  556,  556,  556,  556,  556,  // 0x30
         556,  556,  278,  278,  584,  584,  584,  556,  // 0x38
        1015,  667,  667,  722,  722,  667,  611,  778,  // 0x40
         722,  278,  500,  667,  556,  833,  722,  778,  // 0x48
         667,  778,  722,  667,  611,  722,  667,  944,  // 0x50
         667,  667,  611,  278,  278,  278,  469,  556,  // 0x58
         333,  556,  556,  500,  556,  556,  278,  556,  // 0x60
         556,  222,  222,  500,  222,  833,  556,  556,  // 0x68
         556,  556,  333,  500,  278,  556,  500,  722,  // 0x70
         500,  500,  500,  334,  260,  334,  584,  350,  // 0x78
         556,  350,  222,  556,  333, 1000,  556,  556,  // 0x80
         333, 1000,  667,  333, 1000,  350,  611,  350,  // 0x88
         350,  222,  222,  333,  333,  350,  556, 1000,  // 0x90
         333, 1000,  500,  333,  944,  350,  500,  667,  // 0x98
         278,  333,  556,  556,  556,  556,  260,  556,  // 0xA0
         333,  737,  370,  556,  584,  333,  737,  333,  // 0xA8
         400,  584,  333,  333,  333,  556,  537,  278,  // 0xB0
         333,  333,  365,  556,  834,  834,  834,  611,  // 0xB8
         667,  667,  667,  667,  667,  667, 1000,  722,  // 0xC0
         667,  667,  667,  667,  278,  278,  278,  278,  // 0xC8
         722,  722,  778,  778,  778,  778,  778,  584,  // 0xD0
         778,  722,  722,  722,  722,  667,  667,  611,  // 0xD8
         556,  556,  556,  556,  556,  556,  889,  500,  // 0xE0
         556,  556,  556,  556,  278,  278,  278,  278,  // 0xE8
         556,  556,  556,  556,  556,  556,  556,  584,  // 0xF0
         611,  556,  556,  556,  556,  500,  556,  500   // 0xF8
    };

    // HELVETICA_BOLD_WIDTHS
    //   data: WinAnsi-indexed glyph advances (per 1000 em) for
    // the helvetica bold standard-14 face.
    static const short HELVETICA_BOLD_WIDTHS[256] =
    {
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x00
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x08
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x10
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x18
         278,  333,  474,  556,  556,  889,  722,  238,  // 0x20
         333,  333,  389,  584,  278,  333,  278,  278,  // 0x28
         556,  556,  556,  556,  556,  556,  556,  556,  // 0x30
         556,  556,  333,  333,  584,  584,  584,  611,  // 0x38
         975,  722,  722,  722,  722,  667,  611,  778,  // 0x40
         722,  278,  556,  722,  611,  833,  722,  778,  // 0x48
         667,  778,  722,  667,  611,  722,  667,  944,  // 0x50
         667,  667,  611,  333,  278,  333,  584,  556,  // 0x58
         333,  556,  611,  556,  611,  556,  333,  611,  // 0x60
         611,  278,  278,  556,  278,  889,  611,  611,  // 0x68
         611,  611,  389,  556,  333,  611,  556,  778,  // 0x70
         556,  556,  500,  389,  280,  389,  584,  350,  // 0x78
         556,  350,  278,  556,  500, 1000,  556,  556,  // 0x80
         333, 1000,  667,  333, 1000,  350,  611,  350,  // 0x88
         350,  278,  278,  500,  500,  350,  556, 1000,  // 0x90
         333, 1000,  556,  333,  944,  350,  500,  667,  // 0x98
         278,  333,  556,  556,  556,  556,  280,  556,  // 0xA0
         333,  737,  370,  556,  584,  333,  737,  333,  // 0xA8
         400,  584,  333,  333,  333,  611,  556,  278,  // 0xB0
         333,  333,  365,  556,  834,  834,  834,  611,  // 0xB8
         722,  722,  722,  722,  722,  722, 1000,  722,  // 0xC0
         667,  667,  667,  667,  278,  278,  278,  278,  // 0xC8
         722,  722,  778,  778,  778,  778,  778,  584,  // 0xD0
         778,  722,  722,  722,  722,  667,  667,  611,  // 0xD8
         556,  556,  556,  556,  556,  556,  889,  556,  // 0xE0
         556,  556,  556,  556,  278,  278,  278,  278,  // 0xE8
         611,  611,  611,  611,  611,  611,  611,  584,  // 0xF0
         611,  611,  611,  611,  611,  556,  611,  556   // 0xF8
    };

    // HELVETICA_OBLIQUE_WIDTHS
    //   data: WinAnsi-indexed glyph advances (per 1000 em) for
    // the helvetica oblique standard-14 face.
    static const short HELVETICA_OBLIQUE_WIDTHS[256] =
    {
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x00
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x08
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x10
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x18
         278,  278,  355,  556,  556,  889,  667,  191,  // 0x20
         333,  333,  389,  584,  278,  333,  278,  278,  // 0x28
         556,  556,  556,  556,  556,  556,  556,  556,  // 0x30
         556,  556,  278,  278,  584,  584,  584,  556,  // 0x38
        1015,  667,  667,  722,  722,  667,  611,  778,  // 0x40
         722,  278,  500,  667,  556,  833,  722,  778,  // 0x48
         667,  778,  722,  667,  611,  722,  667,  944,  // 0x50
         667,  667,  611,  278,  278,  278,  469,  556,  // 0x58
         333,  556,  556,  500,  556,  556,  278,  556,  // 0x60
         556,  222,  222,  500,  222,  833,  556,  556,  // 0x68
         556,  556,  333,  500,  278,  556,  500,  722,  // 0x70
         500,  500,  500,  334,  260,  334,  584,  350,  // 0x78
         556,  350,  222,  556,  333, 1000,  556,  556,  // 0x80
         333, 1000,  667,  333, 1000,  350,  611,  350,  // 0x88
         350,  222,  222,  333,  333,  350,  556, 1000,  // 0x90
         333, 1000,  500,  333,  944,  350,  500,  667,  // 0x98
         278,  333,  556,  556,  556,  556,  260,  556,  // 0xA0
         333,  737,  370,  556,  584,  333,  737,  333,  // 0xA8
         400,  584,  333,  333,  333,  556,  537,  278,  // 0xB0
         333,  333,  365,  556,  834,  834,  834,  611,  // 0xB8
         667,  667,  667,  667,  667,  667, 1000,  722,  // 0xC0
         667,  667,  667,  667,  278,  278,  278,  278,  // 0xC8
         722,  722,  778,  778,  778,  778,  778,  584,  // 0xD0
         778,  722,  722,  722,  722,  667,  667,  611,  // 0xD8
         556,  556,  556,  556,  556,  556,  889,  500,  // 0xE0
         556,  556,  556,  556,  278,  278,  278,  278,  // 0xE8
         556,  556,  556,  556,  556,  556,  556,  584,  // 0xF0
         611,  556,  556,  556,  556,  500,  556,  500   // 0xF8
    };

    // HELVETICA_BOLD_OBLIQUE_WIDTHS
    //   data: WinAnsi-indexed glyph advances (per 1000 em) for
    // the helvetica bold oblique standard-14 face.
    static const short HELVETICA_BOLD_OBLIQUE_WIDTHS[256] =
    {
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x00
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x08
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x10
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x18
         278,  333,  474,  556,  556,  889,  722,  238,  // 0x20
         333,  333,  389,  584,  278,  333,  278,  278,  // 0x28
         556,  556,  556,  556,  556,  556,  556,  556,  // 0x30
         556,  556,  333,  333,  584,  584,  584,  611,  // 0x38
         975,  722,  722,  722,  722,  667,  611,  778,  // 0x40
         722,  278,  556,  722,  611,  833,  722,  778,  // 0x48
         667,  778,  722,  667,  611,  722,  667,  944,  // 0x50
         667,  667,  611,  333,  278,  333,  584,  556,  // 0x58
         333,  556,  611,  556,  611,  556,  333,  611,  // 0x60
         611,  278,  278,  556,  278,  889,  611,  611,  // 0x68
         611,  611,  389,  556,  333,  611,  556,  778,  // 0x70
         556,  556,  500,  389,  280,  389,  584,  350,  // 0x78
         556,  350,  278,  556,  500, 1000,  556,  556,  // 0x80
         333, 1000,  667,  333, 1000,  350,  611,  350,  // 0x88
         350,  278,  278,  500,  500,  350,  556, 1000,  // 0x90
         333, 1000,  556,  333,  944,  350,  500,  667,  // 0x98
         278,  333,  556,  556,  556,  556,  280,  556,  // 0xA0
         333,  737,  370,  556,  584,  333,  737,  333,  // 0xA8
         400,  584,  333,  333,  333,  611,  556,  278,  // 0xB0
         333,  333,  365,  556,  834,  834,  834,  611,  // 0xB8
         722,  722,  722,  722,  722,  722, 1000,  722,  // 0xC0
         667,  667,  667,  667,  278,  278,  278,  278,  // 0xC8
         722,  722,  778,  778,  778,  778,  778,  584,  // 0xD0
         778,  722,  722,  722,  722,  667,  667,  611,  // 0xD8
         556,  556,  556,  556,  556,  556,  889,  556,  // 0xE0
         556,  556,  556,  556,  278,  278,  278,  278,  // 0xE8
         611,  611,  611,  611,  611,  611,  611,  584,  // 0xF0
         611,  611,  611,  611,  611,  556,  611,  556   // 0xF8
    };

    // TIMES_ROMAN_WIDTHS
    //   data: WinAnsi-indexed glyph advances (per 1000 em) for
    // the times roman standard-14 face.
    static const short TIMES_ROMAN_WIDTHS[256] =
    {
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x00
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x08
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x10
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x18
         250,  333,  408,  500,  500,  833,  778,  180,  // 0x20
         333,  333,  500,  564,  250,  333,  250,  278,  // 0x28
         500,  500,  500,  500,  500,  500,  500,  500,  // 0x30
         500,  500,  278,  278,  564,  564,  564,  444,  // 0x38
         921,  722,  667,  667,  722,  611,  556,  722,  // 0x40
         722,  333,  389,  722,  611,  889,  722,  722,  // 0x48
         556,  722,  667,  556,  611,  722,  722,  944,  // 0x50
         722,  722,  611,  333,  278,  333,  469,  500,  // 0x58
         333,  444,  500,  444,  500,  444,  333,  500,  // 0x60
         500,  278,  278,  500,  278,  778,  500,  500,  // 0x68
         500,  500,  333,  389,  278,  500,  500,  722,  // 0x70
         500,  500,  444,  480,  200,  480,  541,  350,  // 0x78
         500,  350,  333,  500,  444, 1000,  500,  500,  // 0x80
         333, 1000,  556,  333,  889,  350,  611,  350,  // 0x88
         350,  333,  333,  444,  444,  350,  500, 1000,  // 0x90
         333,  980,  389,  333,  722,  350,  444,  722,  // 0x98
         250,  333,  500,  500,  500,  500,  200,  500,  // 0xA0
         333,  760,  276,  500,  564,  333,  760,  333,  // 0xA8
         400,  564,  300,  300,  333,  500,  453,  250,  // 0xB0
         333,  300,  310,  500,  750,  750,  750,  444,  // 0xB8
         722,  722,  722,  722,  722,  722,  889,  667,  // 0xC0
         611,  611,  611,  611,  333,  333,  333,  333,  // 0xC8
         722,  722,  722,  722,  722,  722,  722,  564,  // 0xD0
         722,  722,  722,  722,  722,  722,  556,  500,  // 0xD8
         444,  444,  444,  444,  444,  444,  667,  444,  // 0xE0
         444,  444,  444,  444,  278,  278,  278,  278,  // 0xE8
         500,  500,  500,  500,  500,  500,  500,  564,  // 0xF0
         500,  500,  500,  500,  500,  500,  500,  500   // 0xF8
    };

    // TIMES_BOLD_WIDTHS
    //   data: WinAnsi-indexed glyph advances (per 1000 em) for
    // the times bold standard-14 face.
    static const short TIMES_BOLD_WIDTHS[256] =
    {
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x00
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x08
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x10
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x18
         250,  333,  555,  500,  500, 1000,  833,  278,  // 0x20
         333,  333,  500,  570,  250,  333,  250,  278,  // 0x28
         500,  500,  500,  500,  500,  500,  500,  500,  // 0x30
         500,  500,  333,  333,  570,  570,  570,  500,  // 0x38
         930,  722,  667,  722,  722,  667,  611,  778,  // 0x40
         778,  389,  500,  778,  667,  944,  722,  778,  // 0x48
         611,  778,  722,  556,  667,  722,  722, 1000,  // 0x50
         722,  722,  667,  333,  278,  333,  581,  500,  // 0x58
         333,  500,  556,  444,  556,  444,  333,  500,  // 0x60
         556,  278,  333,  556,  278,  833,  556,  500,  // 0x68
         556,  556,  444,  389,  333,  556,  500,  722,  // 0x70
         500,  500,  444,  394,  220,  394,  520,  350,  // 0x78
         500,  350,  333,  500,  500, 1000,  500,  500,  // 0x80
         333, 1000,  556,  333, 1000,  350,  667,  350,  // 0x88
         350,  333,  333,  500,  500,  350,  500, 1000,  // 0x90
         333, 1000,  389,  333,  722,  350,  444,  722,  // 0x98
         250,  333,  500,  500,  500,  500,  220,  500,  // 0xA0
         333,  747,  300,  500,  570,  333,  747,  333,  // 0xA8
         400,  570,  300,  300,  333,  556,  540,  250,  // 0xB0
         333,  300,  330,  500,  750,  750,  750,  500,  // 0xB8
         722,  722,  722,  722,  722,  722, 1000,  722,  // 0xC0
         667,  667,  667,  667,  389,  389,  389,  389,  // 0xC8
         722,  722,  778,  778,  778,  778,  778,  570,  // 0xD0
         778,  722,  722,  722,  722,  722,  611,  556,  // 0xD8
         500,  500,  500,  500,  500,  500,  722,  444,  // 0xE0
         444,  444,  444,  444,  278,  278,  278,  278,  // 0xE8
         500,  556,  500,  500,  500,  500,  500,  570,  // 0xF0
         500,  556,  556,  556,  556,  500,  556,  500   // 0xF8
    };

    // TIMES_ITALIC_WIDTHS
    //   data: WinAnsi-indexed glyph advances (per 1000 em) for
    // the times italic standard-14 face.
    static const short TIMES_ITALIC_WIDTHS[256] =
    {
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x00
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x08
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x10
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x18
         250,  333,  420,  500,  500,  833,  778,  214,  // 0x20
         333,  333,  500,  675,  250,  333,  250,  278,  // 0x28
         500,  500,  500,  500,  500,  500,  500,  500,  // 0x30
         500,  500,  333,  333,  675,  675,  675,  500,  // 0x38
         920,  611,  611,  667,  722,  611,  611,  722,  // 0x40
         722,  333,  444,  667,  556,  833,  667,  722,  // 0x48
         611,  722,  611,  500,  556,  722,  611,  833,  // 0x50
         611,  556,  556,  389,  278,  389,  422,  500,  // 0x58
         333,  500,  500,  444,  500,  444,  278,  500,  // 0x60
         500,  278,  278,  444,  278,  722,  500,  500,  // 0x68
         500,  500,  389,  389,  278,  500,  444,  667,  // 0x70
         444,  444,  389,  400,  275,  400,  541,  350,  // 0x78
         500,  350,  333,  500,  556,  889,  500,  500,  // 0x80
         333, 1000,  500,  333,  944,  350,  556,  350,  // 0x88
         350,  333,  333,  556,  556,  350,  500,  889,  // 0x90
         333,  980,  389,  333,  667,  350,  389,  556,  // 0x98
         250,  389,  500,  500,  500,  500,  275,  500,  // 0xA0
         333,  760,  276,  500,  675,  333,  760,  333,  // 0xA8
         400,  675,  300,  300,  333,  500,  523,  250,  // 0xB0
         333,  300,  310,  500,  750,  750,  750,  500,  // 0xB8
         611,  611,  611,  611,  611,  611,  889,  667,  // 0xC0
         611,  611,  611,  611,  333,  333,  333,  333,  // 0xC8
         722,  667,  722,  722,  722,  722,  722,  675,  // 0xD0
         722,  722,  722,  722,  722,  556,  611,  500,  // 0xD8
         500,  500,  500,  500,  500,  500,  667,  444,  // 0xE0
         444,  444,  444,  444,  278,  278,  278,  278,  // 0xE8
         500,  500,  500,  500,  500,  500,  500,  675,  // 0xF0
         500,  500,  500,  500,  500,  444,  500,  444   // 0xF8
    };

    // TIMES_BOLD_ITALIC_WIDTHS
    //   data: WinAnsi-indexed glyph advances (per 1000 em) for
    // the times bold italic standard-14 face.
    static const short TIMES_BOLD_ITALIC_WIDTHS[256] =
    {
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x00
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x08
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x10
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x18
         250,  389,  555,  500,  500,  833,  778,  278,  // 0x20
         333,  333,  500,  570,  250,  333,  250,  278,  // 0x28
         500,  500,  500,  500,  500,  500,  500,  500,  // 0x30
         500,  500,  333,  333,  570,  570,  570,  500,  // 0x38
         832,  667,  667,  667,  722,  667,  667,  722,  // 0x40
         778,  389,  500,  667,  611,  889,  722,  722,  // 0x48
         611,  722,  667,  556,  611,  722,  667,  889,  // 0x50
         667,  611,  611,  333,  278,  333,  570,  500,  // 0x58
         333,  500,  500,  444,  500,  444,  333,  500,  // 0x60
         556,  278,  278,  500,  278,  778,  556,  500,  // 0x68
         500,  500,  389,  389,  278,  556,  444,  667,  // 0x70
         500,  444,  389,  348,  220,  348,  570,  350,  // 0x78
         500,  350,  333,  500,  500, 1000,  500,  500,  // 0x80
         333, 1000,  556,  333,  944,  350,  611,  350,  // 0x88
         350,  333,  333,  500,  500,  350,  500, 1000,  // 0x90
         333, 1000,  389,  333,  722,  350,  389,  611,  // 0x98
         250,  389,  500,  500,  500,  500,  220,  500,  // 0xA0
         333,  747,  266,  500,  606,  333,  747,  333,  // 0xA8
         400,  570,  300,  300,  333,  576,  500,  250,  // 0xB0
         333,  300,  300,  500,  750,  750,  750,  500,  // 0xB8
         667,  667,  667,  667,  667,  667,  944,  667,  // 0xC0
         667,  667,  667,  667,  389,  389,  389,  389,  // 0xC8
         722,  722,  722,  722,  722,  722,  722,  570,  // 0xD0
         722,  722,  722,  722,  722,  611,  611,  500,  // 0xD8
         500,  500,  500,  500,  500,  500,  722,  444,  // 0xE0
         444,  444,  444,  444,  278,  278,  278,  278,  // 0xE8
         500,  556,  500,  500,  500,  500,  500,  570,  // 0xF0
         500,  556,  556,  556,  556,  444,  500,  444   // 0xF8
    };

    // SYMBOL_WIDTHS
    //   data: WinAnsi-indexed glyph advances (per 1000 em) for
    // the symbol standard-14 face.
    static const short SYMBOL_WIDTHS[256] =
    {
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x00
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x08
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x10
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x18
         250,  333,  713,  500,  549,  833,  778,  439,  // 0x20
         333,  333,  500,  549,  250,  549,  250,  278,  // 0x28
         500,  500,  500,  500,  500,  500,  500,  500,  // 0x30
         500,  500,  278,  278,  549,  549,  549,  444,  // 0x38
         549,  722,  667,  722,  612,  611,  763,  603,  // 0x40
         722,  333,  631,  722,  686,  889,  722,  722,  // 0x48
         768,  741,  556,  592,  611,  690,  439,  768,  // 0x50
         645,  795,  611,  333,  863,  333,  658,  500,  // 0x58
         500,  631,  549,  549,  494,  439,  521,  411,  // 0x60
         603,  329,  603,  549,  549,  576,  521,  549,  // 0x68
         549,  521,  549,  603,  439,  576,  713,  686,  // 0x70
         493,  686,  494,  480,  200,  480,  549,    0,  // 0x78
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x80
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x88
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x90
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x98
         750,  620,  247,  549,  167,  713,  500,  753,  // 0xA0
         753,  753,  753, 1042,  987,  603,  987,  603,  // 0xA8
         400,  549,  411,  549,  549,  713,  494,  460,  // 0xB0
         549,  549,  549,  549, 1000,  603, 1000,  658,  // 0xB8
         823,  686,  795,  987,  768,  768,  823,  768,  // 0xC0
         768,  713,  713,  713,  713,  713,  713,  713,  // 0xC8
         768,  713,  790,  790,  890,  823,  549,  250,  // 0xD0
         713,  603,  603, 1042,  987,  603,  987,  603,  // 0xD8
         494,  329,  790,  790,  786,  713,  384,  384,  // 0xE0
         384,  384,  384,  384,  494,  494,  494,  494,  // 0xE8
           0,  329,  274,  686,  686,  686,  384,  384,  // 0xF0
         384,  384,  384,  384,  494,  494,  494,    0   // 0xF8
    };

    // ZAPF_DINGBATS_WIDTHS
    //   data: WinAnsi-indexed glyph advances (per 1000 em) for
    // the zapf dingbats standard-14 face.
    static const short ZAPF_DINGBATS_WIDTHS[256] =
    {
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x00
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x08
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x10
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x18
         278,  974,  961,  974,  980,  719,  789,  790,  // 0x20
         791,  690,  960,  939,  549,  855,  911,  933,  // 0x28
         911,  945,  974,  755,  846,  762,  761,  571,  // 0x30
         677,  763,  760,  759,  754,  494,  552,  537,  // 0x38
         577,  692,  786,  788,  788,  790,  793,  794,  // 0x40
         816,  823,  789,  841,  823,  833,  816,  831,  // 0x48
         923,  744,  723,  749,  790,  792,  695,  776,  // 0x50
         768,  792,  759,  707,  708,  682,  701,  826,  // 0x58
         815,  789,  789,  707,  687,  696,  689,  786,  // 0x60
         787,  713,  791,  785,  791,  873,  761,  762,  // 0x68
         762,  759,  759,  892,  892,  788,  784,  438,  // 0x70
         138,  277,  415,  392,  392,  668,  668,    0,  // 0x78
         390,  390,  317,  317,  276,  276,  509,  509,  // 0x80
         410,  410,  234,  234,  334,  334,    0,    0,  // 0x88
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x90
           0,    0,    0,    0,    0,    0,    0,    0,  // 0x98
           0,  732,  544,  544,  910,  667,  760,  760,  // 0xA0
         776,  595,  694,  626,  788,  788,  788,  788,  // 0xA8
         788,  788,  788,  788,  788,  788,  788,  788,  // 0xB0
         788,  788,  788,  788,  788,  788,  788,  788,  // 0xB8
         788,  788,  788,  788,  788,  788,  788,  788,  // 0xC0
         788,  788,  788,  788,  788,  788,  788,  788,  // 0xC8
         788,  788,  788,  788,  894,  838, 1016,  458,  // 0xD0
         748,  924,  748,  918,  927,  928,  928,  834,  // 0xD8
         873,  828,  924,  924,  917,  930,  931,  463,  // 0xE0
         883,  836,  836,  867,  867,  696,  696,  874,  // 0xE8
           0,  874,  760,  946,  771,  865,  771,  888,  // 0xF0
         967,  888,  831,  873,  927,  970,  918,    0   // 0xF8
    };

    /**
     * @brief Gives a Courier glyph's advance, computed rather than tabulated,
     *        as Courier is 600/1000 em for every glyph.
     *
     * @param[in] _code  the code point.
     * @return 600, or 0 for the control range below 0x20.
     */
    inline
    short
    courier_width(
        unsigned char _code
    ) D_NOEXCEPT
    {
        // control range (< 0x20) has no printable glyph
        if (_code < 0x20)
        {
            return 0;
        }

        return 600;
    }

    /**
     * @brief Gives a proportional standard-14 font's 256-entry width table.
     *
     * @param[in] _font  the font.
     * @return the table, or nullptr for Courier, whose widths are computed, or
     *         a face not recognized.
     */
    inline
    const short*
    width_table_for(
        DPdfBaseFont _font
    ) D_NOEXCEPT
    {
        switch (_font)
        {
            case DPdfBaseFont::helvetica:
            {
                return HELVETICA_WIDTHS;
            }
            case DPdfBaseFont::helvetica_bold:
            {
                return HELVETICA_BOLD_WIDTHS;
            }
            case DPdfBaseFont::helvetica_oblique:
            {
                return HELVETICA_OBLIQUE_WIDTHS;
            }
            case DPdfBaseFont::helvetica_bold_oblique:
            {
                return HELVETICA_BOLD_OBLIQUE_WIDTHS;
            }
            case DPdfBaseFont::times_roman:
            {
                return TIMES_ROMAN_WIDTHS;
            }
            case DPdfBaseFont::times_bold:
            {
                return TIMES_BOLD_WIDTHS;
            }
            case DPdfBaseFont::times_italic:
            {
                return TIMES_ITALIC_WIDTHS;
            }
            case DPdfBaseFont::times_bold_italic:
            {
                return TIMES_BOLD_ITALIC_WIDTHS;
            }
            case DPdfBaseFont::symbol:
            {
                return SYMBOL_WIDTHS;
            }
            case DPdfBaseFont::zapf_dingbats:
            {
                return ZAPF_DINGBATS_WIDTHS;
            }
            default:
            {
                return D_NULLPTR;
            }
        }
    }

NS_END  // internal


//==============================================================================
// 2.  GLYPH WIDTH
//==============================================================================

/**
 * @brief Gives a byte's advance in 1000-em units; exact for every standard-14
 *        face.
 *
 * @param[in] _font  the font.
 * @param[in] _code  the code point: WinAnsi, or the face's own for Symbol and
 *                   ZapfDingbats.
 * @return the advance, or 0 for a code point the face does not define.
 */
inline
int
glyph_advance_em(
    DPdfBaseFont  _font,
    unsigned char _code
) D_NOEXCEPT
{
    const short* table = internal::width_table_for(_font);

    // Courier (and any unrecognized face) is monospaced at 600 em
    if (!table)
    {
        return internal::courier_width(_code);
    }

    return static_cast<int>(table[_code]);
}

/**
 * @brief Gives a byte's rendered width.
 *
 * @param[in] _font  the font.
 * @param[in] _size  the size, in points.
 * @param[in] _code  the code point.
 * @return the advance, in points.
 */
inline
DPdfUnit
glyph_width(
    DPdfBaseFont  _font,
    DPdfUnit      _size,
    unsigned char _code
) D_NOEXCEPT
{
    return ( static_cast<DPdfUnit>(glyph_advance_em(_font,
                                                    _code)) *
             _size / 1000.0 );
}


//==============================================================================
// 3.  STRING WIDTH
//==============================================================================

/**
 * @brief Gives a string's rendered width, each byte a single-byte WinAnsi or
 *        face-native code point.
 *
 * @param[in] _font  the font.
 * @param[in] _size  the size, in points.
 * @param[in] _text  the string.
 * @return the summed advance, in points.
 */
inline
DPdfUnit
text_width(
    DPdfBaseFont       _font,
    DPdfUnit           _size,
    const std::string& _text
) D_NOEXCEPT
{
    const short* table = internal::width_table_for(_font);
    long         total = 0;

    // sum per-glyph advances in em units, then scale once
    for (std::size_t i = 0; i < _text.size(); ++i)
    {
        unsigned char c = static_cast<unsigned char>(_text[i]);

        if (table)
        {
            total += static_cast<long>(table[c]);
        }
        else
        {
            total += static_cast<long>(internal::courier_width(c));
        }
    }

    return ( static_cast<DPdfUnit>(total) * _size / 1000.0 );
}

/**
 * @brief Gives a string's rendered width at a font's own size.
 *
 * @param[in] _font  the font.
 * @param[in] _text  the string.
 * @return the summed advance, in points.
 */
inline
DPdfUnit
text_width(
    const DPdfFont&    _font,
    const std::string& _text
) D_NOEXCEPT
{
    return text_width(_font.family,
                      _font.size,
                      _text);
}


//==============================================================================
// 4.  FITTING & TRUNCATION
//==============================================================================

/**
 * @brief Counts the leading bytes of a string whose summed width does not pass
 *        a width.
 * @note The advances are summed as integers and scaled once, as text_width
 *       sums them, so a string text_width says fits fits here byte by byte
 *       too; C's d_pdf_fit_char_count sums the same way, and the two agree.
 *
 * @param[in] _font       the font.
 * @param[in] _size       the size, in points.
 * @param[in] _text       the string.
 * @param[in] _max_width  the width available, in points.
 * @return the count, 0 to the string's size.
 */
inline
std::size_t
fit_char_count(
    DPdfBaseFont       _font,
    DPdfUnit           _size,
    const std::string& _text,
    DPdfUnit           _max_width
) D_NOEXCEPT
{
    const short* table = internal::width_table_for(_font);
    long         total = 0;

    // accumulate until the next glyph would overflow the budget
    for (std::size_t i = 0; i < _text.size(); ++i)
    {
        unsigned char c    = static_cast<unsigned char>(_text[i]);
        long          next = total + ((table)
                                          ? static_cast<long>(table[c])
                                          : static_cast<long>(
                                                internal::courier_width(c)));

        if ((static_cast<DPdfUnit>(next) * _size / 1000.0) > _max_width)
        {
            return i;
        }

        total = next;
    }

    return _text.size();
}

/**
 * @brief Fits a string to a width, cutting it with an ellipsis ("...") if it is
 *        too wide.
 *
 * @param[in] _font       the font.
 * @param[in] _size       the size, in points.
 * @param[in] _text       the string.
 * @param[in] _max_width  the width available, in points.
 * @return the string as it is if it fits; else its longest prefix that fits
 *         with the ellipsis; "" if not even the ellipsis fits.
 */
inline
std::string
truncate_ellipsis(
    DPdfBaseFont       _font,
    DPdfUnit           _size,
    const std::string& _text,
    DPdfUnit           _max_width
)
{
    // whole string already fits - nothing to do
    if (text_width(_font,
                   _size,
                   _text) <= _max_width)
    {
        return _text;
    }

    std::string  ellipsis = "...";
    DPdfUnit     ell_w    = text_width(_font,
                                       _size,
                                       ellipsis);

    // not even room for the ellipsis itself
    if (ell_w > _max_width)
    {
        return std::string();
    }

    std::size_t fit = fit_char_count(_font,
                                     _size,
                                     _text,
                                     (_max_width - ell_w));

    return (_text.substr(0,
                         fit) + ellipsis);
}


//==============================================================================
// 5.  WORD WRAPPING
//==============================================================================

NS_INTERNAL

    /**
     * @brief Appends a word to the lines as prefixes that each fit a width; a
     *        glyph wider than the line takes a line alone, so the loop always
     *        moves on.
     *
     * @param[in]     _font       the font.
     * @param[in]     _size       the size, in points.
     * @param[in]     _word       the word.
     * @param[in]     _max_width  the line's width, in points.
     * @param[in,out] _lines      the lines.
     */
    inline
    void
    hard_break_helper(
        DPdfBaseFont              _font,
        DPdfUnit                  _size,
        const std::string&        _word,
        DPdfUnit                  _max_width,
        std::vector<std::string>& _lines
    )
    {
        std::string rest = _word;

        // peel off prefixes that fit until the word is consumed
        while (!rest.empty())
        {
            std::size_t fit = fit_char_count(_font,
                                             _size,
                                             rest,
                                             _max_width);

            if (fit == 0)
            {
                // a single glyph wider than the line: emit it alone
                fit = 1;
            }

            _lines.push_back(rest.substr(0,
                                         fit));
            rest.erase(0,
                       fit);
        }

        return;
    }

    /**
     * @brief Puts a word on the line being filled, or, where it does not fit
     *        there, ends the line and begins the next with it; a word wider
     *        than a line is broken over lines of its own.
     *
     * @param[in]     _font       the font.
     * @param[in]     _size       the size, in points.
     * @param[in]     _word       the word.
     * @param[in]     _max_width  the line's width, in points.
     * @param[in,out] _line       the line being filled.
     * @param[in,out] _lines      the lines ended.
     */
    inline
    void
    place_word_helper(
        DPdfBaseFont              _font,
        DPdfUnit                  _size,
        const std::string&        _word,
        DPdfUnit                  _max_width,
        std::string&              _line,
        std::vector<std::string>& _lines
    )
    {
        // a word that cannot fit on a line by itself is hard-broken
        if (text_width(_font,
                       _size,
                       _word) > _max_width)
        {
            // flush whatever is queued before hard-breaking
            if (!_line.empty())
            {
                _lines.push_back(_line);
                _line.clear();
            }

            hard_break_helper(_font,
                              _size,
                              _word,
                              _max_width,
                              _lines);

            return;
        }

        // candidate line is the queued text plus this word
        const std::string candidate =
            (_line.empty()) ? _word : (_line + " " + _word);

        // it does not fit: flush the line and start anew
        if (text_width(_font,
                       _size,
                       candidate) > _max_width)
        {
            _lines.push_back(_line);
            _line = _word;
        }
        else
        {
            _line = candidate;
        }

        return;
    }

NS_END  // internal

/**
 * @brief Wraps text greedily to lines no wider than a width.
 *
 * @note Words split on ASCII spaces; a word longer than the line breaks at the
 *       widest character boundary that fits, and a newline in the text forces a
 *       break.
 *
 * @param[in] _font       the font.
 * @param[in] _size       the size, in points.
 * @param[in] _text       the text.
 * @param[in] _max_width  the line's width, in points.
 * @return the lines, in order; blank text gives one empty line.
 */
inline
std::vector<std::string>
wrap_to_width(
    DPdfBaseFont       _font,
    DPdfUnit           _size,
    const std::string& _text,
    DPdfUnit           _max_width
)
{
    std::vector<std::string> lines;

    std::size_t pos   = 0;
    std::string line;

    // outer loop walks the text one whitespace-delimited token at a
    // time, honoring embedded newlines as forced breaks
    while (pos <= _text.size())
    {
        // find the next break: a space, a newline, or end of string
        std::size_t sp = _text.find(' ',
                                    pos);
        std::size_t nl = _text.find('\n',
                                    pos);
        std::size_t br = sp;

        if ( (nl != std::string::npos) &&
             ( (br == std::string::npos) ||
               (nl < br) ) )
        {
            br = nl;
        }

        std::size_t end =
            (br == std::string::npos) ? _text.size() : br;
        std::string word = _text.substr(pos,
                                        end - pos);

        internal::place_word_helper(_font,
                                    _size,
                                    word,
                                    _max_width,
                                    line,
                                    lines);

        // a newline break flushes the current line immediately
        if ( (br == nl) &&
             (nl != std::string::npos) )
        {
            lines.push_back(line);
            line.clear();
        }

        // advance past the break character (or finish)
        if (end == _text.size())
        {
            break;
        }

        pos = end + 1;
    }

    // emit the trailing line; guarantee at least one line out
    if (!line.empty())
    {
        lines.push_back(line);
    }

    if (lines.empty())
    {
        lines.push_back(std::string());
    }

    return lines;
}

/**
 * @brief Wraps text greedily to lines no wider than a width, at a font's own
 *        size.
 *
 * @param[in] _font       the font.
 * @param[in] _text       the text.
 * @param[in] _max_width  the line's width, in points.
 * @return the lines, in order.
 */
inline
std::vector<std::string>
wrap_to_width(
    const DPdfFont&    _font,
    const std::string& _text,
    DPdfUnit           _max_width
)
{
    return wrap_to_width(_font.family,
                         _font.size,
                         _text,
                         _max_width);
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_PDF_METRICS_HPP
