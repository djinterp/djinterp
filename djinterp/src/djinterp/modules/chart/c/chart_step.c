/*******************************************************************************
* djinterp [chart]                                                  chart_step.c
*
*   Tables made of tables (chart_step.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/chart/c/chart_step.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/chart/c/chart_step.h"  // its header
// std
#include <math.h>    // HUGE_VAL, fabs, floor, fmax, fmin, sqrt
#include <stdio.h>   // snprintf
#include <stdlib.h>  // calloc, free, malloc, qsort
#include <string.h>  // strcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/modules/chart/c/chart_fault.h"  // d_chart_fault_say
#include "../../../../../inc/djinterp/modules/render/c/bins2d.h"  // d_bins2d_of


//==============================================================================
// 1.  A STEP
//==============================================================================

/*
d_chart_steps_run
  What one makes is the next one's.
*/
bool
d_chart_steps_run(
    const struct dj_chart_step*  _steps,
    uint32_t                     _count,
    const struct dj_chart_frame* _from,
    struct dj_chart_frame*       _out
)
{
    struct dj_chart_frame made;

    if (_count == 0u)
    {
        return d_chart_frame_take(_out,
                                  _from,
                                  NULL,
                                  _from->rows);
    }

    d_chart_frame_init(&made);

    for (uint32_t at = 0u; at < _count; ++at)
    {
        if (!_steps[at].run(&_steps[at],
                            (at == 0u) ? _from : &made,
                            _out))
        {
            d_chart_frame_release(&made);

            return d_chart_frame_undo(_out);
        }

        if ((at + 1u) < _count)
        {
            d_chart_frame_release(&made);
            made = *_out;
            d_chart_frame_init(_out);
        }
    }

    d_chart_frame_release(&made);

    return true;
}


//==============================================================================
// 2.  SOME OF ITS ROWS
//==============================================================================

/**
 * @brief Finishes a step whose table is some rows of the one there is.
 *
 * @param[in,out] _rows   which, which are freed.
 * @param[in]     _count  how many.
 * @param[in]     _from   the table there is.
 * @param[in,out] _out    an empty frame, for the one it makes, and what is
 *                        wrong where it can not.
 * @return true, or false without memory.
 */
static
bool
d_internal_chart_step_take(
    uint32_t*                    _rows,
    uint32_t                     _count,
    const struct dj_chart_frame* _from,
    struct dj_chart_frame*       _out
)
{
    const bool made = d_chart_frame_take(_out,
                                         _from,
                                         _rows,
                                         _count);

    free(_rows);

    return made;
}

/**
 * @brief A row of whole numbers, one for each of a table's.
 *
 * @param[in]     _from   the table there is.
 * @param[in,out] _fault  receives why, where it could not be done; may be NULL.
 * @return it, which is freed by whoever asked; NULL without memory.
 */
static
uint32_t*
d_internal_chart_step_rows(
    const struct dj_chart_frame* _from,
    struct dj_chart_fault*       _fault
)
{
    uint32_t* rows =
        (uint32_t*)malloc(((size_t)_from->rows + 1u) * sizeof(uint32_t));

    if (!rows)
    {
        (void)d_chart_fault_memory(_fault);
    }

    return rows;
}

/**
 * @brief The rows whose number is in a range.
 *
 * @param[in]     _step  what it is told.
 * @param[in]     _from  the table there is.
 * @param[in,out] _out   an empty frame, for the one it makes, and what is wrong
 *                       where it can not.
 * @return true, or false where it could not be.
 */
static
bool
d_internal_chart_within(
    const struct dj_chart_step*  _step,
    const struct dj_chart_frame* _from,
    struct dj_chart_frame*       _out
)
{
    const struct dj_chart_column* of    = d_chart_frame_need(_from,
                                                             _step->of,
                                                             &_out->fault);
    uint32_t*                     rows  = (of) ? d_internal_chart_step_rows(
                                                     _from,
                                                     &_out->fault) : NULL;
    uint32_t                      count = 0u;

    if (!rows)
    {
        return false;
    }

    for (uint32_t row = 0u; row < _from->rows; ++row)
    {
        const double value = d_chart_column_value(of,
                                                  row);

        // an end that is not a number holds nothing back
        if ( (value == value)                &&
             (!(value < _step->numbers[0]))  &&
             (!(value > _step->numbers[1])) )
        {
            rows[count++] = row;
        }
    }

    return d_internal_chart_step_take(rows,
                                      count,
                                      _from,
                                      _out);
}

/*
d_chart_within
  A row that has none is not one of them.
*/
struct dj_chart_step
d_chart_within(
    const char* _of,
    double      _from,
    double      _to
)
{
    struct dj_chart_step step = d_chart_step_of(&d_internal_chart_within);

    step.of         = _of;
    step.numbers[0] = _from;
    step.numbers[1] = _to;

    return step;
}

/**
 * @brief The rows a function says stay.
 *
 * @param[in]     _step  what it is told.
 * @param[in]     _from  the table there is.
 * @param[in,out] _out   an empty frame, for the one it makes, and what is wrong
 *                       where it can not.
 * @return true, or false without memory.
 */
static
bool
d_internal_chart_where(
    const struct dj_chart_step*  _step,
    const struct dj_chart_frame* _from,
    struct dj_chart_frame*       _out
)
{
    uint32_t* rows  = d_internal_chart_step_rows(_from,
                                                 &_out->fault);
    uint32_t  count = 0u;

    if (!rows)
    {
        return false;
    }

    for (uint32_t row = 0u; row < _from->rows; ++row)
    {
        if (_step->picks(_from,
                         row,
                         _step->how))
        {
            rows[count++] = row;
        }
    }

    return d_internal_chart_step_take(rows,
                                      count,
                                      _from,
                                      _out);
}

