/*******************************************************************************
* djinterp [utility]                                              pdf_canvas.hpp
*
* The high-level PDF writer: a cursor that flows text, headings, lists, rules
* and tables down the page.
*   It is layered over the agnostic DPdfDocument foundation and the accurate
* pdf_metrics measurement facility. Where DPdfDocument draws at explicit points
* in bottom-left user space, DPdfCanvas flows content top-to-bottom with
* automatic line advancement, real metric-driven word wrapping and
* justification, alignment, indentation, text boxes, rules, headings, spacers,
* and a simple table - the layer that turns the foundation into something you
* can write simple-to-intermediately complex documents with directly.
*
*   Library agnostic. DPdfCanvas knows nothing about any PDF library. It drives
* a DPdfDocument, which drives whatever DPdfBackend is installed (the built-in
* writer by default, or a libHaru / PDFHummus adapter). Swapping the rendering
* library changes nothing above this layer.
*
*   Layout model. A margin box defines the writable region of each page. A
* cursor descends from the top margin; emitting a paragraph consumes one
* leading-step per wrapped line, and when the cursor would cross the bottom
* margin a new page is started automatically. Horizontal placement honors
* per-call alignment (left / center / right / justify) and a left indent in
* points. Because the writer measures with pdf_metrics, alignment and wrapping
* are accurate for proportional fonts, not just fixed-pitch.
*
*   Text style. pdf_text_style (from the foundation's DPdfTextOptions plus an
* indent) is reused; the writer adds paragraph spacing. Reasonable defaults make
* the no-configuration path produce a clean document.
*
*   Core interface:
*     paragraph(text, style)        - flow a wrapped, aligned paragraph
*     heading(text, level)          - a sized, spaced heading
*     line_of(text, style)          - a single (non-wrapped) line
*     bullet_list(items, style)     - a simple bulleted list
*     text_box(rect, text, style)   - wrapped text clipped to a box
*     rule(width, color)            - a horizontal separator
*     vspace(points) / page_break() - spacing and explicit breaks
*     table(columns, rows, opts)    - a basic gridded table
*     finish()                      - flush and return the document
*
*   Portability. C++11 minimum. Uses env.h / env_*.h via djinterp.hpp. No
* third-party dependency in this header or its foundation.
*
* HOW TO USE
* ----------
*   Make a canvas for a page size, write down it, and save:
*
*     DPdfCanvas c = make_canvas(DPdfPageSize::a4());
*
*     c.heading("Report", 1);
*     c.paragraph("All suites passed.");
*     c.save("report.pdf");
*
* OPTIONS
* -------
*   The page size and margins, the DCanvasStyle of each call, and the
* DTableOptions of a table, at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_PDF_COMPRESS (on by default) and D_CFG_PDF_COMPRESS_LEVEL (9), in
* config/cpp/util/pdf/cfg_pdf.h: whether page content is flate-compressed, and
* how hard, when a document does not say.
*
*
* path:      /inc/djinterp/cpp/util/pdf/pdf_canvas.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.14
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DOCUMENT STYLE
    --------------
2.  TABLE OPTIONS
    -------------
3.  PDF CANVAS
    ----------
4.  CONVENIENCE FACTORIES
    ---------------------
*/

#ifndef DJINTERP_UTIL_PDF_CANVAS_HPP
#define DJINTERP_UTIL_PDF_CANVAS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <memory>      // std::unique_ptr
#include <string>      // std::string
#include <vector>      // std::vector
// djinterp
#include "../../djinterp.hpp"           // framework root
#include "./pdf.hpp"                    // font, text_color, DPdfDocument,
                                        // metadata, size, save
#include "./pdf_metrics.hpp"            // wrap_to_width, truncate_ellipsis,
                                        // text_width
#include "../output/output_stream.hpp"  // DOutputStream: save_to


NS_DJINTERP


//==============================================================================
// 1.  DOCUMENT STYLE
//==============================================================================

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

