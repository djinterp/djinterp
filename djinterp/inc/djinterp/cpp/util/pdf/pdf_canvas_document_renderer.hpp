/*******************************************************************************
* djinterp [utility]                            pdf_canvas_document_renderer.hpp
*
* The second PDF realisation of DDocumentRenderer - the one backed by DPdfCanvas
* rather than DPdfTemplate.
*   It exists because the two PDF flow engines are not interchangeable in the
* one place it matters most:
*
*     DPdfTemplate   flow layout, a named-style registry, and DTextTemplate
*                    token substitution - but no grid primitive, and its
*                    horizontal metrics are fixed character cells.
*     DPdfCanvas     flow layout measured with pdf_metrics (true Adobe Core-14
*                    advances, so wrapping / centring / justification are exact
*                    for proportional faces) and a real gridded, paginating
*                    Table - but no token layer.
*
*   pdf_document_renderer drives the first, so a document template's table falls
* back to a Courier monospace block laid on a flow. This renderer drives the
* second, so the same template's table becomes an actual ruled grid with
* repeating headers across page breaks, and its paragraphs wrap on measured
* widths. Neither renderer is a superset: pick by what the document needs.
*
*   This is a bridge, not a merge. The two engines duplicate a cursor, page
* advancement, pagination and alignment between them, and that duplication is
* real and worth removing. Removing it is a change to the PDF layer; putting a
* second DDocumentRenderer on the better-measured engine is not, and it makes
* the redundancy concrete: after this header, both engines have exactly one
* consumer apiece and the same interface in front of them, which is the position
* from which a merge is a refactor rather than a rewrite.
*
*   Tables buffer, deliberately. DPdfCanvas::table takes the whole grid at once
* because it resolves column widths and paginates over it; the renderer protocol
* streams. So the table calls accumulate rows and the grid is handed over at
* end_table. That is the one place this renderer holds state a streaming dialect
* would not - the cost of getting a real grid rather than a text block.
*
*   Hints -> DCanvasStyle. A `style` hint names a registered DCanvasStyle
* (register_style); `align` / `color` / `size` / `font` / `bold` / `italic`
* refine it on top. A hint the canvas cannot honour is never read. Colours are
* "#rrggbb"; anything else leaves the base colour alone.
*
*   Opt-in dependency, as pdf_document_renderer: this header pulls in the whole
* pdf.hpp tree, so a text / markup build never includes it and never pays for
* the PDF engine.
*
*   Portability. C++11 baseline (matches DDocumentRenderer and DPdfCanvas).
*
* HOW TO USE
* ----------
*   Give it a canvas, render templates into it, and save the canvas:
*
*     DPdfCanvas                 canvas = make_canvas(DPdfPageSize::a4());
*     DPdfCanvasDocumentRenderer pdf(canvas);
*
*     table.render(pdf);
*     canvas.save("report.pdf");
*
*   register_style names a DCanvasStyle for the `style` hint.
*
* OPTIONS
* -------
*   The registered styles and the hints each call carries.
*
* CONFIGURATION
* -------------
*   D_CFG_PDF_COMPRESS (on by default) and D_CFG_PDF_COMPRESS_LEVEL (9), in
* config/cpp/util/pdf/cfg_pdf.h: whether page content is flate-compressed, and
* how hard, when a document does not say.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/pdf/pdf_canvas_document_renderer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RENDERER (DPdfCanvasDocumentRenderer)
    -----------------------------------------
*/

#ifndef DJINTERP_UTIL_PDF_CANVAS_DOCUMENT_RENDERER_HPP
#define DJINTERP_UTIL_PDF_CANVAS_DOCUMENT_RENDERER_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <map>      // std::map
#include <memory>   // std::unique_ptr
#include <string>   // std::string, std::to_string
#include <vector>   // std::vector
// djinterp
#include "../../djinterp.hpp"                           // framework root
#include "../document/templates/document_renderer.hpp"  // DDocumentRenderer,
                                                        // DDocAttributes,
                                                        // D_OVERRIDE
#include "./pdf_canvas.hpp"                             // DPdfCanvas,
                                                        // DCanvasStyle,
                                                        // DTableOptions


