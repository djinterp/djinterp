/*******************************************************************************
* djinterp [chart]                                           chart_tests_steps.c
*
* The charts' suite, block "steps": tables made of tables (chart_step.h).
*
*
* requires:  C17
* path:      /tests/djinterp/modules/chart/c/chart_tests_steps.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./chart_tests.h"  // corresponding header

// std
#include <stddef.h>  // NULL
#include <string.h>  // strcmp
// tested
#include "../../../../../inc/djinterp/modules/chart/c/chart_step.h"  // d_chart_steps_run
#include "../../../../../inc/djinterp/modules/chart/c/chart_time.h"  // d_chart_time_of


/**
 * @brief Does one step to a table.
 *
 * @param[in,out] _out   what it makes; what was there is freed.
 * @param[in]     _step  the step.
 * @param[in]     _from  the table.
 * @return true, or false where it could not be.
 */
static
bool
d_internal_tests_chart_step(
    struct dj_chart_frame*       _out,
    struct dj_chart_step         _step,
    const struct dj_chart_frame* _from
)
{
    d_chart_frame_release(_out);

    return d_chart_steps_run(&_step,
                             1u,
                             _from,
                             _out);
}

/**
 * @brief Whether a row sold more than a hundred.
 *
 * @param[in] _frame  the table.
 * @param[in] _row    the row.
 * @param[in] _how    more than what.
 * @return true if so.
 */
static
bool
d_internal_tests_chart_many(
    const struct dj_chart_frame* _frame,
    uint32_t                     _row,
    const void*                  _how
)
{
    return (d_tests_chart_number(_frame,
                                 "units",
                                 _row) > *(const double*)_how);
}

/**
 * @brief Twice what a row sold.
 *
 * @param[in] _frame  the table.
 * @param[in] _row    the row.
 * @param[in] _how    nothing.
 * @return it.
 */
static
double
d_internal_tests_chart_twice(
    const struct dj_chart_frame* _frame,
    uint32_t                     _row,
    const void*                  _how
)
{
    (void)_how;

    return d_tests_chart_number(_frame,
                                "units",
                                _row) * 2.0;
}

/**
 * @brief A step of a program's own: the running mean of each group.
 *
 * @param[in]     _step  what it is told.
 * @param[in]     _from  the table.
 * @param[in,out] _out   what it makes.
 * @return true, or false where it could not be.
 */
static
bool
d_internal_tests_chart_smooth(
    const struct dj_chart_step*  _step,
    const struct dj_chart_frame* _from,
    struct dj_chart_frame*       _out
)
{
    const struct dj_chart_column* of      = d_chart_frame_need(_from,
                                                               _step->of,
                                                               &_out->fault);
    double*                       numbers =
        ( (of) &&
          (d_chart_frame_take(_out,
                              _from,
                              NULL,
                              _from->rows)) ) ? d_chart_frame_numbers(
                                                    _out,
                                                    _step->as,
                                                    D_CHART_NUMBER,
                                                    _from->rows) : NULL;
    double                        sum     = 0.0;

    for (uint32_t row = 0u; ( (numbers) &&
                              (row < _from->rows) ); ++row)
    {
        sum         += of->numbers[row];
        numbers[row] = sum / (double)(row + 1u);
    }

    return (numbers != NULL);
}

