/*******************************************************************************
* djinterp [utility]                                         document_renderer.c
*
* The renderer protocol's calls, with the C++'s defaults for empty slots, and
* the plain-text renderer, which follows DPlainDocumentRenderer step for step.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/document_renderer.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/document/document_renderer.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL, offsetof
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // memcpy, memset
// djinterp
#include "../../../../../inc/djinterp/c/util/ostream/ostream.h"  // d_ostream_write
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, SIZE_MAX


//==============================================================================
// 1.  INTERNAL: SLOTS
//==============================================================================

// D_INTERNAL_DOC_SLOT
//   macro: a renderer's slot, or NULL when its table's size stops short of it.
#define D_INTERNAL_DOC_SLOT(renderer, name)                                    \
    ( ((renderer)->size >= (offsetof(struct dj_doc_renderer, name) +           \
                            sizeof((renderer)->name)))                         \
          ? (renderer)->name                                                   \
          : NULL )

// D_INTERNAL_DOC_PLAIN_INDENT
//   constant: the spaces a list indents by, a level.
#define D_INTERNAL_DOC_PLAIN_INDENT  2u

// D_INTERNAL_DOC_PLAIN_RULE
//   constant: the dashes in a rule with no `width` hint.
#define D_INTERNAL_DOC_PLAIN_RULE    64u

/**
 * @brief Tells whether text can be read: a pointer, or no length; it cannot
 *        fail.
 *
 * @param[in] _text    the text, or NULL.
 * @param[in] _length  its length.
 *
 * @return 1 or 0.
 */
static int32_t
d_internal_doc_text_ok(
    const char* _text,
    size_t      _length
)
{
    return ( (_text != NULL) ||
             (_length == 0u) ) ? 1 : 0;
}


//==============================================================================
// 2.  THE PROTOCOL AND ITS CALLS
//==============================================================================

/*
d_doc_renderer_is_valid
  The table reaches its write_line slot, and fills it.
*/
int32_t
d_doc_renderer_is_valid(
    const struct dj_doc_renderer* _renderer
)
{
    if (_renderer == NULL)
    {
        return 0;
    }

    return (D_INTERNAL_DOC_SLOT(_renderer,
                                write_line) != NULL) ? 1 : 0;
}

/*
d_doc_render_write_line
  The required slot.
*/
int32_t
d_doc_render_write_line(
    const struct dj_doc_renderer*   _renderer,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    if ( (!d_doc_renderer_is_valid(_renderer)) ||
         (!d_internal_doc_text_ok(_text,
                                  _length)) )
    {
        return 0;
    }

    return _renderer->write_line(_renderer->context,
                                 (_text != NULL) ? _text : "",
                                 _length,
                                 _attrs);
}

/*
d_doc_render_begin_document
  By default, nothing.
*/
int32_t
d_doc_render_begin_document(
    const struct dj_doc_renderer*   _renderer,
    const struct dj_doc_attributes* _attrs
)
{
    if (!d_doc_renderer_is_valid(_renderer))
    {
        return 0;
    }

    if (D_INTERNAL_DOC_SLOT(_renderer,
                            begin_document) == NULL)
    {
        return 1;
    }

    return _renderer->begin_document(_renderer->context,
                                     _attrs);
}

/*
d_doc_render_end_document
  By default, nothing.
*/
int32_t
d_doc_render_end_document(
    const struct dj_doc_renderer* _renderer
)
{
    if (!d_doc_renderer_is_valid(_renderer))
    {
        return 0;
    }

    if (D_INTERNAL_DOC_SLOT(_renderer,
                            end_document) == NULL)
    {
        return 1;
    }

    return _renderer->end_document(_renderer->context);
}

/*
d_doc_render_heading
  By default, a line.
*/
int32_t
d_doc_render_heading(
    const struct dj_doc_renderer*   _renderer,
    size_t                          _level,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    if ( (!d_doc_renderer_is_valid(_renderer)) ||
         (!d_internal_doc_text_ok(_text,
                                  _length)) )
    {
        return 0;
    }

    if (D_INTERNAL_DOC_SLOT(_renderer,
                            heading) == NULL)
    {
        return d_doc_render_write_line(_renderer,
                                       _text,
                                       _length,
                                       _attrs);
    }

    return _renderer->heading(_renderer->context,
                              _level,
                              (_text != NULL) ? _text : "",
                              _length,
                              _attrs);
}