NS_DJINTERP


//==============================================================================
// 1.  THE RENDERER (DPdfCanvasDocumentRenderer)
//==============================================================================

// DPdfCanvasDocumentRenderer
//   class: the DPdfCanvas realisation of DDocumentRenderer.  A document
// template (title_page, document_table, a layout term's lowering) renders into
// it exactly as it renders into the plain or markup ones; the caller then asks
// for the serialized bytes.
//
// Usage:
//   DPdfCanvasDocumentRenderer _r;
//   _r.register_style("verdict.pass", green_style());
//   _table.render(_r);
//   const std::string _bytes = _r.to_bytes();
class DPdfCanvasDocumentRenderer : public DDocumentRenderer
{
public:
    // public type aliases

    using size_type  = std::size_t;
    using style_map  = std::map<std::string, DCanvasStyle>;
    using row_type   = std::vector<std::string>;
    using grid_type  = std::vector<row_type>;
    using attr_row   = std::vector<DDocAttributes>;
    using attr_grid  = std::vector<attr_row>;

    // construction / style registry

    /**
     * @brief Constructs a renderer that owns a canvas.
     *
     * @param[in] _page  the page size.
     */
    explicit
    DPdfCanvasDocumentRenderer(
        const DPdfPageSize& _page = DPdfPageSize::letter()
    )
        : m_owned(new DPdfCanvas(_page)),
          m_canvas(D_NULLPTR),
          m_styles(),
          m_body(),
          m_grid(),
          m_attrs(),
          m_row(),
          m_row_attrs(),
          m_have_header(false),
          m_zebra(false),
          m_zebra_fill(DPdfColor::from_rgb255(246,
                                              246,
                                              248)),
          m_list_depth(0),
          m_ordered(),
          m_counter()
    {
        m_canvas = m_owned.get();
    }

    /**
     * @brief Constructs a renderer that writes into a caller's canvas, so a
     *        caller may lay out its own preamble, hand the canvas over for the
     *        document's body, and take it back.
     *
     * @param[in,out] _canvas  the canvas, borrowed; it must outlive the
     *                         renderer.
     */
    explicit
    DPdfCanvasDocumentRenderer(
        DPdfCanvas& _canvas
    )
        : m_owned(),
          m_canvas(&_canvas),
          m_styles(),
          m_body(),
          m_grid(),
          m_attrs(),
          m_row(),
          m_row_attrs(),
          m_have_header(false),
          m_zebra(false),
          m_zebra_fill(DPdfColor::from_rgb255(246,
                                              246,
                                              248)),
          m_list_depth(0),
          m_ordered(),
          m_counter()
    {}

    /**
     * @brief Binds a style name, the `style` hint's value, to a canvas style.
     *
     * @note A name not registered falls back to the body style, so a producer
     *       may emit names a build does not define.
     *
     * @param[in] _name   the name.
     * @param[in] _style  the style.
     */
    void register_style(
        const std::string&  _name,
        const DCanvasStyle& _style
    )
    {
        m_styles[_name] = _style;

        return;
    }

    /**
     * @brief Sets the style every block starts from, before its hints refine
     *        it.
     *
     * @param[in] _style  the style.
     */
    void set_body_style(
        const DCanvasStyle& _style
    )
    {
        m_body = _style;

        return;
    }

    /**
     * @brief Gives the style every block starts from, before its hints refine
     *        it.
     *
     * @return the body style.
     */
    D_NODISCARD
    const DCanvasStyle& body_style() const D_NOEXCEPT
    {
        return m_body;
    }

    /**
     * @brief Gives the canvas, for a caller that wants to interleave its own
     *        drawing.
     *
     * @return the canvas.
     */
    D_NODISCARD
    DPdfCanvas& canvas() D_NOEXCEPT
    {
        return *m_canvas;
    }

    // block overrides

