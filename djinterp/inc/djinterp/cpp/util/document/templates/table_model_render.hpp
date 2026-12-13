/*******************************************************************************
* djinterp [utility]                                      table_model_render.hpp
*
* The join between the table subframework's model and the document
* subframework's dialects: stream a table_model_value through any
* DDocumentRenderer, so one table renders as monospace, Markdown, XML, HTML or
* PDF without a per-dialect table engine.
*
*   Why this exists. Both halves already had a table. container/table carries
* the richer model - a merge cover (regions, anchors, spans) and multi-level
* grouped headers on both dimensions - and one text renderer that round-trips
* with table_parser. util/document carries the richer dialect set - plain,
* Markdown, XML, HTML, PDF - behind one semantic sink, but a flat model
* (DDocumentTable: a column list and string rows, no merges, no row headers).
* Neither is wrong; they answer different questions. This header lets the richer
* model reach the wider dialect set, which is what makes the several independent
* monospace table engines around the codebase redundant rather than merely
* similar.
*
*   Duck-typed on the model, deliberately. Model is a template parameter and
* this header includes nothing from container/table. A conforming model supplies
* rows() / cols(), raw_at(r, c), layout().owner_of(r, c) returning a region with
* anchor_row / anchor_col / rows / cols, and metadata() with the has_*_headers /
* *_headers accessors. table_model_value satisfies it; so does anything shaped
* like it. The document subframework therefore does not take a dependency on the
* table container family (which is C++17 and pulls the option pack), and a
* text-only build pays for neither. This is the same decoupling
* table_metadata::conforms_to already uses - any type with the accessors works.
*
*   Spans are a dialect question, so they are a policy (DSpanPolicy):
*     hint  - a layout cell emits once, at its anchor, carrying colspan /
*              rowspan hints; covered positions are skipped entirely.  Correct
*              for HTML, which expresses merges natively.  A dialect that
*              ignores the hints sees a short row.
*     fill  - one cell per atomic position: the anchor carries the value, the
*              positions it covers render empty.  Correct for monospace and
*              Markdown, where a row must keep its column count for the grid to
*              line up.  The merge reads visually but is not marked.
*   table_render_defaults(format) picks the right one, so a caller that does not
* want to think about it does not have to.
*
*   Grouped headers meet a protocol that has one header row (table_column per
* column). Two honest answers, and no third:
*     join  - fold a column's levels into its header text ("coordinate / x").
*              Lossless in reading, works in every dialect.  The default.
*     rows  - emit the coarser levels as leading body rows carrying colspan.
*              Shows the grouping structurally; in markup they land in the body
*              rather than the header block, which is valid but not ideal.
*   Extending DDocumentRenderer with a header_row verb would beat both; that is
* a protocol change and deliberately not made here.
*
*   Portability. C++11 baseline (matches DDocumentRenderer).
*
* HOW TO USE
* ----------
*   Stream a table model through a renderer, with the options that suit its
* dialect:
*
*     DHtmlDocumentRenderer html;
*
*     render_table_model(model, html,
*                        table_render_defaults(DDocumentFormat::html));
*
* OPTIONS
* -------
*   The span policy (DSpanPolicy) and the grouped-header policy
* (DHeaderLevelPolicy), in the DTableRenderOptions given to each call.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/cpp/util/document/templates/table_model_render.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.23
*                                                            revised: 2026.12.12
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  POLICIES
    --------
2.  OPTIONS (DTableRenderOptions)
    -----------------------------
3.  RENDERING (render_table_model)
    ------------------------------
4.  ONE-SHOT CONVENIENCE
    --------------------
*/

#ifndef DJINTERP_UTIL_DOCUMENT_TEMPLATES_TABLE_MODEL_RENDER_HPP
#define DJINTERP_UTIL_DOCUMENT_TEMPLATES_TABLE_MODEL_RENDER_HPP 1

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
#include "../../../djinterp.hpp"      // framework root
#include "../document_format.hpp"     // DDocumentFormat, format_is_markup
#include "./document_attributes.hpp"  // DDocAttributes, doc_attr_*,
                                      // DTextAlignment
#include "./document_renderer.hpp"    // DDocumentRenderer


NS_DJINTERP


//==============================================================================
// 1.  POLICIES
//==============================================================================

// DSpanPolicy
//   enum: how a model's merge cover reaches the renderer.  See the header note
// - `hint` is right for a dialect that expresses merges, `fill` for one whose
// grid depends on every row carrying every column.
enum class DSpanPolicy
{
    hint,
    fill
};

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
// 2.  OPTIONS (DTableRenderOptions)
//==============================================================================

