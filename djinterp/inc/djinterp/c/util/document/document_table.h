/*******************************************************************************
* djinterp [utility]                                            document_table.h
*
* A table for documents, in any dialect: columns and rows of text, streamed
* through a renderer that decides how it looks.
*   This is the C++ DDocumentTable (cpp/util/document/templates/
* document_table.hpp) in C. The table holds a caption, a hint bag of its own,
* its columns, each a header with an alignment, a width (0 to fit its
* content), a style name and a bag of further hints, and its rows of cells.
* It computes no widths and escapes nothing: rendering declares the columns,
* opens a row per record and puts a cell per value, and the renderer lays it
* out, as monospace columns, an HTML table, a Markdown pipe table or a ruled
* PDF grid.
*   A COLUMN'S HINTS reach the renderer folded into one bag per column: its
* further hints first, then its `align`, its `width` when not 0, and its
* `style` when it has one. Each cell carries its column's `style` alone; a
* cell past the declared columns carries none.
*   THE TABLE OWNS COPIES of everything it is given. A row shorter than the
* columns is padded by the renderer; a longer one widens the table.
*
* HOW TO USE
* ----------
*   Start a struct dj_doc_table with d_doc_table_init; add columns with
* d_doc_table_add_column and rows with d_doc_table_add_row; then stream it
* through any renderer with d_doc_table_render, or take plain text with
* d_doc_table_to_string. d_doc_table_free ends it.
*
* OPTIONS
* -------
*   The caption, the table's own hints, and each column's alignment, width,
* style name and further hints.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/document_table.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
2.  BUILDING
    --------
3.  READING
    -------
4.  RENDERING
    ---------
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_TABLE_H
#define DJINTERP_C_UTIL_DOCUMENT_TABLE_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"         // framework root
#include "../../dstring.h"          // dj_string
#include "./document_attributes.h"  // dj_doc_attributes
#include "./document_renderer.h"    // dj_doc_renderer
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// D_DOC_TABLE_CAPTION_LEVEL
//   constant: the heading level a caption is written at, unless set.
#define D_DOC_TABLE_CAPTION_LEVEL  3u

// dj_doc_column
//   struct: a column: its header, its alignment (enum dj_text_align), its
// width (0 to fit its content), its style name (NULL for none), and its
// further hints.
struct dj_doc_column
{
    char*                    header;
    int32_t                  align;
    int32_t                  reserved;  // pad; must be 0
    size_t                   width;
    char*                    style;
    struct dj_doc_attributes extra;
};

// dj_doc_table_row
//   struct: a row: its cells, NUL-terminated.
struct dj_doc_table_row
{
    char** cells;
    size_t count;
};

// dj_doc_table
//   struct: a table: its columns, its rows, its caption (NULL for none) and
// the caption's heading level, and its own hints. A zeroed table is an empty
// one with no caption, as d_doc_table_init gives, but for the caption level.
struct dj_doc_table
{
    struct dj_doc_column*    columns;
    size_t                   column_count;
    size_t                   column_capacity;
    struct dj_doc_table_row* rows;
    size_t                   row_count;
    size_t                   row_capacity;
    char*                    caption;
    size_t                   caption_level;
    struct dj_doc_attributes attrs;
};


//==============================================================================
// 2.  BUILDING
//==============================================================================

/**
 * @brief Sets up an empty table: no columns, rows or caption, and the
 *        caption's level D_DOC_TABLE_CAPTION_LEVEL; it cannot fail.
 *
 * @param[out] _table  the table.
 */
void
d_doc_table_init(
    struct dj_doc_table* _table
);

/**
 * @brief Releases everything a table holds, leaving it empty; it cannot
 *        fail.
 *
 * @param[in,out] _table  the table, or NULL.
 */
void
d_doc_table_free(
    struct dj_doc_table* _table
);

/**
 * @brief Sets the caption, written as a heading above the table; an empty or
 *        null caption writes nothing.
 *
 * @param[in,out] _table    the table.
 * @param[in]     _caption  the caption, copied, or NULL.
 * @param[in]     _level    its heading level.
 *
 * @return 1, or 0 when the table is null or memory could not be had.
 */
int32_t
d_doc_table_set_caption(
    struct dj_doc_table* _table,
    const char*          _caption,
    size_t               _level
);

