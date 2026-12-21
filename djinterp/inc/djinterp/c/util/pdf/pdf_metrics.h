/*******************************************************************************
* djinterp [utility]                                               pdf_metrics.h
*
* Glyph and string width measurement for the standard-14 PDF fonts.
*   This is the keystone of any real layout: centre and right alignment,
* justification, word wrapping and fitting text into a box all reduce to the
* true rendered width of a string, which for proportional faces demands the
* actual Adobe Font Metrics rather than an average-advance approximation.
*
*   The width model. The rendered width of a byte at point size S is
* advance_per_1000em[code] * S / 1000, and a string's width is the sum of its
* bytes'. Inputs are single-byte (Latin-1 / WinAnsi) text, matching the
* /Encoding the foundation emits; multi-byte encodings are out of scope.
*   Advances are integer and exact; only the point-size scaling is real-valued.
* The sum is taken in integer and scaled once. The C++ side's fitting once
* scaled each glyph and summed reals, so the two could cut a long word one byte
* apart; it now sums as this does, and the canvases' parity suite holds the two
* tiers to one file.
*
*   The tables were extracted mechanically, not retyped. 2,560 tabulated
* advances across ten faces is a transcription surface with no natural detector:
* one wrong digit produces widths correct for every string not containing that
* glyph. They were pulled from pdf_metrics.hpp by a script asserting 256 values
* per face, and the differential compares all 3,584 cells - fourteen faces, ten
* tabulated and four computed - rather than sampling.
*
*   Courier is computed, not tabulated, but not unconditional: the control range
* below 0x20 has no printable glyph and contributes 0, exactly as every
* tabulated face does. The first port returned 600 there, on the reading that
* Courier is "uniformly 600/1000 em" - true of every printable code and false of
* thirty-two others. The differential caught it as 128 divergent cells.
*   An unrecognised face falls to the same path, so a garbage enum measures as
* Courier rather than trapping. That is deliberate on both sides - a metrics
* call is on the layout hot path and has no error channel.
*
*   The face enum is not declared here. It belongs to pdf_primitives.h, which
* this header includes. It was declared in both once; two enums describing one
* set of faces agree until somebody adds a face to one, and the drift is silent
* because both compile.
*
* HOW TO USE
* ----------
*   Measure text set in a standard face with d_pdf_text_width, or
* d_pdf_text_width_z for a C string; fit it to a width with d_pdf_fit_char_count
* or d_pdf_truncate_ellipsis; break it into lines with d_pdf_wrap_to_width,
* which gives spans over the text.
*
* OPTIONS
* -------
*   Each call's face and size, and the width it fits to.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/pdf/pdf_metrics.h
* link(s):   ch-pdf.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.09
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TABLES
    ------
2.  GLYPH ADVANCE
    -------------
3.  STRING WIDTH
    ------------
4.  FITTING AND TRUNCATION
    ----------------------
5.  WORD WRAPPING
    -------------
*/

#ifndef DJINTERP_C_UTIL_PDF_METRICS_H
#define DJINTERP_C_UTIL_PDF_METRICS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN

// D_PDF_COURIER_ADVANCE
//   constant: the advance of every printable Courier glyph, per 1000 em. Named
// rather than written as a literal in three places, because the three must
// agree and a literal gives no way to say so.
#define D_PDF_COURIER_ADVANCE  600

// dj_pdf_wrap_line
//   type: one produced line, as a borrowed span into the input. Spans rather
// than copies, because wrapping a paragraph would otherwise allocate one string
// per line in a tier that promises no allocation. The spans point into the
// caller's text and are invalidated by anything that moves it.
struct dj_pdf_wrap_line
{
    const char* begin;
    size_t      length;
};


//==============================================================================
// 1.  TABLES
//==============================================================================

/**
 * @brief A standard face's advance widths.
 *
 * @param[in] _font  the face, an enum dj_pdf_base_font value.
 * @return the face's 256 widths, in per-mille-em, indexed by byte; NULL for the
 *         Courier faces, which are all one width, and for an unknown face.
 */
const short*
d_pdf_width_table_for(
    int32_t _font
);


//==============================================================================
// 2.  GLYPH ADVANCE
//==============================================================================

