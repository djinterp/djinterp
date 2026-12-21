/*******************************************************************************
* djinterp [utility]                                        table_model_render.c
*
* A table model streamed through a renderer, call for call as the C++'s
* render_table_model: the same header row, grouping rows and body, with the
* same hints in the same order (`align`, then `colspan`, then `rowspan`).
*   One bag and one string are kept for the whole table and reused for each
* call, so a table costs two allocations that grow, not one a cell.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/table_model_render.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/document/table_model_render.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdio.h>   // snprintf
#include <string.h>  // memset, strlen
// djinterp
#include "../../../../../inc/djinterp/c/dstring.h"  // dj_string
#include "../../../../../inc/djinterp/c/util/document/document_attributes.h"  // dj_doc_attributes
#include "../../../../../inc/djinterp/c/util/document/document_format.h"  // d_doc_format_is_markup
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL: THE RUN
//==============================================================================

// D_INTERNAL_DOC_TM_NUMBER
//   constant: room for a count spelled in full.
#define D_INTERNAL_DOC_TM_NUMBER  32u

// dj_internal_doc_tm
//   struct: one table's run: what it reads and writes through, the bag and
// the string reused for each call, and whether every call so far worked.
struct dj_internal_doc_tm
{
    const struct dj_doc_table_model*          model;
    const struct dj_doc_renderer*             renderer;
    const struct dj_doc_table_render_options* options;
    struct dj_doc_attributes                  bag;
    struct dj_string                          text;
    int32_t                                   ok;
};

/**
 * @brief Gives the label over a position in one level, where a label covers
 *        as many positions as it spans; it cannot fail.
 *
 * @param[in] _level     the level.
 * @param[in] _position  the position.
 *
 * @return the label, or "" when the level ends before the position.
 */
static const char*
d_internal_doc_tm_label_at(
    const struct dj_doc_header_level* _level,
    size_t                            _position
)
{
    size_t seen = 0u;
    size_t span = 0u;
    size_t i    = 0u;

    for (i = 0u; i < _level->count; ++i)
    {
        span = (_level->cells[i].span > 0u) ? _level->cells[i].span : 1u;

        if (_position < (seen + span))
        {
            return (_level->cells[i].label != NULL) ? _level->cells[i].label
                                                    : "";
        }

        seen += span;
    }

    return "";
}

/**
 * @brief Puts in the run's string every level's label over a position,
 *        outermost first, joined by the separator; a level with no label
 *        there adds nothing.
 *
 * @param[in,out] _tm        the run.
 * @param[in]     _stack     the levels.
 * @param[in]     _position  the position.
 */
static void
d_internal_doc_tm_joined(
    struct dj_internal_doc_tm*        _tm,
    const struct dj_doc_header_stack* _stack,
    size_t                            _position
)
{
    const char* label = NULL;
    const char* sep   = (_tm->options->level_separator != NULL)
                            ? _tm->options->level_separator
                            : "";
    size_t      l     = 0u;

    d_string_clear(&_tm->text);

    for (l = 0u; l < _stack->count; ++l)
    {
        label = d_internal_doc_tm_label_at(&_stack->levels[l],
                                           _position);

        if ( (!_tm->ok) ||
             (label[0] == '\0') )
        {
            continue;
        }

        if ( (_tm->text.size != 0u) &&
             (sep[0] != '\0') )
        {
            _tm->ok = d_string_append_buffer(&_tm->text,
                                             sep,
                                             strlen(sep)) ? 1 : 0;
        }

        if (_tm->ok)
        {
            _tm->ok = d_string_append_buffer(&_tm->text,
                                             label,
                                             strlen(label)) ? 1 : 0;
        }
    }

    return;
}

/**
 * @brief Empties the run's bag, then gives it a column's alignment when the
 *        options have one for it.
 *
 * @param[in,out] _tm      the run.
 * @param[in]     _column  the data column, or the options' count for none.
 */
static void
d_internal_doc_tm_aligned(
    struct dj_internal_doc_tm* _tm,
    size_t                     _column
)
{
    d_doc_attributes_free(&_tm->bag);
    d_doc_attributes_init(&_tm->bag);

    if ( (_tm->ok)                              &&
         (_tm->options->column_aligns != NULL)  &&
         (_column < _tm->options->column_align_count) )
    {
        _tm->ok = d_doc_attributes_set(
                      &_tm->bag,
                      D_DOC_ATTR_ALIGN,
                      d_doc_align_to_string(
                          _tm->options->column_aligns[_column])) ? 1 : 0;
    }

    return;
}

