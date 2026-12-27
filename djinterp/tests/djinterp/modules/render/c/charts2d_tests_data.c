/*******************************************************************************
* djinterp [render]                                        charts2d_tests_data.c
*
* The charts' suite, block "data": the numbers of a chart and what is said of
* them (chart2d.h), and the bins numbers are counted in (bins2d.h).
*
*
* requires:  C17
* path:      /tests/djinterp/modules/render/c/charts2d_tests_data.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./charts2d_tests.h"  // corresponding header

// std
#include <math.h>     // floor, fmax, fmin, HUGE_VAL, isnan, NAN
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <stdlib.h>   // free, malloc
#include <string.h>   // strcmp, strlen, strstr
// tested
#include "../../../../../inc/djinterp/c/text/numeric/number_text.h"  // dj_number_text
#include "../../../../../inc/djinterp/modules/render/c/bins2d.h"  // d_bins2d_*
#include "../../../../../inc/djinterp/modules/render/c/chart2d.h"  // d_chart2d_*
#include "../../../../../inc/djinterp/modules/render/c/chart2d_options.h"  // d_chart2d_options_init
#include "../../../../../inc/djinterp/modules/render/c/scale2d.h"  // dj_scale2d
#include "../../../../../inc/djinterp/modules/render/c/scene2d.h"  // d_scene2d_*


/**
 * @brief Whether a run begins and ends where it should at a place.
 *
 * @param[in] _run    the run.
 * @param[in] _place  the place.
 * @param[in] _base   where it should begin.
 * @param[in] _top    and end.
 * @return true if so.
 */
static
bool
d_internal_tests_charts2d_stands(
    const struct dj_chart2d_run* _run,
    uint32_t                     _place,
    double                       _base,
    double                       _top
)
{
    return ( (d_tests_charts2d_near(_run->bases[_place],
                                    _base)) &&
             (d_tests_charts2d_near(_run->tops[_place],
                                    _top)) );
}

/*
d_tests_charts2d_data_stand
  - each from nothing ends at its number
  - one on another begins where the one before it ends
  - parts of a whole add up to one at every place
  - what is below nothing goes the other way, and does not shorten what is above
    it
  - a number that is missing takes no room
*/
bool
d_tests_charts2d_data_stand(void)
{
    struct dj_tests_charts2d_sales sales;  // filled before it is read

    d_tests_charts2d_open(&sales,
                          NULL);

    struct dj_chart2d_run* runs = sales.runs;

    D_TEST_REQUIRE(d_chart2d_stand(&sales.chart,
                                   D_CHART2D_STACK_NONE));
    D_TEST_EXPECT( (runs[0].tops[2] == 40.0) &&
                   (runs[2].tops[3] == 2.0) );
    D_TEST_EXPECT( (!sales.chart.share) &&
                   (sales.chart.room != NULL) );
    D_TEST_REQUIRE(d_chart2d_stand(&sales.chart,
                                   D_CHART2D_STACK_SUM));
    D_TEST_EXPECT(d_internal_tests_charts2d_stands(&runs[0],
                                                   0u,
                                                   0.0,
                                                   30.0));
    D_TEST_EXPECT(d_internal_tests_charts2d_stands(&runs[1],
                                                   0u,
                                                   30.0,
                                                   35.0));
    D_TEST_EXPECT(d_internal_tests_charts2d_stands(&runs[2],
                                                   0u,
                                                   35.0,
                                                   36.5));
    D_TEST_REQUIRE(d_chart2d_stand(&sales.chart,
                                   D_CHART2D_STACK_SHARE));
    D_TEST_EXPECT(sales.chart.share);

    for (uint32_t place = 0u; place < D_TESTS_CHARTS2D_PLACES; ++place)
    {
        D_TEST_EXPECT(d_tests_charts2d_near(runs[2].tops[place],
                                            1.0));
    }

    sales.much[1][0] = -5.0;
    sales.much[0][1] = NAN;
    D_TEST_REQUIRE(d_chart2d_stand(&sales.chart,
                                   D_CHART2D_STACK_SUM));
    D_TEST_EXPECT(d_internal_tests_charts2d_stands(&runs[1],
                                                   0u,
                                                   0.0,
                                                   -5.0));
    D_TEST_EXPECT(d_internal_tests_charts2d_stands(&runs[2],
                                                   0u,
                                                   30.0,
                                                   31.5));
    D_TEST_EXPECT(d_internal_tests_charts2d_stands(&runs[0],
                                                   1u,
                                                   0.0,
                                                   0.0));
    D_TEST_EXPECT(d_internal_tests_charts2d_stands(&runs[1],
                                                   1u,
                                                   0.0,
                                                   12.5));
    D_TEST_REQUIRE(d_chart2d_stand(&sales.chart,
                                   D_CHART2D_STACK_NONE));
    D_TEST_EXPECT( (isnan(runs[0].tops[1])) &&
                   (runs[1].tops[0] == -5.0) );
    d_tests_charts2d_close(&sales);
    D_TEST_EXPECT(sales.chart.room == NULL);

    return true;
}

