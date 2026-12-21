/*******************************************************************************
* djinterp [utility]                              table_model_render_options.hpp
*
* The options a table model is streamed through a document renderer with
* (table_model_render.hpp): how its merges and its grouped headers reach a
* dialect, and what is added around its cells.
*   SPANS. hint emits a merged cell once, at its anchor, with colspan and
* rowspan hints, which HTML expresses; fill emits one cell per position, the
* covered ones empty, so a monospace or Markdown row keeps its columns.
*   GROUPED HEADERS. join folds a column's levels into its header text; rows
* emits the coarser levels as leading body rows carrying colspan.
*   PER DIALECT. table_render_defaults gives the options that suit a format,
* so a caller that does not want to choose need not. The C twin is
* dj_doc_table_render_options (c/util/document/table_model_render.h), and a
* suite holds the two to one output.
*
* HOW TO USE
* ----------
*     DTableRenderOptions options;
*     options                  = table_render_defaults(DDocumentFormat::html);
*     options.emit_row_headers = false;
*     render_table_model(model, html, options);
*
* OPTIONS
* -------
*   DTableRenderOptions: spans (DSpanPolicy), header_levels
* (DHeaderLevelPolicy), level_separator, emit_row_headers and column_aligns.
* A default-constructed set fills spans, joins header levels with " / ",
* emits the row headers and leaves alignment unhinted.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/document/templates/table_model_render_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  POLICIES
    --------
    1.  DSpanPolicy
    2.  DHeaderLevelPolicy
2.  OPTIONS
    -------
    1.  DTableRenderOptions
    2.  table_render_defaults
*/

#ifndef DJINTERP_UTIL_DOCUMENT_TEMPLATES_TABLE_MODEL_RENDER_OPTIONS_HPP
#define DJINTERP_UTIL_DOCUMENT_TEMPLATES_TABLE_MODEL_RENDER_OPTIONS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error, as
// table_model_render.hpp is.
// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../../djinterp.hpp"      // framework root
#include "../document_format.hpp"     // DDocumentFormat, format_is_markup
#include "./document_attributes.hpp"  // DTextAlignment


NS_DJINTERP


//==============================================================================
// 1.  POLICIES
//==============================================================================

// 1.1    DSpanPolicy
//------------------------------------------------------------------------------
// DSpanPolicy
//   enum: how a model's merge cover reaches the renderer.  See the header note
// - `hint` is right for a dialect that expresses merges, `fill` for one whose
// grid depends on every row carrying every column.
enum class DSpanPolicy
{
    hint,
    fill
};

// 1.2    DHeaderLevelPolicy
//------------------------------------------------------------------------------
// DHeaderLevelPolicy
//   enum: how the coarser (grouping) header levels reach a protocol that has
// one header row.  `join` folds them into the column's header text; `rows`
// emits them as leading body rows carrying colspan.
enum class DHeaderLevelPolicy
{
    join,
    rows
};


//==============================================================================
// 2.  OPTIONS
//==============================================================================

// 2.1    DTableRenderOptions
//------------------------------------------------------------------------------
// DTableRenderOptions
//   struct: how a model is streamed.  Defaults are the safe, every-dialect
// choices; table_render_defaults(format) sharpens them per dialect.
struct DTableRenderOptions
{
    // spans
    //   how the merge cover is expressed.
    DSpanPolicy                 spans;

    // header_levels
    //   how grouped header levels are expressed.
    DHeaderLevelPolicy          header_levels;

    // level_separator
    //   what joins a column's header levels under DHeaderLevelPolicy::join.
    std::string                 level_separator;

    // emit_row_headers
    //   whether the row headers (when the model carries them) are prepended as
    // a leading column.  Its column header is empty - the corner cell.
    bool                        emit_row_headers;

    // column_aligns
    //   per-column alignment, applied to the column header and inherited by
    // its cells.  Empty leaves alignment unhinted, which is what a model that
    // does not carry presentation should do.  Indexed by DATA column, not
    // counting a prepended row-header column.
    std::vector<DTextAlignment> column_aligns;

    /**
     * @brief Constructs the shared defaults: spans filled, header levels joined
     *        with " / ", row headers emitted, no column alignments.
     */
    DTableRenderOptions()
        : spans           (DSpanPolicy::fill),
          header_levels   (DHeaderLevelPolicy::join),
          level_separator (" / "),
          emit_row_headers(true),
          column_aligns   ()
    {}
};

// 2.2    table_render_defaults
//------------------------------------------------------------------------------
/**
 * @brief Gives the options that suit a format: hinted spans for a markup
 *        dialect, which expresses merges natively; filled spans for every
 *        other, which needs a full grid; the shared defaults otherwise.
 *
 * @param[in] _format  the format.
 * @return the options.
 */
D_NODISCARD inline
DTableRenderOptions
table_render_defaults(
    DDocumentFormat _format
)
{
    DTableRenderOptions _opts;

    // xml / html carry colspan / rowspan; the rest cannot
    _opts.spans = format_is_markup(_format) ? DSpanPolicy::hint
                                            : DSpanPolicy::fill;

    return _opts;
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_TEMPLATES_TABLE_MODEL_RENDER_OPTIONS_HPP
