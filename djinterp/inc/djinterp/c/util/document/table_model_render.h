/*******************************************************************************
* djinterp [utility]                                        table_model_render.h
*
* A table model streamed through any document renderer: a grid whose cells
* may merge, with grouped headers on either side, written as monospace,
* Markdown, XML, HTML or PDF by whichever renderer is given.
*   This is the C++ render_table_model and its options
* (cpp/util/document/templates/table_model_render.hpp) in C. The C++ takes
* any model with the right accessors, so that the document module needs
* nothing of the table containers; C says the same with a struct of the
* model's size, its headers and two functions, a cell's text and the region
* that owns a position, so a model of any kind, the table container's among
* them, is read through it.
*   SPANS ARE THE DIALECT'S QUESTION. With hinted spans a merged region is
* written once, at its anchor, with `colspan` and `rowspan`, and the
* positions it covers are skipped: right for HTML. With filled spans every
* position is a cell, the anchor carrying the value and the rest empty, so a
* grid keeps its columns: right for monospace and Markdown. The defaults for
* a format choose: hinted for the markup formats, filled for the rest.
*   GROUPED HEADERS meet a protocol with one header row. Joined, a column's
* levels fold into its header, outermost first, split by " / ", a level with
* nothing over the column adding nothing. As rows, the finest level is the
* header and each coarser one a leading body row, its labels spanning the
* positions beneath them. Row headers, when the model has them and the
* options want them, are a leading column, joined the same way, under an
* empty corner.
*   A column's alignment, when the options give one, is the `align` of its
* header and its cells.
*
* HOW TO USE
* ----------
*   Fill a struct dj_doc_table_model over the caller's grid; take options
* from d_doc_table_render_defaults for the format, or from
* d_doc_table_render_options_init, and change what should differ; then
* d_doc_render_table_model through a renderer. For a whole document in one
* format, table_model_dialect.h's d_doc_table_model_to_string.
*
* OPTIONS
* -------
*   struct dj_doc_table_render_options: the span policy, the header-level
* policy and its separator, whether row headers are written, and each
* column's alignment.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/table_model_render.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  POLICIES
    --------
    1.  dj_doc_span_policy
    2.  dj_doc_header_level_policy
2.  THE MODEL
    ---------
    1.  dj_doc_header_cell
    2.  dj_doc_header_level
    3.  dj_doc_header_stack
    4.  dj_doc_cover
    5.  dj_doc_table_model
3.  OPTIONS
    -------
    1.  dj_doc_table_render_options
    2.  d_doc_table_render_options_init
    3.  d_doc_table_render_defaults
4.  RENDERING
    ---------
    1.  d_doc_render_table_model
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_TABLE_MODEL_RENDER_H
#define DJINTERP_C_UTIL_DOCUMENT_TABLE_MODEL_RENDER_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"       // framework root
#include "./document_renderer.h"  // dj_doc_renderer
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  POLICIES
//==============================================================================

// 1.1    dj_doc_span_policy
//------------------------------------------------------------------------------
// dj_doc_span_policy
//   enum: how merged regions reach the renderer. Values are DSpanPolicy's.
enum dj_doc_span_policy
{
    D_DOC_SPAN_HINT = 0,
    D_DOC_SPAN_FILL = 1
};

// 1.2    dj_doc_header_level_policy
//------------------------------------------------------------------------------
// dj_doc_header_level_policy
//   enum: how the coarser header levels reach a protocol with one header
// row. Values are DHeaderLevelPolicy's.
enum dj_doc_header_level_policy
{
    D_DOC_HEADER_LEVELS_JOIN = 0,
    D_DOC_HEADER_LEVELS_ROWS = 1
};


//==============================================================================
// 2.  THE MODEL
//==============================================================================

// 2.1    dj_doc_header_cell
//------------------------------------------------------------------------------
// dj_doc_header_cell
//   struct: a header's label and how many positions it spans; 0 reads as 1.
// A NULL label reads as empty.
struct dj_doc_header_cell
{
    const char* label;
    size_t      span;
};

// 2.2    dj_doc_header_level
//------------------------------------------------------------------------------
// dj_doc_header_level
//   struct: one level of headers, its labels in order across the positions.
// A level shorter than the positions leaves the rest unlabelled.
struct dj_doc_header_level
{
    const struct dj_doc_header_cell* cells;
    size_t                           count;
};

// 2.3    dj_doc_header_stack
//------------------------------------------------------------------------------
// dj_doc_header_stack
//   struct: a side's header levels, outermost first, the finest last.
struct dj_doc_header_stack
{
    const struct dj_doc_header_level* levels;
    size_t                            count;
};

// 2.4    dj_doc_cover
//------------------------------------------------------------------------------
// dj_doc_cover
//   struct: the region that owns a position: its anchor, the top left, and
// how many rows and columns it covers. A position not merged owns itself, a
// region of one.
struct dj_doc_cover
{
    size_t anchor_row;
    size_t anchor_col;
    size_t rows;
    size_t cols;
};

// 2.5    dj_doc_table_model
//------------------------------------------------------------------------------
// dj_doc_table_model
//   struct: a table as the renderer reads it, borrowed for the call: its
// size; a cell's text, given by `raw_at` with its length, NULL reading as
// empty; the region owning a position, given by `owner_of`, NULL when no
// position is merged; and its row and column headers, each read only when
// its flag is set. Both functions get `context`.
struct dj_doc_table_model
{
    const void*                context;
    size_t                     rows;
    size_t                     cols;
    const char*                (*raw_at)(const void* _context,
                                         size_t      _row,
                                         size_t      _col,
                                         size_t*     _length);
    struct dj_doc_cover        (*owner_of)(const void* _context,
                                           size_t      _row,
                                           size_t      _col);
    int32_t                    has_row_headers;
    struct dj_doc_header_stack row_headers;
    int32_t                    has_column_headers;
    struct dj_doc_header_stack column_headers;
};


//==============================================================================
// 3.  OPTIONS
//==============================================================================

// 3.1    dj_doc_table_render_options
//------------------------------------------------------------------------------
// dj_doc_table_render_options
//   struct: DTableRenderOptions: the span policy; the header-level policy and
// what joins levels; whether the model's row headers are written; and each
// data column's alignment, as enum dj_text_align values, NULL or short for
// columns left unaligned. The alignments are borrowed.
struct dj_doc_table_render_options
{
    int32_t        spans;
    int32_t        header_levels;
    const char*    level_separator;
    int32_t        emit_row_headers;
    const int32_t* column_aligns;
    size_t         column_align_count;
};

// 3.2    d_doc_table_render_options_init
//------------------------------------------------------------------------------
/**
 * @brief Gives the options every dialect can take: filled spans, joined
 *        levels split by " / ", row headers written, no alignments; it
 *        cannot fail.
 *
 * @return the options.
 */