// DCellFormatFn
//   type: (row, column) -> the overrides that cell carries.  The row index is
// the caller's own: the header, when present, is row 0 and data rows keep the
// index they had in the supplied grid, so a zebra rule reads as plainly as
// `(row % 2) == 0`.  A null function means "no overrides anywhere".
using DCellFormatFn = std::function<DCellFormat(std::size_t /*_row*/,
                                                std::size_t /*_col*/)>;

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
    DCellFormatFn        cells;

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


//==============================================================================
// 3.  PDF CANVAS
//==============================================================================

// DPdfCanvas
//   class: a cursor-based document writer over DPdfDocument.  Owns
// (or borrows) a document, tracks a flowing cursor within a margin
// box, and emits paragraphs, headings, lists, boxes, rules, and
// tables with automatic pagination and metric-accurate layout.
//
// Usage:
//   DPdfCanvas cv(DPdfPageSize::letter());
//   cv.heading("Quarterly Report", 1);
//   cv.paragraph("Lorem ipsum dolor sit amet, consectetur ...");
//   cv.rule();
//   cv.bullet_list({"first point", "second point"});
//   cv.save("report.pdf");
class DPdfCanvas
{
public:
    using size_type = std::size_t;

    // construction / lifecycle

    /**
     * @brief Constructs a canvas that owns a document on the built-in backend.
     *
     * @param[in] _page  the page size.
     */
    explicit
    DPdfCanvas(
        const DPdfPageSize& _page = DPdfPageSize::letter()
    )
        : m_owned(new DPdfDocument()),
          m_doc(D_NULLPTR),
          m_page(_page),
          m_margin_left(54.0),
          m_margin_right(54.0),
          m_margin_top(54.0),
          m_margin_bottom(54.0),
          m_cursor_y(0.0),
          m_started(false)
    {
        m_doc = m_owned.get();
    }

    /**
     * @brief Constructs a canvas that writes into a caller's document, which
     *        may drive a backend of its own.
     *
     * @param[in,out] _doc   the document, borrowed; it must outlive the canvas.
     * @param[in]     _page  the page size.
     */
    DPdfCanvas(
        DPdfDocument&       _doc,
        const DPdfPageSize& _page = DPdfPageSize::letter()
    )
        : m_owned(),
          m_doc(&_doc),
          m_page(_page),
          m_margin_left(54.0),
          m_margin_right(54.0),
          m_margin_top(54.0),
          m_margin_bottom(54.0),
          m_cursor_y(0.0),
          m_started(false)
    {}

    // configuration

    /**
     * @brief Sets the size of the pages begun from here on.
     *
     * @param[in] _page  the page size.
     */
    void set_page_size(
        const DPdfPageSize& _page
    )
    {
        m_page = _page;

        return;
    }

    /**
     * @brief Sets the four margins.
     *
     * @param[in] _left    the left margin, in points.
     * @param[in] _right   the right margin, in points.
     * @param[in] _top     the top margin, in points.
     * @param[in] _bottom  the bottom margin, in points.
     */
    void set_margins(
        DPdfUnit _left,
        DPdfUnit _right,
        DPdfUnit _top,
        DPdfUnit _bottom
    )
    {
        m_margin_left   = _left;
        m_margin_right  = _right;
        m_margin_top    = _top;
        m_margin_bottom = _bottom;

        return;
    }

    /**
     * @brief Sets one entry of the document's metadata.
     *
     * @param[in] _key    the key, such as "title".
     * @param[in] _value  its value.
     */
    void metadata(
        const std::string& _key,
        const std::string& _value
    )
    {
        m_doc->metadata(_key,
                        _value);

        return;
    }

    // cursor & page queries

    /**
     * @brief Gives the horizontal space between the side margins.
     *
     * @return the width, in points.
     */
    DPdfUnit content_width() const D_NOEXCEPT
    {
        return (m_page.size.width - m_margin_left - m_margin_right);
    }

    /**
     * @brief Gives where the next block will start.
     *
     * @return the cursor's y, in points from the page's bottom.
     */
    DPdfUnit cursor_y() const D_NOEXCEPT
    {
        return m_cursor_y;
    }

    /**
     * @brief Gives the top of the content area.
     *
     * @return the page's height less the top margin, in points.
     */
    DPdfUnit content_top() const D_NOEXCEPT
    {
        return (m_page.size.height - m_margin_top);
    }

