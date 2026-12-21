/*******************************************************************************
* djinterp [utility]                                         document_renderer.h
*
* Where a document's content meets a dialect: the renderer protocol, and the
* plain-text renderer.
*   A document template names blocks and hints and knows nothing of text,
* HTML or PDF; a renderer turns its calls into one dialect's bytes. This is
* the C++ DDocumentRenderer and DPlainDocumentRenderer
* (cpp/util/document/templates/document_renderer.hpp) in C, and a suite holds
* the two plain renderers to one text for the same calls.
*   A RENDERER IS A TABLE OF SLOTS over a context, as a PDF backend is. The
* calls stream: begin_document; headings, paragraphs, key-value lines, rules,
* space and page breaks; lists, which nest; and tables, declared column by
* column, then row by row, cell by cell. No document is built in between.
* Every call carries a hint bag the renderer reads or ignores.
*   ONE SLOT IS REQUIRED. write_line puts a line of text; every other slot may
* be NULL, and then its call does what the C++'s default does: a heading, a
* paragraph or a list item is written as a line, a key and value as one line
* "key: value", and the rest do nothing. A renderer fills only the slots it
* does better. `size` is the table's own size, so a table from an older
* header, without the later slots, reads them as NULL.
*   CALLS SAY WHETHER THEY WORKED: 1, or 0 when the renderer could not, for
* memory or its stream. A renderer that fails may have written part of a call.
*   THE PLAIN RENDERER keeps the document in a string: a heading of level 1
* is underlined with '=' and of level 2 with '-', a list indents two spaces a
* level and numbers an ordered one, a rule is dashes (64 without a `width`), a
* page break is a form feed, and a table is laid out in monospace columns,
* each as wide as its widest header, cell or `width` hint, padded to its
* `align`. It counts bytes as columns, as the C++'s does: exact for ASCII.
*
* HOW TO USE
* ----------
*   A renderer is a struct dj_doc_renderer whose write_line slot is set; drive
* it with the d_doc_render_ calls, which stream a document from begin_document
* to end_document. For plain text, keep a struct dj_doc_plain_renderer, make its
* table with d_doc_plain_renderer_init, and take the text with
* d_doc_plain_renderer_text or write it with d_doc_plain_renderer_write_to;
* d_doc_plain_renderer_free ends it.
*
* OPTIONS
* -------
*   Each call's hint bag: the plain renderer reads `width` on a rule and a
* column, and `align` on a column.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/document_renderer.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PROTOCOL
    ------------
    1.  dj_doc_renderer
    2.  d_doc_renderer_is_valid
    3.  dj_doc_render_fn
2.  CALLS
    -----
3.  THE PLAIN RENDERER
    ------------------
    1.  dj_doc_plain_renderer
    2.  Its functions
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_RENDERER_H
#define DJINTERP_C_UTIL_DOCUMENT_RENDERER_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"         // framework root
#include "../../dstring.h"          // dj_string
#include "./document_attributes.h"  // dj_doc_attributes
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN

struct dj_ostream;


//==============================================================================
// 1.  THE PROTOCOL
//==============================================================================

// 1.1    dj_doc_renderer
//------------------------------------------------------------------------------
// dj_doc_renderer
//   struct: a renderer: its table's size, its context, the one slot it must
// fill, and the slots it may. Each slot takes the context first and returns 1,
// or 0 when it could not do what it was asked; text comes with its length.
struct dj_doc_renderer
{
    size_t  size;
    void*   context;
    int32_t (*write_line)(void*                           _context,
                          const char*                     _text,
                          size_t                          _length,
                          const struct dj_doc_attributes* _attrs);
    int32_t (*begin_document)(void*                           _context,
                              const struct dj_doc_attributes* _attrs);
    int32_t (*end_document)(void* _context);
    int32_t (*heading)(void*                           _context,
                       size_t                          _level,
                       const char*                     _text,
                       size_t                          _length,
                       const struct dj_doc_attributes* _attrs);
    int32_t (*paragraph)(void*                           _context,
                         const char*                     _text,
                         size_t                          _length,
                         const struct dj_doc_attributes* _attrs);
    int32_t (*key_value)(void*                           _context,
                         const char*                     _key,
                         size_t                          _key_length,
                         const char*                     _value,
                         size_t                          _value_length,
                         const struct dj_doc_attributes* _attrs);
    int32_t (*rule)(void*                           _context,
                    const struct dj_doc_attributes* _attrs);
    int32_t (*vertical_space)(void*                           _context,
                              double                          _amount,
                              const struct dj_doc_attributes* _attrs);
    int32_t (*page_break)(void* _context);
    int32_t (*begin_list)(void*                           _context,
                          int32_t                         _ordered,
                          const struct dj_doc_attributes* _attrs);
    int32_t (*list_item)(void*                           _context,
                         const char*                     _text,
                         size_t                          _length,
                         const struct dj_doc_attributes* _attrs);
    int32_t (*end_list)(void* _context);
    int32_t (*begin_table)(void*                           _context,
                           const struct dj_doc_attributes* _attrs);
    int32_t (*table_column)(void*                           _context,
                            const char*                     _header,
                            size_t                          _length,
                            const struct dj_doc_attributes* _attrs);
    int32_t (*begin_row)(void*                           _context,
                         const struct dj_doc_attributes* _attrs);
    int32_t (*cell)(void*                           _context,
                    const char*                     _text,
                    size_t                          _length,
                    const struct dj_doc_attributes* _attrs);
    int32_t (*end_row)(void* _context);
    int32_t (*end_table)(void* _context);
};

// 1.2    d_doc_renderer_is_valid
//------------------------------------------------------------------------------
/**
 * @brief Tells whether a table can be called: it is not null, its size
 *        reaches its write_line slot, and that slot is filled; it cannot
 *        fail.
 *
 * @param[in] _renderer  the table, or NULL.
 *
 * @return 1 or 0.
 */