/*
d_tests_charts2d_data_reach
  - a number that is missing is neither the least nor the most
  - a rule reaches farther, or not at all
  - the place with the most comes first, all its runs together, and what is
    alike stays as it was
  - by name they come by their bytes, and as they are where they have none
*/
bool
d_tests_charts2d_data_reach(void)
{
    static const struct dj_chart2d_rule RULES[2] =
        { { "Goal", 70.0, 0u }, { "Low", -4.0, 0u } };
    struct dj_tests_charts2d_sales      sales;  // filled before it is read
    double                              least                          = 0.0;
    double                              most                           = 0.0;
    uint32_t                            order[D_TESTS_CHARTS2D_PLACES] = { 0u };

    d_tests_charts2d_open(&sales,
                          NULL);
    sales.much[2][0] = NAN;
    D_TEST_REQUIRE(d_chart2d_stand(&sales.chart,
                                   D_CHART2D_STACK_NONE));
    d_chart2d_reach(&sales.chart,
                    &least,
                    &most);
    D_TEST_EXPECT( (least == 2.0) &&
                   (most == 40.0) );
    sales.chart.rules      = RULES;
    sales.chart.rule_count = 2u;
    d_chart2d_reach_rules(&sales.chart,
                          &least,
                          &most);
    D_TEST_EXPECT( (least == -4.0) &&
                   (most == 70.0) );

    // 35, 25.5, 63 and 32
    D_TEST_REQUIRE(d_chart2d_rank(&sales.chart,
                                  false,
                                  order));
    D_TEST_EXPECT( (order[0] == 2u)  &&
                   (order[1] == 0u)  &&
                   (order[2] == 3u)  &&
                   (order[3] == 1u) );
    D_TEST_REQUIRE(d_chart2d_rank(&sales.chart,
                                  true,
                                  order));
    D_TEST_EXPECT( (order[0] == 3u)  &&
                   (order[1] == 1u)  &&
                   (order[2] == 0u)  &&
                   (order[3] == 2u) );
    sales.chart.names = NULL;
    D_TEST_REQUIRE(d_chart2d_rank(&sales.chart,
                                  true,
                                  order));
    D_TEST_EXPECT( (order[0] == 0u)  &&
                   (order[1] == 1u)  &&
                   (order[2] == 2u)  &&
                   (order[3] == 3u) );

    for (uint32_t run = 0u; run < D_TESTS_CHARTS2D_RUNS; ++run)
    {
        sales.much[run][0] = 1.0;
        sales.much[run][1] = 1.0;
        sales.much[run][2] = 1.0;
        sales.much[run][3] = 1.0;
    }

    D_TEST_REQUIRE(d_chart2d_rank(&sales.chart,
                                  false,
                                  order));
    D_TEST_EXPECT( (order[0] == 0u)  &&
                   (order[1] == 1u)  &&
                   (order[2] == 2u)  &&
                   (order[3] == 3u) );

    // nothing at all has no end
    sales.chart.run_count = 0u;
    d_chart2d_reach(&sales.chart,
                    &least,
                    &most);
    D_TEST_EXPECT( (least == HUGE_VAL) &&
                   (most == -HUGE_VAL) );
    d_tests_charts2d_close(&sales);

    return true;
}