/*
d_doc_render_paragraph
  By default, a line.
*/
int32_t
d_doc_render_paragraph(
    const struct dj_doc_renderer*   _renderer,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    if ( (!d_doc_renderer_is_valid(_renderer)) ||
         (!d_internal_doc_text_ok(_text,
                                  _length)) )
    {
        return 0;
    }

    if (D_INTERNAL_DOC_SLOT(_renderer,
                            paragraph) == NULL)
    {
        return d_doc_render_write_line(_renderer,
                                       _text,
                                       _length,
                                       _attrs);
    }

    return _renderer->paragraph(_renderer->context,
                                (_text != NULL) ? _text : "",
                                _length,
                                _attrs);
}

/*
d_doc_render_key_value
  By default, the one line "key: value", put together here.
*/
int32_t
d_doc_render_key_value(
    const struct dj_doc_renderer*   _renderer,
    const char*                     _key,
    size_t                          _key_length,
    const char*                     _value,
    size_t                          _value_length,
    const struct dj_doc_attributes* _attrs
)
{
    char*   line   = NULL;
    size_t  length = 0u;
    int32_t ok     = 0;

    if ( (!d_doc_renderer_is_valid(_renderer))   ||
         (!d_internal_doc_text_ok(_key,
                                  _key_length))  ||
         (!d_internal_doc_text_ok(_value,
                                  _value_length)) )
    {
        return 0;
    }

    if (D_INTERNAL_DOC_SLOT(_renderer,
                            key_value) != NULL)
    {
        return _renderer->key_value(_renderer->context,
                                    (_key != NULL) ? _key : "",
                                    _key_length,
                                    (_value != NULL) ? _value : "",
                                    _value_length,
                                    _attrs);
    }

    length = _key_length + 2u + _value_length;
    line   = (char*)malloc(length + 1u);

    if (line == NULL)
    {
        return 0;
    }

    if (_key_length > 0u)
    {
        memcpy(line,
               _key,
               _key_length);
    }

    line[_key_length]      = ':';
    line[_key_length + 1u] = ' ';

    if (_value_length > 0u)
    {
        memcpy(line + _key_length + 2u,
               _value,
               _value_length);
    }

    line[length] = '\0';
    ok           = d_doc_render_write_line(_renderer,
                                           line,
                                           length,
                                           _attrs);
    free(line);

    return ok;
}

/*
d_doc_render_rule
  By default, nothing.
*/
int32_t
d_doc_render_rule(
    const struct dj_doc_renderer*   _renderer,
    const struct dj_doc_attributes* _attrs
)
{
    if (!d_doc_renderer_is_valid(_renderer))
    {
        return 0;
    }

    if (D_INTERNAL_DOC_SLOT(_renderer,
                            rule) == NULL)
    {
        return 1;
    }

    return _renderer->rule(_renderer->context,
                           _attrs);
}

/*
d_doc_render_vertical_space
  By default, nothing.
*/
int32_t
d_doc_render_vertical_space(
    const struct dj_doc_renderer*   _renderer,
    double                          _amount,
    const struct dj_doc_attributes* _attrs
)
{
    if (!d_doc_renderer_is_valid(_renderer))
    {
        return 0;
    }

    if (D_INTERNAL_DOC_SLOT(_renderer,
                            vertical_space) == NULL)
    {
        return 1;
    }

    return _renderer->vertical_space(_renderer->context,
                                     _amount,
                                     _attrs);
}

/*
d_doc_render_page_break
  By default, nothing.
*/
int32_t
d_doc_render_page_break(
    const struct dj_doc_renderer* _renderer
)
{
    if (!d_doc_renderer_is_valid(_renderer))
    {
        return 0;
    }

    if (D_INTERNAL_DOC_SLOT(_renderer,
                            page_break) == NULL)
    {
        return 1;
    }

    return _renderer->page_break(_renderer->context);
}

/*
d_doc_render_begin_list
  By default, nothing.
*/
int32_t
d_doc_render_begin_list(
    const struct dj_doc_renderer*   _renderer,
    int32_t                         _ordered,
    const struct dj_doc_attributes* _attrs
)
{
    if (!d_doc_renderer_is_valid(_renderer))
    {
        return 0;
    }

    if (D_INTERNAL_DOC_SLOT(_renderer,
                            begin_list) == NULL)
    {
        return 1;
    }

    return _renderer->begin_list(_renderer->context,
                                 _ordered,
                                 _attrs);
}

/*
d_doc_render_list_item
  By default, a line.
*/
int32_t
d_doc_render_list_item(
    const struct dj_doc_renderer*   _renderer,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    if ( (!d_doc_renderer_is_valid(_renderer)) ||
         (!d_internal_doc_text_ok(_text,
                                  _length)) )
    {
        return 0;
    }

    if (D_INTERNAL_DOC_SLOT(_renderer,
                            list_item) == NULL)
    {
        return d_doc_render_write_line(_renderer,
                                       _text,
                                       _length,
                                       _attrs);
    }

    return _renderer->list_item(_renderer->context,
                                (_text != NULL) ? _text : "",
                                _length,
                                _attrs);
}