/*
d_chart_where
  Asked once a row, in their order.
*/
struct dj_chart_step
d_chart_where(
    dj_chart_pick_fn _picks,
    const void*      _how
)
{
    struct dj_chart_step step = d_chart_step_of(&d_internal_chart_where);

    step.picks = _picks;
    step.how   = _how;

    return step;
}

/**
 * @brief The rows in the order of a column.
 *
 * @param[in]     _step  what it is told.
 * @param[in]     _from  the table there is.
 * @param[in,out] _out   an empty frame, for the one it makes, and what is wrong
 *                       where it can not.
 * @return true, or false where it could not be.
 */
static
bool
d_internal_chart_sorted(
    const struct dj_chart_step*  _step,
    const struct dj_chart_frame* _from,
    struct dj_chart_frame*       _out
)
{
    const struct dj_chart_column* of    = d_chart_frame_need(_from,
                                                             _step->of,
                                                             &_out->fault);
    uint32_t*                     rows  = (of) ? d_internal_chart_step_rows(
                                                     _from,
                                                     &_out->fault) : NULL;
    uint32_t*                     spare = (rows) ? d_internal_chart_step_rows(
                                                       _from,
                                                       &_out->fault) : NULL;

    if (!spare)
    {
        free(rows);

        return false;
    }

    for (uint32_t row = 0u; row < _from->rows; ++row)
    {
        rows[row] = row;
    }

    d_chart_rows_sort(of,
                      _step->falling,
                      _from->rows,
                      rows,
                      spare);
    free(spare);

    return d_internal_chart_step_take(rows,
                                      _from->rows,
                                      _from,
                                      _out);
}

/*
d_chart_sorted
  Those that have the same stay as they were.
*/
struct dj_chart_step
d_chart_sorted(
    const char* _of,
    bool        _falling
)
{
    struct dj_chart_step step = d_chart_step_of(&d_internal_chart_sorted);

    step.of      = _of;
    step.falling = _falling;

    return step;
}

/**
 * @brief The names of a column in the order of what another comes to.
 *
 * @param[in]     _step  what it is told.
 * @param[in]     _from  the table there is.
 * @param[in,out] _out   an empty frame, for the one it makes, and what is wrong
 *                       where it can not.
 * @return true, or false where it could not be.
 */
static
bool
d_internal_chart_ranked(
    const struct dj_chart_step*  _step,
    const struct dj_chart_frame* _from,
    struct dj_chart_frame*       _out
)
{
    struct dj_chart_step  sum    = d_chart_step_by(d_chart_summary(_step->of,
                                                                   D_CHART_SUM),
                                                   _step->along);
    struct dj_chart_step  sorted = d_chart_sorted("sum_sum",
                                                  _step->falling);
    struct dj_chart_frame made;
    const char**          names  = NULL;
    uint32_t              count  = 0u;
    bool                  ranked;

    sum.as = "sum";
    d_chart_frame_init(&made);

    struct dj_chart_step steps[2];

    steps[0]    = sum;
    steps[1]    = sorted;
    ranked      = d_chart_steps_run(steps,
                                    2u,
                                    _from,
                                    &made);
    _out->fault = made.fault;
    ranked      = ( (ranked) &&
                    (d_chart_frame_take(_out,
                                        _from,
                                        NULL,
                                        _from->rows)) );
    names       =
        (ranked)
        ? (const char**)malloc(((size_t)made.rows + 1u) * sizeof(const char*))
        : NULL;

    if ( (ranked) &&
         (!names) )
    {
        ranked = d_chart_fault_memory(&_out->fault);
    }

    for (uint32_t row = 0u; ( (ranked) &&
                              (row < made.rows) ); ++row)
    {
        const struct dj_chart_column* column = &made.columns[0];

        if ( (column->type == D_CHART_NAME) &&
             (column->codes[row] != D_CHART_NO_NAME) )
        {
            names[count++] = d_chart_column_name(column,
                                                 column->codes[row]);
        }
    }

    ranked = ( (ranked) &&
               (d_chart_frame_order(_out,
                                    _step->along,
                                    names,
                                    count)) );
    free(names);
    d_chart_frame_release(&made);

    return ranked;
}

/*
d_chart_ranked
  The rows stay where they are: it is the names that have an order.
*/
struct dj_chart_step
d_chart_ranked(
    const char* _names,
    const char* _of,
    bool        _falling
)
{
    struct dj_chart_step step = d_chart_step_of(&d_internal_chart_ranked);

    step.along   = _names;
    step.of      = _of;
    step.falling = _falling;

    return step;
}


//==============================================================================
// 3.  WHAT THEY COME TO
//==============================================================================

// CALLED, KINDS, SUFFIXES
//   constants: the room for what a column is called; how many things there are
// to find; and what each is called, by its bit.
#define CALLED 256u
#define KINDS  13u
static const char* const SUFFIXES[KINDS] =
    { "count", "sum", "mean", "spread", "least", "low", "middle", "high",
      "most", "near_least", "near_most", "first", "last" };

/**
 * @brief Which of two numbers is less, for qsort.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return below 0, 0 or above 0.
 */
static
int
d_internal_chart_less(
    const void* _a,
    const void* _b
)
{
    const double a = *(const double*)_a;
    const double b = *(const double*)_b;

    return (a > b) - (a < b);
}

/**
 * @brief The number that a part of some are below.
 *
 * @param[in] _sorted  the numbers, from the least.
 * @param[in] _count   how many, one or more.
 * @param[in] _part    the part.
 * @return it, between two of them where it falls there.
 */
static
double
d_internal_chart_part(
    const double* _sorted,
    uint32_t      _count,
    double        _part
)
{
    const double   at    = (double)(_count - 1u) * _part;
    const uint32_t below = (uint32_t)at;
    const uint32_t above = ((below + 1u) < _count) ? (below + 1u) : below;

    return _sorted[below] +
           ((_sorted[above] - _sorted[below]) * (at - (double)below));
}