    /**
     * @brief Writes a heading: as the canvas sizes and spaces it by level, or,
     *        where the block carries a `style` or `background` hint, as a block
     *        in that style.
     *
     * @param[in] _level  the level, 1 for the largest.
     * @param[in] _text   the heading's text.
     * @param[in] _attrs  the block's hints.
     */
    void heading(
        size_type             _level,
        const std::string&    _text,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        // the canvas sizes and spaces a heading by level itself; a style hint
        // overrides that wholesale
        if ( (attr_has(_attrs,
                       doc_attr_style)) ||
             (attr_has(_attrs,
                       doc_attr_background)) )
        {
            m_flow_block(_text,
                         _attrs);

            return;
        }

        m_canvas->heading(_text,
                          static_cast<int>(_level));

        return;
    }

    /**
     * @brief Writes a paragraph, banded where it carries a `background` hint.
     *
     * @param[in] _text   the text.
     * @param[in] _attrs  the block's hints.
     */
    void paragraph(
        const std::string&    _text,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        m_flow_block(_text,
                     _attrs);

        return;
    }

    /**
     * @brief Writes a key and its value as one paragraph, "key: value".
     *
     * @param[in] _key    the key.
     * @param[in] _value  the value.
     * @param[in] _attrs  the block's hints.
     */
    void key_value(
        const std::string&    _key,
        const std::string&    _value,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        m_flow_block(_key + ": " + _value,
                     _attrs);

        return;
    }

    /**
     * @brief Draws a 1-point rule across the content width, in the colour the
     *        hints resolve to.
     *
     * @param[in] _attrs  the block's hints.
     */
    void rule(
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        const DCanvasStyle _style = m_resolve(_attrs);

        m_canvas->rule(1.0,
                       _style.color);

        return;
    }

    /**
     * @brief Adds vertical space.
     *
     * @param[in] _amount  how much, in points; zero or less still gives a
     *                     readable 6 points.
     */
    void vertical_space(
        double                _amount,
        const DDocAttributes& /*_attrs*/
    ) D_OVERRIDE
    {
        // a zero or negative request still yields a readable gap
        m_canvas->vspace(
            (_amount > 0.0) ? static_cast<DPdfUnit>(_amount)
                            : static_cast<DPdfUnit>(6.0));

        return;
    }

    /**
     * @brief Begins a new page.
     */
    void page_break() D_OVERRIDE
    {
        m_canvas->page_break();

        return;
    }

    // list overrides

    /**
     * @brief Opens a list, nested in any list already open.
     *
     * @param[in] _ordered  true to number its items, false to bullet them.
     */
    void begin_list(
        bool                  _ordered,
        const DDocAttributes& /*_attrs*/
    ) D_OVERRIDE
    {
        ++m_list_depth;

        m_ordered.push_back(_ordered);
        m_counter.push_back(size_type(0));

        return;
    }

    /**
     * @brief Writes a list item as a paragraph, numbered or bulleted, indented
     *        18 points for each level past the first.
     *
     * @param[in] _text   the item's text.
     * @param[in] _attrs  the item's hints.
     */
    void list_item(
        const std::string&    _text,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        DCanvasStyle _style = m_resolve(_attrs);
        std::string  _line;

        // nesting indents; the canvas takes indent in points
        _style.indent += static_cast<DPdfUnit>(
            (m_list_depth > size_type(0))
                ? ((m_list_depth - size_type(1)) * size_type(18))
                : size_type(0));

        // ordered lists number their items; unordered take a bullet
        if ( (!m_ordered.empty()) &&
             (m_ordered.back()) )
        {
            ++m_counter.back();
            _line = std::to_string(m_counter.back()) + ". " + _text;
        }
        else
        {
            _line = "- " + _text;
        }

        m_canvas->paragraph(_line,
                            _style);

        return;
    }

    /**
     * @brief Closes the innermost list; with none open, does nothing.
     */
    void end_list() D_OVERRIDE
    {
        // close the innermost list, if any
        if (m_list_depth > size_type(0))
        {
            --m_list_depth;
            m_ordered.pop_back();
            m_counter.pop_back();
        }

        return;
    }

    // table overrides (buffered)
    //   DPdfCanvas::table resolves column widths across the WHOLE grid and
    // paginates over it, so it takes every row at once.  The protocol streams,
    // so the rows accumulate here and the grid is handed over at end_table.

