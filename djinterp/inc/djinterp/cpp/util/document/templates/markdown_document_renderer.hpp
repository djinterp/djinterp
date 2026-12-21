/*******************************************************************************
* djinterp [utility]                              markdown_document_renderer.hpp
*
* The Markdown realisation of DDocumentRenderer, completing the string half of
* the dialect set (plain / markdown / xml / html).
*   A heading becomes a `##` run, a list becomes `-` or `1.` at the right
* indent, and a table becomes a GitHub-flavoured pipe table - including the
* delimiter row, which is the one place Markdown can carry a column's alignment.
*
*   Markdown is a text format with structure, so this renderer sits between the
* plain and markup ones: it has real block syntax (unlike plain, which fakes
* headings with underlines) but no attribute surface (unlike markup, which can
* spell any hint). The hints it can honour it honours - `align` through the
* delimiter row, `bold` / `italic` through emphasis runs - and the rest
* (`color`, `font`, `size`, `background`) it drops, per the subframework's rule.
*
*   Escaping is positional, not total. Escaping every CommonMark punctuation
* character would turn ordinary prose into backslash soup ("a well\-formed
* sentence\."), so the rule here is narrower and stated plainly: escape the
* characters that change meaning mid-line - backslash, backtick, asterisk,
* underscore, brackets, and the less-than sign - and, inside a table cell, the
* pipe as well. Characters that are only structural at the start of a line (`-`,
* `#`, `.`, `+`) are left alone, because every string this renderer is handed is
* placed after a block marker, never at column zero. A newline inside a cell
* becomes `<br>`, the only break a pipe table admits.
*
*   Page breaks have no Markdown spelling. The convention every md-to-PDF
* converter honours is an inline HTML div carrying the CSS property, so that is
* what page_break emits; a reader that ignores inline HTML sees nothing, which
* is the correct degradation.
*
*   Tables stream with one row of lookahead. A pipe table's delimiter row must
* follow the header row, and the header is complete once the first begin_row
* arrives - so, unlike the plain renderer, no row storage is needed: the columns
* are held only until the header is flushed.
*
*   Portability. C++11 baseline (matches DDocumentRenderer). No third-party
* dependency and, unlike the markup renderer, no escape-policy dependency
* either.
*
* HOW TO USE
* ----------
*   Render a template through it and read the Markdown:
*
*     DMarkdownDocumentRenderer md;
*
*     table.render(md);
*     std::string text = md.str();
*
* OPTIONS
* -------
*   The hints each call carries; those it cannot spell it drops.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/document/templates/markdown_document_renderer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.23
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RENDERER (DMarkdownDocumentRenderer)
    ----------------------------------------
*/

#ifndef DJINTERP_UTIL_DOCUMENT_TEMPLATES_MARKDOWN_DOCUMENT_RENDERER_HPP
#define DJINTERP_UTIL_DOCUMENT_TEMPLATES_MARKDOWN_DOCUMENT_RENDERER_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string, std::to_string
#include <vector>   // std::vector
// djinterp
#include "../../../djinterp.hpp"           // framework root
#include "./document_attributes.hpp"       // DDocAttributes, attr_*,
                                           // DTextAlignment
#include "./document_renderer.hpp"         // DDocumentRenderer, D_OVERRIDE
#include "../../output/output_stream.hpp"  // DOutputStream: write_to


NS_DJINTERP


//==============================================================================
// 1.  THE RENDERER (DMarkdownDocumentRenderer)
//==============================================================================

