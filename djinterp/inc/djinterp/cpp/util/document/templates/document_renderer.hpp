/*******************************************************************************
* djinterp [utility]                                       document_renderer.hpp
*
* The dialect boundary of the document-template subframework.
*   A document template (table, title page, table of contents, update section)
* is a pure content model; it names blocks and hints and knows nothing of text
* vs PDF vs HTML. A DDocumentRenderer is the other half: a per-dialect back end
* that turns those semantic calls into bytes. Templates drive a renderer; a
* renderer realises them. Swap the renderer, change the dialect - the template
* is untouched.
*
*   A semantic sink, not a tree. The protocol is imperative (begin_table /
* table_column / begin_row / cell / end_row / end_table, heading, paragraph,
* rule, ...), exactly as DPdfTemplate's flow surface and DDocumentWriter's tree
* surface are imperative. No intermediate document object is materialised: a
* template streams events, the renderer places them. This is a cold assembly
* path (a whole document is built once, then serialised), so - like
* DPdfBackend - the renderer is a genuine runtime plug-in and a virtual base is
* the right tool, not compile-time dispatch.
*
*   Hints are advisory. Every call carries a DDocAttributes bag; a renderer
* reads the keys it understands (`align`, `style`, `font`, `color`, `width`,
* ...) and ignores the rest. A `.txt` renderer never consults `font`; an HTML or
* PDF renderer does. That is the whole of "dialect-agnostic": the template
* offers semantics plus hints, the renderer decides realisation.
*
*   One primitive, many defaults. The single pure-virtual is `write_line`; every
* other method has a default that funnels to it or is a no-op, so a minimal back
* end implements one function and gets headings, paragraphs, lists, and
* key-values as plain lines (silently dropping rules, spacing, and tables until
* it overrides them). A richer back end overrides only what it improves.
* DPlainDocumentRenderer (section 2) is the reference realisation: the
* plain-text / console dialect, complete with a monospace table engine, and the
* thing that makes a DDocumentTable demonstrable out of the box.
*
*   Portability. C++11 baseline (std::string / std::vector + a virtual base); no
* third-party dependency.
*
* HOW TO USE
* ----------
*   Hand a renderer to a template's render(), then read what it produced;
* DPlainDocumentRenderer is the plain-text one:
*
*     DPlainDocumentRenderer out;
*
*     table.render(out);
*     std::string text = out.str();
*
*   A new dialect derives from DDocumentRenderer and overrides write_line, then
* whatever it renders better.
*
* OPTIONS
* -------
*   The renderer, which chooses the dialect; the hints each call carries.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/document/templates/document_renderer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.11
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RENDERER (DDocumentRenderer)
    --------------------------------
2.  THE PLAIN RENDERER (DPlainDocumentRenderer)
    -------------------------------------------
*/

#ifndef DJINTERP_UTIL_DOCUMENT_TEMPLATES_DOCUMENT_RENDERER_HPP
#define DJINTERP_UTIL_DOCUMENT_TEMPLATES_DOCUMENT_RENDERER_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <limits>   // std::numeric_limits
#include <string>   // std::string, std::to_string
#include <vector>   // std::vector
// djinterp
#include "../../../djinterp.hpp"           // framework root
#include "./document_attributes.hpp"       // DDocAttributes, attr_*,
                                           // DTextAlignment
#include "../../output/output_stream.hpp"  // DOutputStream: write_to


NS_DJINTERP


//==============================================================================
// 1.  THE RENDERER (DDocumentRenderer)
//==============================================================================

// DDocumentRenderer
//   class: the abstract per-dialect back end a document template renders into.
// A template calls the semantic methods (heading / paragraph / the table
// group / ...); a concrete renderer turns them into a document in one format.
// Every method but `write_line` has a default (a funnel to write_line, or a
// no-op), so a back end may implement as little as the one primitive.  Each
// call carries a DDocAttributes hint bag the renderer honours or ignores.
class DDocumentRenderer
{
public:
    // ~DDocumentRenderer
    //   destructor: virtual, for deletion through a DDocumentRenderer*.
    virtual
    ~DDocumentRenderer() = default;