/*
d_tests_chart_steps_rows
  - a range has its ends, and may have none
  - what is missing is in no range, and last in an order
  - the names of a column are in the order of what they come to, and the rows
    where they were
*/
bool
d_tests_chart_steps_rows(void)
{
    struct dj_chart_frame frame;  // begun before they are read
    struct dj_chart_frame made;
    const double          hundred = 100.0;

    d_tests_chart_sales(&frame);
    d_chart_frame_init(&made);
    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_within("units",
                                                              86.0,
                                                              98.0),
                                               &frame));
    D_TEST_EXPECT( (made.rows == 3u)                   &&
                   (d_tests_chart_number(&made,
                                         "units",
                                         0u) == 86.0)  &&
                   (d_tests_chart_number(&made,
                                         "units",
                                         2u) == 88.0) );
    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_within("units",
                                                              d_chart_missing(),
                                                              80.0),
                                               &frame));
    D_TEST_EXPECT(made.rows == 2u);
    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_where(
                                                   d_internal_tests_chart_many,
                                                   &hundred),
                                               &frame));
    D_TEST_EXPECT( (made.rows == 3u) &&
                   (strcmp(d_tests_chart_name(&made,
                                              "region",
                                              2u),
                           "West") == 0) );
    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_sorted("units",
                                                              true),
                                               &frame));
    D_TEST_EXPECT( (d_tests_chart_number(&made,
                                         "units",
                                         0u) == 142.0) &&
                   (d_tests_chart_number(&made,
                                         "units",
                                         7u) == 64.0) );
    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_sorted("region",
                                                              false),
                                               &frame));
    D_TEST_EXPECT( (d_tests_chart_number(&made,
                                         "units",
                                         0u) == 120.0) &&
                   (d_tests_chart_number(&made,
                                         "units",
                                         1u) == 142.0) );
    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_ranked("region",
                                                              "units",
                                                              true),
                                               &frame));

    // 262, 208, 165 and 152
    static const char* const RANKED[4] = { "North", "West", "South", "East" };

    for (uint32_t at = 0u; at < 4u; ++at)
    {
        D_TEST_EXPECT(strcmp(d_chart_column_name(d_chart_frame_find(&made,
                                                                    "region"),
                                                 at),
                             RANKED[at]) == 0);
    }

    D_TEST_EXPECT( (made.rows == 8u) &&
                   (strcmp(d_tests_chart_name(&made,
                                              "region",
                                              1u),
                           "South") == 0) );
    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_made(
                                                   "twice",
                                                   d_internal_tests_chart_twice,
                                                   NULL),
                                               &frame));
    D_TEST_EXPECT(d_tests_chart_number(&made,
                                       "twice",
                                       4u) == 284.0);
    d_chart_frame_release(&made);
    d_chart_frame_release(&frame);

    return true;
}

/*
d_tests_chart_steps_summary
  - each is what it is defined to be, the quarters between two numbers
  - one that is missing is not counted, and of none there is no mean
  - with every row kept each has what its group comes to
  - names are counted, and nothing else is made of them
*/
bool
d_tests_chart_steps_summary(void)
{
    static const double NUMBERS[9] =
        { 2.0, 4.0, 4.0, 4.0, 5.0, 5.0, 7.0, 9.0, 40.0 };
    static const double IS[13] =
        { 9.0, 80.0, 80.0 / 9.0, 11.83685393637647, 2.0, 4.0, 5.0, 7.0, 40.0,
          2.0, 9.0, 2.0, 40.0 };
    static const char* const CALLED[13] =
        { "of_count", "of_sum", "of_mean", "of_spread", "of_least", "of_low",
          "of_middle", "of_high", "of_most", "of_near_least", "of_near_most",
          "of_first", "of_last" };
    struct dj_chart_frame frame;  // begun before they are read
    struct dj_chart_frame made;

    d_chart_frame_init(&frame);
    d_chart_frame_init(&made);
    D_TEST_REQUIRE(d_chart_frame_add(&frame,
                                     "of",
                                     D_CHART_FROM_DOUBLE,
                                     NUMBERS,
                                     0u,
                                     9u));
    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_summary("of",
                                                               0x1fffu),
                                               &frame));
    D_TEST_EXPECT( (made.rows == 1u) &&
                   (made.count == 13u) );

    for (uint32_t at = 0u; at < 13u; ++at)
    {
        D_TEST_EXPECT(d_tests_chart_same(d_tests_chart_number(&made,
                                                              CALLED[at],
                                                              0u),
                                         IS[at]));
    }

    d_chart_frame_release(&frame);
    d_tests_chart_sales(&frame);
    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_step_by(d_chart_summary(
        "units",
        D_CHART_SUM | D_CHART_COUNT),
                                                               "region"),
                                               &frame));
    D_TEST_EXPECT( (made.rows == 4u)                    &&
                   (made.count == 3u)                   &&
                   (d_tests_chart_number(&made,
                                         "units_sum",
                                         0u) == 262.0)  &&
                   (d_tests_chart_number(&made,
                                         "units_count",
                                         3u) == 2.0) );
    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_step_as(
        d_chart_step_keeps(d_chart_step_by(d_chart_summary("units",
                                                           D_CHART_MOST),
                                           "year")),
        "year"),
                                               &frame));
    D_TEST_EXPECT( (made.rows == 8u)                    &&
                   (d_tests_chart_number(&made,
                                         "year_most",
                                         1u) == 120.0)  &&
                   (d_tests_chart_number(&made,
                                         "year_most",
                                         6u) == 142.0)  &&
                   (d_tests_chart_number(&made,
                                         "units",
                                         6u) == 88.0) );
    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_step_by(d_chart_summary(
        NULL,
        D_CHART_COUNT),
                                                               "year"),
                                               &frame));
    D_TEST_EXPECT( (made.rows == 2u) &&
                   (d_tests_chart_number(&made,
                                         "count",
                                         1u) == 4.0) );
    D_TEST_EXPECT(!d_internal_tests_chart_step(&made,
                                               d_chart_summary("region",
                                                               D_CHART_MEAN),
                                               &frame));
    D_TEST_EXPECT( (made.fault.code == D_CHART_FAULT_TYPE) &&
                   (made.count == 0u) );
    frame.columns[2].numbers[1] = d_chart_missing();
    frame.columns[2].numbers[5] = d_chart_missing();
    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_step_by(d_chart_summary(
        "units",
        D_CHART_MEAN | D_CHART_COUNT | D_CHART_SUM),
                                                               "region"),
                                               &frame));
    D_TEST_EXPECT( (d_tests_chart_number(&made,
                                         "units_count",
                                         1u) == 0.0)  &&
                   (d_tests_chart_number(&made,
                                         "units_sum",
                                         1u) == 0.0)  &&
                   (!d_chart_is_number(d_tests_chart_number(&made,
                                                            "units_mean",
                                                            1u))) );
    d_chart_frame_release(&made);
    d_chart_frame_release(&frame);

    return true;
}