    /**
     * @brief Gives the bottom of the content area.
     *
     * @return the bottom margin, in points.
     */
    DPdfUnit content_bottom() const D_NOEXCEPT
    {
        return m_margin_bottom;
    }

    /**
     * @brief Gives the document the canvas writes into.
     *
     * @return the document.
     */
    DPdfDocument& document() D_NOEXCEPT
    {
        return *m_doc;
    }

    /**
     * @brief Gives the document the canvas writes into, read-only.
     *
     * @return the document.
     */
    const DPdfDocument& document() const D_NOEXCEPT
    {
        return *m_doc;
    }

    // flow: paragraph / heading / line / list

    /**
     * @brief Flows text as a wrapped, aligned paragraph.
     *
     * @note Lines wrap to the content width less the style's indent, by
     *       accurate metrics, and are justified if the style asks, all but the
     *       last; the cursor then moves past the paragraph and its space after.
     *
     * @param[in] _text   the text.
     * @param[in] _style  the style.
     */
    void paragraph(
        const std::string&  _text,
        const DCanvasStyle& _style
    )
    {
        ensure_started();

        DPdfUnit avail = content_width() - _style.indent;

        if (avail <= 0.0)
        {
            avail = content_width();
        }

        std::vector<std::string> lines = wrap_to_width(_style.font,
                                                       _text,
                                                       avail);

        for (size_type i = 0; i < lines.size(); ++i)
        {
            ensure_room(_style.leading);

            bool last = (i + 1 == lines.size());

            place_line(lines[i],
                       _style,
                       avail,
                       last);

            m_cursor_y -= _style.leading;
        }

        m_cursor_y -= _style.space_after;

        return;
    }

    /**
     * @brief Flows text as a wrapped paragraph in the default body style.
     *
     * @param[in] _text  the text.
     */
    void paragraph(
        const std::string& _text
    )
    {
        paragraph(_text,
                  DCanvasStyle());

        return;
    }

    /**
     * @brief Writes a heading in bold Helvetica, a size for each level, with a
     *        little space before and after.
     *
     * @param[in] _text   the heading's text.
     * @param[in] _level  1 for the largest; a level past the last takes the
     *                    smallest size.
     */
    void heading(
        const std::string& _text,
        int                _level = 1
    )
    {
        ensure_started();

        DPdfUnit size = 0.0;

        switch (_level)
        {
            case 1:
            {
                size = 20.0;
                break;
            }
            case 2:
            {
                size = 16.0;
                break;
            }
            case 3:
            {
                size = 13.0;
                break;
            }
            default:
            {
                size = 11.0;
                break;
            }
        }

        DCanvasStyle s(DPdfFont(DPdfBaseFont::helvetica_bold,
                                size));
        s.leading     = size * 1.25;
        s.space_after = size * 0.4;

        // a touch of leading space above a heading (not before the
        // very first thing on a fresh page)
        if (m_cursor_y < content_top())
        {
            m_cursor_y -= (size * 0.3);
        }

        paragraph(_text,
                  s);

        return;
    }

    /**
     * @brief Places one line without wrapping, cut with an ellipsis where it
     *        passes the content width; for pre-aligned text such as code or
     *        test rows.
     *
     * @param[in] _text   the line.
     * @param[in] _style  the style.
     */
    void line_of(
        const std::string&  _text,
        const DCanvasStyle& _style
    )
    {
        ensure_started();
        ensure_room(_style.leading);

        DPdfUnit    avail = content_width() - _style.indent;
        std::string shown = truncate_ellipsis(_style.font.family,
                                              _style.font.size,
                                              _text,
                                              avail);

        place_line(shown,
                   _style,
                   avail,
                   true);

        m_cursor_y -= _style.leading;

        return;
    }

    /**
     * @brief Places one line, without wrapping, in the default body style.
     *
     * @param[in] _text  the line.
     */
    void line_of(
        const std::string& _text
    )
    {
        line_of(_text,
                DCanvasStyle());

        return;
    }

