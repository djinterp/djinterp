/*******************************************************************************
* djinterp [chart]                                                 chart_tests.h
*
* The suite for the chart module, in DTest's C face
* (modules/test/c/test_suite.h): tables and what is done to them, times, scales,
* spaces, marks, and the charts made of these.
*   What is drawn is held to the numbers it is drawn of: a thing in a scene is
* found by its row, and is where the scales of the chart have that row's
* numbers. What can not be drawn says why, in words that name what is wrong.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/chart/c/chart_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FIXTURE
    -------
    1.  Shared
         1.  D_TESTS_CHART_SALES
         2.  d_tests_chart_sales
         3.  d_tests_chart_same
         4.  d_tests_chart_number
         5.  d_tests_chart_name
         6.  d_tests_chart_row
         7.  d_tests_chart_is_right
2.  TESTS
    -----
    1.  Tables (chart_tests_frame.c)
    2.  What is done to them (chart_tests_steps.c)
    3.  Times (chart_tests_time.c)
    4.  Scales (chart_tests_scale.c)
    5.  Spaces (chart_tests_space.c)
    6.  What rows are drawn as (chart_tests_marks.c)
    7.  A chart as a whole (chart_tests_chart.c)
3.  SPEC
    ----
    1.  The blocks
    2.  The provider
         1.  d_tests_chart_spec
*/

#ifndef DJINTERP_TESTS_C_CHART_CHART_TESTS_H
#define DJINTERP_TESTS_C_CHART_CHART_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stdbool.h>  // bool
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../inc/djinterp/modules/chart/c/chart.h"  // dj_chart
#include "../../../../../inc/djinterp/modules/chart/c/chart_frame.h"  // dj_chart_frame
#include "../../../../../inc/djinterp/modules/render/c/scene2d.h"  // dj_scene2d
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FIXTURE
//==============================================================================

// 1.1    Shared
//------------------------------------------------------------------------------
// 1.1.1
// D_TESTS_CHART_SALES
//   constant: how many rows the table below has.
#define D_TESTS_CHART_SALES 8u

// 1.1.2
/**
 * @brief Makes a table of what four regions sold in two years: "region", of
 *        names, "year" and "units". North sold 120 and 142, South 86 and 79,
 *        East 64 and 88, West 98 and 110.
 *
 * @param[out] _frame  the table, for d_chart_frame_release.
 */
void
d_tests_chart_sales(
    struct dj_chart_frame* _frame
);

// 1.1.3
/**
 * @brief Whether two numbers are the same, or as good as.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @return true if so; two that are missing are the same.
 */
bool
d_tests_chart_same(
    double _a,
    double _b
);

// 1.1.4
/**
 * @brief The number of a column in a row.
 *
 * @param[in] _frame  the table.
 * @param[in] _name   the column.
 * @param[in] _row    the row.
 * @return it; for a name, its code; not a number for no such column.
 */
double
d_tests_chart_number(
    const struct dj_chart_frame* _frame,
    const char*                  _name,
    uint32_t                     _row
);

// 1.1.5
/**
 * @brief The name a column has in a row.
 *
 * @param[in] _frame  the table.
 * @param[in] _name   the column.
 * @param[in] _row    the row.
 * @return it; "" for none.
 */
const char*
d_tests_chart_name(
    const struct dj_chart_frame* _frame,
    const char*                  _name,
    uint32_t                     _row
);

// 1.1.6
/**
 * @brief The thing that is drawn of a row of a chart's first layer.
 *
 * @param[in] _scene  the scene.
 * @param[in] _row    the row.
 * @return it; NULL for nothing.
 */
const struct dj_scene2d_item*
d_tests_chart_row(
    const struct dj_scene2d* _scene,
    uint32_t                 _row
);

// 1.1.7
/**
 * @brief Whether everything in a scene is somewhere: every place in it is a
 *        number, and it is whole.
 *
 * @param[in] _scene  the scene.
 * @return true if so.
 */