    // document frame

    /**
     * @brief Opens the whole document: where a streaming dialect writes its
     *        preamble, an HTML <head> or a PDF's first page. The default does
     *        nothing.
     */
    virtual
    void begin_document(
        const DDocAttributes&
    )
    {
        return;
    }

    /**
     * @brief Closes the whole document: where a streaming dialect writes its
     *        epilogue. The default does nothing.
     */
    virtual
    void end_document()
    {
        return;
    }

    // blocks

    /**
     * @brief Writes a section title; a dialect decorates it, with an underline,
     *        an h1 or a \section. The default writes the text as one line.
     *
     * @param[in] _text   the title.
     * @param[in] _attrs  the block's hints.
     */
    virtual
    void heading(
        std::size_t           /*_level*/,
        const std::string&    _text,
        const DDocAttributes& _attrs
    )
    {
        write_line(_text,
                   _attrs);

        return;
    }

    /**
     * @brief Writes a block of running text. The default writes it as one line.
     *
     * @param[in] _text   the text.
     * @param[in] _attrs  the block's hints.
     */
    virtual
    void paragraph(
        const std::string&    _text,
        const DDocAttributes& _attrs
    )
    {
        write_line(_text,
                   _attrs);

        return;
    }

    /**
     * @brief Writes a labelled value, such as "Author: teer". The default
     *        writes "key: value" as one line.
     *
     * @param[in] _key    the label.
     * @param[in] _value  the value.
     * @param[in] _attrs  the block's hints.
     */
    virtual
    void key_value(
        const std::string&    _key,
        const std::string&    _value,
        const DDocAttributes& _attrs
    )
    {
        write_line(_key + ": " + _value,
                   _attrs);

        return;
    }

    /**
     * @brief Writes a horizontal separator. The default writes nothing; a
     *        dialect draws its own.
     */
    virtual
    void rule(
        const DDocAttributes&
    )
    {
        return;
    }

    /**
     * @brief Writes blank vertical space, in points or a dialect's own unit.
     *        The default writes nothing.
     */
    virtual
    void vertical_space(
        double /*_amount*/,
        const DDocAttributes&
    )
    {
        return;
    }

    /**
     * @brief Forces the content that follows onto a new page. The default does
     *        nothing, as a continuous dialect has no pages.
     */
    virtual
    void page_break()
    {
        return;
    }

    // lists

    /**
     * @brief Opens a list, ordered or not; a list nests by opening another
     *        inside an item's scope. The default does nothing.
     */
    virtual
    void begin_list(
        bool /*_ordered*/,
        const DDocAttributes&
    )
    {
        return;
    }

    /**
     * @brief Writes one list item. The default writes it as one line.
     *
     * @param[in] _text   the item's text.
     * @param[in] _attrs  the item's hints.
     */
    virtual
    void list_item(
        const std::string&    _text,
        const DDocAttributes& _attrs
    )
    {
        write_line(_text,
                   _attrs);

        return;
    }

    /**
     * @brief Closes the innermost list. The default does nothing.
     */
    virtual
    void end_list()
    {
        return;
    }

    // tables
    //   A table is streamed: begin_table, then one table_column per column
    // (its header text and per-column hints such as `align` / `width`), then a
    // begin_row / cell.../ end_row for each data row, then end_table.  Headers
    // are declared once, up front; rows carry data only.  Defaults are no-ops,
    // so a dialect without a table notion drops the table cleanly.

    /**
     * @brief Opens a table, streamed: a table_column per column, then
     *        begin_row, the cells and end_row for each data row, then
     *        end_table. The defaults do nothing, so a dialect without tables
     *        drops them cleanly.
     */
    virtual
    void begin_table(
        const DDocAttributes&
    )
    {
        return;
    }

    /**
     * @brief Declares a column, with its header's text and its hints, such as
     *        `align` and `width`; columns are declared once, up front.
     */
    virtual
    void table_column(
        const std::string& /*_header*/,
        const DDocAttributes&
    )
    {
        return;
    }