// DTableRenderOptions
//   struct: how a model is streamed.  Defaults are the safe, every-dialect
// choices; table_render_defaults(format) sharpens them per dialect.
struct DTableRenderOptions
{
    // spans
    //   how the merge cover is expressed.
    DSpanPolicy         spans;

    // header_levels
    //   how grouped header levels are expressed.
    DHeaderLevelPolicy header_levels;

    // level_separator
    //   what joins a column's header levels under DHeaderLevelPolicy::join.
    std::string         level_separator;

    // emit_row_headers
    //   whether the row headers (when the model carries them) are prepended as
    // a leading column.  Its column header is empty - the corner cell.
    bool                emit_row_headers;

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

/**
 * @brief Gives the options that suit a format: hinted spans for a markup
 *        dialect, which expresses merges natively; filled spans for every
 *        other, which needs a full grid; the shared defaults otherwise.
 *
 * @param[in] _format  the format.
 * @return the options.
 */
D_NODISCARD
inline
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


//==============================================================================
// 3.  RENDERING (render_table_model)
//==============================================================================

NS_INTERNAL

    /**
     * @brief Finds the label covering a position in one header level, where a
     *        cell's span covers several positions.
     *
     * @tparam    Level   a sequence of header cells, each with a label and a
     *                    span.
     * @param[in] _level  the level.
     * @param[in] _pos    the position.
     * @return the label; empty where the level is too short.
     */
    template<typename Level>
    D_NODISCARD
    inline
    std::string
    header_label_at_helper(
        const Level& _level,
        std::size_t  _pos
    )
    {
        std::size_t _seen = 0;
        std::size_t _i    = 0;

        // walk the run, accumulating spans until _pos is covered
        for (_i = 0; _i < _level.size(); ++_i)
        {
            const std::size_t _span = (_level[_i].span > std::size_t(0))
                                          ? _level[_i].span
                                          : std::size_t(1);

            if (_pos < (_seen + _span))
            {
                return std::string(_level[_i].label);
            }

            _seen += _span;
        }

        return std::string();
    }

    /**
     * @brief Joins every level's label for a position, outermost first; an
     *        empty level adds nothing, so a header not grouped gives just its
     *        own label.
     *
     * @tparam    Stack   a sequence of header levels.
     * @param[in] _stack  the levels.
     * @param[in] _pos    the position.
     * @param[in] _sep    what goes between labels.
     * @return the joined label.
     */
    template<typename Stack>
    D_NODISCARD
    inline
    std::string
    joined_header_helper(
        const Stack&       _stack,
        std::size_t        _pos,
        const std::string& _sep
    )
    {
        std::string _out;
        std::size_t _l = 0;

        for (_l = 0; _l < _stack.size(); ++_l)
        {
            const std::string _label =
                header_label_at_helper(_stack[_l],
                                       _pos);

            // a level with nothing over this position adds no separator either
            if (_label.empty())
            {
                continue;
            }

            if (!_out.empty())
            {
                _out += _sep;
            }

            _out += _label;
        }

        return _out;
    }

    /**
     * @brief Makes a hint bag carrying a column's alignment.
     *
     * @param[in] _aligns  the caller's alignments, by column.
     * @param[in] _index   the column.
     * @return the hints; empty where the caller gave none for the column.
     */
    D_NODISCARD
    inline
    DDocAttributes
    align_attrs_helper(
        const std::vector<DTextAlignment>& _aligns,
        std::size_t                        _index
    )
    {
        DDocAttributes _attrs;

        // an unhinted column stays unhinted - the model carries no presentation
        if (_index < _aligns.size())
        {
            _attrs.set(doc_attr_align,
                       align_to_string(_aligns[_index]));
        }

        return _attrs;
    }

    /**
     * @brief Writes the header row: the finest level maps the columns one to
     *        one, the coarser levels group it.
     *
     * @note Under join, every level folds into the header's text here; under
     *       rows, only the finest is a header and the rest become body rows.
     *
     * @tparam        Model       the table model's type.
     * @param[in]     _model      the model.
     * @param[in,out] _renderer   the renderer.
     * @param[in]     _opts       the options.
     * @param[in]     _row_heads  true if a row-header column leads.
     */
    template<typename Model>
    inline
    void
    render_column_headers_helper(
        const Model&               _model,
        DDocumentRenderer&         _renderer,
        const DTableRenderOptions& _opts,
        bool                       _row_heads
    )
    {
        const std::size_t _cols = static_cast<std::size_t>(_model.cols());
        std::size_t       _c    = 0;

        // the corner cell above a row-header column carries no label
        if (_row_heads)
        {
            _renderer.table_column(std::string(),
                                   DDocAttributes());
        }

        for (_c = 0; _c < _cols; ++_c)
        {
            const DDocAttributes _attrs =
                internal::align_attrs_helper(_opts.column_aligns,
                                             _c);

            if (_opts.header_levels == DHeaderLevelPolicy::join)
            {
                _renderer.table_column(
                              internal::joined_header_helper(
                                            _model.metadata().column_headers(),
                                            _c,
                                            _opts.level_separator),
                              _attrs);
            }
            else
            {
                const std::size_t _levels =
                    _model.metadata().column_headers().size();

                // the finest level is the one that addresses columns
                const std::string _label =
                    (_levels > std::size_t(0))
                        ? internal::header_label_at_helper(
                              _model.metadata().column_headers()[_levels - 1],
                              _c)
                        : std::string();

                _renderer.table_column(_label,
                                       _attrs);
            }
        }

        return;
    }