    /**
     * @brief Opens a table, dropping any rows buffered before.
     */
    void begin_table(
        const DDocAttributes& /*_attrs*/
    ) D_OVERRIDE
    {
        m_clear_table();

        return;
    }

    /**
     * @brief Adds a column, its header joining the header row, the grid's
     *        first.
     *
     * @param[in] _header  the header's text.
     * @param[in] _attrs   the header cell's hints.
     */
    void table_column(
        const std::string&    _header,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        // the header row is the grid's first row, per the canvas's convention
        if (!m_have_header)
        {
            m_grid.push_back(row_type());
            m_attrs.push_back(attr_row());
            m_have_header = true;
        }

        m_grid[0].push_back(_header);
        m_attrs[0].push_back(_attrs);

        return;
    }

    /**
     * @brief Opens a body row.
     */
    void begin_row(
        const DDocAttributes& /*_attrs*/
    ) D_OVERRIDE
    {
        m_row.clear();
        m_row_attrs.clear();

        return;
    }

    /**
     * @brief Adds a cell to the open row; its hints become a DCellFormat when
     *        the table is drawn.
     *
     * @param[in] _text   the cell's text.
     * @param[in] _attrs  the cell's hints.
     */
    void cell(
        const std::string&    _text,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        // the hint bag rides alongside the text and is turned into a
        // DCellFormat at end_table, where the canvas asks for it
        m_row.push_back(_text);
        m_row_attrs.push_back(_attrs);

        return;
    }

    /**
     * @brief Closes the open row, buffering it.
     */
    void end_row() D_OVERRIDE
    {
        m_grid.push_back(m_row);
        m_attrs.push_back(m_row_attrs);

        m_row.clear();
        m_row_attrs.clear();

        return;
    }

    /**
     * @brief Draws the buffered table in one piece, as DPdfCanvas::table needs
     *        to size its columns over the whole grid, each cell formatted from
     *        its hints; an empty table draws nothing.
     */
    void end_table() D_OVERRIDE
    {
        // an empty table draws nothing
        if (m_grid.empty())
        {
            m_clear_table();

            return;
        }

        DTableOptions _opts;

        _opts.has_header  = m_have_header;
        _opts.fill_header = m_have_header;

        // the per-cell overrides: the canvas asks (row, col) as it paints, and
        // this answers from the hint bags buffered alongside the text.  The
        // call happens inside table() below, so capturing `this` is safe -
        // m_clear_table only runs after it returns.
        _opts.cells =
            [this](std::size_t _r, std::size_t _c) -> DCellFormat
            {
                return m_cell_format_for(_r,
                                         _c);
            };

        m_canvas->table(m_grid,
                        _opts);

        m_clear_table();

        return;
    }

    /**
     * @brief Stripes alternate body rows.
     *
     * @note A cell with its own `background` hint still wins, so a row tinted
     *       for a failure overrides the stripe.
     *
     * @param[in] _fill  the stripe's colour.
     */
    void set_zebra(
        const DPdfColor& _fill
    )
    {
        m_zebra      = true;
        m_zebra_fill = _fill;

        return;
    }

    /**
     * @brief Drops the stripe.
     */
    void clear_zebra()
    {
        m_zebra = false;

        return;
    }

    // output

    /**
     * @brief Finishes the document and gives its bytes.
     *
     * @return the PDF's bytes.
     */
    D_NODISCARD
    std::string to_bytes()
    {
        return m_canvas->to_bytes();
    }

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
        return m_canvas->save(_path);
    }

    /**
     * @brief Finishes the document and writes it to a stream.
     *
     * @param[in,out] _os  the stream.
     * @return true only if every byte arrived.
     */
    bool save_to(
        DOutputStream& _os
    )
    {
        return m_canvas->save_to(_os);
    }

protected:
    /**
     * @brief Writes a bare line as one paragraph, so a template that calls only
     *        the defaults still lays out.
     *
     * @param[in] _text   the line.
     * @param[in] _attrs  its hints.
     */
    void write_line(
        const std::string&    _text,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        m_flow_block(_text,
                     _attrs);

        return;
    }