    /**
     * @brief Opens a data row.
     */
    virtual
    void begin_row(
        const DDocAttributes&
    )
    {
        return;
    }

    /**
     * @brief Writes one cell of the open row.
     */
    virtual
    void cell(
        const std::string& /*_text*/,
        const DDocAttributes&
    )
    {
        return;
    }

    /**
     * @brief Closes the open row.
     */
    virtual
    void end_row()
    {
        return;
    }

    /**
     * @brief Closes the table.
     */
    virtual
    void end_table()
    {
        return;
    }

protected:
    /**
     * @brief Writes text as one line in the target format, honouring whichever
     *        of the hints it understands: the one primitive a renderer must
     *        supply, which the block defaults funnel into.
     *
     * @param[in] _text   the line.
     * @param[in] _attrs  the hints.
     */
    virtual
    void write_line(
        const std::string&    _text,
        const DDocAttributes& _attrs
    ) = 0;
};


//==============================================================================
// 2.  THE PLAIN RENDERER (DPlainDocumentRenderer)
//==============================================================================

// DPlainDocumentRenderer
//   class: the plain-text / console realisation of DDocumentRenderer - the
// reference dialect, and the one that makes a DDocumentTable renderable with
// no other back end present.  It accumulates a byte buffer: headings gain an
// underline, lists indent by depth, a rule is a run of dashes, a page break is
// a form feed, and tables are laid out as aligned monospace columns (widths
// computed from headers, cells, and any `width` hint; each column padded to
// its `align`).  Presentation hints with no plain-text meaning - `font`,
// `color`, `style` - are ignored, as the design intends.
class DPlainDocumentRenderer : public DDocumentRenderer
{
public:
    // public type aliases

    using size_type = std::size_t;

    // construction

    /**
     * @brief Constructs a plain-text renderer with an empty document.
     */
    DPlainDocumentRenderer()
        : m_out(),
          m_ordered(),
          m_counter(),
          m_headers(),
          m_aligns(),
          m_hints(),
          m_rows(),
          m_row()
    {}

    // result

    /**
     * @brief Gives the document written so far.
     *
     * @return the text.
     */
    D_NODISCARD
    const std::string& str() const D_NOEXCEPT
    {
        return m_out;
    }

    /**
     * @brief Writes the document so far to a stream: the console, a file, a
     *        dj_string, a caller's array, several at once.
     *
     * @param[in,out] _os  the stream, which keeps why it fell short.
     * @return true only if every byte arrived.
     */
    bool write_to(
        DOutputStream& _os
    ) const D_NOEXCEPT
    {
        return _os.write(m_out.data(),
                         m_out.size());
    }

    /**
     * @brief Discards the document written so far, and any table or list still
     *        open.
     */
    void clear()
    {
        m_out.clear();
        m_ordered.clear();
        m_counter.clear();
        m_clear_table();

        return;
    }

    // overrides

    /**
     * @brief Writes a title on a line of its own, after a blank line if
     *        anything came before; levels 1 and 2 gain an underline of '=' and
     *        '-'.
     *
     * @param[in] _level  the level, 1 for the outermost.
     * @param[in] _text   the title.
     */
    void heading(
        std::size_t           _level,
        const std::string&    _text,
        const DDocAttributes& /*_attrs*/
    ) D_OVERRIDE
    {
        // separate a heading from preceding content
        if (!m_out.empty())
        {
            m_out += '\n';
        }

        m_out += _text;
        m_out += '\n';

        // levels 1 and 2 gain a full-width underline ('=' then '-')
        if (_level <= size_type(2))
        {
            const char _u = (_level <= size_type(1)) ? '=' : '-';

            m_out += std::string(m_display_width(_text),
                                 _u);
            m_out += '\n';
        }

        return;
    }