// DMarkdownDocumentRenderer
//   class: the Markdown realisation of DDocumentRenderer.  It accumulates a
// byte buffer of GitHub-flavoured Markdown: ATX headings, `-` / `N.` lists at
// nesting indent, `---` rules, and pipe tables whose delimiter row carries each
// column's alignment.
//
// Usage:
//   DMarkdownDocumentRenderer _r;
//   _table.render(_r);
//   const std::string& _bytes = _r.str();
class DMarkdownDocumentRenderer
    : public DDocumentRenderer
{
public:
    // public type aliases

    using size_type = std::size_t;

    // construction

    /**
     * @brief Constructs a Markdown renderer with an empty document.
     */
    DMarkdownDocumentRenderer()
        : m_out(),
          m_ordered(),
          m_counter(),
          m_headers(),
          m_aligns(),
          m_row(),
          m_head_open(false)
    {}

    // result

    /**
     * @brief Gives the document written so far.
     *
     * @return the Markdown.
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
        clear_table();

        return;
    }

    // blocks

    /**
     * @brief Writes an ATX heading, one to six '#', the level clamped to that
     *        range, its text emphasised as its hints ask.
     *
     * @param[in] _level  the level, 1 for the outermost.
     * @param[in] _text   the title.
     * @param[in] _attrs  the block's hints.
     */
    void heading(
        size_type             _level,
        const std::string&    _text,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        size_type _l = (_level < size_type(1)) ? size_type(1) : _level;

        // ATX headings stop at six
        if (_l > size_type(6))
        {
            _l = size_type(6);
        }

        separate();

        m_out += std::string(_l,
                             '#');
        m_out += ' ';
        m_out += emphasised(_text,
                            _attrs);
        m_out += "\n\n";

        return;
    }

    /**
     * @brief Writes a paragraph, escaped and emphasised as its hints ask, then
     *        a blank line.
     *
     * @param[in] _text   the text.
     * @param[in] _attrs  the block's hints.
     */
    void paragraph(
        const std::string&    _text,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        m_out += emphasised(_text,
                            _attrs);
        m_out += "\n\n";

        return;
    }

    /**
     * @brief Writes a labelled value as "**key:** value", then a blank line.
     *
     * @param[in] _key    the label.
     * @param[in] _value  the value.
     * @param[in] _attrs  the block's hints.
     */
    void key_value(
        const std::string&    _key,
        const std::string&    _value,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        m_out += "**";
        m_out += escape_inline(_key);
        m_out += ":** ";
        m_out += emphasised(_value,
                            _attrs);
        m_out += "\n\n";

        return;
    }

    /**
     * @brief Writes a thematic break, "---", with clear air on both sides, so
     *        it is not read as a setext underline of the line above.
     */
    void rule(
        const DDocAttributes& /*_attrs*/
    ) D_OVERRIDE
    {
        separate();

        // a thematic break needs clear air on both sides to not be read as
        // setext underlining of the line above
        m_out += "---\n\n";

        return;
    }

    /**
     * @brief Writes a blank line, Markdown's one unit of vertical space.
     */
    void vertical_space(
        double                /*_amount*/,
        const DDocAttributes& /*_attrs*/
    ) D_OVERRIDE
    {
        // Markdown has one unit of vertical space: the blank line
        m_out += "\n";

        return;
    }

    /**
     * @brief Writes the inline-HTML page break every Markdown-to-PDF converter
     *        honours, which a plain reader ignores; Markdown has no spelling of
     *        its own.
     */
    void page_break() D_OVERRIDE
    {
        separate();

        // no Markdown spelling exists; the inline-HTML form is what every
        // md-to-PDF converter honours, and a plain reader ignores it
        m_out += "<div style=\"page-break-after: always\"></div>\n\n";

        return;
    }

    // lists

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
     * @param[in] _text   the item's text.
     * @param[in] _attrs  the item's hints.
     */
    void list_item(
        const std::string&    _text,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        const size_type _depth = m_ordered.size();

        // an item outside any list still renders, at depth 0
        const size_type _indent =
            (_depth > size_type(0)) ? ((_depth - size_type(1)) * k_list_indent)
                                    : size_type(0);

        m_out += std::string(_indent,
                             ' ');

        // ordered lists number their items; unordered take a hyphen bullet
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

        m_out += emphasised(_text,
                            _attrs);
        m_out += '\n';

        return;
    }

    /**
     * @brief Closes the innermost list, a blank line after the outermost; with
     *        none open, does nothing.
     */
    void end_list() D_OVERRIDE
    {
        // close the innermost list, if any
        if (!m_ordered.empty())
        {
            m_ordered.pop_back();
            m_counter.pop_back();
        }

        // a closed outermost list is followed by a blank line
        if (m_ordered.empty())
        {
            m_out += '\n';
        }

        return;
    }

    // tables

    /**
     * @brief Opens a table, dropping any state left from before.
     */
    void begin_table(
        const DDocAttributes& /*_attrs*/
    ) D_OVERRIDE
    {
        clear_table();
        separate();

        return;
    }

    /**
     * @brief Declares a column: its header, escaped for a cell, and its
     *        alignment for the delimiter row.
     *
     * @param[in] _header  the header's text.
     * @param[in] _attrs   the column's hints.
     */
    void table_column(
        const std::string&    _header,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        m_headers.push_back(escape_cell(_header));
        m_aligns.push_back(attr_align(_attrs,
                                      DTextAlignment::left));

        return;
    }

    /**
     * @brief Opens a data row, writing the header and delimiter rows first,
     *        once: all the lookahead a pipe table needs.
     */
    void begin_row(
        const DDocAttributes& /*_attrs*/
    ) D_OVERRIDE
    {
        // the header and its delimiter row are flushed once, ahead of the
        // first data row - the whole of the lookahead a pipe table needs
        flush_head();

        m_row.clear();

        return;
    }

    /**
     * @brief Adds a cell to the open row, escaped for a pipe table and
     *        emphasised as its hints ask.
     *
     * @param[in] _text   the cell's text.
     * @param[in] _attrs  the cell's hints.
     */
    void cell(
        const std::string&    _text,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        m_row.push_back(emphasised_cell(_text,
                                        _attrs));

        return;
    }

    /**
     * @brief Writes the open row, padded with empty cells so the pipe count
     *        holds down the table.
     */
    void end_row() D_OVERRIDE
    {
        // pad a short row so the pipe count stays constant down the table
        while (m_row.size() < m_headers.size())
        {
            m_row.push_back(std::string());
        }

        emit_row(m_row);
        m_row.clear();

        return;
    }

    /**
     * @brief Closes the table, writing its header where no row came.
     */
    void end_table() D_OVERRIDE
    {
        // a table declared but never given a row still owes its header
        flush_head();

        clear_table();

        m_out += '\n';

        return;
    }

protected:
    /**
     * @brief Writes a bare line as a paragraph, so a template that calls only
     *        the defaults still makes valid Markdown.
     *
     * @param[in] _text   the line.
     * @param[in] _attrs  its hints.
     */
    void write_line(
        const std::string&    _text,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        paragraph(_text,
                  _attrs);

        return;
    }

private:
    // constants

    // k_list_indent
    //   the spaces one list level indents by - two, which every Markdown
    // implementation reads as nesting for both bullet and ordered lists.
    static D_CONSTEXPR_VAR size_type k_list_indent = size_type(2);

    // escaping

    /**
     * @brief Backslash-escapes the characters that change meaning mid-line.
     *
     * @note The structural characters that matter only at a line's start are
     *       left alone, as every string this renderer is handed goes after a
     *       block marker; the header's note says more.
     *
     * @param[in] _text  the text.
     * @return the escaped text.
     */
    D_NODISCARD static
    std::string escape_inline(
        const std::string& _text
    )
    {
        std::string _out;
        size_type   _i = size_type(0);

        _out.reserve(_text.size());

        for (_i = size_type(0); _i < _text.size(); ++_i)
        {
            const char _c = _text[_i];

            // the mid-line significant set; anything else passes through
            if ( (_c == '\\')  ||
                 (_c == '`')   ||
                 (_c == '*')   ||
                 (_c == '_')   ||
                 (_c == '[')   ||
                 (_c == ']')   ||
                 (_c == '<') )
            {
                _out += '\\';
            }

            _out += _c;
        }

        return _out;
    }

    /**
     * @brief Escapes text for a pipe-table cell: escape_inline, plus the pipe,
     *        which would open a column, and a line break, which would end the
     *        row and becomes the <br> every GFM implementation takes.
     *
     * @param[in] _text  the text.
     * @return the escaped text.
     */
    D_NODISCARD static
    std::string escape_cell(
        const std::string& _text
    )
    {
        const std::string _escaped = escape_inline(_text);

        std::string _out;
        size_type   _i = size_type(0);

        _out.reserve(_escaped.size());

        for (_i = size_type(0); _i < _escaped.size(); ++_i)
        {
            const char _c = _escaped[_i];

            // a hard break inside a cell is the only break a row admits
            if (_c == '\n')
            {
                _out += "<br>";

                continue;
            }

            // a raw pipe would be read as a column separator
            if (_c == '|')
            {
                _out += "\\|";

                continue;
            }

            _out += _c;
        }

        return _out;
    }

    /**
     * @brief Escapes text and wraps it in the emphasis its hints ask for: bold
     *        and italic, the two presentation hints Markdown can spell.
     *
     * @param[in] _text   the text.
     * @param[in] _attrs  the hints.
     * @return the Markdown.
     */
    D_NODISCARD static
    std::string emphasised(
        const std::string&    _text,
        const DDocAttributes& _attrs
    )
    {
        return wrap_emphasis(escape_inline(_text),
                             _attrs);
    }

    /**
     * @brief Escapes text for a cell and wraps it in the emphasis its hints ask
     *        for.
     *
     * @param[in] _text   the text.
     * @param[in] _attrs  the hints.
     * @return the Markdown.
     */
    D_NODISCARD static
    std::string emphasised_cell(
        const std::string&    _text,
        const DDocAttributes& _attrs
    )
    {
        return wrap_emphasis(escape_cell(_text),
                             _attrs);
    }

    /**
     * @brief Applies the bold and italic hints, either or both, to text already
     *        escaped; empty text stays bare, so no stray `****` appears.
     *
     * @param[in] _escaped  the escaped text.
     * @param[in] _attrs    the hints.
     * @return the wrapped text.
     */
    D_NODISCARD static
    std::string wrap_emphasis(
        const std::string&    _escaped,
        const DDocAttributes& _attrs
    )
    {
        // emphasising nothing produces stray delimiters
        if (_escaped.empty())
        {
            return _escaped;
        }

        std::string _out   = _escaped;
        const bool  _bold  = attr_flag(_attrs,
                                       doc_attr_bold,
                                       false);
        const bool  _ital  = attr_flag(_attrs,
                                       doc_attr_italic,
                                       false);

        if (_ital)
        {
            _out = "*" + _out + "*";
        }

        if (_bold)
        {
            _out = "**" + _out + "**";
        }

        return _out;
    }

    // table helpers

    /**
     * @brief Spells an alignment as a delimiter-row cell, the one hint a pipe
     *        table carries in its structure; justify, which Markdown cannot
     *        spell, falls back to left.
     *
     * @param[in] _align  the alignment.
     * @return ":---" for left, ":---:" for centre, "---:" for right.
     */
    D_NODISCARD static
    const char* delimiter_for(
        DTextAlignment _align
    ) D_NOEXCEPT
    {
        switch (_align)
        {
            case DTextAlignment::center:  { return ":---:"; }
            case DTextAlignment::right:   { return "---:";  }
            case DTextAlignment::left:    { return ":---";  }
            case DTextAlignment::justify: { return ":---";  }
        }

        return ":---";
    }

    /**
     * @brief Writes one pipe-delimited row, the leading and trailing bars
     *        included, so the table reads correctly when a cell is empty.
     *
     * @param[in] _cells  the row's cells.
     */
    void emit_row(
        const std::vector<std::string>& _cells
    )
    {
        size_type _i = size_type(0);

        m_out += '|';

        for (_i = size_type(0); _i < _cells.size(); ++_i)
        {
            m_out += ' ';
            m_out += _cells[_i];
            m_out += " |";
        }

        m_out += '\n';

        return;
    }

    /**
     * @brief Writes the header row and its delimiter row, once; a second call
     *        does nothing, so begin_row and end_table may both call it.
     */
    void flush_head()
    {
        size_type _i = size_type(0);

        // already flushed, or a table with no columns at all
        if ( (m_head_open) ||
             (m_headers.empty()) )
        {
            return;
        }

        emit_row(m_headers);

        m_out += '|';

        for (_i = size_type(0); _i < m_headers.size(); ++_i)
        {
            const DTextAlignment _a = (_i < m_aligns.size())
                                          ? m_aligns[_i]
                                          : DTextAlignment::left;

            m_out += ' ';
            m_out += delimiter_for(_a);
            m_out += " |";
        }

        m_out += '\n';

        m_head_open = true;

        return;
    }

    /**
     * @brief Drops every buffered column, row and flag.
     */
    void clear_table()
    {
        m_headers.clear();
        m_aligns.clear();
        m_row.clear();
        m_head_open = false;

        return;
    }

    /**
     * @brief Makes the buffer end in a blank line, so the next block starts in
     *        clear air; a block not separated is absorbed into the paragraph
     *        before it by every Markdown parser.
     */
    void separate()
    {
        // nothing written yet: already in clear air
        if (m_out.empty())
        {
            return;
        }

        if (m_out[m_out.size() - size_type(1)] != '\n')
        {
            m_out += '\n';
        }

        if ( (m_out.size() < size_type(2)) ||
             (m_out[m_out.size() - size_type(2)] != '\n') )
        {
            m_out += '\n';
        }

        return;
    }

    // state

    std::string                 m_out;
    std::vector<bool>           m_ordered;    // open lists: ordered?
    std::vector<size_type>      m_counter;    // open lists: item counter
    std::vector<std::string>    m_headers;    // escaped column headers
    std::vector<DTextAlignment> m_aligns;     // per-column alignment
    std::vector<std::string>    m_row;        // the row being assembled
    bool                        m_head_open;  // header + delimiter emitted?
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_TEMPLATES_MARKDOWN_DOCUMENT_RENDERER_HPP