/*
d_tests_chart_steps_bins
  - a bin begins and ends where a person would have it, and has its number in it
  - counted by both ends, they are a histogram, none lost
  - a month is as long as it is
*/
bool
d_tests_chart_steps_bins(void)
{
    static const double   HEAVY[6] = { 1.0, 2.5, 9.99, 10.0, 31.0, 40.0 };
    static const int      DAYS[6]  = { 1, 31, 32, 59, 60, 400 };
    struct dj_chart_frame frame;  // begun before they are read
    struct dj_chart_frame made;
    struct dj_chart_step  steps[2];
    double                times[6];
    double                all      = 0.0;

    for (uint32_t at = 0u; at < 6u; ++at)
    {
        times[at] = d_chart_time_of(2026,
                                    1,
                                    DAYS[at],
                                    13,
                                    0,
                                    0.0);
    }

    d_chart_frame_init(&frame);
    d_chart_frame_init(&made);
    D_TEST_REQUIRE(d_chart_frame_add(&frame,
                                     "heavy",
                                     D_CHART_FROM_DOUBLE,
                                     HEAVY,
                                     0u,
                                     6u));
    D_TEST_REQUIRE( (d_chart_frame_add(&frame,
                                       "when",
                                       D_CHART_FROM_DOUBLE,
                                       times,
                                       0u,
                                       6u)) &&
                    (d_chart_frame_is_time(&frame,
                                           "when")) );
    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_binned("heavy",
                                                              4.0),
                                               &frame));

    for (uint32_t row = 0u; row < 6u; ++row)
    {
        const double from = d_tests_chart_number(&made,
                                                 "heavy_from",
                                                 row);
        const double to   = d_tests_chart_number(&made,
                                                 "heavy_to",
                                                 row);

        D_TEST_EXPECT( (to == (from + 10.0))  &&
                       (HEAVY[row] >= from)   &&
                       (HEAVY[row] < to) );
    }

    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_binned_wide("heavy",
                                                                   2.5),
                                               &frame));
    D_TEST_EXPECT( (d_tests_chart_number(&made,
                                         "heavy_from",
                                         1u) == 2.5)   &&
                   (d_tests_chart_number(&made,
                                         "heavy_to",
                                         2u) == 10.0)  &&
                   (d_tests_chart_number(&made,
                                         "heavy_from",
                                         3u) == 10.0) );
    steps[0] = d_chart_binned("heavy",
                              4.0);
    steps[1] = d_chart_step_by(d_chart_step_by(d_chart_summary(NULL,
                                                               D_CHART_COUNT),
                                               "heavy_from"),
                               "heavy_to");
    d_chart_frame_release(&made);
    D_TEST_REQUIRE(d_chart_steps_run(steps,
                                     2u,
                                     &frame,
                                     &made));
    D_TEST_EXPECT( (made.rows == 4u) &&
                   (d_tests_chart_number(&made,
                                         "count",
                                         0u) == 3.0) );

    for (uint32_t row = 0u; row < made.rows; ++row)
    {
        all += d_tests_chart_number(&made,
                                    "count",
                                    row);
    }

    D_TEST_EXPECT(all == 6.0);
    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_binned_time(
                                                   "when",
                                                   D_CHART_MONTHS,
                                                   1.0),
                                               &frame));
    D_TEST_EXPECT(d_tests_chart_number(&made,
                                       "when_from",
                                       1u) == d_chart_time_of(2026,
                                                              1,
                                                              1,
                                                              0,
                                                              0,
                                                              0.0));
    D_TEST_EXPECT(d_tests_chart_number(&made,
                                       "when_from",
                                       2u) == d_chart_time_of(2026,
                                                              2,
                                                              1,
                                                              0,
                                                              0,
                                                              0.0));
    D_TEST_EXPECT(d_tests_chart_number(&made,
                                       "when_to",
                                       3u) == d_chart_time_of(2026,
                                                              3,
                                                              1,
                                                              0,
                                                              0,
                                                              0.0));
    D_TEST_EXPECT(d_tests_chart_number(&made,
                                       "when_from",
                                       5u) == d_chart_time_of(2027,
                                                              2,
                                                              1,
                                                              0,
                                                              0,
                                                              0.0));
    D_TEST_EXPECT( (d_chart_frame_find(&made,
                                       "when_to") != NULL) &&
                   (d_chart_frame_find(&made,
                                       "when_to")->type == D_CHART_TIME) );
    d_chart_frame_release(&made);
    d_chart_frame_release(&frame);

    return true;
}

