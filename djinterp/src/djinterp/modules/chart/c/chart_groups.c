/*******************************************************************************
* djinterp [chart]                                                chart_groups.c
*
*   Rows that go together (chart_groups.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/chart/c/chart_groups.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/chart/c/chart_groups.h"  // its header
// std
#include <stdlib.h>  // calloc, free, malloc
#include <string.h>  // memcpy


//==============================================================================
// 1.  GROUPS
//==============================================================================

/*
d_chart_groups_release
  All three of its rows.
*/
void
d_chart_groups_release(
    struct dj_chart_groups* _groups
)
{
    free(_groups->rows);
    free(_groups->starts);
    free(_groups->of);
    d_chart_groups_init(_groups);

    return;
}

/**
 * @brief Puts rows in the order of a column of names, those that have the same
 *        as they were.
 *
 * @param[in]     _column  the column.
 * @param[in]     _rows    how many rows there are.
 * @param[in,out] _order   the rows, in an order.
 * @param[out]    _spare   as much room again.
 * @return false without memory.
 */
static
bool
d_internal_chart_groups_by_name(
    const struct dj_chart_column* _column,
    uint32_t                      _rows,
    uint32_t*                     _order,
    uint32_t*                     _spare
)
{
    const uint32_t names = d_chart_column_count(_column);
    uint32_t*      at    = (uint32_t*)calloc((size_t)names + 2u,
                                             sizeof(uint32_t));

    if (!at)
    {
        return false;
    }

    // how many have each name, what is missing as the last of them; then where
    // each begins
    for (uint32_t row = 0u; row < _rows; ++row)
    {
        const uint32_t code = _column->codes[row];

        ++at[((code < names) ? code : names) + 1u];
    }

    for (uint32_t name = 0u; name < names; ++name)
    {
        at[name + 1u] += at[name];
    }

    for (uint32_t row = 0u; row < _rows; ++row)
    {
        const uint32_t code = _column->codes[_order[row]];

        _spare[at[(code < names) ? code : names]++] = _order[row];
    }

    memcpy(_order,
           _spare,
           (size_t)_rows * sizeof(uint32_t));
    free(at);

    return true;
}

/**
 * @brief Whether one row is before another by a column.
 *
 * @param[in] _column   the column.
 * @param[in] _falling  whether the greatest is first.
 * @param[in] _a        the one.
 * @param[in] _b        the other.
 * @return true if so; false for two that have the same.
 */
static
bool
d_internal_chart_before(
    const struct dj_chart_column* _column,
    bool                          _falling,
    uint32_t                      _a,
    uint32_t                      _b
)
{
    const double a = d_chart_column_value(_column,
                                          _a);
    const double b = d_chart_column_value(_column,
                                          _b);

    if (a != a)
    {
        return false;
    }

    return ( (b != b) ||
             ( (_falling) ? (a > b) : (a < b) ) );
}

/*
d_chart_rows_sort
  Merged, twice as many each time.
*/
void
d_chart_rows_sort(
    const struct dj_chart_column* _column,
    bool                          _falling,
    uint32_t                      _rows,
    uint32_t*                     _order,
    uint32_t*                     _spare
)
{
    uint32_t* from = _order;
    uint32_t* to   = _spare;

    for (uint32_t wide = 1u;
         wide < _rows;
         wide = (wide > (_rows / 2u)) ? _rows : (wide * 2u))
    {
        for (uint32_t begin = 0u; begin < _rows; )
        {
            const uint32_t middle =
                (wide < (_rows - begin)) ? (begin + wide) : _rows;
            const uint32_t end    =
                (wide < (_rows - middle)) ? (middle + wide) : _rows;
            uint32_t       a      = begin;
            uint32_t       b      = middle;

            for (uint32_t at = begin; at < end; ++at)
            {
                const bool first = ( (b >= end) ||
                                     ( (a < middle) &&
                                       (!d_internal_chart_before(_column,
                                                                 _falling,
                                                                 from[b],
                                                                 from[a])) ) );

                to[at] = (first) ? from[a++] : from[b++];
            }

            begin = end;
        }

        uint32_t* other = from;

        from = to;
        to   = other;
    }

    if (from != _order)
    {
        memcpy(_order,
               from,
               (size_t)_rows * sizeof(uint32_t));
    }

    return;
}