    /**
     * @brief Writes, under rows, every column-header level above the finest as
     *        a leading row, outermost first, each label spanning the finer
     *        positions beneath it.
     *
     * @tparam        Model       the table model's type.
     * @param[in]     _model      the model.
     * @param[in,out] _renderer   the renderer.
     * @param[in]     _opts       the options.
     * @param[in]     _row_heads  true if a row-header column leads.
     */
    template<typename Model>
    inline
    void
    render_grouping_rows_helper(
        const Model&               _model,
        DDocumentRenderer&         _renderer,
        const DTableRenderOptions& _opts,
        bool                       _row_heads
    )
    {
        const std::size_t _cols   = static_cast<std::size_t>(_model.cols());
        const std::size_t _levels = _model.metadata().column_headers().size();
        std::size_t       _l      = 0;

        for (_l = 0; (_l + std::size_t(1)) < _levels; ++_l)
        {
            _renderer.begin_row(DDocAttributes());

            // keep the row-header column aligned with the body
            if (_row_heads)
            {
                _renderer.cell(std::string(),
                               DDocAttributes());
            }

            std::size_t _pos = 0;
            std::size_t _k   = 0;

            for (_k = 0;
                 ( (_k < _model.metadata().column_headers()[_l].size()) &&
                   (_pos < _cols) );
                 ++_k)
            {
                const std::size_t _span =
                    (_model.metadata().column_headers()[_l][_k].span >
                     std::size_t(0))
                        ? _model.metadata().column_headers()[_l][_k].span
                        : std::size_t(1);
                const std::string _label(
                    _model.metadata().column_headers()[_l][_k].label);

                DDocAttributes _attrs;

                // a grouping label spans the finer positions beneath it
                if (_span > std::size_t(1))
                {
                    _attrs.set(doc_attr_colspan,
                               std::to_string(_span));
                }

                _renderer.cell(_label,
                               _attrs);

                // under `fill` the covered positions still need their cells
                if (_opts.spans == DSpanPolicy::fill)
                {
                    std::size_t _f = 1;

                    for (_f = 1; _f < _span; ++_f)
                    {
                        _renderer.cell(std::string(),
                                       DDocAttributes());
                    }
                }

                _pos += _span;
            }

            _renderer.end_row();
        }

        return;
    }

    /**
     * @brief Writes, under hint, the anchor cell at a position, its layout
     *        cell's extent given as rowspan and colspan hints.
     *
     * @tparam        Model      the table model's type.
     * @param[in]     _model     the model.
     * @param[in,out] _renderer  the renderer.
     * @param[in]     _r         the row.
     * @param[in]     _c         the column.
     * @param[in]     _attrs     the cell's other hints.
     */
    template<typename Model>
    inline
    void
    render_spanned_cell_helper(
        const Model&       _model,
        DDocumentRenderer& _renderer,
        std::size_t        _r,
        std::size_t        _c,
        DDocAttributes     _attrs
    )
    {
        const std::size_t _sr =
            static_cast<std::size_t>(_model.layout().owner_of(_r,
                                                              _c).rows);
        const std::size_t _sc =
            static_cast<std::size_t>(_model.layout().owner_of(_r,
                                                              _c).cols);

        if (_sc > std::size_t(1))
        {
            _attrs.set(doc_attr_colspan,
                       std::to_string(_sc));
        }

        if (_sr > std::size_t(1))
        {
            _attrs.set(doc_attr_rowspan,
                       std::to_string(_sr));
        }

        _renderer.cell(std::string(_model.raw_at(_r,
                                                 _c)),
                       _attrs);

        return;
    }