private:
    /**
     * @brief Writes one block of text: a banded strip where it carries a
     *        `background` hint, a paragraph otherwise.
     *
     * @note Every block funnels through here, so a section header, a suite band
     *       and a callout are each a paragraph with a ground.
     *
     * @param[in] _text   the text.
     * @param[in] _attrs  the block's hints.
     */
    void m_flow_block(
        const std::string&    _text,
        const DDocAttributes& _attrs
    )
    {
        const DCanvasStyle _style = m_resolve(_attrs);
        const std::string  _bg    = attr_or(_attrs,
                                            doc_attr_background,
                                            std::string());

        // no ground: the ordinary flow path
        if (_bg.empty())
        {
            m_canvas->paragraph(_text,
                                _style);

            return;
        }

        DPdfColor _fill = DPdfColor::white();

        m_parse_hex_color(_bg,
                          _fill);

        m_canvas->band(_text,
                       _fill,
                       _style);

        return;
    }

    // hint resolution

    /**
     * @brief Resolves a block's style: the body style, or the registered style
     *        its `style` hint names, refined by whichever of the align, color,
     *        size, font, bold and italic hints it has.
     *
     * @param[in] _attrs  the block's hints.
     * @return the style.
     */
    D_NODISCARD
    DCanvasStyle m_resolve(
        const DDocAttributes& _attrs
    ) const
    {
        DCanvasStyle _style = m_body;

        // a registered style name replaces the base wholesale
        const std::string _name = attr_or(_attrs,
                                          doc_attr_style,
                                          std::string());

        if (!_name.empty())
        {
            style_map::const_iterator _it = m_styles.find(_name);

            // an unregistered name falls back to the body style, by design
            if (_it != m_styles.end())
            {
                _style = _it->second;
            }
        }

        _style.align = attr_align(_attrs,
                                  _style.align);

        const std::string _size = attr_or(_attrs,
                                          doc_attr_size,
                                          std::string());

        if (!_size.empty())
        {
            const double _points = std::atof(_size.c_str());

            if (_points > 0.0)
            {
                _style.font.size = static_cast<DPdfUnit>(_points);
            }
        }

        const std::string _color = attr_or(_attrs,
                                           doc_attr_color,
                                           std::string());

        if (!_color.empty())
        {
            m_parse_hex_color(_color,
                              _style.color);
        }

        _style.font.family = m_resolve_family(_attrs,
                                              _style.font.family);

        return _style;
    }

    /**
     * @brief Resolves the standard-14 face the font, bold and italic hints
     *        name.
     *
     * @note A `font` hint naming a family switches family; the flags then pick
     *       the weight and slope within it.
     *
     * @param[in] _attrs  the hints.
     * @param[in] _base   the face to start from.
     * @return the face.
     */
    D_NODISCARD static
    DPdfBaseFont m_resolve_family(
        const DDocAttributes& _attrs,
        DPdfBaseFont          _base
    )
    {
        const std::string _font = attr_or(_attrs,
                                          doc_attr_font,
                                          std::string());
        const bool        _bold = attr_flag(_attrs,
                                            doc_attr_bold,
                                            false);
        const bool        _ital = attr_flag(_attrs,
                                            doc_attr_italic,
                                            false);

        bool _mono  = m_is_courier(_base);
        bool _serif = m_is_times(_base);

        // a font hint names a FAMILY; the exact face comes from the flags
        if (!_font.empty())
        {
            _mono  = ( (_font == "mono")       ||
                       (_font == "monospace")  ||
                       (_font == "Courier")    ||
                       (_font == "courier") );
            _serif = ( (_font == "serif")  ||
                       (_font == "Times")  ||
                       (_font == "times") );
        }

        if (_mono)
        {
            if ( (_bold) &&
                 (_ital) )
            {
                return DPdfBaseFont::courier_bold_oblique;
            }

            if (_bold)
            {
                return DPdfBaseFont::courier_bold;
            }

            if (_ital)
            {
                return DPdfBaseFont::courier_oblique;
            }

            return DPdfBaseFont::courier;
        }

        if (_serif)
        {
            if ( (_bold) &&
                 (_ital) )
            {
                return DPdfBaseFont::times_bold_italic;
            }

            if (_bold)
            {
                return DPdfBaseFont::times_bold;
            }

            if (_ital)
            {
                return DPdfBaseFont::times_italic;
            }

            return DPdfBaseFont::times_roman;
        }

        if ( (_bold) &&
             (_ital) )
        {
            return DPdfBaseFont::helvetica_bold_oblique;
        }

        if (_bold)
        {
            return DPdfBaseFont::helvetica_bold;
        }

        if (_ital)
        {
            return DPdfBaseFont::helvetica_oblique;
        }

        // no hint at all keeps whatever the base style carried
        if ( (_font.empty())  &&
             (!_bold)         &&
             (!_ital) )
        {
            return _base;
        }

        return DPdfBaseFont::helvetica;
    }

    /**
     * @brief Tells whether a face is one of the four Courier faces.
     *
     * @param[in] _f  the face.
     * @return true if it is.
     */
    D_NODISCARD static
    bool m_is_courier(
        DPdfBaseFont _f
    ) D_NOEXCEPT
    {
        return ( (_f == DPdfBaseFont::courier)          ||
                 (_f == DPdfBaseFont::courier_bold)     ||
                 (_f == DPdfBaseFont::courier_oblique)  ||
                 (_f == DPdfBaseFont::courier_bold_oblique) );
    }

    /**
     * @brief Tells whether a face is one of the four Times faces.
     *
     * @param[in] _f  the face.
     * @return true if it is.
     */
    D_NODISCARD static
    bool m_is_times(
        DPdfBaseFont _f
    ) D_NOEXCEPT
    {
        return ( (_f == DPdfBaseFont::times_roman)   ||
                 (_f == DPdfBaseFont::times_bold)    ||
                 (_f == DPdfBaseFont::times_italic)  ||
                 (_f == DPdfBaseFont::times_bold_italic) );
    }

    /**
     * @brief Reads a "#RRGGBB" colour; any other spelling, a colour name
     *        included, is left unhonoured.
     *
     * @param[in]     _text  the colour's text.
     * @param[in,out] _out   the colour; unchanged unless the text is "#RRGGBB".
     */
    static
    void m_parse_hex_color(
        const std::string& _text,
        DPdfColor&         _out
    )
    {
        // only the six-digit hash form is recognised
        if ( (_text.size() != std::size_t(7)) ||
             (_text[0] != '#') )
        {
            return;
        }

        const int _r = m_hex_byte(_text[1],
                                  _text[2]);
        const int _g = m_hex_byte(_text[3],
                                  _text[4]);
        const int _b = m_hex_byte(_text[5],
                                  _text[6]);

        // a malformed digit pair leaves the base colour alone
        if ( (_r < 0)  ||
             (_g < 0)  ||
             (_b < 0) )
        {
            return;
        }

        _out = DPdfColor(static_cast<double>(_r) / 255.0,
                         static_cast<double>(_g) / 255.0,
                         static_cast<double>(_b) / 255.0);

        return;
    }

    /**
     * @brief Reads two hexadecimal digits as a byte.
     *
     * @param[in] _hi  the high digit.
     * @param[in] _lo  the low digit.
     * @return the byte, 0 to 255, or -1 if either is not a hexadecimal digit.
     */
    D_NODISCARD static
    int m_hex_byte(
        char _hi,
        char _lo
    ) D_NOEXCEPT
    {
        const int _h = m_hex_digit(_hi);
        const int _l = m_hex_digit(_lo);

        if ( (_h < 0) ||
             (_l < 0) )
        {
            return -1;
        }

        return ((_h * 16) + _l);
    }

    /**
     * @brief Reads one hexadecimal digit, either case.
     *
     * @param[in] _c  the digit.
     * @return its value, 0 to 15, or -1 if it is not one.
     */
    D_NODISCARD static
    int m_hex_digit(
        char _c
    ) D_NOEXCEPT
    {
        if ( (_c >= '0') &&
             (_c <= '9') )
        {
            return (_c - '0');
        }

        if ( (_c >= 'a') &&
             (_c <= 'f') )
        {
            return (_c - 'a' + 10);
        }

        if ( (_c >= 'A') &&
             (_c <= 'F') )
        {
            return (_c - 'A' + 10);
        }

        return -1;
    }

    /**
     * @brief Gives the overrides a cell carries: the zebra stripe first, the
     *        weakest, then whatever its own hints ask.
     *
     * @note A registered `style` supplies colour, font and alignment;
     *       `background`, `color` and `align` refine on top. A header cell is
     *       never striped.
     *
     * @param[in] _r  the cell's row in the grid, the header row 0.
     * @param[in] _c  its column.
     * @return the format.
     */
    D_NODISCARD
    DCellFormat m_cell_format_for(
        std::size_t _r,
        std::size_t _c
    ) const
    {
        DCellFormat _fmt;

        const bool _is_header = ( (m_have_header) &&
                                  (_r == std::size_t(0)) );

        // the stripe is the weakest layer: data rows only, alternating
        if ( (m_zebra)      &&
             (!_is_header)  &&
             ((_r % std::size_t(2)) == std::size_t(0)) )
        {
            _fmt.has_fill = true;
            _fmt.fill     = m_zebra_fill;
        }

        // a row or column the bags do not reach keeps just the stripe
        if ( (_r >= m_attrs.size()) ||
             (_c >= m_attrs[_r].size()) )
        {
            return _fmt;
        }

        const DDocAttributes& _bag = m_attrs[_r][_c];

        // a registered style name seeds colour / font / alignment
        const std::string _name = attr_or(_bag,
                                          doc_attr_style,
                                          std::string());

        if (!_name.empty())
        {
            style_map::const_iterator _it = m_styles.find(_name);

            if (_it != m_styles.end())
            {
                _fmt.has_text_color = true;
                _fmt.text_color     = _it->second.color;
                _fmt.has_font       = true;
                _fmt.font           = _it->second.font;
                _fmt.has_align      = true;
                _fmt.align          = _it->second.align;
            }
        }

        // an explicit background beats the stripe
        const std::string _bg = attr_or(_bag,
                                        doc_attr_background,
                                        std::string());

        if (!_bg.empty())
        {
            DPdfColor _fill = _fmt.has_fill ? _fmt.fill : DPdfColor::white();

            m_parse_hex_color(_bg,
                              _fill);

            _fmt.has_fill = true;
            _fmt.fill     = _fill;
        }

        const std::string _fg = attr_or(_bag,
                                        doc_attr_color,
                                        std::string());

        if (!_fg.empty())
        {
            DPdfColor _text =
                _fmt.has_text_color ? _fmt.text_color : DPdfColor::black();

            m_parse_hex_color(_fg,
                              _text);

            _fmt.has_text_color = true;
            _fmt.text_color     = _text;
        }

        // an alignment hint always wins over a style's default
        if (attr_has(_bag,
                     doc_attr_align))
        {
            _fmt.has_align = true;
            _fmt.align     = attr_align(_bag,
                                        _fmt.align);
        }

        return _fmt;
    }

    /**
     * @brief Drops every buffered row and hint.
     */
    void m_clear_table()
    {
        m_grid.clear();
        m_attrs.clear();
        m_row.clear();
        m_row_attrs.clear();
        m_have_header = false;

        return;
    }

    // state
    //   Declared in initialiser-list order.

    std::unique_ptr<DPdfCanvas> m_owned;        // when this renderer owns one
    DPdfCanvas*                 m_canvas;       // owned or borrowed
    style_map                   m_styles;       // name -> DCanvasStyle
    DCanvasStyle                m_body;         // what every block starts from

    grid_type                   m_grid;         // buffered table, header first
    attr_grid                   m_attrs;        // per-cell hint bags, parallel
    row_type                    m_row;          // the row being assembled
    attr_row                    m_row_attrs;    // its hint bags
    bool                        m_have_header;

    bool                        m_zebra;        // stripe alternate data rows?
    DPdfColor                   m_zebra_fill;

    size_type                   m_list_depth;
    std::vector<bool>           m_ordered;
    std::vector<size_type>      m_counter;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_PDF_CANVAS_DOCUMENT_RENDERER_HPP
