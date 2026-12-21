/*******************************************************************************
* djinterp [utility]                                markdown_document_renderer.c
*
* The Markdown renderer, which follows DMarkdownDocumentRenderer step for
* step: the same separators, escapes and emphasis runs, in the same order.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/markdown_document_renderer.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/document/markdown_document_renderer.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // memcpy, memset
// djinterp
#include "../../../../../inc/djinterp/c/util/document/document_attributes.h"  // d_doc_attributes_flag
#include "../../../../../inc/djinterp/c/util/ostream/ostream.h"  // d_ostream_write
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL: STORAGE AND TEXT
//==============================================================================

// D_INTERNAL_DOC_MD_INDENT
//   constant: the spaces a list indents by, a level.
#define D_INTERNAL_DOC_MD_INDENT  2u

/**
 * @brief Records a failure, and fails; it cannot fail.
 *
 * @param[in,out] _md  the Markdown renderer.
 *
 * @return 0.
 */
static int32_t
d_internal_doc_md_fail(
    struct dj_doc_markdown_renderer* _md
)
{
    _md->failed = 1;

    return 0;
}

/**
 * @brief Makes room in an array for one more element, doubling it.
 *
 * @param[in,out] _array     the address of the array's pointer,
 *                           of any type.
 * @param[in,out] _capacity  how many elements it has room for.
 * @param[in]     _count     how many it holds.
 * @param[in]     _size      an element's size.
 *
 * @return 1, or 0 when memory could not be had, and the array is unchanged.
 */
static int32_t
d_internal_doc_md_room(
    void*   _array,
    size_t* _capacity,
    size_t  _count,
    size_t  _size
)
{
    size_t capacity = 0u;
    void*  array    = NULL;
    void*  grown    = NULL;

    if (_count < *_capacity)
    {
        return 1;
    }

    capacity = (*_capacity == 0u) ? 8u : (*_capacity * 2u);
    memcpy(&array,
           _array,
           sizeof(array));
    grown = realloc(array,
                    capacity * _size);

    if (grown == NULL)
    {
        return 0;
    }

    memcpy(_array,
           &grown,
           sizeof(grown));
    *_capacity = capacity;

    return 1;
}