/*
d_tests_charts2d_data_words
  - a run may have a way of its own, and has the axis's where it has none
  - what they are numbers of is said by the axis, and not again; large ones are
    thousands with a K
  - a part of a whole is in hundredths
  - a rule has all the decimals it is given with, and no zeros
*/
bool
d_tests_charts2d_data_words(void)
{
    struct dj_tests_charts2d_sales sales;  // filled before it is read
    struct dj_number_text          tons = d_number_text_plain();
    char                           text[D_NUMBER_TEXT_MAX];

    tons.precision = 1;
    tons.unit      = "t";
    d_tests_charts2d_open(&sales,
                          NULL);
    sales.runs[1].format = &tons;
    D_TEST_EXPECT(d_chart2d_format(&sales.chart,
                                   0u) == &sales.chart.out.format);
    D_TEST_EXPECT(d_chart2d_format(&sales.chart,
                                   1u) == &tons);
    D_TEST_EXPECT(d_chart2d_write(&sales.chart,
                                  &tons,
                                  12.5,
                                  text) == 4u);
    D_TEST_EXPECT(strcmp(text,
                         "12.5") == 0);
    (void)d_chart2d_write(&sales.chart,
                          &sales.chart.out.format,
                          1250000.0,
                          text);
    D_TEST_EXPECT(strcmp(text,
                         "1.25M") == 0);
    (void)d_chart2d_write_rule(&sales.chart,
                               true,
                               33.125,
                               text);
    D_TEST_EXPECT(strcmp(text,
                         "33.125") == 0);
    sales.chart.share = true;
    (void)d_chart2d_write(&sales.chart,
                          &tons,
                          0.384,
                          text);
    D_TEST_EXPECT(strcmp(text,
                         "38%") == 0);
    d_tests_charts2d_close(&sales);

    return true;
}

/*
d_tests_charts2d_data_scale
  - it begins and ends at round numbers, or at nothing where that is asked for
  - an end that is chosen is where it is
  - a scale by powers of ten has no number that is 0 or less, and is not made
    where one is
  - whole numbers have no fractions between them
  - parts of a whole go to a hundredth of a hundred
*/
bool
d_tests_charts2d_data_scale(void)
{
    struct dj_chart2d_options      options;  // filled before they are read
    struct dj_tests_charts2d_sales sales;
    struct dj_axis2d*              axis = &sales.chart.axes.y;

    d_chart2d_options_init(&options);
    D_TEST_EXPECT( (isnan(options.from))  &&
                   (isnan(options.to))    &&
                   (!options.log)         &&
                   (options.ruled) );
    d_tests_charts2d_open(&sales,
                          &options);
    d_chart2d_measure(&sales.chart,
                      axis,
                      112.0,
                      188.0,
                      false,
                      5.0);
    D_TEST_EXPECT( (axis->scale.from == 100.0)  &&
                   (axis->scale.to == 200.0)    &&
                   (axis->ruled) );
    d_chart2d_measure(&sales.chart,
                      axis,
                      112.0,
                      188.0,
                      true,
                      5.0);
    D_TEST_EXPECT( (axis->scale.from == 0.0) &&
                   (axis->scale.to == 200.0) );
    sales.chart.how.from = 107.0;
    sales.chart.how.to   = 193.0;
    d_chart2d_measure(&sales.chart,
                      axis,
                      112.0,
                      188.0,
                      true,
                      5.0);
    D_TEST_EXPECT( (axis->scale.from == 107.0) &&
                   (axis->scale.to == 193.0) );
    sales.chart.how     = options;
    sales.chart.how.log = true;
    d_chart2d_measure(&sales.chart,
                      axis,
                      12.0,
                      88000.0,
                      false,
                      5.0);
    D_TEST_EXPECT( (axis->scale.kind == D_SCALE2D_LOG) &&
                   (axis->scale.from > 0.0) );
    d_chart2d_measure(&sales.chart,
                      axis,
                      0.0,
                      88000.0,
                      false,
                      5.0);
    D_TEST_EXPECT(axis->scale.kind == D_SCALE2D_LINEAR);
    sales.chart.how       = options;
    sales.chart.how.ruled = false;
    sales.chart.out.whole = true;
    d_chart2d_measure(&sales.chart,
                      axis,
                      1.0,
                      3.0,
                      false,
                      9.0);
    D_TEST_EXPECT( (axis->scale.step >= 1.0) &&
                   (!axis->ruled) );
    sales.chart.share = true;
    d_chart2d_measure(&sales.chart,
                      axis,
                      0.0,
                      1.0,
                      true,
                      9.0);
    D_TEST_EXPECT( (axis->scale.from == 0.0) &&
                   (axis->scale.to == 1.0) );
    D_TEST_EXPECT( (axis->suffix != NULL) &&
                   (strcmp(axis->suffix,
                           "%") == 0) );
    d_tests_charts2d_close(&sales);

    return true;
}