int32_t
d_doc_renderer_is_valid(
    const struct dj_doc_renderer* _renderer
);

// 1.3    dj_doc_render_fn
//------------------------------------------------------------------------------
// dj_doc_render_fn
//   type: what streams a template through a renderer, as the C++'s
// `render(DDocumentRenderer&) const` does: the template, then the renderer;
// 1, or 0 when a call failed. d_doc_table_render_template and
// d_doc_title_page_render_template are two; a caller's template is another.
typedef int32_t (*dj_doc_render_fn)(const void*                   _template,
                                    const struct dj_doc_renderer* _renderer);


//==============================================================================
// 2.  CALLS
//==============================================================================
//   each call runs the renderer's slot, or the slot's default when it is
// NULL. Each returns 0 for a table d_doc_renderer_is_valid refuses, or for
// text that is NULL with a length, and otherwise what the slot returns.

/**
 * @brief Opens the document; by default, nothing.
 *
 * @param[in] _renderer  the renderer.
 * @param[in] _attrs     the document's hints, or NULL.
 *
 * @return 1, or 0 when the renderer could not.
 */
int32_t
d_doc_render_begin_document(
    const struct dj_doc_renderer*   _renderer,
    const struct dj_doc_attributes* _attrs
);

/**
 * @brief Closes the document; by default, nothing.
 *
 * @param[in] _renderer  the renderer.
 *
 * @return 1, or 0 when the renderer could not.
 */
int32_t
d_doc_render_end_document(
    const struct dj_doc_renderer* _renderer
);

/**
 * @brief A section's title; by default, written as a line.
 *
 * @param[in] _renderer  the renderer.
 * @param[in] _level     its depth: 1 for the outermost.
 * @param[in] _text      the title.
 * @param[in] _length    its length in bytes.
 * @param[in] _attrs     its hints, or NULL.
 *
 * @return 1, or 0 when the renderer could not.
 */
int32_t
d_doc_render_heading(
    const struct dj_doc_renderer*   _renderer,
    size_t                          _level,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
);

/**
 * @brief A block of running text; by default, written as a line.
 *
 * @param[in] _renderer  the renderer.
 * @param[in] _text      the text.
 * @param[in] _length    its length in bytes.
 * @param[in] _attrs     its hints, or NULL.
 *
 * @return 1, or 0 when the renderer could not.
 */
int32_t
d_doc_render_paragraph(
    const struct dj_doc_renderer*   _renderer,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
);

/**
 * @brief A labelled value; by default, the line "key: value".
 *
 * @param[in] _renderer      the renderer.
 * @param[in] _key           the label.
 * @param[in] _key_length    its length in bytes.
 * @param[in] _value         the value.
 * @param[in] _value_length  its length in bytes.
 * @param[in] _attrs         its hints, or NULL.
 *
 * @return 1, or 0 when the renderer could not, or the default line could not
 *         be put together.
 */