/**
 * @brief Sets a span hint in the run's bag, when the span is more than one.
 *
 * @param[in,out] _tm    the run.
 * @param[in]     _key   `colspan` or `rowspan`.
 * @param[in]     _span  the span.
 */
static void
d_internal_doc_tm_span(
    struct dj_internal_doc_tm* _tm,
    const char*                _key,
    size_t                     _span
)
{
    char number[D_INTERNAL_DOC_TM_NUMBER];  // filled when the span counts

    if ( (!_tm->ok) ||
         (_span <= 1u) )
    {
        return;
    }

    (void)snprintf(number,
                   sizeof(number),
                   "%zu",
                   _span);
    _tm->ok = d_doc_attributes_set(&_tm->bag,
                                   _key,
                                   number) ? 1 : 0;

    return;
}

/**
 * @brief Writes a cell through the renderer, unless a call has failed.
 *
 * @param[in,out] _tm      the run.
 * @param[in]     _text    the text.
 * @param[in]     _length  its length.
 * @param[in]     _attrs   its hints, or NULL for none.
 */
static void
d_internal_doc_tm_cell(
    struct dj_internal_doc_tm*      _tm,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    if (_tm->ok)
    {
        _tm->ok = d_doc_render_cell(_tm->renderer,
                                    _text,
                                    _length,
                                    _attrs);
    }

    return;
}

/**
 * @brief Gives a model cell's text; it cannot fail.
 *
 * @param[in]  _tm      the run.
 * @param[in]  _row     the row.
 * @param[in]  _col     the column.
 * @param[out] _length  its length.
 *
 * @return the text, or "" for none.
 */
static const char*
d_internal_doc_tm_raw(
    const struct dj_internal_doc_tm* _tm,
    size_t                           _row,
    size_t                           _col,
    size_t*                          _length
)
{
    const char* text = NULL;

    *_length = 0u;
    text     = _tm->model->raw_at(_tm->model->context,
                                  _row,
                                  _col,
                                  _length);

    if (text == NULL)
    {
        *_length = 0u;

        return "";
    }

    return text;
}

/**
 * @brief Gives the region owning a position; it cannot fail.
 *
 * @param[in] _tm   the run.
 * @param[in] _row  the row.
 * @param[in] _col  the column.
 *
 * @return the model's region, or the position alone with no `owner_of`.
 */
static struct dj_doc_cover
d_internal_doc_tm_owner(
    const struct dj_internal_doc_tm* _tm,
    size_t                           _row,
    size_t                           _col
)
{
    struct dj_doc_cover cover;  // filled below

    if (_tm->model->owner_of != NULL)
    {
        return _tm->model->owner_of(_tm->model->context,
                                    _row,
                                    _col);
    }

    cover.anchor_row = _row;
    cover.anchor_col = _col;
    cover.rows       = 1u;
    cover.cols       = 1u;

    return cover;
}


//==============================================================================
// 2.  INTERNAL: THE PARTS OF A TABLE
//==============================================================================

/**
 * @brief The header row: an empty corner over the row headers, then each
 *        column, its levels joined or its finest alone.
 *
 * @param[in,out] _tm         the run.
 * @param[in]     _row_heads  non-zero when row headers are written.
 */
static void
d_internal_doc_tm_header_row(
    struct dj_internal_doc_tm* _tm,
    int32_t                    _row_heads
)
{
    const struct dj_doc_header_stack* heads = &_tm->model->column_headers;
    const char*                       label = NULL;
    size_t                            c     = 0u;

    if ( (_tm->ok) &&
         (_row_heads) )
    {
        _tm->ok = d_doc_render_table_column(_tm->renderer,
                                            "",
                                            0u,
                                            NULL);
    }

    for (c = 0u; c < _tm->model->cols; ++c)
    {
        d_internal_doc_tm_aligned(_tm,
                                  c);

        if (_tm->options->header_levels ==
            (int32_t)D_DOC_HEADER_LEVELS_JOIN)
        {
            d_internal_doc_tm_joined(_tm,
                                     heads,
                                     c);
            label = (_tm->text.text != NULL) ? _tm->text.text : "";
        }
        else
        {
            label = (heads->count > 0u)
                        ? d_internal_doc_tm_label_at(
                              &heads->levels[heads->count - 1u],
                              c)
                        : "";
        }

        if (_tm->ok)
        {
            _tm->ok = d_doc_render_table_column(_tm->renderer,
                                                label,
                                                strlen(label),
                                                &_tm->bag);
        }
    }

    return;
}