/**
 * @brief Sets one of the table's own hints, given to begin_table.
 *
 * @param[in,out] _table  the table.
 * @param[in]     _key    the key.
 * @param[in]     _value  its value.
 *
 * @return 1, or 0 when an argument is null or memory could not be had.
 */
int32_t
d_doc_table_set_attr(
    struct dj_doc_table* _table,
    const char*          _key,
    const char*          _value
);

/**
 * @brief Adds a column after the others.
 *
 * @param[in,out] _table   the table.
 * @param[in]     _header  its header, copied.
 * @param[in]     _align   its alignment, an enum dj_text_align.
 * @param[in]     _width   its width, or 0 to fit its content.
 * @param[in]     _style   its style name, copied, or NULL for none.
 *
 * @return 1, or 0 when the table or header is null or memory could not be
 *         had, in which case the table is as it was.
 */
int32_t
d_doc_table_add_column(
    struct dj_doc_table* _table,
    const char*          _header,
    int32_t              _align,
    size_t               _width,
    const char*          _style
);

/**
 * @brief Adds a row after the others.
 *
 * @param[in,out] _table  the table.
 * @param[in]     _cells  its cells, NUL-terminated, copied; none may be NULL.
 * @param[in]     _count  how many there are.
 *
 * @return 1, or 0 on a null argument or when memory could not be had, in
 *         which case the table is as it was.
 */
int32_t
d_doc_table_add_row(
    struct dj_doc_table* _table,
    const char* const*   _cells,
    size_t               _count
);


//==============================================================================
// 3.  READING
//==============================================================================

/**
 * @brief Gives the table's own hints, to read or set; it cannot fail.
 *
 * @param[in] _table  the table.
 *
 * @return the bag, owned by the table.
 */
struct dj_doc_attributes*
d_doc_table_attributes(
    struct dj_doc_table* _table
);

/**
 * @brief Gives a column's further hints, to set; it cannot fail.
 *
 * @param[in] _table   the table.
 * @param[in] _column  the column's index.
 *
 * @return the bag, owned by the table, or NULL for no such column.
 */
struct dj_doc_attributes*
d_doc_table_column_extra(
    struct dj_doc_table* _table,
    size_t               _column
);

/**
 * @brief Gives how many columns the table declares; it cannot fail.
 *
 * @param[in] _table  the table.
 *
 * @return the count.
 */
size_t
d_doc_table_column_count(
    const struct dj_doc_table* _table
);

/**
 * @brief Gives how many rows the table holds; it cannot fail.
 *
 * @param[in] _table  the table.
 *
 * @return the count.
 */
size_t
d_doc_table_row_count(
    const struct dj_doc_table* _table
);

/**
 * @brief Tells whether the table has neither columns nor rows; it cannot
 *        fail.
 *
 * @param[in] _table  the table.
 *
 * @return 1 or 0.
 */
int32_t
d_doc_table_is_empty(
    const struct dj_doc_table* _table
);


//==============================================================================
// 4.  RENDERING
//==============================================================================

/**
 * @brief Streams the table through a renderer: the caption as a heading,
 *        begin_table with the table's hints, a table_column per column with
 *        its folded hints, then per row begin_row, a cell per value and
 *        end_row, then end_table. It stops at the first call that fails.
 *
 * @param[in] _table     the table.
 * @param[in] _renderer  the renderer.
 *
 * @return 1, or 0 when memory for the hints could not be had or a call
 *         failed.
 */
int32_t
d_doc_table_render(
    const struct dj_doc_table*    _table,
    const struct dj_doc_renderer* _renderer
);

/**
 * @brief d_doc_table_render as a dj_doc_render_fn, for a caller that renders
 *        any template, such as d_doc_render_to_string.
 *
 * @param[in] _table     the table, a struct dj_doc_table.
 * @param[in] _renderer  the renderer.
 *
 * @return as d_doc_table_render.
 */
int32_t
d_doc_table_render_template(
    const void*                   _table,
    const struct dj_doc_renderer* _renderer
);

/**
 * @brief Renders the table through the plain renderer and appends the text
 *        to a string.
 *
 * @param[in]     _table  the table.
 * @param[in,out] _out    the string.
 *
 * @return 1, or 0 when memory could not be had.
 */
int32_t
d_doc_table_to_string(
    const struct dj_doc_table* _table,
    struct dj_string*          _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_TABLE_H