/*
d_doc_render_end_list
  By default, nothing.
*/
int32_t
d_doc_render_end_list(
    const struct dj_doc_renderer* _renderer
)
{
    if (!d_doc_renderer_is_valid(_renderer))
    {
        return 0;
    }

    if (D_INTERNAL_DOC_SLOT(_renderer,
                            end_list) == NULL)
    {
        return 1;
    }

    return _renderer->end_list(_renderer->context);
}

/*
d_doc_render_begin_table
  By default, nothing.
*/
int32_t
d_doc_render_begin_table(
    const struct dj_doc_renderer*   _renderer,
    const struct dj_doc_attributes* _attrs
)
{
    if (!d_doc_renderer_is_valid(_renderer))
    {
        return 0;
    }

    if (D_INTERNAL_DOC_SLOT(_renderer,
                            begin_table) == NULL)
    {
        return 1;
    }

    return _renderer->begin_table(_renderer->context,
                                  _attrs);
}

/*
d_doc_render_table_column
  By default, nothing.
*/
int32_t
d_doc_render_table_column(
    const struct dj_doc_renderer*   _renderer,
    const char*                     _header,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    if ( (!d_doc_renderer_is_valid(_renderer)) ||
         (!d_internal_doc_text_ok(_header,
                                  _length)) )
    {
        return 0;
    }

    if (D_INTERNAL_DOC_SLOT(_renderer,
                            table_column) == NULL)
    {
        return 1;
    }

    return _renderer->table_column(_renderer->context,
                                   (_header != NULL) ? _header : "",
                                   _length,
                                   _attrs);
}

/*
d_doc_render_begin_row
  By default, nothing.
*/
int32_t
d_doc_render_begin_row(
    const struct dj_doc_renderer*   _renderer,
    const struct dj_doc_attributes* _attrs
)
{
    if (!d_doc_renderer_is_valid(_renderer))
    {
        return 0;
    }

    if (D_INTERNAL_DOC_SLOT(_renderer,
                            begin_row) == NULL)
    {
        return 1;
    }

    return _renderer->begin_row(_renderer->context,
                                _attrs);
}

/*
d_doc_render_cell
  By default, nothing.
*/
int32_t
d_doc_render_cell(
    const struct dj_doc_renderer*   _renderer,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    if ( (!d_doc_renderer_is_valid(_renderer)) ||
         (!d_internal_doc_text_ok(_text,
                                  _length)) )
    {
        return 0;
    }

    if (D_INTERNAL_DOC_SLOT(_renderer,
                            cell) == NULL)
    {
        return 1;
    }

    return _renderer->cell(_renderer->context,
                           (_text != NULL) ? _text : "",
                           _length,
                           _attrs);
}

/*
d_doc_render_end_row
  By default, nothing.
*/
int32_t
d_doc_render_end_row(
    const struct dj_doc_renderer* _renderer
)
{
    if (!d_doc_renderer_is_valid(_renderer))
    {
        return 0;
    }

    if (D_INTERNAL_DOC_SLOT(_renderer,
                            end_row) == NULL)
    {
        return 1;
    }

    return _renderer->end_row(_renderer->context);
}

/*
d_doc_render_end_table
  By default, nothing.
*/
int32_t
d_doc_render_end_table(
    const struct dj_doc_renderer* _renderer
)
{
    if (!d_doc_renderer_is_valid(_renderer))
    {
        return 0;
    }

    if (D_INTERNAL_DOC_SLOT(_renderer,
                            end_table) == NULL)
    {
        return 1;
    }

    return _renderer->end_table(_renderer->context);
}


//==============================================================================
// 3.  INTERNAL: THE PLAIN RENDERER'S STORAGE
//==============================================================================

/**
 * @brief Records a failure, and fails; it cannot fail.
 *
 * @param[in,out] _plain  the plain renderer.
 *
 * @return 0.
 */
