/*******************************************************************************
* djinterp [utility]                                          document_table.hpp
*
* A dialect-agnostic table for documents.
*   DDocumentTable is a pure content model - columns (each a header plus
* alignment / width / style hints) and rows of string cells - with a single
* render() that streams the table through a DDocumentRenderer. It computes no
* widths, escapes nothing, and knows no format: it declares the columns, opens a
* row per record, emits a cell per value, and lets the renderer decide
* realisation. The plain renderer lays it out as aligned monospace columns; an
* HTML renderer would emit <table>; a Markdown one a pipe table; a PDF one a
* ruled grid - all from this one model.
*
*   Hints, not styling. A column carries typed conveniences (a DTextAlignment, a
* width, a style name) that render() folds into the per-column DDocAttributes
* the renderer reads. A dialect that cannot honour a hint ignores it: a `.txt`
* table drops the style name and keeps the alignment; an HTML table keeps both.
* Extra, dialect-specific hints (a colour, say) go in a column's `extra` bag and
* ride along untouched.
*
*   Where layout lives. Column widths, padding, and separators are the
* RENDERER's business, not the table's - so the same DDocumentTable is exact in
* monospace and idiomatic in HTML without the model knowing either. This is the
* division the subframework rests on: the template supplies structure and hints;
* the renderer supplies the dialect.
*
*   Portability. C++11 baseline (matches DDocumentRenderer).
*
* HOW TO USE
* ----------
*   Make a table, add rows, and render it:
*
*     DDocumentTable t = make_document_table({ "name", "result" });
*
*     t.add_row({ "parse", "pass" });
*     std::string text = t.to_string();          // plain text
*
* OPTIONS
* -------
*   Each column's alignment, width and style, and the caption, set at run time;
* the renderer, which chooses the dialect.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/document/templates/document_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.11
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  COLUMNS (DDocumentColumn)
    -------------------------
2.  THE TABLE (DDocumentTable)
    --------------------------
3.  MAKING ONE (make_document_table)
    --------------------------------
*/

#ifndef DJINTERP_UTIL_DOCUMENT_TEMPLATES_DOCUMENT_TABLE_HPP
#define DJINTERP_UTIL_DOCUMENT_TEMPLATES_DOCUMENT_TABLE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>           // std::size_t
#include <initializer_list>  // std::initializer_list
#include <string>            // std::string, std::to_string
#include <vector>            // std::vector
// djinterp
#include "../../../djinterp.hpp"      // framework root
#include "./document_attributes.hpp"  // DDocAttributes, doc_attr_*,
                                      // DTextAlignment
#include "./document_renderer.hpp"    // DDocumentRenderer,
                                      // DPlainDocumentRenderer


NS_DJINTERP


//==============================================================================
// 1.  COLUMNS (DDocumentColumn)
//==============================================================================

// DDocumentColumn
//   struct: one table column - a header label and the hints that govern its
// cells.  `align` and `width` (0 = size to content) and `style` (a renderer
// style name, "" = none) are the common ones, folded into DDocAttributes at
// render time; `extra` carries any further dialect-specific hints verbatim.
struct DDocumentColumn
{
    std::string    header;
    DTextAlignment align;
    std::size_t    width;    // 0 = auto (size to content)
    std::string    style;    // renderer style name ("" = none)
    DDocAttributes extra;    // further hints, passed through untouched

    // DDocumentColumn
    //   constructor: an empty, left-aligned, auto-width column.
    DDocumentColumn()
        : header(),
          align(DTextAlignment::left),
          width(0),
          style(),
          extra()
    {}

    // DDocumentColumn
    //   constructor: a column with a header and (optionally) an alignment,
    // width, and style name.
    explicit DDocumentColumn(
        std::string    _header,
        DTextAlignment _align = DTextAlignment::left,
        std::size_t    _width = 0,
        std::string    _style = std::string()
    )
        : header(static_cast<std::string&&>(_header)),
          align(_align),
          width(_width),
          style(static_cast<std::string&&>(_style)),
          extra()
    {}
};


//==============================================================================
// 2.  THE TABLE (DDocumentTable)
//==============================================================================