/**
 * @brief Appends bytes to a string; nothing for none.
 *
 * @param[in,out] _out     the string.
 * @param[in]     _text    the bytes.
 * @param[in]     _length  how many.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_put(
    struct dj_string* _out,
    const char*       _text,
    size_t            _length
)
{
    if (_length == 0u)
    {
        return 1;
    }

    return d_string_append_buffer(_out,
                                  _text,
                                  _length) ? 1 : 0;
}

/**
 * @brief Appends text escaped: a backslash before each of \ ` * _ [ ] and
 *        <, and in a cell, "\|" for a pipe and "<br>" for a newline.
 *
 * @param[in,out] _out     the string.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length.
 * @param[in]     _cell    non-zero for a table cell.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_escape(
    struct dj_string* _out,
    const char*       _text,
    size_t            _length,
    int32_t           _cell
)
{
    size_t i = 0u;
    char   c = '\0';

    for (i = 0u; i < _length; ++i)
    {
        c = _text[i];

        if ( (_cell) &&
             (c == '\n') )
        {
            if (!d_internal_doc_md_put(_out,
                                       "<br>",
                                       4u))
            {
                return 0;
            }

            continue;
        }

        if ( ( (_cell) &&
               (c == '|') )  ||
             (c == '\\')     ||
             (c == '`')      ||
             (c == '*')      ||
             (c == '_')      ||
             (c == '[')      ||
             (c == ']')      ||
             (c == '<') )
        {
            if (!d_internal_doc_md_put(_out,
                                       "\\",
                                       1u))
            {
                return 0;
            }
        }

        if (!d_internal_doc_md_put(_out,
                                   &c,
                                   1u))
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Appends text escaped and wrapped in the emphasis its hints ask
 *        for, bold outside italic; empty text is appended bare.
 *
 * @param[in,out] _out     the string.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length.
 * @param[in]     _attrs   its hints.
 * @param[in]     _cell    non-zero for a table cell.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_emphasised(
    struct dj_string*               _out,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs,
    int32_t                         _cell
)
{
    const int32_t bold   = d_doc_attributes_flag(_attrs,
                                                 D_DOC_ATTR_BOLD,
                                                 0);
    const int32_t italic = d_doc_attributes_flag(_attrs,
                                                 D_DOC_ATTR_ITALIC,
                                                 0);

    // emphasising nothing would leave stray delimiters
    if (_length == 0u)
    {
        return 1;
    }

    return ( (d_internal_doc_md_put(_out,
                                    "**",
                                    bold ? 2u : 0u))    &&
             (d_internal_doc_md_put(_out,
                                    "*",
                                    italic ? 1u : 0u))  &&
             (d_internal_doc_md_escape(_out,
                                       _text,
                                       _length,
                                       _cell))          &&
             (d_internal_doc_md_put(_out,
                                    "*",
                                    italic ? 1u : 0u))  &&
             (d_internal_doc_md_put(_out,
                                    "**",
                                    bold ? 2u : 0u)) ) ? 1 : 0;
}

/**
 * @brief Appends bytes to the document, recording a failure.
 *
 * @param[in,out] _md      the Markdown renderer.
 * @param[in]     _text    the bytes.
 * @param[in]     _length  how many.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_out(
    struct dj_doc_markdown_renderer* _md,
    const char*                      _text,
    size_t                           _length
)
{
    return d_internal_doc_md_put(&_md->out,
                                 _text,
                                 _length) ? 1 : d_internal_doc_md_fail(_md);
}

/**
 * @brief Ends the document so far in a blank line, so the next block starts
 *        clear of the last; an empty document is left as it is.
 *
 * @param[in,out] _md  the Markdown renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_separate(
    struct dj_doc_markdown_renderer* _md
)
{
    const size_t size = _md->out.size;

    if (size == 0u)
    {
        return 1;
    }

    if ( (_md->out.text[size - 1u] != '\n') &&
         (!d_internal_doc_md_out(_md,
                                 "\n",
                                 1u)) )
    {
        return 0;
    }

    if ( (_md->out.size < 2u) ||
         (_md->out.text[_md->out.size - 2u] != '\n') )
    {
        return d_internal_doc_md_out(_md,
                                     "\n",
                                     1u);
    }

    return 1;
}

/**
 * @brief Appends emphasised text to the document, recording a failure.
 *
 * @param[in,out] _md      the Markdown renderer.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length.
 * @param[in]     _attrs   its hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_text(
    struct dj_doc_markdown_renderer* _md,
    const char*                      _text,
    size_t                           _length,
    const struct dj_doc_attributes*  _attrs
)
{
    return d_internal_doc_md_emphasised(&_md->out,
                                        _text,
                                        _length,
                                        _attrs,
                                        0) ? 1 : d_internal_doc_md_fail(_md);
}

/**
 * @brief Holds text built into a temporary string, as a held string.
 *
 * @param[out]    _held  the held string.
 * @param[in,out] _tmp   the built text, whose bytes the held string takes.
 */
static void
d_internal_doc_md_take(
    struct dj_doc_text* _held,
    struct dj_string*   _tmp
)
{
    _held->text   = _tmp->text;
    _held->length = _tmp->size;
    memset(_tmp,
           0,
           sizeof(*_tmp));

    // nothing was built: hold the empty string
    if (_held->text == NULL)
    {
        _held->text = (char*)calloc(1u,
                                    1u);
    }

    return;
}

/**
 * @brief Releases held strings and empties the count; it cannot fail.
 *
 * @param[in,out] _texts  the held strings.
 * @param[in,out] _count  how many.
 */
static void
d_internal_doc_md_release(
    struct dj_doc_text* _texts,
    size_t*             _count
)
{
    size_t i = 0u;

    for (i = 0u; i < *_count; ++i)
    {
        free(_texts[i].text);
    }

    *_count = 0u;

    return;
}

/**
 * @brief Drops the table in flight; it cannot fail.
 *
 * @param[in,out] _md  the Markdown renderer.
 */