    /**
     * @brief Writes each item as a bulleted, wrapped paragraph, the bullet
     *        hanging in the indent and continuation lines aligned to the text.
     *
     * @note The foundation writes WinAnsiEncoding, so a UTF-8 bullet would come
     *       out garbled: pass a single-byte WinAnsi glyph.
     *
     * @param[in] _items   the items.
     * @param[in] _style   the style.
     * @param[in] _bullet  the bullet; WinAnsi's 0x95 by default.
     */
    void bullet_list(
        const std::vector<std::string>& _items,
        const DCanvasStyle&             _style,
        const std::string&              _bullet = "\x95"
    )
    {
        ensure_started();

        // bullet hang width: the bullet plus a space, in the body font
        DPdfUnit hang = text_width(_style.font,
                                   _bullet + " ");

        for (size_type i = 0; i < _items.size(); ++i)
        {
            DCanvasStyle item = _style;
            item.indent      = _style.indent + hang;
            item.space_after = _style.font.size * 0.25;

            DPdfUnit avail = content_width() - item.indent;

            if (avail <= 0.0)
            {
                avail = content_width();
            }

            std::vector<std::string> lines = wrap_to_width(item.font,
                                                           _items[i],
                                                           avail);

            for (size_type k = 0; k < lines.size(); ++k)
            {
                ensure_room(item.leading);

                // first line carries the bullet in the hang column
                if (k == 0)
                {
                    DPdfTextOptions bopt = item.to_text_options();
                    DPdfUnit bx = m_margin_left + _style.indent;
                    DPdfUnit by = m_cursor_y - item.font.size;

                    m_doc->text(DPdfPoint(bx,
                                          by),
                                _bullet,
                                bopt);
                }

                place_line(lines[k],
                           item,
                           avail,
                           true);

                m_cursor_y -= item.leading;
            }

            m_cursor_y -= item.space_after;
        }

        return;
    }

    /**
     * @brief Writes each item as a bulleted paragraph in the default body
     *        style.
     *
     * @param[in] _items  the items.
     */
    void bullet_list(
        const std::vector<std::string>& _items
    )
    {
        bullet_list(_items,
                    DCanvasStyle());

        return;
    }

    // text box

    /**
     * @brief Draws a box, then flows text wrapped inside it, padded and cut at
     *        its height.
     *
     * @note The box is placed absolutely and does not move the cursor: for
     *       callouts and sidebars.
     *
     * @param[in] _rect         the box.
     * @param[in] _text         the text.
     * @param[in] _style        the style.
     * @param[in] _padding      the space between the box and its text, in
     *                          points.
     * @param[in] _draw_border  true to stroke the box.
     * @param[in] _border       the border's colour.
     */
    void text_box(
        const DPdfRect&     _rect,
        const std::string&  _text,
        const DCanvasStyle& _style,
        DPdfUnit            _padding = 6.0,
        bool                _draw_border = true,
        const DPdfColor&    _border = DPdfColor::gray()
    )
    {
        ensure_started();

        // border / background
        if (_draw_border)
        {
            m_doc->rect(_rect,
                        DPdfPaint::stroked(_border,
                                           0.75));
        }

        DPdfUnit inner_w = _rect.width - (2.0 * _padding);
        DPdfUnit top     = _rect.y + _rect.height - _padding;
        DPdfUnit bottom  = _rect.y + _padding;

        std::vector<std::string> lines = wrap_to_width(_style.font,
                                                       _text,
                                                       inner_w);

        DPdfUnit y = top;

        for (size_type i = 0; i < lines.size(); ++i)
        {
            DPdfUnit baseline = y - _style.font.size;

            // stop if the next line would fall below the box
            if (baseline < bottom)
            {
                break;
            }

            DPdfUnit x = aligned_x(lines[i],
                                   _style,
                                   _rect.x + _padding,
                                   inner_w,
                                   false);

            m_doc->text(DPdfPoint(x,
                                  baseline),
                        lines[i],
                        _style.to_text_options());

            y -= _style.leading;
        }

        return;
    }

    // graphics: rule / vspace / page break

