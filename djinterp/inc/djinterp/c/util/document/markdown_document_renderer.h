/*******************************************************************************
* djinterp [utility]                                markdown_document_renderer.h
*
* The renderer that writes GitHub-flavoured Markdown.
*   This is the C++ DMarkdownDocumentRenderer
* (cpp/util/document/templates/markdown_document_renderer.hpp) in C, and a
* suite holds the two to one text for the same calls. A heading is an ATX
* run of '#' (levels below 1 written as 1, above 6 as 6); a paragraph and a
* key-value line ("**key:** value") end with a blank line; a list is "- " or
* "N. ", indented by the width of the markers above it, with a blank line after
* the outermost and an empty comment before a second list of its kind; a rule
* is "---"; space is a blank line; a page break is the inline HTML every
* Markdown-to-PDF converter honours; and a table is a pipe table whose
* delimiter row carries each column's alignment, justify as left. A bare line
* from write_line is a paragraph.
*   THE HINTS IT CAN SPELL it honours: `align` in a table's delimiter row, and
* `bold` and `italic` as emphasis runs around a heading, a paragraph, an
* item, a value or a cell (never around nothing). The rest it drops.
*   A TEXT READS AS ITSELF: a backslash goes before what would be read as
* something else where the text is written. Anywhere, that is a backslash,
* backtick, asterisk, underscore, either bracket, '<' and '~', an ampersand
* that begins a character reference, and in a table cell '|'; at the start of a
* paragraph's, an item's or a value's line, what would make it a heading, an
* item, a quote or a rule, or the line above it a heading or a table's header;
* at the end of a heading, the run of '#' that would close it. A newline is
* "<br>" in a cell and a heading, which have one line. A web address with a
* byte to escape goes in angle brackets, as GitHub takes a bare one whole, its
* backslashes too.
*   A TABLE STREAMS: its header and delimiter row are written when its first
* row opens, or when it closes if it has none, so it holds its columns until
* then and its rows not at all.
*
* HOW TO USE
* ----------
*   Keep a struct dj_doc_markdown_renderer and make its renderer table with
* d_doc_markdown_renderer_init; drive the table with the d_doc_render_ calls, or
* hand it to a template; take the text with d_doc_markdown_renderer_text or
* write it with d_doc_markdown_renderer_write_to. d_doc_markdown_renderer_free
* ends it.
*
* OPTIONS
* -------
*   Each call's hint bag: `bold` and `italic` set a paragraph, a list item or a
* cell in emphasis, and `align` on a column sets its pipe table's alignment row.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/markdown_document_renderer.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
2.  FUNCTIONS
    ---------
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_MARKDOWN_DOCUMENT_RENDERER_H
#define DJINTERP_C_UTIL_DOCUMENT_MARKDOWN_DOCUMENT_RENDERER_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"       // framework root
#include "../../dstring.h"        // dj_string
#include "./document_renderer.h"  // dj_doc_renderer, dj_doc_text
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN

struct dj_ostream;


//==============================================================================
// 1.  TYPES
//==============================================================================

// dj_doc_markdown_renderer
//   struct: the Markdown renderer's state: the document so far; the open
// lists, whether each is ordered and how many items it has numbered; where
// the last list closed ended, and whether it was ordered; the table's escaped
// headers and alignments, its row being filled, and whether its header has
// been written; and whether any call has failed. Its members are its own.
struct dj_doc_markdown_renderer
{
    struct dj_string    out;
    int32_t*            ordered;
    size_t*             counters;
    size_t              depth;
    size_t              depth_capacity;
    size_t              list_end;
    struct dj_doc_text* headers;
    int32_t*            aligns;
    size_t              columns;
    size_t              columns_capacity;
    struct dj_doc_text* row;
    size_t              row_count;
    size_t              row_capacity;
    int32_t             head_open;
    int32_t             list_ordered;
    int32_t             failed;
};


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

/**
 * @brief Sets up a Markdown renderer, empty, and fills a table over it.
 *
 * @param[out] _markdown  the Markdown renderer; it is not moved after this.
 * @param[out] _renderer  the table to call it through.
 *
 * @return 1, or 0 when either pointer is null.
 */
int32_t
d_doc_markdown_renderer_init(
    struct dj_doc_markdown_renderer* _markdown,
    struct dj_doc_renderer*          _renderer
);

/**
 * @brief Releases what a Markdown renderer holds; it cannot fail.
 *
 * @param[in,out] _markdown  the Markdown renderer, or NULL.
 */
void
d_doc_markdown_renderer_free(
    struct dj_doc_markdown_renderer* _markdown
);

/**
 * @brief Drops the document so far, the open lists and the table in flight,
 *        and the record of a failure; it cannot fail.
 *
 * @param[in,out] _markdown  the Markdown renderer.
 */
void
d_doc_markdown_renderer_clear(
    struct dj_doc_markdown_renderer* _markdown
);

/**
 * @brief Gives the document so far; it cannot fail.
 *
 * @param[in]  _markdown  the Markdown renderer.
 * @param[out] _length    its length in bytes, or NULL.
 *
 * @return its bytes, owned by the renderer, NUL-terminated; "" when empty.
 */
const char*
d_doc_markdown_renderer_text(
    const struct dj_doc_markdown_renderer* _markdown,
    size_t*                                _length
);

/**
 * @brief Tells whether any call since the last clear failed; it cannot
 *        fail.
 *
 * @param[in] _markdown  the Markdown renderer.
 *
 * @return 1 or 0.
 */
int32_t
d_doc_markdown_renderer_failed(
    const struct dj_doc_markdown_renderer* _markdown
);

/**
 * @brief Writes the document so far to a stream.
 *
 * @param[in]     _markdown  the Markdown renderer.
 * @param[in,out] _os        the stream, which keeps why it took less than
 *                           all.
 *
 * @return 1 when the stream took every byte, or 0.
 */
int32_t
d_doc_markdown_renderer_write_to(
    const struct dj_doc_markdown_renderer* _markdown,
    struct dj_ostream*                     _os
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_MARKDOWN_DOCUMENT_RENDERER_H