/*
d_tests_charts2d_data_bins
  - the bins hold all of them, the least and the most too
  - a number is in the bin its place says, and none in two
  - there are never more than there may be, however many are asked for
  - whole numbers are in bins that begin at whole ones
  - what is outside, or missing, is in none
*/
bool
d_tests_charts2d_data_bins(void)
{
    uint32_t state   = 1229u;
    double*  numbers = (double*)malloc(4000u * sizeof(double));
    double*  counts  = (double*)malloc(D_BINS2D_MOST * sizeof(double));

    D_TEST_REQUIRE( (numbers != NULL) &&
                    (counts != NULL) );

    for (uint32_t each = 0u; each < 60u; ++each)
    {
        const double from   = (double)d_tests_charts2d_next(&state,
                                                            2000u) - 1000.0;
        const double some   = 1.0 + (double)d_tests_charts2d_next(&state,
                                                                  90u);
        const double span   =
            (each % 7u == 0u) ? 1e-3 : (each % 7u == 1u) ? 1e6 : some;
        const bool   whole  = (each % 5u == 0u);
        const double wanted =
            (each % 3u == 0u) ? 0.0 : (each % 3u == 1u) ? 12.0 : 5000.0;
        const size_t count  = 1u + d_tests_charts2d_next(&state,
                                                         4000u);
        double       least  = HUGE_VAL;
        double       most   = -HUGE_VAL;
        double       all    = 0.0;

        for (size_t at = 0u; at < count; ++at)
        {
            const double part = (double)d_tests_charts2d_next(&state,
                                                              65536u) / 65535.0;

            numbers[at] =
                (whole) ? floor(from + (span * part)) : (from + (span * part));
            least       = fmin(least,
                               numbers[at]);
            most        = fmax(most,
                               numbers[at]);
        }

        const struct dj_scale2d bins = d_bins2d_of(least,
                                                   most,
                                                   count,
                                                   wanted,
                                                   whole);
        const uint32_t          many = d_bins2d_count(&bins);

        D_TEST_REQUIRE( (many >= 1u) &&
                        (many < D_BINS2D_MOST) );
        D_TEST_EXPECT(d_bins2d_fill(&bins,
                                    numbers,
                                    count,
                                    counts) == count);

        for (uint32_t at = 0u; at < many; ++at)
        {
            all += counts[at];
        }

        D_TEST_EXPECT(all == (double)count);
        D_TEST_EXPECT(d_bins2d_find(&bins,
                                    d_bins2d_middle(&bins,
                                                    many - 1u)) == (many - 1u));
        D_TEST_EXPECT( (d_bins2d_find(&bins,
                                      least) < many) &&
                       (d_bins2d_find(&bins,
                                      most) < many) );
        D_TEST_EXPECT( (d_bins2d_find(&bins,
                                      NAN) == many)                    &&
                       (d_bins2d_find(&bins,
                                      bins.from - bins.step) == many)  &&
                       (d_bins2d_find(&bins,
                                      bins.to + bins.step) == many) );
        D_TEST_EXPECT( (!whole)        ||
                       (wanted > 0.0)  ||
                       (bins.step >= 1.0) );
    }

    free(counts);
    free(numbers);

    return true;
}

/*
d_tests_charts2d_data_bin_names
  - from where it begins to where it ends, in the decimals of its scale, the
    unit once
*/
bool
d_tests_charts2d_data_bin_names(void)
{
    struct dj_number_text   format = d_number_text_plain();
    char                    text[D_BINS2D_TEXT_MAX];
    const struct dj_scale2d tens   = d_bins2d_of(0.0,
                                                 59.0,
                                                 30u,
                                                 6.0,
                                                 true);
    const struct dj_scale2d parts  = d_bins2d_of(0.0,
                                                 1.0,
                                                 30u,
                                                 4.0,
                                                 false);

    format.unit = "kg";
    D_TEST_EXPECT(d_bins2d_write(&tens,
                                 &format,
                                 1u,
                                 text) == strlen(text));
    D_TEST_EXPECT(strcmp(text,
                         "10 \xE2\x80\x93 20 kg") == 0);
    (void)d_bins2d_write(&parts,
                         &format,
                         0u,
                         text);
    D_TEST_EXPECT(strstr(text,
                         "0.") != NULL);
    D_TEST_EXPECT(d_tests_charts2d_near(d_bins2d_middle(&tens,
                                                        1u),
                                        15.0));

    return true;
}