/**
 * @brief Finds everything there is to find of some numbers.
 *
 * @param[in,out] _numbers  the numbers, which it may sort.
 * @param[in]     _count    how many.
 * @param[in]     _kinds    which of them are wanted.
 * @param[out]    _out      receives them, by their bits.
 */
static
void
d_internal_chart_find(
    double*  _numbers,
    uint32_t _count,
    uint32_t _kinds,
    double   _out[KINDS]
)
{
    double sum    = 0.0;
    double square = 0.0;

    for (uint32_t at = 0u; at < KINDS; ++at)
    {
        _out[at] = d_chart_missing();
    }

    _out[0] = (double)_count;
    _out[1] = 0.0;

    if (_count == 0u)
    {
        return;
    }

    _out[11] = _numbers[0];
    _out[12] = _numbers[_count - 1u];

    for (uint32_t at = 0u; at < _count; ++at)
    {
        sum += _numbers[at];
    }

    const double mean = sum / (double)_count;

    for (uint32_t at = 0u; at < _count; ++at)
    {
        square += (_numbers[at] - mean) * (_numbers[at] - mean);
    }

    _out[1] = sum;
    _out[2] = mean;
    _out[3] =
        (_count > 1u)
        ? sqrt(square / (double)(_count - 1u))
        : d_chart_missing();

    if ((_kinds & (uint32_t)(D_CHART_LEAST | D_CHART_MOST | D_CHART_BOX)) == 0u)
    {
        return;
    }

    qsort(_numbers,
          _count,
          sizeof(double),
          &d_internal_chart_less);
    _out[4] = _numbers[0];
    _out[5] = d_internal_chart_part(_numbers,
                                    _count,
                                    0.25);
    _out[6] = d_internal_chart_part(_numbers,
                                    _count,
                                    0.5);
    _out[7] = d_internal_chart_part(_numbers,
                                    _count,
                                    0.75);
    _out[8] = _numbers[_count - 1u];

    const double away  = (_out[7] - _out[5]) * 1.5;
    uint32_t     first = 0u;
    uint32_t     last  = _count - 1u;

    while (_numbers[first] < (_out[5] - away))
    {
        ++first;
    }

    while (_numbers[last] > (_out[7] + away))
    {
        --last;
    }

    _out[9]  = _numbers[first];
    _out[10] = _numbers[last];

    return;
}

/**
 * @brief What a step calls a column that it makes.
 *
 * @param[in]  _step    what the step is told.
 * @param[in]  _suffix  what the column is of it.
 * @param[out] _out     receives it.
 * @return it, which is _out.
 */
static
const char*
d_internal_chart_called(
    const struct dj_chart_step* _step,
    const char*                 _suffix,
    char                        _out[CALLED]
)
{
    const char* of = (_step->as) ? _step->as : _step->of;

    if (of)
    {
        (void)snprintf(_out,
                       CALLED,
                       "%.200s_%s",
                       of,
                       _suffix);
    }
    else
    {
        (void)snprintf(_out,
                       CALLED,
                       "%s",
                       _suffix);
    }

    return _out;
}

/**
 * @brief Adds a column to what a step makes, copied row by row.
 *
 * @param[in]     _column  the column.
 * @param[in]     _rows    a row of it for each of what is made; D_CHART_NO_NAME
 *                         for none.
 * @param[in]     _count   how many.
 * @param[in,out] _out     what is made.
 * @return true, or false without memory.
 */
static
bool
d_internal_chart_step_copy(
    const struct dj_chart_column* _column,
    const uint32_t*               _rows,
    uint32_t                      _count,
    struct dj_chart_frame*        _out
)
{
    const bool named   = (_column->type == D_CHART_NAME);
    uint32_t*  codes   = (named) ? d_chart_frame_codes(_out,
                                                       _column->name,
                                                       _column,
                                                       _count) : NULL;
    double*    numbers = (named) ? NULL : d_chart_frame_numbers(_out,
                                                                _column->name,
                                                                _column->type,
                                                                _count);

    if ( ( (!codes) &&
           (!numbers) ) ||
         (!d_chart_frame_label(_out,
                               _column->name,
                               _column->label)) )
    {
        return false;
    }

    for (uint32_t row = 0u; row < _count; ++row)
    {
        if (_rows[row] == D_CHART_NO_NAME)
        {
            continue;
        }

        if (named)
        {
            codes[row] = _column->codes[_rows[row]];
        }
        else
        {
            numbers[row] = _column->numbers[_rows[row]];
        }
    }

    return true;
}

/**
 * @brief Adds the columns that a step's rows go together by to what it makes.
 *
 * @param[in]     _step   what it is told.
 * @param[in]     _from   the table there is.
 * @param[in]     _rows   a row of the table for each of what is made;
 *                        D_CHART_NO_NAME for none.
 * @param[in]     _count  how many.
 * @param[in,out] _out    what is made.
 * @return true, or false without memory.
 */