int32_t
d_doc_render_key_value(
    const struct dj_doc_renderer*   _renderer,
    const char*                     _key,
    size_t                          _key_length,
    const char*                     _value,
    size_t                          _value_length,
    const struct dj_doc_attributes* _attrs
);

/**
 * @brief A horizontal separator; by default, nothing.
 *
 * @param[in] _renderer  the renderer.
 * @param[in] _attrs     its hints, or NULL.
 *
 * @return 1, or 0 when the renderer could not.
 */
int32_t
d_doc_render_rule(
    const struct dj_doc_renderer*   _renderer,
    const struct dj_doc_attributes* _attrs
);

/**
 * @brief Blank vertical space; by default, nothing.
 *
 * @param[in] _renderer  the renderer.
 * @param[in] _amount    how much, in points or the dialect's own unit.
 * @param[in] _attrs     its hints, or NULL.
 *
 * @return 1, or 0 when the renderer could not.
 */
int32_t
d_doc_render_vertical_space(
    const struct dj_doc_renderer*   _renderer,
    double                          _amount,
    const struct dj_doc_attributes* _attrs
);

/**
 * @brief Starts what follows on a new page; by default, nothing.
 *
 * @param[in] _renderer  the renderer.
 *
 * @return 1, or 0 when the renderer could not.
 */
int32_t
d_doc_render_page_break(
    const struct dj_doc_renderer* _renderer
);

/**
 * @brief Opens a list, inside an item of another to nest it; by default,
 *        nothing.
 *
 * @param[in] _renderer  the renderer.
 * @param[in] _ordered   non-zero to number its items.
 * @param[in] _attrs     its hints, or NULL.
 *
 * @return 1, or 0 when the renderer could not.
 */
int32_t
d_doc_render_begin_list(
    const struct dj_doc_renderer*   _renderer,
    int32_t                         _ordered,
    const struct dj_doc_attributes* _attrs
);

/**
 * @brief A list's item; by default, written as a line.
 *
 * @param[in] _renderer  the renderer.
 * @param[in] _text      the item.
 * @param[in] _length    its length in bytes.
 * @param[in] _attrs     its hints, or NULL.
 *
 * @return 1, or 0 when the renderer could not.
 */
int32_t
d_doc_render_list_item(
    const struct dj_doc_renderer*   _renderer,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
);

/**
 * @brief Closes the innermost list; by default, nothing.
 *
 * @param[in] _renderer  the renderer.
 *
 * @return 1, or 0 when the renderer could not.
 */
int32_t
d_doc_render_end_list(
    const struct dj_doc_renderer* _renderer
);

/**
 * @brief Opens a table; by default, nothing, and the table is dropped.
 *
 * @param[in] _renderer  the renderer.
 * @param[in] _attrs     its hints, or NULL.
 *
 * @return 1, or 0 when the renderer could not.
 */
int32_t
d_doc_render_begin_table(
    const struct dj_doc_renderer*   _renderer,
    const struct dj_doc_attributes* _attrs
);

/**
 * @brief Declares a table's next column, before its rows; by default,
 *        nothing.
 *
 * @param[in] _renderer  the renderer.
 * @param[in] _header    the column's header.
 * @param[in] _length    its length in bytes.
 * @param[in] _attrs     the column's hints, such as `align` and `width`, or
 *                       NULL.
 *
 * @return 1, or 0 when the renderer could not.
 */
int32_t
d_doc_render_table_column(
    const struct dj_doc_renderer*   _renderer,
    const char*                     _header,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
);

/**
 * @brief Opens a table's row; by default, nothing.
 *
 * @param[in] _renderer  the renderer.
 * @param[in] _attrs     its hints, or NULL.
 *
 * @return 1, or 0 when the renderer could not.
 */
int32_t
d_doc_render_begin_row(
    const struct dj_doc_renderer*   _renderer,
    const struct dj_doc_attributes* _attrs
);

/**
 * @brief A row's next cell; by default, nothing.
 *
 * @param[in] _renderer  the renderer.
 * @param[in] _text      the cell's text.
 * @param[in] _length    its length in bytes.
 * @param[in] _attrs     its hints, or NULL.
 *
 * @return 1, or 0 when the renderer could not.
 */
int32_t
d_doc_render_cell(
    const struct dj_doc_renderer*   _renderer,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
);

/**
 * @brief Closes a table's row; by default, nothing.
 *
 * @param[in] _renderer  the renderer.
 *
 * @return 1, or 0 when the renderer could not.
 */
