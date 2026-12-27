/*******************************************************************************
* djinterp [chart]                                                   chart_lay.c
*
*   Everything of a chart that its data says (chart_lay.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/chart/c/chart_lay.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./chart_lay.h"  // corresponding header
// std
#include <math.h>    // HUGE_VAL, ceil, fabs, fmax, fmin, log
#include <stddef.h>  // size_t, NULL
#include <stdio.h>   // snprintf
#include <stdlib.h>  // calloc, free, malloc, qsort
#include <string.h>  // strcmp, strlen


//==============================================================================
// 1.  WHAT IS FOUND
//==============================================================================

// PANELS_MOST
//   constant: how many panels there are at the most, which is more than can be
// looked at.
#define PANELS_MOST 400u

/**
 * @brief Which of two numbers is less, for qsort.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return below 0, 0 or above 0.
 */
static
int
d_internal_chart_first(
    const void* _a,
    const void* _b
)
{
    const double a = *(const double*)_a;
    const double b = *(const double*)_b;

    return (a > b) - (a < b);
}

/**
 * @brief Adds a number to some names, as it is written.
 *
 * @param[in,out] _names  the names.
 * @param[in]     _value  the number.
 * @param[in]     _timed  whether it is a time.
 * @return which name it is; D_TEXT_INTERN_NONE without memory.
 */
static
uint32_t
d_internal_chart_name_number(
    struct dj_text_intern* _names,
    double                 _value,
    bool                   _timed
)
{
    struct dj_number_text how = d_number_text_plain();
    char                  text[D_CHART_WORD];
    size_t                size;

    if (_timed)
    {
        // to the minute, where there is one
        size = d_chart_time_write(
            _value,
            (d_chart_time_floor(_value,
                                d_chart_period_of(D_CHART_DAYS,
                                                  1.0)) == _value)
                                  ? D_CHART_DAYS
                                  : D_CHART_MINUTES,
            NULL,
            text);
    }
    else
    {
        how.precision = 9;
        how.trim      = true;
        size          = d_number_text_write(&how,
                                            _value,
                                            text);
    }

    return d_text_intern_add(_names,
                             text,
                             size);
}

/**
 * @brief Whether some columns are of times.
 *
 * @param[in] _columns  the columns; NULL for one that is not there.
 * @param[in] _count    how many.
 * @return true if one of them is.
 */