    /**
     * @brief Writes one body row: its header where shown, then a cell for each
     *        position, realised as the span policy says.
     *
     * @tparam        Model       the table model's type.
     * @param[in]     _model      the model.
     * @param[in,out] _renderer   the renderer.
     * @param[in]     _opts       the options.
     * @param[in]     _row_heads  true if the row's header is shown.
     * @param[in]     _r          the row.
     */
    template<typename Model>
    inline
    void
    render_body_row_helper(
        const Model&               _model,
        DDocumentRenderer&         _renderer,
        const DTableRenderOptions& _opts,
        bool                       _row_heads,
        std::size_t                _r
    )
    {
        const std::size_t _cols = static_cast<std::size_t>(_model.cols());
        std::size_t       _c    = 0;

        _renderer.begin_row(DDocAttributes());

        // the row's own header, as a leading cell
        if (_row_heads)
        {
            _renderer.cell(internal::joined_header_helper(
                                         _model.metadata().row_headers(),
                                         _r,
                                         _opts.level_separator),
                           DDocAttributes());
        }

        for (_c = 0; _c < _cols; ++_c)
        {
            // the layout cell owning this position; a singleton owns itself
            const std::size_t _ar =
                static_cast<std::size_t>(
                    _model.layout().owner_of(_r,
                                             _c).anchor_row());
            const std::size_t _ac =
                static_cast<std::size_t>(
                    _model.layout().owner_of(_r,
                                             _c).anchor_col());

            const bool _is_anchor = ( (_ar == _r) &&
                                      (_ac == _c) );

            const DDocAttributes _attrs =
                internal::align_attrs_helper(_opts.column_aligns,
                                             _c);

            if (_opts.spans == DSpanPolicy::hint)
            {
                // a covered position was already emitted, at its anchor
                if (_is_anchor)
                {
                    internal::render_spanned_cell_helper(_model,
                                                         _renderer,
                                                         _r,
                                                         _c,
                                                         _attrs);
                }

                continue;
            }

            // fill: the anchor carries the value, covered positions are blank,
            // so the grid keeps its column count
            const std::string _value = _is_anchor
                                           ? std::string(_model.raw_at(_r,
                                                                       _c))
                                           : std::string();

            _renderer.cell(_value,
                           _attrs);
        }

        _renderer.end_row();

        return;
    }

NS_END  // internal

/**
 * @brief Streams a table model through a renderer as one table, honouring the
 *        model's merges and headers as the options say.
 *
 * @note The renderer decides how it is realised; this decides only the sequence
 *       of semantic calls. For example: DHtmlDocumentRenderer _r;
 *       render_table_model(_model, _r,
 *       table_render_defaults(DDocumentFormat::html));
 *
 * @tparam        Model      the table model's type.
 * @param[in]     _model     the model.
 * @param[in,out] _renderer  the renderer.
 * @param[in]     _opts      the options.
 */
template<typename Model>
inline
void
render_table_model(
    const Model&               _model,
    DDocumentRenderer&         _renderer,
    const DTableRenderOptions& _opts = DTableRenderOptions()
)
{
    const std::size_t _rows      = static_cast<std::size_t>(_model.rows());
    const bool        _row_heads = ( (_opts.emit_row_headers) &&
                                     (_model.metadata().has_row_headers()) );
    std::size_t       _r         = 0;

    _renderer.begin_table(DDocAttributes());

    // column headers
    if (_model.metadata().has_column_headers())
    {
        internal::render_column_headers_helper(_model,
                                               _renderer,
                                               _opts,
                                               _row_heads);
    }

    // grouping levels as leading rows
    if ( (_opts.header_levels == DHeaderLevelPolicy::rows) &&
         (_model.metadata().has_column_headers())          &&
         (_model.metadata().column_headers().size() > std::size_t(1)) )
    {
        internal::render_grouping_rows_helper(_model,
                                              _renderer,
                                              _opts,
                                              _row_heads);
    }

    // body
    for (_r = 0; _r < _rows; ++_r)
    {
        internal::render_body_row_helper(_model,
                                         _renderer,
                                         _opts,
                                         _row_heads,
                                         _r);
    }

    _renderer.end_table();

    return;
}


//==============================================================================
// 4.  ONE-SHOT CONVENIENCE
//==============================================================================
//   `render_table_model_to_string(model, format)` - pick the dialect, apply
// the per-format defaults, render, hand back the bytes - lives in
// table_model_dialect.hpp, not here.  It needs document_dialect.hpp, which
// includes every renderer; this header deliberately needs none of them, so a
// caller that already holds a renderer pays for nothing extra.  Same split as
// document_format.hpp / document_format_policy.hpp.

NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_UTIL_DOCUMENT_TEMPLATES_TABLE_MODEL_RENDER_HPP