int32_t
d_doc_render_end_row(
    const struct dj_doc_renderer* _renderer
);

/**
 * @brief Closes a table; by default, nothing.
 *
 * @param[in] _renderer  the renderer.
 *
 * @return 1, or 0 when the renderer could not.
 */
int32_t
d_doc_render_end_table(
    const struct dj_doc_renderer* _renderer
);

/**
 * @brief Writes a line through the renderer's one required slot.
 *
 * @param[in] _renderer  the renderer.
 * @param[in] _text      the line.
 * @param[in] _length    its length in bytes.
 * @param[in] _attrs     its hints, or NULL.
 *
 * @return 1, or 0 when the renderer could not.
 */
int32_t
d_doc_render_write_line(
    const struct dj_doc_renderer*   _renderer,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
);


//==============================================================================
// 3.  THE PLAIN RENDERER
//==============================================================================

// 3.1    dj_doc_plain_renderer
//------------------------------------------------------------------------------
// dj_doc_text
//   struct: a string a renderer holds: its bytes, owned, NUL-terminated, and
// its length.
struct dj_doc_text
{
    char*  text;
    size_t length;
};

// dj_doc_plain_row
//   struct: a table row the plain renderer holds until the table closes.
struct dj_doc_plain_row
{
    struct dj_doc_text* cells;
    size_t              count;
    size_t              capacity;
};

// dj_doc_plain_renderer
//   struct: the plain renderer's state: the document so far; the open lists,
// whether each is ordered and how many items it has numbered; the table in
// flight, its columns' headers, alignments and width hints, its rows and the
// row being filled; and whether any call has failed. Its members are its own.
struct dj_doc_plain_renderer
{
    struct dj_string          out;
    int32_t*                  ordered;
    size_t*                   counters;
    size_t                    depth;
    size_t                    depth_capacity;
    struct dj_doc_text*       headers;
    int32_t*                  aligns;
    size_t*                   hints;
    size_t                    columns;
    size_t                    columns_capacity;
    struct dj_doc_plain_row*  rows;
    size_t                    row_count;
    size_t                    rows_capacity;
    struct dj_doc_plain_row   row;
    int32_t                   failed;
};

// 3.2    Its functions
//------------------------------------------------------------------------------

/**
 * @brief Sets up a plain renderer, empty, and fills a table over it.
 *
 * @param[out] _plain     the plain renderer; it is not moved after this.
 * @param[out] _renderer  the table to call it through.
 *
 * @return 1, or 0 when either pointer is null.
 */
int32_t
d_doc_plain_renderer_init(
    struct dj_doc_plain_renderer* _plain,
    struct dj_doc_renderer*       _renderer
);

/**
 * @brief Releases what a plain renderer holds; it cannot fail.
 *
 * @param[in,out] _plain  the plain renderer, or NULL.
 */
void
d_doc_plain_renderer_free(
    struct dj_doc_plain_renderer* _plain
);

/**
 * @brief Drops the document so far, the open lists and the table in flight,
 *        and the record of a failure; it cannot fail.
 *
 * @param[in,out] _plain  the plain renderer.
 */
void
d_doc_plain_renderer_clear(
    struct dj_doc_plain_renderer* _plain
);

/**
 * @brief Gives the document so far; it cannot fail.
 *
 * @param[in]  _plain   the plain renderer.
 * @param[out] _length  its length in bytes, or NULL.
 *
 * @return its bytes, owned by the renderer, NUL-terminated; "" when empty.
 */
const char*
d_doc_plain_renderer_text(
    const struct dj_doc_plain_renderer* _plain,
    size_t*                             _length
);

/**
 * @brief Tells whether any call since the last clear failed, so the document
 *        lacks part of what it was given; it cannot fail.
 *
 * @param[in] _plain  the plain renderer.
 *
 * @return 1 or 0.
 */
int32_t
d_doc_plain_renderer_failed(
    const struct dj_doc_plain_renderer* _plain
);

/**
 * @brief Writes the document so far to a stream.
 *
 * @param[in]     _plain  the plain renderer.
 * @param[in,out] _os     the stream, which keeps why it took less than all.
 *
 * @return 1 when the stream took every byte, or 0.
 */
int32_t
d_doc_plain_renderer_write_to(
    const struct dj_doc_plain_renderer* _plain,
    struct dj_ostream*                  _os
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_RENDERER_H
