/*******************************************************************************
* djinterp [chart]                                                 chart_tests.c
*
* The charts' suite: the table and the questions its blocks share
* (chart_tests.h).
*
*
* requires:  C17
* path:      /tests/djinterp/modules/chart/c/chart_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./chart_tests.h"  // corresponding header

// std
#include <math.h>    // fabs, fmax, isfinite
#include <stddef.h>  // NULL


//==============================================================================
// 1.  FIXTURE
//==============================================================================

/*
d_tests_chart_sales
  The rows of the one year, and then of the other.
*/
void
d_tests_chart_sales(
    struct dj_chart_frame* _frame
)
{
    static const char* const REGIONS[D_TESTS_CHART_SALES] =
        { "North", "South", "East", "West", "North", "South", "East", "West" };
    static const int         YEARS[D_TESTS_CHART_SALES] =
        { 2025, 2025, 2025, 2025, 2026, 2026, 2026, 2026 };
    static const double      UNITS[D_TESTS_CHART_SALES] =
        { 120.0, 86.0, 64.0, 98.0, 142.0, 79.0, 88.0, 110.0 };

    d_chart_frame_init(_frame);
    (void)d_chart_frame_add(_frame,
                            "region",
                            D_CHART_FROM_TEXT,
                            REGIONS,
                            0u,
                            D_TESTS_CHART_SALES);
    (void)d_chart_frame_add(_frame,
                            "year",
                            D_CHART_FROM_INT32,
                            YEARS,
                            0u,
                            D_TESTS_CHART_SALES);
    (void)d_chart_frame_add(_frame,
                            "units",
                            D_CHART_FROM_DOUBLE,
                            UNITS,
                            0u,
                            D_TESTS_CHART_SALES);

    return;
}

/*
d_tests_chart_same
  Within a billionth of the larger.
*/
bool
d_tests_chart_same(
    double _a,
    double _b
)
{
    const double most = fmax(1.0,
                             fmax(fabs(_a),
                                  fabs(_b)));

    if ( (_a != _a) ||
         (_b != _b) )
    {
        return ( (_a != _a) &&
                 (_b != _b) );
    }

    return (fabs(_a - _b) <= (1e-9 * most));
}

/*
d_tests_chart_number
  By the column's own reader.
*/
double
d_tests_chart_number(
    const struct dj_chart_frame* _frame,
    const char*                  _name,
    uint32_t                     _row
)
{
    const struct dj_chart_column* column = d_chart_frame_find(_frame,
                                                              _name);

    if ( (!column) ||
         (_row >= _frame->rows) )
    {
        return d_chart_missing();
    }

    return d_chart_column_value(column,
                                _row);
}

/*
d_tests_chart_name
  By its code.
*/
const char*
d_tests_chart_name(
    const struct dj_chart_frame* _frame,
    const char*                  _name,
    uint32_t                     _row
)
{
    const struct dj_chart_column* column = d_chart_frame_find(_frame,
                                                              _name);

    if ( (!column)         ||
         (!column->codes)  ||
         (_row >= _frame->rows) )
    {
        return "";
    }

    return d_chart_column_name(column,
                               column->codes[_row]);
}

/*
d_tests_chart_row
  Its first row is called 1.
*/
const struct dj_scene2d_item*
d_tests_chart_row(
    const struct dj_scene2d* _scene,
    uint32_t                 _row
)
{
    return d_scene2d_find(_scene,
                          _row + 1u);
}

/*
d_tests_chart_is_right
  The places of its things, and of the points of its paths.
*/
bool
d_tests_chart_is_right(
    const struct dj_scene2d* _scene
)
{
    bool right = d_scene2d_is_whole(_scene);

    for (uint32_t at = 0u; ( (right) &&
                             (at < _scene->item_count) ); ++at)
    {
        const struct dj_scene2d_item* item = &_scene->items[at];

        right = ( (isfinite(item->x))       &&
                  (isfinite(item->y))       &&
                  (isfinite(item->width))   &&
                  (isfinite(item->height))  &&
                  (isfinite(item->radius)) );
    }

    for (uint32_t at = 0u; ( (right) &&
                             (at < _scene->point_count) ); ++at)
    {
        right = ( (isfinite(_scene->points[at].x)) &&
                  (isfinite(_scene->points[at].y)) );
    }

    return right;
}