    /**
     * @brief Writes a line of '-': as many as the `width` hint says, or 64.
     *
     * @param[in] _attrs  the hints.
     */
    void rule(
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        size_type _w = m_parse_size(attr_or(_attrs,
                                            doc_attr_width,
                                            std::string()));

        // no width hint: a sensible default page-width rule
        if (_w == size_type(0))
        {
            _w = m_default_rule_cells;
        }

        m_out += std::string(_w,
                             '-');
        m_out += '\n';

        return;
    }

    /**
     * @brief Writes a blank line; the amount means nothing in monospace.
     */
    void vertical_space(
        double                /*_amount*/,
        const DDocAttributes& /*_attrs*/
    ) D_OVERRIDE
    {
        // a plain blank line: the magnitude is meaningless in monospace
        m_out += '\n';

        return;
    }

    /**
     * @brief Writes a form feed, the plain-text page break.
     */
    void page_break() D_OVERRIDE
    {
        // the conventional plain-text page break
        m_out += '\f';

        return;
    }

    /**
     * @brief Opens a list, nested in any list already open.
     *
     * @param[in] _ordered  true to number its items, false to bullet them with
     *                      '-'.
     */
    void begin_list(
        bool                  _ordered,
        const DDocAttributes& /*_attrs*/
    ) D_OVERRIDE
    {
        m_ordered.push_back(_ordered);
        m_counter.push_back(size_type(0));

        return;
    }

    /**
     * @brief Writes a list item, numbered or bulleted, indented two spaces for
     *        each level past the first; an item outside any list writes at the
     *        margin.
     *
     * @param[in] _text  the item's text.
     */
    void list_item(
        const std::string&    _text,
        const DDocAttributes& /*_attrs*/
    ) D_OVERRIDE
    {
        const size_type _depth = m_ordered.size();

        // an item outside any list still renders, at depth 0
        const size_type _indent =
            (_depth > size_type(0)) ? ((_depth - size_type(1)) * m_list_indent)
                                    : size_type(0);

        m_out += std::string(_indent,
                             ' ');

        // ordered lists number their items; unordered use a bullet
        if ( (_depth > size_type(0)) &&
             (m_ordered.back()) )
        {
            ++m_counter.back();
            m_out += std::to_string(m_counter.back());
            m_out += ". ";
        }
        else
        {
            m_out += "- ";
        }

        m_out += _text;
        m_out += '\n';

        return;
    }

    /**
     * @brief Closes the innermost list; with none open, does nothing.
     */
    void end_list() D_OVERRIDE
    {
        // close the innermost list, if any
        if (!m_ordered.empty())
        {
            m_ordered.pop_back();
            m_counter.pop_back();
        }

        return;
    }

    /**
     * @brief Opens a table, dropping any state left from before.
     */
    void begin_table(
        const DDocAttributes& /*_attrs*/
    ) D_OVERRIDE
    {
        m_clear_table();

        return;
    }

    /**
     * @brief Declares a column: its header and its hints, `align` and `width`
     *        among them.
     *
     * @param[in] _header  the header's text.
     * @param[in] _attrs   the column's hints.
     */
    void table_column(
        const std::string&    _header,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        m_headers.push_back(_header);
        m_aligns.push_back(attr_align(_attrs,
                                      DTextAlignment::left));
        m_hints.push_back(
            m_parse_size(attr_or(_attrs,
                                 doc_attr_width,
                                 std::string())));

        return;
    }

    /**
     * @brief Opens a data row.
     */
    void begin_row(
        const DDocAttributes& /*_attrs*/
    ) D_OVERRIDE
    {
        m_row.clear();

        return;
    }

    /**
     * @brief Adds a cell to the open row.
     *
     * @param[in] _text  the cell's text.
     */
    void cell(
        const std::string&    _text,
        const DDocAttributes& /*_attrs*/
    ) D_OVERRIDE
    {
        m_row.push_back(_text);

        return;
    }

    /**
     * @brief Closes the open row, buffering it.
     */
    void end_row() D_OVERRIDE
    {
        m_rows.push_back(m_row);
        m_row.clear();

        return;
    }