/**
 * @brief A glyph's advance, in thousandths of an em.
 *
 * @param[in] _font  the face, an enum dj_pdf_base_font value.
 * @param[in] _code  the byte, 0 to 255.
 * @return the advance; 0 for a code outside 0 to 255.
 */
int32_t
d_pdf_glyph_advance_em(
    int32_t _font,
    int32_t _code
);

/**
 * @brief A glyph's advance at a size.
 *
 * @param[in] _font  the face, an enum dj_pdf_base_font value.
 * @param[in] _code  the byte, 0 to 255.
 * @param[in] _size  the font size, in points.
 * @return the advance, in points.
 */
double
d_pdf_glyph_width(
    int32_t _font,
    int32_t _code,
    double  _size
);


//==============================================================================
// 3.  STRING WIDTH
//==============================================================================

/**
 * @brief The width of text set in a face at a size.
 *
 * @param[in] _font    the face, an enum dj_pdf_base_font value.
 * @param[in] _text    the text; NULL is no text.
 * @param[in] _length  its length in bytes.
 * @param[in] _size    the font size, in points.
 * @return the width, in points; 0 for no text.
 */
double
d_pdf_text_width(
    int32_t     _font,
    const char* _text,
    size_t      _length,
    double      _size
);

/**
 * @brief As d_pdf_text_width, for a NUL-terminated string.
 *
 * @param[in] _font  the face, an enum dj_pdf_base_font value.
 * @param[in] _text  the text; NULL is no text.
 * @param[in] _size  the font size, in points.
 * @return the width, in points.
 */
double
d_pdf_text_width_z(
    int32_t     _font,
    const char* _text,
    double      _size
);


//==============================================================================
// 4.  FITTING AND TRUNCATION
//==============================================================================

/**
 * @brief How much of text fits in a width.
 *
 * @param[in] _font       the face, an enum dj_pdf_base_font value.
 * @param[in] _text       the text; NULL is no text.
 * @param[in] _length     its length in bytes.
 * @param[in] _size       the font size, in points.
 * @param[in] _max_width  the width available, in points.
 * @return the length of the longest prefix whose width does not exceed
 *         _max_width.
 */
size_t
d_pdf_fit_char_count(
    int32_t     _font,
    const char* _text,
    size_t      _length,
    double      _size,
    double      _max_width
);

/**
 * @brief Text cut to fit a width, with "..." where it was cut.
 *
 * @param[in]  _font          the face, an enum dj_pdf_base_font value.
 * @param[in]  _text          the text; NULL is no text.
 * @param[in]  _length        its length in bytes.
 * @param[in]  _size          the font size, in points.
 * @param[in]  _max_width     the width available, in points.
 * @param[out] _out           the buffer; may be NULL.
 * @param[in]  _out_capacity  its size in bytes.
 * @return the result's length: the text itself when it fits, else the longest
 *         prefix that fits beside "...", then "..."; 0 when even "..." does not
 *         fit. Written, NUL-terminated, only when _out_capacity is greater.
 */
size_t
d_pdf_truncate_ellipsis(
    int32_t     _font,
    const char* _text,
    size_t      _length,
    double      _size,
    double      _max_width,
    char*       _out,
    size_t      _out_capacity
);


//==============================================================================
// 5.  WORD WRAPPING
//==============================================================================

/**
 * @brief Breaks text into lines that fit a width, as spans over it.
 *
 * @param[in]  _font          the face, an enum dj_pdf_base_font value.
 * @param[in]  _text          the text; NULL is no text.
 * @param[in]  _length        its length in bytes.
 * @param[in]  _size          the font size, in points.
 * @param[in]  _max_width     the width available, in points.
 * @param[out] _out           receives the lines; may be NULL.
 * @param[in]  _out_capacity  how many lines _out holds.
 * @return the number of lines, at least 1, an empty text being one empty line;
 *         the first _out_capacity of them are stored.
 */
size_t
d_pdf_wrap_to_width(
    int32_t                  _font,
    const char*              _text,
    size_t                   _length,
    double                   _size,
    double                   _max_width,
    struct dj_pdf_wrap_line* _out,
    size_t                   _out_capacity
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_PDF_METRICS_H