    /**
     * @brief Draws a horizontal line across the content width at the cursor,
     *        and moves past it.
     *
     * @param[in] _width  the line's width, in points.
     * @param[in] _color  its colour.
     */
    void rule(
        DPdfUnit         _width = 0.75,
        const DPdfColor& _color = DPdfColor::gray()
    )
    {
        ensure_started();
        ensure_room(8.0);

        DPdfUnit y = m_cursor_y - 4.0;

        m_doc->line(DPdfPoint(m_margin_left,
                              y),
                    DPdfPoint(m_page.size.width - m_margin_right,
                              y),
                    DPdfPaint::stroked(_color,
                                       _width));

        m_cursor_y -= 8.0;

        return;
    }

    /**
     * @brief Adds blank vertical space, beginning a new page if it would
     *        overflow this one.
     *
     * @param[in] _points  how much, in points.
     */
    void vspace(
        DPdfUnit _points
    )
    {
        ensure_started();
        ensure_room(_points);

        m_cursor_y -= _points;

        return;
    }

    /**
     * @brief Begins a new page for the content that follows.
     */
    void page_break()
    {
        ensure_started();

        m_doc->add_page(m_page);
        m_cursor_y = content_top();

        return;
    }

    /**
     * @brief Draws a strip the content width, filled, with text flowed inside
     *        it: a section header, a suite band, a callout.
     *
     * @note The flowing counterpart of text_box, which places at a fixed
     *       rectangle and only strokes. The fill must be painted before the
     *       text, so the height is measured first, the text wrapped to the
     *       inner width and its lines counted; that is why this is not
     *       paragraph() with a colour.
     *
     * @param[in] _text     the text.
     * @param[in] _fill     the strip's colour.
     * @param[in] _style    the text's style.
     * @param[in] _padding  the space around the text, in points.
     */
    void band(
        const std::string&  _text,
        const DPdfColor&    _fill,
        const DCanvasStyle& _style,
        DPdfUnit            _padding = 6.0
    )
    {
        ensure_started();

        const DPdfUnit inner = content_width() - (2.0 * _padding);

        // a degenerate content box has nothing to band
        if (inner <= 0.0)
        {
            return;
        }

        const std::vector<std::string> lines = wrap_to_width(_style.font,
                                                             _text,
                                                             inner);

        const size_type line_count =
            (lines.empty() ? size_type(1) : lines.size());

        const DPdfUnit height =
            (static_cast<DPdfUnit>(line_count) * _style.leading) +
            (2.0 * _padding);

        // keep the whole band together: break before splitting it
        ensure_room(height);

        const DPdfUnit top = m_cursor_y;

        m_doc->rect(DPdfRect(m_margin_left,
                             top - height,
                             content_width(),
                             height),
                    DPdfPaint::filled(_fill));

        // flow the measured lines inside the padded box
        DPdfUnit y = top - _padding - _style.font.size;

        for (size_type i = 0; i < lines.size(); ++i)
        {
            DPdfUnit x = m_margin_left + _padding;

            // the same measured placement the table cells use
            if ( (_style.align == DPdfTextAlign::center) ||
                 (_style.align == DPdfTextAlign::right) )
            {
                const DPdfUnit w = text_width(_style.font,
                                              lines[i]);

                x = (_style.align == DPdfTextAlign::center)
                        ? (m_margin_left + ((content_width() - w) * 0.5))
                        : (m_margin_left + content_width() - _padding - w);
            }

            m_doc->text(DPdfPoint(x,
                                  y),
                        lines[i],
                        _style.to_text_options());

            y -= _style.leading;
        }

        m_cursor_y = top - height - _style.space_after;

        return;
    }

    // table