    /**
     * @brief Writes the buffered table: the header row, a row of dashes under
     *        it, then the data rows, each cell padded to its column; an empty
     *        table writes nothing.
     */
    void end_table() D_OVERRIDE
    {
        const size_type _cols = m_column_count();

        // an empty table emits nothing
        if (_cols == size_type(0))
        {
            m_clear_table();

            return;
        }

        std::vector<size_type> _widths = m_computed_widths(_cols);

        // header row
        m_emit_row(m_headers,
                   _widths,
                   _cols);

        // header underline: dashes per column, joined at the separators
        std::string _rule;
        size_type   _c = 0;

        for (_c = 0; _c < _cols; ++_c)
        {
            if (_c > size_type(0))
            {
                _rule += m_rule_join;
            }

            _rule += std::string(_widths[_c],
                                 '-');
        }

        m_out += _rule;
        m_out += '\n';

        // data rows
        size_type _r = 0;

        for (_r = 0; _r < m_rows.size(); ++_r)
        {
            m_emit_row(m_rows[_r],
                       _widths,
                       _cols);
        }

        m_clear_table();

        return;
    }

protected:
    /**
     * @brief Appends text and a newline.
     *
     * @param[in] _text  the line.
     */
    void write_line(
        const std::string&    _text,
        const DDocAttributes& /*_attrs*/
    ) D_OVERRIDE
    {
        m_out += _text;
        m_out += '\n';

        return;
    }

private:
    // table layout helpers

    /**
     * @brief Gives the table's width: the declared columns, widened to the
     *        widest data row, so a ragged row is never cut.
     *
     * @return how many columns.
     */
    D_NODISCARD
    size_type m_column_count() const
    {
        size_type _cols = m_headers.size();
        size_type _r    = 0;

        for (_r = 0; _r < m_rows.size(); ++_r)
        {
            if (m_rows[_r].size() > _cols)
            {
                _cols = m_rows[_r].size();
            }
        }

        return _cols;
    }

    /**
     * @brief Gives each column's print width: the widest of its header, its
     *        cells and its `width` hint.
     *
     * @param[in] _cols  how many columns.
     * @return the widths.
     */
    D_NODISCARD
    std::vector<size_type> m_computed_widths(
        size_type _cols
    ) const
    {
        std::vector<size_type> _w(_cols,
                                  size_type(0));
        size_type              _c = 0;

        // seed from headers and per-column hints
        for (_c = 0; _c < _cols; ++_c)
        {
            if (_c < m_headers.size())
            {
                _w[_c] = m_display_width(m_headers[_c]);
            }

            if ( (_c < m_hints.size()) &&
                 (m_hints[_c] > _w[_c]) )
            {
                _w[_c] = m_hints[_c];
            }
        }

        // widen to the data
        size_type _r = 0;

        for (_r = 0; _r < m_rows.size(); ++_r)
        {
            for (_c = 0; _c < m_rows[_r].size(); ++_c)
            {
                const size_type _cw = m_display_width(m_rows[_r][_c]);

                if (_cw > _w[_c])
                {
                    _w[_c] = _cw;
                }
            }
        }

        return _w;
    }

    /**
     * @brief Appends one row, each cell padded to its column's width and
     *        alignment and joined by the separator.
     *
     * @note A short row is padded with empty cells; past the declared columns,
     *       alignment falls back to left.
     *
     * @param[in] _cells   the row's cells.
     * @param[in] _widths  the column widths.
     * @param[in] _cols    how many columns.
     */
    void m_emit_row(
        const std::vector<std::string>& _cells,
        const std::vector<size_type>&   _widths,
        size_type                       _cols
    )
    {
        std::string _line;
        size_type   _c = 0;

        for (_c = 0; _c < _cols; ++_c)
        {
            if (_c > size_type(0))
            {
                _line += m_col_sep;
            }

            const std::string    _text  =
                (_c < _cells.size()) ? _cells[_c] : std::string();
            const DTextAlignment _align =
                (_c < m_aligns.size()) ? m_aligns[_c] : DTextAlignment::left;

            _line += m_pad_cell(_text,
                                _widths[_c],
                                _align);
        }

        m_out += _line;
        m_out += '\n';

        return;
    }