bool
d_tests_chart_is_right(
    const struct dj_scene2d* _scene
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Tables (chart_tests_frame.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests columns from a program's own memory.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_frame_from(void);

/**
 * @brief Tests what a table can not be.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_frame_faults(void);

/**
 * @brief Tests the order of names, and labels.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_frame_order(void);

/**
 * @brief Tests rows in groups.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_frame_groups(void);

// 2.2    What is done to them (chart_tests_steps.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests some of the rows, and their order.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_steps_rows(void);

/**
 * @brief Tests what numbers come to.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_steps_summary(void);

/**
 * @brief Tests bins.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_steps_bins(void);

/**
 * @brief Tests stacks.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_steps_stacks(void);

/**
 * @brief Tests rows that are not there, and columns side by side.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_steps_shape(void);

/**
 * @brief Tests a step of a program's own, and what is wrong with one.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_steps_own(void);

// 2.3    Times (chart_tests_time.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests the calendar, forward and back.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_time_dates(void);

/**
 * @brief Tests where hours, weeks and quarters begin, and by which a stretch is
 *        counted.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_time_periods(void);

/**
 * @brief Tests times as they are written.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_time_written(void);

// 2.4    Scales (chart_tests_scale.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests a plain scale.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_scale_linear(void);

/**
 * @brief Tests the other measures.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_scale_measures(void);

/**
 * @brief Tests numbers that are very large, very small and very near.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_scale_extremes(void);

// 2.5    Spaces (chart_tests_space.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests where parts are, and back.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_space_places(void);

/**
 * @brief Tests what goes through one, and what is about it.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_space_drawn(void);

// 2.6    What rows are drawn as (chart_tests_marks.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests bars.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_marks_bars(void);

/**
 * @brief Tests stacks, and the parts of a ring.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_marks_stacks(void);

/**
 * @brief Tests lines and areas.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_marks_runs(void);

/**
 * @brief Tests a line with more points than there is room for.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_marks_dense(void);

/**
 * @brief Tests dots, words, rules and levels.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_marks_places(void);

/**
 * @brief Tests bins, cells and spans.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_marks_rooms(void);

/**
 * @brief Tests that words which are on other marks go by where those end.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_marks_written(void);

// 2.7    A chart as a whole (chart_tests_chart.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests panels.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_chart_panels(void);

/**
 * @brief Tests keys, and what is on an axis.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_chart_keys(void);

/**
 * @brief Tests more names than there are colours, or than there is room for.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_chart_many(void);

/**
 * @brief Tests what is where.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_chart_asked(void);

/**
 * @brief Tests what can not be drawn.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_chart_faults(void);

/**
 * @brief Tests what a program fills in itself.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_chart_own(void);

/**
 * @brief Tests charts of nothing, of one row and of no room.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_chart_chart_edges(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

#ifdef DTEST_SPEC_MODE

// 3.1    The blocks
//------------------------------------------------------------------------------
// dj_internal_tests_chart_frame_rows
//   constant: the frame block's rows.
static const struct dj_test_case_spec dj_internal_tests_chart_frame_rows[] =
{
    D_TEST_CASE(d_tests_chart_frame_from,
                "a column of each kind of number, of truths and of texts, "
                "each a member of a struct"),
    D_TEST_CASE(d_tests_chart_frame_faults,
                "a column that is there, one too long, one of nothing and a "
                "name that is nearly another's"),
    D_TEST_CASE(d_tests_chart_frame_order,
                "the names of a column put in an order, one of them in no "
                "row, and some rows taken"),
    D_TEST_CASE(d_tests_chart_frame_groups,
                "rows together by a column, by two, by numbers with some "
                "missing, and by none")
};

// dj_internal_tests_chart_steps_rows
//   constant: the steps block's rows.
static const struct dj_test_case_spec dj_internal_tests_chart_steps_rows[] =
{
    D_TEST_CASE(d_tests_chart_steps_rows,
                "the rows in a range, those a function says, all in the "
                "order of a column, and names in the order of a sum"),
    D_TEST_CASE(d_tests_chart_steps_summary,
                "every summary there is of known numbers, by a column, by "
                "none, beside every row, and of rows alone"),
    D_TEST_CASE(d_tests_chart_steps_bins,
                "the bin each number is in, by how many, by how wide, and "
                "by the calendar"),
    D_TEST_CASE(d_tests_chart_steps_stacks,
                "numbers laid end to end every way there is, some of them "
                "below 0"),
    D_TEST_CASE(d_tests_chart_steps_shape,
                "a year without a region filled in, and three columns "
                "folded to one"),
    D_TEST_CASE(d_tests_chart_steps_own,
                "a running mean among other steps, a column that is not "
                "there, and none at all")
};

// dj_internal_tests_chart_time_rows
//   constant: the time block's rows.
static const struct dj_test_case_spec dj_internal_tests_chart_time_rows[] =
{
    D_TEST_CASE(d_tests_chart_time_dates,
                "every day of eight centuries, some that are known, and "
                "days and months past their end"),
    D_TEST_CASE(d_tests_chart_time_periods,
                "the beginning of each unit about one time, and the period "
                "for stretches from a millisecond to a millennium"),
    D_TEST_CASE(d_tests_chart_time_written,
                "one time by each unit, and what is written at ticks")
};

// dj_internal_tests_chart_scale_rows
//   constant: the scale block's rows.
static const struct dj_test_case_spec dj_internal_tests_chart_scale_rows[] =
{
    D_TEST_CASE(d_tests_chart_scale_linear,
                "ends that are found and ends that are said, 0 on it or "
                "not, turned about, with room to spare, and of whole "
                "numbers"),
    D_TEST_CASE(d_tests_chart_scale_measures,
                "by the logarithm, by a power, by the calendar, by names, "
                "and one of a program's own that is two functions"),
    D_TEST_CASE(d_tests_chart_scale_extremes,
                "from a millionth of a millionth to past a billion "
                "billions, and two numbers a hair apart")
};

// dj_internal_tests_chart_space_rows
//   constant: the space block's rows.
static const struct dj_test_case_spec dj_internal_tests_chart_space_rows[] =
{
    D_TEST_CASE(d_tests_chart_space_places,
                "a flat space, a ring, half a ring that goes the other way, "
                "and a tenth of one"),
    D_TEST_CASE(d_tests_chart_space_drawn,
                "a box, a run and the axes of a flat space, a ring, and one "
                "that is a function")
};

// dj_internal_tests_chart_marks_rows
//   constant: the marks block's rows.
static const struct dj_test_case_spec dj_internal_tests_chart_marks_rows[] =
{
    D_TEST_CASE(d_tests_chart_marks_bars,
                "what four regions sold in two years, standing side by "
                "side, and lying, longest first"),
    D_TEST_CASE(d_tests_chart_marks_stacks,
                "what each region sold on what the one before it did, and "
                "as parts of a ring"),
    D_TEST_CASE(d_tests_chart_marks_runs,
                "a line for each region with a year missing in one, an area "
                "to 0, a band, and a radar"),
    D_TEST_CASE(d_tests_chart_marks_dense,
                "forty thousand rows as one line, and three hundred of them"),
    D_TEST_CASE(d_tests_chart_marks_places,
                "a bubble for each row, its name over it, a whisker, a "
                "target across the plot and a level across a room"),
    D_TEST_CASE(d_tests_chart_marks_rooms,
                "a histogram, a table of colours by numbers and names, and "
                "tasks from one day to another"),
    D_TEST_CASE(d_tests_chart_marks_written,
                "cells by numbers, and then with their numbers on them")
};

// dj_internal_tests_chart_chart_rows
//   constant: the chart block's rows.
static const struct dj_test_case_spec dj_internal_tests_chart_chart_rows[] =
{
    D_TEST_CASE(d_tests_chart_chart_panels,
                "a chart for each region, for each region by each year, and "
                "with scales of their own"),
    D_TEST_CASE(d_tests_chart_chart_keys,
                "colours by names and by numbers, symbols, sizes, and names "
                "that are along an axis already"),
    D_TEST_CASE(d_tests_chart_chart_many,
                "twelve names, by their colours and by their symbols, and keys "
                "with no room"),
    D_TEST_CASE(d_tests_chart_chart_asked,
                "the row of a thing in the scene, a place in the data, and "
                "the data at a place, in panels"),
    D_TEST_CASE(d_tests_chart_chart_faults,
                "a column that is not there, a mark that is told too "
                "little, names that have no size, too many steps and a "
                "table that is not whole"),
    D_TEST_CASE(d_tests_chart_chart_own,
                "a mark, a space and a channel of its own"),
    D_TEST_CASE(d_tests_chart_chart_edges,
                "every mark over tables of no rows, of one, and of rows "
                "that are all missing, at sizes down to nothing")
};

// dj_internal_tests_chart_blocks
//   constant: the suite's blocks.
static const struct dj_test_block_spec dj_internal_tests_chart_blocks[] =
{
    { "frame",
      "tables of columns, from a program's own memory, and the order of their "
      "names",
      dj_internal_tests_chart_frame_rows,
      D_ARRAY_COUNT(dj_internal_tests_chart_frame_rows) },
    { "steps",
      "tables made of tables: some of the rows, sums, bins, stacks, and steps "
      "of a program's own",
      dj_internal_tests_chart_steps_rows,
      D_ARRAY_COUNT(dj_internal_tests_chart_steps_rows) },
    { "time",
      "the calendar, forward and back, the periods a person counts by, and "
      "what is written",
      dj_internal_tests_chart_time_rows,
      D_ARRAY_COUNT(dj_internal_tests_chart_time_rows) },
    { "scale",
      "every measure, its ends, its ticks and what is written, and one of a "
      "program's own",
      dj_internal_tests_chart_scale_rows,
      D_ARRAY_COUNT(dj_internal_tests_chart_scale_rows) },
    { "space",
      "flat and round, there and back, and one of a program's own that has "
      "nothing but where a point is",
      dj_internal_tests_chart_space_rows,
      D_ARRAY_COUNT(dj_internal_tests_chart_space_rows) },
    { "marks",
      "bars, stacks, lines, areas, bubbles, bins, cells, spans, whiskers and "
      "the parts of a ring, each held to its numbers",
      dj_internal_tests_chart_marks_rows,
      D_ARRAY_COUNT(dj_internal_tests_chart_marks_rows) },
    { "chart",
      "panels, keys and axes, what is where, what can not be, and marks and "
      "spaces of a program's own",
      dj_internal_tests_chart_chart_rows,
      D_ARRAY_COUNT(dj_internal_tests_chart_chart_rows) }
};

// 3.2    The provider
//------------------------------------------------------------------------------
// dj_internal_tests_chart_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_chart_module =
{
    "chart",
    "modules/chart/c: charts of any data, and what they are made of",
    dj_internal_tests_chart_blocks,
    D_ARRAY_COUNT(dj_internal_tests_chart_blocks)
};

// 3.2.1
/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_chart_spec(void)
{
    return &dj_internal_tests_chart_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_CHART_CHART_TESTS_H