/**
 * @brief One grouping row: a cell per label of a coarser level, spanning
 *        the positions beneath it, with empty cells after it under filled
 *        spans; it stops at the last column.
 *
 * @param[in,out] _tm         the run.
 * @param[in]     _level      the level.
 * @param[in]     _row_heads  non-zero when row headers are written.
 */
static void
d_internal_doc_tm_group_row(
    struct dj_internal_doc_tm*        _tm,
    const struct dj_doc_header_level* _level,
    int32_t                           _row_heads
)
{
    const char* label    = NULL;
    size_t      position = 0u;
    size_t      span     = 0u;
    size_t      k        = 0u;
    size_t      f        = 0u;

    if (_tm->ok)
    {
        _tm->ok = d_doc_render_begin_row(_tm->renderer,
                                         NULL);
    }

    if (_row_heads)
    {
        d_internal_doc_tm_cell(_tm,
                               "",
                               0u,
                               NULL);
    }

    for (k = 0u; k < _level->count; ++k)
    {
        if (position >= _tm->model->cols)
        {
            break;
        }

        span  = (_level->cells[k].span > 0u) ? _level->cells[k].span : 1u;
        label = (_level->cells[k].label != NULL) ? _level->cells[k].label
                                                 : "";
        d_internal_doc_tm_aligned(_tm,
                                  (size_t)-1);
        d_internal_doc_tm_span(_tm,
                               D_DOC_ATTR_COLSPAN,
                               span);
        d_internal_doc_tm_cell(_tm,
                               label,
                               strlen(label),
                               &_tm->bag);

        // under filled spans the covered positions still need their cells
        if (_tm->options->spans == (int32_t)D_DOC_SPAN_FILL)
        {
            for (f = 1u; f < span; ++f)
            {
                d_internal_doc_tm_cell(_tm,
                                       "",
                                       0u,
                                       NULL);
            }
        }

        position += span;
    }

    if (_tm->ok)
    {
        _tm->ok = d_doc_render_end_row(_tm->renderer);
    }

    return;
}

/**
 * @brief One body row: its row header, then a cell per position, as the
 *        span policy writes merged regions.
 *
 * @param[in,out] _tm         the run.
 * @param[in]     _row        the row.
 * @param[in]     _row_heads  non-zero when row headers are written.
 */
static void
d_internal_doc_tm_body_row(
    struct dj_internal_doc_tm* _tm,
    size_t                     _row,
    int32_t                    _row_heads
)
{
    struct dj_doc_cover cover;  // filled for each position
    const char*         text   = NULL;
    size_t              length = 0u;
    size_t              c      = 0u;
    int32_t             anchor = 0;

    if (_tm->ok)
    {
        _tm->ok = d_doc_render_begin_row(_tm->renderer,
                                         NULL);
    }

    if (_row_heads)
    {
        d_internal_doc_tm_joined(_tm,
                                 &_tm->model->row_headers,
                                 _row);
        d_internal_doc_tm_cell(_tm,
                               (_tm->text.text != NULL) ? _tm->text.text : "",
                               _tm->text.size,
                               NULL);
    }

    for (c = 0u; c < _tm->model->cols; ++c)
    {
        cover  = d_internal_doc_tm_owner(_tm,
                                         _row,
                                         c);
        anchor = ( (cover.anchor_row == _row) &&
                   (cover.anchor_col == c) ) ? 1 : 0;

        // a covered position was written already, at its anchor
        if ( (_tm->options->spans == (int32_t)D_DOC_SPAN_HINT) &&
             (!anchor) )
        {
            continue;
        }

        d_internal_doc_tm_aligned(_tm,
                                  c);
        text   = "";
        length = 0u;

        if (_tm->options->spans == (int32_t)D_DOC_SPAN_HINT)
        {
            d_internal_doc_tm_span(_tm,
                                   D_DOC_ATTR_COLSPAN,
                                   cover.cols);
            d_internal_doc_tm_span(_tm,
                                   D_DOC_ATTR_ROWSPAN,
                                   cover.rows);
            text = d_internal_doc_tm_raw(_tm,
                                         cover.anchor_row,
                                         cover.anchor_col,
                                         &length);
        }
        else if (anchor)
        {
            text = d_internal_doc_tm_raw(_tm,
                                         _row,
                                         c,
                                         &length);
        }

        d_internal_doc_tm_cell(_tm,
                               text,
                               length,
                               &_tm->bag);
    }

    if (_tm->ok)
    {
        _tm->ok = d_doc_render_end_row(_tm->renderer);
    }

    return;
}