    /**
     * @brief Draws a gridded table.
     *
     * @note Columns take _opts.column_widths, or equal shares of the content
     *       width where it is empty. Rows paginate, the header row repeating on
     *       each new page if the options ask; a cell's text is one line, cut
     *       with an ellipsis to fit.
     *
     * @param[in] _rows  the rows, each a list of cell strings.
     * @param[in] _opts  the table's options.
     */
    void table(
        const std::vector<std::vector<std::string>>& _rows,
        const DTableOptions&                         _opts
    )
    {
        ensure_started();

        if (_rows.empty())
        {
            return;
        }

        std::vector<DPdfUnit> widths = resolve_columns(_opts,
                                                       _rows);

        // optionally treat the first row as a repeating header
        size_type start = 0;
        std::vector<std::string> header;

        if ( (_opts.has_header) &&
             (!_rows.empty()) )
        {
            header = _rows[0];
            start  = 1;

            draw_table_row(header,
                           widths,
                           _opts,
                           true,
                           size_type(0));
        }

        for (size_type r = start; r < _rows.size(); ++r)
        {
            // paginate: if the next row would overflow, break and
            // repeat the header
            if ((m_cursor_y - _opts.row_height) < content_bottom())
            {
                page_break();

                if (_opts.has_header)
                {
                    draw_table_row(header,
                                   widths,
                                   _opts,
                                   true,
                                   size_type(0));
                }
            }

            draw_table_row(_rows[r],
                           widths,
                           _opts,
                           false,
                           r);
        }

        return;
    }

    // finish

    /**
     * @brief Finishes the document and writes it to a file.
     *
     * @param[in] _path  the file's path.
     * @return true if the file was written.
     */
    bool save(
        const char* _path
    )
    {
        ensure_started();

        return m_doc->save(_path);
    }

    /**
     * @brief Finishes the document and gives its bytes.
     *
     * @return the PDF's bytes.
     */
    std::string to_bytes()
    {
        ensure_started();

        return m_doc->to_bytes();
    }

    /**
     * @brief Finishes the document and writes it to a stream.
     *
     * @param[in,out] _os  the stream, which keeps why it fell short.
     * @return true only if the stream took every byte.
     */
    bool save_to(
        DOutputStream& _os
    )
    {
        ensure_started();

        return m_doc->save_to(_os);
    }

private:
    // internal: lifecycle

    /**
     * @brief Begins the first page and seats the cursor, the first time content
     *        arrives.
     */
    void ensure_started()
    {
        if (!m_started)
        {
            m_doc->add_page(m_page);
            m_cursor_y = content_top();
            m_started  = true;
        }

        return;
    }

    /**
     * @brief Begins a new page if less than a height remains above the bottom
     *        margin.
     *
     * @param[in] _needed  the height, in points.
     */
    void ensure_room(
        DPdfUnit _needed
    )
    {
        if ((m_cursor_y - _needed) < content_bottom())
        {
            m_doc->add_page(m_page);
            m_cursor_y = content_top();
        }

        return;
    }

    // internal: placement

    /**
     * @brief Gives where a line of text starts under its style's alignment, in
     *        a box.
     *
     * @note Justified text starts at the left here; place_line spaces it out.
     *
     * @param[in] _text   the line.
     * @param[in] _style  the style.
     * @param[in] _left   the box's left edge, in points.
     * @param[in] _avail  the box's width, in points.
     * @return the x, in points.
     */
    DPdfUnit aligned_x(
        const std::string&  _text,
        const DCanvasStyle& _style,
        DPdfUnit            _left,
        DPdfUnit            _avail,
        bool                /*_last*/
    ) const
    {
        if (_style.align == DPdfTextAlign::center)
        {
            DPdfUnit w = text_width(_style.font,
                                    _text);

            return (_left + ((_avail - w) * 0.5));
        }

        if (_style.align == DPdfTextAlign::right)
        {
            DPdfUnit w = text_width(_style.font,
                                    _text);

            return (_left + (_avail - w));
        }

        return _left;
    }

    /**
     * @brief Draws one line at the cursor: justified, if the style asks and it
     *        is not the last line and has more than one word, else by its
     *        alignment.
     *
     * @param[in] _text   the line.
     * @param[in] _style  the style.
     * @param[in] _avail  the width it fills when justified, in points.
     * @param[in] _last   true for a paragraph's last line.
     */
    void place_line(
        const std::string&  _text,
        const DCanvasStyle& _style,
        DPdfUnit            _avail,
        bool                _last
    )
    {
        DPdfUnit        left = m_margin_left + _style.indent;
        DPdfUnit        baseline = m_cursor_y - _style.font.size;
        DPdfTextOptions opt = _style.to_text_options();

        // justified body line: distribute slack across spaces
        if ( (_style.align == DPdfTextAlign::justify) &&
             (!_last) )
        {
            if (place_justified(_text,
                                _style,
                                left,
                                baseline,
                                _avail))
            {
                return;
            }
        }

        DPdfUnit x = aligned_x(_text,
                               _style,
                               left,
                               _avail,
                               _last);

        m_doc->text(DPdfPoint(x,
                              baseline),
                    _text,
                    opt);

        return;
    }