// DDocumentTable
//   class: a table as a content model - an ordered list of document_columns
// and an ordered list of string-cell rows, plus an optional caption and a
// table-level hint bag.  render() streams it through a DDocumentRenderer;
// to_string() renders it through the plain renderer for text / debugging.
//
// Usage:
//   DDocumentTable _t;
//   _t.add_column("Module")
//     .add_column("Units", DTextAlignment::right)
//     .add_column("Pass",  DTextAlignment::right);
//   _t.add_row({ "color", "12", "12" });
//   _t.add_row({ "table", "40", "39" });
//   DPlainDocumentRenderer _r;
//   _t.render(_r);                       // or: std::string s = _t.to_string();
class DDocumentTable
{
public:
    // public type aliases

    using size_type   = std::size_t;
    using column_type = DDocumentColumn;
    using row_type    = std::vector<std::string>;

    // construction / configuration

    // DDocumentTable
    //   constructor: an empty table (no columns, no rows, no caption).
    DDocumentTable()
        : m_columns(),
          m_rows(),
          m_caption(),
          m_caption_level(m_default_caption_level),
          m_attrs()
    {}

    // set_caption
    //   set a caption emitted (as a heading at _level) above the table; an
    // empty caption emits nothing.  Returns *this for fluent assembly.
    DDocumentTable& set_caption(
        std::string _caption,
        size_type   _level = m_default_caption_level
    )
    {
        m_caption       = static_cast<std::string&&>(_caption);
        m_caption_level = _level;

        return *this;
    }

    // set_attr
    //   bind a table-level hint (e.g. a `style` for the whole table), passed to
    // the renderer's begin_table.  Returns *this.
    DDocumentTable& set_attr(
        const std::string& _key,
        const std::string& _value
    )
    {
        m_attrs.set(_key,
                    _value);

        return *this;
    }

    // attributes
    //   the table-level hint bag (mutable), for callers wanting direct access.
    D_NODISCARD DDocAttributes& attributes() D_NOEXCEPT
    {
        return m_attrs;
    }

    D_NODISCARD const DDocAttributes& attributes() const D_NOEXCEPT
    {
        return m_attrs;
    }

    // columns

    // add_column
    //   append a column with a header and optional alignment / width / style.
    // Returns *this for fluent assembly.
    DDocumentTable& add_column(
        std::string    _header,
        DTextAlignment _align = DTextAlignment::left,
        size_type      _width = 0,
        std::string    _style = std::string()
    )
    {
        m_columns.push_back(
            DDocumentColumn(static_cast<std::string&&>(_header),
                            _align,
                            _width,
                            static_cast<std::string&&>(_style)));

        return *this;
    }

    // add_column
    //   append an already-built column.  Returns *this.
    DDocumentTable& add_column(
        DDocumentColumn _column
    )
    {
        m_columns.push_back(static_cast<DDocumentColumn&&>(_column));

        return *this;
    }

    // columns
    //   the column list (read-only).
    D_NODISCARD const std::vector<DDocumentColumn>& columns() const D_NOEXCEPT
    {
        return m_columns;
    }

    // rows

    // add_row
    //   append a row of cells.  A row shorter than the column list is padded
    // with empty cells by the renderer; a longer one widens the table.  Returns
    // *this for fluent assembly.
    DDocumentTable& add_row(
        row_type _cells
    )
    {
        m_rows.push_back(static_cast<row_type&&>(_cells));

        return *this;
    }

    // add_row
    //   inline-cells convenience over the vector form.
    DDocumentTable& add_row(
        std::initializer_list<std::string> _cells
    )
    {
        m_rows.push_back(row_type(_cells.begin(),
                                  _cells.end()));

        return *this;
    }

    // rows
    //   the row list (read-only).
    D_NODISCARD const std::vector<row_type>& rows() const D_NOEXCEPT
    {
        return m_rows;
    }

    // queries

    D_NODISCARD size_type column_count() const D_NOEXCEPT
    {
        return m_columns.size();
    }

    D_NODISCARD size_type row_count() const D_NOEXCEPT
    {
        return m_rows.size();
    }

    D_NODISCARD bool empty() const D_NOEXCEPT
    {
        return ( (m_columns.empty()) &&
                 (m_rows.empty()) );
    }

    // render / to_string

