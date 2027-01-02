/*******************************************************************************
* djinterp [utility]                                            document_table.c
*
* The document table: its columns and rows, held as copies, and rendering,
* which follows DDocumentTable::render call for call.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/document_table.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/document/document_table.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // memcpy, memset, strlen
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL
//==============================================================================

/**
 * @brief Copies a NUL-terminated string into new memory.
 *
 * @param[in] _text  the string.
 *
 * @return the copy, or NULL when memory could not be had.
 */
static char*
d_internal_doc_table_copy(
    const char* _text
)
{
    const size_t length = strlen(_text);
    char*        copy   = (char*)malloc(length + 1u);

    if (copy != NULL)
    {
        memcpy(copy,
               _text,
               length + 1u);
    }

    return copy;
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
d_internal_doc_table_room(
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
 * @brief Releases a row's cells; it cannot fail.
 *
 * @param[in,out] _row  the row.
 */
static void
d_internal_doc_table_row_free(
    struct dj_doc_table_row* _row
)
{
    size_t c = 0u;

    for (c = 0u; c < _row->count; ++c)
    {
        free(_row->cells[c]);
    }

    free(_row->cells);
    _row->cells = NULL;
    _row->count = 0u;

    return;
}

/**
 * @brief Folds a column's hints into the bag given to table_column: its
 *        further hints, then `align`, `width` when not 0, and `style` when
 *        it has one.
 *
 * @param[in]  _column  the column.
 * @param[out] _bag     the bag, empty.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_table_column_bag(
    const struct dj_doc_column* _column,
    struct dj_doc_attributes*   _bag
)
{
    char width[32];  // filled before it is read: by snprintf

    if ( (!d_doc_attributes_merge(_bag,
                                  &_column->extra)) ||
         (!d_doc_attributes_set(_bag,
                                D_DOC_ATTR_ALIGN,
                                d_doc_align_to_string(_column->align))) )
    {
        return 0;
    }

    if (_column->width > 0u)
    {
        (void)snprintf(width,
                       sizeof(width),
                       "%lu",
                       (unsigned long)_column->width);

        if (!d_doc_attributes_set(_bag,
                                  D_DOC_ATTR_WIDTH,
                                  width))
        {
            return 0;
        }
    }

    if ( (_column->style != NULL)     &&
         (_column->style[0] != '\0')  &&
         (!d_doc_attributes_set(_bag,
                                D_DOC_ATTR_STYLE,
                                _column->style)) )
    {
        return 0;
    }

    return 1;
}

/**
 * @brief Streams the rows, each cell with its column's style bag.
 *
 * @param[in] _table     the table.
 * @param[in] _renderer  the renderer.
 * @param[in] _cells     the cells' bags, one per declared column.
 *
 * @return 1, or 0 when a call failed.
 */
static int32_t
d_internal_doc_table_rows(
    const struct dj_doc_table*      _table,
    const struct dj_doc_renderer*   _renderer,
    const struct dj_doc_attributes* _cells
)
{
    const struct dj_doc_table_row* row = NULL;
    size_t                         r   = 0u;
    size_t                         k   = 0u;

    for (r = 0u; r < _table->row_count; ++r)
    {
        row = &_table->rows[r];

        if (!d_doc_render_begin_row(_renderer,
                                    NULL))
        {
            return 0;
        }

        for (k = 0u; k < row->count; ++k)
        {
            // a cell past the declared columns carries no style
            if (!d_doc_render_cell(_renderer,
                                   row->cells[k],
                                   strlen(row->cells[k]),
                                   (k < _table->column_count) ? &_cells[k]
                                                              : NULL))
            {
                return 0;
            }
        }

        if (!d_doc_render_end_row(_renderer))
        {
            return 0;
        }
    }

    return 1;
}


//==============================================================================
// 2.  BUILDING
//==============================================================================

/*
d_doc_table_init
  DDocumentTable().
*/
void
d_doc_table_init(
    struct dj_doc_table* _table
)
{
    if (_table == NULL)
    {
        return;
    }

    memset(_table,
           0,
           sizeof(*_table));
    _table->caption_level = D_DOC_TABLE_CAPTION_LEVEL;

    return;
}

/*
d_doc_table_free
  The columns, the rows, the caption and the hints.
*/
void
d_doc_table_free(
    struct dj_doc_table* _table
)
{
    size_t i = 0u;

    if (_table == NULL)
    {
        return;
    }

    for (i = 0u; i < _table->column_count; ++i)
    {
        free(_table->columns[i].header);
        free(_table->columns[i].style);
        d_doc_attributes_free(&_table->columns[i].extra);
    }

    for (i = 0u; i < _table->row_count; ++i)
    {
        d_internal_doc_table_row_free(&_table->rows[i]);
    }

    free(_table->columns);
    free(_table->rows);
    free(_table->caption);
    d_doc_attributes_free(&_table->attrs);
    d_doc_table_init(_table);

    return;
}

/*
d_doc_table_set_caption
  DDocumentTable::set_caption.
*/
int32_t
d_doc_table_set_caption(
    struct dj_doc_table* _table,
    const char*          _caption,
    size_t               _level
)
{
    char* caption = NULL;

    if (_table == NULL)
    {
        return 0;
    }

    if (_caption != NULL)
    {
        caption = d_internal_doc_table_copy(_caption);

        if (caption == NULL)
        {
            return 0;
        }
    }

    free(_table->caption);
    _table->caption       = caption;
    _table->caption_level = _level;

    return 1;
}

/*
d_doc_table_set_attr
  DDocumentTable::set_attr.
*/
int32_t
d_doc_table_set_attr(
    struct dj_doc_table* _table,
    const char*          _key,
    const char*          _value
)
{
    if (_table == NULL)
    {
        return 0;
    }

    return d_doc_attributes_set(&_table->attrs,
                                _key,
                                _value);
}

/*
d_doc_table_add_column
  DDocumentTable::add_column: the copies are made before the list changes.
*/
int32_t
d_doc_table_add_column(
    struct dj_doc_table* _table,
    const char*          _header,
    int32_t              _align,
    size_t               _width,
    const char*          _style
)
{
    struct dj_doc_column column;  // filled before it is read

    if ( (_table == NULL) ||
         (_header == NULL) )
    {
        return 0;
    }

    memset(&column,
           0,
           sizeof(column));
    column.align  = _align;
    column.width  = _width;
    column.header = d_internal_doc_table_copy(_header);
    column.style  = (_style != NULL) ? d_internal_doc_table_copy(_style)
                                     : NULL;

    if ( (column.header == NULL)     ||
         ( (_style != NULL) &&
           (column.style == NULL) )  ||
         (!d_internal_doc_table_room(&_table->columns,
                                     &_table->column_capacity,
                                     _table->column_count,
                                     sizeof(*_table->columns))) )
    {
        free(column.header);
        free(column.style);

        return 0;
    }

    _table->columns[_table->column_count] = column;
    ++_table->column_count;

    return 1;
}

/*
d_doc_table_add_row
  DDocumentTable::add_row: every cell is copied before the list changes.
*/
int32_t
d_doc_table_add_row(
    struct dj_doc_table* _table,
    const char* const*   _cells,
    size_t               _count
)
{
    struct dj_doc_table_row row;  // filled before it is read
    size_t                  c = 0u;

    if ( (_table == NULL) ||
         ( (_cells == NULL) &&
           (_count > 0u) ) )
    {
        return 0;
    }

    for (c = 0u; c < _count; ++c)
    {
        if (_cells[c] == NULL)
        {
            return 0;
        }
    }

    row.count = 0u;
    row.cells = (_count > 0u) ? (char**)malloc(_count * sizeof(*row.cells))
                              : NULL;

    if ( (_count > 0u) &&
         (row.cells == NULL) )
    {
        return 0;
    }

    for (c = 0u; c < _count; ++c)
    {
        row.cells[c] = d_internal_doc_table_copy(_cells[c]);

        if (row.cells[c] == NULL)
        {
            d_internal_doc_table_row_free(&row);

            return 0;
        }

        ++row.count;
    }

    if (!d_internal_doc_table_room(&_table->rows,
                                   &_table->row_capacity,
                                   _table->row_count,
                                   sizeof(*_table->rows)))
    {
        d_internal_doc_table_row_free(&row);

        return 0;
    }

    _table->rows[_table->row_count] = row;
    ++_table->row_count;

    return 1;
}


//==============================================================================
// 3.  READING
//==============================================================================

/*
d_doc_table_attributes
  DDocumentTable::attributes.
*/
struct dj_doc_attributes*
d_doc_table_attributes(
    struct dj_doc_table* _table
)
{
    return &_table->attrs;
}

/*
d_doc_table_column_extra
  A column's extra bag.
*/
struct dj_doc_attributes*
d_doc_table_column_extra(
    struct dj_doc_table* _table,
    size_t               _column
)
{
    if ( (_table == NULL) ||
         (_column >= _table->column_count) )
    {
        return NULL;
    }

    return &_table->columns[_column].extra;
}

/*
d_doc_table_column_count
  DDocumentTable::column_count.
*/
size_t
d_doc_table_column_count(
    const struct dj_doc_table* _table
)
{
    return _table->column_count;
}

/*
d_doc_table_row_count
  DDocumentTable::row_count.
*/
size_t
d_doc_table_row_count(
    const struct dj_doc_table* _table
)
{
    return _table->row_count;
}

/*
d_doc_table_is_empty
  DDocumentTable::empty.
*/
int32_t
d_doc_table_is_empty(
    const struct dj_doc_table* _table
)
{
    return ( (_table->column_count == 0u) &&
             (_table->row_count == 0u) ) ? 1 : 0;
}


//==============================================================================
// 4.  RENDERING
//==============================================================================

/*
d_doc_table_render
  DDocumentTable::render: the column and cell bags are built once, before
anything is called, and released after.
*/
int32_t
d_doc_table_render(
    const struct dj_doc_table*    _table,
    const struct dj_doc_renderer* _renderer
)
{
    struct dj_doc_attributes* bags  = NULL;
    const size_t              count = (_table != NULL) ? _table->column_count
                                                       : 0u;
    size_t                    c     = 0u;
    int32_t                   ok    = 1;

    if ( (_table == NULL) ||
         (!d_doc_renderer_is_valid(_renderer)) )
    {
        return 0;
    }

    // a column's bag at [c], its cells' at [count + c]
    if (count > 0u)
    {
        bags = (struct dj_doc_attributes*)calloc(2u * count,
                                                 sizeof(*bags));

        if (bags == NULL)
        {
            return 0;
        }
    }

    for (c = 0u; c < count; ++c)
    {
        ok = d_internal_doc_table_column_bag(&_table->columns[c],
                                             &bags[c]);

        if ( (ok)                                &&
             (_table->columns[c].style != NULL)  &&
             (_table->columns[c].style[0] != '\0') )
        {
            ok = d_doc_attributes_set(&bags[count + c],
                                      D_DOC_ATTR_STYLE,
                                      _table->columns[c].style);
        }

        if (!ok)
        {
            break;
        }
    }

    // the caption rides above the table, as a heading
    if ( (ok)                       &&
         (_table->caption != NULL)  &&
         (_table->caption[0] != '\0') )
    {
        ok = d_doc_render_heading(_renderer,
                                  _table->caption_level,
                                  _table->caption,
                                  strlen(_table->caption),
                                  NULL);
    }

    ok = ok                                                               &&
         d_doc_render_begin_table(_renderer,
                                  &_table->attrs);

    for (c = 0u; c < count; ++c)
    {
        if (!ok)
        {
            break;
        }

        ok = d_doc_render_table_column(_renderer,
                                       _table->columns[c].header,
                                       strlen(_table->columns[c].header),
                                       &bags[c]);
    }

    ok = ok                                                               &&
         d_internal_doc_table_rows(_table,
                                   _renderer,
                                   (bags != NULL) ? &bags[count] : NULL)  &&
         d_doc_render_end_table(_renderer);

    for (c = 0u; c < (2u * count); ++c)
    {
        d_doc_attributes_free(&bags[c]);
    }

    free(bags);

    return ok ? 1 : 0;
}

/*
d_doc_table_render_template
  d_doc_table_render through the template's pointer.
*/
int32_t
d_doc_table_render_template(
    const void*                   _table,
    const struct dj_doc_renderer* _renderer
)
{
    return d_doc_table_render((const struct dj_doc_table*)_table,
                             _renderer);
}

/*
d_doc_table_to_string
  DDocumentTable::to_string, appended.
*/
int32_t
d_doc_table_to_string(
    const struct dj_doc_table* _table,
    struct dj_string*          _out
)
{
    struct dj_doc_plain_renderer plain;     // filled before it is read
    struct dj_doc_renderer       renderer;  // filled before it is read
    const char*                  text   = NULL;
    size_t                       length = 0u;
    int32_t                      ok     = 0;

    if ( (_table == NULL)  ||
         (_out == NULL)    ||
         (!d_doc_plain_renderer_init(&plain,
                                     &renderer)) )
    {
        return 0;
    }

    ok   = d_doc_table_render(_table,
                              &renderer);
    text = d_doc_plain_renderer_text(&plain,
                                     &length);
    ok   = ok &&
           ( (length == 0u) ||
             (d_string_append_buffer(_out,
                                     text,
                                     length)) );
    d_doc_plain_renderer_free(&plain);

    return ok ? 1 : 0;
}