    /**
     * @brief Draws a line justified to a width, widening the gaps between its
     *        words.
     *
     * @param[in] _text      the line.
     * @param[in] _style     the style.
     * @param[in] _left      its left edge, in points.
     * @param[in] _baseline  its baseline, in points.
     * @param[in] _avail     the width, in points.
     * @return false, drawing nothing, when the line has fewer than two words or
     *         already overflows; the caller then places it at the left.
     */
    bool place_justified(
        const std::string&  _text,
        const DCanvasStyle& _style,
        DPdfUnit            _left,
        DPdfUnit            _baseline,
        DPdfUnit            _avail
    )
    {
        std::vector<std::string> words = split_words(_text);

        if (words.size() < 2)
        {
            return false;
        }

        // total width of the words alone (no spaces)
        DPdfUnit words_w = 0.0;

        for (size_type i = 0; i < words.size(); ++i)
        {
            words_w += text_width(_style.font,
                                  words[i]);
        }

        DPdfUnit slack = _avail - words_w;

        // nothing to distribute (or overflow) - let caller left-place
        if (slack <= 0.0)
        {
            return false;
        }

        DPdfUnit        gap = slack / static_cast<DPdfUnit>(words.size() - 1);
        DPdfUnit        x   = _left;
        DPdfTextOptions opt = _style.to_text_options();

        // place each word, advancing by its width plus the gap
        for (size_type i = 0; i < words.size(); ++i)
        {
            m_doc->text(DPdfPoint(x,
                                  _baseline),
                        words[i],
                        opt);

            x += text_width(_style.font,
                            words[i]);

            if (i + 1 < words.size())
            {
                x += gap;
            }
        }

        return true;
    }

    // internal: table helpers

    /**
     * @brief Gives a table's column widths: the options' own, or equal shares
     *        of the content width for the widest row.
     *
     * @param[in] _opts  the table's options.
     * @param[in] _rows  the rows.
     * @return the widths, in points.
     */
    std::vector<DPdfUnit> resolve_columns(
        const DTableOptions&                         _opts,
        const std::vector<std::vector<std::string>>& _rows
    ) const
    {
        if (!_opts.column_widths.empty())
        {
            return _opts.column_widths;
        }

        size_type cols = 0;

        for (size_type r = 0; r < _rows.size(); ++r)
        {
            if (_rows[r].size() > cols)
            {
                cols = _rows[r].size();
            }
        }

        std::vector<DPdfUnit> widths;

        if (cols == 0)
        {
            return widths;
        }

        DPdfUnit each = content_width() / static_cast<DPdfUnit>(cols);

        for (size_type c = 0; c < cols; ++c)
        {
            widths.push_back(each);
        }

        return widths;
    }