/*
d_tests_charts2d_data_ends
  - an end that is chosen is where it is, and there is room by it
  - there are as many ticks as there is room for, and not as many as there are
    steps of something else
  - an end that is no number is not chosen, and neither is where the first is
    not the less
*/
bool
d_tests_charts2d_data_ends(void)
{
    static const double            ENDS[5] =
        { 0.004, 1.0, 20000.0, 1e9, 1e300 };
    static const double            WRONG[4] =
        { HUGE_VAL, -HUGE_VAL, NAN, 12.0 };
    struct dj_chart2d_options      options;  // filled before they are read
    struct dj_tests_charts2d_sales sales;
    struct dj_axis2d*              axis     = &sales.chart.axes.y;

    d_chart2d_options_init(&options);
    d_tests_charts2d_open(&sales,
                          &options);

    for (uint32_t each = 0u; each < 80u; ++each)
    {
        const double end   =
            ((each % 2u) == 0u)
            ? ENDS[(each / 2u) % 5u]
            : -ENDS[(each / 2u) % 5u];
        const bool   first = ((each / 10u) % 2u) == 0u;
        const bool   zero  = ((each / 20u) % 2u) == 0u;
        const bool   some  = (each >= 40u);
        const double past  =
            (first) ? (end - (fabs(end) * 3.0)) : (end + (fabs(end) * 3.0));

        sales.chart.how      = options;
        sales.chart.how.from = (first) ? end : NAN;
        sales.chart.how.to   = (first) ? NAN : end;
        d_chart2d_measure(&sales.chart,
                          axis,
                          (some) ? (past - fabs(end)) : HUGE_VAL,
                          (some) ? past : -HUGE_VAL,
                          zero,
                          5.0);

        // where some are, and past the end, none of them is shown
        D_TEST_EXPECT( ((first) ? axis->scale.from : axis->scale.to) == end );
        D_TEST_EXPECT(axis->scale.from < axis->scale.to);
        D_TEST_EXPECT( (d_scale2d_tick_count(&axis->scale) >= 2u) &&
                       (d_scale2d_tick_count(&axis->scale) <= 12u) );
    }

    sales.chart.how = options;
    d_chart2d_measure(&sales.chart,
                      axis,
                      3.0,
                      88.0,
                      true,
                      5.0);

    const struct dj_scale2d own = axis->scale;

    for (uint32_t each = 0u; each < 4u; ++each)
    {
        sales.chart.how.from = WRONG[each];
        sales.chart.how.to   = (WRONG[each] == 12.0) ? 11.0 : WRONG[3u - each];
        sales.chart.how.to   =
            (sales.chart.how.to == 12.0) ? NAN : sales.chart.how.to;
        d_chart2d_measure(&sales.chart,
                          axis,
                          3.0,
                          88.0,
                          true,
                          5.0);
        D_TEST_EXPECT( (axis->scale.from == own.from)  &&
                       (axis->scale.to == own.to)      &&
                       (axis->scale.step == own.step) );
    }

    d_tests_charts2d_close(&sales);

    return true;
}

/*
d_tests_charts2d_data_nothing
  - nothing is drawn but what is said
  - what is found of nothing is nothing
*/
bool
d_tests_charts2d_data_nothing(void)
{
    struct dj_tests_charts2d_sales sales;  // filled before it is read

    d_tests_charts2d_open(&sales,
                          NULL);
    sales.chart.run_count   = 0u;
    sales.chart.place_count = 0u;
    D_TEST_REQUIRE(d_chart2d_stand(&sales.chart,
                                   D_CHART2D_STACK_SHARE));
    D_TEST_EXPECT(d_chart2d_head(&sales.chart,
                                 true,
                                 D_KEY2D_BOX,
                                 &sales.scene) > 0.0);

    // the scene itself is an item
    D_TEST_EXPECT( (d_tests_charts2d_says(&sales.scene,
                                          "Sales")) &&
                   (sales.scene.item_count == 2u) );
    sales.chart.title = "";
    D_TEST_EXPECT(d_chart2d_head(&sales.chart,
                                 false,
                                 D_KEY2D_BOX,
                                 NULL) == 0.0);
    D_TEST_EXPECT(d_tests_charts2d_is_right(&sales.scene));
    d_chart2d_release(&sales.chart);
    d_tests_charts2d_close(&sales);

    return true;
}
