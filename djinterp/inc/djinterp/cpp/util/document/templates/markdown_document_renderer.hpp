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
* sentence\."), so the rule here is narrower and stated plainly: a text is
* escaped where it would otherwise read as something else than itself.
*     - anywhere: backslash, backtick, asterisk, underscore, brackets, the
*       less-than sign and the tilde; an ampersand that begins a character
*       reference ("&amp;", not "AT&T"); and, inside a table cell, the pipe
*     - at the start of a line of a paragraph, an item or a value: what would
*       make the line a heading, an item, a quote or a rule, or the line above
*       it a heading or a table's header ("\# x", "1\. x", "\---"); the
*       blanks there are left out, as four would make it code
*     - at the end of a heading: the run of '#' that would close it
* A newline becomes `<br>` in a cell and in a heading, each of which has one
* line. A bare web address is a link to GitHub, which takes the backslashes in
* it for part of it: one with a character to escape goes in angle brackets.
* Text in emphasis is wrapped a paragraph at a time, without the blanks at its
* ends, as asterisks beside a blank are asterisks.
*
*   Lists nest by the width of the marker above, as CommonMark has it: two for
* a bullet, two more than its digits for a number. Between two lists of a kind
* with nothing between them goes an empty comment, without which they are one.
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
*                                                            revised: 2026.12.28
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
//   DMarkdownDocumentRenderer r;
//   table.render(r);
//   const std::string& bytes = r.str();
class DMarkdownDocumentRenderer : public DDocumentRenderer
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
          m_head_open(false),
          m_list_ordered(false),
          m_list_end(size_type(0))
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
        m_list_end = size_type(0);
        m_clear_table();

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
        size_type l = (_level < size_type(1)) ? size_type(1) : _level;

        // ATX headings stop at six
        if (l > size_type(6))
        {
            l = size_type(6);
        }

        m_separate();

        m_out += std::string(l,
                             '#');
        m_out += ' ';
        m_out += m_emphasised(_text,
                              _attrs,
                              text_place::heading);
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
        m_out += m_emphasised(_text,
                              _attrs,
                              text_place::block);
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
        size_type first = size_type(0);

        // a blank after the opening asterisks would leave them as they stand
        while ( (first < _key.size()) &&
                (m_is_blank(_key[first])) )
        {
            ++first;
        }

        m_out += "**";
        m_out += m_escape(_key.substr(first),
                          text_place::inline_text);
        m_out += ":** ";
        m_out += m_emphasised(_value,
                              _attrs,
                              text_place::inline_text);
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
        m_separate();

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
        m_separate();

        // no Markdown spelling exists; the inline-HTML form is what every
        // md-to-PDF converter honours, and a plain reader ignores it
        m_out += "<div style=\"page-break-after: always\"></div>\n\n";

        return;
    }

    // lists

    /**
     * @brief Opens a list, nested in any list already open; straight after a
     *        list of its kind, past an empty comment, as Markdown would take
     *        the two for one.
     *
     * @param[in] _ordered  true to number its items, false to bullet them with
     *                      '-'.
     */
    void begin_list(
        bool                  _ordered,
        const DDocAttributes& /*_attrs*/
    ) D_OVERRIDE
    {
        if ( (m_ordered.empty())           &&
             (m_list_end > size_type(0))   &&
             (m_list_ordered == _ordered)  &&
             (m_out.find_first_not_of('\n',
                                      m_list_end) == std::string::npos) )
        {
            m_out += "<!-- -->\n\n";
        }

        m_ordered.push_back(_ordered);
        m_counter.push_back(size_type(0));

        return;
    }

    /**
     * @brief Writes a list item, numbered or bulleted, indented to stand
     *        inside the items it is under, its text's lines after the first
     *        inside it; an item outside any list writes at the margin.
     *
     * @param[in] _text   the item's text.
     * @param[in] _attrs  the item's hints.
     */
    void list_item(
        const std::string&    _text,
        const DDocAttributes& _attrs
    ) D_OVERRIDE
    {
        const size_type depth = m_ordered.size();

        // an item outside any list still renders, at depth 0
        if (depth > size_type(0))
        {
            m_out += std::string(m_margin(depth - size_type(1)),
                                 ' ');
        }

        // ordered lists number their items; unordered take a hyphen bullet
        if ( (depth > size_type(0)) &&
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

        m_out += m_emphasised(_text,
                              _attrs,
                              text_place::block,
                              (depth > size_type(0)) ? m_margin(depth)
                                                     : size_type(2));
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
            m_list_ordered = m_ordered.back();
            m_list_end     = m_out.size();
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
        m_clear_table();
        m_separate();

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
        m_headers.push_back(m_escape(_header,
                                     text_place::cell));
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
        m_flush_head();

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
        m_row.push_back(m_emphasised(_text,
                                     _attrs,
                                     text_place::cell));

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

        m_emit_row(m_row);
        m_row.clear();

        return;
    }

    /**
     * @brief Closes the table, writing its header where no row came.
     */
    void end_table() D_OVERRIDE
    {
        // a table declared but never given a row still owes its header
        m_flush_head();

        m_clear_table();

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
    // where a text goes

    // text_place
    //   enum: where a text is written, which settles what its characters would
    // mean there.
    enum class text_place
    {
        inline_text,  // after something on its line: a label, a value
        block,        // at a block's start: a paragraph, an item's text
        heading,      // a heading: one line, which a run of '#' would close
        cell          // a pipe table's cell: one line
    };

    // escaping

    /**
     * @brief Whether a character is a blank within a line; a carriage return
     *        counts, as one before a line feed ends no line of its own.
     *
     * @param[in] _c  the character.
     * @return true for a blank.
     */
    D_NODISCARD static
    bool m_is_blank(
        char _c
    ) D_NOEXCEPT
    {
        return ( (_c == ' ')   ||
                 (_c == '\t')  ||
                 (_c == '\r') );
    }

    /**
     * @brief Whether a character is an ASCII letter or digit.
     *
     * @param[in] _c  the character.
     * @return true for one.
     */
    D_NODISCARD static
    bool m_is_alnum(
        char _c
    ) D_NOEXCEPT
    {
        return ( ( (_c >= '0') &&
                   (_c <= '9') )  ||
                 ( (_c >= 'A') &&
                   (_c <= 'Z') )  ||
                 ( (_c >= 'a') &&
                   (_c <= 'z') ) );
    }

    /**
     * @brief Whether a character changes meaning wherever it stands.
     *
     * @param[in] _c      the character.
     * @param[in] _place  where the text is written.
     * @return true for a backslash, a backtick, an asterisk, an underscore,
     *         either bracket, '<' and '~', and in a cell for a pipe.
     */
    D_NODISCARD static
    bool m_is_mark(
        char       _c,
        text_place _place
    ) D_NOEXCEPT
    {
        return ( ( (_c == '|') &&
                   (_place == text_place::cell) )  ||
                 (_c == '\\')                      ||
                 (_c == '`')                       ||
                 (_c == '*')                       ||
                 (_c == '_')                       ||
                 (_c == '[')                       ||
                 (_c == ']')                       ||
                 (_c == '<')                       ||
                 (_c == '~') );
    }

    /**
     * @brief Whether an ampersand begins a character reference, "&amp;" or
     *        "&#65;", which would be written as the character it names.
     *
     * @param[in] _text  the text.
     * @param[in] _at    where the ampersand is.
     * @return true if it does.
     */
    D_NODISCARD static
    bool m_begins_reference(
        const std::string& _text,
        size_type          _at
    ) D_NOEXCEPT
    {
        const size_type first =
            _at + ( ( (_at + size_type(1) < _text.size()) &&
                      (_text[_at + size_type(1)] == '#') ) ? size_type(2)
                                                           : size_type(1) );
        size_type       i     = first;

        while ( (i < _text.size()) &&
                (m_is_alnum(_text[i])) )
        {
            ++i;
        }

        return ( (i > first)         &&
                 (i < _text.size())  &&
                 (_text[i] == ';') );
    }

    /**
     * @brief Whether a character is escaped where it stands: a mark, or an
     *        ampersand that begins a character reference.
     *
     * @param[in] _text   the text.
     * @param[in] _at     where the character is.
     * @param[in] _place  where the text is written.
     * @return true if it is.
     */
    D_NODISCARD static
    bool m_is_escaped(
        const std::string& _text,
        size_type          _at,
        text_place         _place
    ) D_NOEXCEPT
    {
        return ( (m_is_mark(_text[_at],
                            _place)) ||
                 ( (_text[_at] == '&') &&
                   (m_begins_reference(_text,
                                       _at)) ) );
    }

    /**
     * @brief Whether a line is a rule, or would make the line above it a
     *        heading or a table's header.
     *
     * @param[in] _text   the text.
     * @param[in] _from   the line's first character that is no blank.
     * @param[in] _to     the line's end.
     * @param[in] _first  true for a block's first line, which has none above
     *                    it.
     * @return true if it is, or would.
     */
    D_NODISCARD static
    bool m_is_ruled(
        const std::string& _text,
        size_type          _from,
        size_type          _to,
        bool               _first
    ) D_NOEXCEPT
    {
        size_type dashes = size_type(0);
        size_type equals = size_type(0);
        size_type others = size_type(0);

        for (size_type i = _from; i < _to; ++i)
        {
            const char c = _text[i];

            if (c == '-')
            {
                ++dashes;
            }
            else if (c == '=')
            {
                ++equals;
            }
            else if ( (c == ':') ||
                      (c == '|') )
            {
                ++others;
            }
            else if (!m_is_blank(c))
            {
                return false;
            }
        }

        // three dashes are a rule anywhere
        if (_first)
        {
            return ( (dashes >= size_type(3))  &&
                     (equals == size_type(0))  &&
                     (others == size_type(0)) );
        }

        // under a line, dashes with or without a table's colons and bars, and
        // equals signs alone, are what it is
        return ( ( (dashes > size_type(0)) &&
                   (equals == size_type(0)) )  ||
                 ( (equals > size_type(0))   &&
                   (dashes == size_type(0))  &&
                   (others == size_type(0)) ) );
    }

    /**
     * @brief Finds where a line needs a backslash for it to open no block: a
     *        heading, an item, a quote, a rule, an underline that makes the
     *        line above a heading, or the row that makes it a table's header.
     *
     * @note What `*`, `_`, a backtick, `~`, `<` and `[` would open is not
     *       looked for, as each is escaped wherever it stands.
     *
     * @param[in] _text   the text.
     * @param[in] _from   the line's first character that is no blank.
     * @param[in] _first  true for a block's first line.
     * @return where the character to escape is; the text's length for none.
     */
    D_NODISCARD static
    size_type m_opener(
        const std::string& _text,
        size_type          _from,
        bool               _first
    ) D_NOEXCEPT
    {
        const size_type newline = _text.find('\n',
                                             _from);
        const size_type end     = (newline == std::string::npos) ? _text.size()
                                                                 : newline;
        size_type       hashes  = _from;
        size_type       digits  = _from;

        while ( (hashes < end) &&
                (_text[hashes] == '#') )
        {
            ++hashes;
        }

        while ( (digits < end)          &&
                (_text[digits] >= '0')  &&
                (_text[digits] <= '9') )
        {
            ++digits;
        }

        const char c = _text[_from];

        // a quote, a heading, a bullet, a rule or an underline: its first
        // character
        if ( (c == '>')                                         ||
             ( (hashes > _from)                    &&
               ((hashes - _from) <= size_type(6))  &&
               ( (hashes == end) ||
                 (m_is_blank(_text[hashes])) ) )                ||
             ( ( (c == '-') ||
                 (c == '+') ) &&
               ( ((_from + size_type(1)) == end) ||
                 (m_is_blank(_text[_from + size_type(1)])) ) )  ||
             (m_is_ruled(_text,
                         _from,
                         end,
                         _first)) )
        {
            return _from;
        }

        // a number, of the nine digits CommonMark allows: the period or the
        // parenthesis after it
        if ( (digits > _from)                    &&
             ((digits - _from) <= size_type(9))  &&
             (digits < end)                      &&
             ( (_text[digits] == '.') ||
               (_text[digits] == ')') )          &&
             ( ((digits + size_type(1)) == end) ||
               (m_is_blank(_text[digits + size_type(1)])) ) )
        {
            return digits;
        }

        return _text.size();
    }

    /**
     * @brief Finds the run of '#' that would close a heading and be dropped
     *        from it: the last of the text, after a blank or alone.
     *
     * @param[in] _text  the heading's text.
     * @return where the run is; the text's length for none.
     */
    D_NODISCARD static
    size_type m_closing(
        const std::string& _text
    ) D_NOEXCEPT
    {
        size_type last = _text.size();

        while ( (last > size_type(0)) &&
                (m_is_blank(_text[last - size_type(1)])) )
        {
            --last;
        }

        size_type first = last;

        while ( (first > size_type(0)) &&
                (_text[first - size_type(1)] == '#') )
        {
            --first;
        }

        return ( (first < last) &&
                 ( (first == size_type(0)) ||
                   (m_is_blank(_text[first - size_type(1)])) ) )
                   ? first
                   : _text.size();
    }

    /**
     * @brief Measures what the word at a place in a text begins with, where it
     *        is a web address: its scheme, or "www.".
     *
     * @param[in] _text  the text.
     * @param[in] _at    the place.
     * @return its length, 0 for no address.
     */
    D_NODISCARD static
    size_type m_scheme(
        const std::string& _text,
        size_type          _at
    ) D_NOEXCEPT
    {
        static const char* const schemes[] =
        {
            "https://", "http://", "ftp://", "www."
        };

        for (const char* const scheme : schemes)
        {
            size_type i = size_type(0);

            for (; ( (scheme[i] != '\0') &&
                     ((_at + i) < _text.size()) ); ++i)
            {
                const char c     = _text[_at + i];
                const char lower = ( (c >= 'A') &&
                                     (c <= 'Z') )
                                       ? static_cast<char>(c - 'A' + 'a')
                                       : c;

                if (lower != scheme[i])
                {
                    break;
                }
            }

            if (scheme[i] == '\0')
            {
                return i;
            }
        }

        return size_type(0);
    }

    /**
     * @brief Finds the end of the web address at a place in a text, where a
     *        character of it, or one hard after it, would be escaped.
     *
     * @note GitHub's parser makes a link of a bare address, and takes every
     *       character up to a blank for it, backslashes too: one with an
     *       underscore, escaped, would read and lead elsewhere. It is written
     *       in angle brackets, within which nothing is escaped. The
     *       punctuation that ends a sentence is no part of it.
     *
     * @param[in] _text    the text.
     * @param[in] _at      where the address begins.
     * @param[in] _scheme  the length of what it begins with.
     * @param[in] _place   where the text is written.
     * @return its end; where it begins, for one that needs no brackets.
     */
    D_NODISCARD static
    size_type m_address_end(
        const std::string& _text,
        size_type          _at,
        size_type          _scheme,
        text_place         _place
    ) D_NOEXCEPT
    {
        const size_type from  = _at + _scheme;
        bool            marks = false;

        // all that GitHub's parser would take, up to a blank; the '<' it stops
        // at is escaped, and its backslash would go with the rest
        for (size_type i = from;
             ( (i < _text.size())                              &&
               (static_cast<unsigned char>(_text[i]) > 0x20u)  &&
               (!marks) );
             ++i)
        {
            marks = m_is_escaped(_text,
                                 i,
                                 _place);
        }

        if (!marks)
        {
            return _at;
        }

        size_type end  = from;
        int       open = 0;

        // what may stand in angle brackets
        for (; ( (end < _text.size())                              &&
                 (static_cast<unsigned char>(_text[end]) > 0x20u)  &&
                 (_text[end] != '<')                               &&
                 (_text[end] != '>') ); ++end)
        {
            open += (_text[end] == '(') ? 1
                                        : ( (_text[end] == ')') ? -1 : 0 );
        }

        while (end > from)
        {
            const char c = _text[end - size_type(1)];

            // a parenthesis closed in the address was opened in it
            if ( (c == ')') &&
                 (open < 0) )
            {
                ++open;
            }
            else if (std::string("?!.,:;*_~'\"`]").find(c) ==
                     std::string::npos)
            {
                break;
            }

            --end;
        }

        return (end > from) ? end : _at;
    }

    /**
     * @brief Gives a web address in angle brackets, as it stands but for a
     *        cell's pipe, which is escaped there as anywhere.
     *
     * @param[in] _address  the address.
     * @param[in] _place    where it is written.
     * @return the Markdown.
     */
    D_NODISCARD static
    std::string m_bracketed(
        const std::string& _address,
        text_place         _place
    )
    {
        std::string out = "<";

        for (const char c : _address)
        {
            if ( (c == '|') &&
                 (_place == text_place::cell) )
            {
                out += '\\';
            }

            out += c;
        }

        out += '>';

        return out;
    }

    /**
     * @brief Writes the web address that begins at a place in a text, if one
     *        does whose characters would be escaped; one without a scheme is
     *        kept from being a link instead, by its first period: "www\\.".
     *
     * @param[in]     _text   the text.
     * @param[in]     _place  where it is written.
     * @param[in,out] _i      the place; past the address when it is written.
     * @param[in,out] _dot    the place of the period to escape, if one is.
     * @param[in,out] _out    the Markdown so far.
     * @return true when an address was written.
     */
    static
    bool m_take_address(
        const std::string& _text,
        text_place         _place,
        size_type&         _i,
        size_type&         _dot,
        std::string&       _out
    )
    {
        // an address begins a word
        const size_type scheme =
            ( (_i > size_type(0)) &&
              (m_is_alnum(_text[_i - size_type(1)])) ) ? size_type(0)
                                                       : m_scheme(_text,
                                                                  _i);
        const size_type end    = (scheme > size_type(0))
                                     ? m_address_end(_text,
                                                     _i,
                                                     scheme,
                                                     _place)
                                     : _i;

        if (end == _i)
        {
            return false;
        }

        // "www." has no scheme
        if (scheme == size_type(4))
        {
            _dot = _i + size_type(3);

            return false;
        }

        _out += m_bracketed(_text.substr(_i,
                                         end - _i),
                            _place);
        _i    = end;

        return true;
    }

    /**
     * @brief Escapes text so that it reads as itself where it is written; the
     *        header's note gives the rule.
     *
     * @param[in] _text    the text.
     * @param[in] _place   where it is written.
     * @param[in] _indent  the blanks its lines after the first start with.
     * @return the Markdown.
     */
    D_NODISCARD static
    std::string m_escape(
        const std::string& _text,
        text_place         _place,
        size_type          _indent = size_type(0)
    )
    {
        const bool one_line = ( (_place == text_place::heading) ||
                                (_place == text_place::cell) );
        size_type  mark     = (_place == text_place::heading)
                                  ? m_closing(_text)
                                  : _text.size();
        size_type  dot      = _text.size();
        size_type  margin   = size_type(0);
        size_type  i        = size_type(0);
        bool       opening  = (_place == text_place::block);
        bool       first    = true;

        std::string out;

        out.reserve(_text.size());

        while (i < _text.size())
        {
            const char c = _text[i];

            // a line's own blanks
            if ( (opening) &&
                 (m_is_blank(c)) )
            {
                ++i;

                continue;
            }

            // the first character of a line with something on it
            if ( (opening) &&
                 (c != '\n') )
            {
                mark    = m_opener(_text,
                                   i,
                                   first);
                opening = false;
                out.append(margin,
                           ' ');
            }

            // the carriage return of a line break is no character of its own
            if ( (c == '\r')                          &&
                 ((i + size_type(1)) < _text.size())  &&
                 (_text[i + size_type(1)] == '\n') )
            {
                ++i;

                continue;
            }

            if ( (c == '\n') ||
                 (c == '\r') )
            {
                out    += (one_line) ? "<br>" : "\n";
                opening = !one_line;
                first   = false;
                margin  = _indent;
                ++i;

                continue;
            }

            // a web address was written whole
            if (m_take_address(_text,
                               _place,
                               i,
                               dot,
                               out))
            {
                continue;
            }

            if ( (i == mark)  ||
                 (i == dot)   ||
                 (m_is_escaped(_text,
                               i,
                               _place)) )
            {
                out += '\\';
            }

            out += c;
            ++i;
        }

        return out;
    }

    /**
     * @brief Finds the line break that ends a text's paragraph, the one before
     *        a line with nothing on it.
     *
     * @param[in] _text  the text.
     * @param[in] _from  where the paragraph begins.
     * @return where the break is; the text's length for the last paragraph.
     */
    D_NODISCARD static
    size_type m_paragraph_end(
        const std::string& _text,
        size_type          _from
    ) D_NOEXCEPT
    {
        for (size_type i = _from; i < _text.size(); ++i)
        {
            if (_text[i] != '\n')
            {
                continue;
            }

            const size_type next = _text.find_first_not_of(" \t\r",
                                                           i + size_type(1));

            if ( (next != std::string::npos) &&
                 (_text[next] == '\n') )
            {
                return i;
            }
        }

        return _text.size();
    }

    /**
     * @brief Escapes text and wraps it in the emphasis its hints ask for, bold
     *        and italic, the two presentation hints Markdown can spell: a
     *        paragraph at a time, as emphasis does not cross a blank line, and
     *        without the blanks at its ends; nothing around nothing, so no
     *        stray `****` appears.
     *
     * @param[in] _text    the text.
     * @param[in] _attrs   the hints.
     * @param[in] _place   where it is written.
     * @param[in] _indent  the blanks its lines after the first start with.
     * @return the Markdown.
     */
    D_NODISCARD static
    std::string m_emphasised(
        const std::string&    _text,
        const DDocAttributes& _attrs,
        text_place            _place,
        size_type             _indent = size_type(0)
    )
    {
        const std::string marks =
            std::string(attr_flag(_attrs,
                                  doc_attr_bold,
                                  false) ? "**" : "") +
            (attr_flag(_attrs,
                       doc_attr_italic,
                       false) ? "*" : "");

        if (marks.empty())
        {
            return m_escape(_text,
                            _place,
                            _indent);
        }

        const bool  one_line = ( (_place == text_place::heading) ||
                                 (_place == text_place::cell) );
        std::string out;
        size_type   at       = size_type(0);

        while (at < _text.size())
        {
            const size_type   to    = (one_line) ? _text.size()
                                                 : m_paragraph_end(_text,
                                                                   at);
            const std::string part  = _text.substr(at,
                                                   to - at);
            const size_type   first = part.find_first_not_of(" \t\r\n");

            at = to + size_type(1);

            // emphasising nothing would leave stray delimiters
            if (first == std::string::npos)
            {
                continue;
            }

            if (!out.empty())
            {
                out += "\n\n";
                out.append(_indent,
                           ' ');
            }

            out += marks;
            out += m_escape(part.substr(first,
                                        part.find_last_not_of(" \t\r\n") -
                                            first + size_type(1)),
                            (one_line) ? _place : text_place::inline_text,
                            _indent);
            out += marks;
        }

        return out;
    }

    // list helpers

    /**
     * @brief The blanks that put a line inside the current items of the first
     *        lists open: as many as their markers are wide, two for a bullet
     *        and two more than its digits for a number.
     *
     * @param[in] _lists  how many of the open lists, the outermost first.
     * @return how many.
     */
    D_NODISCARD
    size_type m_margin(
        size_type _lists
    ) const
    {
        size_type margin = size_type(0);

        for (size_type i = size_type(0); i < _lists; ++i)
        {
            margin += size_type(2);

            if (m_ordered[i])
            {
                margin += std::to_string(m_counter[i]).size();
            }
        }

        return margin;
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
    const char* m_delimiter_for(
        DTextAlignment _align
    ) D_NOEXCEPT
    {
        switch (_align)
        {
            case DTextAlignment::center:  return ":---:";
            case DTextAlignment::right:   return "---:";
            case DTextAlignment::left:    return ":---";
            case DTextAlignment::justify: return ":---";
        }

        return ":---";
    }

    /**
     * @brief Writes one pipe-delimited row, the leading and trailing bars
     *        included, so the table reads correctly when a cell is empty.
     *
     * @param[in] _cells  the row's cells.
     */
    void m_emit_row(
        const std::vector<std::string>& _cells
    )
    {
        size_type i = size_type(0);

        m_out += '|';

        for (i = size_type(0); i < _cells.size(); ++i)
        {
            m_out += ' ';
            m_out += _cells[i];
            m_out += " |";
        }

        m_out += '\n';

        return;
    }

    /**
     * @brief Writes the header row and its delimiter row, once; a second call
     *        does nothing, so begin_row and end_table may both call it.
     */
    void m_flush_head()
    {
        size_type i = size_type(0);

        // already flushed, or a table with no columns at all
        if ( (m_head_open) ||
             (m_headers.empty()) )
        {
            return;
        }

        m_emit_row(m_headers);

        m_out += '|';

        for (i = size_type(0); i < m_headers.size(); ++i)
        {
            const DTextAlignment a = (i < m_aligns.size())
                                         ? m_aligns[i]
                                         : DTextAlignment::left;

            m_out += ' ';
            m_out += m_delimiter_for(a);
            m_out += " |";
        }

        m_out += '\n';

        m_head_open = true;

        return;
    }

    /**
     * @brief Drops every buffered column, row and flag.
     */
    void m_clear_table()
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
    void m_separate()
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
    bool                        m_list_ordered;  // the last list: ordered?
    size_type                   m_list_end;      // where it ended, 0 for none
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_TEMPLATES_MARKDOWN_DOCUMENT_RENDERER_HPP