/*
d_tests_chart_steps_stacks
  - each begins where the one before it ended, in the order that is said
  - what is below 0 goes down from 0, or back, as is said
  - parts come to one, and are what they are of the whole
  - one that is missing is passed over
*/
bool
d_tests_chart_steps_stacks(void)
{
    static const char* const WHAT[5] = { "a", "b", "c", "d", "e" };
    static const double      MUCH[5] = { 3.0, -2.0, 5.0, -4.0, 2.0 };
    static const double      IS[4][5][2] =
        { { { 0.0, 3.0 }, { 0.0, -2.0 }, { 3.0, 8.0 }, { -2.0, -6.0 },
            { 8.0, 10.0 } },
          { { 0.0, 3.0 }, { 3.0, 1.0 }, { 1.0, 6.0 }, { 6.0, 2.0 },
            { 2.0, 4.0 } },
          { { 0.0, 0.1875 }, { 0.1875, 0.3125 }, { 0.3125, 0.625 },
            { 0.625, 0.875 }, { 0.875, 1.0 } },
          { { -2.0, 1.0 }, { 1.0, -1.0 }, { -1.0, 4.0 }, { 4.0, 0.0 },
            { 0.0, 2.0 } } };
    struct dj_chart_frame frame;  // begun before they are read
    struct dj_chart_frame made;

    d_chart_frame_init(&frame);
    d_chart_frame_init(&made);
    D_TEST_REQUIRE( (d_chart_frame_add(&frame,
                                       "what",
                                       D_CHART_FROM_TEXT,
                                       WHAT,
                                       0u,
                                       5u)) &&
                    (d_chart_frame_add(&frame,
                                       "much",
                                       D_CHART_FROM_DOUBLE,
                                       MUCH,
                                       0u,
                                       5u)) );

    for (uint32_t kind = 0u; kind < 4u; ++kind)
    {
        D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                                   d_chart_stacked(
            "much",
            NULL,
            (enum dj_chart_stack_kind)kind),
                                                   &frame));

        for (uint32_t row = 0u; row < 5u; ++row)
        {
            const double from  = d_tests_chart_number(&made,
                                                      "much_from",
                                                      row);
            const double to    = d_tests_chart_number(&made,
                                                      "much_to",
                                                      row);
            const double share = d_tests_chart_number(&made,
                                                      "much_share",
                                                      row);

            D_TEST_EXPECT(d_tests_chart_same(from,
                                             IS[kind][row][0]));
            D_TEST_EXPECT(d_tests_chart_same(to,
                                             IS[kind][row][1]));
            D_TEST_EXPECT(d_tests_chart_same(share,
                                             MUCH[row] / 16.0));
        }
    }

    d_chart_frame_release(&frame);
    d_tests_chart_sales(&frame);
    frame.columns[2].numbers[1] = d_chart_missing();
    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_step_by(d_chart_stacked(
        "units",
        "region",
        D_CHART_STACK_APART),
                                                               "year"),
                                               &frame));

    // North, South, East and West of a year, the rows in that order
    for (uint32_t row = 0u; row < 8u; ++row)
    {
        const bool   first  = (d_tests_chart_number(&made,
                                                    "year",
                                                    row) == 2025.0);
        const double region = d_tests_chart_number(&made,
                                                   "region",
                                                   row);

        if ( (first) &&
             (region == 2.0) )
        {
            D_TEST_EXPECT( (d_tests_chart_number(&made,
                                                 "units_from",
                                                 row) == 120.0) &&
                           (d_tests_chart_number(&made,
                                                 "units_to",
                                                 row) == 184.0) );
        }
        else if ( (first) &&
                  (region == 1.0) )
        {
            D_TEST_EXPECT(!d_chart_is_number(d_tests_chart_number(&made,
                                                                  "units_to",
                                                                  row)));
        }
        else if ( (!first) &&
                  (region == 3.0) )
        {
            D_TEST_EXPECT( (d_tests_chart_number(&made,
                                                 "units_from",
                                                 row) == 309.0) &&
                           (d_tests_chart_number(&made,
                                                 "units_to",
                                                 row) == 419.0) );
        }
    }

    D_TEST_EXPECT(!d_internal_tests_chart_step(&made,
                                               d_chart_stacked(
                                                   "region",
                                                   NULL,
                                                   D_CHART_STACK_APART),
                                               &frame));
    D_TEST_EXPECT(made.fault.code == D_CHART_FAULT_TYPE);
    d_chart_frame_release(&made);
    d_chart_frame_release(&frame);

    return true;
}