static
bool
d_internal_chart_step_by(
    const struct dj_chart_step*  _step,
    const struct dj_chart_frame* _from,
    const uint32_t*              _rows,
    uint32_t                     _count,
    struct dj_chart_frame*       _out
)
{
    for (uint32_t at = 0u; at < _step->by_count; ++at)
    {
        if (!d_internal_chart_step_copy(d_chart_frame_find(_from,
                                                           _step->by[at]),
                                        _rows,
                                        _count,
                                        _out))
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Adds the columns of a summary, with what was found of each group.
 *
 * @param[in]     _step    what it is told.
 * @param[in]     _of      the column it is about; NULL for the rows.
 * @param[in]     _groups  the groups.
 * @param[in]     _found   what was found of each, KINDS of them.
 * @param[in]     _rows    how many rows what is made has.
 * @param[in,out] _out     what is made.
 * @return true, or false where they could not be.
 */
static
bool
d_internal_chart_summary_out(
    const struct dj_chart_step*   _step,
    const struct dj_chart_column* _of,
    const struct dj_chart_groups* _groups,
    const double*                 _found,
    uint32_t                      _rows,
    struct dj_chart_frame*        _out
)
{
    for (uint32_t kind = 0u; kind < KINDS; ++kind)
    {
        char called[CALLED];

        if ((_step->kind & (1u << kind)) == 0u)
        {
            continue;
        }

        // the mean of some times is a time, and how many there are is not
        const bool timed   = ( (_of)                        &&
                               (_of->type == D_CHART_TIME)  &&
                               (kind != 0u)                 &&
                               (kind != 1u)                 &&
                               (kind != 3u) );
        double*    numbers = d_chart_frame_numbers(
                                 _out,
                                 d_internal_chart_called(_step,
                                                         SUFFIXES[kind],
                                                         called),
                                 (timed) ? D_CHART_TIME : D_CHART_NUMBER,
                                 _rows);

        if ( (!numbers) ||
             ( (_of)         &&
               (kind != 0u)  &&
               (!d_chart_frame_label(_out,
                                     called,
                                     _of->label)) ) )
        {
            return false;
        }

        for (uint32_t row = 0u; row < _rows; ++row)
        {
            numbers[row] =
                _found[((size_t)((_step->keeps)
                                 ? _groups->of[row]
                                 : row) * KINDS) + kind];
        }
    }

    return true;
}

/**
 * @brief Finds what is to be found of every group.
 *
 * @param[in]     _step    what it is told.
 * @param[in]     _of      the column it is about; NULL for the rows.
 * @param[in]     _groups  the groups.
 * @param[in]     _rows    how many rows there are.
 * @param[in,out] _fault   receives why, where it could not be done; may be
 *                         NULL.
 * @return KINDS numbers for each, which are freed by whoever asked; NULL
 *         without memory.
 */
static
double*
d_internal_chart_summary_find(
    const struct dj_chart_step*   _step,
    const struct dj_chart_column* _of,
    const struct dj_chart_groups* _groups,
    uint32_t                      _rows,
    struct dj_chart_fault*        _fault
)
{
    double* numbers = (double*)malloc(((size_t)_rows + 1u) * sizeof(double));
    double* found   =
        (numbers)
        ? (double*)malloc(((size_t)_groups->count + 1u) * KINDS *
                          sizeof(double))
        : NULL;

    if (!found)
    {
        free(numbers);
        (void)d_chart_fault_memory(_fault);

        return NULL;
    }

    for (uint32_t group = 0u; group < _groups->count; ++group)
    {
        const uint32_t* rows  = d_chart_groups_rows(_groups,
                                                    group);
        uint32_t        count = 0u;

        for (uint32_t at = 0u; at < d_chart_groups_size(_groups,
                                                        group); ++at)
        {
            const double value = (_of) ? d_chart_column_value(_of,
                                                              rows[at]) : 0.0;

            if (d_chart_is_number(value))
            {
                numbers[count++] = value;
            }
        }

        d_internal_chart_find(numbers,
                              count,
                              _step->kind,
                              &found[(size_t)group * KINDS]);
    }

    free(numbers);

    return found;
}

/**
 * @brief What the numbers of a column come to, group by group.
 *
 * @param[in]     _step  what it is told.
 * @param[in]     _from  the table there is.
 * @param[in,out] _out   an empty frame, for the one it makes, and what is wrong
 *                       where it can not.
 * @return true, or false where it could not be.
 */
static
bool
d_internal_chart_summary(
    const struct dj_chart_step*  _step,
    const struct dj_chart_frame* _from,
    struct dj_chart_frame*       _out
)
{
    const struct dj_chart_column* of = (_step->of) ? d_chart_frame_need(
                                                         _from,
                                                         _step->of,
                                                         &_out->fault) : NULL;
    struct dj_chart_groups        groups;

    if ( (_step->of) &&
         (!of) )
    {
        return false;
    }

    if ( ((_step->kind & ~(uint32_t)D_CHART_COUNT) != 0u) &&
         ( (!of) ||
           (of->type == D_CHART_NAME) ) )
    {
        return d_chart_fault_say(
            &_out->fault,
            D_CHART_FAULT_TYPE,
            "names are counted, and nothing else: '%.60s' is no column of "
            "numbers",
            (of) ? of->name : "");
    }

    d_chart_groups_init(&groups);

    if (!d_chart_groups_make(&groups,
                             _from,
                             _step->by,
                             _step->by_count,
                             &_out->fault))
    {
        return false;
    }

    double* found = d_internal_chart_summary_find(_step,
                                                  of,
                                                  &groups,
                                                  _from->rows,
                                                  &_out->fault);
    bool    made  = false;

    if ( (found) &&
         (_step->keeps) )
    {
        made = ( (d_chart_frame_take(_out,
                                     _from,
                                     NULL,
                                     _from->rows)) &&
                 (d_internal_chart_summary_out(_step,
                                               of,
                                               &groups,
                                               found,
                                               _from->rows,
                                               _out)) );
    }
    else if (found)
    {
        // the first row of each group has what all of it has
        for (uint32_t group = 0u; group < groups.count; ++group)
        {
            groups.rows[group] = groups.rows[groups.starts[group]];
        }

        made = ( (d_internal_chart_step_by(_step,
                                           _from,
                                           groups.rows,
                                           groups.count,
                                           _out)) &&
                 (d_internal_chart_summary_out(_step,
                                               of,
                                               &groups,
                                               found,
                                               groups.count,
                                               _out)) );
    }

    free(found);
    d_chart_groups_release(&groups);

    return made;
}

/*
d_chart_summary
  One that is missing is not counted. Told which columns they go together by
with d_chart_step_by, and that all rows stay with d_chart_step_keeps.
*/
struct dj_chart_step
d_chart_summary(
    const char* _of,
    uint32_t    _kinds
)
{
    struct dj_chart_step step = d_chart_step_of(&d_internal_chart_summary);

    step.of   = _of;
    step.kind = _kinds;

    return step;
}


//==============================================================================
// 4.  MORE COLUMNS
//==============================================================================

/**
 * @brief A number for each row, by a function.
 *
 * @param[in]     _step  what it is told.
 * @param[in]     _from  the table there is.
 * @param[in,out] _out   an empty frame, for the one it makes, and what is wrong
 *                       where it can not.
 * @return true, or false where it could not be.
 */
static
bool
d_internal_chart_made(
    const struct dj_chart_step*  _step,
    const struct dj_chart_frame* _from,
    struct dj_chart_frame*       _out
)
{
    double* numbers;

    if (!d_chart_frame_take(_out,
                            _from,
                            NULL,
                            _from->rows))
    {
        return false;
    }

    numbers = d_chart_frame_numbers(_out,
                                    _step->as,
                                    D_CHART_NUMBER,
                                    _from->rows);

    for (uint32_t row = 0u; ( (numbers) &&
                              (row < _from->rows) ); ++row)
    {
        numbers[row] = _step->makes(_from,
                                    row,
                                    _step->how);
    }

    return (numbers != NULL);
}

/*
d_chart_made
  Asked once a row, in their order.
*/
struct dj_chart_step
d_chart_made(
    const char*        _as,
    dj_chart_number_fn _makes,
    const void*        _how
)
{
    struct dj_chart_step step = d_chart_step_of(&d_internal_chart_made);

    step.as    = _as;
    step.makes = _makes;
    step.how   = _how;

    return step;
}

/**
 * @brief The ends of a column's numbers.
 *
 * @param[in]  _column  the column.
 * @param[in]  _rows    how many rows it has.
 * @param[out] _least   the least.
 * @param[out] _most    the most.
 * @param[out] _whole   whether none has a fraction.
 * @return false where it has none.
 */
static
bool
d_internal_chart_ends(
    const struct dj_chart_column* _column,
    uint32_t                      _rows,
    double*                       _least,
    double*                       _most,
    bool*                         _whole
)
{
    uint32_t count = 0u;

    *_least = HUGE_VAL;
    *_most  = -HUGE_VAL;
    *_whole = true;

    for (uint32_t row = 0u; row < _rows; ++row)
    {
        const double value = _column->numbers[row];

        if (d_chart_is_number(value))
        {
            *_least = fmin(*_least,
                           value);
            *_most  = fmax(*_most,
                           value);
            *_whole = ( (*_whole) &&
                        (value == floor(value)) );
            ++count;
        }
    }

    return (count > 0u);
}

/**
 * @brief Where a bin of the calendar begins, or ends.
 *
 * @param[in] _time    a time in it.
 * @param[in] _period  how long it is.
 * @param[in] _end     0 for where it begins, 1 for where it ends.
 * @return it.
 */
static
double
d_internal_chart_bin_end(
    double                 _time,
    struct dj_chart_period _period,
    uint32_t               _end
)
{
    if (_end == 0u)
    {
        return d_chart_time_floor(_time,
                                  _period);
    }

    return d_chart_time_next(_time,
                             _period);
}

/**
 * @brief Which bin the number of each row is in.
 *
 * @param[in]     _step  what it is told.
 * @param[in]     _from  the table there is.
 * @param[in,out] _out   an empty frame, for the one it makes, and what is wrong
 *                       where it can not.
 * @return true, or false where it could not be.
 */
static
bool
d_internal_chart_binned(
    const struct dj_chart_step*  _step,
    const struct dj_chart_frame* _from,
    struct dj_chart_frame*       _out
)
{
    const struct dj_chart_column* of    = d_chart_frame_need(_from,
                                                             _step->of,
                                                             &_out->fault);
    const bool                    timed = ( (of) &&
                                            (of->type == D_CHART_TIME) );
    char                          called[CALLED];
    double                        least = 0.0;
    double                        most  = 0.0;
    bool                          whole = false;

    if (!of)
    {
        return false;
    }

    if (of->type == D_CHART_NAME)
    {
        return d_chart_fault_say(
                   &_out->fault,
                   D_CHART_FAULT_TYPE,
                   "column '%.60s' is of names, which are in no bins",
                   of->name);
    }

    if (!d_chart_frame_take(_out,
                            _from,
                            NULL,
                            _from->rows))
    {
        return false;
    }

    const bool              some  = d_internal_chart_ends(of,
                                                          _from->rows,
                                                          &least,
                                                          &most,
                                                          &whole);
    const struct dj_scale2d bins  = d_bins2d_of((some) ? least : 0.0,
                                                (some) ? most : 1.0,
                                                _from->rows,
                                                _step->numbers[0],
                                                whole);
    const double            wide  =
        (_step->numbers[1] > 0.0) ? _step->numbers[1] : bins.step;
    const double            start = (_step->numbers[1] > 0.0) ? 0.0 : bins.from;

    // a frame has room for the second once the first is written
    for (uint32_t end = 0u; end < 2u; ++end)
    {
        double* numbers = d_chart_frame_numbers(_out,
                                                d_internal_chart_called(
                                                    _step,
                                                    (end == 0u) ? "from" : "to",
                                                    called),
                                                of->type,
                                                _from->rows);

        if ( (!numbers) ||
             (!d_chart_frame_label(_out,
                                   called,
                                   of->label)) )
        {
            return false;
        }

        for (uint32_t row = 0u; row < _from->rows; ++row)
        {
            const double value = of->numbers[row];

            if (!d_chart_is_number(value))
            {
                continue;
            }

            if ( (timed) &&
                 (_step->kind != 0u) )
            {
                numbers[row] = d_internal_chart_bin_end(value,
                                                        _step->period,
                                                        end);
            }
            else
            {
                const double at = floor(((value - start) / wide) + 1e-9);

                numbers[row] = start + ((at + (double)end) * wide);
            }
        }
    }

    return true;
}

/*
d_chart_binned
  They begin and end where a person would have them. To count what is in each,
a summary by both of them follows.
*/
struct dj_chart_step
d_chart_binned(
    const char* _of,
    double      _wanted
)
{
    struct dj_chart_step step = d_chart_step_of(&d_internal_chart_binned);

    step.of         = _of;
    step.numbers[0] = _wanted;

    return step;
}

/*
d_chart_binned_wide
  One of them begins at 0.
*/
struct dj_chart_step
d_chart_binned_wide(
    const char* _of,
    double      _wide
)
{
    struct dj_chart_step step = d_chart_binned(_of,
                                               0.0);

    step.numbers[1] = _wide;

    return step;
}

/*
d_chart_binned_time
  By the calendar.
*/
struct dj_chart_step
d_chart_binned_time(
    const char*        _of,
    enum dj_chart_unit _unit,
    double             _each
)
{
    struct dj_chart_step step = d_chart_binned(_of,
                                               0.0);

    step.kind   = 1u;
    step.period = d_chart_period_of(_unit,
                                    _each);

    return step;
}

/**
 * @brief Lays the numbers of one group end to end.
 *
 * @param[in]  _of     the numbers.
 * @param[in]  _kind   how they are laid.
 * @param[in]  _rows   which rows, in their order.
 * @param[in]  _count  how many.
 * @param[out] _out    where each begins and ends, and what part it is.
 */
static
void
d_internal_chart_stack(
    const struct dj_chart_column* _of,
    enum dj_chart_stack_kind      _kind,
    const uint32_t*               _rows,
    uint32_t                      _count,
    double* const                 _out[3]
)
{
    double sum   = 0.0;
    double whole = 0.0;
    double up;
    double down  = 0.0;

    for (uint32_t at = 0u; at < _count; ++at)
    {
        const double value = _of->numbers[_rows[at]];

        sum   += (d_chart_is_number(value)) ? value : 0.0;
        whole += (d_chart_is_number(value)) ? fabs(value) : 0.0;
    }

    const double by = ( (_kind == D_CHART_STACK_SHARE) &&
                        (whole > 0.0) ) ? whole : 1.0;

    up = (_kind == D_CHART_STACK_CENTRED) ? (-sum / 2.0) : 0.0;

    for (uint32_t at = 0u; at < _count; ++at)
    {
        const uint32_t row   = _rows[at];
        const double   value = _of->numbers[row] / by;
        double* const  end   = ( (_kind == D_CHART_STACK_APART) &&
                                 (value < 0.0) ) ? &down : &up;

        if (!d_chart_is_number(value))
        {
            continue;
        }

        _out[0][row] = *end;
        *end        += (_kind == D_CHART_STACK_SHARE) ? fabs(value) : value;
        _out[1][row] = *end;
        _out[2][row] = (whole > 0.0) ? ((value * by) / whole) : 0.0;
    }

    return;
}

/**
 * @brief Lays the numbers of rows that go together end to end.
 *
 * @param[in]     _step  what it is told.
 * @param[in]     _from  the table there is.
 * @param[in,out] _out   an empty frame, for the one it makes, and what is wrong
 *                       where it can not.
 * @return true, or false where it could not be.
 */
static
bool
d_internal_chart_stacked(
    const struct dj_chart_step*  _step,
    const struct dj_chart_frame* _from,
    struct dj_chart_frame*       _out
)
{
    static const char* const      NAMES[3] = { "from", "to", "share" };
    const struct dj_chart_column* of       = d_chart_frame_need(_from,
                                                                _step->of,
                                                                &_out->fault);
    const struct dj_chart_step    sorted   = d_chart_sorted(_step->along,
                                                            _step->falling);
    struct dj_chart_groups        groups;
    double*                       out[3];
    char                          called[CALLED];

    if (!of)
    {
        return false;
    }

    if (of->type != D_CHART_NUMBER)
    {
        return d_chart_fault_say(
            &_out->fault,
            D_CHART_FAULT_TYPE,
            "column '%.60s' is not of numbers, which are what is stacked",
            of->name);
    }

    // the rows in the order they are laid in, which they are drawn in too
    const bool laid =
        (_step->along) ? d_internal_chart_sorted(&sorted,
                                                 _from,
                                                 _out) : d_chart_frame_take(
                                                             _out,
                                                             _from,
                                                             NULL,
                                                             _from->rows);

    if (!laid)
    {
        return false;
    }

    for (uint32_t at = 0u; at < 3u; ++at)
    {
        if ( (!d_chart_frame_numbers(_out,
                                     d_internal_chart_called(_step,
                                                             NAMES[at],
                                                             called),
                                     D_CHART_NUMBER,
                                     _from->rows)) ||
             ( (at < 2u) &&
               (!d_chart_frame_label(_out,
                                     called,
                                     of->label)) ) )
        {
            return false;
        }
    }

    d_chart_groups_init(&groups);

    if (!d_chart_groups_make(&groups,
                             _out,
                             _step->by,
                             _step->by_count,
                             &_out->fault))
    {
        return false;
    }

    for (uint32_t at = 0u; at < 3u; ++at)
    {
        out[at] = _out->columns[(_out->count - 3u) + at].numbers;
    }

    of = d_chart_frame_find(_out,
                            _step->of);

    for (uint32_t group = 0u; group < groups.count; ++group)
    {
        d_internal_chart_stack(of,
                               (enum dj_chart_stack_kind)_step->kind,
                               d_chart_groups_rows(&groups,
                                                   group),
                               d_chart_groups_size(&groups,
                                                   group),
                               out);
    }

    d_chart_groups_release(&groups);

    return true;
}

/*
d_chart_stacked
  Told which go together with d_chart_step_by: the bars of a place, for a
stack of bars; none, for what is left after each of some changes.
*/
struct dj_chart_step
d_chart_stacked(
    const char*              _of,
    const char*              _along,
    enum dj_chart_stack_kind _kind
)
{
    struct dj_chart_step step = d_chart_step_of(&d_internal_chart_stacked);

    step.of    = _of;
    step.along = _along;
    step.kind  = (uint32_t)_kind;

    return step;
}

/**
 * @brief Counts, for every group and every place along, whether there is a row.
 *
 * @param[in]     _groups  the groups.
 * @param[in]     _along   the places along.
 * @param[in]     _rows    how many rows there are.
 * @param[out]    _seen    receives whether there is one, a group after another;
 *                         freed by whoever asked.
 * @param[out]    _absent  receives how many there are not.
 * @param[in,out] _fault   receives why, where it could not be done; may be
 *                         NULL.
 * @return true, or false where there are too many, or without memory.
 */
static
bool
d_internal_chart_fill_seen(
    const struct dj_chart_groups* _groups,
    const struct dj_chart_groups* _along,
    uint32_t                      _rows,
    bool**                        _seen,
    uint32_t*                     _absent,
    struct dj_chart_fault*        _fault
)
{
    const double places = (double)_groups->count * (double)_along->count;

    *_seen   = NULL;
    *_absent = 0u;

    if ((places + (double)_rows) >= (double)D_CHART_NO_NAME)
    {
        return d_chart_fault_say(
                   _fault,
                   D_CHART_FAULT_ASK,
                   "%.0f groups by %.0f places are more rows than there can be",
                   (double)_groups->count,
                   (double)_along->count);
    }

    *_seen = (bool*)calloc((size_t)places + 1u,
                           sizeof(bool));

    if (!*_seen)
    {
        return d_chart_fault_memory(_fault);
    }

    *_absent = (uint32_t)places;

    for (uint32_t row = 0u; row < _rows; ++row)
    {
        const size_t group = _groups->of[row];
        bool*        seen  =
            &(*_seen)[(group * _along->count) + _along->of[row]];

        *_absent -= (*seen) ? 0u : 1u;
        *seen     = true;
    }

    return true;
}

/**
 * @brief Writes a table with the rows that were not there.
 *
 * @param[in]     _step   what it is told.
 * @param[in]     _from   the table there is.
 * @param[in,out] _rows   for each row, one with what its group has.
 * @param[in]     _where  for each row, one with what its place along has.
 * @param[in]     _count  how many.
 * @param[in,out] _out    an empty frame, for the one it makes, and what is
 *                        wrong where it can not.
 * @return true, or false without memory.
 */
static
bool
d_internal_chart_filled_out(
    const struct dj_chart_step*  _step,
    const struct dj_chart_frame* _from,
    uint32_t*                    _rows,
    const uint32_t*              _where,
    uint32_t                     _count,
    struct dj_chart_frame*       _out
)
{
    if ( (!d_internal_chart_step_by(_step,
                                    _from,
                                    _rows,
                                    _count,
                                    _out)) ||
         ( (!d_chart_frame_find(_out,
                                _step->along)) &&
           (!d_internal_chart_step_copy(d_chart_frame_find(_from,
                                                           _step->along),
                                        _where,
                                        _count,
                                        _out)) ) )
    {
        return false;
    }

    // the rest is missing in a row that was not there
    for (uint32_t row = _from->rows; row < _count; ++row)
    {
        _rows[row] = D_CHART_NO_NAME;
    }

    for (uint32_t at = 0u; at < _from->count; ++at)
    {
        const struct dj_chart_column* column = &_from->columns[at];

        if (d_chart_frame_find(_out,
                               column->name))
        {
            continue;
        }

        if (!d_internal_chart_step_copy(column,
                                        _rows,
                                        _count,
                                        _out))
        {
            return false;
        }

        double* numbers = _out->columns[_out->count - 1u].numbers;

        for (uint32_t row = _from->rows; ( (numbers)                 &&
                                           (strcmp(column->name,
                                                   _step->of) == 0)  &&
                                           (row < _count) ); ++row)
        {
            numbers[row] = _step->numbers[0];
        }
    }

    return true;
}

/**
 * @brief A row for every group at every place along.
 *
 * @param[in]     _step  what it is told.
 * @param[in]     _from  the table there is.
 * @param[in,out] _out   an empty frame, for the one it makes, and what is wrong
 *                       where it can not.
 * @return true, or false where it could not be.
 */
static
bool
d_internal_chart_filled(
    const struct dj_chart_step*  _step,
    const struct dj_chart_frame* _from,
    struct dj_chart_frame*       _out
)
{
    const struct dj_chart_column* of     = d_chart_frame_need(_from,
                                                              _step->of,
                                                              &_out->fault);
    const struct dj_chart_column* along  = (of) ? d_chart_frame_need(
                                                      _from,
                                                      _step->along,
                                                      &_out->fault) : NULL;
    struct dj_chart_groups        groups;
    struct dj_chart_groups        places;
    bool*                         seen   = NULL;
    uint32_t                      absent = 0u;
    uint32_t*                     rows   = NULL;
    uint32_t*                     where  = NULL;
    bool                          made;

    if (!along)
    {
        return false;
    }

    d_chart_groups_init(&groups);
    d_chart_groups_init(&places);
    made = ( (d_chart_groups_make(&groups,
                                  _from,
                                  _step->by,
                                  _step->by_count,
                                  &_out->fault))  &&
             (d_chart_groups_make(&places,
                                  _from,
                                  &_step->along,
                                  1u,
                                  &_out->fault))  &&
             (d_internal_chart_fill_seen(&groups,
                                         &places,
                                         _from->rows,
                                         &seen,
                                         &absent,
                                         &_out->fault)) );

    const uint32_t count = _from->rows + absent;

    if (made)
    {
        rows  = (uint32_t*)malloc(((size_t)count + 1u) * sizeof(uint32_t));
        where = (uint32_t*)malloc(((size_t)count + 1u) * sizeof(uint32_t));
        made  = ( ( (rows) &&
                    (where) ) ||
                  (d_chart_fault_memory(&_out->fault)) );
    }

    if (made)
    {
        uint32_t next = _from->rows;

        for (uint32_t row = 0u; row < next; ++row)
        {
            rows[row]  = row;
            where[row] = row;
        }

        // one that is not there has its group's first row, and its place's
        for (uint32_t group = 0u; group < groups.count; ++group)
        {
            for (uint32_t place = 0u; place < places.count; ++place)
            {
                if (!seen[((size_t)group * places.count) + place])
                {
                    rows[next]    = *d_chart_groups_rows(&groups,
                                                         group);
                    where[next++] = *d_chart_groups_rows(&places,
                                                         place);
                }
            }
        }

        made = d_internal_chart_filled_out(_step,
                                           _from,
                                           rows,
                                           where,
                                           count,
                                           _out);
    }

    free(seen);
    free(rows);
    free(where);
    d_chart_groups_release(&groups);
    d_chart_groups_release(&places);

    return made;
}

/*
d_chart_filled
  Told which are groups with d_chart_step_by.
*/
struct dj_chart_step
d_chart_filled(
    const char* _of,
    const char* _along,
    double      _with
)
{
    struct dj_chart_step step = d_chart_step_of(&d_internal_chart_filled);

    step.of         = _of;
    step.along      = _along;
    step.numbers[0] = _with;

    return step;
}

/**
 * @brief Writes the two columns that many are folded to.
 *
 * @param[in]     _step   what it is told.
 * @param[in]     _from   the table there is.
 * @param[in]     _begin  the first of them.
 * @param[in]     _wide   how many.
 * @param[in,out] _out    an empty frame, for the one it makes, and what is
 *                        wrong where it can not.
 * @return true, or false where they could not be.
 */
static
bool
d_internal_chart_folded_out(
    const struct dj_chart_step*  _step,
    const struct dj_chart_frame* _from,
    uint32_t                     _begin,
    uint32_t                     _wide,
    struct dj_chart_frame*       _out
)
{
    const uint32_t count = _wide * _from->rows;
    uint32_t*      codes = d_chart_frame_codes(_out,
                                               _step->along,
                                               NULL,
                                               count);

    for (uint32_t at = 0u; ( (codes) &&
                             (at < _wide) ); ++at)
    {
        const char*    name = _from->columns[_begin + at].label;
        const uint32_t code = d_chart_frame_code(_out,
                                                 name,
                                                 strlen(name));

        if (code == D_CHART_NO_NAME)
        {
            return d_chart_fault_memory(&_out->fault);
        }

        for (uint32_t row = 0u; row < _from->rows; ++row)
        {
            codes[(row * _wide) + at] = code;
        }
    }

    double* numbers = (codes) ? d_chart_frame_numbers(
                                    _out,
                                    _step->as,
                                    _from->columns[_begin].type,
                                    count) : NULL;

    for (uint32_t row = 0u; ( (numbers) &&
                              (row < count) ); ++row)
    {
        numbers[row] =
            _from->columns[_begin + (row % _wide)].numbers[row / _wide];
    }

    return (numbers != NULL);
}

/**
 * @brief One column of many, with which it was beside it.
 *
 * @param[in]     _step  what it is told.
 * @param[in]     _from  the table there is.
 * @param[in,out] _out   an empty frame, for the one it makes, and what is wrong
 *                       where it can not.
 * @return true, or false where it could not be.
 */
static
bool
d_internal_chart_folded(
    const struct dj_chart_step*  _step,
    const struct dj_chart_frame* _from,
    struct dj_chart_frame*       _out
)
{
    const struct dj_chart_column* first = d_chart_frame_need(_from,
                                                             _step->of,
                                                             &_out->fault);
    const struct dj_chart_column* last  = (first) ? d_chart_frame_need(
                                                        _from,
                                                        _step->to,
                                                        &_out->fault) : NULL;

    if (!last)
    {
        return false;
    }

    const uint32_t begin =
        (uint32_t)(((first < last) ? first : last) - _from->columns);
    const uint32_t wide  =
        (uint32_t)((first < last) ? (last - first) : (first - last)) + 1u;

    for (uint32_t at = 0u; at < wide; ++at)
    {
        if (_from->columns[begin + at].type == D_CHART_NAME)
        {
            return d_chart_fault_say(
                &_out->fault,
                D_CHART_FAULT_TYPE,
                "column '%.60s', between '%.40s' and '%.40s', is of names",
                _from->columns[begin + at].name,
                first->name,
                last->name);
        }
    }

    if (((double)wide * (double)_from->rows) >= (double)D_CHART_NO_NAME)
    {
        return d_chart_fault_say(
                   &_out->fault,
                   D_CHART_FAULT_ASK,
                   "%u columns of %u rows are more rows than there can be",
                   (unsigned)wide,
                   (unsigned)_from->rows);
    }

    const uint32_t count = wide * _from->rows;
    uint32_t*      rows  =
        (uint32_t*)malloc(((size_t)count + 1u) * sizeof(uint32_t));
    bool           made  = ( (rows != NULL) ||
                             (d_chart_fault_memory(&_out->fault)) );

    for (uint32_t row = 0u; ( (made) &&
                              (row < count) ); ++row)
    {
        rows[row] = row / wide;
    }

    for (uint32_t at = 0u; ( (made) &&
                             (at < _from->count) ); ++at)
    {
        made = ( ( (at >= begin) &&
                   (at < (begin + wide)) ) ||
                 (d_internal_chart_step_copy(&_from->columns[at],
                                             rows,
                                             count,
                                             _out)) );
    }

    free(rows);

    return ( (made) &&
             (d_internal_chart_folded_out(_step,
                                          _from,
                                          begin,
                                          wide,
                                          _out)) );
}

/*
d_chart_folded
  In the order they have in the table, by what a person calls them.
*/
struct dj_chart_step
d_chart_folded(
    const char* _first,
    const char* _last,
    const char* _names,
    const char* _numbers
)
{
    struct dj_chart_step step = d_chart_step_of(&d_internal_chart_folded);

    step.of    = _first;
    step.to    = _last;
    step.along = _names;
    step.as    = _numbers;

    return step;
}