static int32_t
d_internal_doc_plain_fail(
    struct dj_doc_plain_renderer* _plain
)
{
    _plain->failed = 1;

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
d_internal_doc_plain_room(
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
 * @brief Copies text into a held string.
 *
 * @param[out] _out     the held string.
 * @param[in]  _text    the text.
 * @param[in]  _length  its length.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_plain_hold(
    struct dj_doc_text* _out,
    const char*         _text,
    size_t              _length
)
{
    _out->length = _length;
    _out->text   = (char*)malloc(_length + 1u);

    if (_out->text == NULL)
    {
        return 0;
    }

    if (_length > 0u)
    {
        memcpy(_out->text,
               _text,
               _length);
    }

    _out->text[_length] = '\0';

    return 1;
}

/**
 * @brief Releases a row's cells and empties it; it cannot fail.
 *
 * @param[in,out] _row  the row.
 */
static void
d_internal_doc_plain_row_free(
    struct dj_doc_plain_row* _row
)
{
    size_t c = 0u;

    for (c = 0u; c < _row->count; ++c)
    {
        free(_row->cells[c].text);
    }

    free(_row->cells);
    memset(_row,
           0,
           sizeof(*_row));

    return;
}

/**
 * @brief Drops the table in flight: its columns, rows and the row being
 *        filled; it cannot fail.
 *
 * @param[in,out] _plain  the plain renderer.
 */
static void
d_internal_doc_plain_clear_table(
    struct dj_doc_plain_renderer* _plain
)
{
    size_t i = 0u;

    for (i = 0u; i < _plain->columns; ++i)
    {
        free(_plain->headers[i].text);
    }

    for (i = 0u; i < _plain->row_count; ++i)
    {
        d_internal_doc_plain_row_free(&_plain->rows[i]);
    }

    d_internal_doc_plain_row_free(&_plain->row);
    _plain->columns   = 0u;
    _plain->row_count = 0u;

    return;
}

/**
 * @brief Appends bytes to the document.
 *
 * @param[in,out] _plain   the plain renderer.
 * @param[in]     _text    the bytes.
 * @param[in]     _length  how many.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_plain_put(
    struct dj_doc_plain_renderer* _plain,
    const char*                   _text,
    size_t                        _length
)
{
    if (_length == 0u)
    {
        return 1;
    }

    if (!d_string_append_buffer(&_plain->out,
                                _text,
                                _length))
    {
        return d_internal_doc_plain_fail(_plain);
    }

    return 1;
}

/**
 * @brief Appends a run of one byte to the document, with room for all of it
 *        found first, so a run too long to hold fails before it is begun.
 *
 * @param[in,out] _plain  the plain renderer.
 * @param[in]     _c      the byte.
 * @param[in]     _count  how many times.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_plain_run(
    struct dj_doc_plain_renderer* _plain,
    char                          _c,
    size_t                        _count
)
{
    char   chunk[64];  // filled before it is read: by memset
    size_t left = _count;
    size_t take = 0u;

    memset(chunk,
           _c,
           sizeof(chunk));

    // the run, and the terminator, must fit in a size_t and in memory
    if ( (_count >= (SIZE_MAX - _plain->out.size)) ||
         (!d_string_reserve(&_plain->out,
                            _plain->out.size + _count + 1u)) )
    {
        return d_internal_doc_plain_fail(_plain);
    }

    while (left > 0u)
    {
        take = (left < sizeof(chunk)) ? left : sizeof(chunk);

        if (!d_internal_doc_plain_put(_plain,
                                      chunk,
                                      take))
        {
            return 0;
        }

        left -= take;
    }

    return 1;
}


//==============================================================================
// 4.  INTERNAL: THE PLAIN RENDERER'S SLOTS
//==============================================================================

/**
 * @brief The write_line slot: the text and a newline.
 *
 * @param[in,out] _context  the plain renderer.
 * @param[in]     _text     the line.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_plain_write_line(
    void*                           _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_plain_renderer* plain = (struct dj_doc_plain_renderer*)
                                              _context;

    (void)_attrs;

    return ( (d_internal_doc_plain_put(plain,
                                       _text,
                                       _length)) &&
             (d_internal_doc_plain_put(plain,
                                       "\n",
                                       1u)) ) ? 1 : 0;
}

/**
 * @brief The heading slot: a blank line before it unless it starts the
 *        document, the text, and for levels 1 and 2 an underline as long as
 *        the text, of '=' and '-'.
 *
 * @param[in,out] _context  the plain renderer.
 * @param[in]     _level    the depth.
 * @param[in]     _text     the title.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_plain_heading(
    void*                           _context,
    size_t                          _level,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_plain_renderer* plain = (struct dj_doc_plain_renderer*)
                                              _context;

    (void)_attrs;

    if ( (plain->out.size > 0u) &&
         (!d_internal_doc_plain_put(plain,
                                    "\n",
                                    1u)) )
    {
        return 0;
    }

    if (!d_internal_doc_plain_write_line(plain,
                                         _text,
                                         _length,
                                         NULL))
    {
        return 0;
    }

    if (_level <= 2u)
    {
        return ( (d_internal_doc_plain_run(plain,
                                           (_level <= 1u) ? '=' : '-',
                                           _length)) &&
                 (d_internal_doc_plain_put(plain,
                                           "\n",
                                           1u)) ) ? 1 : 0;
    }

    return 1;
}

/**
 * @brief The rule slot: dashes, as many as the `width` hint, or 64.
 *
 * @param[in,out] _context  the plain renderer.
 * @param[in]     _attrs    the hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_plain_rule(
    void*                           _context,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_plain_renderer* plain = (struct dj_doc_plain_renderer*)
                                              _context;
    size_t width = d_doc_parse_size(d_doc_attributes_value_or(_attrs,
                                                              D_DOC_ATTR_WIDTH,
                                                              ""));

    if (width == 0u)
    {
        width = D_INTERNAL_DOC_PLAIN_RULE;
    }

    return ( (d_internal_doc_plain_run(plain,
                                       '-',
                                       width)) &&
             (d_internal_doc_plain_put(plain,
                                       "\n",
                                       1u)) ) ? 1 : 0;
}

/**
 * @brief The vertical_space slot: a blank line, whatever the amount.
 *
 * @param[in,out] _context  the plain renderer.
 * @param[in]     _amount   ignored.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_plain_space(
    void*                           _context,
    double                          _amount,
    const struct dj_doc_attributes* _attrs
)
{
    (void)_amount;
    (void)_attrs;

    return d_internal_doc_plain_put((struct dj_doc_plain_renderer*)_context,
                                    "\n",
                                    1u);
}

/**
 * @brief The page_break slot: a form feed.
 *
 * @param[in,out] _context  the plain renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_plain_page_break(
    void* _context
)
{
    return d_internal_doc_plain_put((struct dj_doc_plain_renderer*)_context,
                                    "\f",
                                    1u);
}

/**
 * @brief The begin_list slot: a level of nesting, numbered from none.
 *
 * @param[in,out] _context  the plain renderer.
 * @param[in]     _ordered  non-zero to number its items.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_plain_begin_list(
    void*                           _context,
    int32_t                         _ordered,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_plain_renderer* plain = (struct dj_doc_plain_renderer*)
                                              _context;
    size_t capacity = plain->depth_capacity;

    (void)_attrs;

    // the two stacks grow together, to one capacity
    if ( (!d_internal_doc_plain_room(&plain->ordered,
                                     &capacity,
                                     plain->depth,
                                     sizeof(*plain->ordered))) ||
         (!d_internal_doc_plain_room(&plain->counters,
                                     &plain->depth_capacity,
                                     plain->depth,
                                     sizeof(*plain->counters))) )
    {
        return d_internal_doc_plain_fail(plain);
    }

    plain->ordered[plain->depth]  = (_ordered != 0) ? 1 : 0;
    plain->counters[plain->depth] = 0u;
    ++plain->depth;

    return 1;
}

/**
 * @brief The list_item slot: indented two spaces a level below the first,
 *        numbered "N. " in an ordered list and "- " otherwise; an item
 *        outside any list is at the margin, with "- ".
 *
 * @param[in,out] _context  the plain renderer.
 * @param[in]     _text     the item.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_plain_list_item(
    void*                           _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_plain_renderer* plain = (struct dj_doc_plain_renderer*)
                                              _context;
    const size_t depth  = plain->depth;
    const size_t indent = (depth > 0u)
                              ? ((depth - 1u) * D_INTERNAL_DOC_PLAIN_INDENT)
                              : 0u;
    char         number[32];  // filled before it is read: by snprintf
    int          written = 0;

    (void)_attrs;

    if (!d_internal_doc_plain_run(plain,
                                  ' ',
                                  indent))
    {
        return 0;
    }

    if ( (depth > 0u) &&
         (plain->ordered[depth - 1u]) )
    {
        ++plain->counters[depth - 1u];
        written = snprintf(number,
                           sizeof(number),
                           "%lu. ",
                           (unsigned long)plain->counters[depth - 1u]);

        if (!d_internal_doc_plain_put(plain,
                                      number,
                                      (size_t)written))
        {
            return 0;
        }
    }
    else if (!d_internal_doc_plain_put(plain,
                                       "- ",
                                       2u))
    {
        return 0;
    }

    return d_internal_doc_plain_write_line(plain,
                                           _text,
                                           _length,
                                           NULL);
}

/**
 * @brief The end_list slot: closes the innermost list, if one is open.
 *
 * @param[in,out] _context  the plain renderer.
 *
 * @return 1.
 */
static int32_t
d_internal_doc_plain_end_list(
    void* _context
)
{
    struct dj_doc_plain_renderer* plain = (struct dj_doc_plain_renderer*)
                                              _context;

    if (plain->depth > 0u)
    {
        --plain->depth;
    }

    return 1;
}

/**
 * @brief The begin_table slot: drops any table in flight.
 *
 * @param[in,out] _context  the plain renderer.
 * @param[in]     _attrs    ignored.
 *
 * @return 1.
 */
static int32_t
d_internal_doc_plain_begin_table(
    void*                           _context,
    const struct dj_doc_attributes* _attrs
)
{
    (void)_attrs;
    d_internal_doc_plain_clear_table((struct dj_doc_plain_renderer*)_context);

    return 1;
}

/**
 * @brief The table_column slot: the column's header, its `align`, and its
 *        `width` hint.
 *
 * @param[in,out] _context  the plain renderer.
 * @param[in]     _header   the header.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    the column's hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_plain_table_column(
    void*                           _context,
    const char*                     _header,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_plain_renderer* plain = (struct dj_doc_plain_renderer*)
                                              _context;
    size_t capacity_a = plain->columns_capacity;
    size_t capacity_b = plain->columns_capacity;

    // the three column arrays grow together, to one capacity
    if ( (!d_internal_doc_plain_room(&plain->headers,
                                     &capacity_a,
                                     plain->columns,
                                     sizeof(*plain->headers)))  ||
         (!d_internal_doc_plain_room(&plain->aligns,
                                     &capacity_b,
                                     plain->columns,
                                     sizeof(*plain->aligns)))   ||
         (!d_internal_doc_plain_room(&plain->hints,
                                     &plain->columns_capacity,
                                     plain->columns,
                                     sizeof(*plain->hints)))    ||
         (!d_internal_doc_plain_hold(&plain->headers[plain->columns],
                                     _header,
                                     _length)) )
    {
        return d_internal_doc_plain_fail(plain);
    }

    plain->aligns[plain->columns] =
        d_doc_attributes_align(_attrs,
                               (int32_t)D_TEXT_ALIGN_LEFT);
    plain->hints[plain->columns]  =
        d_doc_parse_size(d_doc_attributes_value_or(_attrs,
                                                   D_DOC_ATTR_WIDTH,
                                                   ""));
    ++plain->columns;

    return 1;
}

/**
 * @brief The begin_row slot: empties the row being filled.
 *
 * @param[in,out] _context  the plain renderer.
 * @param[in]     _attrs    ignored.
 *
 * @return 1.
 */
static int32_t
d_internal_doc_plain_begin_row(
    void*                           _context,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_plain_renderer* plain = (struct dj_doc_plain_renderer*)
                                              _context;

    (void)_attrs;
    d_internal_doc_plain_row_free(&plain->row);

    return 1;
}

/**
 * @brief The cell slot: the cell's text, on the row being filled.
 *
 * @param[in,out] _context  the plain renderer.
 * @param[in]     _text     the text.
 * @param[in]     _length   its length.
 * @param[in]     _attrs    ignored.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_plain_cell(
    void*                           _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    struct dj_doc_plain_renderer* plain = (struct dj_doc_plain_renderer*)
                                              _context;

    (void)_attrs;

    if ( (!d_internal_doc_plain_room(&plain->row.cells,
                                     &plain->row.capacity,
                                     plain->row.count,
                                     sizeof(*plain->row.cells))) ||
         (!d_internal_doc_plain_hold(&plain->row.cells[plain->row.count],
                                     _text,
                                     _length)) )
    {
        return d_internal_doc_plain_fail(plain);
    }

    ++plain->row.count;

    return 1;
}

/**
 * @brief The end_row slot: the row joins the table's, and a new one starts.
 *
 * @param[in,out] _context  the plain renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_plain_end_row(
    void* _context
)
{
    struct dj_doc_plain_renderer* plain = (struct dj_doc_plain_renderer*)
                                              _context;

    if (!d_internal_doc_plain_room(&plain->rows,
                                   &plain->rows_capacity,
                                   plain->row_count,
                                   sizeof(*plain->rows)))
    {
        return d_internal_doc_plain_fail(plain);
    }

    plain->rows[plain->row_count] = plain->row;
    ++plain->row_count;
    memset(&plain->row,
           0,
           sizeof(plain->row));

    return 1;
}

/**
 * @brief Appends one cell, padded to a width under an alignment; a cell as
 *        wide as its column, or wider, is written as it is.
 *
 * @param[in,out] _plain   the plain renderer.
 * @param[in]     _text    the cell's text.
 * @param[in]     _length  its length.
 * @param[in]     _width   the column's width.
 * @param[in]     _align   the column's alignment.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_plain_pad(
    struct dj_doc_plain_renderer* _plain,
    const char*                   _text,
    size_t                        _length,
    size_t                        _width,
    int32_t                       _align
)
{
    const size_t pad  = (_length >= _width) ? 0u : (_width - _length);
    size_t       left = 0u;

    if (_align == (int32_t)D_TEXT_ALIGN_RIGHT)
    {
        left = pad;
    }
    else if (_align == (int32_t)D_TEXT_ALIGN_CENTER)
    {
        left = pad / 2u;
    }

    return ( (d_internal_doc_plain_run(_plain,
                                       ' ',
                                       left))     &&
             (d_internal_doc_plain_put(_plain,
                                       _text,
                                       _length))  &&
             (d_internal_doc_plain_run(_plain,
                                       ' ',
                                       pad - left)) ) ? 1 : 0;
}

/**
 * @brief Appends one row of the table, each cell padded to its column and
 *        joined by " | "; a short row is padded with empty cells, and past
 *        the declared columns the alignment is left.
 *
 * @param[in,out] _plain    the plain renderer.
 * @param[in]     _cells    the row's cells.
 * @param[in]     _count    how many it has.
 * @param[in]     _widths   the columns' widths.
 * @param[in]     _columns  how many columns there are.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_plain_emit_row(
    struct dj_doc_plain_renderer* _plain,
    const struct dj_doc_text*     _cells,
    size_t                        _count,
    const size_t*                 _widths,
    size_t                        _columns
)
{
    size_t c = 0u;

    for (c = 0u; c < _columns; ++c)
    {
        if ( (c > 0u) &&
             (!d_internal_doc_plain_put(_plain,
                                        " | ",
                                        3u)) )
        {
            return 0;
        }

        if (!d_internal_doc_plain_pad(
                _plain,
                (c < _count) ? _cells[c].text : "",
                (c < _count) ? _cells[c].length : 0u,
                _widths[c],
                (c < _plain->columns) ? _plain->aligns[c]
                                      : (int32_t)D_TEXT_ALIGN_LEFT))
        {
            return 0;
        }
    }

    return d_internal_doc_plain_put(_plain,
                                    "\n",
                                    1u);
}

/**
 * @brief Lays out the table: the header row, a rule of dashes joined by
 *        "-+-", then the rows. The table is as wide as its declared columns
 *        or its widest row, and each column as wide as its header, its
 *        widest cell and its `width` hint.
 *
 * @param[in,out] _plain    the plain renderer.
 * @param[in]     _widths   room for the columns' widths.
 * @param[in]     _columns  how many columns there are.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_plain_lay_table(
    struct dj_doc_plain_renderer* _plain,
    size_t*                       _widths,
    size_t                        _columns
)
{
    size_t c = 0u;
    size_t r = 0u;

    // seed from the headers and the hints, then widen to the cells
    for (c = 0u; c < _columns; ++c)
    {
        _widths[c] = 0u;

        if (c < _plain->columns)
        {
            _widths[c] = _plain->headers[c].length;

            if (_plain->hints[c] > _widths[c])
            {
                _widths[c] = _plain->hints[c];
            }
        }
    }

    for (r = 0u; r < _plain->row_count; ++r)
    {
        for (c = 0u; c < _plain->rows[r].count; ++c)
        {
            if (_plain->rows[r].cells[c].length > _widths[c])
            {
                _widths[c] = _plain->rows[r].cells[c].length;
            }
        }
    }

    if (!d_internal_doc_plain_emit_row(_plain,
                                       _plain->headers,
                                       _plain->columns,
                                       _widths,
                                       _columns))
    {
        return 0;
    }

    for (c = 0u; c < _columns; ++c)
    {
        if ( ( (c > 0u) &&
               (!d_internal_doc_plain_put(_plain,
                                          "-+-",
                                          3u)) ) ||
             (!d_internal_doc_plain_run(_plain,
                                        '-',
                                        _widths[c])) )
        {
            return 0;
        }
    }

    if (!d_internal_doc_plain_put(_plain,
                                  "\n",
                                  1u))
    {
        return 0;
    }

    for (r = 0u; r < _plain->row_count; ++r)
    {
        if (!d_internal_doc_plain_emit_row(_plain,
                                           _plain->rows[r].cells,
                                           _plain->rows[r].count,
                                           _widths,
                                           _columns))
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief The end_table slot: lays the table out, unless it has no column,
 *        and drops it.
 *
 * @param[in,out] _context  the plain renderer.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_plain_end_table(
    void* _context
)
{
    struct dj_doc_plain_renderer* plain = (struct dj_doc_plain_renderer*)
                                              _context;
    size_t  columns = plain->columns;
    size_t  r       = 0u;
    size_t* widths  = NULL;
    int32_t ok      = 1;

    for (r = 0u; r < plain->row_count; ++r)
    {
        if (plain->rows[r].count > columns)
        {
            columns = plain->rows[r].count;
        }
    }

    if (columns > 0u)
    {
        widths = (size_t*)malloc(columns * sizeof(*widths));
        ok     = (widths != NULL)
                     ? d_internal_doc_plain_lay_table(plain,
                                                      widths,
                                                      columns)
                     : d_internal_doc_plain_fail(plain);
        free(widths);
    }

    d_internal_doc_plain_clear_table(plain);

    return ok;
}


//==============================================================================
// 5.  THE PLAIN RENDERER
//==============================================================================

/*
d_doc_plain_renderer_init
  The slots DPlainDocumentRenderer overrides; the rest keep the defaults.
*/
int32_t
d_doc_plain_renderer_init(
    struct dj_doc_plain_renderer* _plain,
    struct dj_doc_renderer*       _renderer
)
{
    if ( (_plain == NULL) ||
         (_renderer == NULL) )
    {
        return 0;
    }

    memset(_plain,
           0,
           sizeof(*_plain));
    memset(_renderer,
           0,
           sizeof(*_renderer));

    _renderer->size           = sizeof(*_renderer);
    _renderer->context        = _plain;
    _renderer->write_line     = d_internal_doc_plain_write_line;
    _renderer->heading        = d_internal_doc_plain_heading;
    _renderer->rule           = d_internal_doc_plain_rule;
    _renderer->vertical_space = d_internal_doc_plain_space;
    _renderer->page_break     = d_internal_doc_plain_page_break;
    _renderer->begin_list     = d_internal_doc_plain_begin_list;
    _renderer->list_item      = d_internal_doc_plain_list_item;
    _renderer->end_list       = d_internal_doc_plain_end_list;
    _renderer->begin_table    = d_internal_doc_plain_begin_table;
    _renderer->table_column   = d_internal_doc_plain_table_column;
    _renderer->begin_row      = d_internal_doc_plain_begin_row;
    _renderer->cell           = d_internal_doc_plain_cell;
    _renderer->end_row        = d_internal_doc_plain_end_row;
    _renderer->end_table      = d_internal_doc_plain_end_table;

    return 1;
}

/*
d_doc_plain_renderer_free
  The table in flight, the stacks, the arrays, then the document.
*/
void
d_doc_plain_renderer_free(
    struct dj_doc_plain_renderer* _plain
)
{
    if (_plain == NULL)
    {
        return;
    }

    d_internal_doc_plain_clear_table(_plain);
    free(_plain->ordered);
    free(_plain->counters);
    free(_plain->headers);
    free(_plain->aligns);
    free(_plain->hints);
    free(_plain->rows);
    d_string_free_contents(&_plain->out);
    memset(_plain,
           0,
           sizeof(*_plain));

    return;
}

/*
d_doc_plain_renderer_clear
  DPlainDocumentRenderer::clear, which also forgets a failure.
*/
void
d_doc_plain_renderer_clear(
    struct dj_doc_plain_renderer* _plain
)
{
    d_internal_doc_plain_clear_table(_plain);
    d_string_clear(&_plain->out);
    _plain->depth  = 0u;
    _plain->failed = 0;

    return;
}

/*
d_doc_plain_renderer_text
  DPlainDocumentRenderer::str.
*/
const char*
d_doc_plain_renderer_text(
    const struct dj_doc_plain_renderer* _plain,
    size_t*                             _length
)
{
    if (_length != NULL)
    {
        *_length = _plain->out.size;
    }

    return (_plain->out.text != NULL) ? _plain->out.text : "";
}

/*
d_doc_plain_renderer_failed
  Whether a call has failed since the last clear.
*/
int32_t
d_doc_plain_renderer_failed(
    const struct dj_doc_plain_renderer* _plain
)
{
    return _plain->failed;
}

/*
d_doc_plain_renderer_write_to
  DPlainDocumentRenderer::write_to.
*/
int32_t
d_doc_plain_renderer_write_to(
    const struct dj_doc_plain_renderer* _plain,
    struct dj_ostream*                  _os
)
{
    if ( (_plain == NULL) ||
         (_os == NULL) )
    {
        return 0;
    }

    if (_plain->out.size == 0u)
    {
        return 1;
    }

    return d_ostream_write(_os,
                           _plain->out.text,
                           _plain->out.size) ? 1 : 0;
}