static
bool
d_internal_chart_timed(
    const struct dj_chart_column* const* _columns,
    uint32_t                             _count
)
{
    for (uint32_t at = 0u; at < _count; ++at)
    {
        if ( (_columns[at]) &&
             (_columns[at]->type == D_CHART_TIME) )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Adds the numbers of some columns to some names, the least first
 *        whichever column it is in.
 *
 * @param[in,out] _names    the names.
 * @param[in]     _columns  the columns; NULL for one that is not there.
 * @param[in]     _rows     how many rows each has.
 * @param[in]     _count    how many columns.
 * @param[out]    _out      for each column that is of numbers, which name each
 *                          of its rows is.
 * @return false without memory.
 */
static
bool
d_internal_chart_name_numbers(
    struct dj_text_intern*               _names,
    const struct dj_chart_column* const* _columns,
    const uint32_t*                      _rows,
    uint32_t                             _count,
    uint32_t* const*                     _out
)
{
    size_t all  = 1u;
    size_t used = 0u;
    bool   made;

    for (uint32_t at = 0u; at < _count; ++at)
    {
        all += ( (_columns[at]) &&
                 (_columns[at]->numbers) ) ? _rows[at] : 0u;
    }

    double*   numbers = (double*)malloc(all * sizeof(double));
    uint32_t* codes   = (uint32_t*)malloc(all * sizeof(uint32_t));

    made = ( (numbers) &&
             (codes) );

    for (uint32_t at = 0u; ( (made) &&
                             (at < _count) ); ++at)
    {
        for (uint32_t row = 0u; ( (_columns[at])           &&
                                  (_columns[at]->numbers)  &&
                                  (row < _rows[at]) ); ++row)
        {
            if (d_chart_is_number(_columns[at]->numbers[row]))
            {
                numbers[used++] = _columns[at]->numbers[row];
            }
        }
    }

    if ( (made) &&
         (used > 0u) )
    {
        qsort(numbers,
              used,
              sizeof(double),
              &d_internal_chart_first);
        all  = used;
        used = 0u;

        for (size_t at = 0u; ( (made) &&
                               (at < all) ); ++at)
        {
            if ( (at > 0u) &&
                 (numbers[at] == numbers[used - 1u]) )
            {
                continue;
            }

            numbers[used] = numbers[at];
            codes[used]   = d_internal_chart_name_number(_names,
                                                         numbers[at],
                                                         d_internal_chart_timed(
                                                             _columns,
                                                             _count));
            made          = (codes[used++] != D_TEXT_INTERN_NONE);
        }
    }

    for (uint32_t at = 0u; ( (made) &&
                             (at < _count) ); ++at)
    {
        for (uint32_t row = 0u; ( (_columns[at])           &&
                                  (_columns[at]->numbers)  &&
                                  (row < _rows[at]) ); ++row)
        {
            const double  value = _columns[at]->numbers[row];
            const double* found =
                (d_chart_is_number(value)) ? (const double*)bsearch(
                    &value,
                    numbers,
                    used,
                    sizeof(double),
                    &d_internal_chart_first) : NULL;

            _out[at][row] = (found) ? codes[found - numbers] : D_CHART_NO_NAME;
        }
    }

    free(numbers);
    free(codes);

    return made;
}

/**
 * @brief Finds the names of some columns together: those of one after those of
 *        the one before it, and numbers as they are written.
 *
 * @param[in,out] _names    the names; made where there are none.
 * @param[in]     _columns  the columns; NULL for one that is not there.
 * @param[in]     _rows     how many rows each has.
 * @param[in]     _count    how many columns.
 * @param[out]    _out      for each column, a row of which name each of its
 *                          rows is; freed by whoever asked.
 * @return false without memory.
 */
static
bool
d_internal_chart_name_all(
    struct dj_text_intern**              _names,
    const struct dj_chart_column* const* _columns,
    const uint32_t*                      _rows,
    uint32_t                             _count,
    uint32_t**                           _out
)
{
    bool made = true;

    *_names = (*_names) ? *_names : d_text_intern_new();

    for (uint32_t at = 0u; ( (made) &&
                             (at < _count) ); ++at)
    {
        if (_columns[at])
        {
            _out[at] =
                (uint32_t*)malloc(((size_t)_rows[at] + 1u) * sizeof(uint32_t));
            made     = (_out[at] != NULL);
        }
    }

    for (uint32_t at = 0u; ( (made)     &&
                             (*_names)  &&
                             (at < _count) ); ++at)
    {
        const struct dj_chart_column* column = _columns[at];
        const uint32_t                names  =
            ( (column) &&
              (column->names) ) ? d_chart_column_count(column) : 0u;
        uint32_t*                     codes  =
            (uint32_t*)malloc(((size_t)names + 1u) * sizeof(uint32_t));

        made = (codes != NULL);

        for (uint32_t name = 0u; ( (made) &&
                                   (name < names) ); ++name)
        {
            codes[name] = d_text_intern_add(*_names,
                                            d_chart_column_name(column,
                                                                name),
                                            d_text_intern_length(column->names,
                                                                 name));
            made        = (codes[name] != D_TEXT_INTERN_NONE);
        }

        for (uint32_t row = 0u; ( (made)           &&
                                  (column)         &&
                                  (column->names)  &&
                                  (row < _rows[at]) ); ++row)
        {
            _out[at][row] =
                (column->codes[row] < names)
                ? codes[column->codes[row]]
                : D_CHART_NO_NAME;
        }

        free(codes);
    }

    return ( (made)     &&
             (*_names)  &&
             (d_internal_chart_name_numbers(*_names,
                                            _columns,
                                            _rows,
                                            _count,
                                            _out)) );
}

/**
 * @brief Says of a chart what is wrong with a table of it.
 *
 * @param[in]     _frame  the table.
 * @param[in,out] _fault  receives why, where it could not be done; may be NULL.
 * @return false, always.
 */
static
bool
d_internal_chart_pass(
    const struct dj_chart_frame* _frame,
    struct dj_chart_fault*       _fault
)
{
    return d_chart_fault_say(_fault,
                             _frame->fault.code,
                             "%s",
                             _frame->fault.text);
}

/**
 * @brief Makes the table a layer shows.
 *
 * @param[in]     _chart  the chart.
 * @param[in]     _layer  the layer.
 * @param[in,out] _out    the layer as it is found.
 * @param[in,out] _fault  receives why, where it could not be done; may be NULL.
 * @return true, or false where it could not be.
 */
static
bool
d_internal_chart_rows_make(
    const struct dj_chart*         _chart,
    const struct dj_chart_layer*   _layer,
    struct dj_internal_chart_rows* _out,
    struct dj_chart_fault*         _fault
)
{
    const char* const    splits[2] = { _chart->columns, _chart->rows };
    struct dj_chart_step steps[D_CHART_STEPS];

    if (!_layer->frame)
    {
        return d_chart_fault_say(_fault,
                                 D_CHART_FAULT_ASK,
                                 "a layer has no table");
    }

    if (_layer->frame->fault.code != D_CHART_FAULT_NONE)
    {
        return d_internal_chart_pass(_layer->frame,
                                     _fault);
    }

    if (_layer->step_count > D_CHART_STEPS)
    {
        return d_chart_fault_say(_fault,
                                 D_CHART_FAULT_ASK,
                                 "a layer has %u steps at the most",
                                 (unsigned)D_CHART_STEPS);
    }

    _out->frame = _layer->frame;

    if (_layer->step_count == 0u)
    {
        return true;
    }

    // what is made is made for each panel by itself
    for (uint32_t at = 0u; at < _layer->step_count; ++at)
    {
        steps[at] = _layer->steps[at];

        for (uint32_t way = 0u; way < 2u; ++way)
        {
            bool there = ( (!splits[way]) ||
                           (!d_chart_frame_find(_layer->frame,
                                                splits[way])) );

            for (uint32_t by = 0u; ( (!there)                   &&
                                     (by < steps[at].by_count)  &&
                                     (by < D_CHART_GROUPS_BY) ); ++by)
            {
                there = (strcmp(steps[at].by[by],
                                splits[way]) == 0);
            }

            if (!there)
            {
                steps[at] = d_chart_step_by(steps[at],
                                            splits[way]);
            }
        }
    }

    _out->frame = &_out->made;

    if (d_chart_steps_run(steps,
                          _layer->step_count,
                          _layer->frame,
                          &_out->made))
    {
        return true;
    }

    return d_internal_chart_pass(&_out->made,
                                 _fault);
}

// CHANNELS
//   constant: what each channel is called.
static const char* const CHANNELS[D_CHART_CHANNELS] =
    { "x", "x2", "y", "y2", "colour", "size", "shape", "opacity", "width",
      "text", "beside", "group", "order", "own", "own + 1", "own + 2",
      "own + 3" };

/**
 * @brief Finds the column of each channel of a layer.
 *
 * @param[in]     _layer  the layer.
 * @param[in,out] _out    the layer as it is found.
 * @param[in,out] _fault  receives why, where it could not be done; may be NULL.
 * @return true, or false where there is no such column, or it will not do.
 */
static
bool
d_internal_chart_rows_bind(
    const struct dj_chart_layer*   _layer,
    struct dj_internal_chart_rows* _out,
    struct dj_chart_fault*         _fault
)
{
    for (uint32_t at = 0u; at < D_CHART_CHANNELS; ++at)
    {
        const struct dj_chart_bind_one* bind  = &_layer->binds[at];
        struct dj_chart_bound*          bound = &_out->bound[at];
        const enum dj_chart_scale_at    scale =
            d_chart_channel_scale((enum dj_chart_channel)at);
        const bool                      sized =
            ( (scale == D_CHART_SCALE_SIZE)   ||
              (scale == D_CHART_SCALE_WIDTH)  ||
              (scale == D_CHART_SCALE_OPACITY) );

        bound->kind   = bind->kind;
        bound->text   = bind->text;
        bound->number = bind->number;
        bound->color  = bind->color;

        if ( (bind->kind == D_CHART_BIND_NONE) &&
             ((_layer->mark.needs & (1u << at)) != 0u) )
        {
            return d_chart_fault_say(
                _fault,
                D_CHART_FAULT_CHANNEL,
                "%s are drawn by their %s, and nothing says what that is",
                _layer->mark.name,
                CHANNELS[at]);
        }

        if (bind->kind == D_CHART_BIND_COLUMN)
        {
            bound->column = d_chart_frame_need(_out->frame,
                                               bind->text,
                                               _fault);

            if (!bound->column)
            {
                return false;
            }
        }

        if ( (sized) &&
             ( (bind->kind == D_CHART_BIND_TEXT) ||
               ( (bound->column) &&
                 (bound->column->type == D_CHART_NAME) ) ) )
        {
            return d_chart_fault_say(_fault,
                                     D_CHART_FAULT_TYPE,
                                     "'%.60s' is of names, which have no %s",
                                     bind->text,
                                     CHANNELS[at]);
        }
    }

    for (uint32_t way = 0u; way < 2u; ++way)
    {
        const uint32_t one =
            (way == 0u) ? (uint32_t)D_CHART_X : (uint32_t)D_CHART_Y;

        if ( (_out->bound[one].kind == D_CHART_BIND_NONE) &&
             (_out->bound[one + 1u].kind != D_CHART_BIND_NONE) )
        {
            return d_chart_fault_say(
                _fault,
                D_CHART_FAULT_CHANNEL,
                "%s is where a thing ends that begins at %s, and nothing says "
                "where that is",
                CHANNELS[one + 1u],
                CHANNELS[one]);
        }
    }

    return true;
}

/**
 * @brief Finds the names the panels are by, one way.
 *
 * @param[in,out] _laid   what is found.
 * @param[in]     _way    0 for those side by side, 1 for those over one
 *                        another.
 * @param[in]     _by     the column.
 * @param[in,out] _fault  receives why, where it could not be done; may be NULL.
 * @return true, or false where no layer has the column, or without memory.
 */
static
bool
d_internal_chart_split(
    struct dj_chart_laid*  _laid,
    uint32_t               _way,
    const char*            _by,
    struct dj_chart_fault* _fault
)
{
    const uint32_t                 count   = _laid->layer_count;
    const struct dj_chart_column** columns =
        (const struct dj_chart_column**)calloc((size_t)count + 1u,
                                               sizeof(struct dj_chart_column*));
    uint32_t*                      rows    = (uint32_t*)calloc(
                                                            (size_t)count + 1u,
                                                            sizeof(uint32_t));
    uint32_t**                     out     = (uint32_t**)calloc(
                                                             (size_t)count + 1u,
                                                             sizeof(uint32_t*));
    bool                           some    = false;
    bool                           made    = ( (columns)  &&
                                               (rows)     &&
                                               (out) );

    for (uint32_t at = 0u; ( (made) &&
                             (at < count) ); ++at)
    {
        columns[at] = d_chart_frame_find(_laid->layers[at].frame,
                                         _by);
        rows[at]    = _laid->layers[at].frame->rows;
        some        = ( (some) ||
                        (columns[at] != NULL) );
    }

    if (!made)
    {
        (void)d_chart_fault_memory(_fault);
    }
    else if ( (!some) &&
              (count > 0u) )
    {
        // says what there is in its place
        made = (d_chart_frame_need(_laid->layers[0].frame,
                                   _by,
                                   _fault) != NULL);
    }
    else
    {
        made = ( (d_internal_chart_name_all(&_laid->splits[_way],
                                            columns,
                                            rows,
                                            count,
                                            out)) ||
                 (d_chart_fault_memory(_fault)) );
    }

    for (uint32_t at = 0u; ( (out) &&
                             (at < count) ); ++at)
    {
        _laid->layers[at].split[_way] = out[at];
    }

    free(columns);
    free(rows);
    free(out);

    return made;
}

/**
 * @brief Which of some names are in a row at all.
 *
 * @param[in] _laid  what is found.
 * @param[in] _way   those across, or those down.
 * @return a truth for each, which is freed by whoever asked; NULL without
 *         memory.
 */
static
bool*
d_internal_chart_seen(
    const struct dj_chart_laid* _laid,
    uint32_t                    _way
)
{
    const uint32_t names = (uint32_t)d_text_intern_count(_laid->splits[_way]);
    bool*          seen  = (bool*)calloc((size_t)names + 1u,
                                         sizeof(bool));

    for (uint32_t at = 0u; ( (seen) &&
                             (at < _laid->layer_count) ); ++at)
    {
        const struct dj_internal_chart_rows* layer = &_laid->layers[at];

        for (uint32_t row = 0u; ( (layer->split[_way]) &&
                                  (row < layer->frame->rows) ); ++row)
        {
            if (layer->split[_way][row] < names)
            {
                seen[layer->split[_way][row]] = true;
            }
        }
    }

    return seen;
}

/**
 * @brief How many panels are side by side, where they go on in the next row.
 *
 * @param[in] _options  how large the chart is, and how many it says.
 * @param[in] _count    how many panels there are.
 * @return it.
 */
static
uint32_t
d_internal_chart_wrap(
    const struct dj_chart_options* _options,
    uint32_t                       _count
)
{
    uint32_t best  = 1u;
    double   least = HUGE_VAL;

    if (_options->wrap > 0u)
    {
        return (_options->wrap < _count) ? _options->wrap : _count;
    }

    // the number that leaves each nearest to a third wider than it is high
    for (uint32_t wide = 1u; wide <= _count; ++wide)
    {
        const double high  = ceil((double)_count / (double)wide);
        const double shape =
            (_options->width / (double)wide) / (_options->height / high);
        const double off   =
            fabs(log(fmax(1e-6,
                          shape) / 1.35)) +
            ((((double)wide * high) - (double)_count) * 0.05);

        best  = (off < least) ? wide : best;
        least = fmin(least,
                     off);
    }

    return best;
}

/**
 * @brief What a panel is called: what is across, and what is down.
 *
 * @param[in,out] _laid   what is found.
 * @param[in]     _split  which name each way; D_CHART_NO_NAME for none.
 * @return it; "" for a chart of one, or without memory.
 */
static
const char*
d_internal_chart_panel_title(
    struct dj_chart_laid* _laid,
    const uint32_t        _split[2]
)
{
    const char* const across =
        (_split[0] != D_CHART_NO_NAME) ? d_text_intern_text(_laid->splits[0],
                                                            _split[0]) : "";
    const char* const down   =
        (_split[1] != D_CHART_NO_NAME) ? d_text_intern_text(_laid->splits[1],
                                                            _split[1]) : "";
    char              title[D_CHART_WORD];

    (void)snprintf(title,
                   sizeof(title),
                   "%.200s%s%.200s",
                   across,
                   ( (across[0] != 0) &&
                     (down[0] != 0) ) ? ", " : "",
                   down);

    return d_internal_chart_word(_laid,
                                 title);
}

/*
d_internal_chart_word
  Once each.
*/
const char*
d_internal_chart_word(
    struct dj_chart_laid* _laid,
    const char*           _word
)
{
    const uint32_t word = d_text_intern_add(_laid->words,
                                            _word,
                                            strlen(_word));

    if (word == D_TEXT_INTERN_NONE)
    {
        _laid->lost = true;

        return "";
    }

    return d_text_intern_text(_laid->words,
                              word);
}

/**
 * @brief Makes the panels: one for each name, or for each across by each down.
 *
 * @param[in]     _chart  the chart.
 * @param[in,out] _laid   what is found.
 * @param[in,out] _fault  receives why, where it could not be done; may be NULL.
 * @return true, or false where there are too many, or without memory.
 */
static
bool
d_internal_chart_panels_make(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid,
    struct dj_chart_fault* _fault
)
{
    const char* const by[2]    = { _chart->columns, _chart->rows };
    bool*             seen[2]  = { NULL, NULL };
    uint32_t          names[2] = { 1u, 1u };
    uint32_t          count[2] = { 1u, 1u };
    uint32_t          next     = 0u;

    for (uint32_t way = 0u; way < 2u; ++way)
    {
        if (!by[way])
        {
            continue;
        }

        seen[way]  = d_internal_chart_seen(_laid,
                                           way);
        names[way] = (uint32_t)d_text_intern_count(_laid->splits[way]);
        count[way] = 0u;

        for (uint32_t name = 0u; ( (seen[way]) &&
                                   (name < names[way]) ); ++name)
        {
            count[way] += (seen[way][name]) ? 1u : 0u;
        }
    }

    const double all   = (double)count[0] * (double)count[1];
    const bool   many  = (all > (double)PANELS_MOST);
    const bool   known = ( ( (!by[0]) ||
                             (seen[0]) ) &&
                           ( (!by[1]) ||
                             (seen[1]) ) );

    _laid->panels = (many) ? NULL : (struct dj_internal_chart_panel*)calloc(
        (size_t)all + 1u,
        sizeof(struct dj_internal_chart_panel));

    if ( (_laid->panels) &&
         (known) )
    {
        _laid->grid[0]     = (by[1]) ? count[0] : d_internal_chart_wrap(
                                                      &_chart->options,
                                                      count[0]);
        _laid->grid[0]     = (_laid->grid[0] > 0u) ? _laid->grid[0] : 1u;
        _laid->panel_count = (uint32_t)all;
        _laid->grid[1]     =
            (_laid->panel_count + _laid->grid[0] - 1u) / _laid->grid[0];
    }

    for (uint32_t down = 0u; ( (_laid->panel_count > 0u) &&
                               (down < names[1]) ); ++down)
    {
        for (uint32_t across = 0u; across < names[0]; ++across)
        {
            struct dj_internal_chart_panel* panel = &_laid->panels[next];

            if ( ( (seen[0]) &&
                   (!seen[0][across]) ) ||
                 ( (seen[1]) &&
                   (!seen[1][down]) ) )
            {
                continue;
            }

            panel->split[0] = (by[0]) ? across : D_CHART_NO_NAME;
            panel->split[1] = (by[1]) ? down : D_CHART_NO_NAME;
            panel->at[0]    = next % _laid->grid[0];
            panel->at[1]    = next / _laid->grid[0];
            panel->title    = d_internal_chart_panel_title(_laid,
                                                           panel->split);
            ++next;
        }
    }

    free(seen[0]);
    free(seen[1]);

    if (many)
    {
        return d_chart_fault_say(_fault,
                                 D_CHART_FAULT_ASK,
                                 "%.0f panels are more than can be looked at",
                                 all);
    }

    return ( ( (_laid->panels != NULL)  &&
               (known)                  &&
               (!_laid->lost) ) ||
             (d_chart_fault_memory(_fault)) );
}

/**
 * @brief Finds which name it is that a channel has in every row.
 *
 * @param[in,out] _names  the names.
 * @param[in,out] _bound  what the channel is.
 * @return false without memory.
 */
static
bool
d_internal_chart_scale_same(
    struct dj_text_intern* _names,
    struct dj_chart_bound* _bound
)
{
    uint32_t code = 0u;

    if (_bound->kind == D_CHART_BIND_TEXT)
    {
        code = d_text_intern_add(_names,
                                 _bound->text,
                                 strlen(_bound->text));
    }
    else if (_bound->kind == D_CHART_BIND_NUMBER)
    {
        code = d_internal_chart_name_number(_names,
                                            _bound->number,
                                            false);
    }
    else
    {
        return true;
    }

    _bound->number = (double)code;

    return (code != D_TEXT_INTERN_NONE);
}

/**
 * @brief Finds what is on a scale: names, times or numbers; and of names, which
 *        each row has.
 *
 * @param[in,out] _laid   what is found.
 * @param[in]     _at     which scale.
 * @param[in,out] _fault  receives why, where it could not be done; may be NULL.
 * @return true, or false without memory.
 */
static
bool
d_internal_chart_scale_type(
    struct dj_chart_laid*  _laid,
    enum dj_chart_scale_at _at,
    struct dj_chart_fault* _fault
)
{
    struct dj_chart_scale*         scale   = &_laid->scales[_at];
    const size_t                   count   =
        (size_t)_laid->layer_count * D_CHART_CHANNELS;
    const struct dj_chart_column** columns =
        (const struct dj_chart_column**)calloc(count + 1u,
                                               sizeof(struct dj_chart_column*));
    uint32_t*                      rows    =
        (uint32_t*)calloc(count + 1u,
                          sizeof(uint32_t));
    uint32_t**                     out     = (uint32_t**)calloc(
                                                             count + 1u,
                                                             sizeof(uint32_t*));
    bool                           named   =
        ( (scale->measure == d_chart_named())  ||
          (_at == D_CHART_SCALE_SHAPE)         ||
          (_at == D_CHART_SCALE_BESIDE) );
    bool                           some    = false;
    bool                           made    = ( (columns)  &&
                                               (rows)     &&
                                               (out) );

    for (size_t each = 0u; ( (made) &&
                             (each < count) ); ++each)
    {
        const struct dj_internal_chart_rows* layer   =
            &_laid->layers[each / D_CHART_CHANNELS];
        const uint32_t                       channel =
            (uint32_t)(each % D_CHART_CHANNELS);
        const struct dj_chart_bound*         bound   = &layer->bound[channel];

        if ( (d_chart_channel_scale((enum dj_chart_channel)channel) != _at)  ||
             (bound->kind == D_CHART_BIND_NONE)                              ||
             (bound->kind == D_CHART_BIND_COLOR) )
        {
            continue;
        }

        some          = true;
        columns[each] = bound->column;
        rows[each]    = layer->frame->rows;
        named         = ( (named)                             ||
                          (bound->kind == D_CHART_BIND_TEXT)  ||
                          ( (bound->column) &&
                            (bound->column->type == D_CHART_NAME) ) );
        scale->type   =
            ( (bound->column) &&
              (bound->column->type == D_CHART_TIME) )
            ? D_CHART_TIME
            : scale->type;
    }

    if ( (made)  &&
         (some)  &&
         (named) )
    {
        scale->type    = D_CHART_NAME;
        scale->measure = NULL;
        made           = d_internal_chart_name_all(&_laid->names[_at],
                                                   columns,
                                                   rows,
                                                   (uint32_t)count,
                                                   out);
    }

    for (size_t each = 0u; ( (out) &&
                             (each < count) ); ++each)
    {
        struct dj_internal_chart_rows* layer   =
            &_laid->layers[each / D_CHART_CHANNELS];
        const uint32_t                 channel =
            (uint32_t)(each % D_CHART_CHANNELS);
        const bool                     on      =
            (d_chart_channel_scale((enum dj_chart_channel)channel) == _at);
        struct dj_chart_bound*         bound   = &layer->bound[channel];

        if (out[each])
        {
            layer->places[channel] = out[each];
            bound->places          = out[each];
        }
        else if ( (on)    &&
                  (made)  &&
                  (some)  &&
                  (named) )
        {
            made = d_internal_chart_scale_same(_laid->names[_at],
                                               bound);
        }
    }

    scale->names = _laid->names[_at];
    scale->count = (uint32_t)d_text_intern_count(_laid->names[_at]);
    free(columns);
    free(rows);
    free(out);

    return ( (made) ||
             (d_chart_fault_memory(_fault)) );
}

/*
d_internal_chart_pen
  The scales are those of the chart.
*/
struct dj_chart_pen
d_internal_chart_pen(
    const struct dj_chart*      _chart,
    const struct dj_chart_laid* _laid,
    uint32_t                    _layer
)
{
    const struct dj_internal_chart_rows* layer = &_laid->layers[_layer];
    struct dj_chart_pen                  pen;

    pen.scene  = NULL;
    pen.look   = &_chart->options.look;
    pen.space  = &_laid->space;
    pen.plot   = d_rect2d_make(0.0,
                               0.0,
                               1.0,
                               1.0);
    pen.frame  = layer->frame;
    pen.bound  = layer->bound;
    pen.used   = fmax(0.0,
                      fmin(1.0,
                           _chart->options.used));
    pen.gap[0] = 0.0;
    pen.gap[1] = 0.0;
    pen.amount = layer->amount;
    pen.first  = layer->first;
    pen.labels = NULL;

    for (uint32_t at = 0u; at < D_CHART_SCALES; ++at)
    {
        pen.scales[at] = &_laid->scales[at];
    }

    return pen;
}

/**
 * @brief Finds which way the things of a layer stand along: up, where y is a
 *        number with no other end; and else to the right, where x is.
 *
 * @param[in]     _chart  the chart.
 * @param[in,out] _laid   what is found.
 * @param[in]     _layer  which layer.
 */
static
void
d_internal_chart_amount(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid,
    uint32_t               _layer
)
{
    const struct dj_chart_pen pen = d_internal_chart_pen(_chart,
                                                         _laid,
                                                         _layer);
    const bool                x   =
        ( (d_chart_pen_lies(&pen,
                            D_CHART_WAY_X) == D_CHART_LIES_AT) &&
          (_laid->scales[D_CHART_SCALE_X].type == D_CHART_NUMBER) );
    const bool                y   =
        ( (d_chart_pen_lies(&pen,
                            D_CHART_WAY_Y) == D_CHART_LIES_AT) &&
          (_laid->scales[D_CHART_SCALE_Y].type == D_CHART_NUMBER) );

    // beside what has two ends only a bar stands: a line is at the one, and
    // goes from end to end of the other
    const struct dj_chart_mark* mark = &_chart->layers[_layer]->mark;
    const bool                  bar  =
        ( (d_chart_pen_lies(&pen,
                            D_CHART_WAY_Y) != D_CHART_LIES_SPAN) ||
          ( (mark->stands) &&
            (mark->fills) ) );

    _laid->layers[_layer].amount = (y) ? 1 : ( (x) &&
                                               (bar) ) ? 0 : -1;

    return;
}

/**
 * @brief Finds the two places along a way that are nearest one another, for how
 *        much room each has.
 *
 * @param[in]     _chart  the chart.
 * @param[in,out] _laid   what is found.
 * @param[in]     _layer  which layer.
 * @param[in]     _way    which way.
 * @param[in,out] _fault  receives why, where it could not be done; may be NULL.
 * @return true, or false without memory.
 */
static
bool
d_internal_chart_nearest(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid,
    uint32_t               _layer,
    enum dj_chart_way      _way,
    struct dj_chart_fault* _fault
)
{
    struct dj_internal_chart_rows* layer   = &_laid->layers[_layer];
    const struct dj_chart_mark*    mark    = &_chart->layers[_layer]->mark;
    const struct dj_chart_pen      pen     = d_internal_chart_pen(_chart,
                                                                  _laid,
                                                                  _layer);
    const enum dj_chart_channel    channel =
        (_way == D_CHART_WAY_X) ? D_CHART_X : D_CHART_Y;
    const struct dj_chart_scale*   scale   =
        pen.scales[(_way == D_CHART_WAY_X) ? D_CHART_SCALE_X : D_CHART_SCALE_Y];
    const bool                     out     = (layer->amount == (int)_way);
    // a thin mark is at one place along the way that is an amount, and a cell
    // has room about it both ways
    const bool roomy = (mark->fills) ? ( (!mark->thin) ||
                                         (!out) ) : ( (d_chart_pen_has(
                                                           &pen,
                                                           D_CHART_BESIDE)) &&
                                                      (!out) );
    double*    places;
    uint32_t   count = 0u;
    double     least = HUGE_VAL;

    layer->nearest[_way][0] = d_chart_missing();
    layer->nearest[_way][1] = d_chart_missing();

    if ( (d_chart_pen_lies(&pen,
                           _way) != D_CHART_LIES_AT)  ||
         (d_chart_pen_stands(mark,
                             &pen,
                             _way))                   ||
         (!roomy) )
    {
        return true;
    }

    places =
        (double*)malloc(((size_t)layer->frame->rows + 1u) * sizeof(double));

    if (!places)
    {
        return d_chart_fault_memory(_fault);
    }

    for (uint32_t row = 0u; row < layer->frame->rows; ++row)
    {
        const double value = d_chart_pen_value(&pen,
                                               channel,
                                               row);

        if (d_chart_scale_holds(scale,
                                value))
        {
            places[count++] = d_chart_scale_bend(scale,
                                                 value);
        }
    }

    qsort(places,
          count,
          sizeof(double),
          &d_internal_chart_first);

    for (uint32_t at = 0u; at < count; ++at)
    {
        const double apart =
            (at > 0u) ? (places[at] - places[at - 1u]) : HUGE_VAL;

        if ( (at == 0u) ||
             ( (apart > 0.0) &&
               (apart < least) ) )
        {
            least                   = apart;
            layer->nearest[_way][0] = places[(at > 0u) ? (at - 1u) : 0u];
            layer->nearest[_way][1] = places[at];
        }
    }

    free(places);

    return true;
}

/**
 * @brief Puts the rows of each run in the order a line goes through them.
 *
 * @param[in]     _chart  the chart.
 * @param[in,out] _laid   what is found.
 * @param[in]     _layer  which layer.
 * @param[in,out] _fault  receives why, where it could not be done; may be NULL.
 * @return true, or false without memory.
 */
static
bool
d_internal_chart_runs_order(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid,
    uint32_t               _layer,
    struct dj_chart_fault* _fault
)
{
    struct dj_internal_chart_rows* layer = &_laid->layers[_layer];
    const uint32_t                 rows  = layer->frame->rows;
    const struct dj_chart_pen      pen   = d_internal_chart_pen(_chart,
                                                                _laid,
                                                                _layer);
    const enum dj_chart_channel    along =
        (d_chart_pen_has(&pen,
                         D_CHART_ORDER))
        ? D_CHART_ORDER
        : (d_chart_pen_out(&pen) == D_CHART_WAY_X)
        ? D_CHART_Y
        : D_CHART_X;
    struct dj_chart_frame          order;
    uint32_t*                      spare =
        (uint32_t*)malloc(((size_t)rows + 1u) * sizeof(uint32_t));
    double*                        numbers;

    d_chart_frame_init(&order);
    numbers = d_chart_frame_numbers(&order,
                                    "order",
                                    D_CHART_NUMBER,
                                    rows);

    for (uint32_t row = 0u; ( (numbers) &&
                              (row < rows) ); ++row)
    {
        numbers[row] = d_chart_pen_value(&pen,
                                         along,
                                         row);
    }

    for (uint32_t run = 0u; ( (numbers)  &&
                              (spare)    &&
                              (run < layer->runs.count) ); ++run)
    {
        d_chart_rows_sort(&order.columns[0],
                          false,
                          d_chart_groups_size(&layer->runs,
                                              run),
                          &layer->runs.rows[layer->runs.starts[run]],
                          spare);
    }

    const bool made = ( (numbers) &&
                        (spare) );

    d_chart_frame_release(&order);
    free(spare);

    return ( (made) ||
             (d_chart_fault_memory(_fault)) );
}

/**
 * @brief Finds which rows of a layer are drawn together, and in what order.
 *
 * @param[in]     _chart  the chart.
 * @param[in,out] _laid   what is found.
 * @param[in]     _layer  which layer.
 * @param[in,out] _fault  receives why, where it could not be done; may be NULL.
 * @return true, or false without memory.
 */
static
bool
d_internal_chart_runs(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid,
    uint32_t               _layer,
    struct dj_chart_fault* _fault
)
{
    static const char* const           KEYS[6] =
        { "across", "down", "colour", "shape", "beside", "group" };
    static const enum dj_chart_channel OF[6] =
        { D_CHART_OWN, D_CHART_OWN, D_CHART_COLOR, D_CHART_SHAPE,
          D_CHART_BESIDE, D_CHART_GROUP };
    struct dj_internal_chart_rows*     layer   = &_laid->layers[_layer];
    const uint32_t                     rows    = layer->frame->rows;
    const uint32_t                     used    =
        (_chart->layers[_layer]->mark.joins) ? 6u : 2u;
    struct dj_chart_frame              keys;
    bool                               made    = true;

    d_chart_frame_init(&keys);

    for (uint32_t key = 0u; ( (made) &&
                              (key < used) ); ++key)
    {
        double*                       numbers = d_chart_frame_numbers(
                                                    &keys,
                                                    KEYS[key],
                                                    D_CHART_NUMBER,
                                                    rows);
        const uint32_t*               codes   =
            (key < 2u) ? layer->split[key] : layer->places[OF[key]];
        const struct dj_chart_column* column  =
            (OF[key] == D_CHART_GROUP)
            ? layer->bound[D_CHART_GROUP].column
            : NULL;

        made = (numbers != NULL);

        for (uint32_t row = 0u; ( (made) &&
                                  (row < rows) ); ++row)
        {
            numbers[row] =
                (column) ? d_chart_column_value(column,
                                                row) : ( (codes) &&
                                                         (codes[row] !=
                                                          D_CHART_NO_NAME) )
                ? (double)codes[row]
                : d_chart_missing();
        }
    }

    made = ( ( (made) ||
               (d_chart_fault_memory(_fault)) ) &&
             (d_chart_groups_make(&layer->runs,
                                  &keys,
                                  KEYS,
                                  used,
                                  _fault)) );
    d_chart_frame_release(&keys);

    return ( (made) &&
             ( (used == 2u) ||
               (d_internal_chart_runs_order(_chart,
                                            _laid,
                                            _layer,
                                            _fault)) ) );
}

/*
d_internal_chart_in
  A layer that is not parted a way is in every panel along it.
*/
bool
d_internal_chart_in(
    const struct dj_internal_chart_rows*  _layer,
    uint32_t                              _row,
    const struct dj_internal_chart_panel* _panel
)
{
    return ( ( (!_layer->split[0]) ||
               (_layer->split[0][_row] == _panel->split[0]) ) &&
             ( (!_layer->split[1]) ||
               (_layer->split[1][_row] == _panel->split[1]) ) );
}

/**
 * @brief Shows a scale of x or y what a layer has on it.
 *
 * @param[in]     _chart  the chart.
 * @param[in]     _laid   what is found.
 * @param[in]     _layer  which layer.
 * @param[in]     _way    which way.
 * @param[in]     _panel  the panel whose rows alone are on it; NULL for all of
 *                        them.
 * @param[in,out] _scale  the scale.
 */
static
void
d_internal_chart_take(
    const struct dj_chart*                _chart,
    const struct dj_chart_laid*           _laid,
    uint32_t                              _layer,
    enum dj_chart_way                     _way,
    const struct dj_internal_chart_panel* _panel,
    struct dj_chart_scale*                _scale
)
{
    const struct dj_internal_chart_rows* layer = &_laid->layers[_layer];
    const struct dj_chart_mark*          mark  = &_chart->layers[_layer]->mark;
    const struct dj_chart_pen            pen   = d_internal_chart_pen(_chart,
                                                                      _laid,
                                                                      _layer);
    const uint32_t                       one   =
        (_way == D_CHART_WAY_X) ? (uint32_t)D_CHART_X : (uint32_t)D_CHART_Y;
    const double                         half  =
        (layer->nearest[_way][1] - layer->nearest[_way][0]) / 2.0;
    bool                                 any   = false;

    for (uint32_t row = 0u; row < layer->frame->rows; ++row)
    {
        if ( (_panel) &&
             (!d_internal_chart_in(layer,
                                   row,
                                   _panel)) )
        {
            continue;
        }

        any = true;

        for (uint32_t end = 0u; end < 2u; ++end)
        {
            const double value = d_chart_pen_value(
                                     &pen,
                                     (enum dj_chart_channel)(one + end),
                                     row);

            d_chart_scale_take(_scale,
                               value);

            // a box about a place is on it as a whole
            if ( (end == 0u)   &&
                 (half > 0.0)  &&
                 (d_chart_scale_holds(_scale,
                                      value)) )
            {
                const bool whole = _scale->whole;

                d_chart_scale_take(_scale,
                                   d_chart_scale_unbend(_scale,
                                                        d_chart_scale_bend(
                                                            _scale,
                                                            value) - half));
                d_chart_scale_take(_scale,
                                   d_chart_scale_unbend(_scale,
                                                        d_chart_scale_bend(
                                                            _scale,
                                                            value) + half));
                _scale->whole = whole;
            }
        }
    }

    if ( (any) &&
         (d_chart_pen_stands(mark,
                             &pen,
                             _way)) )
    {
        d_chart_scale_take(_scale,
                           0.0);
    }

    return;
}

/**
 * @brief Gives a room to each name that is in a row, in the order they have.
 *
 * @param[in]     _laid   what is found.
 * @param[in]     _one    the one channel that is on the scale.
 * @param[in]     _two    the other, or the same.
 * @param[in]     _panel  the panel whose rows alone are on it; NULL for all of
 *                        them.
 * @param[in,out] _scale  the scale.
 * @param[out]    _out    receives both rows of them, which are freed by whoever
 *                        asked.
 * @return false without memory.
 */
static
bool
d_internal_chart_rooms(
    const struct dj_chart_laid*           _laid,
    uint32_t                              _one,
    uint32_t                              _two,
    const struct dj_internal_chart_panel* _panel,
    struct dj_chart_scale*                _scale,
    uint32_t*                             _out[2]
)
{
    const uint32_t names = (uint32_t)d_text_intern_count(_scale->names);
    uint32_t*      rooms =
        (uint32_t*)malloc(((size_t)names + 1u) * sizeof(uint32_t));
    uint32_t*      order =
        (uint32_t*)malloc(((size_t)names + 1u) * sizeof(uint32_t));
    uint32_t       count = 0u;

    _out[0] = rooms;
    _out[1] = order;

    if ( (!rooms) ||
         (!order) )
    {
        return false;
    }

    for (uint32_t name = 0u; name < names; ++name)
    {
        rooms[name] = (_scale->all) ? 0u : D_CHART_NO_NAME;
    }

    for (uint32_t at = 0u; at < (_laid->layer_count * 2u); ++at)
    {
        const struct dj_internal_chart_rows* layer   = &_laid->layers[at / 2u];
        const uint32_t                       channel =
            ((at % 2u) == 0u) ? _one : _two;
        const struct dj_chart_bound*         bound   = &layer->bound[channel];

        if ( (bound->kind == D_CHART_BIND_TEXT) ||
             (bound->kind == D_CHART_BIND_NUMBER) )
        {
            rooms[(uint32_t)bound->number] = 0u;
        }

        for (uint32_t row = 0u; ( (bound->places) &&
                                  (row < layer->frame->rows) ); ++row)
        {
            if ( (bound->places[row] != D_CHART_NO_NAME) &&
                 ( (!_panel) ||
                   (d_internal_chart_in(layer,
                                        row,
                                        _panel)) ) )
            {
                rooms[bound->places[row]] = 0u;
            }
        }
    }

    for (uint32_t name = 0u; name < names; ++name)
    {
        if (rooms[name] != D_CHART_NO_NAME)
        {
            order[count] = name;
            rooms[name]  = count++;
        }
    }

    _scale->rooms = rooms;
    _scale->order = order;
    _scale->count = count;

    return true;
}

/**
 * @brief Whether a way ends at a tick, a little past what is on it: one that
 *        things stand along, or are at places of. One that they are side by
 *        side along ends where they do; and words that are on other things go
 *        by those.
 *
 * @param[in] _chart  the chart.
 * @param[in] _laid   what is found.
 * @param[in] _way    which.
 * @return true for one that ends at a tick.
 */
static
bool
d_internal_chart_rounds(
    const struct dj_chart*      _chart,
    const struct dj_chart_laid* _laid,
    enum dj_chart_way           _way
)
{
    bool ends  = false;
    bool words = true;

    for (uint32_t at = 0u; at < _laid->layer_count; ++at)
    {
        words = ( (words) &&
                  (_chart->layers[at]->mark.spills) );
    }

    for (uint32_t at = 0u; at < _laid->layer_count; ++at)
    {
        const struct dj_chart_mark* mark   = &_chart->layers[at]->mark;
        const struct dj_chart_pen   pen    = d_internal_chart_pen(_chart,
                                                                  _laid,
                                                                  at);
        const enum dj_chart_lies    lies   = d_chart_pen_lies(&pen,
                                                              _way);
        const enum dj_chart_lies    other  = d_chart_pen_lies(
            &pen,
            (_way == D_CHART_WAY_X) ? D_CHART_WAY_Y : D_CHART_WAY_X);
        const bool                  out    =
            (_laid->layers[at].amount == (int)_way);
        const bool                  beside = ( ( (mark->joins) ||
                                                 (mark->fills) ) &&
                                               ( (!out) ||
                                                 ( (mark->fills)    &&
                                                   (!mark->stands)  &&
                                                   (!mark->thin) ) ) );

        if ( (mark->spills) &&
             (!words) )
        {
            continue;
        }

        if ( ( (lies == D_CHART_LIES_AT)  &&
               (out)                      &&
               (!beside) ) ||
             ( (lies == D_CHART_LIES_SPAN)   &&
               (other != D_CHART_LIES_SPAN)  &&
               (_laid->layers[at].amount < 0) ) )
        {
            return true;
        }

        ends = ( (ends)        ||
                 ( (lies == D_CHART_LIES_AT) &&
                   (beside) )  ||
                 (lies == D_CHART_LIES_SPAN) );
    }

    return (!ends);
}

/**
 * @brief Finds what is on the scales of x and y in every panel.
 *
 * @param[in]     _chart  the chart.
 * @param[in,out] _laid   what is found.
 * @param[in,out] _fault  receives why, where it could not be done; may be NULL.
 * @return true, or false without memory.
 */
static
bool
d_internal_chart_scales_xy(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid,
    struct dj_chart_fault* _fault
)
{
    const bool own[2] = { _chart->options.own_x, _chart->options.own_y };

    for (uint32_t at = 0u; at < (_laid->panel_count * 2u); ++at)
    {
        struct dj_internal_chart_panel* panel = &_laid->panels[at / 2u];
        const enum dj_chart_way         way   = (enum dj_chart_way)(at % 2u);
        struct dj_chart_scale*          scale = &panel->scales[way];

        *scale =
            _laid->scales[(way == D_CHART_WAY_X)
                          ? D_CHART_SCALE_X
                          : D_CHART_SCALE_Y];

        if (scale->type == D_CHART_NAME)
        {
            const uint32_t one    =
                (way == D_CHART_WAY_X)
                ? (uint32_t)D_CHART_X
                : (uint32_t)D_CHART_Y;
            uint32_t*      out[2] = { NULL, NULL };
            const bool     made   = d_internal_chart_rooms(
                                        _laid,
                                        one,
                                        one + 1u,
                                        (own[way]) ? panel : NULL,
                                        scale,
                                        out);

            panel->rooms[way] = out[0];
            panel->order[way] = out[1];

            // names are read from the top down
            scale->turned =
                ( (way == D_CHART_WAY_Y) &&
                  (!_laid->space.bends) ) ? (!scale->turned) : scale->turned;

            if (!made)
            {
                return d_chart_fault_memory(_fault);
            }

            continue;
        }

        // round a plot the last ring is where the farthest thing is
        scale->exact = ( (scale->exact)        ||
                         (_laid->space.bends)  ||
                         (!d_internal_chart_rounds(_chart,
                                                   _laid,
                                                   way)) );

        for (uint32_t layer = 0u; layer < _laid->layer_count; ++layer)
        {
            d_internal_chart_take(_chart,
                                  _laid,
                                  layer,
                                  way,
                                  (own[way]) ? panel : NULL,
                                  scale);
        }
    }

    return true;
}

/**
 * @brief Finds what is on the scales that all the panels share.
 *
 * @param[in]     _chart  the chart.
 * @param[in,out] _laid   what is found.
 * @param[in,out] _fault  receives why, where it could not be done; may be NULL.
 * @return true, or false without memory.
 */
static
bool
d_internal_chart_scales_all(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid,
    struct dj_chart_fault* _fault
)
{
    for (uint32_t layer = 0u; layer < _laid->layer_count; ++layer)
    {
        const struct dj_chart_pen pen = d_internal_chart_pen(_chart,
                                                             _laid,
                                                             layer);

        for (uint32_t at = (uint32_t)D_CHART_COLOR;
             at < (uint32_t)D_CHART_TEXT;
             ++at)
        {
            const enum dj_chart_scale_at on    =
                d_chart_channel_scale((enum dj_chart_channel)at);
            struct dj_chart_scale*       scale = &_laid->scales[on];
            const struct dj_chart_bound* bound = &pen.bound[at];
            // a size, a width and an opacity that is said is as it is drawn
            const bool said = ( (bound->kind == D_CHART_BIND_NUMBER) &&
                                (at == (uint32_t)D_CHART_COLOR) );

            for (uint32_t row = 0u; ( (scale->type != D_CHART_NAME)  &&
                                      ( (bound->kind == D_CHART_BIND_COLUMN) ||
                                        (said) )                     &&
                                      (row < pen.frame->rows) ); ++row)
            {
                d_chart_scale_take(scale,
                                   d_chart_pen_value(&pen,
                                                     (enum dj_chart_channel)at,
                                                     row));
            }
        }
    }

    for (uint32_t at = (uint32_t)D_CHART_SCALE_COLOR; at < D_CHART_SCALES; ++at)
    {
        struct dj_chart_scale* scale = &_laid->scales[at];

        if ( (at == (uint32_t)D_CHART_SCALE_BESIDE)  &&
             (scale->type == D_CHART_NAME)           &&
             (!d_internal_chart_rooms(_laid,
                                      (uint32_t)D_CHART_BESIDE,
                                      (uint32_t)D_CHART_BESIDE,
                                      NULL,
                                      scale,
                                      _laid->beside)) )
        {
            return d_chart_fault_memory(_fault);
        }

        d_chart_scale_take(scale,
                           scale->middle);
        d_chart_scale_settle(scale,
                             (scale->ticks > 0u) ? (double)scale->ticks : 4.0);
    }

    return true;
}


//==============================================================================
// 2.  ALL OF IT
//==============================================================================

/**
 * @brief Frees what was found of a layer.
 *
 * @param[in,out] _layer  the layer.
 */
static
void
d_internal_chart_rows_release(
    struct dj_internal_chart_rows* _layer
)
{
    d_chart_frame_release(&_layer->made);
    d_chart_groups_release(&_layer->runs);
    free(_layer->split[0]);
    free(_layer->split[1]);

    for (uint32_t at = 0u; at < D_CHART_CHANNELS; ++at)
    {
        free(_layer->places[at]);
    }

    return;
}

/*
d_internal_chart_forget
  Every row of it.
*/
void
d_internal_chart_forget(
    struct dj_chart_laid* _laid
)
{
    if (!_laid)
    {
        return;
    }

    for (uint32_t at = 0u; ( (_laid->layers) &&
                             (at < _laid->layer_count) ); ++at)
    {
        d_internal_chart_rows_release(&_laid->layers[at]);
    }

    for (uint32_t at = 0u; ( (_laid->panels) &&
                             (at < _laid->panel_count) ); ++at)
    {
        for (uint32_t way = 0u; way < 2u; ++way)
        {
            free(_laid->panels[at].rooms[way]);
            free(_laid->panels[at].order[way]);
            free(_laid->panels[at].ticks[way].values);
            free(_laid->panels[at].ticks[way].parts);
            free(_laid->panels[at].ticks[way].words);
        }
    }

    for (uint32_t at = 0u; at < D_CHART_SCALES; ++at)
    {
        d_text_intern_free(_laid->names[at]);
    }

    free(_laid->beside[0]);
    free(_laid->beside[1]);
    d_text_intern_free(_laid->splits[0]);
    d_text_intern_free(_laid->splits[1]);
    d_text_intern_free(_laid->words);
    free(_laid->layers);
    free(_laid->panels);
    free(_laid);

    return;
}

/**
 * @brief Finds the tables, the columns and the panels of a chart.
 *
 * @param[in]     _chart  the chart.
 * @param[in,out] _laid   what is found.
 * @param[in,out] _fault  receives why, where it could not be done; may be NULL.
 * @return true, or false where something it is told can not be.
 */
static
bool
d_internal_chart_lay_rows(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid,
    struct dj_chart_fault* _fault
)
{
    for (uint32_t at = 0u; at < _laid->layer_count; ++at)
    {
        struct dj_internal_chart_rows* layer = &_laid->layers[at];

        if ( (!d_internal_chart_rows_make(_chart,
                                          _chart->layers[at],
                                          layer,
                                          _fault)) ||
             (!d_internal_chart_rows_bind(_chart->layers[at],
                                          layer,
                                          _fault)) )
        {
            if (_fault)
            {
                _fault->layer = at;
            }

            return false;
        }

        layer->first =
            (at == 0u)
            ? _chart->options.first
            : (_laid->layers[at - 1u].first > 0u)
            ? (_laid->layers[at - 1u].first +
               _laid->layers[at - 1u].frame->rows)
            : 0u;
    }

    return ( ( (!_chart->columns) ||
               (d_internal_chart_split(_laid,
                                       0u,
                                       _chart->columns,
                                       _fault)) )  &&
             ( (!_chart->rows) ||
               (d_internal_chart_split(_laid,
                                       1u,
                                       _chart->rows,
                                       _fault)) )  &&
             (d_internal_chart_panels_make(_chart,
                                           _laid,
                                           _fault)) );
}

/**
 * @brief Puts the first of some names where a round plot begins, where none of
 *        them has a room to stand in: the corners of a radar, and not the bars
 *        of a rose.
 *
 * @param[in]     _chart  the chart.
 * @param[in,out] _laid   what is found.
 */
static
void
d_internal_chart_begin_at(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid
)
{
    const uint32_t               wide  = (uint32_t)_laid->space.wide;
    const struct dj_chart_scale* scale = &_laid->panels[0].scales[wide];

    if ( (!_laid->space.closes)         ||
         (_laid->panel_count == 0u)     ||
         (scale->type != D_CHART_NAME)  ||
         (scale->count == 0u) )
    {
        return;
    }

    for (uint32_t at = 0u; at < _laid->layer_count; ++at)
    {
        if (_chart->layers[at]->mark.fills)
        {
            return;
        }
    }

    _laid->turned       = 0.5 / (double)scale->count;
    _laid->space.begin -= _laid->space.sweep * _laid->turned;

    return;
}

// SCALES
//   constant: what each scale is called.
static const char* const SCALES[D_CHART_SCALES] =
    { "x", "y", "colour", "size", "shape", "opacity", "width", "beside" };

/**
 * @brief Whether the measure that is asked of a scale goes with what is on it:
 *        names have a room each, and no other.
 *
 * @param[in]     _chart  the chart.
 * @param[in]     _laid   what is found.
 * @param[in]     _at     which scale.
 * @param[in,out] _fault  receives why, where it does not; may be NULL.
 * @return true if so.
 */
static
bool
d_internal_chart_scale_goes(
    const struct dj_chart*      _chart,
    const struct dj_chart_laid* _laid,
    enum dj_chart_scale_at      _at,
    struct dj_chart_fault*      _fault
)
{
    const struct dj_chart_measure* asked = _chart->scales[_at].measure;

    return ( (!asked)                                   ||
             (asked == d_chart_named())                 ||
             (_laid->scales[_at].type != D_CHART_NAME)  ||
             (d_chart_fault_say(_fault,
                                D_CHART_FAULT_TYPE,
                                "what is on %s is names, and '%.60s' is a "
                                "measure of numbers",
                                SCALES[_at],
                                (asked->name) ? asked->name : "")) );
}

/**
 * @brief Finds the scales of a chart, and what of each layer stands on them.
 *
 * @param[in]     _chart  the chart.
 * @param[in,out] _laid   what is found.
 * @param[in,out] _fault  receives why, where it could not be done; may be NULL.
 * @return true, or false where a scale can not be what is asked, or without
 *         memory.
 */
static
bool
d_internal_chart_lay_scales(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid,
    struct dj_chart_fault* _fault
)
{
    for (uint32_t at = 0u; at < D_CHART_SCALES; ++at)
    {
        if ( (!d_internal_chart_scale_type(_laid,
                                           (enum dj_chart_scale_at)at,
                                           _fault)) ||
             (!d_internal_chart_scale_goes(_chart,
                                           _laid,
                                           (enum dj_chart_scale_at)at,
                                           _fault)) )
        {
            return false;
        }
    }

    for (uint32_t at = 0u; at < _laid->layer_count; ++at)
    {
        d_internal_chart_amount(_chart,
                                _laid,
                                at);

        if ( (!d_internal_chart_nearest(_chart,
                                        _laid,
                                        at,
                                        D_CHART_WAY_X,
                                        _fault))  ||
             (!d_internal_chart_nearest(_chart,
                                        _laid,
                                        at,
                                        D_CHART_WAY_Y,
                                        _fault))  ||
             (!d_internal_chart_runs(_chart,
                                     _laid,
                                     at,
                                     _fault)) )
        {
            return false;
        }
    }

    if ( (!d_internal_chart_scales_xy(_chart,
                                      _laid,
                                      _fault)) ||
         (!d_internal_chart_scales_all(_chart,
                                       _laid,
                                       _fault)) )
    {
        return false;
    }

    d_internal_chart_begin_at(_chart,
                              _laid);

    return true;
}

/*
d_internal_chart_lay
  The tables, the panels, the scales.
*/
struct dj_chart_laid*
d_internal_chart_lay(
    const struct dj_chart* _chart,
    struct dj_chart_fault* _fault
)
{
    struct dj_chart_laid* laid = (struct dj_chart_laid*)calloc(
        1u,
        sizeof(struct dj_chart_laid));

    if (!laid)
    {
        (void)d_chart_fault_memory(_fault);

        return NULL;
    }

    laid->space       = _chart->options.space;
    laid->words       = d_text_intern_new();
    laid->layers      = (struct dj_internal_chart_rows*)calloc(
        (size_t)_chart->count + 1u,
        sizeof(struct dj_internal_chart_rows));
    laid->layer_count = (laid->layers) ? _chart->count : 0u;

    for (uint32_t at = 0u; at < laid->layer_count; ++at)
    {
        d_chart_frame_init(&laid->layers[at].made);
        d_chart_groups_init(&laid->layers[at].runs);
    }

    for (uint32_t at = 0u; at < D_CHART_SCALES; ++at)
    {
        laid->scales[at] = _chart->scales[at];
    }

    if ( (!laid->words) ||
         (!laid->layers) )
    {
        (void)d_chart_fault_memory(_fault);
        d_internal_chart_forget(laid);

        return NULL;
    }

    if ( (!d_internal_chart_lay_rows(_chart,
                                     laid,
                                     _fault)) ||
         (!d_internal_chart_lay_scales(_chart,
                                       laid,
                                       _fault)) )
    {
        d_internal_chart_forget(laid);

        return NULL;
    }

    return laid;
}

/*
d_internal_chart_row_of
  One layer after another.
*/
bool
d_internal_chart_row_of(
    const struct dj_chart_laid* _laid,
    uint32_t                    _ref,
    uint32_t*                   _layer,
    uint32_t*                   _row
)
{
    for (uint32_t at = 0u; at < _laid->layer_count; ++at)
    {
        const struct dj_internal_chart_rows* layer = &_laid->layers[at];

        if ( (layer->first > 0u)     &&
             (_ref >= layer->first)  &&
             ((_ref - layer->first) < layer->frame->rows) )
        {
            *_layer = at;
            *_row   = _ref - layer->first;

            return true;
        }
    }

    return false;
}

/*
d_internal_chart_rows_of
  As its steps left them.
*/
const struct dj_chart_frame*
d_internal_chart_rows_of(
    const struct dj_chart_laid* _laid,
    uint32_t                    _layer
)
{
    return _laid->layers[_layer].frame;
}

/*
d_internal_chart_panels_of
  One or more.
*/
uint32_t
d_internal_chart_panels_of(
    const struct dj_chart_laid* _laid
)
{
    return _laid->panel_count;
}

/*
d_internal_chart_plot_of
  In the scene.
*/
struct dj_rect2d
d_internal_chart_plot_of(
    const struct dj_chart_laid* _laid,
    uint32_t                    _panel
)
{
    return _laid->panels[_panel].plot;
}

/*
d_internal_chart_place_of
  By the scales, and then the space.
*/
bool
d_internal_chart_place_of(
    const struct dj_chart_laid* _laid,
    struct dj_chart_at          _at,
    struct dj_point2d*          _out
)
{
    const struct dj_internal_chart_panel* panel = &_laid->panels[_at.panel];
    const struct dj_chart_space*          space = &_laid->space;
    const double                          x     = d_chart_scale_share(
                                                      &panel->scales[0],
                                                      _at.x);
    const double                          y     = d_chart_scale_share(
                                                      &panel->scales[1],
                                                      _at.y);

    if ( (!d_chart_is_number(x)) ||
         (!d_chart_is_number(y)) )
    {
        return false;
    }

    *_out = space->place(space,
                         panel->plot,
                         x,
                         y);

    return true;
}

/*
d_internal_chart_at_of
  The first panel that has it.
*/
bool
d_internal_chart_at_of(
    const struct dj_chart_laid* _laid,
    struct dj_point2d           _place,
    struct dj_chart_at*         _out
)
{
    const struct dj_chart_space* space = &_laid->space;

    for (uint32_t at = 0u; ( (space->find) &&
                             (at < _laid->panel_count) ); ++at)
    {
        const struct dj_internal_chart_panel* panel = &_laid->panels[at];
        double                                x     = 0.0;
        double                                y     = 0.0;

        if (space->find(space,
                        panel->plot,
                        _place,
                        &x,
                        &y))
        {
            _out->panel = at;
            _out->x     = d_chart_scale_value(&panel->scales[0],
                                              x);
            _out->y     = d_chart_scale_value(&panel->scales[1],
                                              y);

            return true;
        }
    }

    return false;
}