/*
d_tests_chart_steps_shape
  - every group has a row at every place, the ones that were there first
  - one that was not has the number that is said, and the rest of it missing
  - a column of names says which column each number was in, by what a person
    calls it
  - columns that can not be folded are named
*/
bool
d_tests_chart_steps_shape(void)
{
    static const double   YEARS[2]  = { 2025.0, 2026.0 };
    static const double   APPLES[2] = { 1.0, 2.0 };
    static const double   PEARS[2]  = { 3.0, 4.0 };
    static const double   PLUMS[2]  = { 5.0, 6.0 };
    struct dj_chart_frame frame;  // begun before they are read
    struct dj_chart_frame less;
    struct dj_chart_frame made;

    d_tests_chart_sales(&frame);
    d_chart_frame_init(&less);
    d_chart_frame_init(&made);

    static const uint32_t ROWS[5] = { 0u, 1u, 4u, 6u, 7u };

    D_TEST_REQUIRE(d_chart_frame_take(&less,
                                      &frame,
                                      ROWS,
                                      5u));
    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_step_by(d_chart_filled(
                                                                   "units",
                                                                   "year",
                                                                   0.0),
                                                               "region"),
                                               &less));
    D_TEST_EXPECT( (made.rows == 8u) &&
                   (d_tests_chart_number(&made,
                                         "units",
                                         4u) == 110.0) );

    for (uint32_t row = 5u; row < made.rows; ++row)
    {
        D_TEST_EXPECT(d_tests_chart_number(&made,
                                           "units",
                                           row) == 0.0);
        D_TEST_EXPECT( (d_tests_chart_name(&made,
                                           "region",
                                           row)[0] != 0) &&
                       (d_chart_is_number(d_tests_chart_number(&made,
                                                               "year",
                                                               row))) );
    }

    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_step_by(d_chart_filled(
        "units",
        "year",
        d_chart_missing()),
                                                               "region"),
                                               &less));
    D_TEST_EXPECT(!d_chart_is_number(d_tests_chart_number(&made,
                                                          "units",
                                                          7u)));
    d_chart_frame_release(&frame);
    d_chart_frame_release(&less);
    D_TEST_REQUIRE( (d_chart_frame_add(&frame,
                                       "year",
                                       D_CHART_FROM_DOUBLE,
                                       YEARS,
                                       0u,
                                       2u))  &&
                    (d_chart_frame_add(&frame,
                                       "apples",
                                       D_CHART_FROM_DOUBLE,
                                       APPLES,
                                       0u,
                                       2u))  &&
                    (d_chart_frame_add(&frame,
                                       "pears",
                                       D_CHART_FROM_DOUBLE,
                                       PEARS,
                                       0u,
                                       2u))  &&
                    (d_chart_frame_add(&frame,
                                       "plums",
                                       D_CHART_FROM_DOUBLE,
                                       PLUMS,
                                       0u,
                                       2u)) );
    D_TEST_REQUIRE(d_chart_frame_label(&frame,
                                       "pears",
                                       "Pears, t"));
    D_TEST_REQUIRE(d_internal_tests_chart_step(&made,
                                               d_chart_folded("apples",
                                                              "plums",
                                                              "fruit",
                                                              "tons"),
                                               &frame));
    D_TEST_EXPECT( (made.rows == 6u) &&
                   (made.count == 3u) );
    D_TEST_EXPECT( (d_tests_chart_number(&made,
                                         "tons",
                                         1u) == 3.0)  &&
                   (d_tests_chart_number(&made,
                                         "tons",
                                         5u) == 6.0)  &&
                   (d_tests_chart_number(&made,
                                         "year",
                                         3u) == 2026.0) );
    D_TEST_EXPECT( (strcmp(d_tests_chart_name(&made,
                                              "fruit",
                                              4u),
                           "Pears, t") == 0) &&
                   (strcmp(d_tests_chart_name(&made,
                                              "fruit",
                                              0u),
                           "apples") == 0) );
    D_TEST_EXPECT(!d_internal_tests_chart_step(&made,
                                               d_chart_folded("apples",
                                                              "cherries",
                                                              "fruit",
                                                              "tons"),
                                               &frame));
    D_TEST_EXPECT(made.fault.code == D_CHART_FAULT_COLUMN);
    d_chart_frame_release(&made);
    d_chart_frame_release(&frame);

    return true;
}