static void
d_internal_doc_md_clear_table(
    struct dj_doc_markdown_renderer* _md
)
{
    d_internal_doc_md_release(_md->headers,
                              &_md->columns);
    d_internal_doc_md_release(_md->row,
                              &_md->row_count);
    _md->head_open = 0;

    return;
}

/**
 * @brief Appends one pipe row, its bars at both ends, padded with empty
 *        cells to a count.
 *
 * @param[in,out] _md      the Markdown renderer.
 * @param[in]     _cells   the cells.
 * @param[in]     _count   how many.
 * @param[in]     _pad_to  the fewest cells the row is written with.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_emit_row(
    struct dj_doc_markdown_renderer* _md,
    const struct dj_doc_text*        _cells,
    size_t                           _count,
    size_t                           _pad_to
)
{
    const size_t cells = (_count > _pad_to) ? _count : _pad_to;
    size_t       i     = 0u;

    if (!d_internal_doc_md_out(_md,
                               "|",
                               1u))
    {
        return 0;
    }

    for (i = 0u; i < cells; ++i)
    {
        if ( (!d_internal_doc_md_out(_md,
                                     " ",
                                     1u))                    ||
             ( (i < _count) &&
               (!d_internal_doc_md_out(_md,
                                       _cells[i].text,
                                       _cells[i].length)) )  ||
             (!d_internal_doc_md_out(_md,
                                     " |",
                                     2u)) )
        {
            return 0;
        }
    }

    return d_internal_doc_md_out(_md,
                                 "\n",
                                 1u);
}

/**
 * @brief Writes the header row and its delimiter row, once, and only for a
 *        table with columns.
 *
 * @param[in,out] _md  the Markdown renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_flush_head(
    struct dj_doc_markdown_renderer* _md
)
{
    const char* delimiter = NULL;
    size_t      i         = 0u;

    if ( (_md->head_open) ||
         (_md->columns == 0u) )
    {
        return 1;
    }

    if ( (!d_internal_doc_md_emit_row(_md,
                                      _md->headers,
                                      _md->columns,
                                      0u)) ||
         (!d_internal_doc_md_out(_md,
                                 "|",
                                 1u)) )
    {
        return 0;
    }

    for (i = 0u; i < _md->columns; ++i)
    {
        delimiter = (_md->aligns[i] == (int32_t)D_TEXT_ALIGN_CENTER)
                        ? " :---: |"
                        : ( (_md->aligns[i] == (int32_t)D_TEXT_ALIGN_RIGHT)
                                ? " ---: |"
                                : " :--- |" );

        if (!d_internal_doc_md_out(_md,
                                   delimiter,
                                   strlen(delimiter)))
        {
            return 0;
        }
    }

    _md->head_open = 1;

    return d_internal_doc_md_out(_md,
                                 "\n",
                                 1u);
}


//==============================================================================
// 2.  INTERNAL: SLOTS
//==============================================================================

/**
 * @brief The paragraph slot: the text, emphasised, and a blank line.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _text     the text.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_paragraph(
    void*                           _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;

    return ( (d_internal_doc_md_text(md,
                                     _text,
                                     _length,
                                     _attrs)) &&
             (d_internal_doc_md_out(md,
                                    "\n\n",
                                    2u)) ) ? 1 : 0;
}

/**
 * @brief The heading slot: clear of the last block, a run of '#' from one to
 *        six, a space, the text emphasised, and a blank line.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _level    the depth.
 * @param[in]     _text     the title.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_heading(
    void*                           _context,
    size_t                          _level,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;
    const size_t level = (_level < 1u) ? 1u : ( (_level > 6u) ? 6u : _level );

    return ( (d_internal_doc_md_separate(md))  &&
             (d_internal_doc_md_out(md,
                                    "###### ",
                                    level))    &&
             (d_internal_doc_md_out(md,
                                    " ",
                                    1u))       &&
             (d_internal_doc_md_paragraph(md,
                                          _text,
                                          _length,
                                          _attrs)) ) ? 1 : 0;
}

/**
 * @brief The key_value slot: the key bold with its colon, then the value
 *        emphasised, and a blank line.
 *
 * @param[in,out] _context       the Markdown renderer.
 * @param[in]     _key           the label.
 * @param[in]     _key_length    its length.
 * @param[in]     _value         the value.
 * @param[in]     _value_length  its length.
 * @param[in]     _attrs         the value's hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_key_value(
    void*                           _context,
    const char*                     _key,
    size_t                          _key_length,
    const char*                     _value,
    size_t                          _value_length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;

    if ( (!d_internal_doc_md_out(md,
                                 "**",
                                 2u)) ||
         (!d_internal_doc_md_escape(&md->out,
                                    _key,
                                    _key_length,
                                    0)) )
    {
        return d_internal_doc_md_fail(md);
    }

    return ( (d_internal_doc_md_out(md,
                                    ":** ",
                                    4u)) &&
             (d_internal_doc_md_paragraph(md,
                                          _value,
                                          _value_length,
                                          _attrs)) ) ? 1 : 0;
}

/**
 * @brief The rule slot: clear of the last block, "---" and a blank line.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_rule(
    void*                           _context,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;

    (void)_attrs;

    return ( (d_internal_doc_md_separate(md)) &&
             (d_internal_doc_md_out(md,
                                    "---\n\n",
                                    5u)) ) ? 1 : 0;
}

/**
 * @brief The vertical_space slot: a blank line, whatever the amount.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _amount   ignored.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_space(
    void*                           _context,
    double                          _amount,
    const struct dj_doc_attributes* _attrs
)
{
    (void)_amount;
    (void)_attrs;

    return d_internal_doc_md_out((struct dj_doc_markdown_renderer*)_context,
                                 "\n",
                                 1u);
}

/**
 * @brief The page_break slot: clear of the last block, the inline HTML that
 *        breaks the page.
 *
 * @param[in,out] _context  the Markdown renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_page_break(
    void* _context
)
{
    static const char breaker[] =
        "<div style=\"page-break-after: always\"></div>\n\n";
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;

    return ( (d_internal_doc_md_separate(md)) &&
             (d_internal_doc_md_out(md,
                                    breaker,
                                    sizeof(breaker) - 1u)) ) ? 1 : 0;
}

/**
 * @brief The begin_list slot: a level of nesting, numbered from none.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _ordered  non-zero to number its items.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_begin_list(
    void*                           _context,
    int32_t                         _ordered,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;
    size_t capacity = md->depth_capacity;

    (void)_attrs;

    // the two stacks grow together, to one capacity
    if ( (!d_internal_doc_md_room(&md->ordered,
                                  &capacity,
                                  md->depth,
                                  sizeof(*md->ordered))) ||
         (!d_internal_doc_md_room(&md->counters,
                                  &md->depth_capacity,
                                  md->depth,
                                  sizeof(*md->counters))) )
    {
        return d_internal_doc_md_fail(md);
    }

    md->ordered[md->depth]  = (_ordered != 0) ? 1 : 0;
    md->counters[md->depth] = 0u;
    ++md->depth;

    return 1;
}

/**
 * @brief The list_item slot: indented two spaces a level below the first,
 *        "N. " in an ordered list and "- " otherwise, the text emphasised,
 *        and a newline.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _text     the item.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_list_item(
    void*                           _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;
    const size_t depth  = md->depth;
    size_t       indent = (depth > 0u)
                              ? ((depth - 1u) * D_INTERNAL_DOC_MD_INDENT)
                              : 0u;
    char         number[32];  // filled by snprintf
    int          written = 0;

    for (; indent > 0u; --indent)
    {
        if (!d_internal_doc_md_out(md,
                                   " ",
                                   1u))
        {
            return 0;
        }
    }

    if ( (depth > 0u) &&
         (md->ordered[depth - 1u]) )
    {
        ++md->counters[depth - 1u];
        written = snprintf(number,
                           sizeof(number),
                           "%lu. ",
                           (unsigned long)md->counters[depth - 1u]);

        if (!d_internal_doc_md_out(md,
                                   number,
                                   (size_t)written))
        {
            return 0;
        }
    }
    else if (!d_internal_doc_md_out(md,
                                    "- ",
                                    2u))
    {
        return 0;
    }

    return ( (d_internal_doc_md_text(md,
                                     _text,
                                     _length,
                                     _attrs)) &&
             (d_internal_doc_md_out(md,
                                    "\n",
                                    1u)) ) ? 1 : 0;
}

/**
 * @brief The end_list slot: closes the innermost list, if one is open, and
 *        after the outermost a blank line.
 *
 * @param[in,out] _context  the Markdown renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_end_list(
    void* _context
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;

    if (md->depth > 0u)
    {
        --md->depth;
    }

    return (md->depth == 0u) ? d_internal_doc_md_out(md,
                                                     "\n",
                                                     1u)
                             : 1;
}

/**
 * @brief The begin_table slot: drops any table in flight, and starts clear
 *        of the last block.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_begin_table(
    void*                           _context,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;

    (void)_attrs;
    d_internal_doc_md_clear_table(md);

    return d_internal_doc_md_separate(md);
}

/**
 * @brief The table_column slot: the header, escaped for a cell, and the
 *        column's `align`.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _header   the header.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    the column's hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_table_column(
    void*                           _context,
    const char*                     _header,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;
    struct dj_string tmp      = { 0u, NULL, 0u };
    size_t           capacity = md->columns_capacity;

    // the two column arrays grow together, to one capacity
    if ( (!d_internal_doc_md_room(&md->headers,
                                  &capacity,
                                  md->columns,
                                  sizeof(*md->headers)))  ||
         (!d_internal_doc_md_room(&md->aligns,
                                  &md->columns_capacity,
                                  md->columns,
                                  sizeof(*md->aligns)))   ||
         (!d_internal_doc_md_escape(&tmp,
                                    _header,
                                    _length,
                                    1)) )
    {
        d_string_free_contents(&tmp);

        return d_internal_doc_md_fail(md);
    }

    d_internal_doc_md_take(&md->headers[md->columns],
                           &tmp);

    if (md->headers[md->columns].text == NULL)
    {
        return d_internal_doc_md_fail(md);
    }

    md->aligns[md->columns] =
        d_doc_attributes_align(_attrs,
                               (int32_t)D_TEXT_ALIGN_LEFT);
    ++md->columns;

    return 1;
}

/**
 * @brief The begin_row slot: the header, once, then an empty row.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_begin_row(
    void*                           _context,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;

    (void)_attrs;
    d_internal_doc_md_release(md->row,
                              &md->row_count);

    return d_internal_doc_md_flush_head(md);
}

/**
 * @brief The cell slot: the text, escaped for a cell and emphasised, held
 *        on the row.
 *
 * @param[in,out] _context  the Markdown renderer.
 * @param[in]     _text     the text.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    its hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_cell(
    void*                           _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;
    struct dj_string tmp = { 0u, NULL, 0u };

    if ( (!d_internal_doc_md_room(&md->row,
                                  &md->row_capacity,
                                  md->row_count,
                                  sizeof(*md->row))) ||
         (!d_internal_doc_md_emphasised(&tmp,
                                        _text,
                                        _length,
                                        _attrs,
                                        1)) )
    {
        d_string_free_contents(&tmp);

        return d_internal_doc_md_fail(md);
    }

    d_internal_doc_md_take(&md->row[md->row_count],
                           &tmp);

    if (md->row[md->row_count].text == NULL)
    {
        return d_internal_doc_md_fail(md);
    }

    ++md->row_count;

    return 1;
}

/**
 * @brief The end_row slot: the row, padded to the columns, and a new one.
 *
 * @param[in,out] _context  the Markdown renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_end_row(
    void* _context
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;
    const int32_t ok = d_internal_doc_md_emit_row(md,
                                                  md->row,
                                                  md->row_count,
                                                  md->columns);

    d_internal_doc_md_release(md->row,
                              &md->row_count);

    return ok;
}

/**
 * @brief The end_table slot: the header of a table that had no row, the
 *        table dropped, and a newline.
 *
 * @param[in,out] _context  the Markdown renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_md_end_table(
    void* _context
)
{
    struct dj_doc_markdown_renderer* md =
        (struct dj_doc_markdown_renderer*)_context;
    const int32_t ok = d_internal_doc_md_flush_head(md);

    d_internal_doc_md_clear_table(md);

    return ( (ok) &&
             (d_internal_doc_md_out(md,
                                    "\n",
                                    1u)) ) ? 1 : 0;
}


//==============================================================================
// 3.  THE MARKDOWN RENDERER
//==============================================================================

/*
d_doc_markdown_renderer_init
  The slots DMarkdownDocumentRenderer overrides; write_line is a paragraph.
*/
int32_t
d_doc_markdown_renderer_init(
    struct dj_doc_markdown_renderer* _markdown,
    struct dj_doc_renderer*          _renderer
)
{
    if ( (_markdown == NULL) ||
         (_renderer == NULL) )
    {
        return 0;
    }

    memset(_markdown,
           0,
           sizeof(*_markdown));
    memset(_renderer,
           0,
           sizeof(*_renderer));

    _renderer->size           = sizeof(*_renderer);
    _renderer->context        = _markdown;
    _renderer->write_line     = d_internal_doc_md_paragraph;
    _renderer->heading        = d_internal_doc_md_heading;
    _renderer->paragraph      = d_internal_doc_md_paragraph;
    _renderer->key_value      = d_internal_doc_md_key_value;
    _renderer->rule           = d_internal_doc_md_rule;
    _renderer->vertical_space = d_internal_doc_md_space;
    _renderer->page_break     = d_internal_doc_md_page_break;
    _renderer->begin_list     = d_internal_doc_md_begin_list;
    _renderer->list_item      = d_internal_doc_md_list_item;
    _renderer->end_list       = d_internal_doc_md_end_list;
    _renderer->begin_table    = d_internal_doc_md_begin_table;
    _renderer->table_column   = d_internal_doc_md_table_column;
    _renderer->begin_row      = d_internal_doc_md_begin_row;
    _renderer->cell           = d_internal_doc_md_cell;
    _renderer->end_row        = d_internal_doc_md_end_row;
    _renderer->end_table      = d_internal_doc_md_end_table;

    return 1;
}