/**
 * @brief Cuts rows in their order where they begin to differ.
 *
 * @param[in,out] _groups  the groups.
 * @param[in]     _by      the columns they are apart by.
 * @param[in]     _count   how many.
 * @param[in]     _rows    how many rows there are.
 */
static
void
d_internal_chart_groups_part(
    struct dj_chart_groups*              _groups,
    const struct dj_chart_column* const* _by,
    uint32_t                             _count,
    uint32_t                             _rows
)
{
    for (uint32_t row = 0u; row < _rows; ++row)
    {
        bool begins = (row == 0u);

        for (uint32_t at = 0u; ( (!begins) &&
                                 (at < _count) ); ++at)
        {
            const double here = d_chart_column_value(_by[at],
                                                     _groups->rows[row]);
            const double last = d_chart_column_value(_by[at],
                                                     _groups->rows[row - 1u]);

            // two that are missing are the same
            begins = ( (here != last) &&
                       ( (here == here) ||
                         (last == last) ) );
        }

        if (begins)
        {
            _groups->starts[_groups->count++] = row;
        }

        _groups->of[_groups->rows[row]] = _groups->count - 1u;
    }

    _groups->starts[_groups->count] = _rows;

    return;
}

/*
d_chart_groups_make
  The rows are sorted by the columns, and cut where one of them changes.
*/
bool
d_chart_groups_make(
    struct dj_chart_groups*      _groups,
    const struct dj_chart_frame* _frame,
    const char* const*           _by,
    uint32_t                     _count,
    struct dj_chart_fault*       _fault
)
{
    const uint32_t                rows  = _frame->rows;
    const size_t                  room  = (size_t)rows + 1u;
    const struct dj_chart_column* by[D_CHART_GROUPS_BY];
    uint32_t*                     spare = NULL;
    bool                          made  = true;

    d_chart_groups_release(_groups);

    if (_count > D_CHART_GROUPS_BY)
    {
        return d_chart_fault_say(
                   _fault,
                   D_CHART_FAULT_ASK,
                   "rows can be apart by %u columns at the most, and not by %u",
                   (unsigned)D_CHART_GROUPS_BY,
                   (unsigned)_count);
    }

    for (uint32_t at = 0u; at < _count; ++at)
    {
        by[at] = d_chart_frame_need(_frame,
                                    _by[at],
                                    _fault);

        if (!by[at])
        {
            return false;
        }
    }

    _groups->rows   = (uint32_t*)malloc(room * sizeof(uint32_t));
    _groups->starts = (uint32_t*)malloc(room * sizeof(uint32_t));
    _groups->of     = (uint32_t*)malloc(room * sizeof(uint32_t));
    spare           = (uint32_t*)malloc(room * sizeof(uint32_t));
    made            = ( (_groups->rows)    &&
                        (_groups->starts)  &&
                        (_groups->of)      &&
                        (spare) );

    for (uint32_t row = 0u; ( (made) &&
                              (row < rows) ); ++row)
    {
        _groups->rows[row] = row;
    }

    // by the last of them first: what is the same in one stays as the next put
    // it
    for (uint32_t at = _count; ( (made) &&
                                 (at > 0u) ); --at)
    {
        if (by[at - 1u]->type == D_CHART_NAME)
        {
            made = d_internal_chart_groups_by_name(by[at - 1u],
                                                   rows,
                                                   _groups->rows,
                                                   spare);
        }
        else
        {
            d_chart_rows_sort(by[at - 1u],
                              false,
                              rows,
                              _groups->rows,
                              spare);
        }
    }

    free(spare);

    if (!made)
    {
        d_chart_groups_release(_groups);

        return d_chart_fault_memory(_fault);
    }

    d_internal_chart_groups_part(_groups,
                                 by,
                                 _count,
                                 rows);

    return true;
}
