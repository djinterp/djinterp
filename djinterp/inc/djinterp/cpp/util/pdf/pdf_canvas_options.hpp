/*******************************************************************************
* djinterp [utility]                                      pdf_canvas_options.hpp
*
* The PDF canvas's options: how a flowed run of text looks, and how a table is
* drawn (pdf_canvas.hpp).
*   A RUN'S STYLE. DCanvasStyle gives a run its font, colour, alignment,
* leading, left indent and the space after it, and projects onto the
* foundation's DPdfTextOptions; a default-constructed one is the body text.
*   A TABLE'S OPTIONS. DTableOptions gives the column widths, the padding and
* row height, the body and header styles, the grid, the header row and its
* fill, and a callback, DCellFormatFn, that gives any cell a DCellFormat: a
* fill, a text colour, an alignment or a font of its own. The C twin is
* dj_pdf_table_options (c/util/pdf/pdf_canvas.h), and a suite holds the two
* to one file.
*
* HOW TO USE
* ----------
*     DTableOptions options;
*     options.column_widths = {120.0, 60.0};
*     options.cells         = [](std::size_t _row, std::size_t)
*     {
*         DCellFormat format;
*
*         format.has_fill = ((_row % 2) == 0);
*         format.fill     = DPdfColor::from_rgb255(245, 245, 245);
*
*         return format;
*     };
*     canvas.table(rows, options);
*
* OPTIONS
* -------
*   DCanvasStyle, at each call that flows text; DTableOptions, with its
* DCellFormat and DCellFormatFn, at each table.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/pdf/pdf_canvas_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CANVAS STYLE
    ------------
    1.  DCanvasStyle
2.  TABLE OPTIONS
    -------------
    1.  DCellFormat
    2.  DCellFormatFn
    3.  DTableOptions
*/

#ifndef DJINTERP_UTIL_PDF_CANVAS_OPTIONS_HPP
#define DJINTERP_UTIL_PDF_CANVAS_OPTIONS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error, as
// pdf_primitives.hpp, which gives it its fonts and colours, is.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <vector>      // std::vector
// djinterp
#include "../../djinterp.hpp"    // framework root
#include "./pdf_primitives.hpp"  // DPdfFont, DPdfColor, DPdfTextAlign,
                                 // DPdfUnit, DPdfTextOptions


NS_DJINTERP


//==============================================================================
// 1.  CANVAS STYLE
//==============================================================================

// 1.1    DCanvasStyle
//------------------------------------------------------------------------------
// DCanvasStyle
//   struct: presentation parameters for a flowed text run - font,
// color, alignment, line leading, a left indent in points, and the
// vertical space added after the run.
struct DCanvasStyle
{
    DPdfFont      font;
    DPdfColor     color;
    DPdfTextAlign align;
    DPdfUnit      leading;
    DPdfUnit      indent;
    DPdfUnit      space_after;

    /**
     * @brief Constructs the body style: 11-point Helvetica, black,
     *        left-aligned, 14-point leading, no indent, 6 points after.
     */
    DCanvasStyle()
        : font(DPdfBaseFont::helvetica,
               11.0),
          color(DPdfColor::black()),
          align(DPdfTextAlign::left),
          leading(14.0),
          indent(0.0),
          space_after(6.0)
    {}

    /**
     * @brief Constructs a black, left-aligned style in a font, with leading 1.3
     *        and space after 0.5 times its size.
     *
     * @param[in] _font  the font.
     */
    explicit
    DCanvasStyle(
        const DPdfFont& _font
    )
        : font(_font),
          color(DPdfColor::black()),
          align(DPdfTextAlign::left),
          leading(_font.size * 1.3),
          indent(0.0),
          space_after(_font.size * 0.5)
    {}

    /**
     * @brief Projects this style onto the foundation's DPdfTextOptions.
     *
     * @return the font, colour, alignment and leading, as text options.
     */
    DPdfTextOptions to_text_options() const
    {
        DPdfTextOptions o(font);

        o.color   = color;
        o.align   = align;
        o.leading = leading;

        return o;
    }
};


//==============================================================================
// 2.  TABLE OPTIONS
//==============================================================================

// 2.1    DCellFormat
//------------------------------------------------------------------------------
// DCellFormat
//   struct: the PER-CELL overrides a table may carry on top of its row style -
// a background fill, a text color, an alignment, and a font.  Each is opt-in
// (the has_* flag), so an untouched DCellFormat changes nothing and the default
// table path is byte-identical to what it was before this existed.
//
//   WHY IT IS HERE.  A report table wants a zebra stripe, a tinted failure row,
// and colored pass/fail chips - per-cell fills and colors the single-style grid
// could not express, which is why such tables were painted by hand directly on
// DPdfDocument.  Expressing them here means one table engine serves the plain
// grid and the styled report alike.
struct DCellFormat
{
    bool          has_fill;
    DPdfColor     fill;
    bool          has_text_color;
    DPdfColor     text_color;
    bool          has_align;
    DPdfTextAlign align;
    bool          has_font;
    DPdfFont      font;

    /**
     * @brief Constructs a format that overrides nothing: every has_* flag
     *        false.
     */
    DCellFormat()
        : has_fill      (false),
          fill          (DPdfColor::white()),
          has_text_color(false),
          text_color    (DPdfColor::black()),
          has_align     (false),
          align         (DPdfTextAlign::left),
          has_font      (false),
          font          (DPdfBaseFont::helvetica, 10.0)
    {}
};

// 2.2    DCellFormatFn
//------------------------------------------------------------------------------
// DCellFormatFn
//   type: (row, column) -> the overrides that cell carries.  The row index is
// the caller's own: the header, when present, is row 0 and data rows keep the
// index they had in the supplied grid, so a zebra rule reads as plainly as
// `(row % 2) == 0`.  A null function means "no overrides anywhere".
using DCellFormatFn = std::function<DCellFormat(std::size_t /*_row*/,
                                                std::size_t /*_col*/)>;

// 2.3    DTableOptions
//------------------------------------------------------------------------------
// DTableOptions
//   struct: rendering parameters for the basic table helper -
// column widths (points), cell padding, the body and header text
// styles, grid line color/width, whether the first supplied row is a
// header, and an optional per-cell format callback.
struct DTableOptions
{
    std::vector<DPdfUnit> column_widths;
    DPdfUnit              padding;
    DPdfUnit              row_height;
    DCanvasStyle          body_style;
    DCanvasStyle          header_style;
    DPdfColor             grid_color;
    DPdfUnit              grid_width;
    bool                  has_header;
    DPdfColor             header_fill;
    bool                  fill_header;

    // cells
    //   optional per-cell overrides; null (the default) keeps the plain grid.
    DCellFormatFn         cells;

    /**
     * @brief Constructs the default table: equal columns, 4-point padding,
     *        18-point rows, 10-point Helvetica with a bold header on a light
     *        gray fill, and a half-point gray grid.
     */
    DTableOptions()
        : column_widths(),
          padding(4.0),
          row_height(18.0),
          body_style(DPdfFont(DPdfBaseFont::helvetica,
                              10.0)),
          header_style(DPdfFont(DPdfBaseFont::helvetica_bold,
                                10.0)),
          grid_color(DPdfColor::gray()),
          grid_width(0.5),
          has_header(true),
          header_fill(DPdfColor::from_rgb255(235,
                                             235,
                                             235)),
          fill_header(true),
          cells()
    {}
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_PDF_CANVAS_OPTIONS_HPP