    // render
    //   stream the table through _renderer: the optional caption, then
    // begin_table, one table_column per column (carrying its folded hints),
    // one begin_row / cell.../ end_row per row (each cell tagged with its
    // column's style), then end_table.  The renderer decides layout.
    void render(
        DDocumentRenderer& _renderer
    ) const
    {
        // the caption rides above the table, as a heading
        if (!m_caption.empty())
        {
            _renderer.heading(m_caption_level,
                              m_caption,
                              DDocAttributes());
        }

        // per-column hint bags, built once and reused across every row
        std::vector<DDocAttributes> _col_attrs;
        std::vector<DDocAttributes> _cell_attrs;

        m_build_column_attrs(_col_attrs,
                             _cell_attrs);

        _renderer.begin_table(m_attrs);

        // declare the columns (header + alignment / width / style hints)
        size_type _c = 0;

        for (_c = 0; _c < m_columns.size(); ++_c)
        {
            _renderer.table_column(m_columns[_c].header,
                                   _col_attrs[_c]);
        }

        // emit the data rows
        size_type _r = 0;

        for (_r = 0; _r < m_rows.size(); ++_r)
        {
            _renderer.begin_row(DDocAttributes());

            const row_type& _row = m_rows[_r];
            size_type       _k   = 0;

            for (_k = 0; _k < _row.size(); ++_k)
            {
                // a cell inherits its column's style when one exists; cells
                // past the declared columns carry no style
                _renderer.cell(
                    _row[_k],
                    (_k < _cell_attrs.size()) ? _cell_attrs[_k]
                                              : DDocAttributes());
            }

            _renderer.end_row();
        }

        _renderer.end_table();

        return;
    }

    // to_string
    //   the table rendered through the plain (monospace) renderer - the
    // convenient text face, and the one used in tests.
    D_NODISCARD std::string to_string() const
    {
        DPlainDocumentRenderer _r;

        render(_r);

        return _r.str();
    }

private:
    // m_build_column_attrs
    //   fold each column's typed hints into two DDocAttributes vectors: the
    // per-column bag handed to table_column (alignment + width + style + the
    // column's `extra`), and the per-column cell bag handed to each cell (its
    // style alone).  Built once per render, not per cell.
    void m_build_column_attrs(
        std::vector<DDocAttributes>& _col_attrs,
        std::vector<DDocAttributes>& _cell_attrs
    ) const
    {
        _col_attrs.reserve(m_columns.size());
        _cell_attrs.reserve(m_columns.size());

        size_type _c = 0;

        for (_c = 0; _c < m_columns.size(); ++_c)
        {
            const DDocumentColumn& _col = m_columns[_c];

            // start the column bag from any dialect-specific extras, then layer
            // the typed hints on top
            DDocAttributes _ca = _col.extra;

            _ca.set(doc_attr_align,
                    std::string(align_to_string(_col.align)));

            // a width of 0 means "size to content" - no hint emitted
            if (_col.width > size_type(0))
            {
                _ca.set(doc_attr_width,
                        std::to_string(_col.width));
            }

            // a style name is optional
            if (!_col.style.empty())
            {
                _ca.set(doc_attr_style,
                        _col.style);
            }

            _col_attrs.push_back(_ca);

            // the cell bag carries only the column's style (if any)
            DDocAttributes _da;

            if (!_col.style.empty())
            {
                _da.set(doc_attr_style,
                        _col.style);
            }

            _cell_attrs.push_back(_da);
        }

        return;
    }

    // m_default_caption_level
    //   the heading level a caption is emitted at when none is given.
    static D_CONSTEXPR_VAR size_type m_default_caption_level = size_type(3);

    // storage

    std::vector<DDocumentColumn> m_columns;
    std::vector<row_type>        m_rows;
    std::string                  m_caption;
    size_type                    m_caption_level;
    DDocAttributes               m_attrs;
};


//==============================================================================
// 3.  MAKING ONE (make_document_table)
//==============================================================================

// make_document_table
//   function: a DDocumentTable whose columns are the given headers, all left-
// aligned and auto-width - the common quick start before rows are added.
D_NODISCARD inline DDocumentTable make_document_table(
    std::initializer_list<std::string> _headers
)
{
    DDocumentTable _t;

    for (const std::string& _h : _headers)
    {
        _t.add_column(_h);
    }

    return _t;
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_TEMPLATES_DOCUMENT_TABLE_HPP