    /**
     * @brief Drops every buffered column and row.
     */
    void m_clear_table()
    {
        m_headers.clear();
        m_aligns.clear();
        m_hints.clear();
        m_rows.clear();
        m_row.clear();

        return;
    }

    // small static helpers

    /**
     * @brief Gives a string's print width: bytes, not glyphs, exact for ASCII,
     *        as test output is; wide characters are a refinement to come.
     *
     * @param[in] _s  the string.
     * @return the width.
     */
    D_NODISCARD static
    size_type m_display_width(
        const std::string& _s
    )
    {
        return _s.size();
    }

    /**
     * @brief Pads text to a width under an alignment; justify pads as left does
     *        for a single cell.
     *
     * @param[in] _text   the text.
     * @param[in] _width  the width.
     * @param[in] _align  the alignment.
     * @return the padded text; text already too wide comes back as it is, never
     *         cut.
     */
    D_NODISCARD static
    std::string m_pad_cell(
        const std::string& _text,
        size_type          _width,
        DTextAlignment     _align
    )
    {
        const size_type _len = m_display_width(_text);

        // nothing to pad when the cell already fills (or overflows) the column
        if (_len >= _width)
        {
            return _text;
        }

        const size_type _pad = _width - _len;

        if (_align == DTextAlignment::right)
        {
            return std::string(_pad,
                               ' ') + _text;
        }

        if (_align == DTextAlignment::center)
        {
            const size_type _left = _pad / size_type(2);

            return std::string(_left,
                               ' ') + _text +
                   std::string(_pad - _left,
                               ' ');
        }

        // left / justify
        return _text + std::string(_pad,
                                   ' ');
    }

    /**
     * @brief Reads a string's leading unsigned decimal, as a hint's size.
     *
     * @param[in] _s  the string.
     * @return the number, or 0 where it starts with no digit, as an absent or
     *         non-numeric hint does; a number too large for size_type gives
     *         its maximum, as C's d_doc_parse_size does.
     */
    D_NODISCARD static
    size_type m_parse_size(
        const std::string& _s
    )
    {
        size_type _v = 0;
        size_type _i = 0;

        while ( (_i < _s.size())  &&
                (_s[_i] >= '0')   &&
                (_s[_i] <= '9') )
        {
            const size_type _d = static_cast<size_type>(_s[_i] - '0');

            // saturate rather than wrap
            if (_v > (((std::numeric_limits<size_type>::max)() - _d) /
                      size_type(10)))
            {
                return (std::numeric_limits<size_type>::max)();
            }

            _v = (_v * size_type(10)) + _d;
            ++_i;
        }

        return _v;
    }

    // layout constants

    // m_col_sep / m_rule_join
    //   the inter-column separator and its matching run in the header rule.
    // constexpr pointers to string literals - initialised in class, so no
    // out-of-class definition and no inline-variable dependency.
    static D_CONSTEXPR_VAR const char* m_col_sep   = " | ";
    static D_CONSTEXPR_VAR const char* m_rule_join = "-+-";

    // m_list_indent
    //   spaces of indent per list nesting level.
    static D_CONSTEXPR_VAR size_type m_list_indent = size_type(2);

    // m_default_rule_cells
    //   the width of a rule that carries no `width` hint.
    static D_CONSTEXPR_VAR size_type m_default_rule_cells = size_type(64);

    // storage

    std::string                           m_out;       // the document so far

    std::vector<bool>                     m_ordered;   // list-nesting: ordered?
    std::vector<size_type>                m_counter;   // list-nesting: item no.

    std::vector<std::string>              m_headers;   // table: column headers
    std::vector<DTextAlignment>           m_aligns;    // table: column aligns
    std::vector<size_type>                m_hints;     // table: width hints
    std::vector<std::vector<std::string>> m_rows;      // table: buffered rows
    std::vector<std::string>              m_row;       // table: row in progress
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_TEMPLATES_DOCUMENT_RENDERER_HPP