    /**
     * @brief Draws one row's cell grounds, grid and text cut to fit, then moves
     *        the cursor down a row.
     *
     * @param[in] _cells      the row's cells.
     * @param[in] _widths     the column widths, in points.
     * @param[in] _opts       the table's options.
     * @param[in] _is_header  true for the header row.
     * @param[in] _row_index  the row's index in the table, which the cell
     *                        formatter sees.
     */
    void draw_table_row(
        const std::vector<std::string>& _cells,
        const std::vector<DPdfUnit>&    _widths,
        const DTableOptions&            _opts,
        bool                            _is_header,
        size_type                       _row_index
    )
    {
        DPdfUnit bottom = m_cursor_y - _opts.row_height;
        DPdfUnit x      = m_margin_left;

        const DCanvasStyle& style =
            _is_header ? _opts.header_style : _opts.body_style;

        // header background fill (the whole-row form; a per-cell fill below
        // paints over it, which is what lets a chip sit in a filled header)
        if ( (_is_header) &&
             (_opts.fill_header) )
        {
            DPdfUnit total_w = 0.0;

            for (size_type c = 0; c < _widths.size(); ++c)
            {
                total_w += _widths[c];
            }

            m_doc->rect(DPdfRect(m_margin_left,
                                 bottom,
                                 total_w,
                                 _opts.row_height),
                        DPdfPaint::filled(_opts.header_fill));
        }

        // cells: optional fill, grid box, then aligned + clipped text
        for (size_type c = 0; c < _widths.size(); ++c)
        {
            DPdfUnit    w      = _widths[c];
            DCellFormat fmt;

            // the caller's overrides for this cell, when it supplied any
            if (_opts.cells)
            {
                fmt = _opts.cells(_row_index,
                                  c);
            }

            // a per-cell fill goes down first, under the rule
            if (fmt.has_fill)
            {
                m_doc->rect(DPdfRect(x,
                                     bottom,
                                     w,
                                     _opts.row_height),
                            DPdfPaint::filled(fmt.fill));
            }

            m_doc->rect(DPdfRect(x,
                                 bottom,
                                 w,
                                 _opts.row_height),
                        DPdfPaint::stroked(_opts.grid_color,
                                           _opts.grid_width));

            if (c < _cells.size())
            {
                DCanvasStyle cell_style = style;

                // refine the row style by whichever overrides are present
                if (fmt.has_text_color)
                {
                    cell_style.color = fmt.text_color;
                }

                if (fmt.has_font)
                {
                    cell_style.font  = fmt.font;
                }

                if (fmt.has_align)
                {
                    cell_style.align = fmt.align;
                }

                DPdfUnit    inner = w - (2.0 * _opts.padding);
                std::string text  = truncate_ellipsis(cell_style.font.family,
                                                      cell_style.font.size,
                                                      _cells[c],
                                                      inner);

                // horizontal placement within the cell box, measured
                DPdfUnit tx = x + _opts.padding;

                if ( (cell_style.align == DPdfTextAlign::center) ||
                     (cell_style.align == DPdfTextAlign::right) )
                {
                    const DPdfUnit tw = text_width(cell_style.font,
                                                   text);

                    tx = (cell_style.align == DPdfTextAlign::center)
                             ? (x + ((w - tw) * 0.5))
                             : (x + w - _opts.padding - tw);

                    // never let a wide cell spill left of its own box
                    if (tx < (x + _opts.padding))
                    {
                        tx = x + _opts.padding;
                    }
                }

                DPdfUnit ty = bottom +
                              ((_opts.row_height - cell_style.font.size) * 0.5);

                m_doc->text(DPdfPoint(tx,
                                      ty),
                            text,
                            cell_style.to_text_options());
            }

            x += w;
        }

        m_cursor_y = bottom;

        return;
    }

    // internal: word split

    /**
     * @brief Splits text on ASCII spaces, dropping empty words.
     *
     * @param[in] _text  the text.
     * @return the words.
     */
    static
    std::vector<std::string> split_words(
        const std::string& _text
    )
    {
        std::vector<std::string> words;
        std::string              cur;

        for (size_type i = 0; i < _text.size(); ++i)
        {
            if (_text[i] == ' ')
            {
                if (!cur.empty())
                {
                    words.push_back(cur);
                    cur.clear();
                }

                continue;
            }

            cur.push_back(_text[i]);
        }

        if (!cur.empty())
        {
            words.push_back(cur);
        }

        return words;
    }

    // storage

    std::unique_ptr<DPdfDocument> m_owned;
    DPdfDocument*                 m_doc;
    DPdfPageSize                  m_page;
    DPdfUnit                      m_margin_left;
    DPdfUnit                      m_margin_right;
    DPdfUnit                      m_margin_top;
    DPdfUnit                      m_margin_bottom;
    DPdfUnit                      m_cursor_y;
    bool                          m_started;
};


//==============================================================================
// 4.  CONVENIENCE FACTORIES
//==============================================================================

/**
 * @brief Makes a canvas on the built-in backend.
 *
 * @param[in] _page  the page size.
 * @return the canvas.
 */
inline
DPdfCanvas
make_canvas(
    const DPdfPageSize& _page = DPdfPageSize::letter()
)
{
    return DPdfCanvas(_page);
}

NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_UTIL_PDF_CANVAS_HPP