struct dj_doc_table_render_options
d_doc_table_render_options_init(void);

// 3.3    d_doc_table_render_defaults
//------------------------------------------------------------------------------
/**
 * @brief Gives the options that suit a format: hinted spans for XML and
 *        HTML, filled for the rest, the other options as
 *        d_doc_table_render_options_init's; it cannot fail.
 *
 * @param[in] _format  the format, as an enum dj_doc_format is stored.
 *
 * @return the options.
 */
struct dj_doc_table_render_options
d_doc_table_render_defaults(
    int32_t _format
);


//==============================================================================
// 4.  RENDERING
//==============================================================================

// 4.1    d_doc_render_table_model
//------------------------------------------------------------------------------
/**
 * @brief Streams a model through a renderer as one table, its regions and
 *        headers as the options say: begin_table; the header row, when the
 *        model has column headers; under rows, the grouping rows; a row per
 *        model row; end_table. It stops at the first call that fails.
 *
 * @param[in] _model     the model.
 * @param[in] _renderer  the renderer.
 * @param[in] _options   the options, or NULL for
 *                       d_doc_table_render_options_init's.
 *
 * @return 1, or 0 when `_model` or `_renderer` is NULL, `raw_at` is missing,
 *         memory could not be had, or a call failed.
 */
int32_t
d_doc_render_table_model(
    const struct dj_doc_table_model*          _model,
    const struct dj_doc_renderer*             _renderer,
    const struct dj_doc_table_render_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_TABLE_MODEL_RENDER_H