/*
d_tests_chart_steps_own
  - it is given what the one before it made, and gives to the next
  - what is wrong with one is said in what was to be made, which is empty
  - no steps are a copy
*/
bool
d_tests_chart_steps_own(void)
{
    struct dj_chart_frame frame;  // begun before they are read
    struct dj_chart_frame made;
    struct dj_chart_step  steps[3];

    d_tests_chart_sales(&frame);
    d_chart_frame_init(&made);
    steps[0]    = d_chart_within("year",
                                 2026.0,
                                 2026.0);
    steps[1]    = d_chart_step_of(d_internal_tests_chart_smooth);
    steps[1].of = "units";
    steps[1].as = "mean";
    steps[2]    = d_chart_sorted("mean",
                                 false);
    D_TEST_REQUIRE(d_chart_steps_run(steps,
                                     3u,
                                     &frame,
                                     &made));
    D_TEST_EXPECT( (made.rows == 4u)                  &&
                   (d_tests_chart_same(d_tests_chart_number(&made,
                                                            "mean",
                                                            0u),
                                       309.0 / 3.0))  &&
                   (d_tests_chart_number(&made,
                                         "mean",
                                         3u) == 142.0) );
    steps[1].of = "unit";
    d_chart_frame_release(&made);
    D_TEST_EXPECT(!d_chart_steps_run(steps,
                                     3u,
                                     &frame,
                                     &made));
    D_TEST_EXPECT( (made.count == 0u) &&
                   (strcmp(made.fault.text,
                           "there is no column 'unit'; there is 'units'") ==
                    0) );
    d_chart_frame_release(&made);
    D_TEST_REQUIRE(d_chart_steps_run(NULL,
                                     0u,
                                     &frame,
                                     &made));
    D_TEST_EXPECT( (made.rows == 8u)   &&
                   (made.count == 3u)  &&
                   (d_tests_chart_number(&made,
                                         "units",
                                         7u) == 110.0) );
    d_chart_frame_release(&made);
    d_chart_frame_release(&frame);

    return true;
}