//==============================================================================
// 3.  OPTIONS
//==============================================================================

/*
d_doc_table_render_options_init
  DTableRenderOptions' defaults.
*/
struct dj_doc_table_render_options
d_doc_table_render_options_init(void)
{
    struct dj_doc_table_render_options options;  // filled below

    options.spans              = (int32_t)D_DOC_SPAN_FILL;
    options.header_levels      = (int32_t)D_DOC_HEADER_LEVELS_JOIN;
    options.level_separator    = " / ";
    options.emit_row_headers   = 1;
    options.column_aligns      = NULL;
    options.column_align_count = 0u;

    return options;
}

/*
d_doc_table_render_defaults
  table_render_defaults: hinted spans for markup.
*/
struct dj_doc_table_render_options
d_doc_table_render_defaults(
    int32_t _format
)
{
    struct dj_doc_table_render_options options =
        d_doc_table_render_options_init();

    options.spans = d_doc_format_is_markup(_format)
                        ? (int32_t)D_DOC_SPAN_HINT
                        : (int32_t)D_DOC_SPAN_FILL;

    return options;
}


//==============================================================================
// 4.  RENDERING
//==============================================================================

/*
d_doc_render_table_model
  render_table_model.
*/
int32_t
d_doc_render_table_model(
    const struct dj_doc_table_model*          _model,
    const struct dj_doc_renderer*             _renderer,
    const struct dj_doc_table_render_options* _options
)
{
    const struct dj_doc_table_render_options defaults =
        d_doc_table_render_options_init();
    struct dj_internal_doc_tm tm;  // filled below
    int32_t                  row_heads = 0;
    size_t                   l         = 0u;
    size_t                   r         = 0u;

    if ( (_model == NULL)     ||
         (_renderer == NULL)  ||
         (_model->raw_at == NULL) )
    {
        return 0;
    }

    memset(&tm,
           0,
           sizeof(tm));
    tm.model    = _model;
    tm.renderer = _renderer;
    tm.options  = (_options != NULL) ? _options : &defaults;
    tm.ok       = 1;
    d_doc_attributes_init(&tm.bag);
    row_heads = ( (tm.options->emit_row_headers) &&
                  (_model->has_row_headers) ) ? 1 : 0;

    tm.ok = d_doc_render_begin_table(_renderer,
                                     NULL);

    if (_model->has_column_headers)
    {
        d_internal_doc_tm_header_row(&tm,
                                     row_heads);
    }

    // every level above the finest, outermost first, as a leading row
    if ( (tm.options->header_levels == (int32_t)D_DOC_HEADER_LEVELS_ROWS)  &&
         (_model->has_column_headers)                                      &&
         (_model->column_headers.count > 1u) )
    {
        for (l = 0u; (l + 1u) < _model->column_headers.count; ++l)
        {
            d_internal_doc_tm_group_row(&tm,
                                        &_model->column_headers.levels[l],
                                        row_heads);
        }
    }

    for (r = 0u; r < _model->rows; ++r)
    {
        d_internal_doc_tm_body_row(&tm,
                                   r,
                                   row_heads);
    }

    if (tm.ok)
    {
        tm.ok = d_doc_render_end_table(_renderer);
    }

    d_doc_attributes_free(&tm.bag);
    d_string_free_contents(&tm.text);

    return tm.ok;
}