/*
d_doc_markdown_renderer_free
  The table in flight, the arrays, then the document.
*/
void
d_doc_markdown_renderer_free(
    struct dj_doc_markdown_renderer* _markdown
)
{
    if (_markdown == NULL)
    {
        return;
    }

    d_internal_doc_md_clear_table(_markdown);
    free(_markdown->ordered);
    free(_markdown->counters);
    free(_markdown->headers);
    free(_markdown->aligns);
    free(_markdown->row);
    d_string_free_contents(&_markdown->out);
    memset(_markdown,
           0,
           sizeof(*_markdown));

    return;
}

/*
d_doc_markdown_renderer_clear
  DMarkdownDocumentRenderer::clear, which also forgets a failure.
*/
void
d_doc_markdown_renderer_clear(
    struct dj_doc_markdown_renderer* _markdown
)
{
    d_internal_doc_md_clear_table(_markdown);
    d_string_clear(&_markdown->out);
    _markdown->depth  = 0u;
    _markdown->failed = 0;

    return;
}

/*
d_doc_markdown_renderer_text
  DMarkdownDocumentRenderer::str.
*/
const char*
d_doc_markdown_renderer_text(
    const struct dj_doc_markdown_renderer* _markdown,
    size_t*                                _length
)
{
    if (_length != NULL)
    {
        *_length = _markdown->out.size;
    }

    return (_markdown->out.text != NULL) ? _markdown->out.text : "";
}

/*
d_doc_markdown_renderer_failed
  Whether a call has failed since the last clear.
*/
int32_t
d_doc_markdown_renderer_failed(
    const struct dj_doc_markdown_renderer* _markdown
)
{
    return _markdown->failed;
}

/*
d_doc_markdown_renderer_write_to
  DMarkdownDocumentRenderer::write_to.
*/
int32_t
d_doc_markdown_renderer_write_to(
    const struct dj_doc_markdown_renderer* _markdown,
    struct dj_ostream*                     _os
)
{
    if ( (_markdown == NULL) ||
         (_os == NULL) )
    {
        return 0;
    }

    if (_markdown->out.size == 0u)
    {
        return 1;
    }

    return d_ostream_write(_os,
                           _markdown->out.text,
                           _markdown->out.size) ? 1 : 0;
}
